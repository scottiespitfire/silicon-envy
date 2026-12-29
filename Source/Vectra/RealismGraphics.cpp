#include "RealismGraphics.h"
#include "WorkshopPawn.h"
#include "Camera/CameraComponent.h"
#include "Components/PostProcessComponent.h"
#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"
#include "ProceduralMeshComponent.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/CoreMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Modules/ModuleManager.h"
#include "Performance/LatencyMarkerModule.h"
#include "Performance/MaxTickRateHandlerModule.h"

namespace
{
    constexpr const TCHAR* DisplaySection=TEXT("SiliconEnvy.Graphics");
    constexpr int32 WindowWidths[]={0,1280,1600,1920,2560,3840};
    struct FOption
    {
        const TCHAR* Name;
        int32 FRealismGraphics::* Member;
        int32 Last;
        bool PresetOwned=false;
    };
    constexpr FOption Additional[]={
        {TEXT("Window"),&FRealismGraphics::Output,5},
        {TEXT("Sync"),&FRealismGraphics::VSync,1},
        {TEXT("Temporal"),&FRealismGraphics::Temporal,2},
        {TEXT("Textures"),&FRealismGraphics::Textures,2,true},
        {TEXT("Filter"),&FRealismGraphics::Filtering,3,true},
        {TEXT("Foliage"),&FRealismGraphics::Foliage,2,true},
        {TEXT("Atmosphere"),&FRealismGraphics::Atmosphere,3,true},
        {TEXT("Effects"),&FRealismGraphics::Effects,3,true},
        {TEXT("WalkLens"),&FRealismGraphics::Lens,4},
        {TEXT("Motion"),&FRealismGraphics::Motion,2},
        {TEXT("Focus"),&FRealismGraphics::Focus,2},
        {TEXT("Grain"),&FRealismGraphics::Grain,2},
        {TEXT("Fringe"),&FRealismGraphics::Fringe,2},
        {TEXT("Vignette"),&FRealismGraphics::Vignette,2},
        {TEXT("Sharpen"),&FRealismGraphics::Sharpen,2}
    };

    // The built-in Win64 Reflex plugin registers a single NVAPI tick handler.
    // Decline competing providers (in particular a future Streamline install).
#if !VECTRA_NV54_SL
    IMaxTickRateHandlerModule* ReflexHandler()
    {
        if(!FModuleManager::Get().IsModuleLoaded(TEXT("Reflex"))) return nullptr;
        auto& Features=IModularFeatures::Get();
        const FName Name=IMaxTickRateHandlerModule::GetModularFeatureName();
        if(Features.GetModularFeatureImplementationCount(Name)!=1) return nullptr;
        return &Features.GetModularFeature<IMaxTickRateHandlerModule>(Name);
    }

    uint32 ReflexFlags(int32 Mode) { return Mode==2 ? 3u : Mode==1 ? 1u : 0u; }

    bool ReflexMarkers(bool Enabled)
    {
        // Target only the plugin's GPU markers. The blueprint utility also
        // starts the separate Windows statistics provider, even for Off.
        return FSelfRegisteringExec::StaticExec(nullptr,Enabled ? TEXT("ReflexLatencyMarkers=1") :
            TEXT("ReflexLatencyMarkers=0"),*GLog);
    }
#endif
}

void FRealismGraphics::Read(const FString& Filename)
{
    if(!GConfig) return;
    auto ReadIndex=[&](const TCHAR* Name,int32& Value,int32 Highest)
    {
        int32 Parsed=0;
        if(GConfig->GetInt(DisplaySection,Name,Parsed,Filename) && Parsed>=0 && Parsed<=Highest)
            Value=Parsed;
    };
    ReadIndex(TEXT("Preset"),Preset,Cinematic);
    CustomOrigin=Custom;
    ReadIndex(TEXT("CustomOrigin"),CustomOrigin,Cinematic);
    NV.Requested=0;
    ReadIndex(TEXT("Reconstruction"),NV.Requested,5);
    NV.Generation=0; // Never auto-enable interpolation on startup.

    ReadIndex(TEXT("Scale"),ScaleIndex,3);
    ReadIndex(TEXT("FrameLimit"),FrameLimit,4);
    ReadIndex(TEXT("Reflex"),ReflexMode,2);
    if(Preset==Custom)
    {
        ReadIndex(TEXT("Shadows"),Shadows,2);
        ReadIndex(TEXT("Reflections"),Reflections,EfficientLumen);
        ReadIndex(TEXT("GI"),GI,EfficientLumen);
    }
    else SelectPreset(Preset);
    for(const auto& Option:Additional)
        if(!Option.PresetOwned || Preset==Custom) ReadIndex(Option.Name,this->*Option.Member,Option.Last);
    GConfig->GetBool(DisplaySection,TEXT("ShowFPS"),bShowFPS,Filename);
    GConfig->GetBool(DisplaySection,TEXT("Evolution"),bEvolution,Filename);
}

void FRealismGraphics::Write(const FString& Filename) const
{
    if(!GConfig) return;
    GConfig->SetInt(DisplaySection,TEXT("Preset"),Preset,Filename);
    GConfig->SetInt(DisplaySection,TEXT("CustomOrigin"),Preset==Custom ? CustomOrigin : Preset,Filename);
    GConfig->SetInt(DisplaySection,TEXT("Reconstruction"),NV.Requested,Filename);
    GConfig->SetInt(DisplaySection,TEXT("Scale"),ScaleIndex,Filename);
    GConfig->SetInt(DisplaySection,TEXT("FrameLimit"),FrameLimit,Filename);
    if(bReflexAvailable) GConfig->SetInt(DisplaySection,TEXT("Reflex"),ReflexMode,Filename);
    GConfig->SetInt(DisplaySection,TEXT("Shadows"),Shadows,Filename);
    GConfig->SetInt(DisplaySection,TEXT("Reflections"),Reflections,Filename);
    GConfig->SetInt(DisplaySection,TEXT("GI"),GI,Filename);
    GConfig->SetBool(DisplaySection,TEXT("ShowFPS"),bShowFPS,Filename);
    GConfig->SetBool(DisplaySection,TEXT("Evolution"),bEvolution,Filename);
    for(const auto& Option:Additional)
        GConfig->SetInt(DisplaySection,Option.Name,this->*Option.Member,Filename);
}

#if VECTRA_NV54_SL
void FRealismGraphics::StopReflex()
{
    NV.StopFrames();
    if(AppliedReflex) NV.SetLatency(0);
    AppliedReflex=0;
}
bool FRealismGraphics::ReflexMatches(int32 Mode) const
{
    return AppliedReflex==Mode && NV.LatencyMode()==Mode;
}
float FRealismGraphics::ReflexLatencyMs() const {return NV.LatencyMs();}
void FRealismGraphics::ConfigureReflex()
{
    bReflexAvailable=NV.bReflex;
    if(!bReflexAvailable) {StopReflex();ReflexMode=0;}
    else if(ReflexMode!=AppliedReflex || NV.LatencyMode()!=ReflexMode)
    {
        NV.StopFrames();
        NV.SetLatency(ReflexMode);
        AppliedReflex=NV.LatencyMode();
        if(AppliedReflex!=ReflexMode) {StopReflex();ReflexMode=0;}
    }
    UE_LOG(LogTemp,Display,TEXT("NV54_REFLEX provider=Streamline available=%d mode=%d"),int32(bReflexAvailable),AppliedReflex);
}
#else
void FRealismGraphics::StopReflex()
{
    if(!AppliedReflex) return;
    if(auto* Handler=ReflexHandler())
    {
        Handler->SetEnabled(false);
        Handler->SetFlags(0);
        ReflexMarkers(false);
    }
    AppliedReflex=0;
}

bool FRealismGraphics::ReflexMatches(int32 Mode) const
{
    auto* Handler=ReflexHandler();
    if(!Mode) return !AppliedReflex && (!Handler || !Handler->GetEnabled());
    if(!Handler || AppliedReflex!=Mode || !Handler->GetEnabled() ||
       Handler->GetFlags()!=ReflexFlags(Mode)) return false;
    for(auto* Marker:IModularFeatures::Get().GetModularFeatureImplementations<ILatencyMarkerModule>(
        ILatencyMarkerModule::GetModularFeatureName()))
        if(Marker->GetEnabled()) return true;
    return false;
}

float FRealismGraphics::ReflexLatencyMs() const
{
    if(AppliedReflex)
        for(auto* Marker:IModularFeatures::Get().GetModularFeatureImplementations<ILatencyMarkerModule>(
            ILatencyMarkerModule::GetModularFeatureName()))
            if(Marker->GetEnabled() && Marker->GetTotalLatencyInMs()>0.f) return Marker->GetTotalLatencyInMs();
    return 0.f;
}

void FRealismGraphics::ConfigureReflex()
{
    auto* Handler=ReflexHandler();
    const auto* Disabled=IConsoleManager::Get().FindConsoleVariable(TEXT("t.DisableLatencyMarkers"));
    bReflexAvailable=Handler && Handler->GetAvailable() && Disabled && !Disabled->GetInt() &&
        !FParse::Param(FCommandLine::Get(),TEXT("VectraNoReflex"));
    if(!bReflexAvailable) ReflexMode=0;
    if(!ReflexMode) StopReflex();
    else if(ReflexMode!=AppliedReflex)
    {
        if(AppliedReflex || ReflexMarkers(true))
        {
            Handler->SetFlags(ReflexFlags(ReflexMode));
            Handler->SetEnabled(true);
            AppliedReflex=ReflexMode;
        }
        else { bReflexAvailable=false; ReflexMode=0; }
    }
    UE_LOG(LogTemp,Display,TEXT("VECTRA_REFLEX module=%d available=%d mode=%d flags=%u"),
        int32(Handler!=nullptr),int32(bReflexAvailable),AppliedReflex,Handler ? Handler->GetFlags() : 0u);
}

#endif
// NVAPI can decline a request on the next engine tick after a mode change.
bool FRealismGraphics::VerifyReflex()
{
    if(!AppliedReflex || ReflexMatches(AppliedReflex)) return true;
    StopReflex();
    ReflexMode=0;
    bReflexAvailable=false;
    UE_LOG(LogTemp,Warning,TEXT("VECTRA_REFLEX rejected after tick, restored standard frame pacing"));
    return false;
}

void FRealismGraphics::InitializeOutput()
{
    if(bDisplayInitialized) return;
    bDisplayInitialized=true;
    // Leave offscreen captures, PIE and explicit launcher window overrides
    // alone. Never request exclusive fullscreen or a monitor mode change.
    const TCHAR* Cmd=FCommandLine::Get();
    if(!GEngine || !GEngine->GetGameUserSettings() || !FApp::IsGame() ||
       FParse::Param(Cmd,TEXT("RenderOffscreen")) || FParse::Param(Cmd,TEXT("ForceRes")) ||
       FParse::Param(Cmd,TEXT("windowed")) || FString(Cmd).Contains(TEXT("-Res=0x0w "))) return;
    const FIntPoint Desktop=GEngine->GetGameUserSettings()->GetDesktopResolution();
    for(int32 Width:WindowWidths)
    {
        // Reserve space for the title bar and borders in windowed mode.
        if(Width+24>Desktop.X || Width*9/16+80>Desktop.Y) break;
        ++OutputChoices;
    }
    if(Output>=OutputChoices) Output=0;
    if(Output) ChangeOutput(Output);
}

void FRealismGraphics::ChangeOutput(int32 Requested)
{
    if(Requested<0 || Requested>=OutputChoices || !GEngine || !GEngine->GetGameUserSettings()) return;
    const FIntPoint Desktop=GEngine->GetGameUserSettings()->GetDesktopResolution();
    const int32 Width=WindowWidths[Requested];
    if(Desktop.X<=0 || Desktop.Y<=0 || Width>Desktop.X || Width*9/16>Desktop.Y) return;
    Output=Requested;
    UGameUserSettings::RequestResolutionChange(Width ? Width : Desktop.X, Width ? Width*9/16 : Desktop.Y,
        Width ? EWindowMode::Windowed : EWindowMode::WindowedFullscreen,false);
}

void FRealismGraphics::ApplyView(AWorkshopPawn* Walker,UPostProcessComponent* Post) const
{
    // Lens effects belong only to the walking camera. The station lenses
    // retain their authored projection, surface readability and hit regions.
    if(Walker)
    {
        if(auto* Eyes=Walker->FindComponentByClass<UCameraComponent>())
        {
            Eyes->SetFieldOfView(float(WalkingFOV()));
            auto& P=Eyes->PostProcessSettings;
            P.bOverride_MotionBlurAmount=true;
            P.MotionBlurAmount=Motion==2 ? .35f : Motion ? .15f : 0.f;
            P.bOverride_DepthOfFieldFocalDistance=true;
            P.DepthOfFieldFocalDistance=Focus==2 ? 425.f : Focus ? 145.f : 0.f;
            P.bOverride_DepthOfFieldFstop=true;
            P.DepthOfFieldFstop=2.f;
            P.bOverride_FilmGrainIntensity=true;
            P.FilmGrainIntensity=Grain==2 ? .42f : Grain ? .18f : 0.f;
            P.bOverride_SceneFringeIntensity=true;
            P.SceneFringeIntensity=Fringe==2 ? 1.25f : Fringe ? .45f : 0.f;
            P.bOverride_VignetteIntensity=true;
            P.VignetteIntensity=Vignette==2 ? .44f : Vignette ? .24f : 0.f;
        }
    }
    if(!Post || !Post->GetOwner()) return;
    auto& Room=Post->Settings;
    Room.bOverride_BloomIntensity=true;
    Room.BloomIntensity=Effects==0 ? 0.f : .18f;
    // The yard is procedural, not UE foliage instances. Thin only optional
    // non-shadow layers. Never remove a trunk, animal perch or shadow caster.
    static const FName Tags[]={TEXT("WindBorder"),TEXT("WindRidge"),TEXT("WindAvenue"),TEXT("WindGarden")};
    int32 Layer[UE_ARRAY_COUNT(Tags)]={};
    TInlineComponentArray<UProceduralMeshComponent*> Parts(Post->GetOwner());
    for(auto* Part:Parts)
        for(int32 I=0;I<int32(UE_ARRAY_COUNT(Tags));++I)
        {
            if(!Part->ComponentHasTag(Tags[I])) continue;
            const int32 N=Layer[I]++;
            const bool Visible=Foliage==2 || (Foliage==1 && I>=2) || N%2==0;
            if(Part->GetVisibleFlag()!=Visible) Part->SetVisibility(Visible);
            break;
        }
}

void FRealismGraphics::Configure(bool ApplyLimit)
{
    // All changes occur on the game thread. Preserve the tiled shadow workaround.
    if(ApplyLimit) InitializeOutput();
    const auto Set=[](const TCHAR* Key,float Value)
    {
        if(IConsoleVariable* Var=IConsoleManager::Get().FindConsoleVariable(Key))
        {
            if(!FMath::IsNearlyEqual(Var->GetFloat(),Value))
                Var->Set(Value,ECVF_SetByGameOverride);
            if(!FMath::IsNearlyEqual(Var->GetFloat(),Value))
                UE_LOG(LogTemp,Warning,TEXT("REALISM_OVERRIDE %s requested %.2f active %.2f"),Key,Value,Var->GetFloat());
        }
        else UE_LOG(LogTemp,Warning,TEXT("Missing graphics control %s"),Key);
    };
    const bool Lumen=GI>=2;
    const bool Trace=Reflections>=2;
    const bool ReducedGI=GI==EfficientLumen;
    // Native Quality keeps geometry, shadows and output at full resolution.
    // Bound volumetric and reflection work per pixel at 100% scale. Keep full scene,
    // contact shadows, both Lumen passes, texture resolution and foliage density.
    NV.Discover(ApplyLimit);
    if(ApplyLimit)
    {
        Set(TEXT("r.DynamicRes.OperationMode"),0);
        Set(TEXT("r.SecondaryScreenPercentage.GameViewport"),100);
        Set(TEXT("r.ScreenPercentage"),InputScale());
        Set(TEXT("r.AntiAliasingMethod"),AAMethod());
        Set(TEXT("r.TemporalAA.Upsampling"),1);
        if(!NV.Commit())
        {
            Set(TEXT("r.ScreenPercentage"),InputScale());
            Set(TEXT("r.AntiAliasingMethod"),AAMethod());
        }
    }
    const bool NativeQuality=QualityBudget();
    const bool SparseGather=ReducedGI || NativeQuality;
    const bool ReducedReflections=Reflections==EfficientLumen;
    const bool High=Shadows==2;
    const bool Fast=Shadows==0;
    if(ApplyLimit) Set(TEXT("t.MaxFPS"),Cap());
    ConfigureReflex();
    const auto* Sync=IConsoleManager::Get().FindConsoleVariable(TEXT("r.VSync"));
    bSyncLocked=!Sync || (Sync->GetFlags() & ECVF_SetByMask)>uint32(ECVF_SetByGameOverride);
    if(!bSyncLocked) Set(TEXT("r.VSync"),ApplyLimit ? VSync : 0);
    Set(TEXT("r.DynamicRes.OperationMode"),0);
    Set(TEXT("r.ScreenPercentage"),InputScale());
    Set(TEXT("r.SecondaryScreenPercentage.GameViewport"),100);
    Set(TEXT("r.AntiAliasingMethod"),AAMethod());
    Set(TEXT("r.TemporalAA.Upsampling"),1);
    NV.ApplyFrames(Sync && Sync->GetInt()!=0,AppliedReflex);
    UE_LOG(LogTemp,Display,TEXT("NV54_RENDER effective=%d requested=%d scale=%.4f fg=%d rrCapable=%d interactive=%d"),
        NV.Effective,NV.Requested,InputScale(),NV.AppliedGeneration,int32(NV.bRRCapable),int32(ApplyLimit));
    Set(TEXT("r.MipMapLODBias"),2-Textures);
    Set(TEXT("r.MaxAnisotropy"),2<<Filtering);
    Set(TEXT("r.Tonemapper.Sharpen"),Sharpen==2 ? .7f : Sharpen ? .38f : 0.f);
    constexpr float SkySamples[]={16,32,48,64};
    Set(TEXT("r.SkyAtmosphere.FastSkyLUT.SampleCountMax"),SkySamples[Atmosphere]);
    Set(TEXT("r.SkyAtmosphere.FastSkyLUT.SampleCountMin"),SkySamples[Atmosphere]*.125f);
    Set(TEXT("r.MotionBlurQuality"),Motion ? 3 : 0);
    Set(TEXT("r.FilmGrain"),Grain ? 1 : 0);
    Set(TEXT("r.SceneColorFringeQuality"),Fringe ? 1 : 0);
    Set(TEXT("r.DepthOfFieldQuality"),Focus ? 2 : 0);
    // The native bench camera exposes a second wall of meshes at once.
    // Reuse hierarchical depth instead of waiting on individual visibility
    // queries. Mode 1 respects platform support. Restore the original path
    // on every other preset, including the scaled TSR path.
    Set(TEXT("r.HZBOcclusion"),NativeQuality ? 1 : 0);
    // High TAA uses mobility to reject stale history on small moving props.
    Set(TEXT("r.TemporalAA.Quality"),NativeQuality ? 2 : 1);
    Set(TEXT("r.TSR.History.ScreenPercentage"),NativeQuality ? 100 : Effects==3 ? 150 : Effects==2 ? 125 : 100);
    // Keep a native viewport. Limit the sampling cost of the lighting passes
    // independently, and restore the original Epic values when switching back.
    Set(TEXT("r.TSR.History.UpdateQuality"),SparseGather ? 2 : 3);
    Set(TEXT("r.TSR.RejectionAntiAliasingQuality"),SparseGather ? 1 : 2);
    // UE 5.9 rounds tracing resolution * sqrt(final gather quality) up
    // to a power of two. The apartment's 2x quality turns 8 into 16x16
    // directions. Use 5 for an 8x8 trace. At native Quality, sample diffuse
    // lighting on a wider grid while retaining short-range AO for the fine
    // details around the hardware and a full-resolution primary viewport.
    Set(TEXT("r.Lumen.ScreenProbeGather.TracingOctahedronResolution"),NativeQuality ? 5 : 8);
    Set(TEXT("r.Lumen.ScreenProbeGather.DownsampleFactor"),SparseGather ? 32 : 16);
    Set(TEXT("r.Lumen.ScreenProbeGather.RadianceCache.ProbeResolution"),SparseGather ? 16 : 32);
    Set(TEXT("r.Lumen.ScreenProbeGather.RadianceCache.NumProbesToTraceBudget"),SparseGather ? 100 : 150);
    Set(TEXT("r.Lumen.ScreenProbeGather.ShortRangeAO.DownsampleFactor"),SparseGather ? 2 : 1);
    Set(TEXT("r.Lumen.ScreenProbeGather.IntegrateDownsampleFactor"),SparseGather ? 2 : 1);
    Set(TEXT("r.Lumen.ScreenProbeGather.IrradianceFormat"),SparseGather ? 1 : 0);
    Set(TEXT("r.Lumen.TranslucencyVolume.GridPixelSize"),SparseGather ? 64 : 32);
    Set(TEXT("r.Lumen.TranslucencyVolume.TraceFromVolume"),SparseGather ? 0 : 1);
    Set(TEXT("r.Lumen.ScreenProbeGather.ShortRangeAO.HorizonSearch.HZB"),SparseGather ? 1 : 0);
    Set(TEXT("r.Lumen.ScreenProbeGather.StochasticInterpolation"),SparseGather ? 1 : 0);
    Set(TEXT("r.LumenScene.Radiosity.ProbeSpacing"),SparseGather ? 8 : 4);
    Set(TEXT("r.LumenScene.Radiosity.HemisphereProbeResolution"),ReducedGI ? 3 : 4);
    Set(TEXT("r.VolumetricFog.GridPixelSize"),SparseGather ? 16 : 8);
    Set(TEXT("r.VolumetricFog.GridSizeZ"),ReducedGI ? 64 : NativeQuality ? 72 : 128);
    Set(TEXT("r.Lumen.Reflections.DownsampleFactor"),(ReducedReflections || NativeQuality) ? 2 : 1);
    // Reserve dedicated reflection rays for glass, metal and wet pavement.
    Set(TEXT("r.Lumen.Reflections.MaxRoughnessToTrace"),NativeQuality ? .26f : ReducedReflections ? .32f : -1.f);
    Set(TEXT("r.Lumen.Reflections.ScreenSpaceReconstruction.NumSamples"),NativeQuality ? 2 : ReducedReflections ? 3 : 5);
    // At native 4K, reject near-zero contributions in the specular gather.
    Set(TEXT("r.Lumen.Reflections.ScreenSpaceReconstruction.MinWeight"),(ReducedReflections || NativeQuality) ? 1 : 0);
    Set(TEXT("r.DynamicGlobalIlluminationMethod"),Lumen ? 1 : 0);
    Set(TEXT("r.Lumen.DiffuseIndirect.Allow"),Lumen ? 1 : 0);
    Set(TEXT("r.AmbientOcclusionLevels"),GI==0 ? 0 : -1);
    Set(TEXT("r.ReflectionMethod"),Trace ? 1 : Reflections==1 ? 2 : 0);
    Set(TEXT("r.Lumen.Reflections.Allow"),Trace ? 1 : 0);
    Set(TEXT("r.SSR.Quality"),Trace ? 3 : Reflections==1 ? 2 : 0);
    Set(TEXT("r.Shadow.Virtual.SMRT.RayCountDirectional"),High ? (NativeQuality ? 3 : 6) : Fast ? 0 : 2);
    // Keep soft penumbra filtering and sharp local VSM resolution even on Fast
    // so interior point lights (e.g. living room pendant) never show stair-stepped blocks.
    Set(TEXT("r.Shadow.Virtual.SMRT.RayCountLocal"),High ? (NativeQuality ? 2 : 4) : 2);
    Set(TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectional"),High ? -1.5f : Fast ? 0.f : -.5f);
    Set(TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectionalMoving"),High ? -1.5f : Fast ? 0.f : -.5f);
    // Use fewer samples per soft-shadow ray at native Quality. Preserve the
    // number of independent rays and directional map detail at the bench.
    Set(TEXT("r.Shadow.Virtual.SMRT.SamplesPerRayLocal"),NativeQuality ? 2 : 4);
    // The close bench is primarily covered by the directional map. Keep three
    // independent soft-shadow rays and full tile resolution, with two taps per ray.
    Set(TEXT("r.Shadow.Virtual.SMRT.SamplesPerRayDirectional"),NativeQuality ? 2 : 4);
    Set(TEXT("r.Shadow.Virtual.ResolutionLodBiasLocal"),NativeQuality ? .5f : 0.f);
    Set(TEXT("r.ShadowQuality"),High ? 5 : Fast ? 3 : 4);
    Set(TEXT("r.DistanceFieldShadowing"),High ? 1 : 0);
    Set(TEXT("r.VolumetricFog"),Lumen ? 1 : 0);
    Set(TEXT("r.BloomQuality"),Effects==0 ? 0 : Effects>=2 ? 5 : Lumen ? 4 : 2);
    UE_LOG(LogTemp,Display,TEXT("REALISM_DETAIL output=%d vsync=%d aa=%d textures=%d filter=%d foliage=%d sky=%d effects=%d walkFOV=%d evolution=%d"),
        Output,Sync ? Sync->GetInt() : -1,AAMethod(),Textures,2<<Filtering,Foliage,Atmosphere,Effects,WalkingFOV(),int32(bEvolution));
    UE_LOG(LogTemp,Display,TEXT("REALISM_GRAPHICS preset=%d percent=%d limit=%d shadow=%d reflections=%d indirect=%d showFPS=%d"),
        Preset,FMath::RoundToInt(InputScale()),ApplyLimit ? Cap() : -1,Shadows,Reflections,GI,bShowFPS);
}
