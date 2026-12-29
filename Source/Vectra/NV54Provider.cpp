#include "NV54Provider.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#if VECTRA_NV54_NGX
#include "DLSSLibrary.h"
#endif
#if VECTRA_NV54_SL
#include "StreamlineLibraryDLSSG.h"
#include "StreamlineLibraryReflex.h"
#endif

namespace NV54
{
#if VECTRA_NV54_NGX
    static IConsoleVariable* Var(const TCHAR* Name) {return IConsoleManager::Get().FindConsoleVariable(Name);}
    static bool Own(const TCHAR* Name)
    {
        const auto* V=Var(Name);
        return V && !(V->GetFlags()&ECVF_ReadOnly) && (V->GetFlags()&ECVF_SetByMask)<=uint32(ECVF_SetByGameOverride);
    }
    static bool Equals(const TCHAR* Name,float Target)
    {
        const auto* V=Var(Name);
        return V && FMath::IsNearlyEqual(V->GetFloat(),Target,.01f);
    }
#endif
#if VECTRA_NV54_SL
    using FG=EStreamlineDLSSGMode;
    static constexpr FG Modes[]={FG::Off,FG::On2X,FG::On3X,FG::On4X,FG::On5X,FG::On6X};
#endif
}
void FNV54Provider::Discover(bool Interactive)
{
    using namespace NV54;
    Effective=0;
    for(int32 I=1;I<6;++I){Scales[I]=0.f;bFG[I]=false;}
    bRRCapable=false;
    bReflex=false;
    bPresented=Interactive && !GIsEditor && !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")) && FApp::CanEverRender();
    Reason=TEXT("SDK not included");
    FrameReason=TEXT("Requires Streamline");
#if VECTRA_NV54_NGX
    if(!Interactive || GIsEditor || !FApp::CanEverRender()){Reason=TEXT("Engine-controlled path");return;}
    if(FParse::Param(FCommandLine::Get(),TEXT("NV54ForceFallback"))){Reason=TEXT("Forced fallback");return;}
#if VECTRA_NV54_SL
    bReflex=bPresented && !FParse::Param(FCommandLine::Get(),TEXT("VectraNoReflex")) &&
        Equals(TEXT("t.DisableLatencyMarkers"),0) && UStreamlineLibraryReflex::IsReflexSupported();
    FrameReason=!bPresented ? TEXT("Requires a live display") : !bReflex ? TEXT("Reflex unavailable") :
        !FParse::Param(FCommandLine::Get(),TEXT("NV54PresentTest")) ? TEXT("Presentation test required") :
        TEXT("Check GPU scheduling and driver");
    if(bReflex && FParse::Param(FCommandLine::Get(),TEXT("NV54PresentTest")) &&
       FrameState()>=0 && UStreamlineLibraryDLSSG::IsDLSSGSupported())
        for(int32 I=1;I<6;++I) bFG[I]=UStreamlineLibraryDLSSG::IsDLSSGModeSupported(Modes[I]);
#endif
    const auto Support=UDLSSLibrary::QueryDLSSSupport();
    switch(Support)
    {
        case UDLSSSupport::Supported:break;
        case UDLSSSupport::NotSupportedIncompatibleHardware:Reason=TEXT("RTX GPU required");return;
        case UDLSSSupport::NotSupportedDriverOutOfDate:Reason=TEXT("Update NVIDIA driver");return;
        case UDLSSSupport::NotSupportedOperatingSystemOutOfDate:Reason=TEXT("Update Windows");return;
        case UDLSSSupport::NotSupportedIncompatibleAPICaptureToolActive:Reason=TEXT("Close API capture tool");return;
        default:Reason=TEXT("DLSS unavailable");return;
    }
    if(!Own(TEXT("r.NGX.DLSS.Enable")) || !Own(TEXT("r.ScreenPercentage")) ||
       !Own(TEXT("r.AntiAliasingMethod")) || !Equals(TEXT("r.TemporalAA.Upscaler"),1) ||
       !Equals(TEXT("r.NGX.DLSS.DenoiserMode"),0))
    {Reason=TEXT("Renderer override active");return;}
    bRRCapable=Equals(TEXT("r.RayTracing"),1) && UDLSSLibrary::IsDLSSRRSupported();
    static constexpr UDLSSMode ModesSR[]={UDLSSMode::Off,UDLSSMode::DLAA,UDLSSMode::Quality,
        UDLSSMode::Balanced,UDLSSMode::Performance,UDLSSMode::UltraPerformance};
    for(int32 I=1;I<6;++I)
    {
        bool Supported=false,Fixed=false;
        float Optimal=0,Low=0,High=0,Deprecated=0;
        UDLSSLibrary::GetDLSSModeInformation(ModesSR[I],FVector2D::ZeroVector,Supported,Optimal,Fixed,Low,High,Deprecated);
        if(Supported && FMath::IsFinite(Optimal) && Optimal>=25 && Optimal<=100 &&
           (I==1 ? FMath::IsNearlyEqual(Optimal,100.f,.01f) : Optimal<100.f) &&
           (Fixed || (Optimal>=Low-.01f && Optimal<=High+.01f))) Scales[I]=Optimal;
    }
    Reason=Any() ? TEXT("Mode unavailable") : TEXT("No supported DLSS modes");
    Effective=Allows(Requested) ? Requested : 0;
#endif
}
bool FNV54Provider::Commit()
{
#if VECTRA_NV54_NGX
    using namespace NV54;
    const bool Want=Effective!=0;
    if(!Own(TEXT("r.NGX.DLSS.Enable")) || !Equals(TEXT("r.NGX.DLSS.DenoiserMode"),0))
    {
        // The RR path controls additional denoisers. Never change it indirectly.
        if(Want) {Reason=TEXT("Renderer override active");Effective=0;}
        return !Want;
    }
    const bool Ready=Want && Equals(TEXT("r.ScreenPercentage"),Scales[Effective]) &&
        Equals(TEXT("r.AntiAliasingMethod"),4) && Equals(TEXT("r.TemporalAA.Upsampling"),1) &&
        Equals(TEXT("r.TemporalAA.Upscaler"),1) && Equals(TEXT("r.DynamicRes.OperationMode"),0) &&
        Equals(TEXT("r.SecondaryScreenPercentage.GameViewport"),100);
    if(UDLSSLibrary::IsDLSSSupported())
    {
        UDLSSLibrary::EnableDLSS(Ready);
    }
    if(Want && (!Ready || !UDLSSLibrary::IsDLSSEnabled() || !Equals(TEXT("r.NGX.DLSS.Enable"),1)))
    {
        UDLSSLibrary::EnableDLSS(false);
        Reason=TEXT("Driver declined mode");
        Effective=0;
        return false;
    }
#endif
    return true;
}
int32 FNV54Provider::FrameState() const
{
#if VECTRA_NV54_SL
    using namespace NV54;
    const TCHAR* Enable=TEXT("r.Streamline.DLSSG.Enable");
    const TCHAR* Count=TEXT("r.Streamline.DLSSG.FramesToGenerate");
    if(!Var(Enable) || !Var(Count)) return -1;
    if(!Own(Enable) || !Own(Count)) return -2;
    if(Var(Enable)->GetInt()==0) return 0;
    if(AppliedGeneration>0 && AppliedGeneration<6 && Var(Count)->GetInt()==AppliedGeneration &&
       UStreamlineLibraryDLSSG::GetDLSSGMode()==Modes[AppliedGeneration]) return AppliedGeneration;
    return -2;
#else
    return 0; // Streamline omitted at compile time.
#endif
}
void FNV54Provider::StopFrames()
{
#if VECTRA_NV54_SL
    if(AppliedGeneration && FrameState()==AppliedGeneration)
        UStreamlineLibraryDLSSG::SetDLSSGMode(EStreamlineDLSSGMode::Off);
#endif
    AppliedGeneration=0;
    const int32 State=FrameState();
    if(State!=0)
    {
        FrameReason=State==-1 ? TEXT("Unknown FG state") : TEXT("External FG control");
        for(int32 I=1;I<6;++I) bFG[I]=false;
        UE_LOG(LogTemp,Warning,TEXT("NV54_FG unverified state=%d"),State);
    }
}
void FNV54Provider::ApplyFrames(bool Sync,int32 Reflex)
{
    StopFrames();
#if VECTRA_NV54_SL
    if(FrameState()!=0) return;
    if(Sync || !Reflex || !bReflex || !bPresented || !NV54::Equals(TEXT("r.VSync"),0))
    {
        if(bFG[1]) FrameReason=Sync ? TEXT("Turn off VSync first") : TEXT("Enable Reflex first");
        for(int32 I=1;I<6;++I) bFG[I]=false;
    }
    if(Generation && CanGenerate(Generation))
    {
        UStreamlineLibraryDLSSG::SetDLSSGMode(NV54::Modes[Generation]);
        AppliedGeneration=Generation;
        if(FrameState()!=Generation)
        {
            StopFrames();
            if(FrameState()==0) FrameReason=TEXT("Request declined");
        }
    }
#endif
}
void FNV54Provider::SetLatency(int32 Mode)
{
#if VECTRA_NV54_SL
    using E=EStreamlineReflexMode;
    const E Value=Mode==2? E::Boost : Mode==1? E::Enabled : E::Off;
    if(!Mode) StopFrames();
    if(!Mode && FrameState()!=0) return;
    if((bReflex || !Mode) && UStreamlineLibraryReflex::IsReflexModeSupported(Value))
        UStreamlineLibraryReflex::SetReflexMode(Value);
#endif
}
int32 FNV54Provider::LatencyMode() const
{
#if VECTRA_NV54_SL
    if(bReflex)
    {
        const auto M=UStreamlineLibraryReflex::GetReflexMode();
        return M==EStreamlineReflexMode::Boost ? 2 : M==EStreamlineReflexMode::Enabled ? 1 : 0;
    }
#endif
    return 0;
}
float FNV54Provider::LatencyMs() const
{
#if VECTRA_NV54_SL
    if(bReflex && LatencyMode()) return UStreamlineLibraryReflex::GetGameToRenderLatencyInMs();
#endif
    return 0.f;
}
FString FNV54Provider::PresentStatus() const
{
#if VECTRA_NV54_SL
    const int32 State=FrameState();
    if(State==-1) return TEXT("Unknown");
    if(State==-2) return TEXT("External control");
    if(State && bPresented)
    {
        float Estimate=0.f;int32 Presented=0;
        UStreamlineLibraryDLSSG::GetDLSSGFrameTiming(Estimate,Presented);
        if(Presented>0) return FString::Printf(TEXT("%d per game frame"),Presented);
        return TEXT("No present data");
    }
    return State ? TEXT("No present data") : TEXT("Off");
#else
    return TEXT("No Streamline");
#endif
}
