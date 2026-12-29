#include "VectraLab.h"
#include "WorldClock.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "AfterHoursPhoto.h"
#include "WorkshopPawn.h"
#include "Apartment.h"
#include "WorkshopRooms.h"
#include "Camera/CameraActor.h"
#include "Components/SceneComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "HAL/PlatformMisc.h"
#include "Misc/DateTime.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

#include "BoardState37.inl"

void AVectraLab::OpenTitle()
{
    ResolveWrite54(true);
    using namespace Vectra;
    ReturnHome44();
    ResetReturn45();
    GarageStyle45=0; GaragePreview45=INDEX_NONE;
    ResetLiving48(); Living48={};
    PauseInteractions(false,true);
    Entry36.Reset();
    CarryHands.Hide();
    bEntry36=false;
    EliReply36=0;
    JulesTopics=0;
    JulesBehavior.Reset();
    bGuided36=true;
    Ledger36={};
    SettingsStart=-1.;
    ActiveSlot=INDEX_NONE;
    Mode->bCompanyPaused=true;
    bTitle=true;
    bSettings=bSettingsKeys=bSettingsGraphics=bMusicDrag=bSpeedDrag=bSaveFailed=false;
    bHoldingPart=bDropPart=bPartLatched=bDragging=bRepeatUnpack=false;
    Confirmation=EPrompt::None;
    MenuNotice.Reset();
    SelectedSlot=0;
    TitleCursor=0;
    bTitleSlots=bTitleNew=false;
    Confirm44=INDEX_NONE; Note44.Reset(); CompanyPage42=INDEX_NONE; bServiceDesk41=false; ServiceJob41=ServiceChoice41=0; bAlbum39=false; AlbumJob39=0; RelayPanel39={};
    bBrandView=false; VenturePage=-1; VentureRow=0; VentureNote.Reset(); AppliedLook=INDEX_NONE;
    TitlePointer=FVector2D(-1.,-1.);
    TitleFocusAt=-1.;
    int64 Latest=-1;
    for(int32 I=0; I<3; ++I)
    {
        Slots[I]=FCompanySave{};
        SlotStatus[I]=LoadCompany(I,Slots[I]);
        if ((SlotStatus[I]==ESaveStatus::Valid || SlotStatus[I]==ESaveStatus::Recovered) && Slots[I].SavedUtc>Latest)
        {
            SelectedSlot=I;
            Latest=Slots[I].SavedUtc;
        }
    }
    TitleLastSlot=SelectedSlot;
    // Frame the live apartment behind the title. Clear carried objects and
    // temporary workstation poses before a different company can be opened.
    // The first title is the same modest desk the player is about to inherit.
    Mode->Simulation=Latest<0 ? FCompanySimulation::NewCompany() : FCompanySimulation{};
    PreviousKit=EKit::Empty;
    SpinProp.Reset();
    bSpinApp=bSpinPending=false;
    SpinQuote=SpinPlace=SpinLit=0;
    SpinDue=0.;
    bGroceryPending=bWorkshopApp=false;
    DisplayedEquipment=-2;
    WaitingEquipment={}; ArrivedEquipment=0;
    FMemory::Memzero(PendingModel); PendingFinish=0;
    for(auto& Order:ScrewOrder) Order=0xe4;
    Shipping.TransferAt=-1.;
    PreviousDispatch=EDispatch::Bench;
    ReflowDesign=INDEX_NONE;
    ConnectAt=ReflowUntil=PrintAt=-10.;
    for (auto& State : Prep) State=0;
    for (auto& Ready : bStenciled) Ready=false;
    for (auto& Run : PlacedPads) Run={};
    bDriverPicked=bToolHeld=false; ToolCharge=0.f; Gesture40={}; Service41={}; bWaitForReply=false;
    bBenchGuide=bRiserSeated=bCartonOpen=bRigConnected=bExploded=false;
    PadAt=PasteAt=-10.;
    DropSound=-1;
    BreakStarted=UnpackAt=ExhaleAt=-10.;
    Breath=Puff=0.f;
    bInhaling=bCalendar=bAdvanceDay=bAdvanceHour=bWaitForDusk=false;
    MarketRange=0;
    bCashStatement=false;
    Kitchen.Reset();
    Court.Reset();
    Neighborhood.Reset();
    Entertainment=Vectra::FEntertainment{};
    CoopBot.Reset();
    Home.ResetNewsMilestone();
    UpdateBrandStripe();
    Home.bBayInset=false;
    Home.Seats={};
    Home.PickedAt=0.;
    Presets={};
    InstrumentSetup={};
    bPhoneOpen=false;
    PhoneTab=0;
    PhoneHomeCursor=PhonePizzaRow=PhoneGearRow=PhoneShopRow=0;
    PhoneFeedbackText.Reset(); ToastText.Reset();
    PhoneFeedbackUntil=ToastUntil=-10.;
    bPizzaEverOrdered=false;
    FoldCarton();
    PendingCarton=INDEX_NONE;
    bPhoneCursor=bArrivalAlert=false;
    bMakingFounder=false;
    FounderProfile={};
    KeyPickupAt=-1.;
    ArrivalKeys.Show(false);
    MoveInBits=0x7F;
    PizzaState=PizzaKind=PizzaSlices=0;
    PizzaBox.AtDoor();
    PizzaDue=0.;
    PhoneGoalsPage=0;
    ActiveTuning=LastPassingTuning=Vectra::FGpuTuning::Stock();
    LastTestedTuning=Vectra::FGpuTuning::Stock();
    HasLastPassing=false;
    Runs37={}; Outcome37={};
    bEvalPendingAfterRun=false;
    bCraftEvaluated=false; CraftAt=CraftSoundAt=-10.; CraftLabel.Reset();
    bBotChatEscConsumed=false;
    bBinnedDie=false;
    PersonalRecords=Vectra::FPersonalRecords{};
    MasteryFlags=0;
    BonusEarnedUSD=0;
    LastRecordedBenchScore=0;
    Home.SetMoveIn(0x7F);
    MoveInProps.Sync(0x7F);
    if (Walker) Walker->MoveInBits=0x7F;
    if (Phone3D.Actor) Phone3D.Actor->SetActorHiddenInGame(true);
    Phone3D.Raise=0.f;
    Phone3D.Calls=Phone3D.InboxReady=false;
    Phone3D.SelectedCall=Phone3D.CallPlaying=Phone3D.Incoming=0;
    Phone3D.HeardOffers=0;
    Hush54();
    Phone3D.ResetJules();
    if (PizzaBox.Actor) PizzaBox.Actor->SetActorHiddenInGame(true);
    SlidingRail=0;
    bRailUndo=bInspectWeather=false;
    RailReadout=INDEX_NONE;
    UpdateInstruments();
    Home.bFreeBay=false;
    Home.SavedBay={0.,460.,0.};
    Home.Restore(0);
    Home.RestoreLayout(0);
    Walker->Seats=Home.Seats;
    ToolItem=0; bFollowTool=false;
    bLayoutShelf=bMovePrinter=bMoveDesk=bMoveConsole=bMoveChair=bMoveSofa=bMoveBay=bRugMove=bRugEye=false;
    LayoutSlot=0; LayoutOverwrite=PotItem=INDEX_NONE; LayoutMessage.Reset();
    FreeRug=FVector(-80.,0.,0.);
    ApplyRug(FreeRug);
    bHarborOn=false;
    HarborSpeed=0.f;
    if (BenchDriver) BenchDriver->SetVisibility(false,true);
    Vectra::SetDriverAtRest(Office,true);
    DriverStart=-1.;
    for (auto& Count : ScrewCount) Count=0;
    bTestLog=bBuyerReplied=bPairReady=false;
    Home.Update(WorldTime(0.));
    YardLife.Update(WorldTime(0.));
    Vectra::UpdateBreak(Cigarette,nullptr,-1.,false);
    View=EView::Walk;
    bOnSofa=false;
    Walker->SetWalking(false);
    Walker->SetActorLocation(Office->GetActorLocation()+AWorkshopPawn::SpawnOffset());
    Walker->SetLook(0.f,-9.f);
    SyncWorkshop();
    ViewCamera->SetActorLocationAndRotation(Office->GetActorLocation()+FVector(-251.,40.,149.),FRotator(-8.,-26.,0.));
    ViewCamera->GetCameraComponent()->SetFieldOfView(68.f);
    PlayerOwner->SetViewTarget(ViewCamera);
    PlayerOwner->bShowMouseCursor=true;
    FInputModeGameAndUI Input;
    Input.SetHideCursorDuringCapture(false);
    Input.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    PlayerOwner->SetInputMode(Input);
    AllowClickAt=GetWorld()->GetTimeSeconds()+.2;
}

void AVectraLab::Ask(EPrompt Request)
{
    Confirmation=Request;
    bSpeedDrag=bMusicDrag=false;
    AllowClickAt=GetWorld()->GetTimeSeconds()+.20;
}

void AVectraLab::StartSlot(bool bNew)
{
    using namespace Vectra;
    if (!bTitle || SelectedSlot<0 || SelectedSlot>=3) return;
    FCompanySave Record;
    const ESaveStatus Found=LoadCompany(SelectedSlot,Record);
    if(Found==ESaveStatus::Newer)
    {
        OpenTitle();
        MenuNotice=TEXT("Newer company save protected. Update the game.");
        return;
    }
    const bool Readable=Found==ESaveStatus::Valid || Found==ESaveStatus::Recovered;
    // Recheck on activation. Never let a stale empty row replace a file.
    if (Found!=SlotStatus[SelectedSlot] ||
        (Readable && (Slots[SelectedSlot].ReadMail!=Record.ReadMail ||
            Slots[SelectedSlot].bCartonOpen!=Record.bCartonOpen || Slots[SelectedSlot].bRigConnected!=Record.bRigConnected ||
            Slots[SelectedSlot].bWindowOpen!=Record.bWindowOpen || Slots[SelectedSlot].bPatioOpen!=Record.bPatioOpen ||
            Slots[SelectedSlot].bDeskVisited!=Record.bDeskVisited ||
            Slots[SelectedSlot].Work!=Record.Work || Slots[SelectedSlot].SavedUtc!=Record.SavedUtc || Slots[SelectedSlot].HomeBits!=Record.HomeBits || Slots[SelectedSlot].Fasteners!=Record.Fasteners || Slots[SelectedSlot].State!=Record.State)))
    {
        OpenTitle();
        MenuNotice=TEXT("Saves changed. Please choose a slot again.");
        return;
    }
    if (bNew && Found!=ESaveStatus::Empty && Confirmation!=EPrompt::Replace)
    {
        Ask(EPrompt::Replace);
        return;
    }
    Ask(EPrompt::None);
    if (bNew)
    {
        Record=FCompanySave{};
        auto Startup=FCompanySimulation::NewCompany();
        if(bMakingFounder)
        {
            auto Identity=Startup.Brand();
            const FString Person=FounderName.TrimStartAndEnd();
            const FString BrandName=FounderBusiness.TrimStartAndEnd();
            if(Person.Len()>20 || BrandName.Len()>20) return;
            FMemory::Memzero(Identity.Company,sizeof(Identity.Company));
            FMemory::Memzero(FounderDraft.Name,sizeof(FounderDraft.Name));
            FMemory::Memcpy(Identity.Company,TCHAR_TO_ANSI(*BrandName),BrandName.Len());
            FMemory::Memcpy(FounderDraft.Name,TCHAR_TO_ANSI(*Person),Person.Len());
            if(!FounderDraft.Valid() || !Startup.SetBrand(Identity,Startup.Revision()))
            {
                MenuNotice=TEXT("Use at least one letter or number in each name.");
                return;
            }
            Record.Work.Founder=FounderDraft;
            Record.Work.Landing=FounderDraft.Keys ? 0 : 1;
            Record.Work.Guided=bGuided36;
            Record.Work.Account.Push(0,0,Startup.Cash(),1);
        }
        Record.State=Startup.Snapshot();
        // Fresh move-in: apartment starts empty with moving boxes to unpack,
        // and balcony telescope / weather station are ordered from the Phone (Q).
        Record.Work.Rail.Owned=0;
        Record.Work.MoveInBits=bMakingFounder && FounderDraft.Keys ? 0x7F : 0;
#if !UE_BUILD_SHIPPING
        // Existing menu/autosave regressions explicitly exercise the old three-contract family.
        if (bAutomated && FParse::Param(FCommandLine::Get(),TEXT("VectraRetailFixture")))
        {
            Record.State=FCompanySimulation{}.Snapshot();
            Record.Work.Rail.Owned=3;
            Record.Work.MoveInBits=0x7F;
        }
#endif
        Record.SavedUtc=FDateTime::UtcNow().ToUnixTimestamp();
        if (!SaveCompany(SelectedSlot,Record,&Slots[SelectedSlot],Found))
        {
            MenuNotice=TEXT("Could not create this save. Check disk access.");
            return;
        }
    }
    else if (!Readable) return;
    EnterCompany(Record,bNew,false);
}

void AVectraLab::EnterCompany(const Vectra::FCompanySave& Record,bool bNew,bool Visiting)
{
    using namespace Vectra;
    if (!Mode->Simulation.Restore(Record.State))
    {
        MenuNotice=TEXT("That save could not be opened.");
        return;
    }
    YardLife.Update(WorldTime(Mode->Simulation.ElapsedSeconds()));
    UpdateBrandStripe();
    Neighborhood.Reset(Record.Work.SnacksUsed,(Record.Work.BowlFilled&Vectra::FWorkshopProgress::PaidBowl)!=0,
        Mode->Simulation.ElapsedSeconds(),Record.Work.Bond,(Record.Work.BowlFilled&Vectra::FWorkshopProgress::CountedVisit)!=0);
    Court.RestoreBest(int32(Record.Work.CourtBest));
    SpinDue=Record.Work.SpinDue;
    SpinPlace=Record.Work.SpinPlace;
    SpinLit=Record.Work.SpinLit;
    bSpinPending=SpinDue>Mode->Simulation.ElapsedSeconds();
    WaitingEquipment=Record.Work.Delivery;
    ArrivedEquipment=WaitingEquipment.Ready(Mode->Simulation.ElapsedSeconds());
    FMemory::Memcpy(PendingModel,Record.Work.NextModel,sizeof(PendingModel));
    PendingFinish=Record.Work.NextFinish;
    Home.bBayInset=Record.Work.Bay!=0;
    Home.Seats=Record.Work.Seats;
    Home.PickedAt=Record.Work.PickedAt;
    Presets=Record.Work.Presets;
    ResetReturn45();
    ResetLiving48(); Living48=Record.Work.Living48;
    GarageStyle45=Record.Work.GarageStyle45; GaragePreview45=INDEX_NONE;
    InstrumentSetup=Record.Work.Rail;
    OpenMovingBox=PendingCarton=INDEX_NONE;
    bArrivalAlert=false;
    bMakingFounder=false;
    Entry36.Reset();
    FounderProfile=Record.Work.Founder;
    bEntry36=!Visiting && Record.Work.Landing!=0;
    bGuided36=Record.Work.Guided!=0;
    EliReply36=Record.Work.Reply;
    JulesTopics=Record.Work.JulesTopics;
    Ledger36=Record.Work.Account;
    if(!Ledger36.Count) Ledger36.Push(0,0,Record.State.Cash,WorldTime(Record.State.History.Elapsed).Day);
    CarryHands.Left.Look.Apply(FounderProfile);
    CarryHands.Right.Look.Apply(FounderProfile);
    Phone3D.Look.Apply(FounderProfile);
    MoveInBits=Record.Work.MoveInBits & 0x7F;
    KeyPickupAt=-1.;
    ArrivalKeys.Show(!Visiting && !bEntry36 && !FounderProfile.Keys && !(MoveInBits&64));
    PizzaState=Record.Work.PizzaState;
    PizzaKind=Record.Work.PizzaKind;
    PizzaSlices=Record.Work.PizzaSlices;
    PizzaDue=Record.Work.PizzaDue;
    ActiveTuning=Record.Work.ActiveTuning;
    LastPassingTuning=Record.Work.LastPassingTuning;
    const bool bMidRun=Mode && Mode->Simulation.IsRunning();
    LastTestedTuning=bMidRun ? Record.Work.ActiveTuning :
        (Record.Work.HasLastPassing ? Record.Work.LastPassingTuning : Record.Work.ActiveTuning);
    HasLastPassing=Record.Work.HasLastPassing!=0;
    bEvalPendingAfterRun=bMidRun;
    bCraftEvaluated=false; CraftAt=CraftSoundAt=-10.; CraftLabel.Reset();
    bBotChatEscConsumed=false;
    bBinnedDie=false;
    CoopBot.Reset();
    Home.ResetNewsMilestone();
    PersonalRecords=Record.Work.Records;
    MasteryFlags=Record.Work.MasteryFlags;
    BonusEarnedUSD=Record.Work.BonusEarnedUSD;
    LastRecordedBenchScore=0;
    Home.SetMoveIn(MoveInBits);
    MoveInProps.Sync(MoveInBits);
    PizzaBox.PlacedPos={Record.Work.PizzaX,Record.Work.PizzaY,Record.Work.PizzaZ};
    PizzaBox.PlacedYaw=Record.Work.PizzaYaw;
    PizzaBox.LidOpen=(PizzaState==4 || PizzaState==5) ? 102.f : 0.f;
    if(PizzaState>=4) PizzaBox.BindSurface(Home.DeskTransform(Record.Work.Seats,Record.Work.Layout),Home.ConsoleDelta(Record.Work.Seats));
    else PizzaBox.AtDoor();
    if (Walker) Walker->MoveInBits=MoveInBits;
    SlidingRail=0;
    bRailUndo=bInspectWeather=false;
    RailReadout=INDEX_NONE;
    Entertainment=Vectra::FEntertainment{};
    Entertainment.Console.ImportBest(Record.Work.ArcadeBest);
    Home.bFreeBay=Record.Work.HasBayPose!=0;
    Home.SavedBay={Record.Work.BayX,Record.Work.BayY,Record.Work.BayAngle};
    const auto CheckArrival=[this,&Record](const auto& Seats,const FVector& Arrival){
        const bool Installed=Mode->Simulation.Equipment().Has(Vectra::EquipBench) &&
            !Record.Work.Delivery.Has(Vectra::EquipBench);
        return Home.RoomIssue(Seats,Record.Work.Layout,Home.BayPose(),Installed,&Arrival);
    };
    // A v14 seat may occupy the space below the original radio shelf.
    // Preserve the original record for the stale-write check.
    const FVector Arrival(-295.,-32.,165.);
    if(Home.Seats.ConsoleX==-43. && Home.Seats.ConsoleY==-200. && Home.Seats.ConsoleYaw==0. &&
        Home.Seats!=WorkshopMovement::FSeats{} && CheckArrival(Home.Seats,Arrival))
    {
        auto Refit=Home.Seats;
        if(Refit.CustomChair && Refit.Swivel().Hits(WorkshopMovement::TVConsole))
        {
            Refit.CustomChair=false;
            Refit.ChairX=-80.5; Refit.ChairY=-131.; Refit.ChairYaw=0.;
        }
        if(Refit.Couch().Hits(WorkshopMovement::TVConsole))
        {
            Refit.X=-391.; Refit.Y=Refit.Yaw=0.;
        }
        Home.Seats=CheckArrival(Refit,Arrival) ? WorkshopMovement::FSeats{} : Refit;
    }
    Home.Restore(Record.HomeBits);
    Home.RestoreLayout(Record.Work.Layout);
    Walker->Seats=Home.Seats;
    ToolItem=0; bFollowTool=false;
    bLayoutShelf=bMovePrinter=bMoveDesk=bMoveConsole=bMoveChair=bMoveSofa=bMoveBay=bRugMove=bRugEye=false;
    LayoutSlot=0; LayoutOverwrite=PotItem=INDEX_NONE; LayoutMessage.Reset();
    FreeRug=Record.Work.Positioned ? FVector(Record.Work.RugX,Record.Work.RugY,Record.Work.RugYaw) :
        FVector(-80.,0.,Home.RugTurned()?90.:0.)+Home.RugOffset();
    ApplyRug(FreeRug);
    Kitchen.Restore(Record.Work.Kitchen,Record.Work.Egg!=0,Record.Work.Basil!=0,
        Record.Work.Breakfast,Record.Work.CoffeeProfile,Record.Work.Recipe,Home.MoveInReady(4));
    Kitchen.UpdateStock(Mode->Simulation);
    bHarborOn=Record.Work.FanOn!=0;
    Home.Update(WorldTime(Mode->Simulation.ElapsedSeconds()));
    if(!Visiting && (Record.Work.Album.Count || Record.Work.Award39))
    {
        Entertainment.CameraRoll=MakeShared<AfterHours::FPhotoStudio>();
        Entertainment.CameraRoll->Restore(SelectedSlot,Record.Work.Album,Office.Get());
        Entertainment.PhotoCount=Record.Work.Album.Count;
        Entertainment.CameraRoll->Award39=Record.Work.Award39;
        Entertainment.CameraRoll->AwardExtras46=Record.Work.AwardExtras46;
        if(Record.Work.Award39)
            Entertainment.CameraRoll->Develop39(Office.Get(),Mode->Simulation,Record.Work.Award39-1);
        Entertainment.PinnedPhoto=Entertainment.CameraRoll->Lens.Pinned;
    }
    ActiveSlot=Visiting ? INDEX_NONE : SelectedSlot;
    if(!Visiting)
    {
        if (bNew) SlotStatus[ActiveSlot]=ESaveStatus::Valid;
        Slots[ActiveSlot]=Record;
    }
    LastSaveRevision=Mode->Simulation.Revision();
    Mode->bCompanyPaused=bTitle=false;
    bCartonOpen=Record.bCartonOpen;
    Cooling37=UnplugAt37=ConnectAt=-10.;
    bRigConnected=Record.bRigConnected;
    bRiserSeated=Record.Work.Riser!=0;
    bWindowOpen=Record.bWindowOpen;
    bPatioOpen=Record.bPatioOpen;
    DoorOpen=bPatioOpen ? 1.f : 0.f;
    WindowOpen=InstrumentSetup.Travel(bWindowOpen);
    UpdateInstruments();
    Vectra::SetPatioDoor(Office,DoorOpen);
    Vectra::SetLabWindow(Office,WindowOpen);
    ReadMail=Record.ReadMail;
    bBuyerReplied=Mode->Simulation.AtDestination();
    bPairReady=Mode->Simulation.Pairs().Ready(Mode->Simulation.ElapsedSeconds());
    for (int I=0; I<BoardCount; ++I)
    {
        bStenciled[I]=Record.State.Stages[I]>0 || (Record.Work.Stencils & (1u<<I))!=0;
        PlacedPads[I]=Record.Work.Pads[I];
        ScrewOrder[I]=Record.Work.Corners[I];
        ScrewCount[I]=(Record.Fasteners>>(3*I))&7;
        Prep[I]=Record.State.Stages[I]>=3 ? 3 : (Record.Fasteners>>(9+2*I))&3;
        if (Record.State.Stages[I]==2 && Prep[I]>=2 && !PlacedPads[I].Order &&
            !Record.Work.Board37.Samples.ContainsByPredicate([I](const auto& P){return P.Design==I && P.Initialized;}))
            PlacedPads[I]=Vectra::FPadRun::Sequential(Mode->Simulation.BoardAt(I).ChipsRequired());
        if (Record.State.Stages[I]==4 && I==Record.State.Selection &&
            (Record.bRigConnected || Mode->Simulation.IsRunning() || Mode->Simulation.Dispatch()!=EDispatch::Bench))
            ScrewCount[I]=4;
    }
    LoadBoard37(Record.Work);
    Runs37=Record.Work.Runs37;
    ResetBenchFailure();
    if(bMidRun && !Visiting) ArmRelay37();
    else if(!Visiting && Runs37.Latest.Id && Runs37.Latest.FaultTick>=0 &&
            Runs37.Latest.Job==Mode->Simulation.JobIndex() && Mode->Simulation.Assembled() &&
            Runs37.Latest.Spec==Mode->Simulation.GetOrder().Lab.Board() &&
            Runs37.Latest.Defects==CurrentAssemblyDefects(Record.State.Selection))
        Diagnose37(Runs37.Latest,false);
    bDeskVisited=Record.bDeskVisited;
    InboxRow=PlotIndex=ShopRow=HouseholdRow=0;
    bHouseholdShop=false;
    LastLeafSound=-10.;
    bDesktop=true;
    bMailOpen=bMarketTab=bOrdersTab=bSupplierTab=bWalkHints=false;
    DisplayedBench=DisplayedPieces=-1;
    PreviousKit=Record.State.Kit;
    bGroceryPending=Mode->Simulation.GroceriesOrdered() && !Mode->Simulation.GroceriesAtDoor();
    Confirm44=INDEX_NONE; Note44.Reset(); CompanyPage42=INDEX_NONE; bServiceDesk41=false; bWorkshopApp=false;
    DisplayedEquipment=-2;
    Shipping.TransferAt=-1.;
    PreviousDispatch=Record.State.Dispatch;
    Turn=Tilt=Gap=0.f;
    ArrivedAt=GetWorld()->GetTimeSeconds();
    NextSaveAt=ArrivedAt+.5;
    Walker->MouseSpeed=LookSpeed;
    SetView(EView::Walk);
    if(!Visiting && !bDeskVisited && MoveInBits==0 && Mode->Simulation.Starter())
        Walker->SetLook(FounderProfile.Keys ? -36.f : -40.f,FounderProfile.Keys ? -33.f : -32.1f);
    AllowClickAt=ArrivedAt+.20;
    MenuNotice.Reset();
}

bool AVectraLab::PayHome36(bool Rent)
{
    if(!Mode || ActiveSlot<0 || bEntry36 || !SaveProgress(true)) return false;
    auto& Company=Mode->Simulation;
    const int Day=Vectra::WorldTime(Company.ElapsedSeconds()).Day;
    const int Due=Rent ? Ledger36.Rent(Day) : Ledger36.Utilities(Day);
    const auto Prior=Company;
    const auto OldLedger=Ledger36;
    if(!Company.PayLease(Due,Company.Revision())) return false;
    (Rent ? Ledger36.RentPaid : Ledger36.UtilityPaid)+=Due;
    Ledger36.Push(Rent?6:7,-Due,Company.Cash(),Day);
    if(SaveProgress(true)) return true;
    Ledger36=OldLedger;
    Company=Prior;
    return false;
}

bool AVectraLab::ResolveWrite54(bool Wait)
{
    if (!CompanyWriter54.Busy()) return true;
    if (!Wait && !CompanyWriter54.Ready()) return true;
    TRACE_CPUPROFILER_EVENT_SCOPE(SE54_WriteResult);
    auto Commit=CompanyWriter54.Finish();
    if(!Commit || Commit->Slot!=ActiveSlot || ActiveSlot<0)
    {
        bSaveFailed=true;
        if(GetWorld()) NextSaveAt=GetWorld()->GetTimeSeconds()+4.;
        return false;
    }
    // Never credit the latest simulation revision for an older async snapshot.
    Ledger36=Commit->Record.Work.Account;
    Slots[ActiveSlot]=MoveTemp(Commit->Record);
    SlotStatus[ActiveSlot]=Vectra::ESaveStatus::Valid;
    LastSaveRevision=Commit->Revision;
    bSaveFailed=false;
    return true;
}

bool AVectraLab::SaveProgress(bool bForce)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(SE54_CaptureAndQueue);
    // A forced call is a durability barrier. Lease purchases, replacement,
    // explicit exits and callers with rollback cannot accept deferred success.
    if (!ResolveWrite54(bForce)) return false;
    if (CompanyWriter54.Busy()) return !bSaveFailed;
    using namespace Vectra;
    if (ActiveSlot<0 || !Mode || bTitle) return true;
    const double Now=GetWorld()->GetTimeSeconds();
    if (!bForce && Now<NextSaveAt) return !bSaveFailed;
    if(Runs37.Active.Id && !Mode->Simulation.IsRunning()) RecordRelay37(Outcome37.FirstFaultTick>=0);
    auto Save=CaptureCompany();
    const auto& Sim=Mode->Simulation;
    const auto& Last=Slots[ActiveSlot];
    const bool Changed=Save.Work!=Last.Work || LastSaveRevision!=Sim.Revision() || Save.ReadMail!=Last.ReadMail || Save.HomeBits!=Last.HomeBits || Save.Fasteners!=Last.Fasteners ||
        Save.bCartonOpen!=Last.bCartonOpen || Save.bRigConnected!=Last.bRigConnected ||
        Save.bDeskVisited!=Last.bDeskVisited || Save.bWindowOpen!=Last.bWindowOpen || Save.bPatioOpen!=Last.bPatioOpen;
    const bool Timed=Sim.Line45().Active>=0 || PizzaState==1 || SpinDue>Sim.ElapsedSeconds() || WaitingEquipment.Due>Sim.ElapsedSeconds() || Sim.Pairs().Active>=0 || (Sim.GroceriesOrdered() && !Sim.GroceriesAtDoor()) || Sim.Kit()==EKit::Ordered || Sim.IsRunning() || Sim.Dispatch()==EDispatch::Scheduled ||
        (Sim.Dispatch()==EDispatch::Collected && !Sim.AtDestination());
    NextSaveAt=Now+.35;
    if (!bForce && !bSaveFailed && !Changed &&
        Save.State.History.Elapsed-Last.State.History.Elapsed<(Timed ? 2. : 30.)) return true;
    Save.SavedUtc=FDateTime::UtcNow().ToUnixTimestamp();
    if (!bSaveFailed && !Changed && Save.State==Last.State && SlotStatus[ActiveSlot]==ESaveStatus::Valid)
        return true;
    CompanyWriter54.Begin(ActiveSlot,Sim.Revision(),MoveTemp(Save),Last,SlotStatus[ActiveSlot]);
    return !bForce || ResolveWrite54(true);
}

void AVectraLab::FinishSession(bool bQuit)
{
    const bool Discard=Confirmation==EPrompt::DiscardExit || Confirmation==EPrompt::DiscardMenu;
    if (Discard) ResolveWrite54(true);
    if (ActiveSlot>=0 && !Discard && !SaveProgress(true))
    {
        Ask(bQuit ? EPrompt::FailedExit : EPrompt::FailedMenu);
        return;
    }
    if (bSettings) SavePreferences();
    ActiveSlot=INDEX_NONE;
    if (bQuit) FPlatformMisc::RequestExit(false);
    else OpenTitle();
}

Vectra::FCompanySave AVectraLab::CaptureCompany()
{
    using namespace Vectra;
    const auto& Sim=Mode->Simulation;
    FCompanySave Save;
    Save.State=Sim.Snapshot();
    Save.ReadMail=ReadMail;
    Save.HomeBits=Home.Pack();
    Save.Work.SpinDue=SpinDue;
    Save.Work.SpinPlace=SpinPlace;
    Save.Work.SpinLit=SpinLit;
    Save.Work.Delivery=WaitingEquipment;
    FMemory::Memcpy(Save.Work.NextModel,PendingModel,sizeof(PendingModel));
    Save.Work.NextFinish=PendingFinish;
    Save.Work.Positioned=1;
    Save.Work.RugX=FreeRug.X;
    Save.Work.RugY=FreeRug.Y;
    Save.Work.RugYaw=FRotator::NormalizeAxis(FreeRug.Z);
    FMemory::Memcpy(Save.Work.Corners,ScrewOrder,sizeof(ScrewOrder));
    Save.Work.Seats=Home.Seats;
    if(Entertainment.CameraRoll)
    {
        Save.Work.Album=Entertainment.CameraRoll->Snapshot();
        Save.Work.Award39=Entertainment.CameraRoll->Award39;
        Save.Work.AwardExtras46=Save.Work.Award39 ? Entertainment.CameraRoll->AwardExtras46 : 0;
    }
    Save.Work.Presets=Presets;
    Save.Work.GarageStyle45=GarageStyle45;
    Save.Work.Living48=Living48;
    Save.Work.Rail=InstrumentSetup;
    Save.Work.MoveInBits=MoveInBits;
    Save.Work.Founder=FounderProfile;
    Save.Work.Guided=bGuided36;
    Save.Work.Landing=bEntry36;
    Save.Work.Reply=EliReply36;
    Save.Work.JulesTopics=JulesTopics;
    Save.Work.Account=Ledger36;
    if(ActiveSlot>=0) Save.Work.Account.Capture(Slots[ActiveSlot].State,Save.State,WorldTime(Sim.ElapsedSeconds()).Day);
    Save.Work.PizzaState=PizzaState;
    Save.Work.PizzaKind=PizzaKind;
    Save.Work.PizzaSlices=PizzaSlices;
    Save.Work.PizzaDue=PizzaDue;
    Save.Work.ActiveTuning=ActiveTuning;
    Save.Work.LastPassingTuning=LastPassingTuning;
    Save.Work.HasLastPassing=HasLastPassing ? 1 : 0;
    Save.Work.Records=PersonalRecords;
    Save.Work.MasteryFlags=MasteryFlags;
    Save.Work.BonusEarnedUSD=BonusEarnedUSD;
    // Never serialize the unconfirmed furniture preview.
    const auto PizzaPoint=PizzaBox.LocationOn(Home.DeskTransform(Home.Seats,Home.Layout()),
        Home.ConsoleDelta(Home.Seats),Save.Work.PizzaYaw);
    Save.Work.PizzaX=float(PizzaPoint.X);
    Save.Work.PizzaY=float(PizzaPoint.Y);
    Save.Work.PizzaZ=float(PizzaPoint.Z);
    Entertainment.Console.ExportBest(Save.Work.ArcadeBest);
    Save.Work.PickedAt=Home.PickedAt;
    Save.Work.Bay=Home.bBayInset ? 1 : 0;
    Save.Work.Bond=Neighborhood.Bond();
    Save.Work.CourtBest=uint32(Court.BestStreak());
    if(Home.bFreeBay)
    {
        Save.Work.HasBayPose=1;
        Save.Work.BayX=Home.SavedBay.X;
        Save.Work.BayY=Home.SavedBay.Y;
        Save.Work.BayAngle=Home.SavedBay.Z;
    }
    Save.Work.Layout=Home.Layout();
    Save.Work.FanOn=bHarborOn ? 1 : 0;
    Save.Work.Kitchen=Kitchen.Snapshot();
    Save.Work.Breakfast=Kitchen.BreakfastSnapshot();
    Save.Work.Recipe=Save.Work.Breakfast ? Kitchen.Recipe() : 0;
    Save.Work.CoffeeProfile=Kitchen.CoffeeProfile();
    Save.Work.Basil=Kitchen.BasilRamen() && (Save.Work.Kitchen&0x6080) ? 1 : 0;
    Save.Work.Egg=Kitchen.EggRamen() && (Save.Work.Kitchen&0x6080) ? 1 : 0;
    Save.Work.SnacksUsed=Neighborhood.SnacksUsed();
    Save.Work.BowlFilled=(Neighborhood.Food() ? Vectra::FWorkshopProgress::PaidBowl : 0) |
        (Neighborhood.MealAlreadyCounted() ? Vectra::FWorkshopProgress::CountedVisit : 0);
    Save.Work.Riser=bRiserSeated && !bRigConnected && Sim.Assembled() && Sim.Dispatch()==EDispatch::Bench ? 1 : 0;
    for (int I=0; I<BoardCount; ++I)
    {
        if (Sim.Kit()==EKit::AtBench && I<=Sim.Tier() && I<Sim.FamilySize())
        {
            if (!Save.State.Stages[I] && bStenciled[I]) Save.Work.Stencils|=uint8(1u<<I);
            if (Save.State.Stages[I]==2 && Prep[I]>0) Save.Work.Pads[I]=PlacedPads[I];
        }
        if (Save.State.Stages[I]>=3) Save.Fasteners|=uint16(ScrewCount[I])<<(3*I);
        if (Save.State.Stages[I]==2) Save.Fasteners|=uint16(Prep[I])<<(9+2*I);
    }
    Save.bCartonOpen=bCartonOpen && Sim.Kit()==EKit::Delivered;
    Save.bRigConnected=bRigConnected && Sim.Dispatch()==EDispatch::Bench && Sim.Assembled();
    Save.bDeskVisited=bDeskVisited;
    Save.bWindowOpen=bWindowOpen;
    Save.bPatioOpen=bPatioOpen;
    if(Sim.GetOrder().IsShipped() && Runs37.Latest.Job==Sim.JobIndex() && Runs37.Latest.Passed)
        Runs37.Shipped[Sim.JobIndex()]=Runs37.Latest;
    Save.Work.Runs37=Runs37;
    SaveBoard37(Save.Work);
    return Save;
}
