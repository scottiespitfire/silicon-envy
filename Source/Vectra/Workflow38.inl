// Included only inside the non-shipping, isolated Starter/Craft fixture.
// Capture validated save records at real steps. The driver later copies one
// into a new QA profile. Never read a player's company or write over a slot.
const bool Record38=FParse::Param(FCommandLine::Get(),TEXT("VectraRecord38"));
FString Stage38;
const bool Restore38=FParse::Value(FCommandLine::Get(),TEXT("VectraResume38="),Stage38);
if(Record38 || Restore38)
{
    if(Record38==Restore38 || !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")) ||
       !FParse::Param(FCommandLine::Get(),TEXT("VectraPower37")) ||
       !FParse::Param(FCommandLine::Get(),TEXT("unattended")))
    {
        UE_LOG(LogTemp,Error,TEXT("Starter path failed at isolated workflow flags"));
        FPlatformMisc::RequestExit(false);
        return;
    }
}
if(Record38)
{
    SaveStage=[this](const TCHAR* Step){
        struct FMark38 {const TCHAR* AtStep; const TCHAR* Name;};
        static const FMark38 Marks[]={
            {TEXT("fresh Eli request"),TEXT("arrival")},
            {TEXT("Eli checkout reserves the next kit"),TEXT("order")},
            {TEXT("open delivered carton"),TEXT("unbox")},
            {TEXT("enter actual workshop"),TEXT("mat")},
            {TEXT("all three reflow peaks"),TEXT("pads")},
            {TEXT("both pads aligned"),TEXT("paste")},
            {TEXT("removed backing"),TEXT("cooler")},
            {TEXT("Relay ready"),TEXT("power")},
            {TEXT("disk_fault"),TEXT("fault")},
            {TEXT("Eli_pin"),TEXT("shipping")},
            {TEXT("Eli_shipped"),TEXT("approval")},
            {TEXT("Nora_accepted"),TEXT("offers")},
            {TEXT("Nora_empty_mat"),TEXT("stencil")},
            {TEXT("Nora_joints"),TEXT("memory")},
            {TEXT("Nora_four_screws"),TEXT("cables")},
            {TEXT("Nora_stock"),TEXT("benchmark")},
            {TEXT("Nora_paid_once"),TEXT("tuned")},
            {TEXT("both_fixed"),TEXT("tim")}
        };
        for(const auto& Mark:Marks)
        {
            if(FCString::Strcmp(Step,Mark.AtStep)) continue;
            auto Snapshot=CaptureCompany();
            Snapshot.SavedUtc=FDateTime::UtcNow().ToUnixTimestamp();
            if(SlotStatus[1]==ESaveStatus::Valid)
                Snapshot.Work.Account.Capture(Slots[1].State,Snapshot.State,WorldTime(Mode->Simulation.ElapsedSeconds()).Day);
            if(!WriteStage38(Mark.Name,Snapshot)) return false;
            UE_LOG(LogTemp,Display,TEXT("QA38 recorded %s"),Mark.Name);
            return true;
        }
        return true;
    };
}
if(Restore38)
{
    At(.65f,[this,&Sim,Stage38,Passed](){
        OpenTitle();
        SelectedSlot=0;
        StartSlot(false);
        const auto Matches38=[this,&Sim,&Stage38](){
            const auto& Run=Runs37.Latest;
            if(Sim.JobIndex()==0)
            {
                if(Stage38==TEXT("arrival")) return !Sim.Fitted() && Sim.Kit()==EKit::Empty && Sim.Cash()==750;
                if(Stage38==TEXT("order")) return Sim.Kit()==EKit::Ordered && Sim.Cash()==461;
                if(Stage38==TEXT("unbox")) return Sim.Kit()==EKit::Delivered && bCartonOpen;
                if(Stage38==TEXT("mat")) return Sim.Kit()==EKit::AtBench && !Sim.Fitted();
                if(Stage38==TEXT("pads")) return Sim.Fitted()==2 && Prep[0]==1 && PlacedPads[0].Count()==0;
                if(Stage38==TEXT("paste")) return Sim.Fitted()==2 && Prep[0]==2 && PlacedPads[0].Count()==2;
                if(Stage38==TEXT("cooler")) return Prep[0]==3 && AssemblyDefects[0].bCoolerFilmRemoved;
                if(Stage38==TEXT("power")) return ReadyRig37() && !Runs37.Serial;
                if(Stage38==TEXT("fault")) return ReadyRig37() && Run.Id==2 && !Run.Passed && Run.FaultTick==154;
                if(Stage38==TEXT("approval")) return Sim.FirstApproved() && Sim.Cash()==648 && Sim.CanBeginNextOrder() && Runs37.Shipped[0].Id==3;
                if(Stage38==TEXT("shipping")) return Run.Id==3 && Run.Passed && Runs37.Pin.Id==3 && Sim.MeetsSpec();
            }
            if(Sim.JobIndex()!=1 || Runs37.Shipped[0].Id!=3) return false;
            if(Stage38==TEXT("offers")) return Sim.Kit()==EKit::Empty && Sim.Cash()==648;
            if(Stage38==TEXT("stencil")) return Sim.Kit()==EKit::AtBench && !Sim.Fitted();
            if(Stage38==TEXT("memory")) return Sim.Fitted()==2 && Prep[1]==1 && !PlacedPads[1].Count();
            if(Stage38==TEXT("cables")) return IsSecured() && !bRigConnected && !bRiserSeated;
            if(Stage38==TEXT("benchmark")) return ReadyRig37() && Run.Id==4 && Run.Passed && !Sim.TuningBonusSpent();
            if(Stage38==TEXT("tuned")) return ReadyRig37() && Run.Id==6 && Run.Passed && Sim.TuningBonusSpent()==25;
            return Stage38==TEXT("tim") && Sim.Fitted()==2 && PlacedPads[1].Count()==2 && Prep[1]==1 &&
                Runs37.Pin.Id==4 && Sim.TuningBonusSpent()==25 && !AssemblyDefects[1].ColdMask;
        };
        const bool OK=Matches38() && !bTitle && ActiveSlot==0 && !bSaveFailed && SlotStatus[0]==ESaveStatus::Valid &&
            View==EView::Walk && Sim.Starter() && Sim.Cash()==Slots[0].State.Cash &&
            Runs37==Slots[0].Work.Runs37 && Sim.Fitted()==Slots[0].State.Stages[Sim.JobIndex()];
        ActiveSlot=INDEX_NONE;
        UE_LOG(LogTemp,Display,TEXT("QA38 restore %s ok=%d job=%d cash=%d fit=%d prep=%d"),*Stage38,int(OK),
            Sim.JobIndex(),Sim.Cash(),Sim.Fitted(),int(Prep[Sim.JobIndex()?1:0]));
        if(!OK) *Passed=false;
    });
    if(Stage38==TEXT("tim"))
    {
        // Reproduce the remapped pad-to-paste boundary using actual input
        // dispatch in the offscreen window, with no test-pointer overrides.
        At(1.10f,[this](){
            GConfig->SetString(TEXT("Workshop.Bindings"),TEXT("Tool"),TEXT("K"),GGameUserSettingsIni);
            Walker->Bindings.Load();
        });
        Look(1.22f,-175,460,0.f,-28.f);
        Key(1.60f,EKeys::E);
        Key(2.75f,EKeys::K,.31f); Key(3.40f,EKeys::K,.31f);
        At(4.05f,[this,Passed](){
            const bool OK=View==EView::Lab && Prep[1]==2 && PlacedPads[1].Count()==4 &&
                AssemblyDefects[1].ThermalPasteCoverage==0.f && !bTestPointer;
            UE_LOG(LogTemp,Display,TEXT("QA38 pads ok=%d"),int(OK));
            if(!OK) *Passed=false;
        });

        const auto Pointer38=[this,Passed](int Phase,double Dx){
            auto* Client=GetWorld()->GetGameViewport();
            if(!Client || !Client->GetWindow() || !Client->GetGameViewportWidget() || bTestPointer ||
               !FSlateApplication::IsInitialized()) { *Passed=false; return; }
            auto& App=FSlateApplication::Get();
            App.UsePlatformCursorForCursorUser(false);
            if(App.IsUsingPlatformCursorForCursorUser()) { *Passed=false; return; }
            const auto& Geo=Client->GetGameViewportWidget()->GetCachedGeometry();
            const auto V=ViewCamera->GetActorQuat().UnrotateVector(BenchPose().TransformPosition(
                FVector(Dx,0.,-1.385))-ViewCamera->GetActorLocation());
            const double Focal=Geo.GetLocalSize().X*.5/FMath::Tan(FMath::DegreesToRadians(
                double(ViewCamera->GetCameraComponent()->FieldOfView)*.5));
            if(V.X<=0 || Focal<=0){ *Passed=false; return; }
            const FVector2D Pos=Geo.LocalToAbsolute(FVector2D(Geo.GetLocalSize())*.5+FVector2D(V.Y,-V.Z)*(Focal/V.X));
            const FVector2D Prev=App.GetCursorPos();
            App.SetCursorPos(Pos);
            App.ProcessMouseMoveEvent(FPointerEvent(0,Pos,Prev,App.GetPressedMouseButtons(),EKeys::Invalid,0.f,FModifierKeysState()));
            if(Phase==4) App.OnMouseDown(Client->GetWindow()->GetNativeWindow(),EMouseButtons::Right,Pos);
            if(Phase==5) App.OnMouseUp(EMouseButtons::Right,Pos);
            if(Phase==1) App.OnMouseDown(Client->GetWindow()->GetNativeWindow(),EMouseButtons::Left,Pos);
            if(Phase==3) App.OnMouseUp(EMouseButtons::Left,Pos);
            const bool Down=App.GetPressedMouseButtons().Contains(EKeys::LeftMouseButton);
            UE_LOG(LogTemp,Display,TEXT("QA38 input phase=%d x=%.1f y=%.1f held=%d viewport=%d coverage=%.5f"),
                Phase,Pos.X,Pos.Y,int(Down),int(PlayerOwner->IsInputKeyDown(EKeys::LeftMouseButton)),AssemblyDefects[1].ThermalPasteCoverage);
            if(Down!=(Phase==1 || Phase==2)) *Passed=false;
        };
        At(4.30f,[Pointer38](){ Pointer38(4,0.); });
        At(6.45f,[Pointer38](){ Pointer38(5,0.); });
        At(4.84f,[Pointer38](){ Pointer38(0,-.35); });
        At(5.04f,[Pointer38](){ Pointer38(1,-.35); });
        const auto First38=MakeShared<float>(0.f);
        At(5.24f,[this,First38](){ *First38=AssemblyDefects[1].ThermalPasteCoverage; });
        for(int I=1;I<=5;++I)
            At(5.24f+I*.10f,[Pointer38,I](){ Pointer38(2,-.35+I*.14); });

        const auto Released38=MakeShared<float>(0.f);
        At(5.92f,[this,Released38,Pointer38](){
            Pointer38(3,.35);
            *Released38=AssemblyDefects[1].ThermalPasteCoverage;
        });
        At(6.04f,[Pointer38](){
            Pointer38(0,-.9);
        });
        At(6.32f,[this,First38,Released38,Passed](){
            const auto& D=AssemblyDefects[1];
            const bool OK=!bTestPointer && !bTestHeld && *First38>.003f && *Released38>*First38 &&
                *Released38==D.ThermalPasteCoverage && !D.bLiquidMetalShort && BenchZoomAlpha>.85f &&
                !PlayerOwner->IsInputKeyDown(EKeys::LeftMouseButton);
            UE_LOG(LogTemp,Display,TEXT("QA38 stroke ok=%d initial=%.5f final=%.5f released=%.5f zoom=%.2f"),
                int(OK),*First38,*Released38,D.ThermalPasteCoverage,BenchZoomAlpha);
            if(!OK) *Passed=false;
        });
        for(int I=0;I<8;++I)
            At(5.01f+I*.16f,[I](){
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Motion38_%d.png"),I),false,false);
            });
    }
    else if(Stage38==TEXT("unbox"))
    {
        Look(1.15f,-295,-65,-59.f,-46.f);
        Key(1.60f,EKeys::E,3.64f);
        At(5.65f,[&Sim,Passed](){ if(Sim.Kit()!=EKit::Stored || Sim.UnpackedCount()!=6) *Passed=false; });
    }
    else if(Stage38==TEXT("mat") || Stage38==TEXT("stencil"))
    {
        Look(1.15f,-175,460,0.f,-28.f);
        Key(1.60f,EKeys::E);
        At(2.50f,[this,Passed](){ if(View!=EView::Lab || !NeedsStencil()) *Passed=false; });
    }
    if(Stage38==TEXT("tim"))
        At(6.88f,[this,Passed](){
            if(BenchZoomAlpha>.15f || PlayerOwner->IsInputKeyDown(EKeys::RightMouseButton)) *Passed=false;
        });
    if(Stage38==TEXT("power"))
    {
        At(1.23f,[this,&Sim,Passed](){
            bRigConnected=bRiserSeated=false;
            ScrewCount[0]=0;
            if(!Sim.ScorchPower41(0) || !Sim.UndoFit(Sim.Revision()) || !Sim.UndoFit(Sim.Revision())) *Passed=false;
            bVrmScorched[0]=true;
            Prep[0]=2;
            SetView(EView::Lab);
        });
        Key(2.62f,EKeys::Enter,1.32f);
        Shot(4.32f,TEXT("Regulator41.png"));
        At(4.58f,[this,&Sim,Passed](){
            const bool Good=Service41.Confirming && Sim.PowerDamaged41(0) && Sim.Cash()==461;
            UE_LOG(LogTemp,Display,TEXT("QA41 exposed=%d confirm=%d cash=%d ok=%d"),int(Sim.PowerDamaged41(0)),int(Service41.Confirming),Sim.Cash(),int(Good));
            if(!Good) *Passed=false;
        });
        Key(4.92f,EKeys::Enter);
        At(5.60f,[this,&Sim,Passed](){
            const bool Good=!Sim.PowerDamaged41(0) && !bVrmScorched[0] && Sim.Cash()==443 && !Sim.HasResult() && !Sim.LiftCard(Sim.Revision());
            UE_LOG(LogTemp,Display,TEXT("QA41 replaced=%d cash=%d"),int(Good),Sim.Cash());
            if(!Good) *Passed=false;
        });
    }
    float Exit39=8.32f;
#include "EngineeringPlayback39.inl"
    if(Stage38==TEXT("mat") && FPlatformMisc::GetEnvironmentVariable(TEXT("VECTRA_MANUAL46"))==TEXT("1"))
    {
#include "ManualPlayback46.inl"
    }
    Shot(Exit39-1.36f,TEXT("Restored38.png"));
    At(Exit39,[Passed](){
        if(*Passed) { UE_LOG(LogTemp,Display,TEXT("VECTRA_RESUME38_PASS")); }
        else UE_LOG(LogTemp,Error,TEXT("Starter path failed at QA38 targeted route"));
        FPlatformMisc::RequestExit(false);
    });
    return;
}
