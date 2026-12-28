"""Optional DLSS settings experiment for a freshly synced RTXLab only.

RTXLab prepares these edits in memory before it creates a new directory.
This module never writes the active sources or a previous lab.
"""
from pathlib import Path


_GAME = Path(__file__).resolve().parents[1]

# An installed module or a registered CVar alone is not evidence of support.
# DLSSBlueprint exposes the provider's per-mode limits without private SDK APIs.
_SUPPORT = r'''    // Called from BeginPlay or settings, after PostEngineInit. Explicit
    // modes do not use screen dimensions. Auto mode would require them.
    bool LabDLSSScale(int32 Scale)
    {
        if(GIsEditor || !UDLSSLibrary::IsDLSSSupported()) return false;
        if(Scale==100) return UDLSSLibrary::IsDLSSModeSupported(UDLSSMode::DLAA);
        for(auto Mode : {UDLSSMode::UltraPerformance,UDLSSMode::Performance,UDLSSMode::Balanced,
                         UDLSSMode::Quality,UDLSSMode::UltraQuality})
        {
            bool Supported=false, Fixed=false;
            float Optimal=0.f, Low=0.f, High=0.f, Sharpness=0.f;
            UDLSSLibrary::GetDLSSModeInformation(Mode,FVector2D::ZeroVector,Supported,Optimal,
                Fixed,Low,High,Sharpness);
            // The provider accepts a 0.02 fraction tolerance. Use only the
            // half percentage point needed for rounded integer settings.
            if(Supported && Scale>=Low-.5f && Scale<=High+.5f) return true;
        }
        return false;
    }

'''

_APPLY = r'''    // Profile routes are owned by the launcher's ExecCmds. Do not
    // enable, disable or raise the priority of any NGX setting there.
    if(ApplyLimit)
    {
        const auto& Registry=IConsoleManager::Get();
        const auto* Enable=Registry.FindConsoleVariable(TEXT("r.NGX.DLSS.Enable"));
        const auto* Upscaler=Registry.FindConsoleVariable(TEXT("r.TemporalAA.Upscaler"));
        const auto* Denoiser=Registry.FindConsoleVariable(TEXT("r.NGX.DLSS.DenoiserMode"));
        const auto Matches=[&](const TCHAR* Name,int32 Expected)
        {
            const auto* Var=Registry.FindConsoleVariable(Name);
            return Var && FMath::IsNearlyEqual(Var->GetFloat(),float(Expected));
        };
        const bool OwnsSwitch=Enable && (Enable->GetFlags() & ECVF_SetByMask)<=uint32(ECVF_SetByGameOverride);
        bLabDLSS=OwnsSwitch && Upscaler && Upscaler->GetInt()!=0 && Denoiser && !Denoiser->GetInt() &&
            Matches(TEXT("r.ScreenPercentage"),Percent()) && Matches(TEXT("r.SecondaryScreenPercentage.GameViewport"),100) &&
            Matches(TEXT("r.DynamicRes.OperationMode"),0) && Matches(TEXT("r.TemporalAA.Upsampling"),1) &&
            LabDLSSScale(Percent());
        const bool Request=bLabDLSS && Temporal==3 && Matches(TEXT("r.AntiAliasingMethod"),4);
        if(OwnsSwitch) Set(TEXT("r.NGX.DLSS.Enable"),Request ? 1 : 0);
        const bool Enabled=bLabDLSS && UDLSSLibrary::IsDLSSEnabled();
        if(Temporal==3 && (!Request || !Enabled))
        {
            Temporal=0;
            Set(TEXT("r.AntiAliasingMethod"),AAMethod());
            bLabDLSS=false;
        }
        UE_LOG(LogTemp,Display,TEXT("RTX_LAB temporal=%d scale=%d available=%d enabled=%d"),
            Temporal,Percent(),int32(bLabDLSS),int32(Enabled));
    }
'''

_EDITS = {
    "Vectra.Build.cs": [
        ('"ImageCore" });', '"ImageCore", "DLSSBlueprint" });'),
    ],
    "RealismGraphics.h": [
        ("    int32 AAMethod() const", "    bool bLabDLSS=false;\n    int32 AAMethod() const"),
        ("Temporal==2 ? 4 :", "Temporal>=2 ? 4 :"),
    ],
    "RealismGraphics.cpp": [
        ('#include "RealismGraphics.h"', '#include "RealismGraphics.h"\n#include "DLSSLibrary.h"'),
        ('&FRealismGraphics::Temporal,2}', '&FRealismGraphics::Temporal,3}'),
        ("    struct FOption", _SUPPORT + "    struct FOption"),
        ('    Set(TEXT("r.MipMapLODBias")', _APPLY + '    Set(TEXT("r.MipMapLODBias")'),
    ],
    "GraphicsPlayback.cpp": [
        ("    Click(18.83f,852,382);", """    Click(18.74f,868,382);
    At(19.05f,[this,Verify](){
        Verify(Graphics.bLabDLSS && Graphics.Temporal==3,TEXT("select DLAA from the lab menu"));
    });
    Shot(19.08f,TEXT("LabDLAA.png"));
    Click(19.39f,756,382);"""),
        ("Click(19.24f,538,443);","Click(19.67f,538,443);"),
        ("Click(19.65f,518,504);","Click(19.91f,518,504);"),
        ("Click(20.07f,538,565);","Click(20.22f,538,565);"),
    ],
    "SettingsView.inl": [
        ('{TEXT("Anti-aliasing"),3,{TEXT("Auto"),TEXT("TAA"),TEXT("TSR")}',
         '{TEXT("Anti-aliasing"),4,{TEXT("Auto"),TEXT("TAA"),TEXT("TSR"),TEXT("DLSS")}'),
        ("return Index==8 ? Graphics.OutputChoices",
         "return Index==10 && !Graphics.bLabDLSS ? 3 : Index==8 ? Graphics.OutputChoices"),
        ("        const bool Override=!Known",
         '''        const bool NGXOn=Actual(TEXT("r.NGX.DLSS.Enable"),0)!=0;
        const bool LabActive=NGXOn && Graphics.bLabDLSS && Graphics.Temporal==3 &&
            Actual(TEXT("r.TemporalAA.Upscaler"),0)!=0 && Actual(TEXT("r.TemporalAA.Upsampling"),0)!=0 &&
            Actual(TEXT("r.NGX.DLSS.DenoiserMode"),-1)==0;
        const bool Override=(NGXOn || Graphics.Temporal==3)!=LabActive || !Known'''),
        ("const TCHAR* AAName=ActiveAA==4", '''const TCHAR* AAName=LabActive ? (Primary==100 ? TEXT("DLAA") : TEXT("DLSS")) :
            ActiveAA==4'''),
        ("        else if(HelpRow==23 && HelpColumn==0)", '''        else if(HelpRow==10 && HelpColumn==3)
        {
            Tip=TEXT("DLSS scales up the game view.");
            Detail=TEXT("100% uses native DLAA.");
        }
        else if(HelpRow==23 && HelpColumn==0)'''),
    ],
}


def play_edits():
    """Full solo build in RenderingLab. No shared save or copied audio pages."""
    edits = {name: list(changes) for name, changes in _EDITS.items()}
    # The capability of the two buttons must survive manual 83% (TSR) mode.
    # The explicit Nvidia choices control scale as well as reconstruction.
    apply = _APPLY.replace("LabDLSSScale(Percent());", """LabDLSSScale(67) && LabDLSSScale(100) &&
            !FParse::Param(FCommandLine::Get(),TEXT("RTXForceFallback"));""").replace(
        "Temporal==3 && Matches", "Temporal==3 && LabDLSSScale(Percent()) && Matches"
    ).replace("            bLabDLSS=false;", """            if(OwnsSwitch) Set(TEXT("r.NGX.DLSS.Enable"),0);
            UE_LOG(LogTemp,Warning,TEXT("RTX_PLAY_FALLBACK automatic anti-aliasing restored"));""")
    anchor = '    Set(TEXT("r.MipMapLODBias")'
    edits["RealismGraphics.cpp"][-1] = (anchor, apply + anchor)
    # Otherwise the 67% button also doubles shadow rays, increases the Lumen
    # trace grid and restores full-resolution reflections. Match DLAA's budget
    # without changing the legacy settings for scaled TAA or TSR.
    edits["RealismGraphics.cpp"].append((
        "const bool NativeQuality=Preset==2 && Percent()==100;",
        "const bool NativeQuality=Preset==2 && (Percent()==100 || Temporal==3);"))
    edits["VectraLab.cpp"] = [
        ('            Graphics.Read(GGameUserSettingsIni);',
         '''            // Fresh RTX profiles open at native Quality with DLAA. Respect saved choices.
            Graphics.SelectPreset(2);
            Graphics.Temporal=3;
            Graphics.Read(GGameUserSettingsIni);'''),
        ('        Graphics.Configure(!bAutomated || FParse::Param(FCommandLine::Get(),TEXT("VectraGraphicsTest")));',
         '''        const bool bRTXRoute=bAutomated && FParse::Param(FCommandLine::Get(),TEXT("RTXPlayTest")) &&
            !RestoreDisplay && !FParse::Param(FCommandLine::Get(),TEXT("VectraGraphicsTest"));
        if(bRTXRoute) { Graphics.Temporal=3; Graphics.FrameLimit=4; }
        Graphics.Configure(bRTXRoute || !bAutomated || FParse::Param(FCommandLine::Get(),TEXT("VectraGraphicsTest")));'''),
        ('                UE_LOG(LogTemp,Display,TEXT("VECTRA_PLAY_STARTED"));',
         '''                UE_LOG(LogTemp,Display,TEXT("VECTRA_PLAY_STARTED"));
                if(FParse::Param(FCommandLine::Get(),TEXT("RTXPlayTitleQA")) &&
                   FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
                {
                    FTimerHandle TitleCheck;
                    GetWorld()->GetTimerManager().SetTimer(TitleCheck,FTimerDelegate::CreateWeakLambda(this,[this](){
                        UE_LOG(LogTemp,Display,TEXT("RTX_PLAY_TITLE temporal=%d scale=%d title=%d"),
                            Graphics.Temporal,Graphics.Percent(),int32(bTitle));
                        FPlatformMisc::RequestExit(false);
                    }),3.f,false);
                }''')]
    # Progression may change geometry and lighting. Do not let it silently
    # change the input extent negotiated with NGX.
    edits["FirstOrderScreen.cpp"] = [
        ("TargetPct=Graphics.bEvolution && !bTitle ?", "TargetPct=Graphics.bEvolution && !bTitle && Graphics.Temporal!=3 ?"),
        ('Graphics.Configure(!bAutomated || FParse::Param(FCommandLine::Get(),TEXT("VectraGraphicsTest")));',
         '''Graphics.Configure(!bAutomated || FParse::Param(FCommandLine::Get(),TEXT("RTXPlayTest")) ||
        FParse::Param(FCommandLine::Get(),TEXT("VectraGraphicsTest")));''')]
    menu = edits["SettingsView.inl"]
    menu[0] = (menu[0][0], '{TEXT("Anti-aliasing"),5,{TEXT("Auto"),TEXT("TAA"),TEXT("TSR"),TEXT("DLSS"),TEXT("DLAA")}')
    menu[-1] = (menu[-1][0], '''        else if(HelpRow==10 && HelpColumn==3)
        {
            Tip=TEXT("DLSS Quality starts at 67%.");
            Detail=TEXT("50% favors performance.");
        }
        else if(HelpRow==10 && HelpColumn==4)
        {
            Tip=TEXT("DLAA runs at 100% scale.");
            Detail=TEXT("Uses the full output resolution.");
        }
        else if(HelpRow==10 && !Graphics.bLabDLSS)
        {
            Tip=TEXT("NVIDIA modes unavailable.");
            Detail=TEXT("Auto, TAA and TSR still work.");
        }
        else if(HelpRow==23 && HelpColumn==0)''')
    menu.extend([
        ('TEXT("Reset defaults"),944', 'TEXT("Safe defaults"),944'),
        ("            return FRealismGraphics::ValueToChoice(Index,Values[Index]);",
         """            if(Index==10 && Graphics.Temporal==3 && Graphics.Percent()==100) return 4;
            return FRealismGraphics::ValueToChoice(Index,Values[Index]);"""),
        ("case 10: Graphics.Temporal=Requested; break;", """case 10:
                Graphics.Temporal=Requested>=3 ? 3 : Requested;
                if(Requested==3) Graphics.ScaleIndex=1;
                if(Requested==4) Graphics.ScaleIndex=3;
                break;"""),
        ('ShellUI.Type(TEXT("OUTPUT"),987,329,17,MutedUI,600);',
         'ShellUI.Type(TEXT("RTX BETA"),987,329,17,WarnAmber,600);'),
    ])
    # Preserve the existing graphics and restart checks, including TSR restore.
    edits["GraphicsPlayback.cpp"] = [
        ("    Click(18.83f,852,382);", '''    Click(18.70f,795,382);
    At(18.90f,[this,Verify](){
        Verify(Graphics.bLabDLSS && Graphics.Temporal==3 && Graphics.Percent()==67,TEXT("one-click DLSS Quality"));
        Graphics.Write(GGameUserSettingsIni);
        FRealismGraphics Reloaded;
        Reloaded.Read(GGameUserSettingsIni);
        Verify(Reloaded.Temporal==3 && Reloaded.Percent()==67,TEXT("DLSS preference"));
    });
    Shot(18.98f,TEXT("PlayDLSS.png"));
    Click(19.12f,890,382);
    At(19.34f,[this,Verify](){
        Verify(Graphics.bLabDLSS && Graphics.Temporal==3 && Graphics.Percent()==100,TEXT("one-click DLAA"));
    });
    Shot(19.41f,TEXT("PlayDLAA.png"));
    Click(19.57f,698,382);'''),
        ("Click(19.24f,538,443);","Click(19.80f,538,443);"),
        ("Click(19.65f,518,504);","Click(20.03f,518,504);"),
        ("Click(20.07f,538,565);","Click(20.25f,538,565);"),
    ]
    # Bind the private desktop install's read-only audio files in place. Never
    # copy banks into an experimental project, plugin, archive or public repo.
    if not all(c.isalnum() or c in "-_." for c in _GAME.name):
        raise ValueError("Review the relative studio directory name")
    root = 'FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT("../../' + _GAME.name + '/"))'
    for name, files in {"WorkshopAudio.cpp": ["Foley.pcm"], "CraftChime.h": ["Rewards.pcm", "Craft.pcm"],
                        "StudioRecordings.cpp": ["Rooms.pcm", ""], "KitchenAudio.cpp": ["Court.pcm"]}.items():
        edits[name] = []
        for bank in files:
            tail = '/TEXT("WorkshopAudio' + ('/' + bank if bank else '') + '")'
            edits[name].append(("FPaths::ProjectContentDir()" + tail, root + '/TEXT("Content")' + tail))
    hw = '/TEXT("Saved/AudioSource/Hardware.pcm")'
    edits["WorkshopAudio.cpp"].append(("FPaths::ProjectDir()" + hw, root + hw))
    return edits


def _patch(name: str, original: bytes, edits=None) -> bytes:
    newline = "\r\n" if b"\r\n" in original else "\n"
    text = original.decode("utf-8").replace("\r\n", "\n")
    for before, after in (edits if edits is not None else _EDITS)[name]:
        if text.count(before) != 1:
            raise ValueError(f"Review changed {name} before applying the RTX overlay: {before!r}")
        text = text.replace(before, after)
    return text.replace("\n", newline).encode("utf-8")


def preflight(playable=False) -> dict[Path, bytes]:
    """Fail before creating the lab if any source anchor is missing or ambiguous."""
    source = _GAME / "Source" / "Vectra"
    changes = {}
    edits = play_edits() if playable else _EDITS
    for name in edits:
        path = source / name
        if path.resolve(strict=True) != path or path.stat().st_nlink != 1:
            raise ValueError(f"Refusing linked overlay target: {path}")
        original = path.read_bytes()
        changes[path.relative_to(_GAME)] = _patch(name, original, edits)
    return changes
