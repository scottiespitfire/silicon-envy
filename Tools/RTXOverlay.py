"""Optional DLSS settings experiment for a freshly synced RTXLab only.

Call apply(lab) from RTXLab.sync after the pristine copy and before building.
Omit the call on the next sync to remove the experiment. Importing is inert.
"""
from pathlib import Path
from tempfile import TemporaryDirectory


_GAME = Path(__file__).resolve().parents[1]
_LAB = _GAME.parent / "RenderingLab" / "RTXLab" / "VectraReal"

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
        ('"AudioExtensions" });', '"AudioExtensions", "DLSSBlueprint" });'),
    ],
    "RealismGraphics.h": [
        ("    int32 AAMethod() const", "    bool bLabDLSS=false;\n    int32 AAMethod() const"),
        ("Temporal==2 || GI>=2", "Temporal>=2 || GI>=2"),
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


def _patch(name: str, original: bytes) -> bytes:
    newline = "\r\n" if b"\r\n" in original else "\n"
    text = original.decode("utf-8").replace("\r\n", "\n")
    for before, after in _EDITS[name]:
        if text.count(before) != 1:
            raise ValueError(f"Review changed {name} before applying the RTX overlay: {before!r}")
        text = text.replace(before, after)
    return text.replace("\n", newline).encode("utf-8")


def apply(lab: Path) -> None:
    """Require the exact isolated project and preflight every edit before writing."""
    if lab != _LAB or lab.resolve(strict=True) != _LAB:
        raise ValueError("RTX overlay requires the dedicated RenderingLab/RTXLab/VectraReal tree")
    source = lab / "Source" / "Vectra"
    changes = {}
    for name in _EDITS:
        path = source / name
        if path.resolve(strict=True) != path or path.stat().st_nlink != 1:
            raise ValueError(f"Refusing linked overlay target: {path}")
        original = path.read_bytes()
        if original != (_GAME / "Source" / "Vectra" / name).read_bytes():
            raise ValueError(f"Expected a fresh sync before overlaying {name}")
        changes[path] = _patch(name, original)
    with TemporaryDirectory(dir=source, prefix="RTXOverlay-") as staging:
        for path, data in changes.items():
            (Path(staging) / path.name).write_bytes(data)
        for path in changes:
            (Path(staging) / path.name).replace(path)
