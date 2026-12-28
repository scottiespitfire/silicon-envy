"""Find the pinned Unreal release, build VectraEditor and optionally launch it."""
import argparse
import hashlib
from array import array
import wave
import csv
import ctypes
import json
import math
import os
from pathlib import Path
import re
import statistics
import struct
import subprocess
import sys
import tempfile
import winreg


# Pass the opt-outs at process creation. PowerShell checks its startup flag
# before evaluating any profile or script. Importing this module should not
# change the caller's environment, and this cannot configure an existing shell.
def tool_environment():
    env = os.environ.copy()
    env.update(POWERSHELL_TELEMETRY_OPTOUT="1", DOTNET_CLI_TELEMETRY_OPTOUT="1",
               VSCMD_SKIP_SENDTELEMETRY="1", DOTNET_CLI_WORKLOAD_UPDATE_NOTIFY_DISABLE="true",
               OTEL_SDK_DISABLED="true")
    env.pop("UE_HORDE_URL", None)
    return env


# Command-line overrides last only for this game process. Leave UE editor,
# global settings and the Windows network configuration alone.
OFFLINE_PLUGINS = ("EditorTelemetry", "RuntimeTelemetry", "AIAssistant", "ModelContextProtocol",
                   "VisualStudioSourceCodeAccess", "VisualStudioCodeSourceCodeAccess",
                   "EOSShared", "Bridge", "Fab", "UdpMessaging", "TcpMessaging")
SOLO_OPTIONS = [
    "-NoEOS", "-UDPMESSAGING_TRANSPORT_ENABLE=false",
    "-DisablePlugins=" + ",".join(OFFLINE_PLUGINS),
    "-ini:Engine:[HTTP]:bUseNullHttp=True,[HTTP]:bEnableHttp=False,"
    "[StudioTelemetry.Config]:SendTelemetry=False,[StudioTelemetry.Config]:SendHardwareData=False,"
    "[StudioTelemetry.Config]:SendOSData=False,[StudioTelemetry.Config]:SendUserData=False,"
    "[CrashReportClient]:bImplicitSend=False",
    "-ini:EditorSettings:[/Script/UnrealEd.CrashReportsPrivacySettings]:bSendUnattendedBugReports=False,"
    "[/Script/UnrealEd.AnalyticsPrivacySettings]:bSendUsageData=False",
]
ROOT = Path(__file__).resolve().parents[1]
PROJECT = ROOT / "Vectra.uproject"
# UE applies a second, DPI-derived scale to the game viewport unless overridden.
# Query the project setting after initialization. Assign it in DefaultEngine.ini only.
SHADOW_PATH = "r.DFShadowScatterTileCulling"
# Query only. ExecCmds setters outrank the in-game settings at runtime.
NATIVE_SCALE = f"r.ScreenPercentage,r.SecondaryScreenPercentage.GameViewport,{SHADOW_PATH}"
VIEWPORT_LOG = "-LogCmds=LogViewport Verbose"
PRESETS = {"performance": 0, "balanced": 1, "studio": 4, "quality": 2}


def read(path):
    return json.loads(path.read_text(encoding="utf-8-sig"))


def install_locations(version, override):
    if override:
        yield Path(override)
    # Epic's updated Windows launcher installs per user by default.
    yield Path.home() / "Epic Games" / f"UE_{version}"
    manifest = Path(os.environ["PROGRAMDATA"]) / "Epic/UnrealEngineLauncher/LauncherInstalled.dat"
    if manifest.is_file():
        try:
            for item in read(manifest)["InstallationList"]:
                if item["AppName"] == f"UE_{version}":
                    yield Path(item["InstallLocation"])
        except (OSError, ValueError, KeyError):
            print("Epic manifest unavailable, checking Windows registration.")
    try:
        with winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE, fr"SOFTWARE\EpicGames\Unreal Engine\{version}") as key:
            yield Path(winreg.QueryValueEx(key, "InstalledDirectory")[0])
    except OSError:
        pass
    yield Path(os.environ["ProgramFiles"]) / "Epic Games" / f"UE_{version}"


def find_engine(version, override):
    for folder in install_locations(version, override):
        base = folder / "Engine"
        if not all((base / file).is_file() for file in (
                "Binaries/Win64/UnrealEditor.exe", "Build/BatchFiles/Build.bat", "Build/Build.version")):
            continue
        info = read(base / "Build/Build.version")
        if f"{info['MajorVersion']}.{info['MinorVersion']}" == version:
            print(f"VECTRA | Unreal {version}.{info['PatchVersion']} | {base}", flush=True)
            return base
    return None


def built_module_is_current(base):
    """Avoid a developer-tools startup delay when play uses the verified module."""
    module = ROOT / "Binaries/Win64/UnrealEditor-Vectra.dll"
    try:
        manifest = read(module.with_name("UnrealEditor.modules"))
        engine = read(base / "Binaries/Win64/UnrealEditor.modules")
        if manifest["BuildId"] != engine["BuildId"] or manifest["Modules"]["Vectra"] != module.name:
            return False
        modified = module.stat().st_mtime_ns
        return PROJECT.stat().st_mtime_ns <= modified and all(
            item.stat().st_mtime_ns <= modified for item in (ROOT / "Source").rglob("*") if item.is_file()
        )
    except (OSError, KeyError, ValueError):
        return False


def workspace_environment():
    """Keep optional test-build caches local on workstations with read-only profile folders."""
    temp = ROOT / "Intermediate/LocalTemp"
    temp.mkdir(parents=True, exist_ok=True)
    os.environ.update(TEMP=str(temp), TMP=str(temp), DOTNET_CLI_HOME=str(ROOT / "Intermediate/DotnetHome"),
                      UBA_ROOT=str(ROOT / "Intermediate/UBA"))
    return temp


def workspace_build_options():
    temp = workspace_environment()
    # UE 5.9 XmlConfigData format v2, zero input XML files, zero setting overrides.
    defaults = temp / "DefaultUE59.bin"
    defaults.write_bytes(bytes([2]) + bytes(11))
    # The cached makefile checks the global roaming folder even with -XmlConfigCache.
    (ROOT / "Intermediate/Build/Win64/x64/VectraEditor/Development/Makefile.bin").unlink(missing_ok=True)
    log = ROOT / "Saved/BuildUser/UBT-Vectra.log"
    log.parent.mkdir(parents=True, exist_ok=True)
    return [f"-XmlConfigCache={defaults}", f"-Log={log}", "-NoUBA", "-MaxParallelActions=8"]


def report_performance(profile, width, height, monitor=False, scale=100, outdoor=False, build="Development editor"):
    """Parse UE's CSV, ignoring the repeated header and metadata at the end."""
    files = list((profile / "Saved/Profiling/CSV").glob("*.csv"))
    if len(files) != 1:
        print(f"Expected one fresh capture in {profile}, got {len(files)}")
        return 1
    source = files[0]
    with source.open(encoding="utf-8-sig", newline="") as stream:
        reader = csv.reader(stream)
        header = next(reader, [])
        wanted = ("FrameTime", "GameThreadTime", "RenderThreadTime", "GPUTime")
        if not all(name in header for name in wanted):
            print(f"Missing timing columns in {source}")
            return 1
        columns = {key: header.index(key) for key in wanted}
        samples = {key: [] for key in wanted}
        for row in reader:
            # UE appends columns for stats first encountered later in a capture.
            # The final header therefore can be wider than the initial header.
            if row[:len(header)] == header or (row and row[0] == "[HasHeaderRowAtEnd]"):
                break
            if not row:
                continue
            try:
                values = {key: float(row[idx]) for key, idx in columns.items()}
            except (ValueError, IndexError):
                print(f"Invalid timing row {reader.line_num} in {source}")
                return 1
            if any(not math.isfinite(v) or v < 0 for v in values.values()):
                print(f"Invalid timing value on row {reader.line_num}")
                return 1
            for key, value in values.items():
                samples[key].append(value)
    frames = samples["FrameTime"]
    low, high = (10_000, 16_000) if monitor else (40_000, 100_000)
    if outdoor: low, high = 47_800,49_000
    if len(frames) < 100 or not low <= sum(frames) <= high:
        print(f"Unexpected capture duration or frame count: {sum(frames):.1f} ms, {len(frames)} frames")
        return 1
    print(f"{build}, offscreen DX12, {width}x{height} at {scale}%, no audio, no screenshots")
    print("100 FPS average target", "met" if sum(frames)<=len(frames)*10 else "missed")
    print(f"Mean {1000*len(frames)/sum(frames):.1f} FPS, {sum(x>10 for x in frames)} frames over 10 ms")
    slowest = sorted(frames, reverse=True)[:math.ceil(len(frames)/100)]
    print(f"1% low {1000/statistics.mean(slowest):.1f} FPS (mean of slowest 1% frame times)")
    print(f"{len(frames)} frames in {sum(frames)/1000:.2f} s | {sum(x>1000/60 for x in frames)} above 16.67 ms")
    # Report times relative to the start of capture so hitches can be matched
    # to the scripted route even on machines with different frame rates.
    elapsed = 0.0
    slow = []
    for i, ms in enumerate(frames):
        if ms > 1000/60:
            slow.append((ms, elapsed, i + 1))
        elapsed += ms
    for ms, start, index in sorted(slow, reverse=True)[:5]:
        print(f"Slow frame {index} at +{start/1000:.3f} s: {ms:.2f} ms")
    for key, values in samples.items():
        ordered = sorted(values)
        if ordered[-1] == 0:
            print(f"{key} unavailable")
            continue
        p95, p99 = (ordered[math.ceil(q*len(ordered))-1] for q in (.95,.99))
        print(f"{key}: median {statistics.median(ordered):.2f}, p95 {p95:.2f}, p99 {p99:.2f}, max {ordered[-1]:.2f} ms")
    print(f"Raw local capture: {source}")
    return 0


def png_resolution(path):
    """Read the dimensions from a PNG's first chunk, without decoding the image."""
    if not path.is_file() or path.stat().st_size < 4096:
        return None
    with path.open("rb") as stream:
        header = stream.read(24)
    if len(header) != 24 or header[:16] != b"\x89PNG\r\n\x1a\n\0\0\0\rIHDR":
        return None
    return struct.unpack(">II", header[16:])


def logged_resolution(report):
    """Prefer UE's actual scene viewport. Its initial system resolution may be 1280x720."""
    sizes = re.findall(r"Scene viewport resized to (\d+)x(\d+), mode", report)
    if sizes:
        return tuple(map(int, sizes[-1]))
    # Some configurations omit verbose viewport logging. The final CSV metadata
    # update records the requested system size even in screenshot-only runs.
    axes = dict(re.findall(r'Metadata set : systemresolution\.res([xy])="(\d+)"', report))
    if "x" in axes and "y" in axes:
        return int(axes["x"]), int(axes["y"])
    return None


def verify_mix(profile):
    path = profile / "Saved/BouncedWavFiles/WorkshopMix.wav"
    with wave.open(str(path), "rb") as wav:
        rate, channels = wav.getframerate(), wav.getnchannels()
        assert wav.getsampwidth() == 2 and channels == 2 and rate == 48000
        data = array("h", wav.readframes(wav.getnframes()))
    if not 37.5 <= len(data) / (rate * channels) <= 41:
        raise ValueError("Unexpected offline output length")
    print(f"Game mix {rate} Hz stereo | {path}")
    for name, start, stop in (("Keys",1,7),("Synth",9,15),("Ambient",17,23),("Off",25,25.45),
                              ("Soles",26,30),("Handling",31.3,33),("Fitting",34,38.4)):
        clip = data[int(start*rate*channels):int(stop*rate*channels)]
        peak = max(map(abs,clip))
        rms = math.sqrt(sum(x*x for x in clip)/len(clip))
        print(f"{name}: peak {peak}, RMS {20*math.log10(max(rms,0.01)/32768):.1f} dBFS")
        if (peak >= 32767 or (name != "Off" and rms < 5) or (name == "Off" and rms > 8)):
            raise ValueError(f"Unexpected level in {name}")


def verify_steps40(profile):
    """Compare actual mixer output. An Outdoor/concrete call cannot stand in for Yard or Patio."""
    path = profile / "Saved/BouncedWavFiles/Footsteps40.wav"
    with wave.open(str(path),"rb") as wav:
        if (wav.getframerate(), wav.getnchannels(), wav.getsampwidth()) != (48000,2,2):
            raise ValueError("Expected stereo 48 kHz footsteps")
        data = array("h", wav.readframes(wav.getnframes()))
    size = 72000  # one isolated 750 ms contact in interleaved stereo
    if not 20*size <= len(data) <= 21*size:
        raise ValueError("Footstep sequence incomplete")
    levels = []
    for group, name in enumerate(("Wood", "Patio", "Yard", "Patio wet run", "Yard wet run")):
        peaks, powers = [], []
        for i in range(group*4, group*4+4):
            clip = data[i*size:(i+1)*size]
            peaks.append(max(map(abs,clip)))
            powers.append(sum(x*x for x in clip)/size)
        if min(powers) < 16 or min(peaks) < 40 or max(peaks) >= 32767:
            raise ValueError(f"Silent or clipped footfall in {name}")
        if max(powers) > 4*min(powers):
            raise ValueError(f"Uneven footfalls in {name}")
        level = 10*math.log10(sum(powers)/4/32768**2)
        peak = 20*math.log10(max(peaks)/32768)
        levels.append(level)
        print(f"{name} steps: peak {peak:.1f}, RMS {level:.1f} dBFS")
        if group and (peak > -31 or level > levels[0] - 1 or level < levels[0] - 13):
            raise ValueError(f"Unexpected outdoor level in {name}")
    for dry, wet in ((1,3),(2,4)):
        if not .25 < levels[wet]-levels[dry] < 3:
            raise ValueError("Unexpected change when running in rain")


def verify_apartment_mix(profile):
    path = profile / "Saved/BouncedWavFiles/ApartmentMix.wav"
    with wave.open(str(path), "rb") as wav:
        rate, channels = wav.getframerate(), wav.getnchannels()
        if (rate, channels, wav.getsampwidth()) != (48000, 2, 2):
            raise ValueError("Expected stereo 48 kHz PCM16")
        data = array("h", wav.readframes(wav.getnframes()))
    if not 30.8 <= len(data)/(rate*channels) <= 31.5 or max(map(abs,data)) >= 32767:
        raise ValueError("Truncated or clipping apartment mix")

    def level(start, end):
        clip = data[int(start*rate*channels):int(end*rate*channels)]
        rms = math.sqrt(sum(v*v for v in clip)/len(clip))
        return 20*math.log10(max(.01,rms)/32768)

    events = {"Peel": .5, "Grinder": 1.5, "Pour": 3.85, "Sip": 5.95, "Tap": 7.2,
              "Pot": 9.6, "Boil": 12.35, "Noodles": 14.7, "Eat": 16., "Cup": 17.25,
              "Bounce": 18., "Return": 18.8, "Settle": 19.45, "Rim":20.60, "Board":21.40,
              "Fence":22.10, "Net":22.80, "Gather":23.55, "Throw":24.30, "Cupboard":25.20,
              "Bag":26., "Beans":26.80, "Tank":28.10, "Tear":29.10}
    levels = {k: level(t-.04,t+.4) for k,t in events.items()}
    print("Apartment mix dBFS", {k: round(v,1) for k,v in levels.items()})
    if min(levels.values()) < -64 or not levels["Bounce"] > levels["Return"] > levels["Settle"]:
        raise ValueError("Missing cue or invalid basketball decay")
    for start, stop in ((.10,.34), (1.13,1.33), (11.99,12.19), (30.30,30.8)):
        if level(start,stop) > -78:
            raise ValueError(f"Unexpected background sound at {start}")


def verify_floor45(profile):
    path = profile / "Saved/BouncedWavFiles/GarageMix45.wav"
    with wave.open(str(path), "rb") as wav:
        if (wav.getnchannels(), wav.getsampwidth(), wav.getframerate()) != (2, 2, 48000):
            raise ValueError("Expected stereo 48 kHz PCM16")
        data = array("h", wav.readframes(wav.getnframes()))
    if not 9.65 <= len(data)/96000 <= 10.15 or max(map(abs, data)) >= 32767:
        raise ValueError("Garage recording truncated or clipped")
    def level(a,b):
        values=data[int(a*96000):int(b*96000)]
        return 10*math.log10(max(.00001,sum(x*x for x in values)/len(values))/32768**2)
    contact, motor, mute, resume = (level(*p) for p in ((.5,3.9),(4.65,6.8),(7.5,8.),(8.65,9.7)))
    print("Garage dBFS, assembly / test / mute / resume", *(round(x, 1) for x in (contact,motor,mute,resume)))
    if min(contact,motor,resume)<-70 or mute>-78:
        raise ValueError("Garage line missing contact, motor, mute or resume")


def verify_fan_mix(profile):
    path = profile / "Saved/BouncedWavFiles/FanMix.wav"
    with wave.open(str(path), "rb") as wav:
        if (wav.getnchannels(), wav.getsampwidth(), wav.getframerate()) != (2, 2, 48000):
            raise ValueError("Expected stereo 48 kHz PCM16")
        data = array("h", wav.readframes(wav.getnframes()))
    if not 7.8 <= len(data)/96000 <= 8.2 or max(map(abs, data)) >= 32767:
        raise ValueError("Truncated or clipping fan mix")

    def level(a,b):
        samples = data[int(a*96000):int(b*96000)]
        return 10*math.log10(max(.01,sum(s*s for s in samples)/len(samples)) / 32768**2)

    idle, load, far, off = [level(*w) for w in ((1,1.9),(3.2,4.1),(5.2,6.1),(7.1,7.7))]
    print(f"Fan idle {idle:.1f}, load {load:.1f}, distant {far:.1f}, off {off:.1f} dBFS")
    if not (idle > -76 and load > idle+2 and -84 < far < load-3 and off < -76):
        raise ValueError("Fan failed the speed, distance or shutdown check")
    if (ROOT / "Content/WorkshopAudio/Airwaves01.pcm").is_file():
        with wave.open(str(path.with_name("FaultMix47.wav")), "rb") as wav:
            if (wav.getnchannels(), wav.getsampwidth(), wav.getframerate()) != (2, 2, 48000):
                raise ValueError("Invalid diagnostic mix format")
            data = array("h", wav.readframes(wav.getnframes()))
        if not 11.8 <= len(data)/96000 <= 12.2 or max(map(abs, data)) >= 32767:
            raise ValueError("Truncated or clipping fault mix")
        levels = [level(.5 + i*1.8, 1.85 + i*1.8) for i in range(6)]
        print("Clean, bearing, heat, buzz, pulse, cleared dBFS", [round(x, 1) for x in levels])
        if min(levels) < -76 or abs(levels[0]-levels[-1]) > 2.5 or level(11.6,11.8) > -76:
            raise ValueError("Missing bench diagnostic or failed recovery")


def verify_garden_mix(profile):
    path = profile / "Saved/BouncedWavFiles/GardenMix.wav"
    with wave.open(str(path), "rb") as wav:
        rate, channels = wav.getframerate(), wav.getnchannels()
        if (rate, channels, wav.getsampwidth()) != (48000, 2, 2):
            raise ValueError("Expected stereo 48 kHz PCM16 garden mix")
        data = array("h", wav.readframes(wav.getnframes()))
    if not 7.18 <= len(data)/(rate*channels) <= 7.55 or max(map(abs, data)) >= 32767:
        raise ValueError("Truncated or clipping garden mix")

    def levels(start, end):
        clip = data[int(start*rate)*channels:int(end*rate)*channels]
        return [20*math.log10(max(.01, math.sqrt(sum(x*x for x in side)/len(side)))/32768)
                for side in (clip[::2], clip[1::2])]

    # Offsets from the recording start in TestWorkshopMix. Keep the four
    # 210 ms screw turns separate so one missing contact fails the check.
    events = {"Water": (.62, 1.20), "Leaves": (2.45, 3.70)}
    for i in range(4):
        t = 5.05+.21*i
        events[f"Ratchet {i+1}"] = (t, t+.16)
    events["Press"] = (4.145, 4.29)
    events["Confirm"] = (4.44, 4.70)
    events["Delivery"] = (6.13, 6.48)
    print(f"Garden mix {rate} Hz stereo | {path}")
    for name, (start, stop) in events.items():
        left, right = levels(start, stop)
        print(f"{name}: L {left:.1f}, R {right:.1f} dBFS RMS")
        if min(left, right) < -64 or max(left, right) > -20:
            raise ValueError(f"Missing or unexpectedly loud garden cue: {name}")
    for start, stop in ((.10, .34), (1.78, 1.86), (4.85, 4.97), (7.06, 7.17)):
        if max(levels(start, stop)) > -78:
            raise ValueError(f"Unexpected background sound at {start}")


def verify_radio_mix(profile):
    path = profile / "Saved/BouncedWavFiles/RadioMix.wav"
    with wave.open(str(path), "rb") as wav:
        if (wav.getframerate(), wav.getnchannels(), wav.getsampwidth()) != (48000, 2, 2):
            raise ValueError("Expected stereo 48 kHz PCM16 radio mix")
        data = array("h", wav.readframes(wav.getnframes()))
    if not 31.8 <= len(data)/96000 <= 32.4 or max(map(abs, data)) >= 32767:
        raise ValueError("Truncated or clipping radio mix")

    def power(samples):
        return 10*math.log10(max(.01, sum(x*x for x in samples)/len(samples))/32768**2)

    # The same passage follows each tune from Off. Allow for the 5/6 s
    # title ramp. Measure brightness relative to level, so merely turning
    # down the wall passage cannot pass as a low-pass filter.
    print(f"Radio stereo 48000 Hz | {path}")
    levels, balance, brightness, width = {}, {}, {}, {}
    for i, name in enumerate(("Title", "Center", "Left", "Right", "Wall", "Open", "Closed")):
        t = .5+4.5*i
        clip = data[round((t+1.05)*96000):round((t+3.05)*96000)]
        left, right = clip[::2], clip[1::2]
        levels[name] = power(clip)
        balance[name] = power(left)-power(right)
        width[name] = power([a-b for a, b in zip(left, right)])-levels[name]
        brightness[name] = power([a-b for a, b in zip(clip, clip[2:])])-levels[name]
        print(f"{name} {levels[name]:.1f} dBFS, L-R {balance[name]:+.1f} dB, "
              f"side {width[name]:.1f} dB, brightness {brightness[name]:.1f} dB")
        gap = data[round((t+3.60)*96000):round((t+4.26)*96000)]
        if power(gap) > -78 or levels[name] < -77:
            raise ValueError(f"Silent radio passage or failed mute after {name}")
    if width["Title"] < -35 or abs(balance["Title"]) > 4 or levels["Title"] < levels["Center"]+7:
        raise ValueError("Missing title stereo or title gain")
    if abs(balance["Center"]) > 3 or balance["Left"] < 5 or balance["Right"] > -5:
        raise ValueError("Radio did not follow listener orientation")
    if brightness["Wall"] > brightness["Center"]-.5 or levels["Wall"] > levels["Center"]-2:
        raise ValueError("Wall did not filter and attenuate the same passage")
    if not levels["Closed"]+6 < levels["Open"] < levels["Center"]-6:
        raise ValueError("Radio patio attenuation or sliding door response missing")
    news = path.with_name("NewsMix.wav")
    if not news.exists():
        if (ROOT / "Content/WorkshopAudio/Airwaves.pcm").is_file():
            raise ValueError("Private audio installed but newscast capture missing")
        return  # Public builds may have only the instrumental fallback.
    with wave.open(str(news), "rb") as wav:
        if (wav.getframerate(), wav.getnchannels(), wav.getsampwidth()) != (48000,2,2):
            raise ValueError("Expected stereo 48 kHz PCM16 newscast")
        clips = array("h", wav.readframes(wav.getnframes()))
    with_late = 38.8 <= len(clips)/96000 <= 39.4
    if (ROOT / "Content/WorkshopAudio/Airwaves01.pcm").is_file() and not with_late:
        raise ValueError("Night Drive installed but expansion mixer capture missing")
    with_sponsor = with_late or 28.3 <= len(clips)/96000 <= 28.9
    if (not with_sponsor and not 24.8 <= len(clips)/96000 <= 25.4) or max(map(abs, clips)) >= 32767:
        raise ValueError("Short or clipped newscast")
    reports = []
    sections = ["TV", "Simulcast", "Cecil", "Weather", "Night Drive", "Chip Lab", "News theme"]
    if with_sponsor:
        sections.append("Sponsor")
    if with_late:
        sections.extend(["Jules on air", "Phone only", "Industry desk"])
    for i, name in enumerate(sections):
        t = .25+3.5*i
        level = power(clips[round((t+.27)*96000):round((t+2.55)*96000)])
        gap = power(clips[round((t+3.04)*96000):round((t+3.39)*96000)])
        print(f"{name} {level:.1f} dBFS, mute {gap:.1f} dBFS")
        if level < -65 or gap > -78:
            raise ValueError(f"Missing program or stuck voice on {name}")
        reports.append(level)
    if abs(reports[0]-reports[1]) > 1.5:
        raise ValueError("Two devices should share a single story")
    if reports[6] > reports[0]-6:
        raise ValueError("News theme obscures the anchor")


def verify_acoustics_mix(profile, has_draw=False):
    """Check the actual master bus, independent of component creation and log markers."""
    path = profile / "Saved/BouncedWavFiles/Acoustics.wav"
    with wave.open(str(path), "rb") as wav:
        rate = wav.getframerate()
        if (rate, wav.getnchannels(), wav.getsampwidth()) != (48000, 2, 2):
            raise ValueError("Expected stereo 48 kHz PCM16 acoustics mix")
        data = array("h", wav.readframes(wav.getnframes()))
    if not 32.8 <= len(data)/(rate*2) <= 33.4 or max(map(abs, data)) >= 32767:
        raise ValueError("Truncated or clipping acoustics mix")

    def db(start, end, side=None):
        a, b = round(start*rate)*2, round(end*rate)*2
        clip = data[a:b] if side is None else data[a+side:b:2]
        return 10*math.log10(max(.01, sum(x*x for x in clip)/len(clip))/32768**2)

    with wave.open(str(path.with_name("Isolated46.wav")), "rb") as stem:
        if (stem.getframerate(), stem.getnchannels(), stem.getsampwidth()) != (rate, 2, 2):
            raise ValueError("Isolation format changed")
        original = data
        data = array("h", stem.readframes(stem.getnframes()))
        if not 27.4 <= len(data)/(rate*2) <= 28.0 or max(map(abs, data)) >= 32767:
            raise ValueError("Truncated or clipped isolated layers")
        for name, a, b in (("room", .5, 11.5), ("desk fan", 12.5, 16.5), ("wind", 17.5, 21.5), ("rain", 22.5, 26.5)):
            active, stopped = db(a+.35,b-.1), db(b+.42,b+.86)
            print(f"{name} isolated {active:.1f} dBFS / stopped {stopped:.1f} dBFS")
            if active < -76 or stopped > -78 or stopped > active-14:
                raise ValueError(f"{name} did not play and stop cleanly")
        data = original
    print(f"Acoustics stereo {rate} Hz | {path}")
    dry, left, right = [[db(a, b, i) for i in (0, 1)]
                        for a, b in ((.95, 1.95), (2.65, 3.95), (4.65, 5.95))]
    for name, levels in (("Dry", dry), ("Fan left", left), ("Fan right", right)):
        print(f"{name}: L {levels[0]:.1f}, R {levels[1]:.1f} dBFS")
    if min(dry) < -78 or left[0] < max(left[1], dry[0])+3 or right[1] < max(right[0], dry[1])+3:
        raise ValueError("Missing dry room, reversed fan pan or insufficient channel separation")

    calm, shut, opened, closed, resumed = [db(a, b) for a, b in
        ((7.5, 8.85), (9.5, 10.85), (11.5, 12.85), (13.5, 14.85), (16.3, 16.9))]
    print(f"Window dBFS: calm {calm:.1f}, rain {shut:.1f}, open {opened:.1f}, "
          f"closed {closed:.1f}, resumed {resumed:.1f}")
    if not (-78 < calm and max(shut, closed) > calm+.5 and opened > max(shut, closed)+2
            and min(shut, closed, resumed) > -73 and abs(resumed-closed) < 9):
        raise ValueError("Missing storm, window gain, closure or resumed weather")
    for a, b in ((.10, .35), (6.45, 6.88), (15.35, 15.85), (17.35, 17.85),
                 (20.30, 20.85), (26.35, 26.85), (28.47, 28.54), (30.55, 30.88), (31.93, 32.85)):
        if max(db(a, b, i) for i in (0, 1)) > -78:
            raise ValueError(f"Unexpected audio during isolation or suspension at {a:.2f}s")

    cues = {"FillTank": (18.25, 19.60), "Simmer": (21.35, 25.85),
            "Release": (28.76, 29.68), "Pad liner": (31.00, 31.27)}
    if has_draw:
        cues.update({"Draw": (27.18, 28.28), "Interrupted draw": (29.94, 30.15)})
    elif max(db(27.18, 28.28, side) for side in (0, 1)) > -78:
        raise ValueError("Unexpected sound during a silent fallback draw")
    levels = {name: round(db(*span), 1) for name, span in cues.items()}
    print("Isolated cues dBFS", levels)
    if min(levels.values()) < -68:
        raise ValueError("Missing isolated water, breath or pad liner")
    # Sample across every queued refill. A single initial boil cannot pass.
    for i in range(18):
        t = 21.25+.25*i
        if db(t, t+.25) < -72:
            raise ValueError(f"Simmer dropped out at {t:.2f}s")

    # Find one shared mixer latency, never four independently shifted events.
    # Each pad should have a fresh attack 48 ms after the previous one and
    # decay distinctly before the next. Exclude the separate liner sound.
    def contacts(lag):
        starts = [31.370+lag+.048*i for i in range(4)]
        hits = [db(t, t+.016) for t in starts]
        tails = [db(t+.033, t+.045) for t in starts]
        margin = min(min(hit+64, hit-tail-5) for hit, tail in zip(hits, tails))
        return margin, lag, hits

    score, offset, hits = max(contacts(ms/1000) for ms in range(-80, 101, 2))
    print(f"Four pads, 48 ms spacing, common offset {offset*1000:.0f} ms, "
          f"attack dBFS {[round(hit, 1) for hit in hits]}")
    if score < 0:
        raise ValueError("Four distinct 48 ms pad contacts missing or out of time")

    # Check what reached the two channels, independent of the emitter tests.
    with wave.open(str(path.with_name("PrinterMix.wav")), "rb") as wav:
        if (wav.getframerate(), wav.getnchannels(), wav.getsampwidth()) != (rate, 2, 2):
            raise ValueError("Expected stereo 48 kHz PCM16 printer recording")
        data = array("h", wav.readframes(wav.getnframes()))
    if not 3.18 <= len(data)/(rate*2) <= 3.40 or max(map(abs, data)) >= 32767:
        raise ValueError("Truncated or clipping printer mix")
    for cue, a, b, side in (("Feed left", .56, .86, 0), ("Feed right", 1.11, 1.54, 1),
                            ("Peel right", 2.22, 2.32, 1), ("Peel left", 2.42, 2.53, 0)):
        main, other = db(a, b, side), db(a, b, 1-side)
        print(f"{cue} {main:.1f} dBFS, separation {main-other:.1f} dB")
        if main < -66 or main-other < 6:
            raise ValueError(f"Printer sound missing or on the wrong side during {cue}")
    if any(db(a, b, i) > -78 for a, b in ((1.90, 2.09), (2.98, 3.18)) for i in (0, 1)):
        raise ValueError("Printer audio continuing after playback or mute")


def outdoor_settings_match(report, preset, scale, quality_ssr=False):
    """Check the active combination and unthrottled capture, not just the command line."""
    profiles = {0: (0,0,0), 1: (1,1,1), 2: (2,2,2), 4: (1,3,3)}
    if preset not in profiles or (quality_ssr and preset != 2):
        return False
    shadows, reflections, gi = profiles[preset]
    if quality_ssr:
        preset, reflections = 3, 1
    expected = (f"REALISM_GRAPHICS preset={preset} percent={scale} limit=-1 "
                f"shadow={shadows} reflections={reflections} indirect={gi} showFPS=0")
    rows = [line for line in report.splitlines() if "REALISM_GRAPHICS preset=" in line]
    if not rows or not all(expected in line for line in rows):
        return False
    fixed = {"t.MaxFPS": 0, "r.VSync": 0, "r.DynamicRes.OperationMode": 0,
             "r.ScreenPercentage": scale, "r.SecondaryScreenPercentage.GameViewport": 100}
    for key, target in fixed.items():
        values = re.findall(rf'{re.escape(key)}\s*=\s*"([^"]*)"', report, re.IGNORECASE)
        if not values or any(not re.fullmatch(r'\d+(?:\.\d+)?',v) or float(v)!=target for v in values):
            return False
    return True


def test_lab(base, mode, uhd=False, save_profile=None, preset=1, scale=100, res=None, quality_ssr=False, rain=False, no_reflex=False, material_review=False, bench_keys=False, turned_bench=False, chili=False, bowl=False, seats=False, court=False, desk=False, drop=False, rooms=False, plants=False, after_hours=False, breakfast=False, second_spin=False, court_tour=False, brunch=False, chip_lab=False, radar=False, sky=False, rail=False, night_drive=False, record_stages=False, resume_stage=None, stage_run=None):
    if mode=="graphics" and save_profile is None:
        # Use two fresh editor processes and an isolated game configuration.
        root=ROOT / "Saved/GraphicsTests"
        root.mkdir(parents=True,exist_ok=True)
        session=Path(tempfile.mkdtemp(prefix="Run-",dir=root))
        print("Graphics test profile:",session,flush=True)
        for step in ("graphics", "graphicsrestart"):
            code = test_lab(base, step, uhd, session, 1, 100, res, no_reflex=no_reflex)
            if code:
                return code
        return 0
    if mode == "album":
        root = ROOT / "Saved/AlbumTests"
        root.mkdir(parents=True, exist_ok=True)
        session = Path(tempfile.mkdtemp(prefix="Run-", dir=root))
        for step in ("albumwrite", "albumread"):
            if test_lab(base, step, uhd, session, preset, scale, res):
                return 1
        return 0
    if mode == "arrival":
        # Both play styles start with empty, disposable companies.
        for route in ("movingday", "workfirst"):
            if test_lab(base,route,uhd,None,preset,scale,res):
                return 1
        return 0
    if mode == "saves":
        root = ROOT / "Saved/SaveTests"
        root.mkdir(parents=True, exist_ok=True)
        session = Path(tempfile.mkdtemp(prefix="Run-", dir=root))
        return test_lab(base, "savewrite", uhd, session, preset, scale, res) or test_lab(base, "saveread", uhd, session, preset, scale, res)
    outdoor = mode in ("outdoor", "outdoorprofile","outdooraudio")
    profiling = mode in ("outdoorprofile", "profile", "walkprofile", "monitorprofile", "glassprofile")
    walking = mode in ("walk", "walkprofile")
    order = mode in ("order", "skip", "profile")
    audio = mode in ("audio", "kitchen", "garden", "fan", "acoustics", "radio")
    monitor = mode in ("monitor", "glass", "monitorprofile", "glassprofile")
    if mode == "resume":
        root = ROOT / "Saved/ResumeTests"
        root.mkdir(parents=True, exist_ok=True)
        save_profile = Path(tempfile.mkdtemp(prefix="Run-", dir=root))
        isolated = save_profile / "Saved/SaveGamesQA"
        isolated.mkdir(parents=True)
    rendered = mode != "smoke" and not audio
    name = mode.capitalize()
    suffix = ("2160" if uhd else "1080") if monitor else "1080" if mode == "home" and not uhd else ""
    if no_reflex:
        suffix += "Fallback"
    log = ROOT / f"Saved/Logs/Vectra{name}{suffix}.log"
    log.parent.mkdir(parents=True, exist_ok=True)
    # Keep simultaneous trial runs in separate profiles. Unreal's multiprocess
    # switch also suppresses the redundant AutoSDK child during offscreen QA.
    isolated_run = mode in ("starter", "craft", "life", "home", "neighborhood", "movingday", "workfirst")
    if not profiling and not isolated_run:
        log.unlink(missing_ok=True)
    folder = name + "Profile" if outdoor or mode=="graphics" or order or walking or audio or mode in ("life","home","founder","starter","craft","neighborhood") else "TestProfile"
    arrival = mode in ("movingday", "workfirst")
    if arrival:
        folder = "ArrivalTests"
    if mode == "home" and not uhd:
        folder = "Home1080"
    if monitor:
        folder = name + ("2160" if uhd else "1080")
    profile = save_profile or ROOT / "Saved" / ("Performance" if profiling else folder)
    profile.mkdir(parents=True, exist_ok=True)
    if profiling or isolated_run:
        profile = Path(tempfile.mkdtemp(prefix="Run-", dir=profile))
        # Keep evidence with its own CSV rather than replacing the previous route's log.
        log = profile / f"Vectra{name}.log"
    command = [base / "Binaries/Win64/UnrealEditor-Cmd.exe", PROJECT, "-game", "-nosound",
               "-unattended", "-nosplash", "-NoP4", "-NoLiveCoding", "-NoCrashDialog",
               "-NoTrace", "-DDC=(InstalledEnginePak,Local)", "-NoZenAutoLaunch",
               f"-UserDir={profile}", f"-LocalDataCachePath={ROOT / 'DerivedDataCache'}", f"-abslog={log}"]
    command += SOLO_OPTIONS + ["-Multiprocess"]
    command += [f"-VectraPreset={preset}",f"-VectraScale={(50,67,83,100).index(scale)}"]
    if quality_ssr:
        command += ["-VectraQualitySSR"]
    if rain:
        command += ["-VectraRainRoute"]
    views = ["VX90-Exploded", "VX90-Assembled", "VX90-Connected", "VX90-Benchmark"]
    if mode in ("graphics","graphicsrestart"):
        # UE suppresses INI writes under -Multiprocess. These two processes
        # intentionally share a fresh profile to prove settings survive a restart.
        if not save_profile or profile.resolve().parent != (ROOT / "Saved/GraphicsTests").resolve():
            raise ValueError("Settings QA requires a dedicated test profile")
        command += ["-VectraWalkTest", "-VectraGraphicsTest", "-MultiprocessSaveConfig"]
        if no_reflex:
            command += ["-VectraNoReflex"]
        views=["Graphics","GraphicsScaled","ActualFPS","GraphicsDetail","GraphicsCamera","Audio","Controls"]
        if mode=="graphicsrestart":
            command+=["-VectraGraphicsRestart"]
            views=["TitleSettings","TitleGraphics","TitleReturn"]
    elif arrival:
        command += ["-VectraSaveTest","-VectraSaveWrite","-VectraArrival","-UseFixedTimeStep","-fps=45"]
        views = ["Welcome","NewSlot","Founder","Arrival","MovingMail","FirstPurchase","BenchReceived","Statement"]
        if mode=="workfirst":
            command += ["-VectraWorkFirst"]
        else:
            views += ["FounderBeard","FounderWaves","FounderChosen","FounderResume","Keys",
                      "PlantsOpen","PlantPreview","ChairPreview","MoveInPhone","RugOpen",
                      "OpenDoor","Inside","Calendar","EliText","Wallet","Lease"]
    elif save_profile:
        command += ["-VectraSaveTest", "-VectraRetailFixture"]
        if mode in ("albumwrite","albumread"):
            if profile.resolve().parent != (ROOT / "Saved/AlbumTests").resolve():
                raise ValueError("Photo checks require their own isolated profile")
            command += ["-VectraAlbumTest"]
            if mode == "albumwrite":
                command += ["-VectraSaveWrite"]
                views = ["AlbumChosen", "AlbumWall"]
            else:
                views = ["AlbumRestart", "AlbumEdge", "AlbumDoor", "AlbumMissing", "AlbumOriginal"]
        elif mode == "resume":
            command += ["-VectraResumeTest"]
            views = ["Resume", "ResumeReceipt", "ResumeScrews", "ResumeCached", "Resume32"]
        elif mode == "savewrite":
            command += ["-VectraSaveWrite"]
            views = ["NewGame", "HomeHUD", "Pause", "Exit"]
        else:
            views = ["Continue", "Slots", "StudioResumed", "StudioAccepted"]
    elif audio:
        # UE's non-realtime renderer freezes the tick interval at device initialization.
        # Drive gameplay on the same clock to preserve the original spacing of the steps.
        command.remove("-nosound")
        command += ["-NonRealtimeAudio", "-VectraAudio", "-d3d12", "-RenderOffscreen", "-windowed",
                    "-ForceRes", "-ResX=1280", "-ResY=720", "-NoShaderWorker", "-UseFixedTimeStep", "-fps=30", "-ExecCmds=t.MaxFPS 30"]
        views = []
        if mode == "audio" and os.environ.get("VECTRA_TEST_FALLBACK") == "1":
            command += ["-NoHardwareAudio"]
        if mode == "kitchen":
            command += ["-VectraLifeAudio"]
            (profile / "Saved/BouncedWavFiles/ApartmentMix.wav").unlink(missing_ok=True)
        elif mode == "fan":
            command += ["-VectraFanAudio"]
            (profile / "Saved/BouncedWavFiles/FanMix.wav").unlink(missing_ok=True)
            (profile / "Saved/BouncedWavFiles/FaultMix47.wav").unlink(missing_ok=True)
        elif mode == "garden":
            command += ["-VectraGardenAudio"]
            (profile / "Saved/BouncedWavFiles/GardenMix.wav").unlink(missing_ok=True)
        elif mode == "acoustics":
            command += ["-VectraAcoustics"]
            (profile / "Saved/BouncedWavFiles/Acoustics.wav").unlink(missing_ok=True)
            (profile / "Saved/BouncedWavFiles/Isolated46.wav").unlink(missing_ok=True)
            (profile / "Saved/BouncedWavFiles/PrinterMix.wav").unlink(missing_ok=True)
        elif mode == "radio":
            command += ["-VectraRadioMix"]
            (profile / "Saved/BouncedWavFiles/RadioMix.wav").unlink(missing_ok=True)
            (profile / "Saved/BouncedWavFiles/NewsMix.wav").unlink(missing_ok=True)
        else:
            (profile / "Saved/BouncedWavFiles/WorkshopMix.wav").unlink(missing_ok=True)
            (profile / "Saved/BouncedWavFiles/Footsteps40.wav").unlink(missing_ok=True)
    elif monitor:
        command += ["-VectraMonitorTest"]
        if mode in ("glass", "glassprofile"):
            command += ["-VectraWidgetPilot"]
        views = ["LivePanel", "SidePanel", "FocusPanel", "FinalPanel", "LowPoint"]
    elif mode == "home":
        command += ["-VectraHomeTest"]
        views = ("Clock WallCalendar Switches Lamps TVNews TVWeather TVChipLab Decor Bed Wake HomeDesktop Shop Video Arcade "
                 "GameOne GameTwo Rug Print DecorPreview Customized RugMove PaidDuringVideo Roller Painted "
                 "Groceries GroceryBag Wilted CanFill Watering DeskWater DeadPlant Replanted Sofa OfficeMove FreePlacement").split()
        if rail:
            command += ["-VectraRail"]
            views = ["RailSensor","RailLive","RailBlocked","RailMoved","RailSill","RailRain","RailWinter","RailOptics"]
        elif sky:
            command += ["-VectraSky"]
            views = ["SkyScope","SkyClock","SkyDusk","SkyShower","SkyAlbum","SkyPlanet","SkyMoon","SkyOutside","SkyStill","SkyReturn"]
        elif radar:
            command += ["-VectraRadar"]
            if uhd:
                command += ["-VectraRadarWall"]
            views = ["RadarLive","RadarOutlook","RadarCalendar","RadarRain","RadarSnow"]
        elif chip_lab:
            command += ["-VectraChipLab"]
            if uhd:
                command += ["-VectraChipWall"]
            views = ["ChipPacing","ChipLayers","ChipContact","ChipFins","ChipStill"]
        elif plants:
            command += ["-VectraPlants"]
            views = ["PlantPreview","PlantPair","PlantDesk","PlantShelf","PlantPour","PlantGarnish"]
        elif second_spin:
            command += ["-VectraSecondSpin"]
            views = ["SpinListing","SpinReceipt","SpinDelivery","SpinPreview","SpinLit","SpinBanker","SpinAmber"]
        elif after_hours:
            command += ["-VectraAfterHours"]
            views = ["AfterHoursPC","AfterHoursPCPlay","AfterHoursSofa","AfterHoursSofaPlay","AfterHoursTables","AfterHoursReef","AfterHoursLiving","AfterHoursHobbies","AfterHoursHighWire","AfterHoursAlbum","AfterHoursFridge"]
        elif desk:
            command += ["-VectraDesk"]
            views = ["DeskPreview","DeskAfter","DeskMonitor"]
        elif seats:
            command += ["-VectraSeats"]
            views = ["SeatMove","SeatChair","SeatRest","TVPower","TVFrames","TVLocal","TVStand","TVWall","ConsoleRadio","SofaRight","CabinetMove","CabinetApplied","QuizWall","QuizReveal","QuizScore","Swivel","QuizTurn"]
    elif mode == "craft":
        # Real heat, TIM and protective film using the manual assembly path.
        # Start from a clean isolated profile. The 8 GB comparison is staged.
        command += ["-VectraFounderTest", "-VectraStarterTest", "-VectraCraftRoute",
                    "-UseFixedTimeStep", "-fps=45", "-forcelogflush"]
        views = ["StarterWorkshop","StarterEquipment","StarterMail","StarterStore",
                 "CraftCarry","CraftMat","CraftChips","CraftPeel","CraftDriver","CraftWired",
                 "CraftPass","CraftTunedLive","CraftPeak","CraftTuned","Forecast","NeedPrinter"]
        if record_stages or resume_stage or os.environ.get("VECTRA_POWER37")=="1":
            command.append("-VectraPower37")
            views=[v for v in views if v not in ("CraftTunedLive","CraftPeak","CraftTuned")]
            views += ["PowerFault","PowerRepair","NoraLead","NoraStock","NoraTuned","NoraRepeat","NoraPost","NoraBrief","NoraCart","NoraCompare","EliCompare"]
        if record_stages:
            command.append("-VectraRecord38")
        if resume_stage:
            try:
                data = verified_stage(stage_run, resume_stage)
            except (OSError, ValueError) as exc:
                print("Stage rejected:",exc)
                return 1
            target = profile / "Saved/SaveGamesQA/Company1.sav"
            target.parent.mkdir(parents=True, exist_ok=True)
            with target.open("xb") as dest:
                dest.write(data)
            print("Checkpoint source", stage_run, resume_stage, hashlib.sha256(data).hexdigest())
            if resume_stage=="approval" and os.environ.get("VECTRA_GARAGE_MIX45")=="1":
                command.remove("-nosound")
                # UE's offline mixer renders 1/30 s per frame. Match its
                # clock so contact positions and the mute window use real time.
                command[command.index("-fps=45")]="-fps=30"
                command += ["-NonRealtimeAudio","-VectraFloorMix45"]
            command.append("-VectraResume38=" + resume_stage)
            views = ["Restored38"] + ([f"Motion38_{i}" for i in range(8)] if resume_stage=="tim" else [])
    elif mode == "starter":
        command += ["-VectraFounderTest","-VectraStarterTest"]
        if rooms:
            command += ["-VectraRooms"]
        if turned_bench:
            command += ["-VectraTurnedBench"]
        if bench_keys:
            command += ["-VectraBenchKeys"]
        views = ["StarterHUD","StarterWorkshop","StarterEquipment","StarterDriver","StarterCable","ResearchBefore","ResearchAfter","StarterMail","StarterStore","StarterPlacement","StarterFreeBench","StarterMat","StarterBench","StarterGuide","StarterReflow","StarterPaste","StarterGrip","StarterRig","StarterWrist","StarterAux","StarterFirstSale","StarterReferral","StarterNora","StarterThanks"]
        if not rooms and not turned_bench and not drop:
            views += ["StarterNews"]
        if rooms:
            views += ["StarterBenchInstall", "StarterToolBlocked", "StarterWorktop", "StarterToolMove", "StarterLeftTools", "StarterPrinterBlocked", "StarterPrinterInstall", "StarterRoomSwap", "StarterBedroomPC", "StarterFrontBench", "StarterRoomPrint", "StarterRoomMonitor"]
        if turned_bench:
            views += ["StarterTurnedMonitor", "StarterLeads30", "StarterLeads60", "StarterLeads77"]
        if drop:
            command += ["-VectraDrop"]
            views = ["CombinedDrop"]
        if night_drive:
            command.remove("-nosound")
            command += ["-VectraNightDrive47", "-NonRealtimeAudio", "-forcelogflush"]
            views = ["JulesCall47", "JulesMail47", "JulesAir47"]
    elif mode == "founder":
        command += ["-VectraFounderTest"]
        views = ["Creator","StudioNext","Referrals","PairRun","PairPaid","PairAdvance","BrandedCard","BrandedTest"]
    elif mode == "neighborhood":
        command += ["-VectraNeighborhoodTest"]
        views = "Fridge Tin Bowl Visitor Supper Apple OrangeJuice FridgeAfter TabbyGuest TabbyOffer TabbyName TabbyHome Sparkling Condensation TabbyPantry TabbyRest TabbyPet".split()
    elif mode == "life":
        command += ["-VectraLifeTest"]
        views = ["BeanPour", "Docked", "Beans", "Tank", "Espresso", "Packet", "Noodles", "Bird", "Coffee", "SofaEspresso", "Water", "Boil", "Ramen", "ShelfWater", "Gate", "Court", "Shot", "Basket", "Garden", "Rain", "Night", "Calendar", "Morning", "Heat", "Winter"]
        if brunch:
            command += ["-VectraBrunch"]
            views = ["BrunchBurntCheese","BrunchGrilledCheese","BrunchPancakes","BrunchBaconAndEggs"]
        if breakfast:
            command += ["-VectraBreakfast"]
            views = ["CoffeeDials","CoffeePour","ToastFlip","ToastBurn","ToastReady"]
        if court_tour:
            command += ["-VectraCourtTour"]
            views = ["CourtWorldMarker", "CourtWorldResult", "CourtNight", "CourtStreakBoard"]
        if court:
            command += ["-VectraCourt"]
            views = ["FreeThrows", "FreeResult"]
        if bowl:
            command += ["-VectraBowl"]
            views += ["TrayEspresso", "MealDelivery", "SofaRamen", "SofaNews", "SofaBite", "RamenPaused", "EmptyBowl"]
        if chili:
            command += ["-VectraChili"]
            views += ["ChiliPour", "ChiliBowl"]
            if bowl:
                views += ["QuizDinner", "QuizReturn", "EggLift", "EggBowl"]
    elif outdoor:
        command += ["-VectraWalkTest", "-VectraOutdoor"]
        views = ["OutdoorBird", "OutdoorCourt", "OutdoorGarden"]
        if material_review and mode=="outdoor":
            command += ["-VectraMaterialReview"]
            views.extend(["MaterialSky","MaterialLeaves","MaterialGrass","MaterialGround"])
        if mode=="outdooraudio":
            command.remove("-nosound")
            command+=["-NonRealtimeAudio", "-forcelogflush"]
    elif order:
        views = ["Desk", "Tilt", "Dragging", "Chip", "Benchmark", "Result", "History", "Compare", "Recalled", "Packed", "Printed", "Staged", "Scheduled", "Receipt"]
        views += ["LabelPreview", "LabelInHand", "Sealed", "MarketHistory", "UnpaidCash", "PaidCash"]
        if mode == "order":
            views.insert(0, "Opening")
        command += ["-VectraOrderTest"]
        if mode == "skip":
            command += ["-VectraSkip"]
    elif walking:
        command += ["-VectraWalkTest"]
        views = ["Terminal", "EmptyOrders", "Inbox", "Retailer", "Supplier", "Cart", "WalkOffice", "Delivery", "OpenBox",
                 "Piece", "MemoryTray", "Stock", "Carry", "Doorway", "WalkLab", "Bare", "Chips", "Memory", "Reflow", "Thermal", "Bench",
                 "OnFootResult", "CarryCard", "Packed", "Returned", "Printed", "Labelled", "Staged", "Scheduled",
                 "Market", "Receipt", "Chair", "Wayfinding", "Settings", "SettingsKeys", "Radio", "Apartment", "Window", "Balcony", "Break", "Bedroom", "Kitchen"]
        views += ["LabelInHand", "Sealed", "Collected", "Received", "Inhale", "Exhale", "Jon", "Standing", "Fasten", "TestLog", "BuyerReply", "NextOrder", "Processing", "Dispatched", "OutForDelivery", "Delivered", "LabelPreview", "RadioNews"]
    elif rendered:
        command += ["-VectraRenderTest", "-VectraRealBenchmark"]
    if profiling:
        views = []
        command += ["-VectraGlassProfile" if monitor else "-VectraProfile"]
    shots = [profile / "Saved" / f"{view}.png" for view in views]
    if rendered:
        for path in shots:
            path.unlink(missing_ok=True)
        width, height = (1920, 1080) if profiling else (1600, 900)
        if arrival or monitor or mode in ("home","founder"):
            width, height = 1920, 1080
        if uhd:
            width, height = 3840, 2160
        if res:
            width, height = map(int,res.split("x"))
        settings = "t.MaxFPS 0,r.VSync 0" if profiling else "t.MaxFPS 45"
        if arrival or mode=="craft":
            settings="t.MaxFPS 0"
        if profiling:
            settings+=",r.DynamicRes.OperationMode"
        if mode=="outdoorprofile":
            if quality_ssr:
                print("Custom comparison: Quality with screen-space reflections only")
        if mode.startswith("graphics"):
            settings="r.VSync 0"
        print(f"{name} | offscreen {width}x{height} | {scale}% render scale | preset {preset}", flush=True)
        command += ["-d3d12", "-RenderOffscreen", "-windowed", "-ForceRes", f"-ResX={width}", f"-ResY={height}",
                    "-NoScreenMessages", "-NoShaderWorker", VIEWPORT_LOG, f"-ExecCmds={settings},{NATIVE_SCALE}"]
    elif not audio:
        command.extend(["-nullrhi", "-VectraSmoke"])
    try:
        with log.with_suffix(".console.txt").open("wb") as out:
            result = subprocess.run(command, cwd=ROOT, env=tool_environment(), timeout=480, stdout=out, stderr=subprocess.STDOUT)
    except subprocess.TimeoutExpired:
        print(f"Test timed out. See {log}")
        return 1
    report = log.read_text(encoding="utf-8-sig", errors="replace") if log.exists() else ""
    for unwanted in ("LogRuntimeTelemetry: Recording", "LogStudioTelemetry: Started",
                     "LogEOSShared: FEOSSDKManager::Initialize", "LogModelContextProtocol: Registered",
                     "LogAnalytics: Created an analytics provider"):
        if unwanted in report:
            print(f"Unexpected service in local run ({unwanted}). See {log}")
            return 1
    marker = "ORDER" if order else "WALK" if walking else name.upper()
    if arrival:
        marker="ARRIVAL"
        if f"VECTRA_FOUNDER_ROUTE_PASS quick={int(mode=='workfirst')}" not in report:
            print(f"Missing founder route result. See {log}")
            return 1
        if f"VECTRA_ARRIVAL_PASS workFirst={int(mode=='workfirst')}" not in report:
            print(f"Missing moving-day route result. See {log}")
            return 1
    if outdoor:
        marker = "OUTDOOR"
    elif monitor:
        marker = "MONITOR"
    elif mode == "kitchen":
        marker = "LIFE_AUDIO"
    elif mode == "garden":
        marker = "GARDEN_AUDIO"
    if (mode == "savewrite" and "VECTRA_SECONDSPIN_SAVE_PASS" not in report) or (second_spin and "VECTRA_SECONDSPIN_PASS" not in report):
        print(f"Missing SecondSpin check in {log}")
        return 1
    if mode == "saveread" and "VECTRA_BREAKFAST_RESTART_PASS" not in report:
        print(f"Breakfast restart check missing from {log}")
        return 1
    if mode == "saveread" and "VECTRA_STUDIO_RESTART_PASS" not in report:
        print(f"Studio restart check missing from {log}")
        return 1
    if mode == "savewrite" and not all(tag in report for tag in (
            "VECTRA_RAIL_SAVE_PASS", "VECTRA_RECIPE_SAVE_PASS", "VECTRA_ALBUM_SAVE_PASS", "VECTRA_APARTMENT_SAVE_PASS", "VECTRA_BOND_SAVE_PASS", "VECTRA_SEATS_SAVE_PASS",
            "VECTRA_DESK_SAVE_PASS", "VECTRA_ROOM_SAVE_PASS", "VECTRA_PRINTER_SAVE_PASS",
            "VECTRA_WORKTOP_SAVE_PASS", "VECTRA_PLANT_SAVE_PASS", "VECTRA_PRESET_SAVE_PASS",
            "VECTRA_ARCADE_SAVE_PASS", "VECTRA_BREAKFAST_SAVE_PASS", "VECTRA_EGG_SAVE_PASS", "VECTRA_COURT_SAVE_PASS",
            "VECTRA_CONSOLE_SAVE_PASS", "VECTRA_PLACEMENT_SAVE_PASS", "VECTRA_SETUP_SAVE_PASS", "VECTRA_PAD_SAVE_PASS")):
        print(f"Placement, arcade, assembly or migration check missing from {log}")
        return 1
    if mode == "kitchen" and ("Court recording ready (48000 Hz)" if
            (ROOT / "Content/WorkshopAudio/Airwaves.pcm").exists() else "Court recording ready (24000 Hz)") not in report:
        print("Court recording was not loaded")
        return 1
    if mode=="acoustics" and any(key not in report for key in ("VECTRA_LABEL_PRESS_PASS", "VECTRA_CONTACT_PAUSE_PASS", "VECTRA_PRINTER_PAUSE_PASS", "VECTRA_BITE_PAUSE_PASS", "VECTRA_FILL_PAUSE_PASS")):
        raise SystemExit("Missing interrupted contact playback checks")
    if mode=="acoustics" and "VECTRA_WORKTOP_AUDIO_PASS" not in report:
        raise SystemExit("Worktop contact playback was not verified")
    if mode=="acoustics" and "VECTRA_PRINTER_MOVE_PASS" not in report:
        print("Printer relocation was not verified")
        return 1
    if mode=="radio" and "VECTRA_RADIO_MOVE_PASS" not in report:
        print("Radio cabinet relocation was not verified")
        return 1
    if mode=="outdooraudio" and "VECTRA_ROUTE_RADIO 1" not in report:
        print("Outdoor sound test did not start the radio")
        return 1
    if rain and report.count("VECTRA_ROUTE_RAIN 1.00 damp=1.00") != 26:
        print("Rain and wet ground were not verified throughout the route")
        return 1
    if outdoor and report.count("VECTRA_OUTDOOR_STEP") != 26:
        print("Incomplete outdoor run",report.count("VECTRA_OUTDOOR_STEP"))
        for line in report.splitlines():
            if "path failed" in line: print(line[:240])
        return 1
    if no_reflex:
        tests = re.findall(r"VECTRA_REFLEX_TEST request=(\d+) available=(\d+) active=(\d+)", report)
        fallback_ok = (tests == [(key, "0", "0") for key in "01201"] if mode == "graphics"
                       else "VECTRA_REFLEX_RESTORED active=0 " in report)
        if not fallback_ok:
            print(f"Reflex fallback check failed in {log}")
            return 1
    if "REALISM_OVERRIDE " in report or "Missing graphics control" in report:
        print(f"Graphics control mismatch in {log}")
        return 1
    if brunch and "VECTRA_BRUNCH_PASS" not in report:
        print(f"Missing brunch check in {log}")
        return 1
    if breakfast and "VECTRA_BREAKFAST_PASS" not in report:
        print(f"Missing breakfast check in {log}")
        return 1
    if night_drive and "VECTRA_NIGHT_DRIVE_PASS" not in report:
        print(f"Missing Jules route in {log}")
        return 1
    if mode=="starter" and not (rooms or turned_bench or drop or night_drive) and "VECTRA_LOCAL_MAKER_PASS" not in report:
        print(f"Missing local maker broadcast in {log}")
        return 1
    if mode=="starter" and not (drop or night_drive) and "VECTRA_FIRST_REFERRAL_PASS" not in report:
        print(f"Missing first referral check in {log}")
        return 1
    if court_tour and "VECTRA_COURT_TOUR_PASS" not in report:
        raise RuntimeError("Court tour checks did not pass")
    if court and "VECTRA_COURT_PASS" not in report:
        raise RuntimeError("Free throw checks did not pass")
    if bowl and "VECTRA_BOWL_PASS" not in report:
        print(f"Missing seated meal check in {log}")
        return 1
    if mode in ("albumwrite", "albumread"):
        photos = list((profile / "Saved" / "Photos").glob("CherryHill-*.png"))
        film = list((profile / "Saved" / "SaveGamesQA").rglob("*.film"))
        if mode=="albumwrite" and (photos or len(film)!=2):
            print("Expected two album frames and zero PNG exports before restart")
            return 1
        if mode=="albumread" and (film or len(photos)!=1 or png_resolution(photos[0])!=(1280,720)):
            print("Expected one independent PNG and no unreferenced frames after final removal")
            return 1
    if after_hours:
        photos = list((profile / "Saved" / "Photos").glob("CherryHill-*.png"))
        if len(photos) != 1 or png_resolution(photos[0]) != (1280, 720):
            print(f"Expected a single 1280x720 album export. See {log}")
            return 1
        print(f"Verified album export {photos[0]}")
    if (plants and "VECTRA_PLANTS_PASS" not in report) or (after_hours and "VECTRA_AFTERHOURS_PASS" not in report):
        print(f"Missing apartment check in {log}")
        return 1
    if desk and "VECTRA_DESK_PASS" not in report:
        print(f"Missing office check in {log}")
        return 1
    if rail and "VECTRA_RAIL_PASS" not in report:
        print(f"Missing rail checks in {log}")
        return 1
    if sky and "VECTRA_SKY_PASS" not in report:
        print(f"Missing sky checks in {log}")
        return 1
    if radar and "VECTRA_RADAR_PASS" not in report:
        print(f"Missing radar checks in {log}")
        return 1
    if chip_lab and "VECTRA_CHIP_LAB_PASS" not in report:
        print(f"Missing Chip Lab check in {log}")
        return 1
    if seats and "VECTRA_SEATING_PASS" not in report:
        print(f"Missing furniture check in {log}")
        return 1
    if drop and "VECTRA_DROP_PASS" not in report:
        print(f"Missing combined delivery check in {log}")
        return 1
    if rooms and "VECTRA_ROOMS_PASS" not in report:
        print(f"Missing loaded room swap check in {log}")
        return 1
    if turned_bench and "VECTRA_TURNED_BENCH_PASS" not in report:
        print(f"Missing angled workstation check in {log}")
        return 1
    if bench_keys and "VECTRA_KEYBOARD_PASS" not in report:
        print(f"Keyboard pass not confirmed. See {log}")
        return 1
    if mode=="savewrite" and "VECTRA_FOUNDER_SAVE_PASS" not in report:
        print(f"Missing founder migration and recovery result. See {log}")
        return 1
    passed=f"VECTRA_{marker}_PASS" in report
    if resume_stage:
        passed="VECTRA_RESUME38_PASS" in report and f"QA38 restore {resume_stage} ok=1" in report
        if resume_stage=="approval" and os.environ.get("VECTRA_GARAGE_MIX45")=="1":
            passed = passed and "VECTRA_GARAGE_MIX45 recorded=1" in report
            verify_floor45(profile)
        if resume_stage=="tim":
            passed = passed and "QA38 stroke ok=1" in report and "QA38 pads ok=1" in report
        for line in report.splitlines():
            if "QA38 " in line:
                print(line.split("QA38 ",1)[1])
    elif record_stages:
        passed = "VECTRA_POWER37_PASS" in report and all(
            f"QA38 recorded {name38}\n" in report and (profile / "Saved/SaveGamesQA" / (name38+".stage")).is_file()
            for name38 in STAGES38)
        print("Checkpoint run",profile.name)
    elif mode=="craft" and os.environ.get("VECTRA_POWER37")=="1":
        passed="VECTRA_POWER37_PASS" in report
    elif mode=="craft":
        passed=all(item in report for item in ("CRAFT_QA STARTER_PASS 1", "CRAFT_QA RESULT 1",
            "CRAFT_QA earned 24 net 108 cash 461", "CRAFT_QA TUNED score=12150 marks=255 premium=54"))
    if result.returncode or not passed or "LogEnhancedInput: Error:" in report or "Ensure condition failed" in report or "Save path failed" in report or "Starter path failed" in report:
        for line in report.splitlines():
            if "path failed" in line or "Save file check failed" in line or "Ensure condition failed" in line:
                print(line[:240])
        print(f"Test failed. See {log}")
        return 1
    if rendered:
        if "Non-Nanite Marking Job Queue overflow" in report:
            print(f"Virtual shadow map queue overflow. See {log}")
            return 1
        shadow = re.findall(rf'{re.escape(SHADOW_PATH)}\s*=\s*"(\d+)"', report, re.IGNORECASE)
        if not shadow or shadow[-1] != "0":
            print(f"Expected tiled directional shadows. Check {SHADOW_PATH} in {log}")
            return 1
        logged = logged_resolution(report)
        if logged != (width, height):
            print(f"Expected {width}x{height}, UE logged {logged}. See {log}")
            return 1
        for cvar in ("r.ScreenPercentage", "r.SecondaryScreenPercentage.GameViewport"):
            values = re.findall(rf'{re.escape(cvar)}\s*=\s*"([\d.]+)"', report, re.IGNORECASE)
            if not values or float(values[0]) != (scale if cvar == "r.ScreenPercentage" else 100):
                print(f"Could not confirm initial {cvar}. See {log}")
                return 1
        print(f"UE confirmed {width}x{height}, initial primary {scale}%, secondary 100%.")
        for shot in shots:
            actual = png_resolution(shot)
            if actual != (width, height):
                print(f"Expected a {width}x{height} PNG, got {actual} for {shot}")
                return 1
            print(shot)
    if audio:
        if mode == "audio":
            if report.count("VECTRA_FOOTSTEPS40_CAPTURE") != 1:
                raise ValueError("Missing isolated outdoor step recording")
            verify_steps40(profile)
        if mode == "audio" and os.environ.get("VECTRA_TEST_FALLBACK") == "1" and "Private hardware bank ready" in report:
            raise ValueError("Private hardware bank unexpectedly active")
        if "Workshop audio bank missing" in report:
            print("Workshop sound assets unavailable")
            return 1
        if mode == "acoustics":
            recorded = {name for name, n in re.findall(r"ENV_AUDIO source=(\w+) samples=(\d+)", report) if int(n)}
            if recorded != {"Room", "Wind", "Rain", "DeskFan"}:
                raise ValueError(f"Unconfirmed environment recordings: {sorted(recorded)}")
            verify_acoustics_mix(profile, has_draw="VECTRA_BREAK_DRAW_LOADED" in report)
        else:
            {"audio": verify_mix, "kitchen": verify_apartment_mix, "garden": verify_garden_mix,
             "fan": verify_fan_mix, "radio": verify_radio_mix}[mode](profile)
    if mode=="outdoorprofile" and not outdoor_settings_match(report,preset,scale,quality_ssr):
        print(f"Could not verify active preset or uncapped capture. See {log}")
        return 1
    if profiling and report_performance(profile, width, height, monitor, scale, outdoor):
        return 1
    if record_stages:
        seal_recording(profile.name)
    print(f"PASS - VECTRA {name.lower()} test. See {log}")
    return 0


def interrupted_play(path):
    """Look for a solo session with no clean shutdown before UE rotates its log."""
    try:
        with path.open("rb") as stream:
            size = stream.seek(0, os.SEEK_END)
            stream.seek(max(0, size - 262144))
            tail = stream.read()
            if any(x in tail for x in (b"LogExit: Exiting.", b"Log file closed,", b"VECTRA_PLAY_ENDED")):
                return False
            if size > 262144:
                # A long, busy session can push the last transition out of the tail.
                stream.seek(0)
                if b"VECTRA_PLAY_STARTED" in stream.read(min(size, 2097152)):
                    return True
            return any(x in tail for x in (b"VECTRA_AREA ", b"REALISM_GRAPHICS ", b"VECTRA_PLAY_STARTED"))
    except OSError:
        return False


def game_resolution(windowed=False):
    """Read the current primary display in physical pixels, including at 150% scaling."""
    if windowed:
        return "-Res=0x0w"
    try:
        user = ctypes.WinDLL("user32", use_last_error=True)
        set_context = user.SetThreadDpiAwarenessContext
        set_context.argtypes = [ctypes.c_void_p]
        set_context.restype = ctypes.c_void_p
        previous = set_context(-4)  # DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2
        if previous:
            try:
                width, height = user.GetSystemMetrics(0), user.GetSystemMetrics(1)
                if width > 0 and height > 0:
                    return f"-Res={width}x{height}wf"
            finally:
                set_context(previous)
    except (AttributeError, OSError):
        pass
    # Let the engine size its own fullscreen window on older Windows versions.
    return "-Res=0x0wf"


STAGES38 = "arrival order unbox mat pads paste cooler power fault shipping approval offers stencil memory cables benchmark tuned tim".split()


def stage_folder(run):
    if not run or not re.fullmatch(r"Run-[A-Za-z0-9_-]+",run):
        raise ValueError("Expected the original Run-... directory name")
    root = (ROOT / "Saved/CraftProfile").resolve()
    folder = root / run / "Saved/SaveGamesQA"
    if folder.resolve() != folder or not folder.is_dir():
        raise ValueError("Select a local CraftProfile QA run")
    return folder


def stage_data(folder, name):
    path = folder / (name + ".stage")
    if name not in STAGES38 or path.resolve() != path or not 0 < path.stat().st_size <= 524288:
        raise ValueError("Invalid stage file")
    return path.read_bytes()


def verify_recording(run):
    folder = stage_folder(run)
    log = folder.parent.parent / "VectraCraft.log"
    if log.resolve() != log:
        raise ValueError("Redirected recording")
    text = log.read_text(encoding="utf-8-sig")
    if ("-VectraRecord38" not in text or "VECTRA_POWER37_PASS" not in text or
            re.findall(r"QA38 recorded (\w+)", text)!=STAGES38 or
            re.search(r"Fatal error|Ensure condition failed|: Error:", text) or
            "Log file closed," not in text):
        raise ValueError("Incomplete checkpoint run")
    return folder


def seal_recording(run):
    folder = verify_recording(run)
    digests = {name: hashlib.sha256(stage_data(folder, name)).hexdigest() for name in STAGES38}
    if len(set(digests.values())) != len(STAGES38):
        raise ValueError("Two checkpoints are identical")
    with (folder/"stages.json").open("x",encoding="utf-8") as f:
        json.dump(dict(run=run, hashes=digests),f,indent=2)


def verified_stage(run, name):
    folder = verify_recording(run)
    index = folder / "stages.json"
    if index.resolve()!=index or index.stat().st_size>8192:
        raise ValueError("Invalid checkpoint index")
    seal = json.loads(index.read_text(encoding="utf-8"))
    data = stage_data(folder,name)
    if (not isinstance(seal,dict) or seal.get("run")!=run or not isinstance(seal.get("hashes"),dict)
            or seal["hashes"].get(name)!=hashlib.sha256(data).hexdigest()):
        raise ValueError("Wrong or modified checkpoint")
    return data


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    checks = ("arrival","craft","album","outdooraudio","outdoor","outdoorprofile","graphics","smoke", "audio", "render", "order", "skip", "profile", "walk", "walkprofile", "saves", "life", "home", "founder", "starter", "neighborhood", "resume", "monitor", "glass", "kitchen", "garden", "fan", "acoustics", "radio", "monitorprofile", "glassprofile")
    parser.add_argument("mode", choices=("editor", "play", "lab", "build", "check", *checks))
    parser.add_argument("--engine", default=os.environ.get("UE_ROOT"), help="Path to UE_5.9")
    parser.add_argument("--workspace", action="store_true", help="Use project-local build caches for UE 5.9")
    parser.add_argument("--no-build", action="store_true", help="Run QA only with an up-to-date editor module")
    parser.add_argument("--windowed", action="store_true", help="Fit play or lab in a window on this display")
    parser.add_argument("--uhd", action="store_true", help="Run a rendered check or profile offscreen at 3840x2160")
    parser.add_argument("--preset",choices=PRESETS,default="balanced",help="Rendering preset for isolated tests")
    parser.add_argument("--material-review",action="store_true",help="Include close-ups on the outdoor route")
    parser.add_argument("--rain",action="store_true",help="Use peak spring rain for isolated outdoor QA")
    parser.add_argument("--no-reflex", action="store_true", help="Simulate an unavailable Reflex provider in isolated graphics QA")
    parser.add_argument("--quality-ssr",action="store_true",help="Outdoor profile only: isolate reflection cost on Quality")
    parser.add_argument("--scale",type=int,choices=(50,67,83,100),default=100,help="3D scale for isolated tests")
    parser.add_argument("--res",choices=["1280x720","1920x1080","2560x1440","3840x2160"],help="Offscreen test viewport")
    parser.add_argument("--brunch",action="store_true",help="Check skillet selection, timed cooking and returning to a plate")
    parser.add_argument("--breakfast",action="store_true",help="Check coffee dials, breakfast, and burn recovery")
    parser.add_argument("--bowl",action="store_true",help="Carry and interrupt a sofa meal in Life")
    parser.add_argument("--night-drive",action="store_true",help="Check the private Jules call, letter, quiet delivery and radio")
    parser.add_argument("--drop",action="store_true",help="Check simultaneous deliveries and reloads")
    parser.add_argument("--plants",action="store_true",help="Check movable plants, saved layouts and watering")
    parser.add_argument("--second-spin", action="store_true", help="Check a used lamp and simultaneous parts delivery")
    parser.add_argument("--after-hours",action="store_true",help="Exercise cartridges at the PC and sofa")
    parser.add_argument("--desk",action="store_true",help="Check rotated home desk and attachments")
    parser.add_argument("--rail",action="store_true",help="Outdoor instruments, clamp positions and sash detents")
    parser.add_argument("--sky",action="store_true",help="Balcony telescope and meteor photographs")
    parser.add_argument("--radar",action="store_true",help="Forecast and calendar, TV stand or --uhd wall mount")
    parser.add_argument("--chip-lab",action="store_true",help="Check Chip Lab on the sofa, stand and keyboard by default, wall and wheel with --uhd")
    parser.add_argument("--seats",action="store_true",help="Run focused furniture and TV checks in Home")
    parser.add_argument("--court-tour", action="store_true", help="Test court challenges, night lighting and ball selection in Life")
    parser.add_argument("--court", action="store_true", help="Run the free throw challenge in Life")
    parser.add_argument("--chili", action="store_true", help="Serve ramen with the chili sachet in life")
    parser.add_argument("--rooms",action="store_true",help="Exchange occupied stations during starter assembly")
    parser.add_argument("--turned-bench", action="store_true", help="Test a 37 degree loaded workstation in starter")
    parser.add_argument("--bench-keys", action="store_true", help="Exercise the keyboard path through all manual starter tools")
    sprint = parser.add_mutually_exclusive_group()
    sprint.add_argument("--record-stages",action="store_true",help="Full solo QA with validated stage saves")
    sprint.add_argument("--resume-stage",choices=STAGES38,help="Open a QA checkpoint in a fresh offscreen profile")
    parser.add_argument("--stage-run",help="Source Run-... name under Saved/CraftProfile")
    args = parser.parse_args()
    if bool(args.resume_stage)!=bool(args.stage_run) or ((args.record_stages or args.resume_stage) and args.mode!="craft"):
        parser.error("Checkpoint options require craft, --resume-stage requires --stage-run")
    if args.rail and (args.mode!="home" or any((args.sky,args.radar,args.chip_lab,args.seats,args.desk,args.plants,args.second_spin,args.after_hours,args.rooms,args.drop))):
        parser.error("--rail is a separate home route")
    if args.sky and (args.mode!="home" or any((args.radar,args.chip_lab,args.seats,args.desk,args.plants,args.second_spin,args.after_hours,args.rooms,args.drop))):
        parser.error("--sky is a separate home route")
    if args.radar and (args.mode!="home" or any((args.chip_lab,args.seats,args.desk,args.plants,args.second_spin,args.after_hours))):
        parser.error("--radar is a separate home route")
    if args.chip_lab and (args.mode!="home" or any((args.seats,args.desk,args.plants,args.second_spin,args.after_hours))):
        parser.error("--chip-lab is a separate home route")
    if args.brunch and (args.mode!="life" or args.court_tour or args.court or args.bowl or args.chili or args.breakfast or args.seats):
        parser.error("--brunch is a separate life route")
    if args.court_tour and (args.mode!="life" or args.court or args.bowl or args.chili or args.breakfast):
        parser.error("--court-tour is a separate life route")
    if args.breakfast and (args.mode!="life" or args.court or args.bowl or args.chili):
        parser.error("--breakfast is a separate life route")
    if args.bowl and args.mode!="life":
        parser.error("--bowl requires life")
    if args.rooms and (args.mode!="starter" or args.turned_bench or args.drop):
        parser.error("--rooms is a separate starter route")
    if args.night_drive and (args.mode!="starter" or args.turned_bench or args.bench_keys or args.drop or args.rooms):
        parser.error("--night-drive is a separate starter route")
    if args.drop and (args.mode!="starter" or args.turned_bench or args.bench_keys):
        parser.error("--drop is a separate starter route")
    if (args.plants or args.after_hours or args.second_spin) and (args.mode!="home" or sum((args.desk,args.seats,args.plants,args.after_hours,args.second_spin))!=1):
        parser.error("Use --plants, --after-hours or --second-spin alone with home")
    if args.desk and (args.mode!="home" or args.seats):
        parser.error("--desk is a separate home route")
    if args.seats and args.mode!="home":
        parser.error("--seats requires home")
    if args.court and (args.mode!="life" or args.bowl or args.chili):
        parser.error("--court is a separate life route")
    if args.chili and args.mode!="life":
        parser.error("--chili requires life")
    if args.turned_bench and args.mode!="starter":
        parser.error("--turned-bench requires starter")
    if args.bench_keys and args.mode!="starter":
        parser.error("--bench-keys requires starter")
    if args.no_reflex and args.mode != "graphics":
        parser.error("--no-reflex requires graphics")
    if args.rain and args.mode not in ("outdoor","outdoorprofile","outdooraudio"):
        parser.error("--rain requires outdoor, outdooraudio or outdoorprofile")
    if args.quality_ssr and (args.mode!="outdoorprofile" or args.preset!="quality"):
        parser.error("--quality-ssr requires outdoorprofile --preset quality")
    if args.no_build and args.mode not in checks:
        parser.error("--no-build is only for automated checks")
    if args.windowed and args.mode not in ("play", "lab"):
        parser.error("--windowed is available for play and lab")
    if args.uhd and (args.mode not in checks or args.mode in ("smoke", "audio", "kitchen", "garden", "fan", "acoustics", "radio")):
        parser.error("--uhd requires a rendered check or profile")
    version = read(PROJECT)["EngineAssociation"]
    base = find_engine(version, args.engine)
    if not base:
        print(f"Unreal Engine {version} is missing or still installing. Open Epic and install UE {version} for Windows.")
        print("For a custom installation, use --engine followed by the engine folder.")
        return 2
    if args.mode == "check":
        print("Editor module:", "ready" if built_module_is_current(base) else "build required")
        return 0
    if args.mode in ("build", "editor") or not built_module_is_current(base):
        if args.no_build:
            print("QA stopped. Build the current module first with python Tools\\Vectra.py build --workspace.")
            return 2
        options = workspace_build_options() if args.workspace else []
        command = [base / "Build/BatchFiles/Build.bat", "VectraEditor", "Win64",
                   "Development", f"-Project={PROJECT}", "-WaitMutex", "-NoHotReloadFromIDE", *options]
        code = subprocess.run(command, cwd=ROOT, env=tool_environment()).returncode
        if code or args.mode == "build":
            return code
    if args.mode in checks:
        if args.workspace:
            workspace_environment()
        return test_lab(base, args.mode, args.uhd,record_stages=args.record_stages,resume_stage=args.resume_stage,stage_run=args.stage_run,preset=PRESETS[args.preset],scale=args.scale,
                        res=args.res,quality_ssr=args.quality_ssr,rain=args.rain,no_reflex=args.no_reflex,material_review=args.material_review,bench_keys=args.bench_keys,turned_bench=args.turned_bench,chili=args.chili,bowl=args.bowl,seats=args.seats,court=args.court,desk=args.desk,drop=args.drop,rooms=args.rooms,plants=args.plants,after_hours=args.after_hours,breakfast=args.breakfast,second_spin=args.second_spin,court_tour=args.court_tour,brunch=args.brunch,chip_lab=args.chip_lab,radar=args.radar,sky=args.sky,rail=args.rail,night_drive=args.night_drive)
    launch = [base / "Binaries/Win64/UnrealEditor.exe", PROJECT]
    if args.mode in ("play", "lab"):
        launch += SOLO_OPTIONS
        resolution = game_resolution(args.windowed)
        print(f"Game | {'windowed' if args.windowed else 'borderless fullscreen'} | {resolution} | player graphics settings", flush=True)
        launch += ["-game", resolution, VIEWPORT_LOG, f"-ExecCmds={NATIVE_SCALE}"]
        # Show the project's native Splash.png during regular startup only.
        if args.mode != "play" or not (ROOT / "Content/Splash/Splash.png").is_file():
            launch.append("-nosplash")
        if args.workspace:
            workspace_environment()
            profile = ROOT / "Saved/LiveReview"
            profile.mkdir(parents=True, exist_ok=True)
            launch += ["-unattended", "-NoP4", "-NoLiveCoding", "-NoTrace", "-NoZenAutoLaunch",
                       "-d3d12", "-NoCrashDialog", "-NoScreenMessages", "-NoShaderWorker",
                       "-DDC=(InstalledEnginePak,Local)", f"-LocalDataCachePath={ROOT / 'DerivedDataCache'}",
                       f"-UserDir={profile}", f"-abslog={ROOT / 'Saved/Logs/LivePlay.log'}"]
        else:
            profile = ROOT / "Saved/Player"
            if args.mode == "play" and interrupted_play(ROOT / "Saved/Logs/RealismPlayer.log"):
                launch.append("-VectraPreviousExit")
            profile.mkdir(parents=True, exist_ok=True)
            workspace_environment()
            launch += [f"-UserDir={profile}", "-NoLiveCoding", "-NoP4", "-d3d12", "-NoZenAutoLaunch",
                       "-NoTrace", "-NoShaderWorker", "-unattended", "-forcelogflush",
                       f"-abslog={ROOT / 'Saved/Logs/RealismPlayer.log'}",
                       "-DDC=(InstalledEnginePak,Local)", f"-LocalDataCachePath={ROOT / 'DerivedDataCache'}"]
        if args.mode == "lab":
            launch += ["-VectraLab"]
    process = subprocess.Popen(launch, cwd=ROOT, env=tool_environment())
    if args.workspace:
        return process.wait()
    return 0


if __name__ == "__main__":
    sys.exit(main())
