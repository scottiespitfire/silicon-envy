#include "VectraLab.h"
#include "StudioRecordings.h"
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
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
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
    Mode = GetWorld()->GetAuthGameMode<AVectraGameMode>();
    if (Mode && PlayerOwner && BoxMesh && RoundMesh && Surface)
    {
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
        bRouteAudio=bAutomated && FParse::Param(FCommandLine::Get(),TEXT("VectraOutdoor")) &&
            !FParse::Param(FCommandLine::Get(),TEXT("nosound"));
        Graphics.Configure(!bAutomated || FParse::Param(FCommandLine::Get(),TEXT("VectraGraphicsTest")));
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
    if (FParse::Param(FCommandLine::Get(), TEXT("VectraAudio"))) TestWorkshopMix();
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
    MoveInProps.Sync(MoveInBits);
    Home.SetMoveIn(MoveInBits);
    Phone3D.Build(Office,BoxMesh,RoundMesh,Surface);
    CarryHands.Build(Office,Surface);
    PizzaBox.Build(Office,BoxMesh,RoundMesh,Surface);
    Home.Update(Vectra::WorldTime(0.));
    auto Light = [World, this](const FVector& Location, const FLinearColor& Tint, float Intensity)
    {
        AActor* Stand = World->SpawnActor<AActor>();
        UPointLightComponent* Lamp = NewObject<UPointLightComponent>(Stand);
        Stand->SetRootComponent(Lamp);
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
    Set(BoxModel.Get(),PrintedModel+FString::Printf(TEXT("  /  %d GB"),PrintedMemory),1.93f,11.45f);
}

void AVectraLab::UpdateBrandStripe()
{
    if (!Mode || !Shroud) return;
    const auto& Sim=Mode->Simulation;
    const int32 Shade=Sim.Brand().Stripe[Sim.GetOrder().Lab.Selection()];
    static const FColor Swatches[]={
        {0x76,0xB9,0x00},{0x39,0xC5,0xDC},{0xF4,0x9C,0x45},
        {0xA2,0x8B,0xF5},{0xE6,0x55,0x59},{0xDD,0xE3,0xEA}
    };
    static const FName Tint(TEXT("Color"));
    for (USceneComponent* Child : Shroud->GetAttachChildren())
    {
        if (!Child->ComponentHasTag(VectraHardware::StripeTag)) continue;
        auto* Inlay=CastChecked<UProceduralMeshComponent>(Child);
        auto* Paint=CastChecked<UMaterialInstanceDynamic>(Inlay->GetMaterial(0));
        const auto Color=FLinearColor::FromSRGBColor(Swatches[FMath::Clamp(Shade,0,5)]);
        if (Paint->K2_GetVectorParameterValue(Tint)!=Color)
            Paint->SetVectorParameterValue(Tint,Color);
        break;
    }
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
    const bool Heating=bAnimate && Stage==2 && (ReflowDesign==Sim.GetOrder().Lab.Selection() || (GuidedTool && PrepStage==0));
    if (ReflowHead && ReflowHead->IsVisible()!=Heating) ReflowHead->SetVisibility(Heating,true);
    if (Heating && ReflowHead)
    {
        const double Remaining=GuidedTool ? 1.8 : ReflowUntil-Sim.ElapsedSeconds();
        const double Lift=Motion ? FMath::Clamp(1.-FMath::Min(Remaining,3.2-Remaining)/.63,0.,1.) : 0.;
        ReflowHead->SetRelativeLocation(FVector(0.,0.,-.68+Lift*Lift*6.));
    }
    const bool Squeezing=GuidedTool && PrepStage==2;
    const double Stroke=Squeezing ? .20+.60*ToolCharge : Motion ? FMath::Clamp((Now-PasteAt)/.88,0.,1.) : 1.;
    const bool Dispensing=Squeezing || (PrepStage==3 && Stroke<1.);
    if (PasteTool && PasteTool->IsVisible()!=Dispensing) PasteTool->SetVisibility(Dispensing,true);
    if (Dispensing && PasteTool)
    {
        const double Lift=FMath::Clamp((FMath::Abs(Stroke-.5)-.30)*5.,0.,1.);
        PasteTool->SetRelativeLocationAndRotation(FVector(0.,0.,-1.34+Lift*Lift*4.),FRotator(0.,0.,-47.));
    }
    if (ThermalPaste && (PrepStage==3 || Squeezing))
    {
        const double Width=FMath::Clamp((Stroke-.19)/.65,.012,1.);
        const FVector Size(Width,Width,1.);
        if (ThermalPaste->GetRelativeScale3D()!=Size) ThermalPaste->SetRelativeScale3D(Size);
    }
    for (int I=0; I<HeatPads.Num(); ++I)
    {
        const int Index=Sim.GetOrder().Lab.Selection();
        const bool Individual=Sim.Equipment().Mask!=Vectra::EquipmentLegacy;
        const bool Show = I<Chips && (PrepStage>=2 || (PrepStage==1 && PlacedPads[Index].Has(I)));
        if (HeatPads[I]->IsVisible()!=Show) HeatPads[I]->SetVisibility(Show);
        if (Show)
        {
            const double T=Individual ? (Motion && I==PlacedPads[Index].Last() ? FMath::Clamp(1.-(Now-PadAt)/.19,0.,1.) : 0.) :
                Motion ? FMath::Clamp(1.-(Now-PadAt-I*.048)/.37,0.,1.) : 0.;
            const FVector Offset(0.,0.,3.6*T*T);
            if (HeatPads[I]->GetRelativeLocation()!=Offset) HeatPads[I]->SetRelativeLocation(Offset);
        }
    }
    if (ThermalPaste && ThermalPaste->IsVisible()!=(PrepStage==3 || Squeezing))
        ThermalPaste->SetVisibility(PrepStage==3 || Squeezing);
    Seat(Cooler, Stage>=3, (Stage==2 && PrepStage==3) || (Mat && Stage<2), Stage==3, FVector::ZeroVector, 4.5);
    const double Separation = bAnimate ? Gap : 0.;
    Seat(Shroud, Stage==4, Stage==3 || (Mat && Stage<3), Stage==4, FVector(0,0,1.7+Separation*5.2), 4.5*(1.-Separation));
}

void AVectraLab::UpdateFans()
{
    float RPM=0.f;
    if (!bTitle && Mode->Simulation.IsRunning())
    {
        const auto& Sim=Mode->Simulation;
        RPM=Vectra::ReadBenchmarkTuned(Sim.GetOrder().Lab.Board(),Sim.Progress(),ActiveTuning).Reading.FanRPM;
        // Slow the apparent rotation to avoid reversing the eleven-blade
        // pattern on camera, while still following the measured speed.
        const float Degrees=FMath::Min(14.f,RPM*.24f*GetWorld()->GetDeltaSeconds());
        FanAngle=FMath::Fmod(FanAngle+Degrees,360.f);
        for (auto& Fan : Fans) { Fan->SetRelativeRotation(FRotator(0, FanAngle, 0)); }
    }
    if ((!bAutomated || bRouteAudio) && (RPM>0.f || BenchVoice))
    {
        UAudioComponent* Voice=BenchVoice.Get();
        FVector Source=Pivot->GetComponentLocation();
        if(Home.Decorating() && Office)
        {
            const FVector Base=Home.bFreeBay ? Home.SavedBay :
                Home.bBayInset ? FVector(-30.,445.,0.) : FVector(0.,460.,0.);
            Source=Office->GetActorLocation()+FVector(Base.X,Base.Y,83.23)+
                FRotator(0.,Base.Z,0.).RotateVector(Home.ToolDelta(Home.Seats,Vectra::EquipMat));
        }
        Vectra::UpdateBenchFan(GetWorld(),Voice,Source,
            bMuted || bSettings ? 0.f : RPM);
        BenchVoice=Voice;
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
            Pad.Housing(MemoryPad(I)+FVector(0.,0.,.590),
                I<4 ? FVector(1.65,2.09,.35) : FVector(2.09,1.65,.35),.08);
            HeatPads.Add(Hardware.Finish(Board,Pad,{.14f,.46f,.56f},.86f,.01f));
        }
        VectraHardware::FMetalwork Compound;
        Compound.Housing({0.,0.,.509},{3.50,3.50,.034},.12);
        ThermalPaste=Hardware.Finish(Board,Compound,{.45f,.48f,.5f},.69f,.11f);
    }
    Hardware.Radiator(Cooler);
    Hardware.Casing(Shroud);
    UpdateBrandStripe();
    for (double Center : {-8.15, 8.15})
    {
        auto* Fan = MakeLayer(Shroud->GetOwner(), Shroud);
        Fan->SetRelativeLocation(FVector(0,Center,0));
        Fans.Add(Fan);
        Hardware.Impeller(Fan);
    }
    if (Pivot->GetOwner()!=ReferenceRig)
    {
        BenchDriver=MakeLayer(Pivot->GetOwner(),Pivot);
        Hardware.Driver(BenchDriver);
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
        auto* Barrel=Batch(PasteTool,RoundMesh,{.63f,.66f,.63f});
        auto* Collar=Batch(PasteTool,RoundMesh,Ink);
        auto* Print=Batch(PasteTool,RoundMesh,{.37f,.74f,.12f});
        Part(Barrel,{0,0,.53},{.18,.18,1.06});
        Part(Collar,{0,0,1.25},{.57,.57,.46});
        Part(Barrel,{0,0,3.69},{1.29,1.29,4.54});
        Part(Collar,{0,0,3.62},{1.32,1.32,2.8});
        Part(Print,{0,0,2.35},{1.35,1.35,.24});
        Part(Barrel,{0,0,5.96},{2.22,2.22,.24});
        Part(Collar,{0,0,7.24},{.77,.77,2.55});
        Part(Collar,{0,0,8.65},{1.82,1.82,.28});
        PasteTool->SetVisibility(false,true);
    }
}
