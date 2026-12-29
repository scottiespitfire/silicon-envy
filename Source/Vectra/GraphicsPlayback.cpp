#include "VectraLab.h"
#include "WorkshopPawn.h"
#if !UE_BUILD_SHIPPING
#include "StudioRecordings.h"
#include "Camera/CameraComponent.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"
#include "Components/PostProcessComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "InputKeyEventArgs.h"
#include "InputCoreTypes.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"

void AVectraLab::TestGraphics()
{
    auto At=[this](float Time,TFunction<void()> Action)
    {
        FTimerHandle Handle;
        GetWorld()->GetTimerManager().SetTimer(Handle,
            FTimerDelegate::CreateWeakLambda(this,MoveTemp(Action)),Time,false);
    };
    auto Key=[this,&At](float Time,FKey K)
    {
        At(Time,[this,K](){ PlayerOwner->InputKey(FInputKeyEventArgs::CreateSimulated(K,IE_Pressed,1.f)); });
        At(Time+.14f,[this,K](){ PlayerOwner->InputKey(FInputKeyEventArgs::CreateSimulated(K,IE_Released,0.f)); });
    };
    auto Click=[this,&At](float Time,float X,float Y)
    {
        At(Time,[this,X,Y](){ bTestPointer=true; bTestPress=true; TestPointer={X,Y}; });
        At(Time+.18f,[this](){ bTestPointer=false; bTestPress=false; });
    };
    auto Shot=[&At](float Time,FString Name)
    {
        At(Time,[Name](){FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/Name,false,false);});
    };
    auto Passed=MakeShared<bool>(true);
    const auto Verify=[Passed](bool Ok,const TCHAR* Note)
    {
        if(!Ok){*Passed=false;UE_LOG(LogTemp,Error,TEXT("Graphics path failed at %s"),Note);}
    };
    const auto Remapped=[](const Vectra::FWorkshopBindings& Map)
    {
        return Map.Key(EKeys::E)==EKeys::G && Map.Key(EKeys::H)==EKeys::K &&
            Map.Bench(EKeys::Enter)==EKeys::G && Map.Bench(EKeys::H)==EKeys::H;
    };
    // The graphics launcher gives both processes the same isolated UserDir.
    // Preserve exact pre-test strings, including the absence of default keys.
    const auto ProfileMix=[this,Verify](bool Restore)
    {
        constexpr const TCHAR* Backup=TEXT("VectraGraphicsAudioTest");
        for(const TCHAR* Name:{TEXT("EffectsGain"),TEXT("EnvironmentGain"),TEXT("InterfaceGain")})
        {
            FString Original;
            if (!Restore)
            {
                if (!GConfig->GetString(TEXT("Workshop"),Name,Original,GGameUserSettingsIni))
                    Original=TEXT("unset");
                GConfig->SetString(Backup,Name,*Original,GGameUserSettingsIni);
            }
            else if (!GConfig->GetString(Backup,Name,Original,GGameUserSettingsIni))
                Verify(false,TEXT("missing mix snapshot in isolated graphics profile"));
            else
            {
                const bool Absent=Original==TEXT("unset");
                if (Absent) GConfig->RemoveKey(TEXT("Workshop"),Name,GGameUserSettingsIni);
                else GConfig->SetString(TEXT("Workshop"),Name,*Original,GGameUserSettingsIni);
                FString Result;
                const bool Found=GConfig->GetString(TEXT("Workshop"),Name,Result,GGameUserSettingsIni);
                Verify(Absent ? !Found : Found && Result==Original,TEXT("restore original audio preference"));
            }
        }
        if (Restore) GConfig->EmptySection(Backup,GGameUserSettingsIni);
        GConfig->Flush(false,GGameUserSettingsIni);
        Vectra::ReadStudioMix(GetWorld());
    };
    const auto CheckMix=[this,Verify](const TCHAR* Note)
    {
        Verify(FMath::IsNearlyEqual(Vectra::FxGain(GetWorld()),.50f) &&
            FMath::IsNearlyEqual(Vectra::AmbienceGain(GetWorld()),.75f) &&
            FMath::IsNearlyEqual(Vectra::NoticeGain(GetWorld()),.95f),Note);
    };
    auto Value=[](const TCHAR* Name)
    {
        auto* C=IConsoleManager::Get().FindConsoleVariable(Name);
        return C ? C->GetInt() : -99;
    };
    auto RoomLighting=[this](float Gather,float Reflections){
        const auto* Post=Office ? Office->FindComponentByClass<UPostProcessComponent>() : nullptr;
        return Post && FMath::IsNearlyEqual(Post->Settings.LumenFinalGatherQuality,Gather) &&
            FMath::IsNearlyEqual(Post->Settings.LumenReflectionQuality,Reflections);
    };
    // Inspect the real components as well as preferences. In particular, a
    // saved lens index alone does not prove the player camera changed.
    const auto FoliageApplied=[this](bool Dense)
    {
        if(!Office) return false;
        int32 Drawn=0,Hidden=0;
        TInlineComponentArray<UProceduralMeshComponent*> Parts(Office.Get());
        for(auto* Part:Parts)
        {
            if(!Part->ComponentHasTag(TEXT("WindBorder"))) continue;
            if(Part->GetVisibleFlag()) ++Drawn;
            else ++Hidden;
        }
        return Drawn>0 && (Dense ? Hidden==0 : Hidden>0);
    };
    const auto Advanced=[this,Value,Verify,FoliageApplied]()
    {
        // The title intentionally shows full detail. During gameplay the two
        // card actors and secondary monitor slots must follow the same tier.
        if (!bTitle)
        {
            int32 Tops=0;
            for(auto* Part:Office->GetComponentsByTag(UProceduralMeshComponent::StaticClass(),TEXT("LocalTimberTop")))
            {
                auto* Top=CastChecked<UProceduralMeshComponent>(Part);
                auto* Mat=Cast<UMaterialInstanceDynamic>(Top->GetMaterial(0));
                auto* Sec=Top->GetProcMeshSection(0);
                const bool OfficeDesk=Top->ComponentHasTag(TEXT("HomeOfficeGroup"));
                Verify(OfficeDesk || Top->ComponentHasTag(TEXT("EquipBench")),TEXT("worktop moves with furniture"));
                Verify(Sec && Mat && Mat->K2_GetScalarParameterValue(TEXT("World"))==0.f &&
                    Mat->K2_GetScalarParameterValue(TEXT("SurfaceSlot"))==0.f &&
                    FMath::IsNearlyEqual(Mat->K2_GetScalarParameterValue(TEXT("MinRoughness")),.30f) &&
                    Mat->K2_GetScalarParameterValue(TEXT("Grain"))>.09f,TEXT("local satin oak mapping"));
                if(!Sec) continue;
                const FVector Extent=Sec->SectionLocalBox.GetSize();
                Verify(Extent.Equals(OfficeDesk ? FVector(79,180,3) : FVector(79.7,190,4.06),.001),TEXT("timber dimensions"));
                Verify(FMath::IsNearlyEqual(Sec->SectionLocalBox.Max.Z,OfficeDesk ? 75. : 80.06,.001),TEXT("worktop height"));
                const auto& V=Sec->ProcVertexBuffer;
                const auto& Tri=Sec->ProcIndexBuffer;
                bool Valid=Tri.Num()>0;
                for(int32 I=0; I+2<Tri.Num(); I+=3)
                {
                    const auto& A=V[Tri[I]];
                    const auto& B=V[Tri[I+1]];
                    const auto& C=V[Tri[I+2]];
                    const FVector Cross=(B.Position-A.Position)^(C.Position-A.Position);
                    const FVector2D U=B.UV0-A.UV0,W=C.UV0-A.UV0;
                    Valid &= (Cross | A.Normal)<-1.e-8 && FMath::Abs(U.X*W.Y-U.Y*W.X)>1.e-12;
                }
                Verify(Valid,TEXT("nondegenerate timber faces and UVs"));
                Tops|=OfficeDesk ? 1 : 2;
            }
            Verify(Tops==3,TEXT("home and workbench wood"));
            // Check the actual generated fence at grazing angles. Each
            // picket has two seams, a vertical grain and five exposed faces.
            int32 Boards=0,RoadsideBoards=0,Blossoms=0;
            for(auto* Part:Office->GetComponentsByTag(UProceduralMeshComponent::StaticClass(),TEXT("CedarFacing")))
            {
                auto* Face=CastChecked<UProceduralMeshComponent>(Part);
                auto* Finish=Cast<UMaterialInstanceDynamic>(Face->GetMaterial(0));
                auto* Sec=Face->GetProcMeshSection(0);
                Verify(Sec && Finish && Finish->K2_GetScalarParameterValue(TEXT("World"))==0.f &&
                    Finish->K2_GetScalarParameterValue(TEXT("Grain"))>.09f,TEXT("cedar local grain"));
                if(!Sec) continue;
                const auto& V=Sec->ProcVertexBuffer;
                const auto& Tri=Sec->ProcIndexBuffer;
                bool Valid=V.Num()>0 && V.Num()%12==0 && Tri.Num()==30*(V.Num()/12);
                for(int32 I=0;I+11<V.Num();I+=12)
                {
                    const FVector2D UV=V[I+6].UV0-V[I].UV0;
                    const FVector Rise=V[I+6].Position-V[I].Position;
                    // The low run by the road uses a 43 cm core plus 1 cm of facing.
                    // Identify it by position so an undersized privacy board still fails.
                    const bool bRoadside=V[I].Position.Y < -800.;
                    if(bRoadside) ++RoadsideBoards;
                    Valid &= bRoadside ? FMath::Abs(Rise.Z-44.)<.01 : Rise.Z>150.;
                    Valid &= FMath::Abs(UV.X*106.-Rise.Z)<.01 && FMath::Abs(UV.Y)<.001;
                    if(I>0) Valid &= !V[I].UV0.Equals(V[I-12].UV0,.00001);
                    ++Boards;
                }
                for(int32 I=0;Valid && I+2<Tri.Num();I+=3)
                {
                    const auto& A=V[Tri[I]];
                    const FVector AB=V[Tri[I+1]].Position-A.Position,AC=V[Tri[I+2]].Position-A.Position;
                    Valid &= ((AB^AC)|A.Normal)<-1.e-6;
                }
                Verify(Valid,TEXT("cedar grain scale, variation and winding"));
            }
            // All three sections must share visibility and the wind pivot.
            // This catches a detached flower head even at zero wind.
            for(auto* Part:Office->GetComponentsByTag(UProceduralMeshComponent::StaticClass(),TEXT("WindGarden")))
            {
                auto* Plant=CastChecked<UProceduralMeshComponent>(Part);
                if(Plant->GetNumSections()!=3) continue;
                bool Valid=true;
                for(int32 Slot=0;Slot<3;++Slot)
                {
                    const auto* Sec=Plant->GetProcMeshSection(Slot);
                    Valid &= Sec && !Sec->ProcIndexBuffer.IsEmpty() && Plant->GetMaterial(Slot)!=nullptr;
                }
                if(Valid) ++Blossoms;
            }
            UE_LOG(LogTemp,Display,TEXT("ENVY_YARD_CHECK boards=%d flowerGroups=%d roadside=%d"),Boards,Blossoms,RoadsideBoards);
            Verify(RoadsideBoards==167,TEXT("low roadside cedar count"));
            Verify(Boards==496 && Blossoms>0,TEXT("both cedar runs and joined flowers"));
            const float ExpectedTier=LastVisualStage>0 ? 1.f : 0.f;
            int32 Cards=0,Secondary=0,Wrong=0;
            for (AActor* Root:{Office.Get(),Pivot ? Pivot->GetOwner() : nullptr,ReferenceRig.Get(),RadioRig.Get()})
            {
                if (!Root) continue;
                TInlineComponentArray<UMeshComponent*> Meshes(Root);
                for (auto* Mesh:Meshes)
                    for (int32 Slot=0;Slot<Mesh->GetNumMaterials();++Slot)
                    {
                        auto* Finish=Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(Slot));
                        if (!Finish || Finish->GetMaterial()!=Surface->GetMaterial()) continue;
                        if (Root==ReferenceRig.Get() || (Pivot && Root==Pivot->GetOwner())) ++Cards;
                        if (Slot>0) ++Secondary;
                        if (Finish->K2_GetScalarParameterValue(TEXT("DetailTier"))!=ExpectedTier) ++Wrong;
                    }
            }
            UE_LOG(LogTemp,Display,TEXT("ENVY_FINISH_CHECK tier=%d cardSlots=%d secondary=%d wrong=%d"),LastVisualStage,Cards,Secondary,Wrong);
            Verify(LastVisualStage==0 && Cards>0 && Secondary>0 && Wrong==0,TEXT("Evolution card rigs and secondary slots"));
        }
        const auto* Eyes=Walker ? Walker->FindComponentByClass<UCameraComponent>() : nullptr;
        Verify(Graphics.bEvolution && Graphics.Temporal==2 && Graphics.Lens==3 &&
            Graphics.Textures==0 && Graphics.Filtering==0 && Graphics.Foliage==0 &&
            Graphics.Atmosphere==2 && Graphics.Effects==1 && Graphics.Motion==1 &&
            Graphics.Focus==1 && Graphics.Grain==1 && Graphics.Fringe==1 && Graphics.Vignette==0 &&
            Graphics.Sharpen==2,TEXT("advanced preferences"));
        Verify(Eyes && FMath::IsNearlyEqual(Eyes->FieldOfView,95.f) &&
            FMath::IsNearlyEqual(Eyes->PostProcessSettings.MotionBlurAmount,.15f) &&
            FMath::IsNearlyEqual(Eyes->PostProcessSettings.DepthOfFieldFocalDistance,145.f) &&
            FMath::IsNearlyEqual(Eyes->PostProcessSettings.FilmGrainIntensity,.18f) &&
            FMath::IsNearlyEqual(Eyes->PostProcessSettings.SceneFringeIntensity,.45f) &&
            FMath::IsNearlyZero(Eyes->PostProcessSettings.VignetteIntensity),TEXT("walking camera effects"));
        Verify(Value(TEXT("r.AntiAliasingMethod"))==4 && Value(TEXT("r.MipMapLODBias"))==2 &&
            Value(TEXT("r.MaxAnisotropy"))==2 && Value(TEXT("r.MotionBlurQuality"))==3 &&
            Value(TEXT("r.SkyAtmosphere.FastSkyLUT.SampleCountMax"))==48 &&
            Value(TEXT("r.TSR.History.ScreenPercentage"))==100 && FoliageApplied(false),
            TEXT("advanced engine values and procedural foliage"));
    };
    if(FParse::Param(FCommandLine::Get(),TEXT("VectraGraphicsRestart")))
    {
        const auto ExpectedSlot=MakeShared<int32>(INDEX_NONE);
        const auto TitleIntact=[this,ExpectedSlot](){
            return bTitle && SelectedSlot==*ExpectedSlot && ActiveSlot<0 && Mode->bCompanyPaused &&
                !Walker->IsActorTickEnabled() && PlayerOwner->bShowMouseCursor && Confirmation==EPrompt::None;
        };
        At(1.8f,[this,Verify,Value,ExpectedSlot,Advanced,CheckMix,ProfileMix,Remapped](){
            // The walking pawn loaded its own bindings during BeginPlay in this new process.
            Verify(Remapped(Walker->Bindings),TEXT("walking and workbench keys persisted on restart"));
            // Automated startup intentionally skips normal user preferences.
            Vectra::ReadStudioMix(GetWorld());
            CheckMix(TEXT("three independent mix levels on fresh restart"));
            ProfileMix(true);
            Advanced();
            Verify(Graphics.Preset==3 && Graphics.GI==0 && Graphics.Reflections==1 &&
                Graphics.Shadows==0 && Graphics.bShowFPS && Graphics.Cap()==100 &&
                Graphics.Percent()==100 && Value(TEXT("r.ReflectionMethod"))==2 &&
                Value(TEXT("t.MaxFPS"))==100,TEXT("preferences on fresh restart"));
            Verify(Graphics.ReflexMatches(Graphics.bReflexAvailable ? 1 : 0),TEXT("Reflex preference after restart"));
            UE_LOG(LogTemp,Display,TEXT("VECTRA_REFLEX_RESTORED active=%d latencyMs=%.3f"),
                Graphics.AppliedReflex,Graphics.ReflexLatencyMs());
            OpenTitle();
            *ExpectedSlot=SelectedSlot;
            Verify(!bTitleSlots && TitleCursor==0 && SelectedSlot==0 &&
                SlotStatus[0]==Vectra::ESaveStatus::Empty && SlotStatus[1]==Vectra::ESaveStatus::Empty &&
                SlotStatus[2]==Vectra::ESaveStatus::Empty,TEXT("empty graphics test profile opens on New Game"));
        });
        Key(2.12f,EKeys::Down);
        At(2.39f,[this,Verify,TitleIntact](){
            Verify(TitleIntact() && !bTitleSlots && TitleCursor==1 && !bSettings,
                TEXT("Down moves the main action without selecting a company"));
        });
        Click(2.50f,260,635);
        At(2.92f,[this,Verify,TitleIntact](){
            Verify(TitleIntact() && !bTitleSlots && bSettings && !bSettingsKeys && !bSettingsGraphics,
                TEXT("open general settings without loading the selected slot"));
        });
        Shot(3.10f,TEXT("TitleSettings.png"));
        Click(3.46f,564,737); // In-game Main Menu location is inert on the title.
        Click(3.82f,922,158);
        At(4.16f,[this,Verify,TitleIntact](){
            Verify(TitleIntact() && bSettings && bSettingsKeys && !bSettingsGraphics,TEXT("title controls tab"));
        });
        Click(4.39f,1131,158);
        At(4.78f,[this,Verify,TitleIntact](){
            Verify(TitleIntact() && bSettings && bSettingsGraphics && !bSettingsKeys,TEXT("title graphics tab"));
        });
        Shot(4.93f,TEXT("TitleGraphics.png"));
        Key(5.32f,EKeys::Escape);
        At(5.69f,[this,Verify,TitleIntact](){
            Verify(TitleIntact() && !bTitleSlots && !bSettings,TEXT("Escape returns to the same title slot"));
        });
        Shot(5.82f,TEXT("TitleReturn.png"));
        Key(6.62f,EKeys::S);
        At(6.94f,[this,Verify,TitleIntact,ExpectedSlot](){
            Verify(TitleIntact() && bTitleSlots && !bSettings,TEXT("keyboard opens the empty picker"));
            *ExpectedSlot=1;
        });
        Key(7.10f,EKeys::Down);
        At(7.42f,[this,Verify,TitleIntact](){
            Verify(TitleIntact() && bTitleSlots && !bSettings,TEXT("Down selects the second slot inside picker"));
        });
        Key(7.56f,EKeys::G);
        At(7.92f,[this,Verify,TitleIntact](){
            Verify(TitleIntact() && bTitleSlots && bSettings && bSettingsGraphics,TEXT("title direct graphics key"));
        });
        Click(8.12f,1191,737);
        At(8.48f,[this,Verify,TitleIntact](){
            Verify(TitleIntact() && bTitleSlots && !bSettings,TEXT("title Back button retains selected slot"));
        });
        Key(8.71f,EKeys::F10);
        At(9.08f,[this,Verify,TitleIntact](){
            Verify(TitleIntact() && bTitleSlots && bSettings && !bSettingsKeys && !bSettingsGraphics,TEXT("title settings key"));
        });
        Key(9.30f,EKeys::A);
        At(9.67f,[this,Verify,TitleIntact](){
            Verify(TitleIntact() && bTitleSlots && bSettings && bSettingsAudio && AudioRow==0 &&
                !bSettingsKeys && !bSettingsGraphics,TEXT("title audio shortcut retains selected slot"));
        });
        Click(9.91f,1315,158);
        At(10.35f,[this,Verify,TitleIntact](){
            Verify(TitleIntact() && bTitleSlots && !bSettings,TEXT("close settings without entering play"));
        });
        Key(10.52f,EKeys::F10);
        Key(10.94f,EKeys::K);
        Click(11.38f,644,739); // Restore defaults.
        At(11.69f,[this,Verify,TitleIntact,Remapped](){
            Verify(TitleIntact() && bSettingsKeys && Walker->Bindings.bReset && Remapped(Walker->Bindings),
                TEXT("restore awaits confirmation on title"));
        });
        Key(11.85f,EKeys::Enter);
        At(12.20f,[this,Verify,TitleIntact](){
            const Vectra::FWorkshopBindings Defaults;
            Vectra::FWorkshopBindings Reloaded;
            Reloaded.Load();
            Verify(TitleIntact() && bSettingsKeys && !Walker->Bindings.Waiting(),TEXT("reset stays in Controls"));
            for (int32 I=0;I<Vectra::FWorkshopBindings::Count;++I)
                Verify(Walker->Bindings.Display(I)==Defaults.Display(I) && Reloaded.Display(I)==Defaults.Display(I),
                    TEXT("all active and stored keys restored"));
        });
        Key(12.38f,EKeys::Escape);
        At(12.82f,[this,Verify,Passed,TitleIntact](){
            Verify(TitleIntact() && bTitleSlots && !bSettings,TEXT("reset leaves title and slot untouched"));
            if(*Passed) { UE_LOG(LogTemp,Display,TEXT("VECTRA_GRAPHICSRESTART_PASS")); }
            FPlatformMisc::RequestExit(false);
        });
        return;
    }
    Key(.62f,EKeys::Escape);
    Click(1.37f,1131,158);
    At(1.88f,[this,Verify](){
        Verify(bSettings && bSettingsGraphics && Mode->bCompanyPaused,TEXT("graphics tab"));
        Verify(!Graphics.bEvolution && Graphics.WalkingFOV()==87 && Graphics.OutputChoices==0,
            TEXT("full fidelity by default and offscreen output protected"));
    });
    Shot(2.12f,TEXT("Graphics.png"));
    auto CheckReflex=[this,Verify,&At](float Time,int ModeIndex)
    {
        At(Time,[this,Verify,ModeIndex](){
            const int Expected=Graphics.bReflexAvailable ? ModeIndex : 0;
            Verify(Graphics.ReflexMode==Expected && Graphics.ReflexMatches(Expected),TEXT("Reflex tick and marker state"));
            UE_LOG(LogTemp,Display,TEXT("VECTRA_REFLEX_TEST request=%d available=%d active=%d latencyMs=%.3f"),
                ModeIndex,int32(Graphics.bReflexAvailable),Graphics.AppliedReflex,Graphics.ReflexLatencyMs());
        });
    };
    CheckReflex(2.17f,0);
    Click(2.38f,698,675);
    CheckReflex(2.70f,1);
    // Keep transitions well clear of full-resolution screenshot readbacks.
    Click(5.73f,858,675);
    CheckReflex(6.08f,2);
    Click(6.84f,538,675);
    CheckReflex(7.22f,0);
    Click(8.18f,698,675);
    CheckReflex(8.45f,1);
    Click(2.81f,638,322);
    Click(3.32f,698,384);
    Click(3.88f,818,632);
    At(4.30f,[this,Verify,Value](){
        Verify(Graphics.Percent()==67 && Value(TEXT("r.ScreenPercentage"))==67 &&
            Graphics.Cap()==100 && Value(TEXT("t.MaxFPS"))==100 && Graphics.bShowFPS,TEXT("scale cap FPS"));
    });
    Click(4.36f,770,260);
    At(4.96f,[this,Verify,Value,RoomLighting](){
        Verify(Graphics.Preset==FRealismGraphics::Studio && Graphics.Shadows==1 &&
            Graphics.GI==3 && Graphics.Reflections==3 && Graphics.Percent()==67 &&
            Value(TEXT("r.Lumen.Reflections.DownsampleFactor"))==2 &&
            Value(TEXT("r.Lumen.ScreenProbeGather.DownsampleFactor"))==32 &&
            Value(TEXT("r.DynamicGlobalIlluminationMethod"))==1 &&
            Value(TEXT("r.ReflectionMethod"))==1 && RoomLighting(1.f,1.f),
            TEXT("studio with independent render scale"));
    });
    Shot(4.74f,TEXT("GraphicsScaled.png"));
    Click(5.38f,858,260);
    At(6.27f,[this,Verify,Value,RoomLighting](){
        Verify(Graphics.Preset==2 && Value(TEXT("r.ReflectionMethod"))==1 &&
           Value(TEXT("r.DynamicGlobalIlluminationMethod"))==1 && Graphics.Percent()==67 &&
           Value(TEXT("r.Lumen.Reflections.DownsampleFactor"))==1 &&
           Value(TEXT("r.Lumen.ScreenProbeGather.DownsampleFactor"))==16 &&
           RoomLighting(2.f,1.45f),TEXT("quality"));
        Graphics.ScaleIndex=3;
        Graphics.Configure(false);
        Verify(Value(TEXT("r.HZBOcclusion"))==1 &&
            Value(TEXT("r.TemporalAA.Quality"))==2 &&
            Value(TEXT("r.Lumen.ScreenProbeGather.TracingOctahedronResolution"))==5 &&
            Value(TEXT("r.Lumen.ScreenProbeGather.DownsampleFactor"))==32 &&
            Value(TEXT("r.Lumen.ScreenProbeGather.IntegrateDownsampleFactor"))==2 &&
            Value(TEXT("r.Lumen.ScreenProbeGather.ShortRangeAO"))==1 &&
            Value(TEXT("r.ScreenPercentage"))==100 &&
            Value(TEXT("r.SecondaryScreenPercentage.GameViewport"))==100 &&
            RoomLighting(2.f,1.45f) &&
            Value(TEXT("r.AntiAliasingMethod"))==Graphics.AAMethod() &&
            Value(TEXT("r.Shadow.Virtual.SMRT.RayCountDirectional"))==3 &&
            Value(TEXT("r.Shadow.Virtual.SMRT.RayCountLocal"))==2 &&
            Value(TEXT("r.VolumetricFog.GridPixelSize"))==16 &&
            Value(TEXT("r.VolumetricFog.GridSizeZ"))==72 &&
            Value(TEXT("r.Lumen.Reflections.ScreenSpaceReconstruction.NumSamples"))==2 &&
            IConsoleManager::Get().FindConsoleVariable(TEXT("r.Lumen.Reflections.MaxRoughnessToTrace")) &&
            FMath::IsNearlyEqual(IConsoleManager::Get().FindConsoleVariable(
                TEXT("r.Lumen.Reflections.MaxRoughnessToTrace"))->GetFloat(),.26f) &&
            Value(TEXT("r.Lumen.Reflections.DownsampleFactor"))==2 &&
            Value(TEXT("r.DynamicGlobalIlluminationMethod"))==1,TEXT("native quality gather"));
        Graphics.ScaleIndex=1;
        Graphics.Configure(false);
        Verify(Value(TEXT("r.HZBOcclusion"))==0 &&
            Value(TEXT("r.TemporalAA.Quality"))==1 &&
            Value(TEXT("r.Lumen.ScreenProbeGather.TracingOctahedronResolution"))==8 &&
            Value(TEXT("r.Lumen.ScreenProbeGather.DownsampleFactor"))==16 &&
            Value(TEXT("r.Lumen.ScreenProbeGather.IntegrateDownsampleFactor"))==1 &&
            Value(TEXT("r.Lumen.Reflections.DownsampleFactor"))==1,TEXT("scaled quality restore"));
    });
    Click(6.57f,538,260);
    At(7.26f,[this,Verify,Value](){
        Verify(Graphics.Preset==0 && Value(TEXT("r.ReflectionMethod"))==0 &&
           Value(TEXT("r.Shadow.Virtual.SMRT.RayCountDirectional"))==0,TEXT("performance"));
    });
    Click(7.48f,698,508);
    Click(7.92f,878,322);
    At(8.47f,[this,Verify,Value](){
        Verify(Graphics.Preset==3 && Value(TEXT("r.ReflectionMethod"))==2 &&
            Value(TEXT("r.ScreenPercentage"))==100,TEXT("manual"));
        // This opt-in test has a private -UserDir. Use the engine's registered
        // GameUserSettings branch, as play does, and let a NEW process read it.
        Graphics.Write(GGameUserSettingsIni);
        GConfig->Flush(false,GGameUserSettingsIni);
        UE_LOG(LogTemp,Display,TEXT("VECTRA_GRAPHICS_WRITTEN %s"),*GGameUserSettingsIni);
    });
    Key(8.83f,EKeys::K);
    Key(9.24f,EKeys::G);
    // The last click now focused Reflex. Move through Preset to Scale.
    Key(9.49f,EKeys::Down);
    Key(9.70f,EKeys::Down);
    Key(9.92f,EKeys::Left);
    At(10.17f,[this,Verify](){Verify(bSettingsGraphics && !bSettingsKeys && Graphics.ScaleIndex==2,TEXT("keyboard"));});
    Click(10.34f,878,322);
    Click(10.74f,698,260);
    Key(11.18f,EKeys::Escape);
    Shot(12.83f,TEXT("ActualFPS.png"));
    At(13.70f,[this,Verify](){
        Verify(!bSettings && !Mode->bCompanyPaused && MeasuredFPS>0,TEXT("resume and measure"));
    });
    Key(14.00f,EKeys::F10);
    Key(14.46f,EKeys::G);
    // Test both upper presets at 50% to bound history allocation at UHD.
    Click(14.91f,518,321);
    Click(15.36f,1005,260);
    At(15.85f,[this,Verify,Value](){
        Verify(Graphics.Preset==FRealismGraphics::Ultra && Graphics.Percent()==50 &&
            Value(TEXT("r.TSR.History.ScreenPercentage"))==125,TEXT("Ultra preset"));
    });
    Click(16.06f,1202,260);
    At(16.69f,[this,Verify,Value,FoliageApplied](){
        Verify(Graphics.Preset==FRealismGraphics::Cinematic && Graphics.Percent()==50 &&
            Value(TEXT("r.TSR.History.ScreenPercentage"))==150 && FoliageApplied(true),
            TEXT("Cinematic preset"));
    });
    Click(17.03f,538,260);
    Click(17.61f,698,504);
    Click(18.03f,878,321);
    Click(18.44f,544,739);
    Click(18.83f,852,382);
    Click(19.24f,538,443);
    Click(19.65f,518,504);
    Click(20.07f,538,565);
    Click(20.48f,756,621);
    Click(20.89f,638,669);
    Shot(21.32f,TEXT("GraphicsDetail.png"));
    Key(21.98f,EKeys::Three);
    Key(22.39f,EKeys::Right);
    Click(22.79f,698,321);
    Click(23.17f,698,382);
    Click(23.55f,698,443);
    Click(23.93f,698,504);
    Click(24.34f,538,565);
    Click(24.75f,858,621);
    Click(25.20f,818,669);
    At(25.64f,[this,Advanced,Verify](){
        Advanced();
        Verify(Graphics.Shadows==0 && Graphics.GI==0 && Graphics.Reflections==1 &&
            Graphics.Percent()==100 && Graphics.Cap()==100 && Graphics.bShowFPS,
            TEXT("visual progression preserves player graphics controls"));
        Graphics.Write(GGameUserSettingsIni);
        GConfig->Flush(false,GGameUserSettingsIni);
    });
    Shot(25.88f,TEXT("GraphicsCamera.png"));
    Key(26.65f,EKeys::Escape);
    At(27.23f,[this,Verify,ProfileMix](){
        Verify(!bSettings && !Mode->bCompanyPaused,TEXT("exit advanced controls"));
        ProfileMix(false);
    });
    const bool InitialMute=bMuted;
    const int32 InitialMusic=MusicLevel,InitialStation=RadioStation;
    Key(27.48f,EKeys::F10);
    Click(27.97f,790,158);
    At(28.25f,[this,Verify](){
        Verify(bSettings && bSettingsAudio && !bSettingsGraphics && !bSettingsKeys &&
            Mode->bCompanyPaused && AudioRow==0,TEXT("audio tab by pointer"));
    });
    Click(28.38f,590,325); // Effects 50%.
    Key(28.77f,EKeys::Down);
    Key(29.11f,EKeys::Home);
    At(29.37f,[this,Verify](){
        Verify(AudioRow==1 && FMath::IsNearlyZero(Vectra::AmbienceGain(GetWorld())) &&
            FMath::IsNearlyEqual(Vectra::FxGain(GetWorld()),.5f),TEXT("Home silences only the selected row"));
    });
    Key(29.47f,EKeys::Right);
    At(29.82f,[this,Verify](){
        Verify(FMath::IsNearlyEqual(Vectra::AmbienceGain(GetWorld()),.05f),TEXT("keyboard audio step"));
        bTestPress=bTestPointer=bTestHeld=true;
        TestPointer={466,462};
    });
    At(30.11f,[this,Verify](){
        Verify(AudioDrag==1 && FMath::IsNearlyEqual(Vectra::AmbienceGain(GetWorld()),.25f),TEXT("audio drag starts"));
        TestPointer={714,599}; // Cross Interface without giving it the drag.
    });
    At(30.40f,[this](){ bTestHeld=false; });
    At(30.67f,[this,Verify](){
        bTestPointer=bTestPress=false;
        Verify(AudioDrag==INDEX_NONE && AudioRow==1 && FMath::IsNearlyEqual(Vectra::AmbienceGain(GetWorld()),.75f),
            TEXT("drag stays with Environment until release"));
    });
    Key(30.81f,EKeys::Tab);
    Key(31.13f,EKeys::End);
    Key(31.45f,EKeys::Left);
    Key(31.78f,EKeys::M);
    At(32.06f,[this,Verify,CheckMix,InitialMute](){
        Verify(AudioRow==2 && bMuted!=InitialMute,TEXT("master mute from audio tab"));
        CheckMix(TEXT("mute retains channel levels"));
    });
    const bool OriginalTone46=bRoomTone46;
    Key(32.18f,EKeys::M);
    Key(32.32f,EKeys::T);
    At(32.49f,[this,OriginalTone46,Verify,CheckMix](){
        Verify(bRoomTone46!=OriginalTone46,TEXT("room tone toggled"));
        CheckMix(TEXT("room tone keeps effects, environment and interface levels"));
    });
    Shot(32.59f,TEXT("Audio.png"));
    Key(32.73f,EKeys::PageDown);
    At(32.94f,[this,Verify](){Verify(AudioRow==5,TEXT("show entertainment volume"));});
    Shot(32.98f,TEXT("AudioCast54.png"));
    Key(33.08f,EKeys::T);
    Key(33.34f,EKeys::Escape);
    At(33.85f,[this,Verify,CheckMix,InitialMusic,InitialStation,InitialMute](){
        Verify(!bSettings && !bSettingsAudio && !Mode->bCompanyPaused && bMuted==InitialMute &&
            MusicLevel==InitialMusic && RadioStation==InitialStation,TEXT("audio exit preserves music and master"));
        CheckMix(TEXT("independent mix after closing settings"));
    });
    // This launcher uses a fresh, private profile. Extend the same interaction
    // path after the original graphics/audio assertions. No action edits the map directly.
    const auto InitialHints=MakeShared<bool>(false);
    At(34.00f,[this,InitialHints](){ *InitialHints=bWalkHints; });
    Key(34.12f,EKeys::F10);
    Key(34.54f,EKeys::K);
    Click(34.96f,790,290); // Interact.
    Key(35.38f,EKeys::W);
    At(35.69f,[this,Verify](){
        const auto& Map=Walker->Bindings;
        Verify(bSettingsKeys && Mode->bCompanyPaused && Map.bCapture && Map.Notice.Contains(TEXT("Forward")) &&
            Map.Key(EKeys::W)==EKeys::W && Map.Key(EKeys::E)==EKeys::E,TEXT("walk conflict identifies occupied row"));
    });
    Key(35.82f,EKeys::Escape);
    At(36.13f,[this,Verify](){
        Verify(bSettings && bSettingsKeys && !Walker->Bindings.Waiting() && Walker->Bindings.Key(EKeys::E)==EKeys::E,
            TEXT("Escape cancels capture only"));
    });
    Key(36.28f,EKeys::Enter);
    Key(36.68f,EKeys::G); // Must bind, not open Graphics.
    At(37.00f,[this,Verify](){
        Verify(bSettingsKeys && !bSettingsGraphics && !Walker->Bindings.Waiting() &&
            Walker->Bindings.Key(EKeys::E)==EKeys::G,TEXT("tab key captured as interaction"));
    });
    Key(37.13f,EKeys::Right); // Workbench tool, same row.
    Key(37.53f,EKeys::Enter);
    Key(37.93f,EKeys::One);
    At(38.25f,[this,Verify](){
        const auto& Map=Walker->Bindings;
        Verify(Map.bCapture && Map.Notice.Contains(TEXT("layouts")) && Map.Bench(EKeys::Enter)==EKeys::Enter,
            TEXT("workbench layout shortcut protected"));
    });
    Key(38.39f,EKeys::G); // Reuse across contexts.
    Click(38.81f,790,326);
    Key(39.21f,EKeys::K);
    At(39.53f,[this,Verify,Remapped](){
        Verify(bSettingsKeys && !Walker->Bindings.Waiting() && Remapped(Walker->Bindings),
            TEXT("independent walking and tool actions share a key"));
    });
    Shot(39.64f,TEXT("Controls.png"));
    Click(40.49f,790,362);
    Key(40.91f,EKeys::F);
    At(41.21f,[this,Verify](){
        const auto& Map=Walker->Bindings;
        Verify(Map.bCapture && Map.Notice.Contains(TEXT("decorating")) && Map.Key(EKeys::B)==EKeys::B,
            TEXT("paint shortcut protected from decor toggle"));
    });
    Click(41.35f,379,739); // Cancel capture.
    Key(41.77f,EKeys::Delete);
    At(42.09f,[this,Verify,Remapped](){
        Verify(Walker->Bindings.bReset && Remapped(Walker->Bindings),TEXT("keyboard reset requests confirmation"));
    });
    Key(42.21f,EKeys::Escape);
    At(42.53f,[this,Verify,Remapped](){
        Verify(bSettingsKeys && !Walker->Bindings.Waiting() && Remapped(Walker->Bindings),
            TEXT("cancel reset retains changes"));
    });
    Key(42.65f,EKeys::Tab);
    At(42.95f,[this,Verify](){
        Verify(bSettingsKeys && Walker->Bindings.bReference,TEXT("keyboard opens shortcuts reference"));
    });
    Key(43.10f,EKeys::Escape);
    At(43.21f,[this,Verify](){
        Verify(bSettings && bSettingsKeys && !Walker->Bindings.bReference && Mode->bCompanyPaused,
            TEXT("Escape returns from shortcuts to controls without resuming play"));
    });
    Key(43.31f,EKeys::Escape);
    Key(43.52f,EKeys::H);
    At(43.82f,[this,Verify,InitialHints](){
        Verify(!bSettings && !Mode->bCompanyPaused && bWalkHints==*InitialHints,TEXT("previous walk key inactive"));
    });
    Key(43.96f,EKeys::K);
    At(44.34f,[this,Passed,Verify,InitialHints,CheckMix,ProfileMix](){
        Verify(!bSettings && bWalkHints!=*InitialHints,TEXT("new walk key toggles guide in play"));
        CheckMix(TEXT("remapping preserves audio preferences"));
        // SavePreferences skips automated runs. Flush the real mixer setters'
        // cache here, just as this route does for graphics. Roll back on failure.
        if (*Passed) GConfig->Flush(false,GGameUserSettingsIni);
        else { Walker->Bindings.Restore(); ProfileMix(true); }
        if(*Passed){ UE_LOG(LogTemp,Display,TEXT("VECTRA_GRAPHICS_PASS")); }
        FPlatformMisc::RequestExit(false);
    });
}
#endif
