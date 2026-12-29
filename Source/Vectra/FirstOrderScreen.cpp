#include "VectraLab.h"
#include "EmployeeDuty54.h"
#include "BenchHeatAudio.h"
#include "BenchFeel39.h"
#include "StreetClock48.h"
#include "AfterHoursPhoto.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "CustomerPrint39.inl"
#include "YardWeather.h"
#include "Components/TextRenderComponent.h"
#include "Components/WidgetComponent.h"
#include "PlantPlacement.h"
#include "LocalNews.h"
#include "LoftLighting.h"
#include "VisualResearch.h"
#include "Components/MeshComponent.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#if !UE_BUILD_SHIPPING
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "Modules/ModuleManager.h"
#include "VisualLogger/VisualLogger.h"
#endif
#include "HAL/IConsoleManager.h"
#include "Misc/Parse.h"
#include "WorldClock.h"
#include "WorkshopInteraction.h"
#include "WorkshopMovement.h"
#include "Worktop.h"
#include "WorkshopAudio.h"
#include "KitchenAudio.h"
#include "StudioRecordings.h"
#include "Cast54.h"
#include "LateShift47.h"
#include "JulesConversation.h"
#include "BenchFanAudio.h"
#include "WorkshopRadioAudio.h"
#include "WorkshopRadioProp.h"
#include "WorkshopBrief.h"
#include "WorkshopPalette.h"
#include "StudioUI.h"
#include "FounderPortrait.h"
#include "MakerGlyphs.h"
#include "StudioCues.h"
#include "WorkshopType.h"
#include "WorkshopShapes.h"
#include "BenchmarkTelemetry.h"
#include "WorkshopPawn.h"
#include "WorkshopRooms.h"
#include "WorkshopMonitor.h"
#include "Apartment.h"
#include "WorkshopOverlay.h"
#include "DesktopArt.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "Engine/Font.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "Widgets/SViewport.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "Fonts/FontMeasure.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"
#include "TimerManager.h"
#include "Misc/ConfigCacheIni.h"
#include "Camera/PlayerCameraManager.h"
#include "Misc/DateTime.h"
#include "GaragePlan44.h"
#include "Valuation45.h"
#include "BenchFanAudio.h"
#include "GarageShell44.inl"
#include "GarageFittings44.inl"

namespace
{
    FString Digits(int32 N)
    {
        if (N < 0) { return TEXT("-") + Digits(-N); }
        return N < 1000 ? FString::FromInt(N) : Digits(N / 1000) + FString::Printf(TEXT(",%03d"), N % 1000);
    }
    FString Money(int32 N) { return TEXT("$") + Digits(N); }
    FString GB(int32 N) { return FString::Printf(TEXT("%d GB"), N); }
    FString Signed(int32 N) { return (N > 0 ? FString(TEXT("+")) : FString()) + Digits(N); }
    // Positions use the same constrained view as the pointer. Keep the
    // PCB's rotation envelope clear of all loose parts on the right.
    FVector2D MatSlot(int Stage,int Package)
    {
        switch(Stage)
        {
        case 0: return {1197.,322.};
        case 1: return {1330.+95.*(Package%2),322.+82.*(Package/2)};
        case 2: return {1320.,507.};
        default: return {1320.,660.};
        }
    }
    bool InPartBay(const Vectra::FCompanySimulation& Company, FVector2D P)
    {
        if (!Company.Starter()) return P.X>=1160. && P.X<1530. && P.Y>=300. && P.Y<510.;
        const int Stage=Company.Fitted();
        const FVector2D Delta=P-MatSlot(Stage,Company.ChipsFitted());
        const double Radius=Stage==1 ? 40. : 68.;
        return FMath::Abs(Delta.X)<(Stage>1 ? 192. : Radius) && FMath::Abs(Delta.Y)<Radius;
    }
    // Unzoomed mat projection in the same 1600 x 900 space as the pointer.
    // The mesh tab and the larger accessible callout both start the peel.
    FVector2D FilmTab40(bool Loose)
    {
        return Loose ? FVector2D(1351.,487.) : FVector2D(1375.,385.);
    }
    bool OnFilmTab37(const Vectra::FCompanySimulation& Company,FVector2D Point)
    {
        if(Company.Fitted()!=2) return false;
        const bool Loose=Company.Starter();
        const auto Center=Loose ? MatSlot(2,0) : FVector2D(1345.,405.);
        const auto D=Point-Center;
        if((Point-FilmTab40(Loose)).SizeSquared()<=16.*16.) return true;
        const double LeftEdge=Loose ? 50. : 38.;
        return D.X>=LeftEdge && D.X<LeftEdge+76. && D.Y>=-61. && D.Y<-25.;
    }
    using FTerms = Vectra::FFirstOrder;
    constexpr auto Switch=Vectra::MachineSwitch;
    constexpr auto Payout=Vectra::UiSale;
    constexpr auto BookedCue=Vectra::UiBooked;
}

// Include the release position even when a whole gesture fits between HUD draws.
class FVectraDrag final : public IInputProcessor
{
    TWeakObjectPtr<AVectraLab> Owner;
    bool Track(const FPointerEvent& Event, bool Down, bool Up)
    {
        auto* H = Owner.Get();
        if (!H || !H->Walker || H->bWaitPrimary54 || H->View != AVectraLab::EView::Lab || H->bSettings || H->bBenchGuide || H->DriverStart>=0. || H->bPartLatched || H->bToolHeld || H->Gesture40.Peeling || H->bDriverPicked ||
            H->GetWorld()->GetTimeSeconds() < H->StationReadyAt) return false;
#if !UE_BUILD_SHIPPING
        if (H->bTestPointer) return false;
#endif
        if ((Down || Up) && Event.GetEffectingButton()!=H->Walker->Bindings.Pointer(EKeys::LeftMouseButton)) return false;
        if (!Down && !H->bDragging && !H->bHoldingPart) return false;
        if (!Down && !Up && !Event.IsMouseButtonDown(H->Walker->Bindings.Pointer(EKeys::LeftMouseButton)))
        {
            if (!H->bDropPart) H->bHoldingPart=false;
            H->bDragging=false;
            return false;
        }
        auto* Client = H->GetWorld()->GetGameViewport();
        if (!Client) return false;
        auto Widget = Client->GetGameViewportWidget();
        if (!Widget) return false;
        const auto& Geometry = Widget->GetCachedGeometry();
        const FVector2D Size = Geometry.GetLocalSize();
        const double Scale = FMath::Min(Size.X/1600., Size.Y/900.);
        if (Scale<=0.) return false;
        const FVector2D Local = Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition());
        const FVector2D P = (Local-Size*0.5)/Scale + FVector2D(800,450);
        if (Down && H->Mode && H->BenchZoomAlpha<.025f && !H->NeedsStencil() && InPartBay(H->Mode->Simulation,P) && !H->Mode->Simulation.Assembled() && !H->PreparingBoard() && !H->CoolerFilmBlocksDrag() &&
            !(OnFilmTab37(H->Mode->Simulation,P) && !H->AssemblyDefects[H->Mode->Simulation.GetOrder().Lab.Selection()].bCoolerFilmRemoved))
        {
            H->bHoldingPart=true;
            H->bDragging=H->bDropPart=false;
        }
        if (H->bHoldingPart)
        {
            H->PartPointer=P;
            if (Up) H->bDropPart=true;
            return false;
        }
        if (Down && (P.X<0 || P.X>=1070 || P.Y<110 || P.Y>=760 || H->ShouldBlockOrbitDrag(P))) return false;
        if (Down) { H->PreviousX=float(P.X); H->PreviousY=float(P.Y); }
        else H->DragBoard(float(P.X), float(P.Y));
        H->bDragging=!Up;
        return false;
    }
public:
    explicit FVectraDrag(AVectraLab* HUD) : Owner(HUD) {}
    void Tick(float,FSlateApplication&,TSharedRef<ICursor>) override {}
    bool HandleMouseButtonDownEvent(FSlateApplication&,const FPointerEvent& E) override { return Track(E,true,false); }
    bool HandleMouseButtonDoubleClickEvent(FSlateApplication&,const FPointerEvent& E) override { return Track(E,true,false); }
    bool HandleMouseMoveEvent(FSlateApplication&,const FPointerEvent& E) override { return Track(E,false,false); }
    bool HandleMouseButtonUpEvent(FSlateApplication&,const FPointerEvent& E) override { return Track(E,false,true); }
};

void AVectraLab::DragBoard(float X, float Y)
{
    Turn=FMath::UnwindDegrees(Turn+(X-PreviousX)*.35f);
    Tilt=FMath::Clamp(Tilt+(PreviousY-Y)*.19f,-30.f,24.f);
    PreviousX=X;
    PreviousY=Y;
}

void AVectraLab::EndPlay(const EEndPlayReason::Type Reason)
{
    ResolveWrite54(true);
    Sites54.Reset();
    Hush54();
    JulesBehavior.Reset();
    CompanyVisit.Reset();
    CoopBot.Reset();
    if (ActiveSlot>=0 && IsValid(Mode)) SaveProgress(true);
    if (Drag && FSlateApplication::IsInitialized()) FSlateApplication::Get().UnregisterInputPreProcessor(Drag);
    Drag.Reset();
    if (RadioChannel) Vectra::StopRadio(RadioChannel);
    RadioChannel=nullptr;
    if (IsValid(BenchVoice.Get())) BenchVoice->Stop();
    BenchVoice=nullptr;
    if(IsValid(FloorMotor45.Get())) FloorMotor45->Stop();
    FloorMotor45=nullptr;
    ResetReturn45();
    Home.Contacts.Pause(false,true);
    Environment.Stop();
    if (bSettings) SavePreferences();
    Graphics.StopReflex();
    if(!bAutomated) UE_LOG(LogTemp,Display,TEXT("VECTRA_PLAY_ENDED reason=%d"),int32(Reason));
    Block48.Reset();
    QuickOpen49=QuickJobs49=false; PendingQuick49=QuickAction49=EQuick49::None;
    SpinProp.Reset();
    RelayInput54.Reset();
    Super::EndPlay(Reason);
}

void AVectraLab::RefreshVisualStage()
{
    if (!Office || !Mode || !Surface) return;
    const int Stage=Graphics.bEvolution && !bTitle ? Vectra::VisualTier(Mode->Simulation) : 3;
    if (Stage==LastVisualStage) return;
    LastVisualStage=Stage;
    // Change finish fidelity on the physical installation only. Rendering
    // options, camera comfort, performance budgets and company data stay intact.
    TSet<UMaterialInstanceDynamic*> Changed;
    int32 MeshCount=0;
    // The two card rigs, shipping props and radio are independent actors.
    // CompanyVisit this world only, on transitions. Some sections receive an override
    // before their geometry exists. A fan or monitor can have several slots.
    for (TActorIterator<AActor> Actor(GetWorld()); Actor; ++Actor)
    {
        TInlineComponentArray<UMeshComponent*> Components(*Actor);
        MeshCount+=Components.Num();
        for (auto* Part:Components)
        {
            const int32 SlotCount=FMath::Max(Part->GetNumMaterials(),Part->GetNumOverrideMaterials());
            for (int32 Index=0;Index<SlotCount;++Index)
            {
                auto* Finish=Cast<UMaterialInstanceDynamic>(Part->GetMaterial(Index));
                if (!Finish || Changed.Contains(Finish) || Finish->GetMaterial()!=Surface->GetMaterial()) continue;
                Finish->SetScalarParameterValue(TEXT("DetailTier"),Stage>0 ? 1.f : 0.f);
                Changed.Add(Finish);
            }
        }
    }
    YardLife.SetFidelity(Stage,Graphics.Atmosphere,Graphics.Shadows);
    if (!bAutomated)
    {
        if (auto* ScaleCVar=IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage")))
        {
            const int32 TargetPct=Graphics.bEvolution && !bTitle ?
                (Stage==0 ? 50 : Stage==1 ? 67 : Stage==2 ? 83 : Graphics.Percent()) : Graphics.Percent();
            ScaleCVar->Set(float(TargetPct),ECVF_SetByGameSetting);
        }
    }
    UE_LOG(LogTemp,Display,TEXT("ENVY_SURFACES evolution=%d tier=%d finishes=%d meshes=%d"),int32(Graphics.bEvolution),Stage,Changed.Num(),MeshCount);
}

void AVectraLab::ApplyGraphics()
{
    Graphics.Configure(!bAutomated || FParse::Param(FCommandLine::Get(),TEXT("VectraGraphicsTest")));
    if (Office)
    {
        auto* Post=Office->FindComponentByClass<UPostProcessComponent>();
        VectraLoft::ApplyLightingBudget(Post,Graphics);
        Graphics.ApplyView(Walker,Post);
        LastVisualStage=-1;
        RefreshVisualStage();
    }
    if (!bAutomated) SavePreferences();
}

void AVectraLab::SavePreferences()
{
    if (bAutomated || !GConfig) return;
    GConfig->SetBool(TEXT("Workshop"), TEXT("Mute"), bMuted, GGameUserSettingsIni);
    GConfig->SetBool(TEXT("Workshop"), TEXT("RoomTone"), bRoomTone46, GGameUserSettingsIni);
    GConfig->SetBool(TEXT("Workshop"), TEXT("ReduceMotion"), bReducedMotion, GGameUserSettingsIni);
    GConfig->SetFloat(TEXT("Workshop"), TEXT("LookSpeed"), LookSpeed, GGameUserSettingsIni);
    GConfig->SetInt(TEXT("Workshop"),TEXT("Station"),RadioStation,GGameUserSettingsIni);
    GConfig->SetInt(TEXT("Workshop"),TEXT("MusicLevel"),MusicLevel,GGameUserSettingsIni);
    GConfig->SetInt(TEXT("Workshop"),TEXT("RadioVolume"),RadioVolume,GGameUserSettingsIni);
    Graphics.Write(GGameUserSettingsIni);
    GConfig->Flush(false,GGameUserSettingsIni);
}

void AVectraLab::TuneRadio(int32 Station)
{
    RadioStation=(Station+5)%5;
    if (RadioRig) Vectra::SetRadioIndicator(RadioRig,RadioStation);
    MixRadio();
    if (bSettings || bTitle) Cue(Vectra::UiConfirm);
    else if (!bMuted && RadioRig) Vectra::PlayFixture(GetWorld(),TEXT("Switch"),Vectra::RadioLocation(RadioRig->GetActorTransform()),.24f);
    if (!bSettings) SavePreferences();
}

void AVectraLab::MixRadio()
{
    if ((bAutomated && !bRouteAudio) || !Office || !PlayerOwner || !PlayerOwner->PlayerCameraManager) return;
    const float Level=(bMuted ? 0.f : Vectra::MediaGain54(GetWorld())*MusicLevel*.1f*(bTitle ? 1.f : RadioVolume*.1f))*
        (bTitle ? 1.f : Vectra::NoticeDuck(GetWorld(),true));
    const int32 TV=bTitle ? 0 : Home.TVChannel();
    const float TVLevel=(TV>=1 && TV<=3) ? Vectra::MediaGain54(GetWorld())*Vectra::NoticeDuck(GetWorld(),true) : 0.f;
    FListenerEvents47 Events;
    Events.Dialogue54=bDialogue54;
    if(Phone3D.CallPlaying)
    {
        Events.CallAge=GetWorld()->GetTimeSeconds()-Phone3D.CallStarted;
        if(!bPhoneOpen || PhoneTab!=1 || !Phone3D.Calls || bTitle || bSettings || bMuted ||
            !IsValid(Mode.Get()) || Mode->bCompanyPaused || UGameplayStatics::IsGamePaused(GetWorld()) ||
            Events.CallAge<0. || Events.CallAge>=Phone3D.CallLength)
            Phone3D.CallPlaying=0;
        else
        {
            Events.Call=Phone3D.CallPlaying;
            Events.CallLevel=Vectra::DialogueGain54(GetWorld());
        }
    }
    const bool RoomOff=bAtGarage44 || (!bTitle && !(MoveInBits&2));
    if (bMuted || (!Events.Call && (RoomOff || (!RadioStation && TVLevel<=0.f))))
    {
        if (IsValid(RadioChannel.Get())) RadioChannel->Stop();
        return;
    }
    if (!IsValid(RadioChannel.Get()) || RadioChannel->GetPlayState()==EAudioComponentPlayState::Stopped)
    {
        if ((!Events.Call && Level<=0.f && TVLevel<=0.f) || !IsValid(Mode.Get()) || (!bTitle && Mode->bCompanyPaused) ||
            !IsValid(GetWorld()) || UGameplayStatics::IsGamePaused(GetWorld())) return;
        RadioChannel=Vectra::StartRadio(GetWorld(),RadioStation);
        if (!IsValid(RadioChannel.Get())) return;
    }
    if (bTitle) { Vectra::UpdateRadio(RadioChannel,RadioStation==4 ? 1 : RadioStation,Level,true); return; }
    const FTransform Room=Office->GetActorTransform();
    const FVector Ear=Room.InverseTransformPosition(PlayerOwner->PlayerCameraManager->GetCameraLocation());
    const FRotator Facing=Room.InverseTransformRotation(PlayerOwner->PlayerCameraManager->GetCameraRotation().Quaternion()).Rotator();
    const double Seconds=Mode->Simulation.ElapsedSeconds();
    const bool Listening=!Mode->bCompanyPaused && !UGameplayStatics::IsGamePaused(GetWorld());
    const int32 Report=Listening && (RadioStation==4 || TV==1) ? Home.NewsVoice(Vectra::WorldTime(Seconds)) : 0;
    double ShotAge=0.;
    const int32 Feature=Listening && TV==3 ? Home.FeatureVoice(ShotAge) : 0;
    if(Listening && !RoomOff && RadioStation>=1 && RadioStation<=3 && Level>0.f)
    {
        const auto& Company=Mode->Simulation;
        const double Approved=Company.LatestApproval().ApprovedAt;
        Events.RecentSale=Approved>=0. && Seconds>=Approved && Seconds-Approved<180.;
        if(RadioStation==2)
        {
            const double Air=Vectra::LateShift47::FirstAir(Company.JulesApprovedAt47(),Vectra::StartMinute,Vectra::SecondsPerMinute);
            Events.JulesAge=Vectra::LateShift47::LiveAge(Seconds,Air,Vectra::SecondsPerMinute);
        }
    }
    Vectra::UpdateRoomRadio(RadioChannel,RoomOff ? 0 : RadioStation,RoomOff ? 0.f : Level,Ear,Facing,DoorOpen,
        Seconds,Home.ConsoleDelta(Home.Seats),Report,!RoomOff && Listening && TVLevel>0.f ? TV : 0,
        TVLevel>0.f ? Home.TVLocation() : FVector::ZeroVector,TVLevel,Feature,ShotAge,Events);
}

void AVectraLab::PauseInteractions(bool Paused,bool Muted)
{
    // A release while the settings menu owns input cannot count as a throw.
    if(Paused) Entertainment.Console.CancelCharge();
    Kitchen.SetPaused(Paused,Muted);
    Environment.SetPrinterPaused(Paused,Muted);
    Home.Contacts.Pause(Paused,Muted);
}

void AVectraLab::ToggleSettings()
{
    bSettings=!bSettings;
    bZoomLatched54=false;
    bWaitPrimary54=bWaitSecondary54=true;
    if(bSettings) Hush54();
    Walker->Bindings.Cancel();
    Walker->Bindings.Notice.Reset();
    Walker->Bindings.bReference=false;
    Walker->Bindings.Selected=Walker->Bindings.Page=0;
    if(!bTitle)
    {
        PauseInteractions(bSettings,bMuted);
        const double Now=GetWorld()->GetTimeSeconds();
        if(bSettings) { SettingsStart=Now; RelayPanel39.Drag=-1; }
        else if(SettingsStart>=0.)
        {
            const double Wait=FMath::Max(0.,Now-SettingsStart);
            if(RelayPanel39.Running) RelayPanel39.Start+=Wait;
            if(RelayPanel39.Playing) RelayPanel39.Playback+=Wait;
            for(double* Start : {&DriverStart,&FitAt,&PasteAt,&PadAt,&ConnectAt,&UnplugAt37,&Cooling37,&UnpackAt})
                if(*Start>=0.) *Start+=Wait;
            SettingsStart=-1.;
        }
    }
    Mode->bCompanyPaused=bTitle || bSettings;
    Confirmation=EPrompt::None;
    if (bSettings && ActiveSlot>=0 && !Home.Decorating()) SaveProgress(true);
    bSpeedDrag=bSettingsKeys=bSettingsGraphics=bMusicDrag=bRepeatUnpack=false;
    GraphicsRow=0;
    bSettingsAudio=false;
    AudioRow=0;
    AudioDrag=INDEX_NONE;
    GraphicsKeyPointer=FVector2D(-1.,-1.);
    bHoldingPart=bDropPart=bPartLatched=bDragging=bToolHeld=false;
    ToolCharge=0.f; Gesture40={}; Service41={};
    if (!bSettings)
    {
        if (AudioPreview.IsValid()) AudioPreview->Stop();
        AudioPreview.Reset();
        Walker->MouseSpeed=LookSpeed;
        SavePreferences();
    }
    const bool WalkActive = !bEntry36 && !bTitle && View==EView::Walk && !bSettings && !Home.Decorating() && !Entertainment.Console.IsOpen();
    Walker->SetWalking(WalkActive && !bOnSofa);
    PlayerOwner->bShowMouseCursor = !WalkActive;
    if (WalkActive)
    {
        PlayerOwner->SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
    }
    else
    {
        FInputModeGameAndUI Input;
        Input.SetHideCursorDuringCapture(false);
        Input.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        PlayerOwner->SetInputMode(Input);
    }
    AllowClickAt=FMath::Max(AllowClickAt,double(GetWorld()->GetTimeSeconds())+.14);
}

void AVectraLab::OfficeCamera()
{
    // The 60 x 33.75 cm glass projects exactly to x=80..1520, y=45..855.
    constexpr double Distance=62.;
    const FTransform Pose=Home.DeskPose()*Office->GetActorTransform();
    ViewCamera->SetActorLocationAndRotation(Pose.TransformPosition({20.-Distance,-14,111}),Pose.GetRotation());
    ViewCamera->GetCameraComponent()->SetFieldOfView(float(2.*FMath::RadiansToDegrees(FMath::Atan(30./(.90*Distance)))));
}

void AVectraLab::SetView(EView Next)
{
    if (!Walker || !PlayerOwner) return;
    bZoomLatched54=false;
    bWaitPrimary54=bWaitSecondary54=true;
    bOnSofa=false;
    Entertainment.Console.Close();
    if(Next!=EView::Test) RelayPanel39={};
    bAlbum39=false;
    const EView Old=View;
    CompanyPage42=INDEX_NONE; bServiceDesk41=false; bSpinApp=bWorkshopApp=bBrandView=false; VenturePage=-1;
    SpinQuote=0;
    bPairView=true;
    PairChoice=INDEX_NONE;
    const bool EnterWalk=Next==EView::Walk;
    const bool WasWalking=Old==EView::Walk;
    const bool FocusTest=!EnterWalk && !WasWalking && (Next==EView::Test || Old==EView::Test);
    const float Delay=(bReducedMotion || Next==Old) ? 0.f :
        EnterWalk ? .38f : WasWalking ? .62f : FocusTest ? .52f : 0.f;
    const double Now=GetWorld()->GetTimeSeconds();
    bHoldingPart=bDropPart=bPartLatched=bDragging=bToolHeld=false;
    ToolCharge=0.f; Gesture40={}; Service41={};
    Walker->SetWalking(EnterWalk);
    PlayerOwner->bShowMouseCursor = !EnterWalk;
    if (FocusTest && Delay>0.f && TransferCamera)
    {
        // Preserve the outgoing camera while reusing the station lens for the destination.
        TransferCamera->SetActorTransform(ViewCamera->GetActorTransform());
        TransferCamera->GetCameraComponent()->SetFieldOfView(ViewCamera->GetCameraComponent()->FieldOfView);
        PlayerOwner->SetViewTarget(TransferCamera);
    }
    if (EnterWalk)
    {
        LastWalkPosition=Walker->EyeLocation();
        StepDistance=0.;
        ShowResultUntil=Mode->Simulation.HasResult() ? Now+9. : 0.;
        PlayerOwner->SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
    }
    else if (WasWalking)
    {
        FInputModeGameAndUI Input;
        Input.SetHideCursorDuringCapture(false);
        Input.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        PlayerOwner->SetInputMode(Input);
    }
    if (Next!=EView::Test) { bTestLog=false; TuneFocus37=INDEX_NONE; }
    if (Next!=EView::Lab) { bDriverPicked=false; bBenchGuide=false; PadAt=PasteAt=-10.; }
    if (Next!=EView::Lab && BenchDriver)
    {
        DriverStart=-1.;
        BenchDriver->SetVisibility(false,true);
        Vectra::SetDriverAtRest(Office,Mode->Simulation.Equipment().Has(Vectra::EquipDriver));
    }
    View=Next;
    StationReadyAt=Now+Delay;
    bRepeatUnpack=false;
    AllowClickAt=StationReadyAt;
    if (Next==EView::Desk)
    {
        // Live players keep their open desktop app/tab seamlessly when stepping away and back.
        if (!bDeskVisited) bAllApps50=false;
        if (bAutomated || !bDeskVisited)
        {
            Entertainment.Site=0;
            bWorkshopApp=false;
            bDesktop=true;
            bCalendar=false;
            bMarketTab=bSupplierTab=bOrdersTab=bMailOpen=false;
        }
        bDeskVisited=true;
    }
    if (Next==EView::Test)
    {
        auto& PP=ViewCamera->GetCameraComponent()->PostProcessSettings;
        PP.bOverride_DepthOfFieldFocalDistance=false;
        PP.bOverride_DepthOfFieldFstop=false;
        // 43.2 cm glass / 90% of the horizontal field. Same frame as the office.
        constexpr double Distance=51.;
        ViewCamera->SetActorLocationAndRotation(Office->GetActorLocation()+Home.ComputerPoint({17.5-Distance,391,109}),FRotator(0.,Home.BayYaw(),0.));
        ViewCamera->GetCameraComponent()->SetFieldOfView(float(2.*FMath::RadiansToDegrees(FMath::Atan(24./Distance))));
        Pivot->SetWorldLocationAndRotation(LabCenter-FVector(0,0,10.77),Home.BayTurn());
        Pivot->SetWorldScale3D(FVector::OneVector);
        Board->SetRelativeLocation(FVector(0.,0.,-1.9));
        Shroud->SetRelativeLocation(FVector(0.,0.,1.7));
        FitAt=-10.;
        RefreshParts(false);
    }
    else if (Next==EView::Lab)
    {
        const FRotator Aim(-60.,Home.BayYaw(),0.);
        const FVector Eye=LabCenter+Aim.RotateVector(FVector(-87.5,9.722,-1.65));
        BenchZoomAlpha=0.f;
        BenchZoomPan=FVector2D::ZeroVector;
        ViewCamera->SetActorLocationAndRotation(Eye,Aim);
        ViewCamera->GetCameraComponent()->SetFieldOfView(44.0f);
        auto& PP=ViewCamera->GetCameraComponent()->PostProcessSettings;
        PP.bOverride_DepthOfFieldFocalDistance=true;
        PP.DepthOfFieldFocalDistance=88.f;
        PP.bOverride_DepthOfFieldFstop=true;
        PP.DepthOfFieldFstop=4.2f;
        Pivot->SetWorldLocation(LabCenter);
        UpdateCard();
    }
    else
    {
        FitAt=-10.;
        auto& PP=ViewCamera->GetCameraComponent()->PostProcessSettings;
        PP.bOverride_DepthOfFieldFocalDistance=false;
        PP.bOverride_DepthOfFieldFstop=false;
        if (!EnterWalk && bAtGarage44)
        {
            ViewCamera->SetActorLocationAndRotation(Walker->EyeLocation(),PlayerOwner->GetControlRotation());
            ViewCamera->GetCameraComponent()->SetFieldOfView(58.f);
        }
        else if (!EnterWalk) OfficeCamera();
        Pivot->SetWorldLocationAndRotation(LabCenter-FVector(0,0,10.77), Home.BayTurn());
        Pivot->SetWorldScale3D(FVector::OneVector);
        Shroud->SetRelativeLocation(FVector(0,0,1.7));
        Board->SetRelativeLocation(FVector(0,0,-1.9));
        RefreshParts(false);
    }
    AActor* Destination=EnterWalk ? static_cast<AActor*>(Walker.Get()) : static_cast<AActor*>(ViewCamera.Get());
    if (Delay>0.f) PlayerOwner->SetViewTargetWithBlend(Destination,Delay,VTBlend_EaseInOut,2.5f,true);
    else PlayerOwner->SetViewTarget(Destination);
    SyncWorkshop();
    if (Old == EView::Desk || Next == EView::Desk)
    {
        bMonitorPaintedOnce = false;
        NextMonitorPaintAt = 0.;
        RefreshMonitorScreen(true);
    }
}

FVector AVectraLab::ScrewPosition(int32 Index)
{
    // Opposite pairs on the four captive shroud screws.
    const double X=Index%2 ? 5.43 : -5.43;
    return FVector(X,(Index==1 || Index==2) ? 14.35 : -14.35,2.24);
}

bool AVectraLab::IsSecured() const
{
    return ScrewCount[Mode->Simulation.GetOrder().Lab.Selection()]==4;
}

void AVectraLab::TurnDriver(bool All,bool Reverse)
{
    const auto& Sim=Mode->Simulation;
    if (View!=EView::Lab || !Sim.Assembled() || (!Reverse && IsSecured()) || DriverStart>=0. ||
        bRigConnected || bRiserSeated || bExploded || Gap>.03f || Sim.IsRunning()) return;
    TurnFirst=ScrewCount[Sim.GetOrder().Lab.Selection()];
    if (Reverse && !TurnFirst) return;
    if(Reverse && !GuestMat()) Mode->Simulation.BreakSeal();
    TurnLast=Reverse ? (All ? 0 : TurnFirst-1) : All ? 4 : TurnFirst+1;
    const FKey ZipKey=Walker ? Walker->Bindings.Bench(EKeys::F) : EKeys::F;
    DriverPer=(Sim.Equipment().Has(Vectra::EquipDriver) && PlayerOwner && PlayerOwner->IsInputKeyDown(ZipKey) && !Reverse)
        ? .095 : (FMath::Abs(TurnLast-TurnFirst)==1 ? .42 : .21);
    Vectra::SetDriverAtRest(Office,false);
    DriverStart=GetWorld()->GetTimeSeconds();
    if (!bMuted && !bReducedMotion)
        Vectra::PlayRatchet(GetWorld(),((ScrewOrder[Sim.GetOrder().Lab.Selection()]>>(2*(Reverse ? TurnFirst-1 : TurnFirst)))&3)+1,float(DriverPer),Reverse,&Home.Contacts);
    bDragging=false;
}

void AVectraLab::UpdateDriver()
{
    if (!BenchDriver || DriverStart<0.) return;
    const double Elapsed=GetWorld()->GetTimeSeconds()-DriverStart;
    const bool Reverse=TurnLast<TurnFirst;
    const double Per=DriverPer;
    const double Phase=bReducedMotion ? 4. : Elapsed/Per;
    const int32 Steps=FMath::FloorToInt(Phase);
    const int32 Done=Reverse ? FMath::Max(TurnLast,TurnFirst-Steps) : FMath::Min(TurnLast,TurnFirst+Steps);
    uint8& Count=ScrewCount[Mode->Simulation.GetOrder().Lab.Selection()];
    if (Done!=Count)
    {
        if(GuestMat())
        {
            const int32 Index=(ScrewOrder[Mode->Simulation.GetOrder().Lab.Selection()]>>(2*TurnFirst))&3;
            RequestMat(EMatOp::Screw,Index);
            DriverStart=-1.;
            BenchDriver->SetVisibility(false,true);
            if(!bMuted && bReducedMotion) Vectra::PlayRatchet(GetWorld(),Done,0.f,false,&Home.Contacts);
            return;
        }
        Count=uint8(Done);
        if (!bMuted && bReducedMotion) Vectra::PlayRatchet(GetWorld(),((ScrewOrder[Mode->Simulation.GetOrder().Lab.Selection()]>>(2*(Reverse ? Done : Done-1)))&3)+1,0.f,Reverse,&Home.Contacts);
        else if (!bMuted && Done!=TurnLast) Vectra::PlayRatchet(GetWorld(),((ScrewOrder[Mode->Simulation.GetOrder().Lab.Selection()]>>(2*(Reverse ? Done-1 : Done)))&3)+1,float(Per),Reverse,&Home.Contacts);
    }
    if (Done==TurnLast)
    {
        BenchDriver->SetVisibility(false,true);
        Vectra::SetDriverAtRest(Office,Mode->Simulation.Equipment().Has(Vectra::EquipDriver));
        if (IsSecured() || (Reverse && !Done)) bDriverPicked=false;
        else if (bDriverPicked) Vectra::SetDriverAtRest(Office,false);
        DriverStart=-1.;
        return;
    }
    double T=Phase-FMath::FloorToDouble(Phase);
    const int32 Screw=Reverse ? Done-1 : Done;
    const uint8 Order=ScrewOrder[Mode->Simulation.GetOrder().Lab.Selection()];
    const auto AtCorner=[this,Order](int32 Index){return ScrewPosition((Order>>(Index*2))&3);};
    FVector Point=AtCorner(Screw);
    if (T<.31 && Done!=TurnFirst)
    {
        const double Travel=T/.31;
        Point=FMath::Lerp(AtCorner(Reverse ? Screw+1 : Screw-1),Point,FMath::SmoothStep(0.,1.,Travel));
        Point.Z+=3.8*FMath::Sin(PI*Travel);
    }
    else if (T<.31) Point.Z+=(bDriverPicked ? .42 : 4.)*(1.-FMath::SmoothStep(0.,.31,T));
    const double Twist=FMath::SmoothStep(.31,.97,T);
    Point.Z+=.26*(Reverse ? Twist : 1.-Twist)-.055*FMath::SmoothStep(0.,.31,T);
    BenchDriver->SetRelativeLocationAndRotation(Point,FRotator(0.,(Reverse ? 450. : -450.)*Twist,0.));
    BenchDriver->SetVisibility(true,true);
}

bool AVectraLab::NeedsStencil() const
{
    const auto& Sim=Mode->Simulation;
    return Sim.Equipment().Mask!=Vectra::EquipmentLegacy && Sim.Fitted()==0 &&
        !bStenciled[Sim.GetOrder().Lab.Selection()];
}

bool AVectraLab::PreparingBoard() const
{
    const auto& Sim=Mode->Simulation;
    return Sim.Fitted()==2 && Prep[Sim.GetOrder().Lab.Selection()]<3;
}

float AVectraLab::PrintProgress() const
{
    if (bReducedMotion || PrintAt<0.) return 1.f;
    return FMath::Clamp(float((Mode->Simulation.ElapsedSeconds()-PrintAt)/Vectra::LabelFeedSeconds),0.f,1.f);
}

void AVectraLab::ConnectRig()
{
    if (View==EView::Lab && SeatRigLead()) AllowClickAt=GetWorld()->GetTimeSeconds()+.30;
}

bool AVectraLab::SeatRigLead()
{
    auto& Company=Mode->Simulation;
    if (!IsSecured() || !Company.Assembled() || Company.IsRunning() || bExploded || bRigConnected ||
        Company.Dispatch()!=Vectra::EDispatch::Bench) return false;
    UnplugAt37=-10.;
    ConnectAt=bReducedMotion ? -10. : GetWorld()->GetTimeSeconds();
    bRigConnected=(!Company.Starter() && Company.Equipment().Mask==Vectra::EquipmentLegacy) ||
        Company.GetOrder().Lab.Board().PowerWatts<=75 || bRiserSeated;
    bRiserSeated=!bRigConnected;
    Gap=0.f;
    UpdateCard();
    UpdateHarness();
    if (!bMuted) Vectra::PlayAssembly(GetWorld(),5,false,bReducedMotion ? 0.f : .24f,&LabCenter);
    return true;
}

void AVectraLab::StartTest()
{
    auto& Company=Mode->Simulation;
    if (!IsSecured() || View!=EView::Lab || !bRigConnected || bRiserSeated || bExploded || !Company.Assembled()) return;
    const int32 Design=Company.GetOrder().Lab.Selection();
    if (Design>=0 && Design<Vectra::BoardCount && bVrmScorched[Design])
    {
        ShowToast(TEXT("Power stage offline. Unplug and remove the cooler for service."), 3.6f);
        ViewTest();
        return;
    }
    // In interactive play, open Relay Pre-Test so the player sees and can adjust Tuning sliders
    // BEFORE pressing Space: Run benchmark. Keep automated playback tests starting immediately.
    if ((!bAutomated || FParse::Param(FCommandLine::Get(),TEXT("VectraCraftRoute"))) && !Company.IsRunning())
    {
        ViewTest();
        return;
    }
    if (!Company.IsRunning())
    {
        if (!Company.StartBenchmark(Company.Revision())) return;
        ResetBenchFailure();
        LastTestedTuning=ActiveTuning;
        bEvalPendingAfterRun=true; bCraftEvaluated=false;
        ArmRelay37();
        CoopBot.bBuiltWithBot=CoopBot.bActive;
        PlotIndex=0;
    }
    ViewTest();
}

void AVectraLab::ViewTest()
{
    const auto& Company=Mode->Simulation;
    if (View==EView::Lab && (Company.IsRunning() || Company.HasResult() || (Company.Assembled() && bRigConnected) || BenchFailState!=Vectra::EBenchFailReason::None))
    {
        bTestLog=false;
        SetView(EView::Test);
    }
}

bool AVectraLab::BuySpinLamp(int32 Price)
{
    if (!Mode || bSaveFailed || !bSpinApp || View!=EView::Desk) return false;
    auto& Sim=Mode->Simulation;
    if (!Sim.BuySecondSpin(Price,Sim.Revision())) return false;
    SpinDue=Sim.ElapsedSeconds()+Vectra::FCompanySimulation::DeliverySeconds;
    SpinPlace=SpinLit=0;
    bSpinPending=true;
    const bool Saved=SaveProgress(true);
    if (Saved) Cue(Vectra::UiConfirm);
    return Saved;
}

// Positions 2..27 span the clear section between the TV foot and receiver.
// Store the runner position, never a world coordinate that can go stale.
FTransform AVectraLab::SpinPose(uint8 Spot) const
{
    if (!Spot) return FTransform(FVector(-259.,-151.,.18));
    const auto Support=Home.ConsoleDelta(Home.Seating());
    const double X=-38.+FMath::Clamp(int32(Spot)-2,0,25)*1.20;
    return FTransform(FRotator(0.,-90.,0.),FVector(X,-194.,78.04),FVector(.74))*Support;
}

uint8 AVectraLab::SpinTarget(FVector Eye,FVector Direction) const
{
    const auto Support=Home.ConsoleDelta(Home.Seating());
    const FVector From=Support.InverseTransformPosition(Eye);
    const FVector Ray=Support.InverseTransformVectorNoScale(Direction);
    if (Eye.Y>218. || Eye.X>58. || Ray.Z>-.06 || From.Y<-209.) return 0;
    const double T=(78.-From.Z)/Ray.Z;
    const FVector Hit=From+T*Ray;
    if (T<=0. || T>238. || Hit.X< -45. || Hit.X> -4. || Hit.Y< -218. || Hit.Y> -181.) return 0;
    return uint8(2+FMath::Clamp(FMath::RoundToInt((Hit.X+38.)/1.20),0,25));
}

void AVectraLab::SyncWorkshop()
{
    using Vectra::EKit;
    const auto& Company = Mode->Simulation;
    // The preview moves the complete assembled group, leaving the saved
    // pose, player collision and physical state recoverable on cancel.
    const auto Shift=Home.BayOffset();
    if(Walker) Walker->DeskX=Home.DeskOffset().X;
    const Vectra::FWorkshopEquipment InstalledGear{Company.Equipment().Mask & ~WaitingEquipment.Mask};
    auto PlacedEquipment=InstalledGear;
    if(Home.Installing())
        PlacedEquipment.Mask|=1<<(Home.InstallingPrinter() ? int32(Vectra::EquipPrinter) : Home.InstallingTool());
    auto Layout=Home.Seating();
    if(ToolItem)
    {
        Layout.ToolX[ToolItem]=ToolOffset.X;
        Layout.ToolY[ToolItem]=ToolOffset.Y;
    }
    bool MovedItem=false;
    for(int32 I=1;I<=6;++I)
        MovedItem|=DisplayedWorktop.ToolX[I]!=Layout.ToolX[I] || DisplayedWorktop.ToolY[I]!=Layout.ToolY[I];
    // A preview has a mesh but does not create a second inventory item.
    // Reconcile collision even if the Apply frame keeps the same visual mask.
    Walker->bHasBench=InstalledGear.Has(Vectra::EquipBench);
    Home.bHasBench=PlacedEquipment.Has(Vectra::EquipBench);
    if (Office && Walker && (MovedItem || DisplayedEquipment!=PlacedEquipment.Mask || Walker->BenchShift!=Shift || Walker->BenchYaw!=Home.BayYaw()))
    {
        if(DisplayedEquipment!=PlacedEquipment.Mask) Vectra::SetWorkshopEquipment(Office,PlacedEquipment);
        DisplayedEquipment=PlacedEquipment.Mask;
        const FVector PreviousMat=Home.ToolDelta(DisplayedWorktop,Vectra::EquipMat);
        DisplayedWorktop=Layout;
        const FQuat Rotation=Home.BayTurn();
        const FVector Origin=Office->GetActorLocation();
        Vectra::SetWorkshopBay(Office,Home.BayInset(),PlacedEquipment,Home.BayPose(),&Layout);
        const FVector Mat=Home.ToolDelta(Layout,Vectra::EquipMat);
        if (PreviousMat!=Mat || Walker->BenchShift!=Shift || Walker->BenchYaw!=Home.BayYaw())
        {
            const FQuat Delta=Rotation*FRotator(0.,Walker->BenchYaw,0.).Quaternion().Inverse();
            const FVector Prior=LabCenter;
            Walker->BenchShift=Shift;
            Walker->BenchYaw=Home.BayYaw();
            LabCenter=Origin+Home.BayPoint(FVector(0.,460.,94.)+Mat);
            for (auto& Lamp : BayLights)
                if (Lamp) Lamp->SetActorLocationAndRotation(LabCenter+Delta.RotateVector(Lamp->GetActorLocation()-Prior)+
                    Rotation.RotateVector(PreviousMat-Mat),Rotation);
            if (Pivot) Pivot->SetWorldLocationAndRotation(LabCenter+Delta.RotateVector(Pivot->GetComponentLocation()-Prior),
                Delta*Pivot->GetComponentQuat());
            if (BenchKit) BenchKit->SetActorLocationAndRotation(Origin+Home.BayPoint(FVector(8.,493.,85.)+Mat),
                Rotation*FRotator(0.,90.,0.).Quaternion());
            if (Harness) Harness->SetActorLocationAndRotation(Origin+Home.BayPoint(FVector::ZeroVector),Rotation);
        }
        if (Shipping.Printer.IsValid()) Shipping.Printer->SetActorHiddenInGame(!PlacedEquipment.Has(Vectra::EquipPrinter));
    }
    // Resolve a finished cycle before autosave even when the player
    // walked away from the mat or opened a different station.
    if (!GuestMat() && ReflowDesign!=INDEX_NONE && Company.ElapsedSeconds()>=ReflowUntil)
    {
        auto& D=AssemblyDefects[ReflowDesign];
        for(int J=0;J<=Company.ChipsRequired();++J)
            if(ChipReflowTempC[ReflowDesign][J]<215.f || ChipReflowTempC[ReflowDesign][J]>250.f)
                ChipReflowTempC[ReflowDesign][J]=225.f;
        D.ColdMask=0; D.bColdSolderJoint=false; D.bBoardScorch=false;
        D.PeakReflowTempC=225.f;
        BenchRepairSlot[ReflowDesign]=0;
        Prep[ReflowDesign]=PlacedPads[ReflowDesign].Count()==Company.ChipsRequired() ? 2 : 1;
        ReflowDesign=INDEX_NONE;
        if (View==EView::Lab) Cue(Vectra::UiReady);
    }
    const EKit Kit = Company.Kit();
    using Vectra::EDispatch;
    const auto Dispatch=Company.Dispatch();
    // Keep audio on the committed furniture until Apply. A placement ghost
    // can cross the room boundary or be discarded before a sound finishes.
    Environment.UpdatePrinter(Office.Get(),Home.DeskTransform(Home.Seats,Home.Layout()),
        Dispatch==EDispatch::Printed && PreviousDispatch==EDispatch::Packed,
        Dispatch==EDispatch::LabelInHand && PreviousDispatch==EDispatch::Printed,bMuted || bTitle,
        FVector(Home.Seats.PrinterX,Home.Seats.PrinterY,83.));
    if (Dispatch!=PreviousDispatch)
        PrintAt=Dispatch==EDispatch::Printed && PreviousDispatch==EDispatch::Packed ? Company.ElapsedSeconds() : -10.;
    if (Dispatch!=PreviousDispatch && !bMuted)
    {
        switch (Dispatch)
        {
        case EDispatch::Carrying: Vectra::PlayUnpack(GetWorld(),4,false); break;
        case EDispatch::Packed: Vectra::PlayPack(GetWorld()); break;
        case EDispatch::Sealed: break; // Audio follows the physical contact below.
        case EDispatch::Labelled: Vectra::PlayUnpack(GetWorld(),4,false); break;
        case EDispatch::Scheduled: Cue(BookedCue); break;
        case EDispatch::Staged: Vectra::PlayUnpack(GetWorld(),4,true); break;
        case EDispatch::Collected:
            // Sleep can span pickup and acceptance. Only the later event rings.
            if(!Company.AtDestination())
            {
                const auto Reward49=Company.CertifiedPremium()>0 ? Vectra::CraftPaid : Payout;
                const double Elapsed49=Company.ElapsedSeconds()-Block48.Previous;
                if(Block48.Init && !Block48.Collected && Elapsed49>=0. && Elapsed49<1.5 &&
                   !bTitle && !bSettings && !bEntry36 && !CompanyVisit && Vectra::NoticeGain(GetWorld())>0.f)
                {
                    // Leave breathing room after the scanner contact before paying out.
                    // Only audio is deferred. A save or skip cannot pay again.
                    FTimerHandle Confirm49;
                    GetWorld()->GetTimerManager().SetTimer(Confirm49,
                        FTimerDelegate::CreateWeakLambda(this,[this,Reward49](){
                            if(!bTitle && !bSettings && Mode && Mode->Simulation.Dispatch()==Vectra::EDispatch::Collected &&
                               !Mode->Simulation.AtDestination()) Cue(Reward49);
                        }),.29f,false);
                }
                else Cue(Reward49);
            }
            break;
        default: break;
        }
    }
    if (Dispatch!=PreviousDispatch && Dispatch==EDispatch::Collected) ShowResultUntil=GetWorld()->GetTimeSeconds()+9.;
    if (!bBuyerReplied && Company.AtDestination() && !bMuted)
    {
        // Only the first two and final deliveries unlock a new research tier.
        const bool Unlock=Company.JobIndex()<2 || Company.JobIndex()+1==Company.JobCount();
        Cue(Unlock ? Vectra::UiResearch : Vectra::UiReview);
    }
    bBuyerReplied=Company.AtDestination();
    Vectra::ShowCustomerMail(Office.Get(), false);
    const bool PairDone=Company.Pairs().Ready(Company.ElapsedSeconds());
    if (PairDone && !bPairReady && !bMuted) Cue(Vectra::UiReady);
    bPairReady=PairDone;
    // Pick up and affix one continuous sheet. Preserve the previous world pose
    // before reparenting it, including at a rotated or relocated desk.
    const double SheetTime=Company.ElapsedSeconds();
    auto* Sheet=Shipping.Label.Get();
    const bool PressStarted=PreviousDispatch==EDispatch::LabelInHand && Dispatch==EDispatch::Sealed;
    const bool PressWasMoving=PreviousDispatch==EDispatch::Sealed && Dispatch==EDispatch::Sealed &&
        Shipping.TransferAt>=0. && SheetTime>=Shipping.TransferAt;
    const bool MayMove=Sheet && Walker && View==EView::Walk && !bReducedMotion &&
        !bTitle && !bRemoteHands && !bPhoneOpen && !Home.Decorating();
    if(!MayMove || Dispatch!=PreviousDispatch)
    {
        const bool Lifting=PreviousDispatch==EDispatch::Printed && Dispatch==EDispatch::LabelInHand;
        const bool Placing=PressStarted;
        Shipping.TransferAt=MayMove && (Lifting || Placing) && !Sheet->IsHidden() ? SheetTime : -1.;
        if(Shipping.TransferAt>=0.) Shipping.TransferFrom=Sheet->GetActorTransform();
    }
    if(SheetTime-Shipping.TransferAt>=Vectra::LabelTransferSeconds || SheetTime<Shipping.TransferAt) Shipping.TransferAt=-1.;
    PreviousDispatch=Dispatch;
    if (!Company.Assembled() || Dispatch!=EDispatch::Bench) bRiserSeated=bRigConnected=false;
    UpdateHarness();
    if (!bSettings) SyncBenchWidget();
    const bool PartsArrived=Kit==EKit::Delivered && PreviousKit==EKit::Ordered;
    const bool PantryArrived=bGroceryPending && Company.GroceriesAtDoor();
    bGroceryPending=Company.GroceriesOrdered() && !Company.GroceriesAtDoor();
    PreviousKit = Kit;
    auto Show = [](AActor* Prop, bool Visible)
    {
        if (Prop && Prop->IsHidden() == Visible) Prop->SetActorHiddenInGame(!Visible);
    };
    // Pinning is a comparison in software. There is only one physical prototype.
    Show(Pivot->GetOwner(), Kit==EKit::AtBench && Dispatch==EDispatch::Bench);
    if (Dispatch==EDispatch::Carrying || Dispatch==EDispatch::Packed || Dispatch==EDispatch::Printed || Dispatch==EDispatch::LabelInHand)
    {
        const int32 Chips = Company.ChipsFitted();
        for (int32 Index=0; Index<ReferenceMemoryBanks.Num(); ++Index)
        {
            USceneComponent* Bank = ReferenceMemoryBanks[Index];
            const bool Installed = Index<Chips;
            if (Bank->IsVisible()!=Installed) Bank->SetVisibility(Installed,true);
        }
    }
    UpdateEditionPrint();
    const FTransform OfficeDesk=Home.DeskPose();
    Vectra::UpdateDeskLead(Office,OfficeDesk,bMoveDesk || Home.Seating().CustomDesk);
    const bool PressingSheet=Shipping.TransferAt>=0. && Dispatch==EDispatch::Sealed;
    const FVector LabelAnchor(9.17,57.28,84.94);
    if(!PressingSheet && (PressStarted || PressWasMoving) && !bTitle && !bSettings && !bMuted && !bRemoteHands)
    {
        const FTransform Committed=Home.DeskTransform(Home.Seats,Home.Layout());
        const FVector Point=Office->GetActorTransform().TransformPosition(Committed.TransformPosition(LabelAnchor));
        Vectra::PlayLabelPress(GetWorld(),Point,&Home.Contacts);
#if !UE_BUILD_SHIPPING
        if(bAutomated) UE_LOG(LogTemp,Display,TEXT("SE52_LABEL_CONTACT t=%.3f reduced=%d"),SheetTime,int32(bReducedMotion));
#endif
    }
    Vectra::UpdateShipping(Shipping,PressingSheet ? EDispatch::LabelInHand : Dispatch,ReferenceRig,
        Walker ? Walker->FindComponentByClass<UCameraComponent>() : nullptr, View==EView::Walk && !bRemoteHands,PrintProgress(),OfficeDesk,
        bMovePrinter ? PrinterPreview : FVector(Home.Seating().PrinterX,Home.Seating().PrinterY,83.),
        !bTitle && (!Company.Starter() || (Kit!=EKit::Empty && Kit!=EKit::Ordered)),
        !bTitle && Block48.Outbound && Block48.Courier.Visible && Dispatch==Vectra::EDispatch::Collected);
    if(Sheet && Shipping.TransferAt>=0. && Walker)
    {
        // Land on the printed patch on the closed carton, then swap the
        // open mailer and loose paper for their sealed equivalent.
        const auto Destination=PressingSheet ?
            FTransform(LabelAnchor)*OfficeDesk*Office->GetActorTransform() :
            Sheet->GetActorTransform();
        const double T=FMath::SmoothStep(0.,Vectra::LabelTransferSeconds,SheetTime-Shipping.TransferAt);
        FTransform Pose;
        Pose.Blend(Shipping.TransferFrom,Destination,T);
        Pose.AddToTranslation(FVector(0.,0.,5.*FMath::Sin(UE_PI*T)));
        Sheet->SetActorTransform(Pose);
    }
    if(Sheet && Walker && (Dispatch==EDispatch::LabelInHand || PressingSheet) &&
       MayMove && !bSettings && !Sheet->IsHidden())
    {
        if(auto* Lens=Walker->FindComponentByClass<UCameraComponent>())
        {
            Vectra::FCarryHandsInput Pinch;
            Pinch.Grip=Vectra::EHandGrip::PinchRight;
            Pinch.bUseItemAnchor=true;
            Pinch.ItemLocalToEyes=Sheet->GetActorTransform().GetRelativeTransform(Lens->GetComponentTransform());
            Pinch.ItemHalf={5.65,4.4,.1};
            CarryHands.Update(Lens,GetWorld()->GetTimeSeconds(),0.f,Pinch);
        }
    }
    const double Age=(bSettings && SettingsStart>=0. ? SettingsStart : GetWorld()->GetTimeSeconds())-UnpackAt;
    const float Progress=bReducedMotion ? 1.f : FMath::Clamp(float(Age/.55),0.f,1.f);
    const int32 Unpacked=Company.UnpackedCount();
    if (DropSound>=0 && Progress>=.88f)
    {
        if (!bMuted) Vectra::PlayUnpack(GetWorld(),DropSound,true);
        DropSound=-1;
    }
    const bool FinalPiece=Kit==EKit::Stored && Progress<1.f;
    if (Kit!=EKit::Delivered && !FinalPiece) bCartonOpen=false;
    Show(Stock,Kit==EKit::Stored && !FinalPiece);
    // Pull the carton over the brass sill before revealing the open flaps.
    // Loading an open carton goes directly to the stable indoor pose.
    const double Slide48=Company.ElapsedSeconds()-Block48.PullAt;
    const bool Pull48=bCartonOpen && Unpacked==0 && !bReducedMotion && Slide48>=0. && Slide48<.285;
    const bool Unbox48=bCartonOpen && !Pull48;
    Show(Parcel,Kit==EKit::Delivered && !Unbox48);
    if(Pull48 && Parcel)
    {
        const double T48=FMath::SmoothStep(0.,.285,Slide48);
        const FVector Travel48=FMath::Lerp(FVector(-234.,-273.,17.28),FVector(-220.,-190.,16.2),T48);
        Parcel->SetActorLocation(Office->GetActorLocation()+Travel48+FVector(0.,0.,11.*FMath::Sin(UE_DOUBLE_PI*T48)));
    }
    const int Arrived=WaitingEquipment.Ready(Company.ElapsedSeconds());
    const int PrinterBit=1<<Vectra::EquipPrinter;
    const bool BigBox=(Arrived&~PrinterBit)!=0;
    const int NewGear=Arrived & ~ArrivedEquipment;
    ArrivedEquipment=Arrived;
    const auto UpdateCarton=[&](AActor* Carton,int Bits,bool Large)
    {
        const bool Held=(WaitingEquipment.Held & Bits)!=0;
        const bool Visible=(Arrived&Bits)!=0 && (!Held || (View==EView::Walk && !Home.Installing()));
        Show(Carton,Visible);
        if (!Carton || !Visible) return;
        if (Held)
        {
            auto* Cam=Walker->FindComponentByClass<UCameraComponent>();
            if (!Cam) return;
            Carton->SetActorTransform(Vectra::HeldEquipmentPose(Office,Cam,OfficeDesk,Large));
        }
        else
        {
            const bool Stacked=!Large && BigBox && !(WaitingEquipment.Held&~PrinterBit);
            const auto Size=Large ? FVector(1.14,1.15,1.18) : FVector(.86,.93,.78);
            const double Z=(Stacked ? 38.2 : .15)+16.15*Size.Z;
            Carton->SetActorTransform(FTransform(Office->GetActorQuat(),
                Office->GetActorTransform().TransformPosition({-180.,-273.,Z+1.1}),Size));
        }
    };
    UpdateCarton(GearBox.Get(),PrinterBit-1,true);
    UpdateCarton(PrinterBox.Get(),PrinterBit,false);
    const int32 SpinPrice=Company.SecondSpinSpent();
    const bool AtDoorNow=SpinPrice && Company.ElapsedSeconds()>=SpinDue;
    const bool NewLamp=bSpinPending && AtDoorNow;
    bSpinPending=SpinPrice && !AtDoorNow;
    if (AtDoorNow && !bTitle)
    {
        FTransform LampPose=SpinPose(SpinPlace);
        if (SpinPlace==1 && Walker && PlayerOwner)
        {
            const FVector Sight=PlayerOwner->GetControlRotation().Vector();
            const FVector Here=Walker->EyeLocation()-Office->GetActorLocation();
            const uint8 Preview=SpinTarget(Here,Sight);
            if (Preview) LampPose=SpinPose(Preview);
            else
            {
                const FRotator Facing(0.,PlayerOwner->GetControlRotation().Yaw,0.);
                LampPose=FTransform(Facing,Here+Facing.RotateVector({48.,24.,-38.})+FVector(0.,0.,Sight.Z*19.),FVector(.74));
            }
        }
        SpinProp.Update(Office.Get(),(SpinPrice-6)/3,SpinPlace==0,SpinLit!=0,LampPose);
    }
    // One visitor per simulation step, including a simultaneous lamp and workshop drop.
    // Consume edges while muted. Opening an existing save seeds them in StartSlot.
    if (!bTitle && (NewGear || PartsArrived || PantryArrived || NewLamp))
    {
#if !UE_BUILD_SHIPPING
        ++DeliveryVisits;
#endif
        // Pizza, side work and cartons share the same fixed chime above 3B.
        if (!bMuted) Vectra::PlayDelivery(GetWorld(),Office.Get());
    }
    Show(OpenCarton,Unbox48);
    Show(BoxContents,Unbox48);
    const int32 PurchasedChips=Company.Required(2);
    Vectra::UpdateDeliveryCoolers(DeliveryPieces,Stock.Get(),Carry.Get(),BenchKit.Get(),Company.Foundry().Fans(Company.JobIndex()));
    if (DisplayedMemory!=PurchasedChips)
    {
        DisplayedMemory=PurchasedChips;
        DisplayedBench=DisplayedPieces=-1;
        for (auto* Tray : {Stock.Get(), Carry.Get(), DeliveryPieces.Items[2].Get()})
            Vectra::UpdateBenchKit(Tray,0,0,PurchasedChips);
    }
    if (DisplayedPieces!=Unpacked || bPiecesOpen!=Unbox48 || Progress<1.f)
    {
        Vectra::UpdateDeliveryPieces(DeliveryPieces,Unbox48,Unpacked,Progress,PurchasedChips);
        DisplayedPieces=Progress<1.f ? -1 : Unpacked;
        bPiecesOpen=Unbox48;
    }
    Show(Carry,!bRemoteHands && View==EView::Walk && Kit==EKit::Carried);
    if(CompanyVisit) ShowPartnerCargo();
    // Only unused memory stays in the organizer when the card leaves.
    const bool DisplayTray=Kit==EKit::AtBench && View!=EView::Lab && View!=EView::Test;
    Show(BenchKit,DisplayTray);
    const int32 BenchState=Company.Fitted()*10+Company.ChipsFitted();
    if (DisplayTray && DisplayedBench!=BenchState)
    {
        Vectra::UpdateBenchKit(BenchKit,Company.Fitted(),Company.ChipsFitted(),PurchasedChips);
        DisplayedBench=BenchState;
    }
}

#include "RailInstruments.inl"

#include "ProfilingDebugging/CpuProfilerTrace.h"
#if VECTRA_NVTX
THIRD_PARTY_INCLUDES_START
// The vendor header resolves typed callbacks via GetProcAddress.
#if defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable: 4191)
#endif
// NVTX includes Windows headers. Keep GetObject from rewriting later UE calls.
#pragma push_macro("GetObject")
#include <nvtx3/nvToolsExt.h>
#pragma pop_macro("GetObject")
#if defined(_MSC_VER)
#pragma warning(pop)
#endif
THIRD_PARTY_INCLUDES_END

namespace
{
    struct FStudioRange51
    {
        explicit FStudioRange51(const char* Label) { nvtxRangePushA(Label); }
        ~FStudioRange51() { nvtxRangePop(); }
        FStudioRange51(const FStudioRange51&)=delete;
        FStudioRange51& operator=(const FStudioRange51&)=delete;
    };
}
#define VECTRA_RANGE51(Name) TRACE_CPUPROFILER_EVENT_SCOPE(Name); FStudioRange51 Range##Name("Vectra/" #Name)
#else
#define VECTRA_RANGE51(Name) TRACE_CPUPROFILER_EVENT_SCOPE(Name)
#endif

void AVectraLab::UpdateApartment()
{
    VECTRA_RANGE51(Apartment);
    if (!Walker || bSettings) return;
    const float Delta=GetWorld()->GetDeltaSeconds();
    Walker->ChairState=Home.UpdateChair(Delta,bReducedMotion);
    Walker->Seats=Home.Seats;
    Walker->MoveInBits=PendingCarton==INDEX_NONE ? MoveInBits : uint8(MoveInBits|(1u<<PendingCarton));
    auto& Sim=Mode->Simulation;
    if (PizzaState==1 && Sim.ElapsedSeconds()>=PizzaDue)
    {
        PizzaBox.AtDoor();
        PizzaState=2;
        PizzaDue=0.;
        if (!bMuted) Vectra::PlayDelivery(GetWorld(),Office.Get());
        ShowToast(TEXT("Hot pizza arrived at your front door!"),3.6f);
        SaveProgress(true);
    }
    if(PizzaState>=4)
        PizzaBox.PlacedPos=PizzaBox.LocationOn(Home.DeskPose(),Home.ConsoleDelta(Home.Seating()),PizzaBox.PlacedYaw);
    PizzaBox.Update(Walker->FindComponentByClass<UCameraComponent>(),PizzaState,PizzaKind,PizzaSlices,Delta,bReducedMotion);
    // Companion actions live in the walk menu. F7 and F8 belong to the album and camera.
    // Strictly gated to free-walk so keys never clash with Settings (F10), Sofa After Hours (G),
    // Decor rug grid (G), TV Quiz (1-3), Phone (Q), or Bench/PC views.
    bBotChatEscConsumed=false;
    const bool ChatWasOpen54=CoopBot.Dialogue.bChatOpen;
    const bool BotAllowed=!bTitle && !bSettings && !CompanyVisit && PlayerOwner && Office &&
        View==EView::Walk && !bPhoneOpen && !bOnSofa && !Home.Decorating() &&
        !Entertainment.Console.IsOpen() && !Entertainment.CameraActive && !SlidingRail && !bSaveFailed &&
        !QuickOpen49 && !bAtGarage44 && Block48.Page<0 && !Block48.Peek;
    if (BotAllowed)
    {
        const double NowSec=GetWorld()->GetTimeSeconds();
        const FVector PlayerLocal=Office->GetActorTransform().InverseTransformPosition(Walker->GetActorLocation());
        if (QuickAction49==EQuick49::Bot)
        {
            const bool On=CoopBot.Toggle(GetWorld(),Surface.Get(),PlayerLocal,NowSec);
            if (!bMuted) Vectra::PlayStudioCue(GetWorld(),On ? Vectra::UiReady : Vectra::UiBack);
            ShowToast(On ? FString::Printf(TEXT("%s joined. %s for companion actions."),Vectra::FCoopBot::CastName(CoopBot.StyleId),*Walker->Bindings.Label(EKeys::X))
                         : FString(TEXT("AI Co-op Friend dismissed.")),3.4f);
        }
        if (CoopBot.bActive)
        {
            if (QuickAction49==EQuick49::Mode)
            {
                CoopBot.CycleMode(NowSec);
                if (!bMuted) Vectra::PlayStudioCue(GetWorld(),Vectra::UiPhoneTab);
                ShowToast(FString::Printf(TEXT("%s AI mode: %s"),Vectra::FCoopBot::CastName(CoopBot.StyleId),Vectra::FCoopBot::ModeName(CoopBot.Mode)),2.4f);
            }
            if (QuickAction49==EQuick49::Look)
            {
                CoopBot.CycleLook(GetWorld(),Surface.Get(),NowSec);
                if (!bMuted) Vectra::PlayStudioCue(GetWorld(),Vectra::UiAdjust);
            }
            if (QuickAction49==EQuick49::Wave)
            {
                CoopBot.TriggerWave(NowSec,false);
                if (!bMuted) Vectra::PlayStudioCue(GetWorld(),Vectra::UiConfirm);
            }
            const bool DoorPkg=WaitingEquipment.Ready(Sim.ElapsedSeconds())!=0 ||
                Sim.Kit()==Vectra::EKit::Delivered || Sim.GroceriesAtDoor() || PizzaState==2;
            const bool BenchWork=false;
            const bool CatInBox=Neighborhood.CatInPizzaBox();
            int32 UnpackedNow=0;
            for (int32 I=0; I<7; ++I) if (MoveInBits & (1u<<I)) ++UnpackedNow;

            Vectra::FBotContext BotCtx;
            BotCtx.FriendName=Vectra::FCoopBot::CastName(CoopBot.StyleId);
            BotCtx.StyleId=CoopBot.StyleId;
            BotCtx.WorkflowMode=uint8(CoopBot.Mode);
            BotCtx.Cash=Sim.Cash();
            BotCtx.OrderIndex=Sim.JobIndex();
            BotCtx.OrderLabel=FString(UTF8_TO_TCHAR(Sim.Brand().Models[Sim.GetOrder().Lab.Selection()]));
            BotCtx.BestFPS=PersonalRecords.FastestFPS;
            BotCtx.BestEfficiency=PersonalRecords.BestEfficiency;
            BotCtx.QuietestDBA=PersonalRecords.QuietestDBA;
            BotCtx.BonusEarnedUSD=BonusEarnedUSD;
            BotCtx.UnpackedCount=UnpackedNow;
            BotCtx.bDoorDelivery=DoorPkg;
            BotCtx.bBenchActive=BenchWork;
            BotCtx.bCatInside=Neighborhood.CatInside();
            BotCtx.bCatInPizzaBox=CatInBox;
            BotCtx.bPizzaAtDoor=PizzaState==2;
            BotCtx.bPizzaPlaced=PizzaState>=4;

            if (DoorPkg && !CoopBot.bPrevDoorDelivery && NowSec-CoopBot.Dialogue.LastAutoAt>6.)
            {
                const TCHAR* DropMsg =
                    PizzaState==2 ? TEXT("Hot pizza just arrived at the front door!") :
                    Sim.Kit()==Vectra::EKit::Delivered ? TEXT("GPU parts box landed at the door!") :
                    WaitingEquipment.Ready(Sim.ElapsedSeconds())!=0 ? TEXT("Workshop gear crate is at the door!") :
                    TEXT("Grocery bag arrived on the doorstep!");
                CoopBot.Dialogue.Say(BotCtx.FriendName,DropMsg,NowSec,5.0);
                CoopBot.Dialogue.LastAutoAt=NowSec;
            }
            else if (CatInBox && !CoopBot.bPrevCatInBox && NowSec-CoopBot.Dialogue.LastAutoAt>6.)
            {
                CoopBot.Dialogue.Say(BotCtx.FriendName,TEXT("Okay, the tabby officially owns that pizza box now."),NowSec,5.2);
                CoopBot.Dialogue.LastAutoAt=NowSec;
            }
            else if (CoopBot.Mode==Vectra::EBotWorkflow::BenchHelper && Sim.JobIndex()>=1 &&
                     NowSec-CoopBot.Dialogue.LastAutoAt>14. &&
                     Vectra::ReadBenchmarkTuned(Sim.BoardAt(Sim.GetOrder().Lab.Selection()),1.f,ActiveTuning).Metrics.PowerUnstable)
            {
                CoopBot.Dialogue.Say(BotCtx.FriendName,TEXT("Heads up—that overclock looks unstable! Lower CLK or raise PL."),NowSec,5.0);
                CoopBot.Dialogue.LastAutoAt=NowSec;
            }
            CoopBot.bPrevDoorDelivery=DoorPkg;
            CoopBot.bPrevCatInBox=CatInBox;

            if (QuickAction49==EQuick49::Chat)
            {
                CoopBot.Dialogue.bChatOpen=!CoopBot.Dialogue.bChatOpen;
                if (!bMuted) Vectra::PlayStudioCue(GetWorld(),CoopBot.Dialogue.bChatOpen ? Vectra::UiPhoneOpen : Vectra::UiPhoneClose);
            }
            else if (CoopBot.Dialogue.bChatOpen && PlayerOwner->WasInputKeyJustPressed(EKeys::Escape))
            {
                CoopBot.Dialogue.bChatOpen=false;
                bBotChatEscConsumed=true;
                if (!bMuted) Vectra::PlayStudioCue(GetWorld(),Vectra::UiPhoneClose);
            }
            if (CoopBot.Dialogue.bChatOpen)
            {
                int32 NumQ=0;
                const auto* Prompts=Vectra::QuickPrompts(NumQ);
                static const FKey QKeys[6]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six};
                for (int32 K=0; K<NumQ && K<6; ++K)
                {
                    if (PlayerOwner->WasInputKeyJustPressed(QKeys[K]))
                    {
                        const auto Act=CoopBot.Dialogue.Submit(Prompts[K].Prompt,BotCtx,NowSec);
                        CoopBot.ApplyAction(Act,GetWorld(),Surface.Get(),NowSec);
                        CoopBot.Dialogue.bChatOpen=false;
                        bBotChatEscConsumed=ChatWasOpen54;
                        if (!bMuted) Vectra::PlayStudioCue(GetWorld(),Vectra::UiConfirm);
                        break;
                    }
                }
            }
            const FVector CamWorld=Walker->FindComponentByClass<UCameraComponent>() ?
                Walker->FindComponentByClass<UCameraComponent>()->GetComponentLocation() : Walker->EyeLocation();
            CoopBot.Tick(Office,PlayerLocal,CamWorld,DoorPkg,BenchWork,NowSec,Delta,bReducedMotion);
        }
    }
    else if (CoopBot.bActive)
    {
        CoopBot.Dialogue.bChatOpen=false;
        // Keep the friend smoothly animating when viewing Lab/Test/Sofa/Phone.
        const double NowSec=GetWorld()->GetTimeSeconds();
        const FVector PlayerLocal=Office && Walker ? Office->GetActorTransform().InverseTransformPosition(Walker->GetActorLocation()) : FVector::ZeroVector;
        const bool DoorPkg=WaitingEquipment.Ready(Sim.ElapsedSeconds())!=0 ||
            Sim.Kit()==Vectra::EKit::Delivered || Sim.GroceriesAtDoor() || PizzaState==2;
        const bool BenchWork=View==EView::Lab || View==EView::Test || Sim.IsRunning();
        const FVector CamWorld=Walker && Walker->FindComponentByClass<UCameraComponent>() ?
            Walker->FindComponentByClass<UCameraComponent>()->GetComponentLocation() : (Walker ? Walker->EyeLocation() : FVector::ZeroVector);
        if (Office) CoopBot.Tick(Office,PlayerLocal,CamWorld,DoorPkg,BenchWork,NowSec,Delta,bReducedMotion);
    }
    if (Mode)
    {
        const FVector BotBenchGoal(Home.BayPose().X, Home.BayPose().Y - 58., 0.);
        const bool NearBench = (CoopBot.LocalFeet - BotBenchGoal).Size2D() < 110.;
        Mode->bBotBenchAssist = CoopBot.bActive && CoopBot.Mode == Vectra::EBotWorkflow::BenchHelper && NearBench;
    }
    const bool WaitingReply=bWaitForReply && Sim.Dispatch()==Vectra::EDispatch::Collected && !Sim.AtDestination();
    bWaitForReply=false;
    const bool Skipping=bAdvanceHour || bAdvanceDay || bWaitForDusk || WaitingReply;
    if (Skipping)
    {
        const double Hour=Vectra::WorldTime(Sim.ElapsedSeconds()).Hour;
        const double Hours=bWaitForDusk ? FMath::Max(0.,21.-Hour) : bAdvanceDay ? 32.-Hour : 1.;
        float Skip=WaitingReply ? float(FMath::Max(0.,Sim.EffectiveTransitDuration()-Sim.TransitSeconds())) :
            float(Hours*60.*Vectra::SecondsPerMinute);
        bAdvanceHour=bAdvanceDay=bWaitForDusk=false;
        // Settle an outstanding courier at the actual pickup time before advancing
        // the clock further. Otherwise collection would be dated tomorrow morning.
        if (Sim.Dispatch()==Vectra::EDispatch::Scheduled && Sim.PickupSecondsLeft()<=Skip)
        {
            const float Remaining=float(Sim.PickupSecondsLeft());
            Sim.Advance(Remaining);
            Skip-=Remaining;
        }
        Sim.Advance(Skip);
    }
    const auto Time=Vectra::WorldTime(Sim.ElapsedSeconds());
    // Record transitions without a per-frame trace or anything identifying a player.
    const FVector LocalEye=Walker->EyeLocation()-Office->GetActorLocation();
    // Match the movement sweep, including the two narrow threshold regions.
    const int32 Zone=int32(WorkshopMovement::Area(LocalEye.X));
    if (Zone!=LastZone)
    {
        LastZone=Zone;
        static const TCHAR* const Areas[]={TEXT("apartment"),TEXT("slider"),TEXT("patio"),TEXT("gate"),TEXT("yard")};
        UE_LOG(LogTemp,Display,TEXT("VECTRA_AREA %s local=%s slider=%d gate=%d ball=%d preset=%d scale=%d"),
            Areas[Zone],*LocalEye.ToCompactString(),int32(bPatioOpen),int32(Court.GateOpen()),
            int32(Court.Held()),Graphics.Preset,Graphics.Percent());
    }
    {
        VECTRA_RANGE51(YardWeather);
        YardLife.Update(Time,bReducedMotion);
    }
    if (HarborRotor && (bHarborOn || HarborSpeed>0.f))
    {
        const float Target=bHarborOn ? (bReducedMotion ? 52.f : 980.f) : 0.f;
        HarborSpeed=FMath::FInterpConstantTo(HarborSpeed,Target,Delta,bHarborOn ? 820.f : 570.f);
        HarborAngle=FMath::Fmod(HarborAngle+Delta*HarborSpeed,360.f);
        HarborRotor->SetRelativeRotation(FRotator(0.,0.,HarborAngle));
    }
    Home.UpdateSupplies(Sim,!bTitle);
    Home.Update(Time,bReducedMotion);
    Kitchen.UpdateStock(Sim);
    Neighborhood.FoodAvailable(Sim.Stock(Vectra::GoodCatFood)>0);
    const bool FreeToGreet=!bAtGarage44 && ReturnJob45==INDEX_NONE && !Entertainment.CameraActive && View==EView::Walk && !Home.Decorating() && !bTitle && !bOnSofa &&
        !Kitchen.Carrying() && !Court.Held() && !WaitingEquipment.Held && BreakStarted<0. &&
        !bCartonOpen && Sim.Kit()!=Vectra::EKit::Carried && Sim.Dispatch()!=Vectra::EDispatch::Carrying &&
        Sim.Dispatch()!=Vectra::EDispatch::Labelled && Sim.Dispatch()!=Vectra::EDispatch::LabelInHand;
    // The crossing follows the centre of the slider aisle. Use the same
    // rotated worktop bounds as placement, including while moving the bench.
    const FVector Worktop=Home.BayPose();
    const bool CatLandingClear=!Home.bHasBench || !WorkshopMovement::FTurned(
        Worktop.X,Worktop.Y,Worktop.Z).Hits(12.,615.,48.,20.);
    Neighborhood.SetCatRoom(Worktop,Home.bHasBench,Home.DeskPose(),Home.Decorating(),
        Home.Seats.CustomChair,FVector(Home.Seats.ChairX,Home.Seats.ChairY,Home.Seats.ChairYaw));
    Neighborhood.SetEmptyPizzaBox(PizzaState==5 && PizzaBox.PlacedPos.Z<12.,PizzaBox.PlacedPos);
    Neighborhood.SetCatAccess(Court.GateOpen(),bPatioOpen && DoorOpen>=.96f,CatLandingClear);
    Neighborhood.Tick(Delta,Time,Walker->EyeLocation()-Office->GetActorLocation(),
        PlayerOwner->GetControlRotation(),bReducedMotion,bMuted,FreeToGreet);
    Home.SetIndoorCat(Neighborhood.CatInside(),Neighborhood.CatFoot());
    // Rotate Cecil News slot 2 with memorable player milestones when earned.
    if (Neighborhood.CatInPizzaBox())
        Home.SetNewsMilestone(TEXT("Tabby claims empty pizza box"),TEXT("Cherry Hill Slice wins second review"));
    else if (BonusEarnedUSD>0)
        Home.SetNewsMilestone(TEXT("Local workshop earns tuning bonus"),FString::Printf(TEXT("+$%d awarded for custom engineering"),BonusEarnedUSD));
    else if (PersonalRecords.QuietestDBA>0.f && PersonalRecords.QuietestDBA<=35.f)
        Home.SetNewsMilestone(TEXT("Whisper-quiet GPU sets local record"),FString::Printf(TEXT("Just %.1f dBA under peak city load"),PersonalRecords.QuietestDBA));
    else if (const auto Trend=Vectra::CurrentMarketTrend(Sim.ElapsedSeconds()); Trend!=Vectra::EMarketTrend::Baseline && Sim.JobIndex()>=1)
        Home.SetNewsMilestone(Vectra::TrendHeadline(Trend),Vectra::TrendBadge(Trend));
    else
        Home.SetNewsMilestone(FString(),FString());
    if (Skipping) Kitchen.SkipTime();
    // The mug moves with the actual camera, including the blend to the sofa.
    APlayerCameraManager* CameraPOV=PlayerOwner->PlayerCameraManager;
    const bool FollowSeat=CameraPOV && (Kitchen.HoldingMug() || Kitchen.HoldingBowl()) && View==EView::Walk;
    Kitchen.Tick(Delta,FollowSeat ? CameraPOV->GetCameraLocation()-Office->GetActorLocation() : LocalEye,
        FollowSeat ? CameraPOV->GetCameraRotation().Vector() : PlayerOwner->GetControlRotation().Vector(),
        bMuted,bReducedMotion);
    // First-person anatomical hands for every carried, held, pouring, or painting prop.
    if (auto* Eyes=Walker->FindComponentByClass<UCameraComponent>())
    {
        Vectra::FCarryHandsInput Hands;
        Hands.bReducedMotion=bReducedMotion;
        // Align grip and prop from a single transform, even while turning.
        if(KeyPickupAt>=0.)
        {
            const double Taken=GetWorld()->GetTimeSeconds()-KeyPickupAt;
            if(Taken>=1.26 || bReducedMotion || bTitle || bSettings || bPhoneOpen || Home.Decorating() ||
                View!=EView::Walk || !ArrivalKeys.Root)
            {
                ArrivalKeys.Show(false);
                KeyPickupAt=-1.;
            }
            else
            {
                const double Lift=FMath::SmoothStep(0.,.42,Taken);
                const double Pocket=FMath::SmoothStep(.92,1.26,Taken);
                const auto& CameraPose=Eyes->GetComponentTransform();
                const FVector Inspect=CameraPose.TransformPosition(FVector(29.,2.+Pocket*12.,-1.-Pocket*37.));
                const FQuat Twist=CameraPose.GetRotation()*FRotator(69.-30.*Pocket,0.,-4.+5.*FMath::Sin(5.*Taken)).Quaternion();
                const FTransform HeldPose(FQuat::Slerp(FRotator(0.,-40.,0.).Quaternion(),Twist,Lift),
                    FMath::Lerp(Office->GetActorLocation()+ArrivalKeys.At(),Inspect,Lift));
                ArrivalKeys.Root->SetWorldTransform(HeldPose);
                Hands.Grip=Vectra::EHandGrip::KeyRing;
                Hands.bUseItemAnchor=true;
                const FVector Contact=HeldPose.TransformPosition({3.47,.72,.17});
                const FVector RingLocal=CameraPose.InverseTransformPosition(Contact);
                // Only reach as far as the arm allows. Start below the player's field of view.
                const double Reach=FMath::SmoothStep(.07,.31,Taken);
                Hands.ItemLocalToEyes=FTransform(FMath::Lerp(FVector(33.,17.,-32.),FVector(FMath::Min(RingLocal.X,52.),RingLocal.Y,RingLocal.Z),Reach));
            }
        }
        const bool Blocked=KeyPickupAt>=0. || bPhoneOpen || BreakStarted>=0. || bTitle || bSettings ||
                           Home.Installing() || bRemoteHands || View!=EView::Walk;
        if (!Blocked)
        {
            const auto Dispatch=Sim.Dispatch();
            const auto ItemPose51=[Eyes](AActor* Item,const FVector& Fallback){
                if(Item && Item->GetRootComponent() && Item->GetRootComponent()->GetAttachParent()==Eyes)
                    return FTransform(Item->GetRootComponent()->GetRelativeTransform());
                return FTransform(Fallback);
            };
            if (PizzaState==3)
            {
                Hands.Grip=Vectra::EHandGrip::FlatTray;
                Hands.bUseItemAnchor=true;
                Hands.ItemLocalToEyes=FTransform(FVector(34.,0.,-15.));
                Hands.ItemHalf={16.5,16.5,2.2};
            }
            else if (Sim.Kit()==Vectra::EKit::Carried)
            {
                Hands.Grip=Vectra::EHandGrip::BoxCradle;
                Hands.bUseItemAnchor=true;
                Hands.ItemLocalToEyes=FTransform(FVector(46.,0.,-18.7));
                Hands.ItemHalf={15.,22.,2.58}; // 30 x 44 cm mould, from floor -4 to rim +1.16.
            }
            else if (WaitingEquipment.Held!=0)
            {
                const bool Large=(WaitingEquipment.Held & ~(1<<Vectra::EquipPrinter))!=0;
                Hands.Grip=Vectra::EHandGrip::BoxCradle;
                Hands.bUseItemAnchor=true;
                const FVector Size51=Large ? FVector(.72,.94,.6) : FVector(.62,.81,.55);
                Hands.ItemHalf=Size51*FVector(23.,16.4,16.4);
                Hands.ItemLocalToEyes=FTransform(FVector(53.,0.,-24.));
                if(const auto* Carton51=Large ? GearBox.Get() : PrinterBox.Get(); Carton51 && !Carton51->IsHidden())
                {
                    auto Pose51=Carton51->GetActorTransform().GetRelativeTransform(Eyes->GetComponentTransform());
                    Pose51.SetScale3D(Pose51.GetScale3D()/Size51);
                    Hands.ItemLocalToEyes=Pose51;
                }
            }
            else if (Dispatch==Vectra::EDispatch::Labelled)
            {
                Hands.Grip=Vectra::EHandGrip::BoxCradle;
                Hands.bUseItemAnchor=true;
                Hands.ItemLocalToEyes=ItemPose51(Shipping.Parcel.Get(),{38.5,1.,-16.9});
                Hands.ItemHalf={11.2,19.55,5.1};
            }
            else if (Dispatch==Vectra::EDispatch::Carrying)
            {
                Hands.Grip=Vectra::EHandGrip::FlatTray;
                Hands.bUseItemAnchor=true;
                Hands.ItemLocalToEyes=ItemPose51(ReferenceRig.Get(),{36.,1.,-13.7});
                Hands.ItemHalf={6.75,15.1,3.0};
            }
            else if (Dispatch==Vectra::EDispatch::LabelInHand)
            {
                Hands.Grip=Vectra::EHandGrip::PinchRight;
                Hands.bUseItemAnchor=true;
                Hands.ItemLocalToEyes=ItemPose51(Shipping.Label.Get(),{29.,7.,-8.});
                Hands.ItemHalf={5.65,4.4,0.1};
            }
            else if (SpinPlace==1)
            {
                Hands.Grip=Vectra::EHandGrip::BoxCradle;
                Hands.bUseItemAnchor=true;
                Hands.ItemLocalToEyes=FTransform(FVector(38.,6.,-17.));
                Hands.ItemHalf={11.,13.,7.};
            }
            else if (Kitchen.PoseHands(Hands,CameraPOV)) { /* Live kitchen grip. */ }
            else if (Neighborhood.Carrying())
            {
                Hands.Grip=Vectra::EHandGrip::HandleRight;
                Hands.bUseItemAnchor=true;
                Hands.ItemLocalToEyes=FTransform(FVector(32.,11.,-10.));
                Hands.ItemHalf={5.,5.,5.};
            }
            else if (Court.Held())
            {
                Hands.Grip=Vectra::EHandGrip::BallRight;
                Hands.bUseItemAnchor=true;
                Hands.ItemLocalToEyes=FTransform(FVector(42.,14.,-16.));
                Hands.ItemHalf={12.,12.,12.};
            }
        }
        if(!bEntry36) CarryHands.Update(Eyes,GetWorld()->GetTimeSeconds(),Delta,Hands);
    }
    // A skip can finish a visit. Persist bowl and pantry together after it settles.
    if ((Neighborhood.ConsumeBondChange() || Skipping) && ActiveSlot>=0) SaveProgress(true);
    Court.Tick(Delta,Walker,bReducedMotion,bMuted,Time.Hour>=19. || Time.Hour<6.);
    auto Slide=[&](float& At, float End, auto Apply)
    {
        if (At==End) return;
        At=bReducedMotion ? End : FMath::FInterpConstantTo(At,End,Delta,1.6f);
        Apply(Office,At);
    };
    Slide(DoorOpen,bPatioOpen ? 1.f : 0.f,Vectra::SetPatioDoor);
    Slide(WindowOpen,InstrumentSetup.Travel(bWindowOpen),Vectra::SetLabWindow);
    Kitchen.Breeze(WindowOpen,DoorOpen,Time.Seconds,bReducedMotion);
    UpdateInstruments();
    // The garage owns its room mix. Rebuilding and stopping apartment
    // loops every frame here would also make the two soundscapes overlap.
    if(!bAtGarage44 && (!bAutomated || bRouteAudio))
    {
        const FVector Origin=Office->GetActorLocation();
        const FVector Ear=PlayerOwner->PlayerCameraManager ?
            PlayerOwner->PlayerCameraManager->GetCameraLocation()-Origin : LocalEye;
        const FVector Motor=Home.DeskTransform(Home.Seats,Home.Layout()).TransformPosition({22.,-71.,95.9});
        // Reduced motion slows the visual prop only. The motor still runs.
        const float Speed=HarborRotor ? (bReducedMotion ? float(bHarborOn) : HarborSpeed/980.f) : 0.f;
        Environment.Audible46=uint8(Environment.All46 & ~(bRoomTone46 ? 0 : Environment.RoomTone46));
        Environment.Landing54(float(Block48.Yaw),Block48.Departure,Phone3D.CallPlaying!=0 || Home.TVChannel()!=0 || bDialogue54);
        Environment.Update(GetWorld(),Origin,Ear,Motor,Time,DoorOpen,WindowOpen,Speed,
            bMuted,Mode->bCompanyPaused,RadioStation>=1 && RadioStation<=4 && MusicLevel>0 && RadioVolume>0 && IsValid(RadioChannel.Get()),true);
    }
    Walker->bBalconyAccess=bPatioOpen && DoorOpen>=.96f;
    if (BreakStarted>=0.)
    {
        const double Elapsed=GetWorld()->GetTimeSeconds()-BreakStarted;
        if (View!=EView::Walk || Walker->EyeLocation().X-Office->GetActorLocation().X<108. ||
            (CigaretteUsed>=1.f && !bInhaling && GetWorld()->GetTimeSeconds()-ExhaleAt>2.5))
            BreakStarted=-1.;
        const bool Held=BreakStarted>=0. && !bPhoneOpen && !QuickOpen49 && !CoopBot.Dialogue.bChatOpen &&
            !bSettings && !Home.Decorating() && !PlayerOwner->WasInputKeyJustPressed(Walker->Bindings.Key(EKeys::Q)) &&
            CigaretteUsed<1.f && (Down54(EKeys::LeftMouseButton) ||
            PlayerOwner->IsInputKeyDown(Walker->Bindings.Key(EKeys::SpaceBar)));
        // Draws and gentle passive smolder consume paper. Holding at full breath adds nothing.
        if (Held)
        {
            CigaretteUsed+=.2f*FMath::Min(1.f-Breath,Delta/1.4f);
            if (CigaretteUsed>.9999f) CigaretteUsed=1.f;
        }
        else if (BreakStarted>=0. && CigaretteUsed>0.f && CigaretteUsed<1.f)
            CigaretteUsed=FMath::Min(1.f,CigaretteUsed+.004f*Delta);
        if (bInhaling && !Held && Breath>.04f)
        {
            ExhaleAt=GetWorld()->GetTimeSeconds();
            Puff=Breath;
        }
        bInhaling=Held;
        Breath=FMath::FInterpConstantTo(Breath,Held ? 1.f : 0.f,Delta,Held ? 1.f/1.4f : 2.1f);
        Vectra::UpdateBreak(Cigarette,Walker->FindComponentByClass<UCameraComponent>(),
            BreakStarted<0. ? -1. : Elapsed,bReducedMotion,Breath,CigaretteUsed);
    }
}

// Ctrl is not assignable to apartment actions. On the quiz channel it lets
// the remote use a shared number or Enter without also triggering that action.
static bool QuizChord(const APlayerController& Player,const FKey& Key)
{
    return (Key==EKeys::One || Key==EKeys::Two || Key==EKeys::Three || Key==EKeys::Enter) &&
        (Player.IsInputKeyDown(EKeys::LeftControl) || Player.IsInputKeyDown(EKeys::RightControl));
}

#include "Returns45.inl"

void AVectraLab::DrawWalk()
{
    VECTRA_RANGE51(WalkPrompts);
    using Vectra::EKit;
    using Vectra::EStation;
    using Vectra::EDispatch;
    auto& Sim = Mode->Simulation;
    const auto Dispatch=Sim.Dispatch();
    const bool AtBench=Dispatch==EDispatch::Bench;
    const bool Shipped=Dispatch==EDispatch::Collected;
    const auto& WalkKeys=Walker->Bindings;
    const auto ApartmentPressed=[&](const FKey& Action)
    {
        const auto& Key=WalkKeys.Key(Action);
        return PlayerOwner->WasInputKeyJustPressed(Key) && !(bOnSofa && Home.TVChannel()==4 && QuizChord(*PlayerOwner,Key));
    };
    if (!bPhoneOpen && (ApartmentPressed(EKeys::H) || QuickAction49==EQuick49::Guide)) bWalkHints = !bWalkHints;
    const FVector Eye = Walker->EyeLocation();
    const FVector Local = Eye - Office->GetActorLocation();
    const FVector Forward = Walker->GetActorForwardVector();
    const FVector Aim=PlayerOwner->GetControlRotation().Vector();
    const bool Inside=Local.X<=7.;
    const auto Fixture=[this](const TCHAR* Key,FVector Position,float Level=.26f,float Speed=1.f)
    {
        if (!bMuted) Vectra::PlayFixture(GetWorld(),Key,Office->GetActorLocation()+Position,Level,Speed);
    };
    const auto PatioSound=[&](){
        if(bMuted) return;
        Vectra::PlayPatioSlider(GetWorld(),Office->GetActorLocation()+FVector(65.,614.,106.),bPatioOpen);
    };
    // The divider stays in apartment space. Each socket, screen and packing
    // target follows its own assembly, including when the rooms are exchanged.
    const auto InRoom=[Inside,&Local](double Y){
        return Inside && (Y>220. ? Local.Y>232. : Local.Y<220.);
    };
    const FTransform OfficeDesk=Home.DeskPose();
    const bool AtDeskRoom=InRoom(OfficeDesk.GetLocation().Y);
    const bool AtBenchRoom=InRoom(Home.BayPose().Y);
    const FVector DeskEye=OfficeDesk.InverseTransformPosition(Local);
    const FVector DeskAim=OfficeDesk.InverseTransformVectorNoScale(Aim);
    const FVector RelativeForward=OfficeDesk.InverseTransformVectorNoScale(Forward);
    const bool SharedRoom=AtDeskRoom && AtBenchRoom;
    const double DeskRay=Vectra::WorktopFace(DeskEye.X,DeskEye.Y,DeskAim.X,DeskAim.Y,90.);
    const bool AtPC=AtDeskRoom && (!SharedRoom || DeskRay>=0.) && (!Home.Seats.CustomDesk || (DeskEye.X< -39. && DeskAim.X>.1)) &&
        Vectra::NearbyStation(DeskEye.X,DeskEye.Y,RelativeForward.X,RelativeForward.Y)==EStation::Office;
    const FVector Beside=Home.BayTurn().UnrotateVector(Local-FVector(0.,460.,0.)-Walker->BenchShift);
    const FVector BenchAim=Home.BayTurn().UnrotateVector(Aim);
    const double BenchRay=Vectra::WorktopFace(Beside.X,Beside.Y,BenchAim.X,BenchAim.Y,SharedRoom ? 95. : 101.);
    const bool AtMat=AtBenchRoom && (!SharedRoom || BenchRay>=0.) && (Home.CustomBay() ?
        BenchAim.X>.12 && BenchRay>=0. && BenchRay<222. :
        Vectra::NearbyStation(Local.X,Local.Y,Forward.X,Forward.Y,Walker->BenchShift.X,Walker->BenchShift.Y)==EStation::Lab);
    const bool NearerBench=AtMat && (!AtPC || BenchRay<DeskRay);
    auto Station=NearerBench ? EStation::Lab : AtPC ? EStation::Office : EStation::None;
    const auto PlacementStation=Station;
    if (Station==EStation::Lab && !Walker->bHasBench) Station=EStation::None;
    const bool Quick = PlayerOwner->IsInputKeyDown(WalkKeys.Key(EKeys::LeftShift));
    const double Stride = (Quick ? 112. : 93.) + ((StepIndex & 1) ? 3. : -2.);
    const double Moved = FVector::Dist2D(LastWalkPosition, Eye);
    StepDistance += Moved;
    LastWalkPosition = Eye;
    if (StepDistance >= Stride && Moved > 0.)
    {
        StepDistance = FMath::Fmod(StepDistance, Stride);
        // Classify the supporting foot, including the fabric inset at the desk.
        const FVector Foot=Local + Walker->GetActorRightVector() * (StepIndex%2 ? 8. : -8.);
        const FVector RugFoot=FRotator(0.,FreeRug.Z,0.).UnrotateVector(Foot-FVector(FreeRug.X,FreeRug.Y,0.));
        const bool OnMat=(MoveInBits&4) && FMath::Abs(RugFoot.X)<=100. && FMath::Abs(RugFoot.Y)<=114.5;
        const bool OnCourt=(Foot.X>=422. && Foot.Y>=290. && Foot.Y<=796.) ||
            (Foot.X>=Vectra::FGarageRoute49::Yard && FMath::Abs(Foot.Y-Vectra::FGarageRoute49::CenterY)<=96.);
        const auto Floor=OnCourt ? Vectra::EFooting::Concrete :
            Vectra::Yard::Turf(Foot.X,Foot.Y) ? Vectra::EFooting::Yard :
            Foot.X>65. ? Vectra::EFooting::Patio :
            OnMat ? Vectra::EFooting::Carpet : Vectra::EFooting::Wood;
        const auto Weather48=Vectra::WorldTime(Sim.ElapsedSeconds());
        if (!bMuted) Vectra::PlayStep(GetWorld(),Floor,Quick,StepIndex,FMath::Max(Weather48.Rain,Weather48.Damp*.68f));
        YardLife.Footfall(Foot,Walker->GetActorForwardVector(),StepIndex,Weather48);
        ++StepIndex;
    }

    const auto CanReach = [&](AActor* Target)
    {
        if (!Target) return false;
        const FVector Delta = Target->GetActorLocation() - Eye;
        const double Distance = Delta.Size2D();
        return Distance <= 175. && (Distance < 42. || (Forward | Delta) > .53 * Distance);
    };
    const double Now = GetWorld()->GetTimeSeconds();
    const EKit Kit = Sim.Kit();
    const bool LandingReach=Local.Y< -24. && (Local-FVector(-220.,-190.,16.)).Size2D()<=175. &&
        (Forward|(FVector(-220.,-237.,16.)-Local))>0.;
    const bool Receiving = Kit==EKit::Delivered && (bCartonOpen ? CanReach(Parcel) :
        Block48.Accessible() && (CanReach(Parcel) || LandingReach));
    const bool PickingUp = !WaitingEquipment.Mask && Kit==EKit::Stored && !bCartonOpen && CanReach(Stock);
    // Project the gaze onto each fixture. Looking through an open doorway
    // can still target its frame, but the sash cannot close on the player.
    const auto OnX=[&](FVector Point,double Width,double Height,double Reach)
    {
        if (FMath::Abs(Aim.X)<.12) return false;
        const double Ray=(Point.X-Local.X)/Aim.X;
        const FVector D=Local+Aim*Ray-Point;
        return Ray>0. && Ray<Reach && FMath::Abs(D.Y)<Width && FMath::Abs(D.Z)<Height;
    };
    const auto OnY=[&](FVector Point,double Width,double Height,double Reach)
    {
        if (FMath::Abs(Aim.Y)<.12) return false;
        const double Ray=(Point.Y-Local.Y)/Aim.Y;
        const FVector D=Local+Aim*Ray-Point;
        return Ray>0. && Ray<Reach && FMath::Abs(D.X)<Width && FMath::Abs(D.Z)<Height;
    };
    const bool Tune=(MoveInBits&2) && RadioRig && Local.Y<220. && Vectra::AimRadio(Local,Aim,Home.ConsoleDelta(Home.Seats)) && !Home.AimTV(Local,Aim);
    const bool Window=Inside && Aim.Y>.15 && OnY({-192,688,166},111.,46.,230.);
    const bool Door=(Inside || Local.X>=101.) && Local.Y>400. &&
        (OnX({65,623,109},61.,110.,230.) || (bPatioOpen && OnX({65,546,108},18.,37.,230.)));
    const bool EmptyHands=Kit!=EKit::Carried && Dispatch!=EDispatch::Carrying &&
        Dispatch!=EDispatch::Labelled && Dispatch!=EDispatch::LabelInHand;
    const bool Break=BreakStarted>=0. || (SpinPlace!=1 && !Neighborhood.Carrying() && !Kitchen.Carrying() && Local.X>108. && Local.X<=292.5 && EmptyHands && !Court.Held() &&
        Aim.Z<-.18 && (Local-FVector(301,405,99)).Size2D()<208. &&
        (Local+Aim*((99.-Local.Z)/Aim.Z)-FVector(301,405,99)).Size2D()<45.);
    const bool AtCarton=Dispatch==EDispatch::Carrying || Dispatch==EDispatch::LabelInHand ||
        Dispatch==EDispatch::Sealed;
    const auto DeskHit=[&](FVector Point,double Width,double Height,double Reach){
        if(DeskAim.X<.12 || !AtDeskRoom || NearerBench) return false;
        const double Ray=(Point.X-DeskEye.X)/DeskAim.X;
        const FVector D=DeskEye+DeskAim*Ray-Point;
        return Ray>0. && Ray<Reach && FMath::Abs(D.Y)<Width && FMath::Abs(D.Z)<Height;
    };
    const FVector PrinterHere(Home.Seats.PrinterX,Home.Seats.PrinterY,83.);
    const bool HandlingSheet=Shipping.TransferAt>=0. && !bReducedMotion &&
        (Dispatch==EDispatch::Sealed || Dispatch==EDispatch::LabelInHand);
    const bool Pack=(AtCarton && DeskHit({9,53,80},30.,27.,246.)) ||
        (Dispatch==EDispatch::Printed && PrintProgress()>=1.f &&
            (DeskHit(PrinterHere,12.,15.,236.) ||
             DeskHit(PrinterHere+Vectra::PrintedLabelPose(1.f).GetLocation(),11.,13.,236.)));
    const bool Stage=Dispatch==EDispatch::Labelled && Block48.Accessible() && CanReach(Parcel);
    const auto MatHit48=[&](FVector P){return (Local+Aim*FMath::Max(0.,(P-Local)|Aim)-P).Size()<54.;};
    const bool Book=Dispatch==EDispatch::Staged && Block48.Accessible() && LandingReach &&
        (MatHit48({-220.,-274.,6.}) || MatHit48({-220.,-190.,5.}));
    const double MonitorRay=BenchAim.X>.36 ? (17.5+Home.Seats.ToolX[1]-Beside.X)/BenchAim.X : -1.;
    const FVector GlassHit=Beside+BenchAim*MonitorRay;
    const bool UseMonitor=!WaitingEquipment.Has(Vectra::EquipComputer) && Sim.Equipment().Has(Vectra::EquipComputer) && Inside && EmptyHands && !Court.Held() && AtBenchRoom && (!AtPC || NearerBench) && MonitorRay>0. && MonitorRay<262. && FMath::Abs(GlassHit.Y+69.-Home.Seats.ToolY[1])<29. && FMath::Abs(GlassHit.Z-109.)<22.;
    const bool UseBench=Station==EStation::Lab && AtBench && !UseMonitor;
    const int32 ActiveSel=Sim.GetOrder().Lab.Selection();
    const bool VrmOk=ActiveSel<0 || ActiveSel>=Vectra::BoardCount || !bVrmScorched[ActiveSel];
    const bool Matched37=Runs37.Latest.Id && Runs37.Latest.Job==Sim.JobIndex() && Runs37.Latest.Spec==Sim.BoardAt(ActiveSel);
    const bool TuningStable=BenchFailState==Vectra::EBenchFailReason::None && VrmOk && (!Matched37 || Runs37.Latest.Passed);
    using EGuide40=Vectra::FRunBook37::EGuide40;
    const auto WalkGuide40=Vectra::FRunBook37::Guide40(!VrmOk || BenchFailState!=Vectra::EBenchFailReason::None,
        Sim.HasResult(),Sim.HasResult() ? Sim.GetOrder().Lab.InstalledMemoryGB() : 0,Sim.BoardAt(Sim.Tier()).MemoryGB,
        Sim.HasResult() ? Sim.GetOrder().Lab.LastScore() : 0,Sim.RequiredScore(),TuningStable);
    const bool Fault40=WalkGuide40==EGuide40::Fault;
    const bool NeedsReview40=Fault40 || WalkGuide40==EGuide40::Review;
    const bool Edited40=Matched37 && !(Runs37.Latest.Tune==ActiveTuning);
    const bool Lift=UseBench && WalkGuide40==EGuide40::Passed && Sim.MeetsSpec() && IsSecured();
    const bool ReturnToMat=Station==EStation::Lab && Dispatch==EDispatch::Carrying;
    const bool AimPizza=PizzaBox.Aim(Local,Aim,PizzaState);
    FString Prompt, Status;
    const bool CanUnpack=EmptyHands && !Kitchen.Carrying() && !Neighborhood.Carrying() && !Court.Held() &&
        !WaitingEquipment.Held && !bCartonOpen && !bOnSofa && !Break && SpinPlace!=1 && PizzaState!=3 &&
        !VisitBlocksWork() && !SlidingRail && !bInspectWeather;
    const bool PizzaFocus40=(PizzaState==3 || (AimPizza && InRoom(PizzaBox.PlacedPos.Y) &&
        CanUnpack)) && !Home.Decorating() && BreakStarted<0.;
    const bool UsePC=Station==EStation::Office && EmptyHands && !Court.Held() && PizzaState!=3 && !PizzaFocus40;
    const bool WalkCertified46=(Sim.CraftMarksForJob(Sim.JobIndex()) & Vectra::Craft::Stable)!=0;
    if(DrawReturn45(Station==EStation::Lab,CanUnpack && !bPhoneOpen)) return;
    int32 TargetCarton=CanUnpack && !bPhoneOpen ? MoveInProps.Aim(Local,Aim,MoveInBits) : INDEX_NONE;
    // A box on top must be lifted first. Name it before the player interacts.
    if(TargetCarton!=INDEX_NONE)
        for(int32 I=4;I<7;++I)
            if(Vectra::MovingCartons::Boxes[I].Support==TargetCarton && !(MoveInBits&(1u<<I))) TargetCarton=I;
    // The glass refreshes at 15 Hz. Let it own the percentage during retreat
    // and while it is readable. Away from it, keep full-rate HUD progress.
    FString RelayStatus54;
    if(Sim.IsRunning())
    {
        const FVector Relay54=Home.ComputerPoint({17.5,391.,109.});
        FVector2D Pixel54;
        const bool ReadGlass54=BenchWidget && BenchWidget->IsVisible() && BenchWidget->GetRenderTarget() &&
            (Now<StationReadyAt || UseMonitor ||
            (AtBenchRoom && FVector::DistSquared(Relay54,Local)<=262.*262. &&
             PlayerOwner->ProjectWorldLocationToScreen(Office->GetActorLocation()+Relay54,Pixel54) &&
             Pixel54.X>=0. && Pixel54.Y>=0. && Pixel54.X<Canvas->SizeX && Pixel54.Y<Canvas->SizeY));
        RelayStatus54=ReadGlass54 ? FString(TEXT("Relay is testing your card.")) :
            FString::Printf(TEXT("Testing card   /   %d%%"),FMath::FloorToInt(100.f*Sim.Progress()));
    }
#include "StudioWalk.inl"
    if(bPhoneOpen || CoopBot.Dialogue.bChatOpen || bBotChatEscConsumed ||
       ((!bOnSofa && !bEntry36 && !bInspectWeather && !SlidingRail && !bSaveFailed && !IsCoopGuest() && PizzaState!=3) &&
        (QuickAction49==EQuick49::Phone || ApartmentPressed(EKeys::Q))))
    { DrawStudioWalk(false); return; }
    if(OpenMovingBox!=INDEX_NONE && TargetCarton!=OpenMovingBox) FoldCarton();
    if(KeyPickupAt>=0.) {DrawStudioWalk(false);return;}
    const bool Face3B=Local.Y< -35. && FMath::Abs(Local.X+220.)<117. && Aim.Y<-.27 &&
        FMath::Abs(Local.X+220.+Aim.X*(-215.-Local.Y)/Aim.Y)<76.;
    if(Face3B && CanUnpack && Block48.Accessible() && Block48.SideBox.IsValid() &&
       (Living48.Stage==Vectra::FLiving48::Landing || Living48.Stage==Vectra::FLiving48::Return))
    {
        const FVector Sleeve48=Block48.SideBox->GetComponentLocation()-Eye;
        const double Ray48=Sleeve48|Aim;
        if(Ray48>0. && Ray48<298. && (Sleeve48-Ray48*Aim).Size()<21.)
        {
            const bool Collect48=Living48.Stage==Vectra::FLiving48::Landing;
            const int Fee49=Living48.ReturnFee();
            Prompt=Collect48 ? FString(TEXT("Take the teal service sleeve")) : FString::Printf(TEXT("Return repaired card    /    +$%d"),Fee49);
            Status=WalkKeys.Label(EKeys::N)+TEXT("   Local jobs");
            if(ApartmentPressed(EKeys::E) && Living48.HandleDoor())
            {
                // The thin repair sleeve has a paper cover, not a hardware tray.
                if(!bMuted) Vectra::PlayFixture(GetWorld(),Collect48 ? TEXT("Cloth") : TEXT("BoxThud1"),
                    Block48.SideBox->GetComponentLocation(),Collect48 ? .16f : .13f,Collect48 ? 1.14f : 1.16f);
                ShowToast(Collect48 ? FString(TEXT("Open Local jobs at the bench to inspect the card.")) :
                    FString::Printf(TEXT("Repair complete. $%d added to side work."),Fee49));
                SaveProgress(true);
            }
            DrawStudioWalk(false);return;
        }
    }
    // A package inside the apartment wins its own ray. The low door
    // prompt is only for goods physically on the far side of a shut panel.
    const bool Outside49=Kit==EKit::Delivered || (ArrivedEquipment&~WaitingEquipment.Held)!=0 ||
        Dispatch==EDispatch::Staged || Dispatch==EDispatch::Labelled ||
        Living48.Stage==Vectra::FLiving48::Landing || Living48.Stage==Vectra::FLiving48::Return;
    const FVector Bag49=Home.BagCenter()-Local;
    const bool Inside49=PizzaFocus40 || TargetCarton!=INDEX_NONE ||
        (Home.BagVisible() && (Bag49|Aim)>0. && (Bag49|Aim)<197. && (Bag49-Aim*(Bag49|Aim)).Size()<24.);
    if(Face3B && !Inside49 && (CanUnpack || (Dispatch==EDispatch::Labelled && !Block48.Open)) &&
       !bInspectWeather && !bOnSofa && !bCartonOpen &&
       (Aim.Z>-.45 || (Outside49 && !Block48.Open && LandingReach)))
    {
        if(ApartmentPressed(EKeys::V) || QuickAction49==EQuick49::Peek)
        {
            Block48.Peek=true;
            Fixture(TEXT("Switch"),{-220.,-225.,154.},.065f,1.14f);
            Block48.PriorFov=ViewCamera->GetCameraComponent()->FieldOfView;
            Walker->SetWalking(false);
            ViewCamera->SetActorLocationAndRotation(Office->GetActorLocation()+FVector(-220.,-247.,154.),FRotator(-37.,-90.,0.));
            ViewCamera->GetCameraComponent()->SetFieldOfView(113.f);
            PlayerOwner->SetViewTarget(ViewCamera);
            return;
        }
        if(ApartmentPressed(EKeys::E))
        {
            Block48.Manual=true;
            Block48.Open=!Block48.Open;
        }
        Prompt=Block48.Open ? TEXT("Close front door") : TEXT("Open front door");
        Status=WalkKeys.Label(EKeys::X)+TEXT("   Peephole & local jobs");
        if(Sim.InGarage43()) Status+=TEXT("    /    Garage via patio gate");
        DrawStudioWalk(false);return;
    }
    if(TargetCarton==6 && !FounderProfile.Keys && ArrivalKeys.Root && ArrivalKeys.Root->IsVisible())
    {
        Prompt=TEXT("Pick up apartment keys");
        Status=TEXT("Cherry Hill Flats   /   3B");
        if(ApartmentPressed(EKeys::E) && !(PlayerOwner->WasInputKeyJustPressed(WalkKeys.Key(EKeys::Q))))
        {
            FounderProfile.Keys=1;
            if(!SaveProgress(true)) { FounderProfile.Keys=0; return; }
            if(!bMuted)
            {
                static uint32 NextKeyLift=0;
                const TCHAR* Take=NextKeyLift++%2 ? TEXT("KeyLift1") : TEXT("KeyLift0");
                if(Vectra::StudioMaster(Take)) Fixture(Take,ArrivalKeys.At(),.23f);
                else Fixture(TEXT("Latch"),ArrivalKeys.At(),.19f,1.23f);
            }
            if(bReducedMotion) ArrivalKeys.Show(false);
            else KeyPickupAt=Now;
            ShowToast(FString::Printf(TEXT("Welcome home, %s."),UTF8_TO_TCHAR(FounderProfile.Name)),2.3f);
            return;
        }
        DrawStudioWalk(false);
        return;
    }
    if(TargetCarton!=INDEX_NONE)
    {
        const int32 I=TargetCarton;
        const auto& Spec=Vectra::MoveInBoxSpecs[I];
        const bool CanPosition=I!=4 && I!=5;
        const bool Use=ApartmentPressed(EKeys::E) && !(PlayerOwner->WasInputKeyJustPressed(WalkKeys.Key(EKeys::Q)));
        if(OpenMovingBox==INDEX_NONE && Use)
        {
            OpenMovingBox=I;
            LidAt=Now;
            const FVector Lid(Spec.Pos.X,Spec.Pos.Y,Vectra::MovingCartons::BaseZ(I,MoveInBits)+Spec.Size.Z);
            Fixture(I%2 ? TEXT("TapeRip0") : TEXT("TapeRip1"),Lid,.145f,.78f+.025f*(I%4));
            Fixture(TEXT("Cloth"),Lid,.075f,.84f);
        }
        else if(OpenMovingBox==I && Use)
        {
            if(!SettleCartons(uint8(1u<<I)) && CanPosition && !bSaveFailed)
                UnpackAndPlace(I);
            return;
        }
        if(OpenMovingBox==I)
        {
            const float LiftLid=bReducedMotion ? 1.f : FMath::SmoothStep(0.f,.42f,float(Now-LidAt));
            MoveInProps.Open(I,LiftLid);
            static const TCHAR* const Homes[]={
                TEXT("Set sofa by the wall"), TEXT("Set up TV and radio"), TEXT("Lay the rug in the lounge"),
                TEXT("Set chair at the desk"), TEXT("Set up side table and both lamps"), TEXT("Hang print and shelve books"),
                TEXT("Set plants on the windowsill and shelf")};
            Prompt=Homes[I];
            Status=CanPosition ? WalkKeys.Label(EKeys::B)+TEXT("   Choose a spot     /     Esc   Close box") : TEXT("Esc   Close box");
        }
        else
        {
            static const TCHAR* const Labels[]={
                TEXT("Open sofa box"), TEXT("Open TV and radio box"), TEXT("Unwrap the rug"),
                TEXT("Open desk chair box"), TEXT("Open lamps and table"), TEXT("Open art and books box"),
                TEXT("Open plant box")};
            Prompt=Labels[I];
        }
        DrawStudioWalk(Now-ArrivedAt<12.);
        return;
    }
    if (bOnSofa)
    {
        // Look around from the seat without moving the standing pawn or
        // dispatching any of the walking interactions behind the camera.
        const bool SeatReady=Now>=StationReadyAt;
        const bool ChangeChannel=SeatReady && (MoveInBits&2) && ApartmentPressed(EKeys::R);
        if (SeatReady)
        {
            float DX=0.f,DY=0.f;
            PlayerOwner->GetInputMouseDelta(DX,DY);
            const auto LookHeld=[this,&WalkKeys](const FKey& Action)
            {
                const auto& Key=WalkKeys.Key(Action);
                return PlayerOwner->IsInputKeyDown(Key) && !(Home.TVChannel()==4 && QuizChord(*PlayerOwner,Key));
            };
            const auto Axis=[&](const FKey& Plus,const FKey& Minus){ return int32(LookHeld(Plus))-int32(LookHeld(Minus)); };
            auto Head=ViewCamera->GetActorRotation();
            const double DT=GetWorld()->GetDeltaSeconds();
            Head.Yaw=Home.Seats.Yaw+FMath::Clamp(FRotator::NormalizeAxis(Head.Yaw-Home.Seats.Yaw)+DX*(WalkKeys.bInvertX ? -1.5 : 1.5)*LookSpeed+DT*76.*Axis(EKeys::Right,EKeys::Left),-104.,104.);
            Head.Pitch=FMath::Clamp(Head.Pitch+DY*(WalkKeys.bInvertY ? -1.5 : 1.5)*LookSpeed+DT*64.*Axis(EKeys::Up,EKeys::Down),-55.,45.);
            if (ChangeChannel)
            {
                Home.NextChannel(Quick);
                const FVector SeatedEye=ViewCamera->GetActorLocation()-Office->GetActorLocation();
                Fixture(TEXT("Switch"),SeatedEye+Head.Vector()*34.,.08f);
                bTVFocus=Home.TVChannel()!=0 && !bReducedMotion;
            }
            else if(FMath::Abs(DX)+FMath::Abs(DY)>.01 || Axis(EKeys::Right,EKeys::Left) || Axis(EKeys::Up,EKeys::Down))
                bTVFocus=false;
            float FocusFOV=64.f;
            if(bTVFocus)
            {
                const FVector SeatPoint=ViewCamera->GetActorLocation()-Office->GetActorLocation();
                const FRotator Screen=(Home.TVLocation()-SeatPoint).Rotation();
                const double ScreenYaw=FRotator::NormalizeAxis(Screen.Yaw-Home.Seats.Yaw);
                if(FMath::Abs(ScreenYaw)>104. || Screen.Pitch>45. || Screen.Pitch< -55. || bReducedMotion)
                    bTVFocus=false;
                else
                {
                    const double Weight=1.-FMath::Exp(-8.5*DT);
                    const double LocalYaw=FRotator::NormalizeAxis(Head.Yaw-Home.Seats.Yaw);
                    Head.Yaw=Home.Seats.Yaw+FMath::Lerp(LocalYaw,ScreenYaw,Weight);
                    Head.Pitch=FMath::Lerp(Head.Pitch,Screen.Pitch,Weight);
                    if(Home.TVChannel() && FMath::Abs(FRotator::NormalizeAxis(Screen.Yaw-Head.Yaw))<4. &&
                       FMath::Abs(Screen.Pitch-Head.Pitch)<4.)
                    {
                        // Frame the captioned shows once aligned. For a moved TV leave room for the
                        // full panel even on wide displays or when the sofa is close to it.
                        const double Distance=FMath::Max(1.,FVector::Distance(SeatPoint,Home.TVLocation()));
                        const double HalfWidth=FMath::Max(72.,42.*Canvas->SizeX/FMath::Max(1,Canvas->SizeY));
                        FocusFOV=FMath::Clamp(float(2.*FMath::RadiansToDegrees(FMath::Atan(HalfWidth/Distance))),30.f,78.f);
                    }
                }
            }
            auto* SeatLens=ViewCamera->GetCameraComponent();
            const float ToFOV=bTVFocus ? FocusFOV : 78.f;
            if(!FMath::IsNearlyEqual(SeatLens->FieldOfView,ToFOV))
                SeatLens->SetFieldOfView(bReducedMotion ? ToFOV : FMath::FInterpTo(SeatLens->FieldOfView,ToFOV,float(DT),9.f));
            if (!Head.Equals(ViewCamera->GetActorRotation())) ViewCamera->SetActorRotation(Head);
        }
        Prompt=TEXT("Stand up");
        Status=WalkKeys.Label(EKeys::R)+TEXT("   /   ")+(Home.TVChannel() ? Home.TVTitle() : TEXT("Turn on TV"));
        if(Home.TVChannel()==3 || Home.RadarHour()!=INDEX_NONE)
        {
            const auto EpisodeInput=[this,&WalkKeys](const FKey& K)
            {
                if(!PlayerOwner->WasInputKeyJustPressed(K)) return false;
                for(const FKey& Action:{EKeys::E,EKeys::R,EKeys::H,EKeys::SpaceBar,EKeys::LeftShift,
                    EKeys::Left,EKeys::Right,EKeys::Up,EKeys::Down})
                    if(WalkKeys.Key(Action)==K) return false;
                return true;
            };
            if(SeatReady && !ChangeChannel)
            {
                const int32 NextEpisode=int32(EpisodeInput(EKeys::MouseScrollUp) || EpisodeInput(EKeys::PageUp));
                const int32 PriorEpisode=int32(EpisodeInput(EKeys::MouseScrollDown) || EpisodeInput(EKeys::PageDown));
                if(NextEpisode!=PriorEpisode)
                {
                    Home.StepProgram(NextEpisode-PriorEpisode);
                    Fixture(TEXT("Switch"),ViewCamera->GetActorLocation()-Office->GetActorLocation()+
                        ViewCamera->GetActorForwardVector()*34.,.08f);
                }
            }
            Status=WalkKeys.Label(EKeys::R)+(Home.TVChannel()==2 ?
                TEXT("   Channel    /    ")+WalkKeys.PointerLabel()+TEXT("   Forecast") : TEXT("   Channel    /    ")+WalkKeys.PointerLabel()+TEXT("   Episode"));
        }
        const FVector SeatEye=ViewCamera->GetActorLocation()-Office->GetActorLocation();
        const FVector TrayDelta=Vectra::FKitchen::Tray()+FVector(0.,0.,5.)-SeatEye;
        const FVector Sight=ViewCamera->GetActorForwardVector();
        const bool AtTray=Home.MoveInReady(4) && (Kitchen.BowlOnTray() || Kitchen.MugOnTray()) && TrayDelta.SizeSquared()<180.*180. &&
            (Sight|TrayDelta)>0. && FVector::CrossProduct(Sight,TrayDelta).SizeSquared()<14.*14.;
        const bool MealReady=SeatReady && (Kitchen.HoldingMug() || Kitchen.HoldingBowl() || AtTray);
        const bool Sip=MealReady && !ChangeChannel && (Press54(EKeys::LeftMouseButton) ||
            ApartmentPressed(EKeys::SpaceBar));
        if (Home.TVChannel()==4)
        {
            // Keep the same remote keys when turning toward the tray or finishing a meal.
            const auto Shared=[&](const FKey& Key)
            {
                return Key==WalkKeys.Key(EKeys::E) || Key==WalkKeys.Key(EKeys::R) || Key==WalkKeys.Key(EKeys::SpaceBar) ||
                    Key==WalkKeys.Key(EKeys::H) || Key==WalkKeys.Key(EKeys::Up) || Key==WalkKeys.Key(EKeys::Down) ||
                    Key==WalkKeys.Key(EKeys::Left) || Key==WalkKeys.Key(EKeys::Right);
            };
            const bool SharedAnswer=Shared(EKeys::One) || Shared(EKeys::Two) || Shared(EKeys::Three);
            const bool SharedEnter=Shared(EKeys::Enter);
            if (SeatReady && !ChangeChannel && !Sip)
            {
                bool Accepted=false;
                if (Home.QuizRevealed() || Home.QuizFinished())
                {
                    if ((PlayerOwner->WasInputKeyJustPressed(EKeys::Enter) && (!SharedEnter || QuizChord(*PlayerOwner,EKeys::Enter))) ||
                        (SharedEnter && PlayerOwner->WasInputKeyJustPressed(EKeys::NumPadZero)) ||
                        (!MealReady && (Press54(EKeys::LeftMouseButton) || ApartmentPressed(EKeys::SpaceBar))))
                        Accepted=Home.QuizAdvance();
                }
                else
                {
                    const auto Pick=[&](const FKey& Digit,const FKey& Pad)
                    {
                        return PlayerOwner->WasInputKeyJustPressed(Pad) || (PlayerOwner->WasInputKeyJustPressed(Digit) &&
                            (!Shared(Digit) || QuizChord(*PlayerOwner,Digit)));
                    };
                    if (Pick(EKeys::One,EKeys::NumPadOne)) Accepted=Home.QuizAnswer(0);
                    else if (Pick(EKeys::Two,EKeys::NumPadTwo)) Accepted=Home.QuizAnswer(1);
                    else if (Pick(EKeys::Three,EKeys::NumPadThree)) Accepted=Home.QuizAnswer(2);
                }
                if (Accepted) Cue(Vectra::UiNavigate);
            }
            Status=SharedAnswer ? TEXT("Ctrl+1-3   Answer") : TEXT("1-3   Answer");
            if (Home.QuizRevealed() || Home.QuizFinished())
                Status=FString(SharedEnter ? TEXT("Ctrl+Enter") : TEXT("Enter"))+(Home.QuizFinished() ? TEXT("   Replay") : TEXT("   Next"));
            Status+=TEXT("    /    ")+WalkKeys.Label(EKeys::R)+TEXT("   Channel");
        }
        if (MealReady)
        {
            FString DrinkAction,DrinkStatus;
            Kitchen.Interact(ViewCamera->GetActorLocation()-Office->GetActorLocation(),
                ViewCamera->GetActorForwardVector(),Sip,bMuted,DrinkAction,DrinkStatus,Sim,Home.MoveInReady(4));
            if (!DrinkAction.IsEmpty() || !DrinkStatus.IsEmpty())
            {
                const FString MealHint=DrinkAction.IsEmpty() ? DrinkStatus : FString(TEXT("Click   /   "))+DrinkAction;
                if (Home.TVChannel()==4) Status+=TEXT("    /    ")+MealHint;
                else Status=MealHint;
            }
        }
        if(!Kitchen.Carrying() && !Neighborhood.Carrying())
        {
            if(!(MoveInBits&2)) Status=TEXT("Unpack the TV and media cabinet");
            else if(Home.TVChannel()==0)
                Status+=TEXT("    /    ")+WalkKeys.Label(EKeys::LeftShift)+TEXT("+")+WalkKeys.Label(EKeys::R)+TEXT("   Drift TV");
            // Keep the original Tab fallback alongside the visible Insert alternative.
            FKey ConsoleKey=EKeys::Insert;
            for(const FKey& Candidate : {EKeys::G,EKeys::J,EKeys::K})
            {
                if(Candidate==WalkKeys.Key(EKeys::E) || Candidate==WalkKeys.Key(EKeys::R) ||
                   Candidate==WalkKeys.Key(EKeys::H) || Candidate==WalkKeys.Key(EKeys::SpaceBar) ||
                   Candidate==WalkKeys.Key(EKeys::LeftShift) || Candidate==WalkKeys.Key(EKeys::Up) ||
                   Candidate==WalkKeys.Key(EKeys::Down) || Candidate==WalkKeys.Key(EKeys::Left) ||
                   Candidate==WalkKeys.Key(EKeys::Right)) continue;
                ConsoleKey=Candidate;
                break;
            }
            Status+=TEXT("    /    ")+ConsoleKey.GetDisplayName().ToString()+TEXT("   After Hours");
            if(SeatReady && !ChangeChannel && (PlayerOwner->WasInputKeyJustPressed(ConsoleKey) ||
               (ConsoleKey==EKeys::Insert && PlayerOwner->WasInputKeyJustPressed(EKeys::Tab))))
            {
                Entertainment.Console.Open();
                PlayerOwner->bShowMouseCursor=true;
                FInputModeGameAndUI Input;
                Input.SetHideCursorDuringCapture(false);
                PlayerOwner->SetInputMode(Input);
                AllowClickAt=Now+.16;
                Cue(Vectra::UiOpen);
                return;
            }
        }
        DrawStudioWalk(false);
        return;
    }
    const int32 Unpacked=Sim.UnpackedCount();
    const int32 NextItem=Sim.PieceAt(Unpacked);
    // SyncWorkshop leaves the display count pending until the part has landed.
    // The simulation already counts the moving part, including the final shroud.
    const bool InFlight=bCartonOpen && DisplayedPieces<0 && Unpacked>0;
    const bool Pressed=PlayerOwner->WasInputKeyJustPressed(WalkKeys.Key(EKeys::E));
    const bool Held=PlayerOwner->IsInputKeyDown(WalkKeys.Key(EKeys::E));
    if (PizzaFocus40 && PizzaState==3)
    {
        const FVector Drop40=Local+FVector(Aim.X,Aim.Y,0.).GetSafeNormal()*82.;
        const auto Stand40=Home.ConsoleDelta(Home.Seats);
        const FVector D40=OfficeDesk.InverseTransformPosition(Drop40);
        const FVector C40=Stand40.InverseTransformPosition(Drop40);
        const bool BackRoom40=Local.Y>220.;
        FVector Landing40(FMath::Clamp(Drop40.X,-395.,25.),
            FMath::Clamp(Drop40.Y,BackRoom40 ? 250. : -190.,BackRoom40 ? 665. : 185.),.2);
        double Yaw40=PlayerOwner->GetControlRotation().Yaw+180.;
        const TCHAR* SurfaceName40=TEXT("floor");
        bool Clear40=Inside;
        if(AtDeskRoom && FMath::Abs(D40.X)<=40. && FMath::Abs(D40.Y)<=95.)
        {
            SurfaceName40=TEXT("desk");
            // Keep the front strip clear of keyboard, printer and transplanted pots.
            constexpr double X40=-21.;
            const double Y40=FMath::Clamp(D40.Y,42.,68.);
            if(Sim.Equipment().Has(Vectra::EquipPrinter) && !WaitingEquipment.Has(Vectra::EquipPrinter) &&
                FMath::Abs(Home.Seats.PrinterX-X40)<36. && FMath::Abs(Home.Seats.PrinterY-Y40)<40.)
                Clear40=false;
            for(int32 I40=0;I40<2;++I40)
                if(Home.Seats.OnDesk[I40] && FMath::Abs(Home.Seats.PotX[I40]-X40)<26. &&
                    FMath::Abs(Home.Seats.PotY[I40]-Y40)<26.) Clear40=false;
            Landing40=OfficeDesk.TransformPosition({X40,Y40,75.2});
            Yaw40=OfficeDesk.Rotator().Yaw+180.;
        }
        else if((MoveInBits&2) && InRoom(Home.Seats.ConsoleY) &&
                FMath::Abs(C40.X+43.)<=80. && FMath::Abs(C40.Y+200.)<=36.)
        {
            Landing40=Stand40.TransformPosition({-100.,-199.,78.1});
            Yaw40=Stand40.Rotator().Yaw+90.;
            SurfaceName40=TEXT("TV console");
        }
        else if(!BackRoom40 && Drop40.X>=-116. && Drop40.X<=22. && Drop40.Y>=140. && Drop40.Y<=216.)
        {
            Landing40={-88.,181.,91.2};
            Yaw40=-90.;
            SurfaceName40=TEXT("kitchen counter");
        }
        else if((MoveInBits&16) && BackRoom40 && Drop40.X>=-422. && Drop40.X<=-362. && Drop40.Y>=525. && Drop40.Y<=590.)
        {
            Landing40={-390.,563.,49.6};
            Yaw40=0.;
            SurfaceName40=TEXT("nightstand");
        }
        if(!Clear40) Status=Inside ? TEXT("Desk occupied   /   Aim at a clear surface") : TEXT("Set the box down indoors");
        else Prompt=FString::Printf(TEXT("Set pizza box on %s"),SurfaceName40);
        if (Pressed && Clear40)
        {
            PizzaBox.PlacedPos=Landing40;
            PizzaBox.PlacedYaw=float(FRotator::NormalizeAxis(Yaw40));
            PizzaBox.BindSurface(OfficeDesk,Stand40);
            PizzaState=4;
            if (!bMuted) Fixture(TEXT("PizzaLid0"),PizzaBox.PlacedPos+FVector(0.,0.,4.),.34f);
            SaveProgress(true);
            Prompt.Reset();
        }
    }
    else if (PizzaFocus40)
    {
        static const TCHAR* const PNames[]={TEXT("Cheese"),TEXT("Pepperoni"),TEXT("Veggie")};
        if (PizzaState==2)
        {
            Prompt=FString::Printf(TEXT("Pick up %s pizza box"),PNames[PizzaKind%3]);
            if (Pressed)
            {
                PizzaState=3;
                if (!bMuted) Fixture(TEXT("BoxThud1"),PizzaBox.PlacedPos+FVector(0.,0.,4.),.28f);
                SaveProgress(true);
                Prompt.Reset();
            }
        }
        else if (PizzaState==4)
        {
            Prompt=FString::Printf(TEXT("Eat %s slice (%d left)"),PNames[PizzaKind%3],PizzaSlices);
            if (Pressed)
            {
                if (PizzaSlices>1)
                {
                    --PizzaSlices;
                    ShowToast(FString::Printf(TEXT("Yum! %d slice%s left"),PizzaSlices,PizzaSlices==1 ? TEXT("") : TEXT("s")),2.0f);
                }
                else
                {
                    PizzaSlices=0;
                    PizzaState=5;
                    ShowToast(TEXT("Finished pizza! Cat may love the empty box."),3.2f);
                }
                if (!bMuted)
                {
                    static const TCHAR* const Bites[]={TEXT("PizzaHD0"),TEXT("PizzaHD1"),TEXT("PizzaHD2"),TEXT("PizzaHD3")};
                    const TCHAR* Take=Bites[uint32(5-PizzaSlices)%4];
                    if(!Vectra::StudioMaster(Take)) Take=TEXT("PizzaBite0");
                    Fixture(Take,PizzaBox.PlacedPos+FVector(0.,0.,6.),.34f,.95f+.025f*(6-PizzaSlices));
                }
                SaveProgress(true);
                Prompt.Reset();
            }
        }
        else if (PizzaState==5)
        {
            Prompt=Neighborhood.CatInPizzaBox() ? TEXT("Let the tabby rest") : TEXT("Recycle empty pizza box");
            if (Neighborhood.CatInPizzaBox()) Status=TEXT("The tabby claimed this box!");
            else if (Neighborhood.CatInside()) Status=TEXT("The cat keeps eyeing the empty pizza box");
            if (Pressed && !Neighborhood.CatInPizzaBox())
            {
                PizzaState=PizzaKind=PizzaSlices=0;
                PizzaDue=0.;
                if (!bMuted) Fixture(TEXT("BoxThud2"),PizzaBox.PlacedPos+FVector(0.,0.,4.),.28f);
                SaveProgress(true);
                Prompt.Reset();
            }
        }
    }
    if(PizzaFocus40)
    {
        DrawStudioWalk(false);
        return;
    }
    if (Sim.SecondSpinSpent() && Sim.ElapsedSeconds()>=SpinDue && !WaitingEquipment.Held &&
        EmptyHands && !Kitchen.Carrying() && !Neighborhood.Carrying() && !Court.Held() &&
        !Break && !bCartonOpen && !InFlight)
    {
        const FVector Center=SpinPose(SpinPlace).GetLocation()+FVector(0.,0.,SpinPlace ? 12. : 17.);
        const FVector Delta=Center-Local;
        const double Range=Delta|Aim;
        const bool Focused=Local.Y<218. && Local.X<58. && Range>0. && Range<239. &&
            (Delta-Range*Aim).Size()<(SpinPlace ? 14. : 19.);
        if (SpinPlace==1 || Focused)
        {
            bool Changed=false;
            if (SpinPlace==1)
            {
                const uint8 Landing=SpinTarget(Local,Aim);
                const bool ReturnLamp=PlayerOwner->WasInputKeyJustPressed(WalkKeys.Key(EKeys::R));
                Prompt=Landing ? TEXT("Place lamp on the TV stand") : TEXT("Return lamp to its box");
                Status=Landing ? TEXT("Move your aim to adjust") :
                    TEXT("Aim along the TV stand");
                if (Pressed || ReturnLamp)
                {
                    SpinPlace=ReturnLamp ? 0 : Landing;
                    Changed=true;
                    if(!bMuted) Vectra::PlayUnpack(GetWorld(),4,true);
                }
            }
            else if (!SpinPlace)
            {
                Prompt=TEXT("Unpack SecondSpin lamp");
                if (Pressed)
                {
                    SpinPlace=1;
                    Changed=true;
                    if(!bMuted) Vectra::PlayUnpack(GetWorld(),4,false);
                }
            }
            else
            {
                Prompt=Quick ? TEXT("Pick up lamp") : SpinLit ? TEXT("Switch lamp off") : TEXT("Switch lamp on");
                Status=WalkKeys.Label(EKeys::LeftShift)+TEXT("+")+WalkKeys.Label(EKeys::E)+TEXT("   Move lamp");
                if (Pressed)
                {
                    if (Quick) {SpinPlace=1; SpinLit=0;}
                    else SpinLit^=1;
                    Changed=true;
                    Fixture(TEXT("Switch"),Center,.22f,SpinLit ? 1.f : .92f);
                }
            }
            if (Changed) {bRepeatUnpack=false; SyncWorkshop(); SaveProgress(true);}
            DrawStudioWalk(false);
            return;
        }
    }
    // Stacked shop cartons have their own line of sight. A held box has
    // priority over household props, never over pause, and can be returned.
    if (WaitingEquipment.Mask && EmptyHands && !Break && !InFlight && !bCartonOpen &&
        !Kitchen.Carrying() && !Neighborhood.Carrying() && !Court.Held())
    {
        const int Next=WaitingEquipment.Next();
        const FVector ToBox=FVector(-164.,-189.,29.)-Local;
        const double Reach=ToBox|Aim;
        const FVector LandingBox48=FVector(-180.,-273.,29.)-Local;
        const bool AtBox=Inside && Local.Y<0. && Reach>0. && Reach<250. &&
            ((ToBox-Aim*Reach).Size()<42. || (LandingBox48-Aim*(LandingBox48|Aim)).Size()<32.);
        if (Next!=INDEX_NONE)
        {
            const bool Printer=Next==Vectra::EquipPrinter;
            const bool Bench=Next==Vectra::EquipBench;
            const bool Inset=Bench && Aim.Y<-.09;
            const bool Clear=!Bench || Local.X<(Inset ? -99. : -69.);
            const FString Blocked54=TEXT("Pizza box in the way. ")+WalkKeys.Label(EKeys::B)+TEXT(" to choose another spot");
            const TCHAR* Obstacle=Printer && PizzaState>=4 && PizzaBox.PrinterConflict46(Home.Seats.PrinterX,Home.Seats.PrinterY) ?
                *Blocked54 : Bench && Inset && Home.Seats.CustomDesk && Clear ?
                Home.LiveRoomIssue(Home.Seats,Home.LayoutPreview(),FVector(-30.,445.,0.),true,&Local) : nullptr;
            const bool CanPlace=Clear && !Obstacle && (Printer ? PlacementStation==EStation::Office :
                PlacementStation==EStation::Lab && (Bench || Walker->bHasBench));
            const bool Return=PlayerOwner->WasInputKeyJustPressed(WalkKeys.Key(EKeys::R));
            const FString Item(UTF8_TO_TCHAR(Vectra::EquipmentCatalog[Next].Name));
            if(CanPlace) Prompt=Bench ? (Inset ? TEXT("Set bench closer to the door") : TEXT("Set bench along the wall")) :
                FString(TEXT("Set down "))+Item;
            Status=(Obstacle ? FString(Obstacle) : !Clear ? FString(TEXT("Step back to leave room for the bench")) :
                Printer ? FString(TEXT("Printer  /  Home desk")) :
                Bench ? FString(TEXT("Quick setup  /  Aim left for the inset")) : Item+TEXT("  /  Workbench"))+
                TEXT("     ")+WalkKeys.Label(EKeys::R)+TEXT("  Return box");
            if(Return || (CanPlace && Pressed))
            {
                if (Return)
                {
                    WaitingEquipment.Held=0;
                    Fixture(TEXT("BoxThud0"),FVector(-164.,-189.,29.),.18f,.91f);
                }
                else
                {
                    if(Bench) Home.bBayInset=Inset;
                    InstallEquipment(Next);
                }
                SyncWorkshop();
                if (ActiveSlot>=0) SaveProgress(true);
            }
            DrawStudioWalk(false);
            return;
        }
        if (AtBox && ArrivedEquipment && Block48.Accessible())
        {
            const bool KitBox=(ArrivedEquipment&((1<<Vectra::EquipPrinter)-1))!=0;
            const bool Printer=(ArrivedEquipment&(1<<Vectra::EquipPrinter)) && (!KitBox ||
                (ToBox-Aim*Reach).Z < -10.);
            Prompt=Printer ? TEXT("Carry printer box") : TEXT("Carry workshop delivery");
            if (Pressed && WaitingEquipment.Collect(Sim.ElapsedSeconds(),Printer))
            {
                bRepeatUnpack=false;
                if(!bMuted) Vectra::PlayUnpack(GetWorld(),4,false);
                SyncWorkshop();
                if (ActiveSlot>=0) SaveProgress(true);
            }
            DrawStudioWalk(false);
            return;
        }
    }
    if (!Receiving || !bCartonOpen || Tune || !Held || Door || Window || Break) bRepeatUnpack=false;
    if (Receiving && bCartonOpen && !Unpacked && !Tune && OpenCarton && OpenCarton->IsHidden())
    {
        // A fast follow-up tap must not pull a part through the closed lid.
        // Keep a held input for the first visible package after the slide.
        if (Pressed && Held) bRepeatUnpack=true;
        Status=TEXT("Bringing the carton inside");
        DrawStudioWalk(Now-ArrivedAt < 12.);
        return;
    }
    if (InFlight && !Tune && CanReach(Parcel))
    {
        // A quick second tap cannot interrupt the lift or replace its stow sound.
        // A fresh hold during a lift can still resume at the normal repeat pace.
        if (Receiving && Pressed && Held) bRepeatUnpack=true;
        const int32 Moving=Sim.PieceAt(Unpacked-1);
        Status=FString::Printf(TEXT("Unpacking   %d / %d     /     %s"),Unpacked,Sim.Pieces(),
            Moving==2 ? *FString::Printf(TEXT("Tray of %d modules"),Sim.Required(2)) : UTF8_TO_TCHAR(Sim.Catalog(Moving).Name));
        if (Receiving) Prompt=TEXT("Hold to keep unpacking");
        DrawStudioWalk(Now-ArrivedAt < 12.);
        return;
    }
    // A closing panel must never intersect the visitor, even with a tin in hand.
    if(!Break && ((Door && bPatioOpen && Neighborhood.CatAtSlider()) ||
       (Court.AtGate(Local,Aim) && Neighborhood.CatAtGate())))
    {
        Status=TEXT("Let the tabby through");
        bRepeatUnpack=false;
        DrawStudioWalk(false);
        return;
    }
    if (EmptyHands && !Break && !InFlight && !Court.Held())
    {
        bool Handled=false;
        const auto InReach=[&](const FVector& Target,double Radius,double Reach){
            if (!Inside || (Target.Y>230.)!=(Local.Y>230.)) return false;
            const FVector To=Target-Local;
            const double Range=To.Dot(Aim);
            return Range>0. && Range<Reach && (To-Aim*Range).SizeSquared()<Radius*Radius;
        };
        const int32 PlantTarget=Inside ? Home.AimPlant(Local,Aim) : INDEX_NONE;
        const bool DeskPot=PlantTarget==1;
        double SeatY=0.;
        const bool Sofa=Home.AimSofa(Local,Aim,SeatY);
        const int32 Instrument=RailTarget(InstrumentSetup,Local,Aim);
        const auto MoveHint=WalkKeys.Label(EKeys::R)+TEXT("   Slide clamp")+
            (bRailUndo ? TEXT("    /    Z   Undo move") : TEXT(""));
        if(Instrument && !Kitchen.Carrying() && !Neighborhood.Carrying() && !WaitingEquipment.Held &&
            SpinPlace!=1 && !bCartonOpen)
        {
            Handled=true;
            const auto SkyTime=Vectra::WorldTime(Sim.ElapsedSeconds());
            const bool Optics=Instrument==1;
            const bool Open=Optics && Vectra::AfterHours::FObservatory::Dark(SkyTime);
            if(!Optics)
            {
                Prompt=TEXT("Read weather station");
                Status=Instrument==2 ? MoveHint : TEXT("Outdoor sensor   /   Balcony rail");
                if(Pressed)
                {
                    bInspectWeather=true;
                    Walker->bInAlbum=true;
                    Fixture(TEXT("Switch"),Local+Aim*65.,.08f);
                }
            }
            else
            {
                if(Open) Prompt=TEXT("Look through telescope");
                Status=(Open ? Vectra::LocalNews::SkyGuide(SkyTime) : FString(TEXT("Telescope opens at 21:00")))+
                    TEXT("    /    ")+MoveHint;
            }
            if(Pressed && Open)
            {
                if(!Entertainment.CameraRoll) Entertainment.CameraRoll=MakeShared<Vectra::AfterHours::FPhotoStudio>();
                auto& Studio=*Entertainment.CameraRoll;
                Studio.Stop();
                Studio.Scope.Begin(SkyTime);
                Entertainment.CameraActive=true;
                Walker->bUsingCamera=Walker->bInAlbum=true;
                Fixture(TEXT("Switch"),{316.,double(InstrumentSetup.Scope),130.},.09f);
            }
        }
        else if (Home.BagVisible() && InReach(Home.BagCenter(),24.,197.) && !Kitchen.Watering())
        {
            Handled=true;
            if (Kitchen.Carrying() || Neighborhood.Carrying()) Status=TEXT("Free your hands to unpack groceries");
            else
            {
                Prompt=TEXT("Unpack groceries");
                if (Pressed && Sim.CollectGroceries(Sim.Revision()))
                {
                    Neighborhood.RestockSnacks();
                    Home.UpdateSupplies(Sim);
                    if (!bMuted) Vectra::PlayUnpack(GetWorld(),4,false);
                }
            }
        }
        else if(PlantTarget==0 && Kitchen.CanGarnish() && !Neighborhood.Carrying())
        {
            Handled=true;
            if(Sim.PlantState(false)!=Vectra::EPlant::Healthy) Status=TEXT("Basil needs care before harvest");
            else if(Home.Harvested(Sim.ElapsedSeconds())) Status=TEXT("New basil leaves grow in one day");
            else
            {
                Prompt=TEXT("Pick fresh basil for ramen");
                if(Pressed && Sim.ElapsedSeconds()>0.)
                {
                    const FVector Tip=Home.PlantSoil()+FVector(0.,0.,9.);
                    if(Kitchen.AddBasil(Tip))
                    {
                        Home.PickedAt=Sim.ElapsedSeconds();
                        Home.UpdateSupplies(Sim);
                        if(!bMuted) Vectra::PlayPlanter(GetWorld(),Office.Get(),Tip,true);
                    }
                }
            }
        }
        else if (Inside && PlantTarget==INDEX_NONE && !Neighborhood.Carrying() &&
                 (!Kitchen.Carrying() || (Kitchen.CarryingCan() && !Kitchen.Watering())) &&
                 Home.ChairInteract(Local,Aim,Pressed,Prompt,Status))
        {
            Handled=true;
            if (Pressed && !Prompt.IsEmpty())
                Fixture(Prompt.StartsWith(TEXT("Return")) ? TEXT("RollBack") : TEXT("Roll"),
                    Home.DeskOffset()+FVector(-87.,Walker->ChairState==WorkshopMovement::EChair::Aside ?
                        WorkshopMovement::ChairTravel-133. : -133.,13.),.28f);
            if(!Kitchen.Carrying() && (!Prompt.IsEmpty() || Home.Seats.CustomChair))
            {
                if(!Pressed && PlayerOwner->WasInputKeyJustPressed(WalkKeys.Key(EKeys::R)))
                    Home.SpinChair(bReducedMotion);
                Status=WalkKeys.Label(EKeys::B)+TEXT("   Move chair");
                if(!Home.ChairSpinning() && !Home.ChairTucked()) Status+=TEXT("    /    ")+WalkKeys.Label(EKeys::R)+TEXT("   Spin");
            }
            // Reserve the sweep before the next player movement tick.
            Walker->ChairState=Home.UpdateChair(0.f,bReducedMotion);
        }
        else if (PlantTarget!=INDEX_NONE && !Neighborhood.Carrying() &&
            (!Kitchen.Carrying() || (Kitchen.CarryingCan() && !Kitchen.Watering())))
        {
            Handled=true;
            Home.TendPlant(Kitchen,Sim,DeskPot,Walker->ChairState,Pressed,bMuted,GetWorld(),Prompt,Status);
        }
        else if (HarborRotor && !Kitchen.Carrying() && !Neighborhood.Carrying() && Inside &&
            DeskEye.Y<120. && DeskAim.X>.2 && DeskHit({20.,-71.,94.},14.,18.,232.))
        {
            Handled=true;
            if (Pressed) { bHarborOn=!bHarborOn; Fixture(TEXT("Switch"),OfficeDesk.TransformPosition({20.,-71.,94.}),.22f); }
            Prompt=bHarborOn ? TEXT("Turn desk fan off") : TEXT("Turn desk fan on");
        }
        else if (Home.MoveInReady(4) && (Kitchen.HoldingBowl() || Kitchen.HoldingMug() ||
                 ((Kitchen.BowlOnTray() || Kitchen.MugOnTray()) && !Kitchen.Carrying())) &&
            !Neighborhood.Carrying() && InReach(Vectra::FKitchen::Tray()+FVector(0.,0.,5.),14.,180.) &&
            Kitchen.Interact(Local,Aim,Pressed,bMuted,Prompt,Status,Sim,Home.MoveInReady(4)))
        {
            Handled=true;
        }
        else if (Sofa && (!Kitchen.Carrying() || (Kitchen.HoldingMug() || Kitchen.HoldingBowl())) && !Neighborhood.Carrying() && Now>=StationReadyAt)
        {
            Handled=true;
            Prompt=TEXT("Sit on sofa");
            if(!Kitchen.Carrying()) Status=WalkKeys.Key(EKeys::B).GetDisplayName().ToString()+TEXT("   Move sofa");
            if (Pressed)
            {
                // Only the eye moves. The pawn keeps its collision-safe exit
                // point in the aisle and the simulation continues normally.
                Fixture(TEXT("Fabric"),Home.SeatLocation(SeatY,56.),.19f);
                bTVFocus=Home.TVChannel()!=0 && !bReducedMotion;
                bOnSofa=true;
                Walker->SetWalking(false);
                ViewCamera->SetActorLocationAndRotation(Office->GetActorLocation()+Home.SeatLocation(SeatY,119.),
                    FRotator(-3.,Home.Seats.Yaw+(SeatY<0. ? 5. : -5.),0.));
                ViewCamera->GetCameraComponent()->SetFieldOfView(78.f);
                const float Blend=bReducedMotion ? 0.f : .56f;
                StationReadyAt=Now+Blend;
                PlayerOwner->SetViewTargetWithBlend(ViewCamera,Blend,VTBlend_EaseInOut,2.f,true);
            }
        }
        else if (!Kitchen.Carrying() && Neighborhood.Interact(Local,Aim,
            Pressed || (Neighborhood.CanPlay() && PlayerOwner->WasInputKeyJustPressed(WalkKeys.Key(EKeys::F))),Prompt,Status,Sim,
            Quick || (Neighborhood.CanPlay() && PlayerOwner->WasInputKeyJustPressed(WalkKeys.Key(EKeys::F)))))
        {
            Handled=true;
            if(Prompt.StartsWith(TEXT("Pet ")) && Neighborhood.CanPlay())
                Status=WalkKeys.Label(EKeys::F)+TEXT("   Toss felt ball  (or ")+WalkKeys.Label(EKeys::LeftShift)+TEXT("+")+WalkKeys.Label(EKeys::E)+TEXT(")");
            if (Pressed && !bMuted && !Prompt.IsEmpty())
            {
                using EFood=Vectra::EFridgeCue;
                if (Prompt.StartsWith(TEXT("Take cat food")) && Neighborhood.Carrying())
                    Vectra::PlayFridgeCue(GetWorld(),EFood::LiftTin,Office.Get());
                else if (Prompt.StartsWith(TEXT("Return cat food")) && !Neighborhood.Carrying())
                    Vectra::PlayFridgeCue(GetWorld(),EFood::ReturnTin,Office.Get());
                else if (Prompt.StartsWith(TEXT("Fill the cat bowl")) && Neighborhood.Food())
                    Vectra::PlayFridgeCue(GetWorld(),EFood::FillBowl,Office.Get());
                else if (Prompt==TEXT("Open fridge") || Prompt==TEXT("Close fridge"))
                {
                    const bool Open=Neighborhood.Open();
                    const TCHAR* Take=Open ? TEXT("Fridge0") : TEXT("Fridge1");
                    if(!Vectra::StudioMaster(Take)) Take=Open ? TEXT("Hinge") : TEXT("Latch");
                    Fixture(Take,Local+Aim*107.,.22f);
                }
            }
        }
        else if (Neighborhood.Carrying())
        {
            // A food tin can travel through the slider and gate. It cannot
            // be used as a free hand at the bench, ball or shipping carton.
            Handled=true;
            Status=TEXT("Cat food    /    Bowl beside the court");
            if (Door)
            {
                Prompt=bPatioOpen ? TEXT("Close balcony door") : TEXT("Slide balcony door open");
                if (Pressed)
                {
                    bPatioOpen=!bPatioOpen;
                    PatioSound();
                    if (!bPatioOpen) Walker->bBalconyAccess=false;
                }
            }
            else if (Court.AtGate(Local,Aim))
            {
                Prompt=Court.Prompt(Local,Aim);
                if (Pressed) Court.Use(Local,Aim);
            }
        }
        else if ((Kitchen.Carrying() || (Inside && Local.Y<215.)) &&
            (Kitchen.Interact(Local,Aim,Pressed,bMuted,Prompt,Status,Sim,Home.MoveInReady(4)) || Kitchen.Carrying()))
        {
            Handled=true;
        }
        else if (Home.AtAccentWall(Local,Aim) && BreakStarted<0.)
        {
            Status=WalkKeys.Key(EKeys::B).GetDisplayName().ToString()+TEXT("    Paint accent wall");
            Handled=true;
        }
        else if (Inside && Home.Interact(Local,Aim,Pressed,Prompt,Status,bAdvanceHour,bAdvanceDay))
        {
            Handled=true;
            // Prevent accidental rapid bed-spam skipping months and starving the cat.
            static double LastManualDaySkip=-100.;
            if (bAdvanceDay && Now-LastManualDaySkip<2.5)
            {
                bAdvanceDay=false;
                ShowToast(TEXT("Already rested — wait a moment before sleeping again!"),2.0f);
            }
            else if (bAdvanceDay) LastManualDaySkip=Now;
            if(Home.AimTV(Local,Aim))
                Status=WalkKeys.Label(EKeys::B)+TEXT("   Place TV")+(Status.IsEmpty() ? FString() : FString(TEXT("   /   "))+Status);
            if (Pressed && !Prompt.IsEmpty())
                Fixture(bAdvanceDay ? TEXT("Fabric") : bAdvanceHour ? TEXT("Key") :
                    Prompt.StartsWith(TEXT("Switch on ")) ? TEXT("Off") :
                    Prompt.StartsWith(TEXT("Switch off ")) ? TEXT("On") : TEXT("Switch"),Local+Aim*112.,.21f);
        }
        if(!Handled && !Tune && !Kitchen.Carrying() && !Neighborhood.Carrying() && Home.AimConsole(Local,Aim))
        {
            Status=WalkKeys.Label(EKeys::B)+TEXT("   Move cabinet");
            Handled=true;
        }
        if (Handled)
        {
            bRepeatUnpack=false;
            DrawStudioWalk(false);
            return;
        }
    }
    if (EmptyHands && !Break && (Local.X>108. || Court.Held()))
    {
        Prompt=Court.Prompt(Local,Aim);
        if (!Prompt.IsEmpty() || Court.Held() || Local.X>322.)
        {
            if (Pressed) Court.Use(Local,Aim);
            else if (Court.Held() && (QuickAction49==EQuick49::Practice || PlayerOwner->WasInputKeyJustPressed(WalkKeys.Key(EKeys::R)))) Court.ToggleFreeThrows();
            else if (Court.Held() && (QuickAction49==EQuick49::Round || Press54(EKeys::MouseScrollUp) ||
                PlayerOwner->WasInputKeyJustPressed(EKeys::PageUp))) Court.NextRound();
            else if (Court.Held() && (QuickAction49==EQuick49::Ball || Press54(EKeys::MouseScrollDown) ||
                PlayerOwner->WasInputKeyJustPressed(EKeys::PageDown))) Court.NextSkin();
            else if (Court.Held() && (Press54(EKeys::LeftMouseButton) ||
                PlayerOwner->WasInputKeyJustPressed(WalkKeys.Key(EKeys::SpaceBar)))) Court.Shoot(Local,Aim);
            if (Court.ModeIndex()!=0)
            {
                Status=Court.ChallengeHint();
            }
            else if (Court.Held())
            {
                Status=WalkKeys.Label(EKeys::LeftMouseButton)+TEXT("   Shoot    /    ")+WalkKeys.Label(EKeys::RightMouseButton)+TEXT("   Dribble    /    ")+WalkKeys.Label(EKeys::X)+TEXT("   Games");
            }
            else if (Court.Attempts()) Status=FString::Printf(TEXT("%sMade %d / %d shots    /    Streak %d    /    Best %d"),
                Court.LastBasketBanked() ? TEXT("Bank shot    /    ") : TEXT(""),Court.Score(),Court.Attempts(),Court.Streak(),Court.BestStreak());
            DrawStudioWalk(false);
            return;
        }
    }
    if (Break)
    {
        if (BreakStarted>=0.) Prompt=TEXT("Finish break");
        else if (Sim.Stock(Vectra::GoodCigarettes)>0) Prompt=TEXT("Take a cigarette break");
        else Status=TEXT("Pack empty    /    Cecil Pantry");
    }
    else if (Door) Prompt=bPatioOpen ? TEXT("Close balcony door") : TEXT("Slide balcony door open");
    else if (Window)
    {
        Prompt=bWindowOpen ? TEXT("Close window") : TEXT("Open window");
        const int32 Notch=FMath::RoundToInt(InstrumentSetup.Travel(bWindowOpen)*4.f);
        const int32 Direction=int32(Press54(EKeys::MouseScrollUp) || PlayerOwner->WasInputKeyJustPressed(EKeys::PageUp))-
            int32(Press54(EKeys::MouseScrollDown) || PlayerOwner->WasInputKeyJustPressed(EKeys::PageDown));
        const int32 Next=FMath::Clamp(Notch+Direction,0,4);
        if(!Pressed && Next!=Notch)
        {
            bWindowOpen=Next>0;
            InstrumentSetup.Sash=uint8(Next%4);
            Fixture(TEXT("Window"),{-192.,688.,166.},.12f,Direction>0 ? 1.14f : .96f);
            SaveProgress(true);
        }
        Status=FString::Printf(TEXT("%s   Adjust sash    /    %d%% open"),*WalkKeys.PointerLabel(),FMath::RoundToInt(100.f*InstrumentSetup.Travel(bWindowOpen)));
    }
    else if (Pack && HandlingSheet) Prompt.Reset();
    else if (Pack) Prompt=Dispatch==EDispatch::Carrying ? (WalkCertified46 ? TEXT("Pack certified card") : TEXT("Pack without stability award")) :
        Dispatch==EDispatch::Printed ? TEXT("Peel label off printer") :
        Dispatch==EDispatch::LabelInHand ? TEXT("Stick label on the box") : TEXT("Pick up sealed parcel");
    else if (Book) Prompt=TEXT("Book courier pickup");
    else if (Stage) Prompt=TEXT("Leave parcel by front door");
    else if (Tune)
    {
        const FString StationName=Vectra::RadioStationName(RadioStation);
        if (Vectra::AdjustRadioVolume(RadioRig,PlayerOwner,RadioVolume)) { MixRadio(); SavePreferences(); }
        Prompt=FString(TEXT("Tune radio    /    "))+StationName+FString::Printf(TEXT("    /    %s or +/-  %d%%"),*WalkKeys.PointerLabel(),RadioVolume*10);
        if (bMuted || MusicLevel==0) Prompt+=TEXT("   (muted)");
    }
    else if (Receiving)
    {
        if (!bCartonOpen) Prompt=TEXT("Open delivery");
        else if (NextItem>=0)
        {
            Prompt=FString(TEXT("Unpack "))+UTF8_TO_TCHAR(Sim.Catalog(NextItem).Name);
            if (NextItem==2) Prompt=FString::Printf(TEXT("Unpack tray of %d modules"),Sim.Required(2));
        }
    }
    else if (PickingUp) Prompt=TEXT("Take parts organizer");
    else if (UseMonitor) Prompt = Sim.IsRunning() ? TEXT("Watch benchmark") :
        Fault40 && AtBench ? TEXT("Review fault on Relay") :
        Sim.HasResult() && AtBench ? TEXT("Inspect test results") :
        (AtBench && Sim.Assembled() && bRigConnected) ? TEXT("Open Relay (tune & run benchmark)") :
        TEXT("Open benchmark history");
    else if (UsePC) Prompt=TEXT("Use computer");
    else if (ReturnToMat) Prompt=TEXT("Set card back on the mat");
    else if (Lift)
    {
        Prompt=!WalkCertified46 ? TEXT("Pick up card   /   Score only") : Edited40 ? TEXT("Pick up with tested settings") : TEXT("Pick up certified card");
        if (!VisitBlocksWork() && PlayerOwner->WasInputKeyJustPressed(WalkKeys.Key(EKeys::R))) { SetView(EView::Lab); Cue(Vectra::UiInstrument); return; }
    }
    else if (UseBench)
    {
        if (Kit == EKit::Carried) Prompt = TEXT("Set down organizer");
        if (Kit == EKit::AtBench) Prompt = Sim.HasResult() ? TEXT("Revise prototype") : TEXT("Assemble graphics card");
    }
    // Tap for one piece. Holding the same interaction continues at the
    // handling pace, without taking the organizer or using another station.
    const bool Continue=bRepeatUnpack && Now-UnpackAt>=.61;
    const bool Sit=UseBench && Kit==EKit::AtBench && !Lift &&
        Now>=AllowClickAt && Press54(EKeys::LeftMouseButton) && !Break && !Door && !Window && !UseMonitor;
    if(CompanyVisit && VisitBlocksWork() && (Receiving || PickingUp || UseBench || UseMonitor || Lift || ReturnToMat || Pack || Stage))
    {
        Prompt.Reset();
        Status=TEXT("Partner handling this order");
    }
    if (!Prompt.IsEmpty() && (Pressed || Continue || Sit))
    {
        const unsigned Revision = Sim.Revision();
        if (Break)
        {
            if (BreakStarted<0.)
            {
                if (!Sim.Consume(Vectra::GoodCigarettes,Revision)) return;
                BreakStarted=Now;
                CigaretteUsed=0.f;
                Breath=Puff=0.f;
                bInhaling=false;
                ExhaleAt=-10.;
            }
            else { BreakStarted=-1.; Vectra::UpdateBreak(Cigarette,nullptr,-1.,false); }
        }
        else if (Door)
        {
            bPatioOpen=!bPatioOpen;
            PatioSound();
            if (!bPatioOpen) Walker->bBalconyAccess=false;
        }
        else if (Window)
        {
            bWindowOpen=!bWindowOpen;
            InstrumentSetup.Sash=0;
            Fixture(TEXT("Window"),{-192.,688.,166.},.22f,bWindowOpen ? 1.f : .84f);
        }
        else if (Pack)
        {
            if (Dispatch==EDispatch::Carrying) Sim.PackCard(Revision);
            else if (Dispatch==EDispatch::Printed) Sim.TakeLabel(Revision);
            else if(HandlingSheet) return;
            else if (Dispatch==EDispatch::LabelInHand) Sim.ApplyLabel(Revision);
            else Sim.TakeParcel(Revision);
        }
        else if (Stage) Sim.StageBox(Revision);
        else if (Book) Sim.SchedulePickup(Revision);
        else if (Tune) TuneRadio(RadioStation+1);
        else if (Receiving)
        {
            if (!bCartonOpen)
            {
                Block48.PullAt=Sim.ElapsedSeconds();
                bCartonOpen=true;
                if (!bMuted) Vectra::PlayUnpack(GetWorld(),-1,false);
            }
            else if (NextItem>=0 && Sim.UnpackOne(Revision))
            {
                UnpackAt=Now;
                DropSound=NextItem;
                bRepeatUnpack=true;
                if (!bMuted && !bReducedMotion) Vectra::PlayUnpack(GetWorld(),NextItem,false);
            }
        }
        else if (PickingUp)
        {
            if (Sim.TakeKit(Revision) && !bMuted) Vectra::PlayUnpack(GetWorld(),4,false);
        }
        else if (UseMonitor)
        {
            const bool PreTestReady=AtBench && Sim.Assembled() && bRigConnected;
            bTestLog=!Sim.IsRunning() && !(AtBench && Sim.HasResult()) && !PreTestReady && BenchFailState==Vectra::EBenchFailReason::None;
            LogLayout=Sim.WasTested(Sim.Tier()) ? Sim.Tier() : FMath::Max(0,Sim.Tier()-1);
            SetView(EView::Test); Cue(Vectra::UiInstrument);
        }
        else if (UsePC) { SetView(EView::Desk); Cue(Vectra::UiOpen); }
        else if (ReturnToMat)
        {
            // SyncWorkshop swaps the carried card for the secured sample.
            // The player stays on foot and can reconnect the rig at the bench.
            if (Sim.ReturnCard(Revision) && !bMuted) Vectra::PlayUnpack(GetWorld(),4,true);
        }
        else if (Lift)
        {
            if(Sim.LiftCard(Revision) && Matched37) Sim.RecordTurn41(FMath::FloorToInt(Runs37.Latest.Hairpin));
        }
        else if (Kit==EKit::Carried && Sim.SetDown(Revision))
        {
            // Place the organizer without taking the player's camera.
            FitAt=-10.;
            RefreshParts(false);
            if (!bMuted) Vectra::PlayUnpack(GetWorld(),4,true);
        }
        else if (Kit==EKit::AtBench) { SetView(EView::Lab); Cue(Vectra::UiInstrument); }
        SyncWorkshop();
        return;
    }

    if (Break || Door || Window)
    {
        if (BreakStarted>=0.)
        {
            Status=bInhaling ? TEXT("Release to exhale") : CigaretteUsed>=1.f ? TEXT("Last puff") :
                TEXT("Hold ")+WalkKeys.Label(EKeys::LeftMouseButton)+TEXT(" or ")+WalkKeys.Label(EKeys::SpaceBar)+TEXT(" to inhale");
            DrawBreath(Now);
        }
        if (BreakStarted>=0. && Cigarette && !bReducedMotion)
        {
            const FVector Tip=Cigarette->GetActorTransform().TransformPosition({3.64-5.4*CigaretteUsed,0.,0.});
            // Thick canvas lines ignore alpha. Layer small translucent
            // wisps that widen and dissolve as they drift away from the tip.
            for (int I=0;I<85;++I)
            {
                const double T=I/85.;
                const double Phase=Now*1.9-T*8.;
                const FVector Point=Tip+FVector(T*(1.6+.71*FMath::Sin(Phase)),T*.64*FMath::Cos(Phase),T*8.);
                FVector2D Center;
                if (!PlayerOwner->ProjectWorldLocationToScreen(Point,Center)) break;
                const double Unit=Canvas->SizeY/1080.;
                for (int Pass=0;Pass<4;++Pass)
                {
                    const double Radius=Unit*(.9+T*6.)*(.48+Pass*.42);
                    const float Alpha=float(.082*FMath::Square(1.-T)/((1.+T*2.)*(1.+.45*Pass)));
                    DrawRect(FLinearColor(.80f,.85f,.92f,Alpha),float(Center.X-Radius),float(Center.Y-1.5*Unit),
                        float(Radius*2.),float(Unit*3.));
                }
            }
        }
    }
    else if (Sim.IsRunning())
    {
        Status=RelayStatus54;
        ShowResultUntil = Now + 9.;
    }
    else if (Dispatch==EDispatch::Carrying) Status=WalkCertified46 ? TEXT("Stability certified    /    Pack beside the PC or return to the mat") : TEXT("Score only    /    Pack or return to the mat to retest");
    else if (Dispatch==EDispatch::Packed)
    {
        const bool AtPackedBox=DeskHit({9,53,80},30.,27.,246.);
        const bool NeedLabelPrinter=!Sim.Equipment().Has(Vectra::EquipPrinter) || WaitingEquipment.Has(Vectra::EquipPrinter);
        if (AtPackedBox) Prompt=NeedLabelPrinter ? TEXT("Packed   /   Set up the printer first") : TEXT("Box packed - Orders to print label");
        Status=AtPackedBox ? WalkKeys.Label(EKeys::R)+TEXT("  Unpack card    /    Orders on PC to print label") :
            FString(TEXT("Box packed    /    Open Orders on your PC to print the label"));
        if(NeedLabelPrinter) Status=WaitingEquipment.Has(Vectra::EquipPrinter) ?
            TEXT("Install the printer beside your home PC.") : TEXT("Buy a label printer in Workshop before shipping.");
        if (!VisitBlocksWork() && AtPackedBox && PlayerOwner->WasInputKeyJustPressed(WalkKeys.Key(EKeys::R)))
        {
            if (Sim.UnpackCard(Sim.Revision()))
            {
                if (!bMuted) Vectra::PlayUnpack(GetWorld(),4,true);
                ShowToast(TEXT("Took GPU back out of the shipping box"),2.2f);
                SyncWorkshop();
                return;
            }
        }
    }
    else if (Dispatch==EDispatch::Printed) Status=PrintProgress()<1.f ? TEXT("Printing shipping label") : TEXT("Label printed    /    Take it from the printer beside the PC");
    else if (HandlingSheet) Status=Dispatch==EDispatch::Sealed ? TEXT("Pressing label onto carton") : TEXT("Peeling label");
    else if (Dispatch==EDispatch::LabelInHand) Status=TEXT("Label in hand    /    Stick it on the shipping box");
    else if (Dispatch==EDispatch::Sealed) Status=TEXT("Sealed and ready    /    Pick up the parcel on the desk");
    else if (Dispatch==EDispatch::Labelled) Status=TEXT("Parcel in hand    /    Leave it by your front door");
    else if (Dispatch==EDispatch::Staged) Status=TEXT("Pickup not booked    /    Use the parcel or Orders");
    else if (Dispatch==EDispatch::Scheduled) Status=FString::Printf(TEXT("Courier arriving in %d s"),FMath::CeilToInt32(Sim.PickupSecondsLeft()));
    else if (Sim.BuyerTesting() && (Sim.TransitSeconds()<Sim.CourierSeconds()+8. || bWalkHints))
        Status=TEXT("Delivered    /    Your buyer is trying the card");
    else if (Shipped && !Sim.AtDestination() && (Sim.TransitSeconds()<9. || bWalkHints)) Status=TEXT("Payment received    /    In transit to buyer");
    else if (Shipped && Sim.AtDestination() && !(ReadMail&8) && (Sim.TransitSeconds()<Sim.EffectiveTransitDuration()+12. || bWalkHints))
        Status=TEXT("New mail    /    Your buyer tested the card");
    else if (AtBench && (NeedsReview40 || WalkGuide40==EGuide40::Capacity || WalkGuide40==EGuide40::Score) &&
             (UseBench || UseMonitor || bWalkHints || Now<ShowResultUntil))
    {
        if(NeedsReview40) Status=Fault40 && !BenchFailDetail.IsEmpty() ? BenchFailDetail : FString(TEXT("Review the fault on Relay"));
        else if(WalkGuide40==EGuide40::Capacity) Status=TEXT("Order requires ")+GB(Sim.BoardAt(Sim.Tier()).MemoryGB)+TEXT("   /   Select the requested layout at the bench");
        else Status=FString::Printf(TEXT("Below target (%s / %s pts)   /   Retest on Relay"),*Digits(Sim.GetOrder().Lab.LastScore()),*Digits(Sim.RequiredScore()));
    }
    else if (AtBench && Sim.HasResult() && !IsSecured() && (UseBench || bWalkHints || Now<ShowResultUntil))
        Status=TEXT("Test saved    /    Fasten the cooler at the workbench");
    else if (Lift) Status=Edited40 ? FString::Printf(TEXT("Last test pays $%d net. Retest on Relay to use changes."),Runs37.Latest.Net) :
        WalkKeys.Label(EKeys::R)+(WalkCertified46 ? TEXT("    Open workbench to revise or reconnect") : TEXT("    Reopen bench to retest for stability"));
    else if (Sim.HasResult() && !Shipped && (Now<ShowResultUntil || bWalkHints))
        Status=!TuningStable ? TEXT("Review the last run on Relay") :
            Sim.MeetsSpec() ? TEXT("Test passed    /    Pick up your card from the workbench") : TEXT("Below spec    /    Revisit the workbench");
    else if (Kit==EKit::Empty && Station==EStation::Lab && !Door && !Window)
        Status=Sim.Equipment().BuildReady() ? TEXT("Order parts at Circuit Supply in your PC browser") : TEXT("Finish setup in Workshop on the home PC");
    else if (Kit==EKit::Ordered) Status=TEXT("Courier on the way to your apartment");
    else if (Kit==EKit::Delivered && Receiving && bCartonOpen)
        Status=FString::Printf(TEXT("Unpacked   %d / %d     /     Tap %s once or hold to keep unpacking"),Sim.UnpackedCount(),Sim.Pieces(),*WalkKeys.Label(EKeys::E));
    else if (Kit==EKit::Delivered && !Receiving) Status=TEXT("Delivery by the front door");
    else if (Kit==EKit::Stored && !WaitingEquipment.Mask && !PickingUp && !bCartonOpen) Status=TEXT("Collect the parts organizer from the shelf by the door");
    else if (Kit==EKit::Carried && Station!=EStation::Lab) Status=Home.BayPose().Y>220. ?
        TEXT("Take the organizer to the bedroom workbench") : TEXT("Take the organizer to the living room workbench");
    if(ShowPrinterHint)
        Status=WalkKeys.Label(EKeys::B)+TEXT("   Move label printer");
    DrawStudioWalk(Now-ArrivedAt < 12.,true);
}
void AVectraLab::CraftNotice(const FString& Label,int32 Delta,FVector2D Anchor,bool Warning)
{
    const double Now=GetWorld()->GetTimeSeconds();
    if (Now-CraftAt<.56 && Label==CraftLabel && Delta==CraftDelta) return;
    CraftLabel=Label;
    CraftDelta=Delta;
    CraftAnchor=Anchor;
    bCraftWarning=Warning;
    CraftAt=Now;
    if (Now-CraftSoundAt<.18 && !Warning) return;
    CraftSoundAt=Now;
    const int32 Marks=Mode->Simulation.CraftMarksForJob(Mode->Simulation.JobIndex());
    const int32 Depth=FMath::Clamp(Vectra::Craft::GradeCount(Marks)-1,0,2);
    Cue(Warning ? int32(Vectra::CraftRework) : (Delta>0 || Label.StartsWith(TEXT("Pad "))) ? int32(Vectra::CraftClick)+Depth : int32(Vectra::CraftFixed));
}

void AVectraLab::SetCraftStep(int32 Bit,bool Clean,const TCHAR* Label,FVector2D Point,bool Warn)
{
    if (!Mode || GuestMat()) return;
    auto& Company=Mode->Simulation;
    if (Company.GetOrder().Lab.Selection()!=Company.Tier()) return;
    const int32 Old=Company.CraftMarksForJob(Company.JobIndex());
    const int32 Next=Clean ? Old|Bit : Old&~Bit;
    if (Next!=Old && Company.SetCraft(Next,Company.Revision()))
        CraftNotice(Label,Vectra::Craft::Value(Next)-Vectra::Craft::Value(Old),Point,Warn);
    else if (Warn && !Clean) CraftNotice(Label,0,Point,true);
}

void AVectraLab::Cue(int32 Kind)
{
    if (!bMuted) Vectra::PlayStudioCue(GetWorld(),static_cast<Vectra::EStudioCue>(Kind));
}

void AVectraLab::ApplyRug(FVector Pose)
{
    Home.SetRugPose(Pose);
}

FVector AVectraLab::RugDraft() const
{
    return Home.Decorating() ? Home.CurrentRug() : FreeRug;
}

void AVectraLab::StartPlantMove(int32 Index)
{
    if(Home.Installing() || (Index!=0 && Index!=1)) return;
    Home.PreviewDecor(6,0);
    PotItem=Index;
    PotMouse={-1.,-1.};
    auto Candidate=Home.Seating();
    SeatBlock=nullptr;
    if(!Candidate.OnDesk[Index] && !WorkshopMovement::FindPotSpot(Candidate,Index))
        SeatBlock=TEXT("Make room on the desk first");
    PotPreview={Candidate.PotX[Index],Candidate.PotY[Index],WorkshopMovement::PotDeskHeight};
    Home.ShowSeats(Candidate);
}

Vectra::FLayoutPreset AVectraLab::CaptureLayout() const
{
    Vectra::FLayoutPreset Result;
    Result.Bits=Home.DecorPreview();
    Result.Layout=Home.LayoutPreview();
    Result.Seats=Home.Seating();
    Result.HasBayPose=Home.CustomBay();
    Result.Bay=Home.BayInset() && !Result.HasBayPose;
    if(Result.HasBayPose)
    {
        const FVector Pose=Home.BayPose();
        Result.BayX=Pose.X; Result.BayY=Pose.Y; Result.BayAngle=Pose.Z;
    }
    const FVector Rug=RugDraft();
    Result.Positioned=1;
    Result.RugX=Rug.X; Result.RugY=Rug.Y; Result.RugYaw=FRotator::NormalizeAxis(Rug.Z);
    return Result;
}

bool AVectraLab::StoreLayout(int32 Index)
{
    const auto Plan=CaptureLayout();
    const int Installed=Mode->Simulation.Equipment().Mask & ~WaitingEquipment.Mask;
    const auto Prior=Presets;
    if(!Presets.Store(Index,Plan,Installed))
    {
        LayoutMessage=TEXT("Finish placing your equipment before saving this layout.");
        return false;
    }
    if(!SaveProgress(true))
    {
        Presets=Prior;
        LayoutMessage=TEXT("Save failed. Your previous layout is unchanged.");
        return false;
    }
    LayoutMessage=TEXT("Layout saved. Only Apply changes the room.");
    return true;
}

bool AVectraLab::RecallLayout(int32 Index)
{
    auto Plan=CaptureLayout();
    const int Installed=Mode->Simulation.Equipment().Mask & ~WaitingEquipment.Mask;
    Home.SetBayOccupant(Walker->EyeLocation()-Office->GetActorLocation());
    if(!Presets.Recall(Index,Installed,Plan))
    {
        LayoutMessage=TEXT("Check installed equipment and clearance for new items.");
        return false;
    }
    if(!Home.StageLayout(Plan))
    {
        LayoutMessage=Home.PlacementIssue().IsEmpty() ? FString(TEXT("Keep the rug and furniture inside the room.")) : Home.PlacementIssue();
        return false;
    }
    ApplyRug(RugDraft());
    SyncWorkshop();
    LayoutMessage=TEXT("Preview ready. Apply to keep or ")+Walker->Bindings.BuildLabel(EKeys::Z)+TEXT(" to undo.");
    return true;
}

void AVectraLab::CloseArcade()
{
    Entertainment.Console.Close();
    if(bOnSofa)
    {
        PlayerOwner->bShowMouseCursor=false;
        PlayerOwner->SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
    }
    else if(View==EView::Desk)
    {
        Entertainment.Site=0;
        bDesktop=true;
    }
    if(ActiveSlot>=0) SaveProgress(true);
}

void AVectraLab::ShowToast(const FString& Message,float Duration)
{
    ToastText=Message;
    if (GetWorld()) ToastUntil=GetWorld()->GetTimeSeconds()+Duration;
}

#include "MovingDay.inl"

void AVectraLab::StartSeatMove(bool Sofa,bool Console,bool Desk)
{
    Home.PreviewDecor(Desk ? Home.DeskRow : Home.ChairRow,0);
    bMoveDesk=Desk;
    bMoveSofa=Sofa;
    bMoveConsole=Console;
    bMoveChair=!Sofa && !Console && !Desk;
    bRugMove=true;
    bRugEye=bMoveBay=false;
    RugOrbit=0.;
    RugGrip=FVector::ZeroVector;
    const auto& P=Home.Seating();
    const auto DeskAt=Home.DeskPose();
    bRugNorth=Desk ? DeskAt.GetLocation().Y>220. : bMoveChair && P.CustomChair && P.ChairY>220.;
    RugPreview=Desk ? FVector(DeskAt.GetLocation().X,DeskAt.GetLocation().Y,DeskAt.Rotator().Yaw) :
        Console ? FVector(P.ConsoleX,P.ConsoleY,P.ConsoleYaw) : Sofa ? FVector(P.X,P.Y,P.Yaw) : P.CustomChair ? FVector(P.ChairX,P.ChairY,P.ChairYaw) :
        FVector(Home.DeskOffset().X-80.5,(Home.LayoutPreview()&Home.ChairOut) ? -1. : -131.,0.);
    if(Desk)
    {
        auto Moving=P;
        Moving.CustomDesk=true;
        Moving.DeskX=RugPreview.X; Moving.DeskY=RugPreview.Y; Moving.DeskYaw=RugPreview.Z;
        Home.ShowSeats(Moving);
    }
    SeatBlock=nullptr;
}

void AVectraLab::FrameTVPreview(FVector& Position,FRotator& Facing) const
{
    // A relocated screen can be on the opposite side of the room.
    const FVector AtScreen=Home.TVLocation();
    const auto Normal=Home.OnStand() ? Home.ConsoleDelta(Home.Seating()).TransformVectorNoScale(
        FRotator(0.,20.,0.).RotateVector(FVector::RightVector)) : FRotator(0.,35.,0.).RotateVector(FVector::RightVector);
    Position=Home.SeatLocation(0.,119.);
    const auto ToScreen=AtScreen-Position;
    if(ToScreen.Size2D()<195. || (ToScreen.GetSafeNormal()|Normal)>-.32 ||
        FMath::Abs(FRotator::NormalizeAxis(ToScreen.Rotation().Yaw-Home.Seats.Yaw))>104.)
    {
        // Keep the close-up in the apartment when the sofa faces away.
        Position=AtScreen+Normal*210.;
        Position.X=FMath::Clamp(Position.X,-412.,30.);
        Position.Y=FMath::Clamp(Position.Y,-195.,197.);
        Position.Z=144.;
    }
    Facing=(AtScreen-Position).Rotation();
}

bool AVectraLab::CanMoveItem(int32 Item) const
{
    return Mode && Walker && Walker->bHasBench && Item>=1 && Item<=6 &&
        Mode->Simulation.Equipment().Has(Item) && !WaitingEquipment.Has(Item);
}

bool AVectraLab::CanMoveTools() const
{
    for(int I=1;I<=6;++I) if(CanMoveItem(I)) return true;
    return false;
}

void AVectraLab::StartToolMove(int32 Item)
{
    if(!Item)
        for(int I=1;I<=6;++I) if(CanMoveItem(I)) { Item=I; break; }
    if(Item<1 || Item>6 || (!CanMoveItem(Item) && Home.InstallingTool()!=Item)) return;
    if(!Home.Installing()) Home.PreviewDecor(Home.BenchRow,0);
    ToolItem=Item;
    ToolOffset={Home.Seating().ToolX[Item],Home.Seating().ToolY[Item]};
    bFollowTool=false;
    WorkCursor=FVector2D(-1.,-1.);
    WorkGrip=FVector2D::ZeroVector;
    WorktopWarning.Reset();
    SeatBlock=nullptr;
}

void AVectraLab::FrameWorktop(FVector& Position,FRotator& Facing) const
{
    // Stay below the roof and above the lamp. View follows both room and yaw.
    Position=Home.BayPoint({-49.,460.,223.});
    Facing=(Home.BayPoint({-4.,460.,81.})-Position).Rotation();
}

static FVector WorktopContact(const Vectra::FHomeControls& Room,int32 Item)
{
    const auto& R=WorkshopMovement::WorktopBoxes[Item];
    return Room.BayPoint(FVector((R.MinX+R.MaxX)*.5,460.+(R.MinY+R.MaxY)*.5,81.)+
        Room.ToolDelta(Room.Seats,Item));
}

bool AVectraLab::CanMovePrinter() const
{
    return Mode && !Home.Installing() && !WaitingEquipment.Has(Vectra::EquipPrinter) &&
        Mode->Simulation.Equipment().Has(Vectra::EquipPrinter) && Shipping.Printer.IsValid();
}

bool AVectraLab::AimPrinter(FVector Local,FVector Aim) const
{
    const auto Frame=Home.DeskPose();
    if(Local.X>7. || (Frame.GetLocation().Y>220. ? Local.Y<=232. : Local.Y>=220.)) return false;
    const FVector Eye=Frame.InverseTransformPosition(Local);
    const FVector Spot(Home.Seats.PrinterX,Home.Seats.PrinterY,83.);
    return FMath::LineBoxIntersection(FBox(Spot-FVector(8.,8.,8.),Spot+FVector(8.,8.,7.)),
        Eye,Eye+Frame.InverseTransformVectorNoScale(Aim)*220.,Frame.InverseTransformVectorNoScale(Aim)*220.);
}

void AVectraLab::StartPrinterMove()
{
    Home.PreviewDecor(Home.DeskRow,0);
    const auto& Desk=Home.Seating();
    PrinterPreview={Desk.PrinterX,Desk.PrinterY,83.};
    PrinterMouse=FVector2D(-1.,-1.);
    bMovePrinter=true;
    SeatBlock=nullptr;
}

void AVectraLab::FramePrinter(FVector& Position,FRotator& Facing) const
{
    const FTransform Desk=Home.DeskPose();
    Position=Desk.TransformPosition({-48.,9.,189.});
    Facing=(Desk.TransformPosition({-6.,9.,75.})-Position).Rotation();
}

void AVectraLab::InstallEquipment(int32 Item)
{
    if(Item==INDEX_NONE || WaitingEquipment.Next()!=Item) return;
    Home.InvalidatePlacementUndo54();
    WaitingEquipment.Place();
    if(bMuted) return;
    if(Item==Vectra::EquipBench || Item==Vectra::EquipPrinter)
    {
        const bool Printer=Item==Vectra::EquipPrinter;
        const FVector Local=Printer ? Home.DeskPose().TransformPosition({Home.Seats.PrinterX,Home.Seats.PrinterY,83.}) :
            Home.BayPoint({0.,460.,75.});
        Vectra::PlayInstall(GetWorld(),Office.Get(),Local,Printer);
    }
    else Vectra::PlayWorktop(GetWorld(),Office.Get(),WorktopContact(Home,Item),Item,false);
}

void AVectraLab::CloseDecor(bool Apply)
{
    const bool Install=Home.Installing();
    const int32 Item=Home.InstallingPrinter() ? int32(Vectra::EquipPrinter) : Home.InstallingTool();
    const auto Before=Home.Seats;
    const auto PriorDesk=Home.DeskTransform(Before,Home.Layout());
    if(Install && WaitingEquipment.Next()!=Item) Apply=false;
    if(Apply && PizzaState>=4 && (CanMovePrinter() || (Install && Item==Vectra::EquipPrinter)) &&
        PizzaBox.PrinterConflict46(Home.Seating().PrinterX,Home.Seating().PrinterY) &&
        (Install || Home.Seating().PrinterX!=Before.PrinterX || Home.Seating().PrinterY!=Before.PrinterY))
    {
        SeatBlock=TEXT("Keep the pizza box clear");
        ShowToast(SeatBlock,2.f);
        return;
    }
    if(Apply && !Install && !bRugMove && !bTVDecor) FreeRug=RugDraft();
    Home.EndDecor(Apply);
    if(Home.Decorating()) return;
    ToolItem=0; bFollowTool=false;
    bTVDecor=bMovePrinter=bLayoutShelf=false;
    LayoutOverwrite=PotItem=INDEX_NONE;
    bMoveDesk=bMoveConsole=bMoveSofa=bMoveChair=bMoveBay=bRugEye=bRugMove=false;
    SeatBlock=nullptr;
    const int32 Box=PendingCarton;
    PendingCarton=INDEX_NONE;
    if(Apply && Box!=INDEX_NONE) MoveInBits|=uint8(1u<<Box);
    if(Apply && Box==6) FounderProfile.Keys=1;
    if(Install && Apply) InstallEquipment(Item);
    Walker->Seats=Home.Seats;
    ApplyRug(FreeRug);
    if(Box!=INDEX_NONE) ShowCartons(MoveInBits);
    SyncWorkshop();
    PlayerOwner->SetViewTargetWithBlend(Walker,bReducedMotion ? 0.f : .23f,VTBlend_EaseInOut,2.f,true);
    Walker->SetWalking(true);
    PlayerOwner->bShowMouseCursor=false;
    PlayerOwner->SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
    bWaitPrimary54=bWaitSecondary54=true;
    AllowClickAt=GetWorld()->GetTimeSeconds()+.2;
    if (Apply && ActiveSlot>=0 && !SaveProgress(true)) return;
    if(Apply && Home.CanUndoPlacement54()) ShowToast(TEXT("Placed   /   Ctrl+Z to undo"),2.f);
    if (Box!=INDEX_NONE && Apply && MoveInBits==0x7F)
        ShowToast(TEXT("Last box unpacked. Welcome home."),3.f);
    // A batch apply makes one physical contact, never a stack of impacts.
    if(!Install && Apply && !bMuted)
        for(int I=1;I<=6;++I)
            if(CanMoveItem(I) && (Before.ToolX[I]!=Home.Seats.ToolX[I] || Before.ToolY[I]!=Home.Seats.ToolY[I]))
            {
                Vectra::PlayWorktop(GetWorld(),Office.Get(),WorktopContact(Home,I),I,true);
                return;
            }
    if(!Install && Apply && !bMuted)
    {
        const auto& After=Home.Seats;
        if(!PriorDesk.Equals(Home.DeskPose(),.001))
        {
            Vectra::PlayDeskSettle(GetWorld(),Office.Get(),Home.DeskPose().TransformPosition({0.,0.,8.}));
            return;
        }
        if(After.X!=Before.X || After.Y!=Before.Y || After.Yaw!=Before.Yaw)
        {
            Vectra::PlayFixture(GetWorld(),TEXT("WoodDrag0"),Office->GetActorLocation()+FVector(After.X,After.Y,20.),.30f);
            return;
        }
        if(After.CustomChair!=Before.CustomChair || After.ChairX!=Before.ChairX || After.ChairY!=Before.ChairY || After.ChairYaw!=Before.ChairYaw)
        {
            Vectra::PlayFixture(GetWorld(),TEXT("Roll"),Office->GetActorLocation()+FVector(After.ChairX,After.ChairY,10.),.28f);
            return;
        }
        if(After.ConsoleX!=Before.ConsoleX || After.ConsoleY!=Before.ConsoleY || After.ConsoleYaw!=Before.ConsoleYaw)
        {
            Vectra::PlayFixture(GetWorld(),TEXT("WoodSettle0"),Office->GetActorLocation()+FVector(After.ConsoleX,After.ConsoleY,12.),.34f);
            return;
        }
        for(int I=0;I<2;++I)
            if(After.OnDesk[I]!=Before.OnDesk[I] || After.PotX[I]!=Before.PotX[I] || After.PotY[I]!=Before.PotY[I])
            {
                Vectra::PlayPlanter(GetWorld(),Office.Get(),I ? Home.DeskSoil() : Home.PlantSoil(),false);
                return;
            }
    }
    if(!Apply && Box>=0 && Box<7 && !bMuted)
        Vectra::PlayFixture(GetWorld(),TEXT("BoxThud0"),Office->GetActorLocation()+Vectra::MoveInBoxSpecs[Box].Pos,.16f,.92f);
    else if(!Install || !Apply) Cue(Apply ? Vectra::UiConfirm : Vectra::UiBack);
}

#include "ControlsRoute54.inl"
#include "CastPlayback54.inl"
#include "GarageIntegration45.inl"
#include "GarageWalk44.inl"
#include "Neighborhood48.inl"
#include "Exchange48.inl"
#include "QuickMenu49.inl"

void AVectraLab::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!IsValid(Mode) || !IsValid(PlayerOwner) || !IsValid(Walker) ||
        !IsValid(ViewCamera) || !IsValid(Office) || !IsValid(Pivot)) return;
    ResolveWrite54(false);
    QuickAction49=PendingQuick49;
    PendingQuick49=EQuick49::None;
    QuickJobs49=QuickAction49==EQuick49::Jobs;
    if (!CompanyVisit) AdvanceWorkshop54();
}

void AVectraLab::AdvanceWorkshop54()
{
    TRACE_CPUPROFILER_EVENT_SCOPE(SE54_WorldUpdate);
    if (!bTitle)
    {
        UpdateApartment();
        SyncWorkshop();
        UpdateLiving48();
        if (!bSettings && ActiveSlot>=0 && PendingCarton==INDEX_NONE) SaveProgress(false);
    }
    TickLiveBenchmarkSafety();
}

void AVectraLab::DrawHUD()
{
    VECTRA_RANGE51(WorkshopFrame);
    Super::DrawHUD();
    if (!Mode || !Canvas || !PlayerOwner || !ViewCamera || !Office || !Pivot || !GEngine ||
        Canvas->SizeX <= 0 || Canvas->SizeY <= 0) { return; }
#if !UE_BUILD_SHIPPING
    // Single isolated game route only. Keep this out of normal play and timings.
    if (bAutomated && FParse::Param(FCommandLine::Get(), TEXT("VectraFilm51")))
    {
        float FilmStart51=0.f, FilmSeconds51=0.f;
        FParse::Value(FCommandLine::Get(),TEXT("FilmStart="),FilmStart51);
        FParse::Value(FCommandLine::Get(),TEXT("FilmSeconds="),FilmSeconds51);
        const double FilmOffset51=GetWorld()->GetTimeSeconds()-FilmStart51;
        if(FilmOffset51>=-0.0002 && FilmOffset51<FilmSeconds51-0.0002 && FilmSeconds51<=25.f)
        {
            static int32 Frame51=0; // automation process exits after one company
            if(Frame51==0)
            {
#if WITH_EDITOR
                const bool Reflector51=FModuleManager::Get().LoadModule(TEXT("SlateReflector"))!=nullptr;
                const auto Focus51=FSlateApplication::Get().GetUserFocusedWidget(0);
                if(Reflector51 && Focus51.IsValid() && GLog)
                {
                    const FString Nav51=FString::Printf(TEXT("Slate.Navigation.Simulate Widget=0x%p Navigation=4 Genesis=0"),static_cast<const void*>(Focus51.Get()));
                    IConsoleManager::Get().ProcessUserConsoleInput(*Nav51,*GLog,GetWorld());
                }
                UE_LOG(LogTemp,Display,TEXT("STUDIO51 reflector=%d simulator=%d focus=%s"),int(Reflector51),
                    int(IConsoleManager::Get().FindConsoleObject(TEXT("Slate.Navigation.Simulate"))!=nullptr),
                    Focus51.IsValid()?*Focus51->GetType().ToString():TEXT("none"));
#endif
                UE_LOG(LogTemp,Display,TEXT("STUDIO51 viewport=%dx%d t=%.4f"),Canvas->SizeX, Canvas->SizeY, GetWorld()->GetTimeSeconds());
            }
#if ENABLE_VISUAL_LOG
            if(Walker && Frame51%15==0)
            {
                UE_VLOG(Walker,LogTemp,Log,TEXT("SE51 frame=%d view=%d"),Frame51,int(View));
                UE_VLOG_LOCATION(Walker,LogTemp,Log,Walker->GetActorLocation(),8.f,FColor::Green,TEXT("Founder %d"),Frame51);
            }
#endif
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("StudioFrames")/FString::Printf(TEXT("Frame%07d.png"),Frame51++),false,false);
        }
    }
#endif
    if(!Walker) return;
    PrepareControls54();
    // Admission screens still use Canvas in the private visit path.
    if(CompanyVisit)
    {
        if(TickVisit()) return;
        AdvanceWorkshop54();
    }
    if(KeyPickupAt>=0. && (bSaveFailed || bSettings || Home.Decorating() || View!=EView::Walk))
    {
        KeyPickupAt=-1.;
        ArrivalKeys.Show(false);
        CarryHands.Hide();
    }
    if(OpenMovingBox!=INDEX_NONE && (bSaveFailed || bTitle || bSettings || View!=EView::Walk || Home.Decorating()))
        FoldCarton();
    if (bTitle || bSettings || View!=EView::Lab || bBenchGuide) ShowBenchTool(0,{});
    if ((bTitle || bSettings || Home.Decorating() || View!=EView::Walk) && Phone3D.Actor && !Phone3D.Actor->IsHidden())
    {
        Phone3D.Actor->SetActorHiddenInGame(true);
        Phone3D.Raise=0.f;
    }
    RefreshVisualStage();
    UpdateFans();
    UpdateFloorMix45();
    if(bTitle) Environment.Stop();
    else if(bSettings) Environment.Suspend();
    else if(bAtGarage44 && Mode && (!bAutomated || bRouteAudio))
    {
        Environment.Audible46=uint8(Environment.All46 & ~(bRoomTone46 ? 0 : Environment.RoomTone46));
        const FVector Here=Walker->EyeLocation()-AWorkshopPawn::GarageOrigin44();
        const auto& Company=Mode->Simulation;
        const auto Sam=Vectra::FGarageLife48::GiveWay(Vectra::FGarageLife48::Sample(
            Company.Line45(),Company.ElapsedSeconds(),bReducedMotion),Here.X,Here.Y,Walker->GarageCart45);
        Environment.UpdateGarage(GetWorld(),AWorkshopPawn::GarageOrigin44(),Company,bMuted,Mode->bCompanyPaused,
                                 FVector(Sam.X,Sam.Y,109.),Walker->GarageSlide49);
    }
    Monitor54();
    MixRadio();
    if(!bAutomated || bRouteAudio) Vectra::UpdateBreakAudio(GetWorld(),!bTitle && !bSettings && !bMuted && BreakStarted>=0.,bInhaling,bInhaling ? Breath : Puff);
    const double Clock=GetWorld()->GetTimeSeconds();
    const bool WalkEscape=PlayerOwner->WasInputKeyJustPressed(EKeys::Escape);
    UpdateGarageRoute49();
    if(CoopBot.Dialogue.bChatOpen || bBotChatEscConsumed || bChatCursor54)
    {
        const bool Open54=CoopBot.Dialogue.bChatOpen;
        if(bChatCursor54!=Open54)
        {
            bChatCursor54=Open54;
            Walker->SetWalking(!Open54 && !bSettings && !bTitle && View==EView::Walk && !bPhoneOpen && !bOnSofa);
            PlayerOwner->bShowMouseCursor=Open54;
            if(Open54) PlayerOwner->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false));
            else PlayerOwner->SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
        }
        if(Open54) DrawWalk();
        return;
    }
    if(QuickMenu49()) return;
    if(LocalBoard48()) { Subtitles54(); return; }
    if(ReturnJob45!=INDEX_NONE)
    {
        if(bTitle || bSettings || bAtGarage44 || View!=EView::Walk ||
            (!bAutomated && !FSlateApplication::Get().IsActive()) || PlayerOwner->WasInputKeyJustPressed(EKeys::F10))
            ResetReturn45();
        else {DrawWalk(); return;}
    }
    if(bAtGarage44 && !bTitle && !bSettings)
    {
        if(View==EView::Walk && GaragePreview45!=INDEX_NONE) {WalkGarage44(); return;}
        if(PlayerOwner->WasInputKeyJustPressed(EKeys::F10)) {ToggleSettings(); return;}
        if(View==EView::Walk)
        {
            if(WalkEscape) ToggleSettings(); else { WalkGarage44(); Subtitles54(); }
            if(bSaveFailed) Vectra::ShowSaveIssue45(Canvas);
            return;
        }
        if(View==EView::Desk && WalkEscape) {SetView(EView::Walk);return;}
    }
    if(!bTitle && !bSettings && View==EView::Walk && !Home.Decorating())
    {
        if(OpenMovingBox!=INDEX_NONE)
        {
            if(WalkEscape) {FoldCarton();return;}
            if(PlayerOwner->WasInputKeyJustPressed(Walker->Bindings.Key(EKeys::B)))
            {
                const int32 Box=OpenMovingBox;
                FoldCarton();
                if(Box!=4 && Box!=5) UnpackAndPlace(Box);
                return;
            }
            if(PlayerOwner->WasInputKeyJustPressed(EKeys::F10) || PlayerOwner->WasInputKeyJustPressed(Walker->Bindings.Key(EKeys::F8)) ||
               (PlayerOwner->WasInputKeyJustPressed(Walker->Bindings.Key(EKeys::Q)))) FoldCarton();
        }
        if(bPhoneOpen)
        {
            if(PlayerOwner->WasInputKeyJustPressed(EKeys::F10))
            {
                // Settings bypasses DrawWalk and its normal phone close handler.
                // Release the studio even if the player never returns to Walk.
                Phone3D.CallPlaying=0;
                Phone3D.Calls=false;
                Phone3D.ResetJules();
                JulesBehavior.Reset();
                bPhoneOpen=bPhoneCursor=false;
                Walker->SetWalking(true);
                PlayerOwner->bShowMouseCursor=false;
                PlayerOwner->SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
            }
            else {DrawWalk();return;}
        }
    }
    const bool CameraAllowed=!bEntry36 && !bTitle && !bSettings && View==EView::Walk && !bOnSofa && !Home.Decorating() &&
        !Entertainment.Console.IsOpen() && !Kitchen.Carrying() && !Neighborhood.Carrying() && !Court.Held() &&
        SpinPlace!=1 && !WaitingEquipment.Held && !bCartonOpen && !bSaveFailed && BreakStarted<0. &&
        Mode->Simulation.Kit()!=Vectra::EKit::Carried &&
        Mode->Simulation.Dispatch()!=Vectra::EDispatch::Carrying &&
        Mode->Simulation.Dispatch()!=Vectra::EDispatch::Labelled &&
        Mode->Simulation.Dispatch()!=Vectra::EDispatch::LabelInHand;
    if(HandleInstruments(CameraAllowed && !Entertainment.CameraActive)) return;
    const int32 OldPhotoCount=Entertainment.PhotoCount;
    const bool CameraHandled=Vectra::AfterHours::Camera(Entertainment,Canvas,PlayerOwner,CameraAllowed,Clock,Office.Get(),ActiveSlot,Vectra::WorldTime(Mode->Simulation.ElapsedSeconds()),bReducedMotion,(MoveInBits&32)!=0,
        Walker->Bindings,QuickAction49==EQuick49::Camera,QuickAction49==EQuick49::Album);
    if(Entertainment.CameraRoll && Entertainment.CameraRoll->Changed)
    {
        Entertainment.CameraRoll->Changed=false;
        if(ActiveSlot>=0 && !SaveProgress(true))
            Entertainment.CameraRoll->Notice(TEXT("Company save failed. Keep the game open to retry."),Clock);
    }
    if(Walker)
    {
        Walker->bUsingCamera=Entertainment.CameraActive;
        Walker->bInAlbum=Entertainment.CameraActive && Entertainment.CameraRoll &&
            (Entertainment.CameraRoll->Lens.Reviewing || Entertainment.CameraRoll->Scope.Active);
    }
    if(!bMuted && IsValid(Walker.Get()) && Entertainment.PhotoCount>OldPhotoCount)
    {
        static const TCHAR* const Shutter[]={TEXT("ShutterA"),TEXT("ShutterB"),TEXT("ShutterC")};
        Vectra::PlayFixture(GetWorld(),Shutter[OldPhotoCount%3],Walker->EyeLocation(),.18f);
    }
    if(CameraHandled) return;
    // Escape backs out of the topmost activity. Only a local interaction
    // can start work at a station. No exit path moves the walking pawn.
    const bool SettingsKey=!GuestMat() && PlayerOwner->WasInputKeyJustPressed(EKeys::F10);
    if (bSettings && bSettingsKeys && Walker->Bindings.Waiting() &&
        (SettingsKey || PlayerOwner->WasInputKeyJustPressed(EKeys::Escape) ||
         (!bAutomated && !FSlateApplication::Get().IsActive())))
    {
        Walker->Bindings.Cancel();
        return;
    }
    if(!bTitle && !bSettings && Entertainment.Console.IsOpen() && PlayerOwner->WasInputKeyJustPressed(EKeys::Escape))
    {
        Entertainment.Console.Back();
        if(!Entertainment.Console.IsOpen()) CloseArcade();
        Cue(Vectra::UiBack);
        return;
    }
    if (!bTitle && !bSettings && bOnSofa && !Entertainment.Console.IsOpen() && (PlayerOwner->WasInputKeyJustPressed(EKeys::Escape) ||
        (PlayerOwner->WasInputKeyJustPressed(Walker->Bindings.Key(EKeys::E)) &&
            !(Home.TVChannel()==4 && QuizChord(*PlayerOwner,Walker->Bindings.Key(EKeys::E))))))
    {
        bOnSofa=false;
        const float Blend=(bReducedMotion || Clock<StationReadyAt) ? 0.f : .4f;
        StationReadyAt=Clock+Blend;
        Walker->SetWalking(true);
        PlayerOwner->SetViewTargetWithBlend(Walker,Blend,VTBlend_EaseInOut,2.f,true);
        return;
    }
    if(!bTitle && !bSettings && !bEntry36 && View==EView::Walk && !bOnSofa &&
       !Home.Decorating() && !VisitBlocksWork() && !bSaveFailed && !bPhoneOpen && !bInspectWeather &&
       BreakStarted<0. && !Neighborhood.Carrying() && !Kitchen.Carrying() && !Court.Held() &&
       !WaitingEquipment.Held && !bCartonOpen && OpenMovingBox==INDEX_NONE && SpinPlace!=1 &&
       Mode->Simulation.Kit()!=Vectra::EKit::Carried && !SlidingRail && PizzaState!=3 && KeyPickupAt<0. &&
       Mode->Simulation.Dispatch()!=Vectra::EDispatch::Carrying &&
       Mode->Simulation.Dispatch()!=Vectra::EDispatch::Labelled &&
       Mode->Simulation.Dispatch()!=Vectra::EDispatch::LabelInHand && Undo54())
    {
        if(Home.BeginPlacementUndo54(Walker->EyeLocation()-Office->GetActorLocation(),FreeRug))
        {
            CloseDecor(true);
            if(Home.Decorating()) CloseDecor(false);
            else if(!bSaveFailed) ShowToast(TEXT("Placement undone"),2.f);
        }
        else ShowToast(Home.PlacementIssue().IsEmpty() ? FString(TEXT("No placement to undo")) : Home.PlacementIssue(),2.f);
        return;
    }
    const bool DecorKey=!bEntry36 && !bTitle && !bSettings && !bPhoneOpen && View==EView::Walk &&
        (QuickAction49==EQuick49::Decor || PlayerOwner->WasInputKeyJustPressed(Walker->Bindings.Key(EKeys::B)));
    const int32 BoxItem=WaitingEquipment.Next();
    const bool WorkItem=BoxItem>Vectra::EquipBench && BoxItem<Vectra::EquipPrinter && Walker && Walker->bHasBench;
    const bool FromBox=DecorKey && (BoxItem==Vectra::EquipBench || BoxItem==Vectra::EquipPrinter || WorkItem);
    const bool PaintWall=!bEntry36 && !FromBox && !bTitle && !bSettings && View==EView::Walk && Walker &&
        DecorKey &&
        Home.AtAccentWall(Walker->EyeLocation()-Office->GetActorLocation(),PlayerOwner->GetControlRotation().Vector());
    if (!bEntry36 && !bTitle && !bSettings && View==EView::Walk && !bOnSofa)
    {
        if (Home.Decorating())
        {
            // A local binding always wins over the legacy B-to-close shortcut.
            const bool ToggleOff=DecorKey && Walker->Bindings.Key(EKeys::B)==EKeys::B &&
                !Walker->Bindings.BuildUses(EKeys::B);
            if(WalkEscape && bLayoutShelf && LayoutOverwrite!=INDEX_NONE)
            {
                LayoutOverwrite=INDEX_NONE;
                LayoutMessage.Reset();
                Cue(Vectra::UiBack);
                return;
            }
            if(SettingsKey) { ToggleSettings(); return; }
            if((Home.Installing() || PendingCarton!=INDEX_NONE) && (ToggleOff || SettingsKey || PlayerOwner->WasInputKeyJustPressed(EKeys::Escape)))
            {
                CloseDecor(false);
                return;
            }
            if((bLayoutShelf || PotItem!=INDEX_NONE) && PlayerOwner->WasInputKeyJustPressed(EKeys::Escape))
            {
                bLayoutShelf=false;
                LayoutOverwrite=PotItem=INDEX_NONE;
                SeatBlock=nullptr;
                Home.ShowSeats(Home.Seating());
                Cue(Vectra::UiBack);
                return;
            }
            if (ToolItem && PlayerOwner->WasInputKeyJustPressed(EKeys::Escape))
            {
                ToolItem=0; bFollowTool=false;
                SyncWorkshop();
                Cue(Vectra::UiBack);
                return;
            }
            if (bMovePrinter && PlayerOwner->WasInputKeyJustPressed(EKeys::Escape))
            {
                bMovePrinter=false;
                SeatBlock=nullptr;
                SyncWorkshop();
                Cue(Vectra::UiBack);
                return;
            }
            if (bRugMove && PlayerOwner->WasInputKeyJustPressed(EKeys::Escape))
            {
                Home.bFloatingBay=false;
                if(bMoveDesk || bMoveConsole || bMoveSofa || bMoveChair) Home.ShowSeats(Home.Seating());
                bMoveDesk=bMoveConsole=bMoveChair=bMoveSofa=bMoveBay=bRugMove=bRugEye=false;
                ApplyRug(RugDraft());
                SyncWorkshop();
                Cue(Vectra::UiBack);
                return;
            }
            if (ToggleOff || SettingsKey || PlayerOwner->WasInputKeyJustPressed(EKeys::Escape))
            {
                CloseDecor(false); return;
            }
            FVector Position; FRotator Facing;
            Home.DecorCamera(Position,Facing);
            if (ToolItem) FrameWorktop(Position,Facing);
            else if (bMovePrinter || PotItem!=INDEX_NONE) FramePrinter(Position,Facing);
            else if (bTVDecor) FrameTVPreview(Position,Facing);
            else if (bRugMove)
            {
                // A raised monitor and lamp project past the edge of the rug view.
                // Bias the overview toward the usable bay, keeping a fixed origin
                // throughout the drag so the surface never moves under the pointer.
                // Keep the overhead lens below the living-room pendant (239.55 cm).
                // Offset the cabinet view toward the TV wall to clear the tool card.
                const FVector Focus(bMoveDesk ? -105. : bMoveBay ? -117. : bMoveSofa ? -232. : bMoveConsole ? -132. : -184.,
                    bRugNorth ? 462. : bMoveConsole ? -54. : 0.,0.);
                Position=Focus-FRotator(0.,RugOrbit,0.).Vector()*40.+FVector(0.,0.,233.);
                Facing=(Focus-Position).Rotation();
                if (bRugEye)
                {
                    Position=Walker->EyeLocation()-Office->GetActorLocation();
                    Facing=PlayerOwner->GetControlRotation();
                    Facing.Pitch=FMath::Min(-32.,FRotator::NormalizeAxis(Facing.Pitch));
                    Facing.Yaw+=RugOrbit;
                }
            }
            else ApplyRug(RugDraft());
            if (!Home.Painting())
            {
                const double Aspect=double(Canvas->SizeX)/Canvas->SizeY;
                const bool ReviewSeats=!bRugMove && Home.SeatsChanged() && Home.DecorRow()==Home.ChairRow;
                const float Lens=ToolItem ? float(FMath::RadiansToDegrees(2.*FMath::Atan(.88*FMath::Max(1.,Aspect/1.77)))) : (bMovePrinter || PotItem!=INDEX_NONE) ? float(FMath::RadiansToDegrees(2.*FMath::Atan(.92*FMath::Max(1.,Aspect/1.77)))) : bTVDecor ? 57.f : (bRugMove && !bRugEye) || ReviewSeats ?
                    float(FMath::RadiansToDegrees(2.*FMath::Atan((bMoveBay || bMoveDesk || bMoveConsole || bMoveSofa || bMoveChair ? 1.24 : 1.12)*FMath::Max(1.4,Aspect)))) : 76.f;
                if (ViewCamera->GetCameraComponent()->FieldOfView!=Lens) ViewCamera->GetCameraComponent()->SetFieldOfView(Lens);
            }
            ViewCamera->SetActorLocationAndRotation(Office->GetActorLocation()+Position,Facing);
        }
        else if (!VisitBlocksWork() && SpinPlace!=1 && !SlidingRail && !bInspectWeather && !bSaveFailed &&
                 PizzaState!=3 && KeyPickupAt<0. && (!WaitingEquipment.Held || FromBox) && (DecorKey || PaintWall) && Walker->EyeLocation().X-Office->GetActorLocation().X<60. &&
                 BreakStarted<0. && !Neighborhood.Carrying() && !Kitchen.Carrying() && !Court.Held() &&
                 Mode->Simulation.Kit()!=Vectra::EKit::Carried &&
                 Mode->Simulation.Dispatch()!=Vectra::EDispatch::Carrying &&
                 Mode->Simulation.Dispatch()!=Vectra::EDispatch::Labelled &&
                 Mode->Simulation.Dispatch()!=Vectra::EDispatch::LabelInHand &&
                 (FromBox ? Home.BeginInstall(Walker->EyeLocation()-Office->GetActorLocation(),BoxItem==Vectra::EquipPrinter,WorkItem ? BoxItem : 0) :
                    Home.BeginDecor(PaintWall)))
        {
            Walker->SetWalking(false);
            const FVector AtHome=Walker->EyeLocation()-Office->GetActorLocation();
            Home.SetBayOccupant(AtHome);
            bTVDecor=false;
            if(FromBox)
            {
                if(WorkItem) StartToolMove(BoxItem);
                else if(Home.InstallingPrinter()) StartPrinterMove();
                else
                {
                    bMoveBay=bRugMove=true;
                    bRugEye=false;
                    RugOrbit=0.;
                    RugGrip=FVector::ZeroVector;
                    RugMouse=FVector2D(-1.,-1.);
                    RugPreview=Home.BayPose();
                    bRugNorth=RugPreview.Y>220.;
                    SeatBlock=Home.LiveRoomIssue(Home.Seating(),Home.LayoutPreview(),RugPreview,true,&AtHome);
                }
                SyncWorkshop();
            }
            else if(!PaintWall)
            {
                double Side=0.;
                const FVector Direction=PlayerOwner->GetControlRotation().Vector();
                const int32 Pick=Home.AimPlant(AtHome,Direction);
                if(Pick!=INDEX_NONE) StartPlantMove(Pick);
                else if(CanMovePrinter() && AimPrinter(AtHome,Direction)) StartPrinterMove();
                else if(Home.AimTV(AtHome,Direction)) bTVDecor=true;
                else if(Home.AimSofa(AtHome,Direction,Side)) StartSeatMove(true);
                else if(Home.AimChair(AtHome,Direction)) StartSeatMove(false);
                else if(Home.AimConsole(AtHome,Direction)) StartSeatMove(false,true);
                else if(Home.AimDesk(AtHome,Direction)) StartSeatMove(false,false,true);
                if(bMoveDesk || bMoveConsole || bMoveChair || bMoveSofa) RugMouse=FVector2D(-1.,-1.);
            }
            Home.BeginRug(FreeRug);
            bRepeatUnpack=false;
            FVector Position; FRotator Facing;
            if(ToolItem) FrameWorktop(Position,Facing);
            else if(bMovePrinter || PotItem!=INDEX_NONE) FramePrinter(Position,Facing);
            else if(bTVDecor) FrameTVPreview(Position,Facing);
            else Home.DecorCamera(Position,Facing);
            ViewCamera->SetActorLocationAndRotation(Office->GetActorLocation()+Position,Facing);
            const double Ratio=double(Canvas->SizeX)/Canvas->SizeY;
            ViewCamera->GetCameraComponent()->SetFieldOfView(ToolItem ? float(FMath::RadiansToDegrees(2.*FMath::Atan(.88*FMath::Max(1.,Ratio/1.77)))) : (bMovePrinter || PotItem!=INDEX_NONE) ? float(FMath::RadiansToDegrees(2.*FMath::Atan(.92*FMath::Max(1.,Ratio/1.77)))) : bTVDecor ? 57.f : Home.Painting() ?
                float(2.*FMath::RadiansToDegrees(FMath::Atan(.79*FMath::Max(16./9.,Ratio)))) : 76.f);
            PlayerOwner->SetViewTargetWithBlend(ViewCamera,bReducedMotion ? 0.f : .25f,VTBlend_EaseInOut,2.f,true);
            PlayerOwner->bShowMouseCursor=true;
            FInputModeGameAndUI Input;
            Input.SetHideCursorDuringCapture(false);
            Input.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
            PlayerOwner->SetInputMode(Input);
            AllowClickAt=Clock+.18;
            if(!FromBox) Cue(Vectra::UiOpen);
            return;
        }
    }
    if ((SettingsKey || PlayerOwner->WasInputKeyJustPressed(EKeys::Escape)) &&
        Confirmation!=EPrompt::None)
    {
        Ask(EPrompt::None);
        return;
    }
    if (bTitle && (SettingsKey || (bSettings && PlayerOwner->WasInputKeyJustPressed(EKeys::Escape))))
    {
        ToggleSettings();
        return;
    }
    if(!bSettings && !bTitle && WalkEscape && View==EView::Test)
    {
        if(bTestLog) { bTestLog=false; return; }
        if(RelayPanel39.Page) { RelayPanel39={}; return; }
        if(bRelayGuide46) { bRelayGuide46=false; return; }
    }
    if(!bSettings && !bTitle && WalkEscape && View==EView::Lab && !bBenchGuide &&
       (bHoldingPart || bPartLatched || bDragging || bToolHeld || Gesture40.Peeling || Service41.Active()))
    {
        bHoldingPart=bPartLatched=bDropPart=bDragging=bToolHeld=bBenchKeyTool=bBenchKeyPart=bDriverPicked=false;
        ToolCharge=0.f; Gesture40={}; Service41={}; bReflowHeatActive=false;
        bWaitPrimary54=true;
        Vectra::SetDriverAtRest(Office,true);
        Cue(Vectra::UiBack);
        return;
    }
    if (bSettings && bSettingsKeys && Walker->Bindings.bReference && WalkEscape)
    { Walker->Bindings.bReference=false; return; }
    if (!bSettings && bBenchGuide && View==EView::Lab && PlayerOwner->WasInputKeyJustPressed(EKeys::Escape)) { bBenchGuide=false; return; }
    if (!bSettings && (bWorkshopApp || bSpinApp || bServiceDesk41 || CompanyPage42>=0) && View==EView::Desk && PlayerOwner->WasInputKeyJustPressed(EKeys::Escape))
    {
        CompanyPage42=INDEX_NONE; bServiceDesk41=false; bSpinApp=bWorkshopApp=false;
        SpinQuote=0;
        bDesktop=true;
        Cue(Vectra::UiBack);
        return;
    }
    if (!bSettings && bAlbum39 && View==EView::Desk && PlayerOwner->WasInputKeyJustPressed(EKeys::Escape))
    {
        bAlbum39=false; Cue(Vectra::UiBack); return;
    }
    if (!bSettings && VenturePage>=0 && View==EView::Desk && PlayerOwner->WasInputKeyJustPressed(EKeys::Escape))
    {
        VenturePage=-1; Cue(Vectra::UiBack); return;
    }
    if (!bSettings && bBrandView && View==EView::Desk && PlayerOwner->WasInputKeyJustPressed(EKeys::Escape))
    {
        bBrandView=false;
        Cue(Vectra::UiBack);
        return;
    }
    if (!bTitle && (SettingsKey || (!bBotChatEscConsumed && PlayerOwner->WasInputKeyJustPressed(EKeys::Escape))))
    {
        if (bSettings || SettingsKey || View==EView::Walk) ToggleSettings();
        else if (View==EView::Desk && !bSettings)
        {
            if (bMailOpen) { bMailOpen=false; Cue(Vectra::UiBack); }
            else if (!bDesktop)
            {
                bDesktop=true;
                bMarketTab=bSupplierTab=bOrdersTab=bMailOpen=bHouseholdShop=false; CompanyPage42=INDEX_NONE; bServiceDesk41=false; bSpinApp=bWorkshopApp=false;
                Entertainment.Site=0;
                Entertainment.bPlaying=false;
                Cue(Vectra::UiBack);
            }
            else SetView(EView::Walk);
        }
        else SetView(EView::Walk);
        return;
    }
    if (!bAutomated && !FSlateApplication::Get().IsActive())
    {
        Entertainment.Console.CancelCharge();
        bMusicDrag=bSpeedDrag=bRepeatUnpack=false;
        AudioDrag=INDEX_NONE;
        bHoldingPart=bDropPart=bPartLatched=bDragging=bToolHeld=false;
        ToolCharge=0.f; Gesture40={}; Service41={};
    }
    if (!bTitle && !Home.Decorating() && (View==EView::Walk || Clock<StationReadyAt))
    {
        DrawRigDisplay();
        RefreshMonitorScreen(false);
    }
    // Wall time measures the real renderer, independent of the simulated card.
    const double FrameClock=FPlatformTime::Seconds();
    if(Graphics.AppliedReflex && FrameClock>=NextReflexCheck)
    {
        Graphics.VerifyReflex();
        NextReflexCheck=FrameClock+.5;
    }
    if(!Graphics.bShowFPS || bTitle || bSettings)
    {
        FPSStart=FrameClock; FPSCount=MeasuredFPS=0;
    }
    else
    {
        ++FPSCount;
        if(FrameClock-FPSStart>=.5)
        {
            MeasuredFPS=FMath::RoundToInt(FPSCount/(FrameClock-FPSStart));
            FPSCount=0; FPSStart=FrameClock;
        }
        if(MeasuredFPS>0 && (View!=EView::Walk || Home.Decorating() || Clock<StationReadyAt)) Vectra::DrawGameFPS(Canvas,MeasuredFPS);
    }
    if (!bEntry36 && !bTitle && !bSettings && View==EView::Walk && !Home.Decorating() && !bSaveFailed && !Entertainment.Console.IsOpen()) { DrawWalk(); if(bJobMessage54) Subtitles54(); return; }
    if (!bTitle && !bSettings && Clock<StationReadyAt) return;
    const float Scale = FMath::Min(Canvas->SizeX/1600.f, Canvas->SizeY/900.f);
    const float Left = (Canvas->SizeX - 1600.f*Scale)*0.5f;
    const float Top = (Canvas->SizeY - 900.f*Scale)*0.5f;
    using namespace VectraUI;
    const FLinearColor Lime=Signal, White=ReadoutWhite, Ink=Graphite;
    bool bAcceptKeys=!WaitingForMat();
    const auto Pressed = [this,&bAcceptKeys](const FKey& K)
    {
        const bool InLab=!bTitle && !bSettings && View==EView::Lab;
        if(!bAcceptKeys) return false;
        if(bSettings || bTitle) return Press54(K);
        if(Undo54() && (Home.Decorating() || InLab)) return K==(InLab ? EKeys::U : EKeys::Z);
        if(InLab && bBenchGuide && K!=EKeys::H && K!=EKeys::LeftMouseButton) return false;
        if(K.IsMouseButton() || K==EKeys::MouseScrollUp || K==EKeys::MouseScrollDown || K==EKeys::Tab) return Press54(K);
        if(View==EView::Test && !bTestLog && (K==EKeys::SpaceBar || K==EKeys::M)) return RelayInput54.Pressed(K);
        const auto& Map54=Walker->Bindings;
        const FKey& Bound54=InLab ? Map54.Bench(K) : Home.Decorating() ? Map54.Build(K) :
            View==EView::Test ? Map54.Monitor(K) : K;
        if(bAssistPointer54 && (Bound54==EKeys::Home || Bound54==EKeys::End || Bound54==EKeys::Left ||
           Bound54==EKeys::Right || Bound54==EKeys::Up || Bound54==EKeys::Down)) return false;
        return PlayerOwner->WasInputKeyJustPressed(Bound54);
    };
    float MX=0, MY=0;
    bool Mouse = PlayerOwner->GetMousePosition(MX,MY);
    if (!Mouse && FSlateApplication::IsInitialized() && GetWorld() && GetWorld()->GetGameViewport())
    {
        if (auto Widget = GetWorld()->GetGameViewport()->GetGameViewportWidget())
        {
            const auto& Geometry = Widget->GetCachedGeometry();
            const FVector2D Local = Geometry.AbsoluteToLocal(FSlateApplication::Get().GetCursorPos());
            const FVector2D Size = Geometry.GetLocalSize();
            if (Size.X > 0. && Size.Y > 0. && Local.X >= 0. && Local.Y >= 0. && Local.X <= Size.X && Local.Y <= Size.Y)
            {
                MX = float(Local.X * double(Canvas->SizeX) / Size.X);
                MY = float(Local.Y * double(Canvas->SizeY) / Size.Y);
                Mouse = true;
            }
        }
    }
    if(bAssistPointer54) { Mouse=true; MX=AssistCoords54.X; MY=AssistCoords54.Y; }
    MX = (MX - Left)/Scale;
    MY = (MY - Top)/Scale;
    bool Click = Mouse && Pressed(EKeys::LeftMouseButton);
#if !UE_BUILD_SHIPPING
    if (bTestPointer)
    {
        Mouse=true; MX=TestPointer.X; MY=TestPointer.Y; Click=bTestPress;
        bTestPress=false;
    }
#endif
    Click = Click && GetWorld()->GetTimeSeconds() >= AllowClickAt;
#if !UE_BUILD_SHIPPING
    if(bAutomated && (Click || Pressed(EKeys::Enter)) && FParse::Param(FCommandLine::Get(),TEXT("VectraBuyer52")))
    {
        UE_LOG(LogTemp,Display,TEXT("STUDIO51 BUYER54 Canvas click=%d enter=%d hud=%.1f,%.1f mail=%d row=%d job=%d"),
            int(Click),int(Pressed(EKeys::Enter)),MX,MY,int(bMailOpen),InboxRow,Mode->Simulation.JobIndex());
    }
#endif
    const auto Over = [&](float X,float Y,float W,float H){
        return Mouse && MX>=X && MX<X+W && MY>=Y && MY<Y+H;
    };
    const auto Box = [&](float X,float Y,float W,float H,FLinearColor C){
        DrawRect(C,Left+X*Scale,Top+Y*Scale,W*Scale,H*Scale);
    };
    // Smooth anti-aliased rounded corners via a single translucent triangle fan,
    // flushed immediately to preserve exact painter's order with DrawRect/Text.
    const auto Round = [&](float X,float Y,float W,float H,float Radius,FLinearColor C)
    {
        const float Clamped=FMath::Min3(Radius, W*.5f, H*.5f)*Scale;
        if (Clamped < 1.f) { Box(X,Y,W,H,C); return; }
        VectraUI::FCanvasFill Shape(160);
        Shape.SoftRect(Left+X*Scale,Top+Y*Scale,W*Scale,H*Scale,Clamped,C);
        Shape.Flush(Canvas);
    };
    const auto Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
    const auto Text = [&](const FString& S,float X,float Y,float H,FLinearColor C,float Align=0.f,bool Bold=false,float MaxW=0.f)
    {
        FSlateFontInfo Font=VectraUI::TextFace(Scale,H,Bold);
        FVector2D Size=Measure->Measure(S,Font);
        if (MaxW > 0 && Size.X>MaxW*Scale)
        {
            Font.Size=FMath::Max(7.f,FMath::FloorToFloat(Font.Size*MaxW*Scale/float(Size.X)));
            Size=Measure->Measure(S,Font);
        }
        const FVector2D Origin(FMath::RoundToDouble(Left+X*Scale-Align*Size.X),FMath::RoundToDouble(Top+(Y+0.5f*H)*Scale-Size.Y*0.5));
        FCanvasTextItem Item(Origin,FText::FromString(S),Font,C);
        Canvas->DrawItem(Item);
    };
    if(bEntry36 && !bSaveFailed && !bTitle && !bSettings && View==EView::Walk)
    {
#include "Entry36.inl"
        return;
    }
// Use Unreal's built-in monospaced face for instruments. Captions and
// instructions share the same proportional face as the rest of the game.
const auto Readout = [&](const FString& Value,float X,float Y,float H,FLinearColor Tint,float Anchor=0.f)
{
    const FSlateFontInfo Font=VectraUI::NumberFace(Scale,H);
    const FVector2D Size=Measure->Measure(Value,Font);
    const FVector2D Origin(FMath::RoundToDouble(Left+X*Scale-Anchor*Size.X),
        FMath::RoundToDouble(Top+(Y+.5f*H)*Scale-Size.Y*.5));
    FCanvasTextItem Item(Origin,FText::FromString(Value),Font,Tint);
    Canvas->DrawItem(Item);
};
const auto HeroNum = [&](const FString& Value,float X,float Y,float H,FLinearColor Tint,float Anchor=0.f)
{
    const FSlateFontInfo Font=VectraUI::HeroFace(Scale,H);
    const FVector2D Size=Measure->Measure(Value,Font);
    const FVector2D Origin(FMath::RoundToDouble(Left+X*Scale-Anchor*Size.X),
        FMath::RoundToDouble(Top+(Y+.5f*H)*Scale-Size.Y*.5));
    FCanvasTextItem Item(Origin,FText::FromString(Value),Font,Tint);
    Canvas->DrawItem(Item);
};
const auto MicroLabel = [&](const FString& Value,float X,float Y,FLinearColor Tint,float Anchor=0.f,float H=12.5f)
{
    const FSlateFontInfo Font=VectraUI::MicroFace(Scale,H);
    const FVector2D Size=Measure->Measure(Value,Font);
    const FVector2D Origin(FMath::RoundToDouble(Left+X*Scale-Anchor*Size.X),
        FMath::RoundToDouble(Top+(Y+.5f*H)*Scale-Size.Y*.5));
    FCanvasTextItem Item(Origin,FText::FromString(Value),Font,Tint);
    Canvas->DrawItem(Item);
};
const auto GlassPanel = [&](float X,float Y,float W,float H,FLinearColor Accent=Signal,bool bAccentTop=false,bool bBrackets=true,float Opacity=0.95f)
{
    Round(X-1.f,Y-1.f,W+2.f,H+2.f,9.f,GlassEdge.CopyWithNewOpacity(Opacity));
    Round(X,Y,W,H,8.f,GlassCard.CopyWithNewOpacity(Opacity));
    // 1px top-edge specular border
    Box(X+8.f,Y,W-16.f,1.f,GlassSpec.CopyWithNewOpacity(0.9f));
    if (bAccentTop) Box(X+8.f,Y,W-16.f,2.f,Accent);
    if (bBrackets)
    {
        const float BL=9.f;
        const FLinearColor BC=bAccentTop ? Accent.CopyWithNewOpacity(0.65f) : GlassSpec.CopyWithNewOpacity(0.75f);
        Box(X+3.f,Y+3.f,BL,1.2f,BC); Box(X+3.f,Y+3.f,1.2f,BL,BC);
        Box(X+W-3.f-BL,Y+3.f,BL,1.2f,BC); Box(X+W-4.2f,Y+3.f,1.2f,BL,BC);
        Box(X+3.f,Y+H-4.2f,BL,1.2f,BC); Box(X+3.f,Y+H-3.f-BL,1.2f,BL,BC);
        Box(X+W-3.f-BL,Y+H-4.2f,BL,1.2f,BC); Box(X+W-4.2f,Y+H-3.f-BL,1.2f,BL,BC);
    }
};
const auto MetricWell = [&](float X,float Y,float W,float H,float Radius=6.f)
{
    Round(X-1.f,Y-1.f,W+2.f,H+2.f,Radius+1.f,GlassBase.CopyWithNewOpacity(0.85f));
    Round(X,Y,W,H,Radius,GlassWell);
    Box(X+Radius,Y,FMath::Max(0.f,W-2.f*Radius),1.f,GlassSpec.CopyWithNewOpacity(0.42f));
};
const auto KeyPillWidth = [&](const FString& KeyStr,float H=24.f) -> float
{
    const FSlateFontInfo Font=VectraUI::KeycapFace(Scale,H*0.56f);
    const FVector2D Size=Measure->Measure(KeyStr.ToUpper(),Font);
    return FMath::Max(H+2.f, float(Size.X/FMath::Max(0.001f,Scale))+14.f);
};
const auto KeyPill = [&](const FString& KeyStr,float X,float Y,float H=24.f,bool bPrimary=false,bool bHover=false) -> float
{
    const FString Up=KeyStr.ToUpper();
    const float KW=KeyPillWidth(Up,H);
    // 2px bottom bevel (#0E1115) + low-profile top face (#222830) + top specular highlight
    Round(X,Y+2.f,KW,H,4.f,KeycapBevel);
    const FLinearColor Face=bPrimary ? GlassBase : (bHover ? Swatch(0x2B333D) : KeycapTop);
    Round(X,Y,KW,H-1.f,4.f,Face);
    Box(X+3.f,Y,KW-6.f,1.f,bPrimary ? Signal.CopyWithNewOpacity(0.45f) : (bHover ? Signal.CopyWithNewOpacity(0.75f) : KeycapEdge));
    const FSlateFontInfo Font=VectraUI::KeycapFace(Scale,H*0.56f);
    const FVector2D Size=Measure->Measure(Up,Font);
    const FVector2D Origin(FMath::RoundToDouble(Left+(X+KW*0.5f)*Scale-Size.X*0.5),
        FMath::RoundToDouble(Top+(Y+(H-1.f)*0.5f)*Scale-Size.Y*0.5));
    FCanvasTextItem Item(Origin,FText::FromString(Up),Font,bPrimary ? Signal : ReadoutWhite);
    Canvas->DrawItem(Item);
    return KW;
};
const auto SegBar = [&](float X,float Y,float W,float H,int32 Segments,float Frac,FLinearColor FillCol=Signal)
{
    const int32 N=FMath::Max(1,Segments);
    const float GapPx=N>1 ? 3.f : 0.f;
    const float SegW=(W-GapPx*(N-1))/float(N);
    const float Clamped=FMath::Clamp(Frac,0.f,1.f);
    for (int32 I=0; I<N; ++I)
    {
        const float SX=X+I*(SegW+GapPx);
        const float SegFill=FMath::Clamp(Clamped*float(N)-float(I),0.f,1.f);
        Round(SX,Y,SegW,H,2.f,GlassBase);
        if (SegFill>0.01f)
            Round(SX,Y,FMath::Max(2.f,SegW*SegFill),H,2.f,FillCol);
    }
};
#include "TitleView.inl"
#include "SettingsView.inl"
    if (Home.Decorating())
    {
        const auto DrawDecor=[&]()
        {
            if(bLayoutShelf)
            {
#include "LayoutShelf.inl"
                return;
            }
            if(PotItem!=INDEX_NONE)
            {
#include "PlantView.inl"
                return;
            }
            if(ToolItem)
            {
#include "WorktopView.inl"
                return;
            }
            if(bMovePrinter)
            {
#include "PrinterView.inl"
                return;
            }
#include "DecorView.inl"
        };
        DrawDecor();
        return;
    }
    if (bSaveFailed)
    {
        Round(503,4,594,37,7,Graphite);
        Text(TEXT("Progress not saved. Check disk space or another open copy."),800,12,21,
            FLinearColor(1.f,.57f,.25f),.5f,true,560);
    }
    const float Dt=GetWorld()->GetDeltaSeconds();
    if(View==EView::Walk && bOnSofa && Entertainment.Console.IsOpen())
    {
        const auto SofaArcade=[&]()
        {
#include "AfterHoursView.inl"
        };
        SofaArcade();
        if(!Entertainment.Console.IsOpen()) CloseArcade();
        return;
    }
    if (View==EView::Walk) { if(bAtGarage44) WalkGarage44(); else DrawWalk(); return; }
    auto& Sim=Mode->Simulation;
    const unsigned Revision=Sim.Revision();
    const auto& Order=Sim.GetOrder();
    const auto& Lab=Order.Lab;
    if (View==EView::Test)
    {
        const FString RunLabel54=Walker->Bindings.RelayLabel(EKeys::SpaceBar);
        if (bTestLog)
        {
#include "TestHistory.inl"
            return;
        }
#include "TestMonitor.inl"
    }
    if (View == EView::Lab)
    {
        if(Click && !WaitingForMat() && !bBenchGuide && Over(1374,797,174,50))
        {
            if(!RequestMat(EMatOp::Stand)) SetView(EView::Walk);
            return;
        }
        if (!Drag)
        {
            Drag=MakeShared<FVectraDrag>(this);
            FSlateApplication::Get().RegisterInputPreProcessor(Drag);
        }
#if !UE_BUILD_SHIPPING
        if (bTestPointer)
        {
            if (!bPartLatched && !bToolHeld && !bHoldingPart && !bDriverPicked && !Gesture40.Peeling && Click && Over(0,110,1070,650) && !ShouldBlockOrbitDrag(FVector2D(MX,MY))) { bDragging=true; PreviousX=MX; PreviousY=MY; }
            if (!bTestHeld) { bDragging=false; }
            if (bDragging) DragBoard(MX,MY);
        }
#endif
        if(bAssistPointer54 || !Walker->Bindings.Pointer(EKeys::LeftMouseButton).IsMouseButton())
        {
            const bool Held54=Down54(EKeys::LeftMouseButton);
            if(!bBenchGuide && !bPartLatched && !bToolHeld && !bDriverPicked && !Gesture40.Peeling && Click)
            {
                if(InPartBay(Sim,{MX,MY}) && !Sim.Assembled() && !PreparingBoard() && !CoolerFilmBlocksDrag() && !NeedsStencil())
                    bHoldingPart=true;
                else if(Over(0,110,1070,650) && !ShouldBlockOrbitDrag({MX,MY}))
                { bDragging=true; PreviousX=MX; PreviousY=MY; }
            }
            if(bHoldingPart) { PartPointer={MX,MY}; bDropPart=!Held54; }
            if(!Held54) bDragging=false;
            if(bDragging) DragBoard(MX,MY);
        }
        UpdateDriver();
        if (Pressed(EKeys::Left)) Turn=FMath::UnwindDegrees(Turn-30.f);
        if (Pressed(EKeys::Right)) Turn=FMath::UnwindDegrees(Turn+30.f);
        if (Pressed(EKeys::Up)) Tilt=FMath::Min(24.f,Tilt+6.f);
        if (Pressed(EKeys::Down)) Tilt=FMath::Max(-30.f,Tilt-6.f);
        if (Pressed(EKeys::R) || Pressed(EKeys::MiddleMouseButton)) { Turn=Tilt=0; }
        // Keep the bench pass separate from the desktop and menu optimizations.
        const auto DrawAssembly=[&]()
        {
#include "LabView.inl"
        };
#if !UE_BUILD_SHIPPING
        // The end-to-end fixture needs the same heat, pad and TIM paths as the player.
        const bool ManualQA=bAutomated && FParse::Param(FCommandLine::Get(),TEXT("VectraCraftRoute"));
        TGuardValue<bool> CraftPlay(bAutomated,bAutomated && !ManualQA);
#endif
        DrawAssembly();
        const float Age=float(Clock-CraftAt);
        if (!bBenchGuide && Age>=0.f && Age<1.32f && !CraftLabel.IsEmpty())
        {
            const float Alpha=FMath::Min(1.f,(1.32f-Age)*4.f);
            const float X=FMath::Clamp(float(CraftAnchor.X),156.f,963.f);
            const float Y=FMath::Clamp(float(CraftAnchor.Y)-86.f,154.f,706.f)-
                (bReducedMotion ? 0.f : 32.f*(1.f-FMath::Square(1.f-Age/1.32f)));
            const auto CraftInk=(bCraftWarning ? WarnAmber : Signal).CopyWithNewOpacity(Alpha);
            const bool Dollars=CraftDelta!=0;
            Round(X-137,Y,274,38,4,Graphite.CopyWithNewOpacity(.94f*Alpha));
            Box(X-137,Y+4,3,30,CraftInk);
            if (Dollars)
                Readout((CraftDelta>0 ? TEXT("+") : TEXT("-"))+Money(FMath::Abs(CraftDelta)),X-123,Y+8,21,CraftInk);
            Text(CraftLabel,Dollars?X-60:X,Y+10,16,ReadoutWhite.CopyWithNewOpacity(Alpha),Dollars?0.f:.5f,true,Dollars?186.f:250.f);
        }
        return;
    }
    const bool HoldForSave45=bSaveFailed && (bAtGarage44 || CompanyPage42>=0 || bServiceDesk41);
    if(HoldForSave45) Action45=Quote43=Confirm44=INDEX_NONE;
    RenderDesktopCanvas(Canvas, Left, Top, Scale, Dt, !HoldForSave45, Mouse, MX, MY, Click);
    if(bSaveFailed) Vectra::ShowSaveIssue45(Canvas);
}

void AVectraLab::RenderDesktopCanvas(UCanvas* TargetCanvas, float Left, float Top, float Scale, float Dt, bool bInteractive,
                                     bool bInMouse, float InMX, float InMY, bool bInClick)
{
    if (!TargetCanvas || !Mode || !FSlateApplication::IsInitialized()) return;
    TGuardValue<TObjectPtr<UCanvas>> CanvasGuard(Canvas, TargetCanvas);
    const uint8 SavedReadMail = ReadMail;
    const double Clock = GetWorld()->GetTimeSeconds();
    using namespace VectraUI;
    const FLinearColor Lime = Signal, White = ReadoutWhite, Ink = Graphite;
    bool bAcceptKeys = bInteractive && !WaitingForMat();
    const auto Pressed = [this, &bAcceptKeys](const FKey& K)
    {
        return bAcceptKeys && PlayerOwner && Press54(K);
    };
    const float MX = bInteractive ? InMX : -1000.f;
    const float MY = bInteractive ? InMY : -1000.f;
    const bool Mouse = bInteractive && bInMouse;
    bool Click = bInteractive && bInClick;
    const auto Over = [&](float X, float Y, float W, float H)
    {
        return Mouse && MX >= X && MX < X + W && MY >= Y && MY < Y + H;
    };
    const auto Box = [&](float X, float Y, float W, float H, FLinearColor C)
    {
        DrawRect(C, Left + X * Scale, Top + Y * Scale, W * Scale, H * Scale);
    };
    const auto Round = [&](float X, float Y, float W, float H, float Radius, FLinearColor C)
    {
        const float Clamped = FMath::Min3(Radius, W * .5f, H * .5f) * Scale;
        if (Clamped < 1.f) { Box(X, Y, W, H, C); return; }
        VectraUI::FCanvasFill Shape(160);
        Shape.SoftRect(Left + X * Scale, Top + Y * Scale, W * Scale, H * Scale, Clamped, C);
        Shape.Flush(Canvas);
    };
    const auto Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
    const auto Text = [&](const FString& S, float X, float Y, float H, FLinearColor C, float Align = 0.f, bool Bold = false, float MaxW = 0.f)
    {
        FSlateFontInfo Font = VectraUI::TextFace(Scale, H, Bold);
        FVector2D Size = Measure->Measure(S, Font);
        if (MaxW > 0 && Size.X > MaxW * Scale)
        {
            Font.Size = FMath::Max(7.f, FMath::FloorToFloat(Font.Size * MaxW * Scale / float(Size.X)));
            Size = Measure->Measure(S, Font);
        }
        const FVector2D Origin(FMath::RoundToDouble(Left + X * Scale - Align * Size.X), FMath::RoundToDouble(Top + (Y + 0.5f * H) * Scale - Size.Y * 0.5));
        FCanvasTextItem Item(Origin, FText::FromString(S), Font, C);
        Canvas->DrawItem(Item);
    };
    const auto Readout = [&](const FString& Value, float X, float Y, float H, FLinearColor Tint, float Anchor = 0.f)
    {
        const FSlateFontInfo Font = VectraUI::NumberFace(Scale, H);
        const FVector2D Size = Measure->Measure(Value, Font);
        const FVector2D Origin(FMath::RoundToDouble(Left + X * Scale - Anchor * Size.X),
            FMath::RoundToDouble(Top + (Y + .5f * H) * Scale - Size.Y * .5));
        FCanvasTextItem Item(Origin, FText::FromString(Value), Font, Tint);
        Canvas->DrawItem(Item);
    };
    auto& Sim = Mode->Simulation;
    const unsigned Revision = Sim.Revision();
    const auto& Order = Sim.GetOrder();
    const auto& Lab = Order.Lab;
    const auto DrawDesktop = [&]()
    {
#include "DeskView.inl"
    };
    DrawDesktop();
    if (!bInteractive) ReadMail = SavedReadMail;
}

void AVectraLab::RefreshMonitorScreen(bool bForce)
{
    VECTRA_RANGE51(Monitor);
    if (!Office || !Mode || !Walker || bTitle || bAtGarage44 || !FApp::CanEverRender() || !FSlateApplication::IsInitialized()) return;
    UPrimitiveComponent* ScreenMesh = Vectra::MonitorScreenMesh(Office.Get());
    if (!ScreenMesh) return;
    // The live desktop is a separate quad facing local -X. Its world bounds
    // follow office furniture even when the test PC moves independently.
    const FVector MonitorWorld = ScreenMesh->Bounds.Origin;
    const FVector Eye = PlayerOwner && PlayerOwner->PlayerCameraManager ?
        PlayerOwner->PlayerCameraManager->GetCameraLocation() : Walker->EyeLocation();
    const double Now = GetWorld()->GetTimeSeconds();
    if (!bForce && bMonitorPaintedOnce)
    {
        // Check the paint budget before building strings or reading order timers.
        if (Now < NextMonitorPaintAt) return;
        if (PlayerOwner && PlayerOwner->PlayerCameraManager &&
            FVector::DotProduct(MonitorWorld - Eye, PlayerOwner->PlayerCameraManager->GetCameraRotation().Vector())
                < -ScreenMesh->Bounds.SphereRadius) return;
        // Shadow passes count as rendered. Keep the texture and leave its
        // signature dirty until the actual camera is in front of the desk.
        if (!ScreenMesh->WasRecentlyRendered(0.35f) ||
            FVector::DotProduct(Eye - MonitorWorld, ScreenMesh->GetForwardVector()) > 1.) return;
    }

    const auto& Company = Mode->Simulation;
    const auto TimeNow = Vectra::WorldTime(Company.ElapsedSeconds());
    const int32 Minute = FMath::FloorToInt(TimeNow.Hour * 60.0);
    const int32 KitEta = Company.Kit() == Vectra::EKit::Ordered ? FMath::CeilToInt32(Company.DeliverySecondsLeft()) : 0;
    const int32 GrocEta = (Company.GroceriesOrdered() && !Company.GroceriesAtDoor()) ? FMath::CeilToInt32(Company.GrocerySecondsLeft()) : 0;
    const int32 PickupEta = Company.Dispatch() == Vectra::EDispatch::Scheduled ? FMath::CeilToInt32(Company.PickupSecondsLeft()) : 0;
    const int32 TransitEta = (Company.Dispatch() == Vectra::EDispatch::Collected && !Company.AtDestination())
        ? FMath::CeilToInt32(Company.CourierSeconds() - Company.TransitSeconds()) : 0;
    const int32 PrintPct = Company.Dispatch() == Vectra::EDispatch::Printed ? FMath::FloorToInt(PrintProgress() * 10.f) : 0;
    const int32 PairEta = Company.Pairs().Active >= 0 && !Company.Pairs().Ready(Company.ElapsedSeconds())
        ? FMath::CeilToInt32(Company.Pairs().Remaining(Company.ElapsedSeconds())) : 0;
    const uint32 Flags =
        (bDesktop ? 1u : 0u) | (bBrandView ? 2u : 0u) | (bSupplierTab ? 4u : 0u) |
        (bHouseholdShop ? 8u : 0u) | (bOrdersTab ? 16u : 0u) | (bMarketTab ? 32u : 0u) |
        (bSpinApp ? 64u : 0u) | (bWorkshopApp ? 128u : 0u) | (bMailOpen ? 256u : 0u) |
        (bCalendar ? 512u : 0u) | (bCashStatement ? 1024u : 0u) |
        (Entertainment.Console.IsOpen() ? 2048u : 0u) | (uint32(VenturePage+1)<<12) | (uint32(VentureRow)<<16) | (bAlbum39 ? uint32(1+AlbumJob39)<<24 : 0u);
    const FString Signature = FString::Printf(TEXT("%u|%u|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d"),
        Company.Revision(), Flags, int32(ReadMail), InboxRow, ShopRow, HouseholdRow, GearRow,
        MarketRange, VisualStudy, Entertainment.Site, Entertainment.Game, WaitingEquipment.Mask,
        TimeNow.Day, Minute, TimeNow.TemperatureF(), KitEta, GrocEta, PickupEta, TransitEta, PrintPct ^ (PairEta << 5)) + FString::Printf(TEXT("|%d/%d/%d"),int(bServiceDesk41),ServiceJob41,ServiceChoice41) + FString::Printf(TEXT("|%d/%d/%d"),CompanyPage42,Study42,Trial42)+FString::Printf(TEXT("|%d/%d/%d/%d/%d"),Confirm44,Order45,Quantity45,Action45,FMath::CeilToInt32(Company.Line45().Left(Company.ElapsedSeconds())))+FString::Printf(TEXT("|%d/%d/"),Asset43,Quote43)+AssetNote43;
    const double Dist = FVector::Dist(Eye, MonitorWorld);
    if (!bForce && bMonitorPaintedOnce && Signature == LastMonitorSignature)
    {
        // A stationary clock used to allocate a signature every frame between minute changes.
        NextMonitorPaintAt = Now + (Dist < 260. ? .05 : .10);
        return;
    }

#if !UE_BUILD_SHIPPING
    // A/B only. A shadow or secondary pass can count as a recent render.
    // Keep the original texture and dirty signature while it is out of view.
    static const bool bScreenTest51 = FParse::Param(FCommandLine::Get(), TEXT("StudioMonitorTest51"));
    if (bScreenTest51 && !bForce && bMonitorPaintedOnce && Dist >= 260.)
    {
        const double VisibleAt = ScreenMesh->GetLastRenderTimeOnScreen();
        if (Now - VisibleAt > FMath::Max(.35, double(GetWorld()->GetDeltaSeconds()) + UE_KINDA_SMALL_NUMBER))
            return;
    }
#endif

    UCanvas* TargetCanvas = nullptr;
    FDrawToRenderTargetContext Context;
    if (!Vectra::BeginMonitorCanvas(Office.Get(), TargetCanvas, Context)) return;

    // Logical desktop frame (80,45)..(1520,855) is 1440x810 (exact 16:9); scale 4/3 fills 1920x1080 edge-to-edge.
    constexpr float MonitorScale = 1920.f / 1440.f;
    RenderDesktopCanvas(TargetCanvas, -80.f * MonitorScale, -45.f * MonitorScale, MonitorScale, 0.f, false);
    Vectra::EndMonitorCanvas(Office.Get(), Context);

    LastMonitorSignature = Signature;
    bMonitorPaintedOnce = true;
    NextMonitorPaintAt = Now + (Dist < 260. ? 0.25 : 1.0);
}

#undef VECTRA_RANGE51
