#include "VectraLab.h"
#include "StudioCues.h"
#include "StudioRecordings.h"
#include "IdentityResources.h"
#include "Misc/App.h"
#include "LocalVertexFactory.h"
#include "PSOPrecache.h"
#include "GPUHardware.h"
#include "Components/TextRenderComponent.h"
#include "WorldClock.h"
#include "FirstOffice.h"
#include "Apartment.h"
#include "BenchmarkTelemetry.h"
#include "WorkshopPawn.h"
#include "WorkshopRooms.h"
#include "WorkshopDelivery.h"
#include "WorkshopAudio.h"
#include "BenchFanAudio.h"
#include "WorkshopRadioProp.h"
#include "WorkshopRadioAudio.h"
#include "Components/AudioComponent.h"
#include "WorkshopYard.h"
#include "WorkshopMonitor.h"
#include "Misc/ConfigCacheIni.h"

#include "Camera/CameraActor.h"
#include "LoftLighting.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/Material.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UObject/ConstructorHelpers.h"

#if !UE_BUILD_SHIPPING
namespace
{
    constexpr float PlaybackBenchmarkSeconds = 1.8f;

    bool UseShortBenchmark()
    {
        const TCHAR* Args = FCommandLine::Get();
        if (FParse::Param(Args,TEXT("VectraRenderTest")))
            return !FParse::Param(Args,TEXT("VectraRealBenchmark"));
        return FParse::Param(Args,TEXT("VectraOrderTest")) || FParse::Param(Args,TEXT("VectraWalkTest"));
    }
}
#endif

AVectraGameMode::AVectraGameMode()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = true;
    DefaultPawnClass = nullptr;
    HUDClass = AVectraLab::StaticClass();
}

void AVectraGameMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (bCompanyPaused) return;
    float CompanySeconds = DeltaSeconds;
#if !UE_BUILD_SHIPPING
    // Only the simulated load is accelerated. Camera blends, the delivery
    // timer and all other world activity keep their normal pace.
    static const bool bShortBenchmark = UseShortBenchmark();
    if (bShortBenchmark && Simulation.IsRunning())
        CompanySeconds *= Vectra::FCompanySimulation::BenchmarkSeconds / PlaybackBenchmarkSeconds;
#endif
    if (bBotBenchAssist && Simulation.IsRunning())
        CompanySeconds *= 1.25f;
    Simulation.Advance(CompanySeconds);
}

AVectraLab::AVectraLab()
{
    // Resolve movement and company time first, after the camera update.
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = true;
    PrimaryActorTick.TickGroup = TG_PostUpdateWork;
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Paint(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    BoxMesh = Cube.Object;
    RoundMesh = Cylinder.Object;
    SphereMesh = Sphere.Object;
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Workshop(TEXT("/Game/Vectra/Art/M_Envy.M_Envy"));
    Surface = Workshop.Succeeded() ? Workshop.Object : Paint.Object;
}

void AVectraLab::BeginPlay()
{
    Super::BeginPlay();
    // Warm the immutable audio pages once, before the first playable frame.
    // Otherwise the first patio interaction synchronously loads every clip.
    Vectra::StudioMaster(TEXT("PatioOpen0"));
    Mode = GetWorld()->GetAuthGameMode<AVectraGameMode>();
    if (Mode && PlayerOwner && BoxMesh && RoundMesh && Surface)
    {
        // Build the icon's alpha-correct mip chain here, before the first order UI draw.
        if (FApp::CanEverRender() && !GetWorld()->IsNetMode(NM_DedicatedServer))
        {
            VectraUI::StudioLogo(true);
        }
        bool bDirectLab = FParse::Param(FCommandLine::Get(), TEXT("VectraLab"));
#if !UE_BUILD_SHIPPING
        bDirectLab |= FParse::Param(FCommandLine::Get(), TEXT("VectraRenderTest"));
#endif
        bAutomated = FParse::Param(FCommandLine::Get(), TEXT("VectraVisitTest")) ||
            FParse::Param(FCommandLine::Get(), TEXT("VectraSmoke")) ||
            FParse::Param(FCommandLine::Get(), TEXT("VectraAudio")) ||
            FParse::Param(FCommandLine::Get(), TEXT("VectraRenderTest")) ||
            FParse::Param(FCommandLine::Get(), TEXT("VectraSaveTest")) ||
            FParse::Param(FCommandLine::Get(), TEXT("VectraMonitorTest")) ||
            FParse::Param(FCommandLine::Get(), TEXT("VectraFounderTest")) ||
            FParse::Param(FCommandLine::Get(), TEXT("VectraHomeTest")) ||
            FParse::Param(FCommandLine::Get(), TEXT("VectraNeighborhoodTest")) ||
            FParse::Param(FCommandLine::Get(), TEXT("VectraLifeTest")) ||
            FParse::Param(FCommandLine::Get(), TEXT("VectraWalkTest")) ||
            FParse::Param(FCommandLine::Get(), TEXT("VectraOrderTest"));
        if (!bAutomated && GConfig)
        {
            Vectra::ReadStudioMix(GetWorld());
            Graphics.Read(GGameUserSettingsIni);
            GConfig->GetBool(TEXT("Workshop"), TEXT("Mute"), bMuted, GGameUserSettingsIni);
    GConfig->GetBool(TEXT("Workshop"), TEXT("RoomTone"), bRoomTone46, GGameUserSettingsIni);
            GConfig->GetBool(TEXT("Workshop"), TEXT("ReduceMotion"), bReducedMotion, GGameUserSettingsIni);
            GConfig->GetFloat(TEXT("Workshop"), TEXT("LookSpeed"), LookSpeed, GGameUserSettingsIni);
            LookSpeed=FMath::Clamp(LookSpeed, .4f, 2.f);
            GConfig->GetInt(TEXT("Workshop"),TEXT("Station"),RadioStation,GGameUserSettingsIni);
            GConfig->GetInt(TEXT("Workshop"),TEXT("MusicLevel"),MusicLevel,GGameUserSettingsIni);
            RadioStation=FMath::Clamp(RadioStation,0,4);
            MusicLevel=FMath::Clamp(MusicLevel,0,10);
            GConfig->GetInt(TEXT("Workshop"),TEXT("RadioVolume"),RadioVolume,GGameUserSettingsIni);
            RadioVolume=FMath::Clamp(RadioVolume,0,10);
        }
#if !UE_BUILD_SHIPPING
        if (bAutomated)
        {
            int32 TestPreset=1;
            FParse::Value(FCommandLine::Get(),TEXT("VectraPreset="),TestPreset);
            Graphics.SelectPreset(TestPreset);
            if(TestPreset==2 && FParse::Param(FCommandLine::Get(),TEXT("VectraOutdoor")) &&
                FParse::Param(FCommandLine::Get(),TEXT("VectraProfile")) &&
                FParse::Param(FCommandLine::Get(),TEXT("VectraQualitySSR")))
            {
                Graphics.Preset=FRealismGraphics::Custom;
                Graphics.Reflections=1;
            }
            int32 TestScale=3;
            FParse::Value(FCommandLine::Get(),TEXT("VectraScale="),TestScale);
            Graphics.ScaleIndex=FMath::Clamp(TestScale,0,3);
        }
#endif
        const bool RestoreDisplay=bAutomated && FParse::Param(FCommandLine::Get(),TEXT("VectraGraphicsRestart"));
        if(RestoreDisplay) Graphics.Read(GGameUserSettingsIni);
        bRouteAudio=bAutomated && (FParse::Param(FCommandLine::Get(),TEXT("VectraOutdoor")) ||
            FParse::Param(FCommandLine::Get(),TEXT("VectraFilm51"))) &&
            !FParse::Param(FCommandLine::Get(),TEXT("nosound"));
        Graphics.Configure(!bAutomated || FParse::Param(FCommandLine::Get(),TEXT("VectraGraphicsTest")));
        // Lights with no explicit function use this engine fallback when injecting
        // translucent lighting. Request it after defaults and the preset are ready.
        if (FApp::CanEverRender() && IsComponentPSOPrecachingEnabled())
        {
            if (UMaterialInterface* Fallback = UMaterial::GetDefaultMaterial(MD_LightFunction))
            {
                FPSOPrecacheParams Params;
                Params.bUsesIndirectLightingCache = false;
                Fallback->PrecachePSOs(&FLocalVertexFactory::StaticType, Params);
            }
        }
        CreateStage();
        if (Office) Graphics.ApplyView(Walker,Office->FindComponentByClass<UPostProcessComponent>());
        CreateHarness();
        if ((!bAutomated || bRouteAudio) && GetWorld()->AllowAudioPlayback())
        {
            Vectra::PrimeWorkshopAudio(GetWorld());
            RadioChannel=Vectra::StartRadio(GetWorld(),bMuted || MusicLevel==0 ? 0 : RadioStation);
            MixRadio();
            if(bRouteAudio) { UE_LOG(LogTemp,Display,TEXT("VECTRA_ROUTE_RADIO %d"),IsValid(RadioChannel.Get()) ? 1 : 0); }
        }
        if (Walker) Walker->MouseSpeed = LookSpeed;
        ArrivedAt = GetWorld()->GetTimeSeconds();
        if (bDirectLab)
        {
            auto& Company = Mode->Simulation;
            Company.BuyKit(Company.Revision());
            Company.Advance(Vectra::FCompanySimulation::DeliverySeconds);
            Company.Unpack(Company.Revision());
            Company.TakeKit(Company.Revision());
            Company.SetDown(Company.Revision());
        }
        if (Pivot && Office && ViewCamera && Walker)
        {
            SetView(bDirectLab ? EView::Lab : EView::Walk);
            bool VisitorLaunch=false;
#if !UE_BUILD_SHIPPING
            VisitorLaunch=FParse::Param(FCommandLine::Get(),TEXT("VisitGuest"));
#endif
            if (!bDirectLab && !bAutomated && !VisitorLaunch)
            {
                OpenTitle();
                UE_LOG(LogTemp,Display,TEXT("VECTRA_PLAY_STARTED"));
                if(FParse::Param(FCommandLine::Get(),TEXT("VectraPreviousExit")))
                    MenuNotice=TEXT("Last session interrupted. Press G to check Graphics.");
            }
        }
    }
#if !UE_BUILD_SHIPPING
    if(Walker) StartVisit();
    if (FParse::Param(FCommandLine::Get(), TEXT("VectraSaveTest")) && Walker)
    {
        OpenTitle();
        TestCompanySaves();
    }
    if (Pivot && Office && FParse::Param(FCommandLine::Get(), TEXT("VectraOrderTest")))
    {
        TestOrder(FParse::Param(FCommandLine::Get(), TEXT("VectraSkip")));
    }
    if (Walker && FParse::Param(FCommandLine::Get(), TEXT("VectraMonitorTest"))) { TestMonitorPilot(); }
    if (Walker && FParse::Param(FCommandLine::Get(), TEXT("VectraStarterTest"))) TestStarter();
    else if (Walker && FParse::Param(FCommandLine::Get(), TEXT("VectraFounderTest"))) TestFounder();
    if (Walker && FParse::Param(FCommandLine::Get(), TEXT("VectraHomeTest"))) TestHome();
    if (Walker && FParse::Param(FCommandLine::Get(), TEXT("VectraNeighborhoodTest"))) TestNeighborhood();
    if (Walker && FParse::Param(FCommandLine::Get(), TEXT("VectraLifeTest"))) { TestLife(); }
    if (Walker && FParse::Param(FCommandLine::Get(),TEXT("VectraGraphicsTest"))) TestGraphics();
    else if (Walker && FParse::Param(FCommandLine::Get(), TEXT("VectraWalkTest"))) { TestWalk(); }
    // Offscreen regression run. Capture after the materials have had time to load.
    if (Pivot && FParse::Param(FCommandLine::Get(), TEXT("VectraRenderTest")))
    {
        auto Schedule = [this](float Delay, TFunction<void()> Run)
        {
            FTimerHandle Handle;
            GetWorld()->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(this, MoveTemp(Run)), Delay, false);
        };
        const auto Passed=MakeShared<bool>(true);
        auto Capture=[&Schedule,Passed](float At,const TCHAR* File,TFunction<bool()> Ready)
        {
            Schedule(At,[Passed,File,Ready=MoveTemp(Ready)](){
                if (!Ready())
                {
                    *Passed=false;
                    UE_LOG(LogTemp,Error,TEXT("Render path failed at %s"),File);
                }
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / File,false,false);
            });
        };
        // Exercise the same input path as a player, without moving the desktop pointer.
        auto Key = [this, &Schedule](float At, const FKey& Code)
        {
            Schedule(At, [this, Code]() {
                PlayerOwner->InputKey(FInputKeyEventArgs::CreateSimulated(Code, IE_Pressed, 1.0f));
            });
            Schedule(At + 0.12f, [this, Code]() {
                PlayerOwner->InputKey(FInputKeyEventArgs::CreateSimulated(Code, IE_Released, 0.0f));
            });
        };
        // This legacy 16 GB fixture uses quick fit. The 4 GB Starter test covers manual tools.
        Key(.8f,EKeys::One);
        for (int I=0; I<=Vectra::Boards[0].ChipsRequired(); ++I) Key(1.2f+I*.4f,EKeys::F);
        Key(3.3f,EKeys::F); // Start the 3.2 s reflow cycle.
        Key(6.9f,EKeys::F); // Pads
        Key(7.4f,EKeys::F); // Paste
        Key(7.9f,EKeys::F); // Heatsink
        Key(8.4f,EKeys::F); // Shroud
        Key(9.f,EKeys::E);
        Capture(10.f,TEXT("VX90-Exploded.png"),[this](){
            return Mode->Simulation.Assembled() && bExploded && Gap>.95f && !bRigConnected;
        });
        Schedule(10.8f,[this](){Turn=-42.f; Tilt=-22.f;});
        Key(11.1f,EKeys::E);
        Key(12.f,EKeys::F); // Fasten all four screws before connecting the rig.
        Capture(13.3f,TEXT("VX90-Assembled.png"),[this](){
            return IsSecured() && !bExploded && Gap<.01f && !bRigConnected;
        });
        Key(14.1f,EKeys::F);
        Capture(14.9f,TEXT("VX90-Connected.png"),[this](){
            return IsSecured() && bRigConnected && !Mode->Simulation.IsRunning();
        });
        constexpr float StartLoad = 15.8f;
        const float LoadTime = UseShortBenchmark() ? PlaybackBenchmarkSeconds : Vectra::FCompanySimulation::BenchmarkSeconds;
        Key(StartLoad, EKeys::SpaceBar);
        Capture(StartLoad + LoadTime*.56f,TEXT("VX90-Benchmark.png"),[this](){
            return View==EView::Test && Mode->Simulation.IsRunning() && Mode->Simulation.Progress()>0.f;
        });
        Schedule(StartLoad + LoadTime + 1.f, [this,Passed]()
        {
            if (*Passed && Mode->Simulation.GetOrder().Lab.Board().MemoryGB == 16 && Mode->Simulation.ChipsFitted()==4 &&
                Mode->Simulation.HasResult() && Gap < 0.01f)
            {
                UE_LOG(LogTemp, Display, TEXT("VECTRA_RENDER_PASS"));
            }
            else { UE_LOG(LogTemp,Error,TEXT("Render path failed at final 16 GB benchmark result")); }
            FPlatformMisc::RequestExit(false);
        });
    }
    if (bAutomated && FParse::Param(FCommandLine::Get(),TEXT("StudioWindow51")) &&
        !FParse::Param(FCommandLine::Get(),TEXT("VectraFilm51")))
    {
        float Start51=0.f,Span51=0.f;
        FParse::Value(FCommandLine::Get(),TEXT("FilmStart="),Start51);
        FParse::Value(FCommandLine::Get(),TEXT("FilmSeconds="),Span51);
        if(Start51>0.f && Span51>=1.f && Span51<=25.f)
        {
            FTimerHandle Begin51,End51;
            GetWorld()->GetTimerManager().SetTimer(Begin51,FTimerDelegate::CreateWeakLambda(this,[this](){
                PlayerOwner->ConsoleCommand(TEXT("csvprofile start"));
            }),Start51,false);
            GetWorld()->GetTimerManager().SetTimer(End51,FTimerDelegate::CreateWeakLambda(this,[this](){
                PlayerOwner->ConsoleCommand(TEXT("csvprofile stop"));
            }),Start51+Span51,false);
        }
    }
    if (FParse::Param(FCommandLine::Get(), TEXT("VectraAudio")) ||
        FParse::Param(FCommandLine::Get(), TEXT("VectraListen49")) ||
        (bAutomated && FParse::Param(FCommandLine::Get(), TEXT("VectraFilm51")))) TestWorkshopMix();
    if (FParse::Param(FCommandLine::Get(), TEXT("VectraSmoke")))
    {
        if (Walker && Office && ViewCamera && Surface && Pivot)
        {
            View=EView::Lab;
            ViewCamera->SetActorRotation(FRotator(-70.,0.,0.));
            if(ReflowHead) ReflowHead->SetVisibility(false,true);
            if(PasteTool) PasteTool->SetVisibility(false,true);
            for(bool Evolution:{true,false})
            {
                Graphics.bEvolution=Evolution;
                RefreshVisualStage();
                int32 Count=0,Wrong=0,Tools=0;
                for (int32 Kind:{1,3,4,5,6})
                {
                    ShowBenchTool(Kind,{800.,450.});
                    if(!BenchPickups.IsValidIndex(Kind) || !BenchPickups[Kind]) continue;
                    ++Tools;
                    for(USceneComponent* Child:BenchPickups[Kind]->GetAttachChildren())
                        if(auto* Part=Cast<UMeshComponent>(Child))
                            for(int32 Idx=0;Idx<Part->GetNumMaterials();++Idx)
                                if (auto* M=Cast<UMaterialInstanceDynamic>(Part->GetMaterial(Idx)))
                                {
                                    ++Count;
                                    Wrong+=int(M->K2_GetScalarParameterValue(TEXT("DetailTier"))!=(Evolution ? 0.f : 1.f));
                                }
                }
                UE_LOG(LogTemp,Display,TEXT("SE_DELAYED_TOOLS stage=%d tools=%d slots=%d wrong=%d"),LastVisualStage,Tools,Count,Wrong);
                if(Tools!=5 || Count<5 || Wrong)
                {
                    UE_LOG(LogTemp,Error,TEXT("Tool test failed"));
                    FPlatformMisc::RequestExit(false);
                    return;
                }
            }
        }
        if (Office && Walker && ViewCamera && Pivot && Shroud && Board && Mode->Simulation.GetOrder().Lab.Board().MemoryGB == 16)
        {
            UE_LOG(LogTemp, Display, TEXT("VECTRA_SMOKE_PASS"));
        }
        else
        {
            UE_LOG(LogTemp, Error, TEXT("VECTRA_SMOKE_FAILED"));
        }
        FPlatformMisc::RequestExit(false);
    }
#endif
}

namespace
{
    const FName BenchCradleTag(TEXT("BenchCradle"));
    const FName SocketPinsTag(TEXT("VX90SocketPins"));
    constexpr double CradleHeight = 8.;
    constexpr double BenchMatZ = 81.;
    constexpr double BenchSeatSeconds = .27;

    USceneComponent* MakeLayer(AActor* Rig, USceneComponent* Parent)
    {
        USceneComponent* Layer = NewObject<USceneComponent>(Rig);
        Layer->SetMobility(EComponentMobility::Movable);
        if (Parent) { Layer->SetupAttachment(Parent); }
        else { Rig->SetRootComponent(Layer); }
        Layer->RegisterComponent();
        return Layer;
    }
}

#include "BenchProps.inl"

void AVectraLab::CreateStage()
{
    UWorld* World = GetWorld();
    ViewCamera = World->SpawnActor<ACameraActor>();
    TransferCamera = World->SpawnActor<ACameraActor>();
    Office = World->SpawnActor<AActor>();
    AActor* Rig = World->SpawnActor<AActor>();
    if (!ViewCamera || !Rig || !Office) { return; }
    MakeLayer(Office, nullptr);
    Office->SetActorLocation(FVector(3000, 0, 0));
    Vectra::BuildOffice(Office, BoxMesh, RoundMesh, SphereMesh, Surface);
    Vectra::BuildMonitor(Office, Surface);
    HarborRotor=Vectra::BuildFan(Office, Surface);
    RadioRig=World->SpawnActor<AActor>();
    if (RadioRig)
    {
        MakeLayer(RadioRig,nullptr);
        RadioRig->SetActorLocation(Office->GetActorLocation());
        Vectra::BuildRadioProp(RadioRig,BoxMesh,RoundMesh,SphereMesh,Surface);
        Vectra::SetRadioIndicator(RadioRig,RadioStation);
        Vectra::SetRadioVolume(RadioRig,RadioVolume);
    }
    Vectra::BuildRooms(Office, BoxMesh, RoundMesh, SphereMesh, Surface);
    LabCenter = Office->GetActorLocation() + FVector(0,460,94);
    Vectra::BuildYard(Office, BoxMesh, RoundMesh, SphereMesh, Surface);
    VectraLoft::LightStage(Office,Graphics);
    Court.Setup(Office,BoxMesh,RoundMesh,SphereMesh,Surface);
    Kitchen.Setup(Office,BoxMesh,RoundMesh,SphereMesh,Surface);
    YardLife.Setup(Office,BoxMesh,RoundMesh,SphereMesh,Surface);
    YardLife.Update(Vectra::WorldTime(0.));
    Walker = World->SpawnActor<AWorkshopPawn>(Office->GetActorLocation()+AWorkshopPawn::SpawnOffset(), FRotator::ZeroRotator);
    if (Walker)
    {
        PlayerOwner->bAutoManageActiveCameraTarget = false;
        PlayerOwner->Possess(Walker);
        Walker->SetLook(0.f, -9.f);
        const auto Props = Vectra::BuildDelivery(Office, BoxMesh, RoundMesh, Surface);
        GearBox=Props.GearBox;
        PrinterBox=Props.PrinterBox;
        Parcel=Props.Parcel;
        OpenCarton=Props.OpenCarton;
        BoxContents=Props.BoxContents;
        DeliveryPieces=Props.Pieces;
        Stock=Props.Stock;
        BenchKit=Props.BenchKit;
        Carry=Props.Carry;
        if (Carry)
        {
            Carry->AttachToComponent(Walker->FindComponentByClass<UCameraComponent>(), FAttachmentTransformRules::SnapToTargetNotIncludingScale);
            Carry->SetActorRelativeLocation(FVector(46,0,-18.7));
        }
    }
    ViewCamera->GetCameraComponent()->SetConstraintAspectRatio(true);
    ViewCamera->GetCameraComponent()->SetAspectRatio(16.0f / 9.0f);
    // Local Z is the printed face on both the shroud and the closed carton.
    // Attach the lettering to the moving part so it travels with its parent.
    const auto PrintLine=[](USceneComponent* SurfaceRoot,FVector At,FColor InkColor)
    {
        auto* Type=NewObject<UTextRenderComponent>(SurfaceRoot->GetOwner());
        Type->SetMobility(EComponentMobility::Movable);
        Type->SetupAttachment(SurfaceRoot);
        Type->SetRelativeLocationAndRotation(At,FRotator(90.,180.,0.));
        Type->SetHorizontalAlignment(EHTA_Center);
        Type->SetVerticalAlignment(EVRTA_TextCenter);
        Type->SetCanEverAffectNavigation(false);
        Type->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Type->SetCastShadow(false);
        Type->SetTextRenderColor(InkColor);
        Type->SetText(FText::GetEmpty());
        // Runtime labels skip the text component's PostLoad precache.
        Type->PrecachePSOs();
        Type->RegisterComponent();
        return Type;
    };
    auto BuildSample = [this,&PrintLine](AActor* OwnerRig)
    {
        Pivot = MakeLayer(OwnerRig, nullptr);
        Board = MakeLayer(OwnerRig, Pivot);
        Shroud = MakeLayer(OwnerRig, Pivot);
        Fans.Reset();
        CreateCard();
        const int32 Copy=OwnerRig==ReferenceRig.Get() ? 1 : 0;
        SampleModel[Copy]=PrintLine(Shroud,{-.23,0,.534},FColor(230,244,220));
        SampleMaker[Copy]=PrintLine(Shroud,{.48,0,.534},FColor(190,201,203));
    };
    // Reuse the full card geometry for the carried sample once the bench is cleared.
    AActor* StandRig = World->SpawnActor<AActor>();
    if (!StandRig) return;
    ReferenceRig = StandRig;
    ReferenceRig->SetActorHiddenInGame(true);
    BuildSample(StandRig);
    ReferenceMemoryBanks = MoveTemp(MemoryBanks);
    Pivot->SetWorldLocationAndRotation(Office->GetActorLocation()+FVector(9,53,88.94), FRotator(78,0,0));
    Shroud->SetRelativeLocation(FVector(0,0,1.7));
    Board->SetRelativeLocation(FVector(0,0,-1.9));
    BuildSample(Rig);
    Shipping=Vectra::BuildShipping(Office,BoxMesh,RoundMesh,Surface);
    if (Shipping.Parcel.IsValid())
    {
        auto* CartonRoot=Shipping.Parcel->GetRootComponent();
        BoxMaker=PrintLine(CartonRoot,{-4.57,-6.4,5.005},FColor(51,51,42));
        BoxModel=PrintLine(CartonRoot,{-6.93,-6.4,5.005},FColor(22,29,29));
    }
    UpdateEditionPrint();
    Cigarette=Vectra::FurnishApartment(Office,BoxMesh,RoundMesh,SphereMesh,Surface);
    Neighborhood.Setup(Office,BoxMesh,RoundMesh,SphereMesh,Surface);
    Home.Setup(Office,BoxMesh,RoundMesh,Surface,RadioRig);
    MoveInProps.Build(Office,BoxMesh,Surface);
    ArrivalKeys.Build(Office,Surface);
    MoveInProps.Sync(MoveInBits);
    Home.SetMoveIn(MoveInBits);
    Phone3D.Build(Office,BoxMesh,RoundMesh,Surface);
    CarryHands.Build(Office,Surface);
    PizzaBox.Build(Office,BoxMesh,RoundMesh,Surface);
    Home.Update(Vectra::WorldTime(0.));
    auto Light = [World, this](const FVector& Location, const FLinearColor& Tint, float Intensity)
    {
        AActor* Stand = World->SpawnActor<AActor>();
        // Preserve the physical socket while the task circuit changes
        // the local centre of its light. The socket follows bench yaw.
        auto* Socket=NewObject<USceneComponent>(Stand);
        Socket->SetMobility(EComponentMobility::Movable);
        Stand->SetRootComponent(Socket);
        Socket->RegisterComponent();
        UPointLightComponent* Lamp = NewObject<UPointLightComponent>(Stand);
        Lamp->SetupAttachment(Socket);
        Lamp->SetMobility(EComponentMobility::Movable);
        Lamp->SetCastShadows(false);
        Lamp->bUseInverseSquaredFalloff = false;
        Lamp->SetAttenuationRadius(110.0f);
        Lamp->SetIntensity(Intensity);
        Lamp->SetLightColor(Tint);
        Lamp->SetSourceRadius(13.0f);
        Lamp->RegisterComponent();
        Stand->SetActorLocation(LabCenter + Location);
        BayLights.Add(Stand);
    };
    Light(FVector(-20, -25, 42), FLinearColor(1, 0.92f, 0.84f), 3.2f);
    Light(FVector(-19, 36, 8), FLinearColor(0.48f, 0.66f, 1.0f), 2.7f);
    Light(FVector(22, 7, 20), FLinearColor(0.80f, 0.91f, 1.0f), 1.85f);
    // Focused warm-neutral overhead bench task light for crisp PCB/copper/gold specular highlights.
    Light(FVector(4, 0, 52), FLinearColor(1.0f, 0.96f, 0.90f), 4.6f);
    Home.BindInspectionLights(BayLights);
    // Dedicated blue-white electric spark flash light for short-circuit & VRM failure events.
    {
        AActor* SparkActor = World->SpawnActor<AActor>();
        UPointLightComponent* SparkLamp = NewObject<UPointLightComponent>(SparkActor);
        SparkActor->SetRootComponent(SparkLamp);
        SparkLamp->SetMobility(EComponentMobility::Movable);
        SparkLamp->SetCastShadows(false);
        SparkLamp->bUseInverseSquaredFalloff = false;
        SparkLamp->SetAttenuationRadius(78.0f);
        SparkLamp->SetIntensity(0.0f);
        SparkLamp->SetLightColor(FLinearColor(0.45f, 0.82f, 1.0f));
        SparkLamp->SetSourceRadius(3.5f);
        SparkLamp->RegisterComponent();
        SparkActor->SetActorLocation(LabCenter + FVector(2.0, 0.0, 9.0));
        BenchSparkLight = SparkActor;
        BayLights.Add(SparkActor);
    }
    ApplyVisualPolish();
}

void AVectraLab::ApplyVisualPolish()
{
    Phone3D.ScreenGlowIntensity = PhoneScreenGlowIntensity;
    if (!Office) return;
    Vectra::SetMonitorBrightness(Office.Get(), MonitorScreenBrightness);
    if (auto* Sun = Office->FindComponentByTag<UDirectionalLightComponent>(TEXT("ApartmentSun")))
    {
        Sun->SetLightSourceAngle(SunSourceAngle);
        Sun->ContactShadowLength = SunContactShadowLength;
    }
    if (auto* Post = Office->FindComponentByClass<UPostProcessComponent>())
    {
        auto& P = Post->Settings;
        P.bOverride_AmbientOcclusionIntensity = true;
        P.AmbientOcclusionIntensity = ApartmentAOIntensity;
        P.bOverride_AmbientOcclusionRadius = true;
        P.AmbientOcclusionRadius = ApartmentAORadius;
    }
    Home.SetBounce51(BounceLightMultiplier);
}

FVector AVectraLab::MemoryPad(int32 Index)
{
    // Fill the two rows first, then the lower and upper side pairs.
    if (Index<4) return FVector(Index<2 ? 4.16 : -4.16, Index%2 ? 1.29 : -1.29, 0.);
    return FVector(Index<6 ? -1.29 : 1.29, Index%2 ? 4.16 : -4.16, 0.);
}

FTransform AVectraLab::BenchPose() const
{
    // Pitch about the camera's right axis after rotating the board in its
    // own plane. Pull the model in slightly so the low corner clears the mat.
    const float Separation = Mode->Simulation.Assembled() ? Gap : 0.f;
    const double Size = 1. - .1*Separation - .14*FMath::Abs(Tilt)/30.;
    const FQuat Orientation = Home.BayTurn() * FRotator(Tilt,0.,0.).Quaternion() * FRotator(0.,Turn,0.).Quaternion();
    return FTransform(Orientation,LabCenter,FVector(Size));
}

void AVectraLab::UpdateCard()
{
    if (!Pivot) { return; }
    UpdateBrandStripe();
    const float Separation = Mode->Simulation.Assembled() ? Gap : 0.f;
    // Inspect the live transforms so a camera switch or restored session
    // cannot leave an old cached pose on the bench.
    const FTransform Pose=BenchPose();
    const FVector Offset(0,0,-1.9f-Separation*5.2f);
    if (!Pivot->GetComponentTransform().Equals(Pose,1.e-8)) Pivot->SetWorldTransform(Pose);
    if (Board->GetRelativeLocation()!=Offset) Board->SetRelativeLocation(Offset);
    RefreshParts(true);
    UpdateHarness();
}

void AVectraLab::UpdateEditionPrint()
{
    if (!Mode) return;
    UpdateBrandStripe();
    const auto& Sim=Mode->Simulation;
    const int Layout=Sim.GetOrder().Lab.Selection();
    const auto& Spec=Sim.BoardAt(Layout);
    const char* Model=Sim.Brand().Models[Layout];
    const char* Issuer=Sim.EditionSeller(Layout);
    if (PrintedMemory==Spec.MemoryGB && PrintedModel.Equals(ANSI_TO_TCHAR(Model),ESearchCase::CaseSensitive) &&
        PrintedMaker.Equals(ANSI_TO_TCHAR(Issuer),ESearchCase::CaseSensitive)) return;
    PrintedModel=ANSI_TO_TCHAR(Model);
    PrintedMaker=ANSI_TO_TCHAR(Issuer);
    PrintedMemory=Spec.MemoryGB;
    const auto Set=[](UTextRenderComponent* Type,const FString& Value,float Height,float Width)
    {
        if (!Type) return;
        Type->SetText(FText::FromString(Value));
        Type->SetWorldSize(Height);
        const double Span=Type->GetTextLocalSize().Y;
        if (Span>Width) Type->SetWorldSize(float(Height*Width/Span));
    };
    for (int I=0;I<2;++I)
    {
        Set(SampleModel[I].Get(),PrintedModel,.81f,3.6f);
        Set(SampleMaker[I].Get(),PrintedMaker,.39f,3.54f);
    }
    Set(BoxMaker.Get(),PrintedMaker,1.53f,11.45f);
    Vectra::MatchOpenMailer(Shipping,PrintedMaker,PrintedModel,PrintedMemory);
    Set(BoxModel.Get(),PrintedModel+FString::Printf(TEXT("  /  %d GB"),PrintedMemory),1.93f,11.45f);
}

void AVectraLab::UpdateBrandStripe()
{
    if (!Mode || !Shroud || !Shipping.Parcel.IsValid()) return;
    const auto& Sim=Mode->Simulation;
    const int32 Shade=Sim.Brand().Stripe[Sim.GetOrder().Lab.Selection()];
    const auto& Look=Sim.Foundry();
    const int32 Layout=Look.Fans(Sim.JobIndex());
    // The low two bits distinguish tooling from a cheap change of ink.
    const int32 Style=Layout+4*(Shade+6*(Look.CurrentLook()+27*Look.Generation));
    if(AppliedLook==Style) return;
    const bool Recut=(AppliedLook==INDEX_NONE ? 2 : AppliedLook%4)!=Layout;
    const bool Triple=Layout==3;
    static const FColor Swatches[]={
        {0x76,0xB9,0x00},{0x39,0xC5,0xDC},{0xF4,0x9C,0x45},
        {0xA2,0x8B,0xF5},{0xE6,0x55,0x59},{0xDD,0xE3,0xEA}
    };
    using namespace VectraHardware;
    const FLinearColor Accent=FLinearColor::FromSRGBColor(Swatches[FMath::Clamp(Shade,0,5)]);
    static const FLinearColor ShellColors[]={{.035f,.044f,.053f},{.67f,.67f,.61f},{.025f,.086f,.146f}};
    static const FLinearColor StockColors[]={{.43f,.233f,.106f},{.022f,.034f,.046f},{.72f,.72f,.65f}};
    static const float Sheen[]={.45f,.32f,.28f};
    static const float Metal[]={.36f,.13f,.69f};
    for(int32 Copy=0;Copy<2;++Copy)
    {
        auto* Frame=Copy ? (ReferenceRig ? ReferenceRig->FindComponentByTag<USceneComponent>(FrameTag) : nullptr) :
            Shroud.Get();
        if(!Frame) continue;
        if(Recut)
        {
            FHardware Dies{Surface.Get()};
            Dies.Casing(Frame,Layout,true);
        }
        for(USceneComponent* Child : Frame->GetAttachChildren())
        {
            for(int32 Index=0;Index<3;++Index)
                if(Child->ComponentHasTag(RotorTags[Index]))
                {
                    // Shroud visibility is propagated by assembly and undo.
                    // Keep inactive rotors hidden independently of that flag.
                    Child->SetHiddenInGame(Index>=Layout,true);
                    Child->SetRelativeLocation({0.,FHardware::RotorY(Layout,Index),0.});
                    const double Factor=FHardware::RotorScale(Layout);
                    Child->SetRelativeScale3D({Factor,Factor,1.});
                }
            const bool Shell=Child->ComponentHasTag(ShellTag);
            if(!Shell && !Child->ComponentHasTag(StripeTag)) continue;
            auto* Mesh=CastChecked<UProceduralMeshComponent>(Child);
            auto* Paint=CastChecked<UMaterialInstanceDynamic>(Mesh->GetMaterial(0));
            if(Shell)
            {
                Paint->SetVectorParameterValue(TEXT("Color"),ShellColors[Look.CaseFinish]);
                Paint->SetScalarParameterValue(TEXT("Roughness"),Sheen[Look.CaseFinish]);
                Paint->SetScalarParameterValue(TEXT("Metallic"),Metal[Look.CaseFinish]);
                Paint->SetScalarParameterValue(TEXT("MinRoughness"),.22f);
            }
            else
            {
                Paint->SetVectorParameterValue(TEXT("Color"),Accent);
                if(Triple) Imprint(Mesh,Look.Logo,Look.Generation,{5.06,-1.68,.517},1.08,{5.06,.21,.517},.82);
                else Imprint(Mesh,Look.Logo,Look.Generation,{1.79,0,.527},1.24,{-1.79,-.80,.527},.85);
            }
        }
        if(auto* Type=SampleMaker[Copy].Get())
            Type->SetRelativeLocation(Triple ? FVector(-4.75,0,.52) : FVector(.48,0,.534));
        if(auto* Type=SampleModel[Copy].Get())
            Type->SetRelativeLocation(Triple ? FVector(-5.31,0,.52) : FVector(-.23,0,.534));
    }
    for(AActor* Box : {Shipping.Carton.Get(),Shipping.Parcel.Get()})
    {
        if(!Box) continue;
        for(const auto& Tag : {PackTag,BandTag})
            if(auto* Paper=Box->FindComponentByTag<UInstancedStaticMeshComponent>(Tag))
                if(auto* Paint=Cast<UMaterialInstanceDynamic>(Paper->GetMaterial(0)))
                {
                    Paint->SetVectorParameterValue(TEXT("Color"),Tag==PackTag ? StockColors[Look.BoxStyle] : Accent);
                    Paint->SetScalarParameterValue(TEXT("Roughness"),Tag==PackTag ? (Look.BoxStyle==0 ? .8f : .55f) : .37f);
                }
        Imprint(Box->FindComponentByTag<UProceduralMeshComponent>(DieTag),Look.Logo,Look.Generation,
            {0.,-2.86,.047},3.02,{0.,.89,.047},1.86);
    }
    Vectra::MatchDeliveryFinish(Stock.Get(),ReferenceRig.Get());
    AppliedLook=Style;
}

void AVectraLab::RefreshParts(bool bAnimate)
{
    if (!BenchPickups.IsEmpty() && (View!=EView::Lab || bSettings || bBenchGuide))
        ShowBenchTool(0,{});
    const auto& Sim = Mode->Simulation;
    const int Stage = Sim.Fitted();
    const int Chips = Sim.ChipsFitted();
    const double Elapsed = bAnimate ? GetWorld()->GetTimeSeconds() - FitAt : 1.;
    // Saddle follows the PCB, while the lower post pivots on a ball joint
    // and keeps its foot square on the mat. Both hide when walking.
    for (USceneComponent* Child : Board->GetAttachChildren())
    {
        if (Child->ComponentHasTag(SocketPinsTag))
        {
            // Keep contacts visible through the entire placement, including
            // the pointer snap. Undoing the GPU exposes them on this frame.
            const bool Exposed=Stage==0 || (Stage==1 && Chips==0 && Elapsed<BenchSeatSeconds);
            if (Child->IsVisible()!=Exposed) Child->SetVisibility(Exposed);
            continue;
        }
        if (!Child->ComponentHasTag(BenchCradleTag)) continue;
        if (Child->IsVisible() != bAnimate) Child->SetVisibility(bAnimate, true);
        if (bAnimate && Child->IsUsingAbsoluteRotation())
        {
            const double Height = Child->GetComponentLocation().Z - BenchMatZ;
            const FVector Scale(1.,1.,Height/(CradleHeight*Board->GetComponentScale().Z));
            if (Child->GetRelativeScale3D()!=Scale) Child->SetRelativeScale3D(Scale);
        }
    }
    // Only the most recently fitted piece settles. Previously fitted parts
    // stay put even when the stage is unchanged across several memory chips.
    const auto Seat = [Elapsed, bAnimate](USceneComponent* Group, bool Installed, bool Next,
                                         bool Latest, FVector Rest, double Lift)
    {
        if (bAnimate && Next) return; // The lab positions this part in the tray.
        if (Group->IsVisible() != Installed) Group->SetVisibility(Installed,true);
        if (!Installed) return;
        const double T = Latest ? FMath::Clamp(1.-Elapsed/BenchSeatSeconds,0.,1.) : 0.;
        Rest.Z += Lift*T*T*(3.-2.*T);
        const FTransform Target(Rest);
        if (!Group->GetRelativeTransform().Equals(Target,1.e-8)) Group->SetRelativeTransform(Target);
    };
    const bool Mat=bAnimate && Sim.Starter() && !PreparingBoard();
    Seat(GpuDie, Stage>0, Stage==0, Stage==1 && Chips==0, FVector::ZeroVector, 3.5);
    for (int Index=0; Index<MemoryBanks.Num(); ++Index)
        Seat(MemoryBanks[Index], Index<Chips, (Stage==1 && Index==Chips) || (Mat && Stage<=1 && Index>=Chips && Index<Sim.ChipsRequired()),
             Stage<=2 && Index==Chips-1, MemoryPad(Index), 3.5);
    const int PrepStage = Stage>=3 ? 3 : Stage==2 ? Prep[Sim.GetOrder().Lab.Selection()] : 0;
    const double Now=GetWorld()->GetTimeSeconds();
    const bool Motion=bAnimate && !bReducedMotion && Stage==2;
    const bool GuidedTool=bAnimate && bToolHeld && ToolCharge>0.f && Stage==2;
    // Remove the descending grey ReflowHead box: the orange hot-air rework wand follows the cursor instead.
    if (ReflowHead && ReflowHead->IsVisible()) ReflowHead->SetVisibility(false,true);
    const bool Squeezing=GuidedTool && PrepStage==2;
    const double Stroke=Squeezing ? .20+.60*ToolCharge : Motion ? FMath::Clamp((Now-PasteAt)/.88,0.,1.) : 1.;
    const bool Dispensing=(PrepStage==3 && Stroke<1. && !bToolHeld);
    if (PasteTool && PasteTool->IsVisible()!=Dispensing) PasteTool->SetVisibility(Dispensing,true);
    if (Dispensing && PasteTool)
    {
        const double Lift=FMath::Clamp((FMath::Abs(Stroke-.5)-.30)*5.,0.,1.);
        PasteTool->SetRelativeLocationAndRotation(FVector(0.,0.,-1.34+Lift*Lift*4.),FRotator(0.,0.,-47.));
    }
    const int32 ActiveIdx=Sim.GetOrder().Lab.Selection();
    const auto& ActiveDef=CurrentAssemblyDefects(ActiveIdx);
    // Legacy stock fixtures return clean thermal values even on bare boards.
    const bool HasPasteVis=(ActiveDef.bThermalPasteApplied && (PrepStage>=3 ||
        (PrepStage==2 && Sim.Equipment().Mask!=Vectra::EquipmentLegacy && !bAutomated))) || Squeezing;
    const bool NewDeposit=PasteCanvasDesign!=ActiveIdx || bPasteCanvasDirty;
    if (ThermalPaste && HasPasteVis)
    {
        if (NewDeposit)
            RefreshPasteCanvasTexture(ActiveIdx);
    }
    // Contact details are built once on this rig. They never participate in
    // traces or alter the temperatures, saved deposit or placement masks.
    const auto Detail=[](USceneComponent* Parent,FName Tag)->UProceduralMeshComponent*
    {
        for(USceneComponent* Child:Parent->GetAttachChildren())
            if(Child->ComponentHasTag(Tag)) return Cast<UProceduralMeshComponent>(Child);
        return nullptr;
    };
    const VectraHardware::FHardware Finish{Surface.Get()};
    static const FName JointTag(TEXT("BenchJoint37"));
    static const FName States[]={TEXT("Dry37"),TEXT("Wetted37"),TEXT("Cold37"),TEXT("Burnt37")};
    for(int32 Slot=0;Slot<=MemoryBanks.Num();++Slot)
    {
        USceneComponent* Package=Slot ? MemoryBanks[Slot-1].Get() : GpuDie.Get();
        auto* Edge=Detail(Package,JointTag);
        const bool Seated=Slot<=Chips && Stage>=2 && (Stage==2 || Gap>.01f) &&
            (!bAnimate || Stage!=2 || Slot!=Chips || Elapsed>=BenchSeatSeconds);
        if(!Seated)
        {
            if(Edge && Edge->IsVisible()) Edge->SetVisibility(false);
            continue;
        }
        if(!Edge)
        {
            VectraHardware::FMetalwork Fillets;
            const double X=Slot ? (Slot<=4 ? .835 : 1.075) : 2.834;
            const double Y=Slot ? (Slot<=4 ? 1.075 : .835) : 2.834;
            const int32 N=Slot ? 2 : 7;
            for(double S:{-1.,1.})
                for(int32 K=-N;K<=N;++K)
                {
                    const double T=double(K)/(N+1);
                    Fillets.Joint({X*S,T*Y,.155},.13,.14,.053,.022);
                    Fillets.Joint({T*X,Y*S,.155},.14,.13,.053,.022);
                }
            Edge=Finish.Finish(Package,Fillets,{.28f,.29f,.28f},.7f,.45f);
            Edge->ComponentTags.Add(JointTag);
            Edge->ComponentTags.Add(NAME_None);
        }
        if(!Edge->IsVisible()) Edge->SetVisibility(true);
        const float Peak=ChipReflowTempC[ActiveIdx][Slot];
        const int32 State=Peak>250.f ? 3 : (ActiveDef.ColdMask & (1u<<Slot)) ? 2 :
            Peak>=215.f ? 1 : PrepStage>0 && ActiveDef.bColdSolderJoint ? 2 : 0;
        if(Edge->ComponentTags[1]!=States[State])
        {
            static const FLinearColor Tint[]={{.28f,.29f,.28f},{.62f,.66f,.69f},{.19f,.17f,.136f},{.062f,.022f,.007f}};
            static constexpr float Rough[]={.69f,.24f,.81f,.94f};
            auto* MID=CastChecked<UMaterialInstanceDynamic>(Edge->GetMaterial(0));
            MID->SetVectorParameterValue(TEXT("Color"),Tint[State]);
            MID->SetScalarParameterValue(TEXT("Roughness"),Rough[State]);
            MID->SetScalarParameterValue(TEXT("Metallic"),State==1 ? .81f : State==3 ? .035f : .39f);
            Edge->ComponentTags[1]=States[State];
        }
    }
    const double Separation = bAnimate ? Gap : 0.;
    Seat(Cooler, Stage>=3, (Stage==2 && PrepStage==3) || (Mat && Stage<2), Stage==3, FVector(0,0,Separation*2.2), 4.5*(1.-Separation));
    const double Clearance=Stage>=3 ? FMath::Max(0.,Cooler->GetRelativeLocation().Z-Board->GetRelativeLocation().Z-1.9) : 1.;
    // Same UVs on opposing faces preserve real gaps and mixed compounds.
    // The exposed underside reads mirrored naturally when the cooler turns.
    static const FName PrintTag(TEXT("BenchColdPlate37"));
    auto* Print=Detail(Cooler,PrintTag);
    const bool Touch=HasPasteVis && ActiveDef.bCoolerFilmRemoved && Clearance<.012;
    if(!Print && Touch && PasteCanvasMat)
    {
        constexpr double H=2.8*82./128., Z=-1.383;
        VectraHardware::FMetalwork Face;
        Face.Face({-H,-H,Z},{-H,H,Z},{H,H,Z},{H,-H,Z});
        for(int32 I=0;I<4;++I)
            Face.UV[I]=FVector2D(Face.Points[I].X/5.6+.5,Face.Points[I].Y/5.6+.5);
        Print=Finish.Finish(Cooler,Face,FLinearColor::White,.5f,0.f,false,PasteCanvasMat.Get());
        Print->ComponentTags.Add(PrintTag);
        Print->ComponentTags.Add(NAME_None);
    }
    if(Print)
    {
        const FName Transfer(TEXT("BenchTransfer37"),ActiveIdx+1);
        if(Touch) Print->ComponentTags[1]=Transfer;
        else if(NewDeposit || !HasPasteVis || !ActiveDef.bCoolerFilmRemoved) Print->ComponentTags[1]=NAME_None;
        const bool Exposed=Clearance>.04 && Print->ComponentTags[1]==Transfer && Cooler->IsVisible();
        if(Print->IsVisible()!=Exposed) Print->SetVisibility(Exposed);
    }
    for (int I=0; I<HeatPads.Num(); ++I)
    {
        const int Index=Sim.GetOrder().Lab.Selection();
        const bool Individual=Sim.Equipment().Mask!=Vectra::EquipmentLegacy;
        const bool PadPlaced=Individual ? PlacedPads[Index].Has(I)
            : (PrepStage>=2 && ActiveDef.MissingVramPads==0);
        const bool Show = I<Chips && (PadPlaced || (PrepStage>=2 && PlacedPads[Index].Count()==0 && ActiveDef.MissingVramPads==0 && !Individual));
        if (HeatPads[I]->IsVisible()!=Show) HeatPads[I]->SetVisibility(Show);
        if (Show)
        {
            // Tweezers already carry this pad at package height. Release
            // directly onto the chip, reserving the descent for the feeder.
            const double T=!Individual && Motion ? FMath::Clamp(1.-(Now-PadAt-I*.048)/.37,0.,1.) : 0.;
            const FVector2D PlacedXY=(Index>=0 && Index<Vectra::BoardCount) ? PlacedPadOffset[Index][I] : FVector2D::ZeroVector;
            const float PlacedYaw=(Index>=0 && Index<Vectra::BoardCount) ? PlacedPadYaw[Index][I] : 0.f;
            // Keep the underside on the package at .415 cm. The free pad
            // stands .10 cm proud, then compresses to the nickel land at .765.
            const double Free=FMath::Min(1.,Clearance/.10);
            const double Height=1.+Free*(.10/.35);
            const FVector PadScale(1.+.025*(1.-Free),1.+.025*(1.-Free),Height);
            if(!HeatPads[I]->GetRelativeScale3D().Equals(PadScale,1.e-5))
                HeatPads[I]->SetRelativeScale3D(PadScale);
            const FVector Offset=MemoryPad(I)+FVector(PlacedXY.X,PlacedXY.Y,3.6*T*T+.415*(1.-Height));
            const FRotator Rot(0.,PlacedYaw,0.);
            if (!HeatPads[I]->GetRelativeLocation().Equals(Offset,1.e-5)) HeatPads[I]->SetRelativeLocation(Offset);
            if (!HeatPads[I]->GetRelativeRotation().Equals(Rot,1.e-4)) HeatPads[I]->SetRelativeRotation(Rot);
        }
        if (auto* PadPrim=Cast<UPrimitiveComponent>(HeatPads[I].Get()))
        {
            const ECollisionEnabled::Type WantCol=(Show && bAnimate && Stage==2 && PrepStage<=2)
                ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision;
            if (PadPrim->GetCollisionEnabled()!=WantCol) PadPrim->SetCollisionEnabled(WantCol);
        }
    }
    if (ThermalPaste && ThermalPaste->IsVisible()!=HasPasteVis)
        ThermalPaste->SetVisibility(HasPasteVis);
    if (LiquidMetalSpillMesh)
    {
        // Liquid metal spills are now painted directly onto the 256x256 die/SMD collar canvas.
        if (LiquidMetalSpillMesh->IsVisible()) LiquidMetalSpillMesh->SetVisibility(false,true);
    }
    if (VrmScorchMesh)
    {
        // Only an actual regulator failure marks the power bank. A scorched
        // package is identified by its own joint finish above.
        const bool ShowScorch = ActiveIdx>=0 && ActiveIdx<Vectra::BoardCount && bVrmScorched[ActiveIdx];
        if(ShowScorch)
        {
            const FVector Size(.28,.17,1.);
            const FTransform Mark(FQuat::Identity,FVector(1.5,7.46,.37)-FVector(3.85,-1.25,.20)*Size,Size);
            if(!VrmScorchMesh->GetRelativeTransform().Equals(Mark,1.e-6)) VrmScorchMesh->SetRelativeTransform(Mark);
        }
        if (VrmScorchMesh->IsVisible()!=ShowScorch) VrmScorchMesh->SetVisibility(ShowScorch,true);
    }
    if (CoolerPeelFilm)
    {
        const double PeelElapsed = Now - FilmPeelAt;
        const bool PeelingAnim = ActiveDef.bCoolerFilmRemoved && !bReducedMotion && PeelElapsed >= 0. && PeelElapsed < 0.35;
        const bool OnMatOrTray = (Stage==2 && PrepStage==3) || (Mat && Stage<2);
        const bool ShowFilm = (!ActiveDef.bCoolerFilmRemoved && (OnMatOrTray || (Stage>=3 && Separation>.04))) || PeelingAnim;
        if (CoolerPeelFilm->IsVisible()!=ShowFilm) CoolerPeelFilm->SetVisibility(ShowFilm,true);
        if (ShowFilm)
        {
            if (PeelingAnim || (Gesture40.Peeling && !bReducedMotion))
            {
                const float T = PeelingAnim ? FMath::Clamp(float(PeelElapsed / 0.35), 0.f, 1.f) : Gesture40.Pull;
                const float Ease = T * T * (3.f - 2.f * T);
                CoolerPeelFilm->SetRelativeLocation(FVector(-Ease * 5.8, Ease * 7.8, -Ease * 2.8));
                CoolerPeelFilm->SetRelativeRotation(FRotator(Ease * 38.f, Ease * 18.f, -Ease * 28.f));
                CoolerPeelFilm->SetRelativeScale3D(FVector(1.f - Ease * 0.52f, 1.f - Ease * 0.30f, 1.f));
            }
            else
            {
                CoolerPeelFilm->SetRelativeLocation(FVector::ZeroVector);
                CoolerPeelFilm->SetRelativeRotation(FRotator::ZeroRotator);
                CoolerPeelFilm->SetRelativeScale3D(FVector::OneVector);
            }
        }
    }
    Seat(Shroud, Stage==4, Stage==3 || (Mat && Stage<3), Stage==4, FVector(0,0,1.7+Separation*5.2), 4.5*(1.-Separation));
}

Vectra::FBenchTuningConfig AVectraLab::GetBenchTuningConfig() const
{
    Vectra::FBenchTuningConfig Cfg;
    Cfg.SiliconQualityMin = FMath::Clamp(SiliconQualityMin, 0.75f, 1.0f);
    Cfg.SiliconQualityMax = FMath::Clamp(SiliconQualityMax, Cfg.SiliconQualityMin, 1.30f);
    Cfg.ThrottleStartTempC = ThermalThrottleTempC;
    Cfg.ArtifactTempC = ArtifactStartTempC;
    Cfg.CrashTempC = InstabilityCrashTempC;
    Cfg.ScorchedVrmTempC = ScorchedVrmTempC;
    if(Mode) Cfg.Product=Mode->Simulation.BuildSpec();
    return Cfg;
}

void AVectraLab::RollSiliconQuality(int32 DesignIndex)
{
    if (DesignIndex < 0 || DesignIndex >= Vectra::BoardCount) return;
    if (bAutomated || FParse::Param(FCommandLine::Get(),TEXT("VectraCraftRoute")))
    {
        // Manual fixtures exercise real tools with automation temporarily off. Roll once per board.
        SiliconQuality[DesignIndex] = 1.f;
        bSiliconRolled[DesignIndex] = true;
        return;
    }
    const auto Cfg = GetBenchTuningConfig();
    const bool Qualified=Mode && Mode->Simulation.Starter() && Mode->Simulation.JobIndex()==1 && DesignIndex==Mode->Simulation.Tier() && Cfg.Product.Buyer==0;
    const float Floor=Qualified ? 1.f : Cfg.SiliconQualityMin;
    SiliconQuality[DesignIndex] = FMath::FRandRange(Floor,FMath::Max(Floor,Cfg.SiliconQualityMax));
    bSiliconRolled[DesignIndex] = true;
    bVrmScorched[DesignIndex] = Mode && Mode->Simulation.PowerDamaged41(DesignIndex);
}

float AVectraLab::CurrentSiliconQuality(int32 DesignIndex)
{
    if (!Mode) return 1.f;
    const auto& Sim = Mode->Simulation;
    if (LastSiliconJobIndex != Sim.JobIndex())
    {
        LastSiliconJobIndex = Sim.JobIndex();
        for (int32 I = 0; I < Vectra::BoardCount; ++I)
        {
            bSiliconRolled[I] = false;
            SiliconQuality[I] = 1.f;
            bVrmScorched[I] = false;
            BenchRepairSlot[I]=0;
            bAssemblyDefectsInit[I]=false;
        }
        ResetBenchFailure();
    }
    const int32 Idx = (DesignIndex == INDEX_NONE) ? Sim.GetOrder().Lab.Selection() : DesignIndex;
    if (Idx < 0 || Idx >= Vectra::BoardCount) return 1.f;
    if (!bSiliconRolled[Idx])
        RollSiliconQuality(Idx);
    return SiliconQuality[Idx];
}

void AVectraLab::ResetAssemblyDefects(int32 DesignIndex, bool bFreshBuild)
{
    if (DesignIndex < 0 || DesignIndex >= Vectra::BoardCount) return;
    BenchRepairSlot[DesignIndex]=0;
    const bool FixtureClean=bAutomated && !FParse::Param(FCommandLine::Get(),TEXT("VectraCraftRoute"));
    if (FixtureClean || !bFreshBuild)
    {
        AssemblyDefects[DesignIndex] = Vectra::FAssemblyDefects::Clean();
    }
    else
    {
        AssemblyDefects[DesignIndex] = Vectra::FAssemblyDefects::Clean();
        AssemblyDefects[DesignIndex].bCoolerFilmRemoved = false;
        AssemblyDefects[DesignIndex].bThermalPasteApplied = false;
        AssemblyDefects[DesignIndex].ThermalPasteCoverage = 0.f;
    }
    if(Mode && Mode->Simulation.BuildSpec().Interface==2) AssemblyDefects[DesignIndex].bUseLiquidMetal=true;
    bAssemblyDefectsInit[DesignIndex] = true;
    DiePaintMask[DesignIndex] = 0;
    for (int32 C = 0; C < 9; ++C) ChipReflowTempC[DesignIndex][C] = 25.f;
    PadAlignSum[DesignIndex] = 0.f;
    PadAlignCount[DesignIndex] = 0;
    for (int32 P = 0; P < 8; ++P)
    {
        PlacedPadOffset[DesignIndex][P] = FVector2D::ZeroVector;
        PlacedPadYaw[DesignIndex][P] = 0.f;
        PlacedPadCov[DesignIndex][P] = 0.f;
        PlacedPadOverhang[DesignIndex][P] = false;
    }
    ClearPasteCanvas(DesignIndex);
    if (!bFreshBuild || FixtureClean)
    {
        if (AssemblyDefects[DesignIndex].bThermalPasteApplied)
            FillPasteCanvas(DesignIndex, AssemblyDefects[DesignIndex].bUseLiquidMetal);
    }
    bAlcoholEraser = false;
    bHadPrevPasteUV = false;
    ReflowLiveTempC = 25.f;
    bReflowHeatActive = false;
    bReflowScorchTriggered = false;
}

void AVectraLab::RecomputePadStats(int32 DesignIndex, int32 ChipCount)
{
    if (DesignIndex < 0 || DesignIndex >= Vectra::BoardCount) return;
    float Sum = 0.f;
    uint8 Count = 0, Mis = 0;
    for (int32 I = 0; I < 8; ++I)
    {
        if (PlacedPads[DesignIndex].Has(I))
        {
            Sum += PlacedPadCov[DesignIndex][I];
            ++Count;
            if (PlacedPadOverhang[DesignIndex][I]) ++Mis;
        }
    }
    PadAlignSum[DesignIndex] = Sum;
    PadAlignCount[DesignIndex] = Count;
    AssemblyDefects[DesignIndex].TotalVramChips = uint8_t(ChipCount);
    AssemblyDefects[DesignIndex].MissingVramPads = uint8_t(FMath::Max(0, ChipCount - int32(Count)));
    AssemblyDefects[DesignIndex].MisalignedVramPads = Mis;
    AssemblyDefects[DesignIndex].PadCoveragePct = Count > 0
        ? FMath::Clamp(Sum / float(FMath::Max(1, ChipCount)), 0.f, 100.f) : 0.f;
}

void AVectraLab::ClearPasteCanvas(int32 DesignIndex)
{
    if (DesignIndex < 0 || DesignIndex >= Vectra::BoardCount) return;
    constexpr int32 Total = PasteCanvasRes * PasteCanvasRes;
    PasteMask[DesignIndex].Init(0, Total);
    PasteKindMask[DesignIndex].Init(0, Total);
    DiePaintMask[DesignIndex] = 0;
    bPasteCanvasDirty = true;
}

void AVectraLab::FillPasteCanvas(int32 DesignIndex, bool bLiquidMetal)
{
    if (DesignIndex < 0 || DesignIndex >= Vectra::BoardCount) return;
    constexpr int32 Total = PasteCanvasRes * PasteCanvasRes;
    if (PasteMask[DesignIndex].Num() != Total) ClearPasteCanvas(DesignIndex);
    auto& Mask = PasteMask[DesignIndex];
    auto& Kind = PasteKindMask[DesignIndex];
    const uint8 KVal = bLiquidMetal ? 2 : 1;
    for (int32 Y = 0; Y < PasteCanvasRes; ++Y)
    {
        for (int32 X = 0; X < PasteCanvasRes; ++X)
        {
            // Smoothly cover the inner silicon die (px 46..209 -> [-1.81, +1.81] cm)
            // with slightly rounded corners so coverage reaches 100% with zero SMD spill.
            const float AX = FMath::Max(0.f,FMath::Abs(float(X)-127.5f)-78.f);
            const float AY = FMath::Max(0.f,FMath::Abs(float(Y)-127.5f)-78.f);
            const float SuperR = FMath::Sqrt(AX*AX+AY*AY)/6.f;
            if (SuperR <= 1.0f)
            {
                // Keep a solid die interior and feather just the outer edge.
                const float H = 1.f - FMath::SmoothStep(0.94f, 1.f, SuperR);
                Mask[Y * PasteCanvasRes + X] = uint8(FMath::Clamp(FMath::RoundToInt(H * 245.f), 0, 255));
                Kind[Y * PasteCanvasRes + X] = KVal;
            }
            else if (!(Kind[Y*PasteCanvasRes+X]==2 && (X<40 || X>215 || Y<40 || Y>215)))
            {
                Mask[Y * PasteCanvasRes + X] = 0;
                Kind[Y * PasteCanvasRes + X] = 0;
            }
        }
    }
    DiePaintMask[DesignIndex] = 0xFFFFu;
    AssemblyDefects[DesignIndex].bThermalPasteApplied = true;
    AssemblyDefects[DesignIndex].ThermalPasteCoverage = 1.f;
    AssemblyDefects[DesignIndex].AppliedMetalFraction=bLiquidMetal ? 1.f : 0.f;
    RecomputePasteStats(DesignIndex);
    bPasteCanvasDirty = true;
}

void AVectraLab::StampPasteCanvas(int32 DesignIndex, FVector2D FromUV, FVector2D ToUV, bool bLiquidMetal, bool bErase)
{
    if (DesignIndex < 0 || DesignIndex >= Vectra::BoardCount) return;
    constexpr int32 Total = PasteCanvasRes * PasteCanvasRes;
    if (PasteMask[DesignIndex].Num() != Total) ClearPasteCanvas(DesignIndex);
    auto& Mask = PasteMask[DesignIndex];
    auto& Kind = PasteKindMask[DesignIndex];
    const float RadiusPx = bErase ? 23.f : (bLiquidMetal ? 16.f : 19.f);
    const FVector2D P0(FromUV.X * PasteCanvasRes, FromUV.Y * PasteCanvasRes);
    const FVector2D P1(ToUV.X * PasteCanvasRes, ToUV.Y * PasteCanvasRes);
    const float Dist = float((P1 - P0).Size());
    const int32 Steps = FMath::Max(1, FMath::CeilToInt(Dist / 2.2f));
    const uint8 KVal = bLiquidMetal ? 2 : 1;
    for (int32 S = 0; S <= Steps; ++S)
    {
        const float Alpha = Steps > 0 ? float(S) / float(Steps) : 1.f;
        const FVector2D C = FMath::Lerp(P0, P1, Alpha);
        const int32 MinX = FMath::Max(0, FMath::FloorToInt(C.X - RadiusPx));
        const int32 MaxX = FMath::Min(PasteCanvasRes - 1, FMath::CeilToInt(C.X + RadiusPx));
        const int32 MinY = FMath::Max(0, FMath::FloorToInt(C.Y - RadiusPx));
        const int32 MaxY = FMath::Min(PasteCanvasRes - 1, FMath::CeilToInt(C.Y + RadiusPx));
        for (int32 Y = MinY; Y <= MaxY; ++Y)
        {
            for (int32 X = MinX; X <= MaxX; ++X)
            {
                const float D = FMath::Sqrt(FMath::Square(float(X) - C.X) + FMath::Square(float(Y) - C.Y));
                if (D > RadiusPx) continue;
                // UE SmoothStep requires ascending edges. Invert the ramp for a solid brush centre.
                const float Falloff = 1.f - FMath::SmoothStep(RadiusPx * 0.18f, RadiusPx, D);
                const int32 Idx = Y * PasteCanvasRes + X;
                if (bErase)
                {
                    const int32 Sub = FMath::RoundToInt(Falloff * 255.f);
                    const int32 Next = FMath::Max(0, int32(Mask[Idx]) - Sub);
                    Mask[Idx] = uint8(Next);
                    if (Next < 12) { Mask[Idx] = 0; Kind[Idx] = 0; }
                }
                else
                {
                    const uint8 Stamp = uint8(FMath::Clamp(FMath::RoundToInt(Falloff * 245.f), 0, 255));
                    if (Stamp > Mask[Idx]) Mask[Idx] = Stamp;
                    // Covering a conductive spill with paste cannot clean the contacts.
                    if (Stamp >= 32 && (Kind[Idx] != 2 || (X >= 40 && X <= 215 && Y >= 40 && Y <= 215)))
                        Kind[Idx] = KVal;
                }
            }
        }
    }
    RecomputePasteStats(DesignIndex);
    bPasteCanvasDirty = true;
}

void AVectraLab::RecomputePasteStats(int32 DesignIndex)
{
    if (DesignIndex < 0 || DesignIndex >= Vectra::BoardCount) return;
    const auto& Mask = PasteMask[DesignIndex];
    const auto& Kind = PasteKindMask[DesignIndex];
    if (Mask.Num() != PasteCanvasRes * PasteCanvasRes || Kind.Num() != Mask.Num()) return;
    // The recorded material on the collar determines risk, independent of the selected tool.
    int32 DieTotal = 0, DiePainted = 0, SpillPx = 0, AnyPainted = 0;
    for (int32 Y = 0; Y < PasteCanvasRes; ++Y)
    {
        const bool InDieY = (Y >= 46 && Y <= 209);
        const bool FarOutY = (Y < 40 || Y > 215);
        for (int32 X = 0; X < PasteCanvasRes; ++X)
        {
            const int32 Idx = Y * PasteCanvasRes + X;
            const uint8 M = Mask[Idx];
            if (M >= 32) ++AnyPainted;
            const bool InDie = InDieY && (X >= 46 && X <= 209);
            if (InDie)
            {
                ++DieTotal;
                if (M >= 48) ++DiePainted;
            }
            else if ((FarOutY || X < 40 || X > 215) && M >= 64 && Kind[Idx] == 2)
            {
                ++SpillPx;
            }
        }
    }
    auto& Def = AssemblyDefects[DesignIndex];
    // One visible percentage point represents one percent of the die.
    const float Cov = DieTotal > 0 ? float(DiePainted) / float(DieTotal) : 0.f;
    Def.bThermalPasteApplied = AnyPainted > 12;
    Def.ThermalPasteCoverage = Cov;
    Def.bLiquidMetalShort = (!Def.bBarrierTapeApplied && SpillPx >= 18);
#include "BenchCompoundStats.inl"
}

void AVectraLab::RefreshPasteCanvasTexture(int32 DesignIndex)
{
    if (DesignIndex < 0 || DesignIndex >= Vectra::BoardCount || !PasteCanvasTex) return;
    constexpr int32 Total = PasteCanvasRes * PasteCanvasRes;
    if (PasteMask[DesignIndex].Num() != Total) ClearPasteCanvas(DesignIndex);
    const auto& Mask = PasteMask[DesignIndex];
    const auto& Kind = PasteKindMask[DesignIndex];
    if (!PasteCanvasTex->GetPlatformData() || PasteCanvasTex->GetPlatformData()->Mips.IsEmpty()) return;
    auto& Mip = PasteCanvasTex->GetPlatformData()->Mips[0];
    FColor* Pixels = static_cast<FColor*>(Mip.BulkData.Lock(LOCK_READ_WRITE));
    if (!Pixels) return;
    const FVector LightDir = FVector(-0.46f, -0.34f, 0.82f).GetSafeNormal();
    const FVector HalfDir = (LightDir + FVector(0.f, 0.f, 1.f)).GetSafeNormal();
    for (int32 Y = 0; Y < PasteCanvasRes; ++Y)
    {
        const int32 Y0 = FMath::Max(0, Y - 1), Y1 = FMath::Min(PasteCanvasRes - 1, Y + 1);
        for (int32 X = 0; X < PasteCanvasRes; ++X)
        {
            const int32 Idx = Y * PasteCanvasRes + X;
            const uint8 H = Mask[Idx];
            if (H < 10)
            {
                Pixels[Idx] = FColor(0, 0, 0, 0);
                continue;
            }
            const int32 X0 = FMath::Max(0, X - 1), X1 = FMath::Min(PasteCanvasRes - 1, X + 1);
            const float Gx = float(int32(Mask[Y * PasteCanvasRes + X1]) - int32(Mask[Y * PasteCanvasRes + X0])) / 255.f;
            const float Gy = float(int32(Mask[Y1 * PasteCanvasRes + X]) - int32(Mask[Y0 * PasteCanvasRes + X])) / 255.f;
#include "BenchCompoundPixel.inl"
        }
    }
    Mip.BulkData.Unlock();
    if (PasteCanvasTex->GetResource())
    {
        static FUpdateTextureRegion2D Region(0, 0, 0, 0, PasteCanvasRes, PasteCanvasRes);
        const uint32 Pitch = PasteCanvasRes * sizeof(FColor);
        const uint8* RawSrc = static_cast<const uint8*>(Mip.BulkData.LockReadOnly());
        if (RawSrc)
        {
            TArray<uint8>* CopyBuf = new TArray<uint8>(RawSrc, PasteCanvasRes * PasteCanvasRes * sizeof(FColor));
            Mip.BulkData.Unlock();
            PasteCanvasTex->UpdateTextureRegions(0, 1, &Region, Pitch, sizeof(FColor), CopyBuf->GetData(),
                [CopyBuf](uint8*, const FUpdateTextureRegion2D*) { delete CopyBuf; });
        }
    }
    else
    {
        PasteCanvasTex->UpdateResource();
    }
    PasteCanvasDesign = DesignIndex;
    bPasteCanvasDirty = false;
}

bool AVectraLab::ShouldBlockOrbitDrag(FVector2D P) const
{
    if (!Mode || !ViewCamera || bAutomated) return false;
    const auto& Sim = Mode->Simulation;
    if (NeedsStencil())
    {
        // Prevent LMB hold during BGA solder dispensing from orbiting the board.
        return P.X >= 220. && P.X <= 960. && P.Y >= 140. && P.Y <= 720.;
    }
    if (!PreparingBoard()) return false;
    const int32 Design = Sim.GetOrder().Lab.Selection();
    if (Design < 0 || Design >= Vectra::BoardCount) return false;
    const int32 Step = Prep[Design];
    const FTransform Inspection = BenchPose();
    const FVector Eye = ViewCamera->GetActorLocation();
    const FQuat Lens = ViewCamera->GetActorQuat();
    const double Focal = 800. / FMath::Tan(FMath::DegreesToRadians(
        double(ViewCamera->GetCameraComponent()->FieldOfView) * .5));
    const FVector Ray = Lens.RotateVector(FVector(Focal, P.X - 800., 450. - P.Y));
    const FVector LocalEye = Inspection.InverseTransformPosition(Eye);
    const FVector LocalRay = Inspection.InverseTransformVector(Ray);
    if (LocalRay.Z >= -.001 || LocalEye.Z <= -1.385) return false;
    const FVector Hit = LocalEye + LocalRay * ((-1.385 - LocalEye.Z) / LocalRay.Z);
    if (Step == 2)
    {
        // Block orbit drag over the GPU die + SMD collar using the exact Board plane (Z = 0.515).
        const FTransform DieXform = Board ? Board->GetComponentTransform() : (FTransform(FVector(0.,0.,-1.9)) * Inspection);
        const FVector DieOrigin = DieXform.InverseTransformPosition(Eye);
        const FVector DieDir = DieXform.InverseTransformVectorNoScale(Ray);
        if (DieDir.Z < -1.e-4 && DieOrigin.Z > 0.515)
        {
            const FVector DieHit = DieOrigin + DieDir * ((0.515 - DieOrigin.Z) / DieDir.Z);
            if (FMath::Abs(DieHit.X) <= 4.0 && FMath::Abs(DieHit.Y) <= 4.0) return true;
        }
    }
    if (Step == 1 || Step == 2)
    {
        // Block orbit drag when clicking directly on any already-placed thermal pad so tweezers can pick it up.
        const FVector PadHit = LocalEye + LocalRay * ((-1.31 - LocalEye.Z) / LocalRay.Z);
        const int32 Chips = Sim.GetOrder().Lab.ChipsFitted();
        for (int32 I = 0; I < Chips && I < 8; ++I)
        {
            if (!PlacedPads[Design].Has(I)) continue;
            const FVector PadCenter = MemoryPad(I) + FVector(PlacedPadOffset[Design][I].X, PlacedPadOffset[Design][I].Y, 0.);
            const FVector2D D = FVector2D(PadHit.X - PadCenter.X, PadHit.Y - PadCenter.Y).GetRotated(-PlacedPadYaw[Design][I]);
            const double HX = (I < 4 ? 0.90 : 1.12);
            const double HY = (I < 4 ? 1.12 : 0.90);
            if (FMath::Abs(D.X) <= HX && FMath::Abs(D.Y) <= HY)
                return true;
        }
    }
    return false;
}

bool AVectraLab::CoolerFilmBlocksDrag() const
{
    if (bAutomated || !Mode || GuestMat()) return false;
    const auto& Sim = Mode->Simulation;
    if (Sim.Fitted() != 2 || PreparingBoard()) return false;
    const int32 Design = Sim.GetOrder().Lab.Selection();
    if (Design < 0 || Design >= Vectra::BoardCount) return false;
    const double PeelElapsed = GetWorld() ? (GetWorld()->GetTimeSeconds() - FilmPeelAt) : 10.0;
    const bool Peeling = !bReducedMotion && PeelElapsed >= 0.0 && PeelElapsed < 0.35;
    // A player can miss the liner. Only the brief peel motion locks the
    // cooler. Unpeeled installations keep the physical film and heat penalty.
    return Peeling;
}

Vectra::FAssemblyDefects AVectraLab::CurrentAssemblyDefects(int32 DesignIndex)
{
    if (!Mode) return Vectra::FAssemblyDefects::Clean();
    const auto& Sim = Mode->Simulation;
    if (LastSiliconJobIndex != Sim.JobIndex())
    {
        LastSiliconJobIndex = Sim.JobIndex();
        for (int32 I = 0; I < Vectra::BoardCount; ++I)
        {
            bSiliconRolled[I] = false;
            SiliconQuality[I] = 1.f;
            bVrmScorched[I] = false;
            bAssemblyDefectsInit[I] = false;
            BenchRepairSlot[I]=0;
            AssemblyDefects[I] = Vectra::FAssemblyDefects::Clean();
        }
        ResetBenchFailure();
    }
    const int32 Idx = (DesignIndex == INDEX_NONE) ? Sim.GetOrder().Lab.Selection() : DesignIndex;
    if (Idx < 0 || Idx >= Vectra::BoardCount) return Vectra::FAssemblyDefects::Clean();
    if (!bAssemblyDefectsInit[Idx])
    {
        // Fresh unmounted boards start with protective peel-film on; already-assembled loaded saves default clean.
        const bool bFresh = Sim.GetOrder().Lab.Fitted() < 3;
        ResetAssemblyDefects(Idx, bFresh);
    }
    return bAutomated && !FParse::Param(FCommandLine::Get(),TEXT("VectraCraftRoute")) ? Vectra::FAssemblyDefects::Clean() : AssemblyDefects[Idx];
}

void AVectraLab::ResetBenchFailure()
{
    BenchFailState = Vectra::EBenchFailReason::None;
    BenchFailProgress = 0.f;
    BenchFailTempC = 0.f;
    BenchFailClockMHz = 0.f;
    BenchFailDetail.Empty();
    BenchAdvice46.Empty();
    bRelayGuide46=false;
}

#include "FaultSound37.inl"
#include "Relay37.inl"

void AVectraLab::TickLiveBenchmarkSafety()
{
    if(!Mode || bTitle) return;
    if(Runs37.Active.Id && !Mode->Simulation.IsRunning())
        RecordRelay37(Outcome37.FirstFaultTick>=0);
    // Update blue-white electric spark flash decay on short-circuit / VRM failure.
    if (BenchSparkLight)
    {
        if (auto* SparkLamp = Cast<UPointLightComponent>(BenchSparkLight->GetRootComponent()))
        {
            const double Elapsed = GetWorld() ? (GetWorld()->GetTimeSeconds() - SparkFlashAt) : 10.;
            if (Elapsed >= 0. && Elapsed < 0.45 && !bReducedMotion)
            {
                const float Decay = FMath::Square(1.f - float(Elapsed / 0.45));
                const float Flicker = 0.55f + 0.45f * FMath::Abs(FMath::Sin(float(Elapsed * 75.0)));
                SparkLamp->SetIntensity(44.f * Decay * Flicker);
            }
            else if (SparkLamp->Intensity > 0.f)
            {
                SparkLamp->SetIntensity(0.f);
            }
        }
    }
}

void AVectraLab::UpdateFans()
{
    float TargetRPM = 0.f, AudioUsage=0.f, Drive54=0.f;
    Vectra::EBenchCue47 Cue47{};
    const float Dt = GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.f;
    if (!bTitle && Mode)
    {
        const auto& Sim = Mode->Simulation;
        if (Sim.IsRunning())
        {
            const auto Defects=Runs37.Active.Id ? Runs37.Active.Defects : CurrentAssemblyDefects();
            const auto FanSample = Runs37.Active.Id ? Runs37.Active.Sample(Sim.Progress()) : Vectra::ReadBenchmarkTuned(
                Sim.GetOrder().Lab.Board(), Sim.Progress(), LastTestedTuning, CurrentSiliconQuality(), GetBenchTuningConfig(), Defects);
            TargetRPM=FanSample.Reading.FanRPM;
            AudioUsage=FanSample.Reading.Usage;
        Drive54=Vectra::ElectricDrive54(Runs37.Active.Id ? Runs37.Active.Tune : LastTestedTuning);
            Cue47=Vectra::BenchCue47(FanSample,Defects,Runs37.Active.Id ? Runs37.Active.Tune : LastTestedTuning);
        }
        else if (View==EView::Test && RelayPanel39.Running)
        {
            TargetRPM=RelayPanel39.FanRPM;
            AudioUsage=RelayPanel39.Load;
        Drive54=Vectra::ElectricDrive54(ActiveTuning);
            Cue47=Vectra::BenchCue47(RelayPanel39.Data.Last,CurrentAssemblyDefects(),ActiveTuning);
        }
        else if (Sim.HasResult() && Sim.Assembled() && bRigConnected && BenchFailState == Vectra::EBenchFailReason::None)
        {
            // Gentle idle spin on the test bench responding to the selected Fan Curve.
            const auto Curve = LastTestedTuning.FanCurveMode();
            TargetRPM = (Curve == Vectra::EFanCurveMode::Quiet) ? 620.f :
                        (Curve == Vectra::EFanCurveMode::Aggressive) ? 1180.f : 820.f;
        }
    }

    // Smooth spool-up / spool-down inertia so 3D fan meshes spin in real time proportional to RPM.
    const float Rate = (TargetRPM > CurrentFanRPM) ? 5.5f : 2.8f;
    CurrentFanRPM = bReducedMotion ? TargetRPM : FMath::FInterpTo(CurrentFanRPM, TargetRPM, Dt, Rate);
    if (TargetRPM <= 0.f && CurrentFanRPM < 25.f) CurrentFanRPM = 0.f;

    if (CurrentFanRPM > 0.f)
    {
        // Proportional angular velocity driven by live Fan speed (RPM), capped gently to avoid aliasing.
        const float Degrees = FMath::Min(24.f, CurrentFanRPM * FanSpinDegreesPerRPM * Dt);
        FanAngle = FMath::Fmod(FanAngle + Degrees, 360.f);
        for (auto& Fan : Fans)
        {
            if (Fan && !Fan->bHiddenInGame) Fan->SetRelativeRotation(FRotator(0, FanAngle, 0));
        }
    }

    const float AudioRPM = (!bTitle && !bAtGarage44 && Mode) ? CurrentFanRPM : 0.f;
    if ((!bAutomated || bRouteAudio) && (AudioRPM > 0.f || BenchVoice))
    {
        UAudioComponent* Voice = BenchVoice.Get();
        FVector Source = Pivot->GetComponentLocation();
        if (Home.Decorating() && Office)
        {
            const FVector Base = Home.bFreeBay ? Home.SavedBay :
                Home.bBayInset ? FVector(-30., 445., 0.) : FVector(0., 460., 0.);
            Source = Office->GetActorLocation() + FVector(Base.X, Base.Y, 83.23) +
                FRotator(0., Base.Z, 0.).RotateVector(Home.ToolDelta(Home.Seats, Vectra::EquipMat));
        }
        Vectra::UpdateBenchFan(GetWorld(), Voice, Source,
            bMuted || bSettings ? 0.f : AudioRPM,AudioUsage,Mode ? Mode->Simulation.BuildSpec().Cooler : 0,Cue47,Drive54);
        BenchVoice = Voice;
    }
}

void AVectraLab::CreateCard()
{
    // The bench-only mounting cradle keeps its original instanced supports.
    auto Batch = [this](USceneComponent* Parent, UStaticMesh* Shape, const FLinearColor& Color)
    {
        auto* Parts = NewObject<UInstancedStaticMeshComponent>(Parent->GetOwner());
        Parts->SetupAttachment(Parent);
        Parts->SetMobility(EComponentMobility::Movable);
        Parts->SetStaticMesh(Shape);
        Parts->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Parts->SetCanEverAffectNavigation(false);
        auto* Finish = UMaterialInstanceDynamic::Create(Surface, Parts);
        Finish->SetVectorParameterValue(TEXT("Color"), Color);
        const bool MetalPart=Color.R > .19f && Color.B < .5f;
        Finish->SetScalarParameterValue(TEXT("Roughness"), MetalPart ? .32f : .5f);
        Finish->SetScalarParameterValue(TEXT("Metallic"), MetalPart ? .57f : .05f);
        Finish->SetScalarParameterValue(TEXT("Detail"), .3f);
        Parts->SetMaterial(0, Finish);
        Parts->RegisterComponent();
        return Parts;
    };
    auto Part = [](UInstancedStaticMeshComponent* Mesh, FVector Pos, FVector Size, float Yaw = 0)
    {
        Mesh->AddInstance(FTransform(FRotator(0, Yaw, 0), Pos, Size / 100.0), false);
    };
    const FLinearColor Ink(0.009f, 0.011f, 0.014f);
    GpuDie = MakeLayer(Board->GetOwner(), Board);
    Cooler = MakeLayer(Pivot->GetOwner(), Pivot);
    MemoryBanks.Reset();
    for (int32 I=0; I<8; ++I)
    {
        USceneComponent* Chip = MakeLayer(Board->GetOwner(), Board);
        Chip->SetRelativeLocation(MemoryPad(I));
        MemoryBanks.Add(Chip);
    }

    if (Board->GetOwner() != ReferenceRig.Get())
    {
        // Two insulating saddles, an anodized crossbar and a weighted swivel base.
        auto* Jig = MakeLayer(Board->GetOwner(), Board);
        Jig->ComponentTags.Add(BenchCradleTag);
        Jig->SetRelativeLocation(FVector(0,0,-.11));
        const FLinearColor Slate(.046f,.065f,.078f);
        auto* Pads = Batch(Jig, BoxMesh, Ink);
        auto* Rail = Batch(Jig, BoxMesh, Slate);
        auto* Joint = Batch(Jig, SphereMesh, Slate);
        auto* Post = MakeLayer(Board->GetOwner(), Board);
        Post->SetAbsolute(false,true,false);
        Post->SetWorldRotation(FRotator::ZeroRotator);
        Post->SetRelativeLocation(FVector(0,0,-3.11));
        Post->ComponentTags.Add(BenchCradleTag);
        auto* Base = Batch(Post, RoundMesh, Slate);
        auto* Rubber = Batch(Post, RoundMesh, Ink);
        auto* Shaft = Batch(Post, RoundMesh, FLinearColor(.155f,.185f,.20f));
        for (double Y : {-9.7,9.7})
        {
            Part(Pads, {0,Y,-.24}, {9.4,2.1,.48});
            Part(Rail, {0,Y,-.82}, {9.7,2.35,.68});
        }
        Part(Rail, {0,0,-1.72}, {3.65,21.65,1.12});
        Part(Joint, {0,0,-3.}, {3.35,3.35,3.35});
        Part(Shaft, {0,0,-1.76}, {2.45,2.45,3.52});
        Part(Rubber, {0,0,-3.80}, {3.9,3.9,.56});
        Part(Base, {0,0,-5.36}, {3.65,3.65,2.56});
        Part(Base, {0,0,-7.04}, {13.8,13.8,.8});
        Part(Rubber, {0,0,-7.72}, {14.2,14.2,.56});
    }
    // The bench and shippable sample share the same geometry recipe.
    VectraHardware::FHardware Hardware{Surface.Get()};
    // CreateStage builds the shipping copy first. Both assemblies share
    // the same shroud paint. The processor on each fan cap has fixed inks.
    if (ReferenceRig && Pivot->GetOwner()!=ReferenceRig.Get())
        if (auto* Inlay=ReferenceRig->FindComponentByTag<UProceduralMeshComponent>(VectraHardware::StripeTag))
            Hardware.Stripe=CastChecked<UMaterialInstanceDynamic>(Inlay->GetMaterial(0));
    Hardware.BoardParts(Board,MemoryBanks);
    // The dispatch sample is always assembled and never exposes its socket.
    if (Board->GetOwner()!=ReferenceRig.Get())
        Hardware.SocketPins(Board)->ComponentTags.Add(SocketPinsTag);
    Hardware.Processor(GpuDie);
    if (Board->GetOwner()!=ReferenceRig.Get())
    {
        // Thermal material follows the PCB when the cooler lifts away.
        // The physical dispatch prop never exposes the contact surfaces.
        for (int I=0; I<8; ++I)
        {
            VectraHardware::FMetalwork Pad;
            Pad.Housing({0.,0.,.590},
                I<4 ? FVector(1.65,2.09,.35) : FVector(2.09,1.65,.35),.08);
            auto* PadMesh=Hardware.Finish(Board,Pad,{.26f,.54f,.82f},.90f,0.f);
            PadMesh->bUseComplexAsSimpleCollision = true;
            PadMesh->SetCollisionObjectType(ECC_WorldDynamic);
            PadMesh->CreateMeshSection(0,Pad.Points,Pad.Indices,Pad.Normals,Pad.UV,TArray<FColor>(),Pad.Tangents,true);
            PadMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
            PadMesh->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
            PadMesh->SetRelativeLocation(MemoryPad(I));
            HeatPads.Add(PadMesh);
        }
        // 256x256 dynamic MS-Paint-style paste / liquid-metal canvas quad over GPU die + SMD collar.
        PasteCanvasTex = UTexture2D::CreateTransient(PasteCanvasRes, PasteCanvasRes, PF_B8G8R8A8);
        if (PasteCanvasTex)
        {
            PasteCanvasTex->SRGB = true;
            PasteCanvasTex->NeverStream = true;
            PasteCanvasTex->Filter = TF_Bilinear;
            PasteCanvasTex->AddressX = TA_Clamp;
            PasteCanvasTex->AddressY = TA_Clamp;
            if (PasteCanvasTex->GetPlatformData() && !PasteCanvasTex->GetPlatformData()->Mips.IsEmpty())
            {
                auto& InitMip = PasteCanvasTex->GetPlatformData()->Mips[0];
                if (void* InitPtr = InitMip.BulkData.Lock(LOCK_READ_WRITE))
                {
                    FMemory::Memzero(InitPtr, PasteCanvasRes * PasteCanvasRes * sizeof(FColor));
                    InitMip.BulkData.Unlock();
                }
            }
            PasteCanvasTex->UpdateResource();
        }
        auto* CanvasMesh = NewObject<UProceduralMeshComponent>(Board->GetOwner());
        CanvasMesh->SetupAttachment(Board);
        CanvasMesh->SetMobility(EComponentMobility::Movable);
        CanvasMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        CanvasMesh->SetCanEverAffectNavigation(false);
        CanvasMesh->SetCastShadow(false);
        CanvasMesh->SetAffectDynamicIndirectLighting(false);
        constexpr double HalfCM = 2.80;
        const TArray<FVector> Verts = {
            {-HalfCM, -HalfCM, 0.515}, { HalfCM, -HalfCM, 0.515},
            { HalfCM,  HalfCM, 0.515}, {-HalfCM,  HalfCM, 0.515}
        };
        // Clockwise winding in UE left-handed coordinates so the upward (+Z) face is NOT backface-culled!
        const TArray<int32> Tris = { 0, 2, 1, 0, 3, 2 };
        const TArray<FVector> Norms = { FVector::UpVector, FVector::UpVector, FVector::UpVector, FVector::UpVector };
        const TArray<FVector2D> UVs = { {0.,0.}, {1.,0.}, {1.,1.}, {0.,1.} };
        CanvasMesh->CreateMeshSection(0, Verts, Tris, Norms, UVs, {}, {}, false);
        if (auto* TranslucentMat = LoadObject<UMaterialInterface>(nullptr,
            TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Translucent.Widget3DPassThrough_Translucent")))
        {
            PasteCanvasMat = UMaterialInstanceDynamic::Create(TranslucentMat, CanvasMesh);
            if (PasteCanvasMat)
            {
                PasteCanvasMat->SetVectorParameterValue(TEXT("TintColorAndOpacity"), FLinearColor::White);
                PasteCanvasMat->SetVectorParameterValue(TEXT("BackColor"), FLinearColor(0.f, 0.f, 0.f, 0.f));
                PasteCanvasMat->SetScalarParameterValue(TEXT("OpacityFromTexture"), 1.0f);
                PasteCanvasMat->SetTextureParameterValue(TEXT("SlateUI"), PasteCanvasTex);
                CanvasMesh->SetMaterial(0, PasteCanvasMat);
            }
        }
        CanvasMesh->RegisterComponent();
        // Procedural meshes use the local vertex factory but don't collect its PSOs.
        // Queue the real translucent pass now so the first view of the card won't block.
        if (UMaterialInterface* CanvasMaterial = CanvasMesh->GetMaterial(0);
            CanvasMaterial && IsComponentPSOPrecachingEnabled())
        {
            FPSOPrecacheParams Params;
            CanvasMesh->SetupPrecachePSOParams(Params);
            CanvasMaterial->PrecachePSOs(&FLocalVertexFactory::StaticType, Params);
        }
        ThermalPaste = CanvasMesh;
        for (int32 DIdx = 0; DIdx < Vectra::BoardCount; ++DIdx) ClearPasteCanvas(DIdx);

        // 3D mirror-chrome liquid-metal spill droplets on surrounding SMD capacitors.
        LiquidMetalSpillMesh = MakeLayer(Board->GetOwner(), Board);
        VectraHardware::FMetalwork Drops;
        Drops.Housing({2.25, 0.85, .24}, {.42, .36, .16}, .12);
        Drops.Housing({2.55, -0.40, .24}, {.30, .28, .14}, .10);
        Drops.Housing({2.10, -1.35, .24}, {.34, .24, .12}, .09);
        Drops.Housing({-2.20, 1.10, .24}, {.28, .26, .12}, .09);
        Drops.Housing({1.55, 2.15, .24}, {.36, .30, .14}, .10);
        Hardware.Finish(LiquidMetalSpillMesh, Drops, {.92f, .96f, 1.f}, .06f, 1.0f);
        LiquidMetalSpillMesh->SetVisibility(false, true);

        // Dark charred scorch decal over the VRM MOSFET / capacitor area on thermal/short failure.
        VrmScorchMesh = MakeLayer(Board->GetOwner(), Board);
        VectraHardware::FMetalwork ScorchCore, ScorchHalo;
        ScorchCore.Housing({3.85, -1.25, .20}, {2.45, 3.80, .05}, .45);
        ScorchHalo.Housing({3.85, -1.25, .18}, {3.35, 4.95, .04}, .65);
        Hardware.Finish(VrmScorchMesh, ScorchCore, {.010f, .009f, .009f}, .96f, 0.f);
        Hardware.Finish(VrmScorchMesh, ScorchHalo, {.055f, .032f, .016f}, .90f, 0.f);
        VrmScorchMesh->SetVisibility(false, true);
    }
    Hardware.Radiator(Cooler);
    if (Board->GetOwner()!=ReferenceRig.Get())
    {
        // Glossy translucent-blue protective plastic sheet covering the heatsink coldplate
        // (clean low-profile coldplate film with no protruding white tab block through the fins).
        CoolerPeelFilm = MakeLayer(Cooler->GetOwner(), Cooler);
        VectraHardware::FMetalwork FilmBody, FilmBorder;
        // Cold plate bottom is -1.374 cm. Wrap only the perimeter of the liner.
        FilmBody.Housing({0.,0.,-1.399},{5.4,5.4,.05},.02);
        for(double Side40 : {-1.,1.})
        {
            FilmBorder.Block({2.74*Side40,0.,-1.396},{.08,5.56,.036});
            FilmBorder.Block({0.,2.74*Side40,-1.396},{5.4,.08,.036});
        }
        FilmBorder.Housing({-1.86,3.38,-1.404},{1.38,1.32,.052},.09);
        Hardware.Finish(CoolerPeelFilm, FilmBody, {.14f, .70f, 1.0f}, .08f, .14f);
        Hardware.Finish(CoolerPeelFilm, FilmBorder, {.48f, .90f, 1.0f}, .12f, .10f);
        CoolerPeelFilm->SetVisibility(false, true);
    }
    Hardware.Casing(Shroud);
    Shroud->ComponentTags.Add(VectraHardware::FrameTag);
    for (int32 Index=0;Index<3;++Index)
    {
        auto* Fan = MakeLayer(Shroud->GetOwner(), Shroud);
        Fan->ComponentTags.Add(VectraHardware::RotorTags[Index]);
        Fan->SetRelativeLocation(FVector(0,VectraHardware::FHardware::RotorY(2,Index),0));
        Fans.Add(Fan);
        Hardware.Impeller(Fan);
        if(Index==2) Fan->SetHiddenInGame(true,true);
    }
    if (Pivot->GetOwner()!=ReferenceRig)
    {
        BenchDriver=MakeLayer(Pivot->GetOwner(),Pivot);
        BenchToolMeshes::Build(BenchDriver,4,Hardware);
        BenchDriver->SetVisibility(false,true);

        // The controlled head clears the entire package field. The central
        // aperture leaves the silicon visible during the dwell.
        ReflowHead=MakeLayer(Pivot->GetOwner(),Pivot);
        auto* Hood=Batch(ReflowHead,BoxMesh,{.18f,.20f,.22f});
        auto* Gasket=Batch(ReflowHead,BoxMesh,Ink);
        auto* Heater=Batch(ReflowHead,BoxMesh,{.92f,.32f,.042f});
        for (double D : {-1.,1.})
        {
            Part(Hood,{D*4.85,0.,1.35},{1.3,12.,2.5});
            Part(Hood,{0.,D*5.36,1.35},{8.4,1.28,2.5});
            Part(Gasket,{D*4.85,0.,2.64},{1.36,12.,.18});
            Part(Heater,{D*4.14,0.,1.18},{.12,9.,.52});
            Part(Heater,{0.,D*4.67,1.18},{8.4,.12,.52});
            for(int V=-4; V<=4; ++V)
                Part(Gasket,{V*.8,D*5.35,2.61},{.4,.89,.08});
            Part(Gasket,{D*4.85,0.,4.2},{.82,1.28,3.});
        }
        Part(Hood,{0.,0.,5.72},{10.5,1.54,.81});
        Part(Gasket,{0.,0.,6.12},{5.,1.62,.24});
        Part(Heater,{-1.5,0.,6.25},{1.12,.29,.04});
        ReflowHead->SetVisibility(false,true);

        PasteTool=MakeLayer(Pivot->GetOwner(),Pivot);
        BenchToolMeshes::Build(PasteTool,3,Hardware);
        PasteTool->SetVisibility(false,true);
    }
}
