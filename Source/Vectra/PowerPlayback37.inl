// Included by the isolated craft QA route only. Register timers synchronously:
// the scheduling helpers refer to the current screenshot readback delay.
const bool Power37=FParse::Param(FCommandLine::Get(),TEXT("VectraPower37"));
const auto Verify37=[this,&Sim,&At,Passed,SaveStage](float Time,const TCHAR* Label,TFunction<bool()> Expect){
    At(Time,[this,&Sim,Passed,Label,Time,Expect,SaveStage](){
        const bool Ok=!bTitle && !bSettings && ActiveSlot==INDEX_NONE && Sim.Starter() && Expect() && (!SaveStage || SaveStage(Label));
        UE_LOG(LogTemp,Display,TEXT("POWER37 %s ok=%d t=%.2f view=%d job=%d fit=%d chips=%d prep=%d screws=%d riser=%d rig=%d serial=%d cash=%d"),
            Label,int(Ok),Time,int(View),Sim.JobIndex(),Sim.Fitted(),Sim.ChipsFitted(),
            int(Prep[Sim.JobIndex()?1:0]),int(ScrewCount[Sim.JobIndex()?1:0]),int(bRiserSeated),
            int(bRigConnected),Runs37.Serial,Sim.Cash());
        if(!Ok)
        {
            *Passed=false;
            UE_LOG(LogTemp,Error,TEXT("Starter path failed at Power37 %s"),Label);
        }
    });
};
if(Power37)
{
    // The only injected assembly fault. The full build above has already
    // demonstrated three good joints. Lower one peak and remove its credit.
    const auto GoodPeak=MakeShared<float>(0.f);
    Verify37(43.46f,TEXT("seed_M02"),[this,&Sim,GoodPeak](){
        if(!ReadyRig37() || Runs37.Serial || !PlacedPads[0].Has(0) || !PlacedPads[0].Has(1) ||
           !Sim.SetCraft(Craft::Prep & ~Craft::Joints,Sim.Revision())) return false;
        *GoodPeak=ChipReflowTempC[0][1];
        ChipReflowTempC[0][2]=176.f;
        auto& D=AssemblyDefects[0];
        D.ColdMask=4;
        D.bColdSolderJoint=true;
        D.PeakReflowTempC=FMath::Max(ChipReflowTempC[0][0],*GoodPeak);
        return *GoodPeak>=215.f && *GoodPeak<=235.f;
    });
    Key(43.77f,EKeys::SpaceBar);
    Verify37(44.52f,TEXT("cold_running"),[this,&Sim](){
        return View==EView::Test && Sim.IsRunning() && Runs37.Active.Id==1 &&
            Runs37.Active.Defects.ColdMask==4 && !Runs37.Latest.Id;
    });
    const auto ColdFault=[this,&Sim](){
        const auto& R=Runs37.Latest;
        // 64% of 240 samples, rounded up. A good 2 GB bank still responds.
        const auto Metrics=R.Sample(1.f).Metrics;
        return R.Job==0 && R.Defects.ColdMask==4 && R.FaultTick==154 && !R.Passed &&
            !R.Score && !R.Challenge && Metrics.Symptom==EBenchSymptom::MemoryContact &&
            Metrics.EffectiveVramGB==2 && BenchFailState==EBenchFailReason::DriverTimeout &&
            !Runs37.Active.Id && !Runs37.Pin.Id && !Sim.IsRunning() && !Sim.HasResult() &&
            !Sim.MeetsSpec() && Sim.Dispatch()==EDispatch::Bench && Sim.Cash()==461;
    };
    Verify37(52.f,TEXT("cold_timed"),[this,ColdFault](){
        return View==EView::Test && Runs37.Latest.Id==1 && ColdFault();
    });
    Shot(52.19f,TEXT("PowerFault.png"));
    Key(52.51f,EKeys::R);
    Verify37(52.96f,TEXT("reset_keeps_fault"),[this,ColdFault](){
        return ColdFault() && AssemblyDefects[0].ColdMask==4;
    });
    Key(53.32f,EKeys::SpaceBar);
    Key(54.14f,EKeys::Escape);
    Verify37(54.94f,TEXT("walk_away"),[this,&Sim](){
        return View==EView::Walk && Sim.IsRunning() && Runs37.Active.Id==2;
    });
    // Set the ordinary pending clock command, not the verdict or the score.
    const auto BeforeSkip37=MakeShared<double>(0.);
    At(55.14f,[this,&Sim,BeforeSkip37](){ *BeforeSkip37=Sim.ElapsedSeconds(); bAdvanceHour=true; });
    Verify37(55.77f,TEXT("cold_clock_skip"),[this,&Sim,ColdFault,BeforeSkip37](){
        const auto& A=Runs37.Latest;
        const auto& B=Runs37.Previous;
        return View==EView::Walk && !bAdvanceHour && Sim.ElapsedSeconds()-*BeforeSkip37>=60.*SecondsPerMinute &&
            ColdFault() && A.Id==2 && B.Id==1 &&
            A.FaultTick==B.FaultTick && A.Defects==B.Defects && A.SQ==B.SQ && A.Tune==B.Tune;
    });
    Verify37(56.13f,TEXT("disk_fault"),[this](){
        FCompanySave Disk;
        if(LoadCompany(1,Disk)!=ESaveStatus::Empty) return false;
        Slots[1]=FCompanySave{};
        SlotStatus[1]=ESaveStatus::Empty;
        ActiveSlot=1;
        const bool Written=SaveProgress(true);
        ActiveSlot=INDEX_NONE;
        return Written && LoadCompany(1,Disk)==ESaveStatus::Valid && Disk.Work.Runs37==Runs37 &&
            Disk.Work.Board37.Samples.Num()==1 && Disk.Work.Board37.Samples[0].Defects.ColdMask==4;
    });
    Verify37(56.85f,TEXT("reopen_company"),[this](){
        OpenTitle();
        if(bTitle && SelectedSlot==1) StartSlot(false);
        const bool Opened=!bTitle && ActiveSlot==1 && !bSaveFailed;
        ActiveSlot=INDEX_NONE;
        return Opened;
    });
    Verify37(57.62f,TEXT("restored_defect"),[this,ColdFault,GoodPeak](){
        return View==EView::Walk && ColdFault() && ReadyRig37() && Runs37.Latest.Id==2 &&
            Runs37.Previous.Id==1 && AssemblyDefects[0]==Runs37.Latest.Defects &&
            ChipReflowTempC[0][1]==*GoodPeak && ChipReflowTempC[0][2]==176.f &&
            PlacedPads[0].Has(0) && PlacedPads[0].Has(1);
    });
    Look(57.93f,-175,460,0.f,-28.f);
    Key(58.23f,EKeys::E);
    Key(59.24f,EKeys::U);
    Verify37(59.61f,TEXT("unplug"),[this,&Sim](){
        return View==EView::Lab && !bRigConnected && IsSecured() && Sim.Assembled();
    });
    Key(59.85f,EKeys::U);
    Key(61.55f,EKeys::U);
    Key(62.08f,EKeys::U);
    Verify37(62.50f,TEXT("cooler_off"),[this,&Sim](){
        return Sim.Fitted()==2 && !ScrewCount[0] && Prep[0]==2 && PlacedPads[0].Count()==2 &&
            AssemblyDefects[0].ColdMask==4 && !Sim.HasResult();
    });
    Key(62.81f,EKeys::J);
    Verify37(63.20f,TEXT("isolate_M02"),[this,GoodPeak](){
        return !Prep[0] && PlacedPads[0].Has(0) && !PlacedPads[0].Has(1) &&
            ChipReflowTempC[0][1]==*GoodPeak && ChipReflowTempC[0][2]==25.f;
    });
    Shot(63.43f,TEXT("PowerRepair.png"));
    Key(64.15f,EKeys::Enter,3.34f);
    Verify37(67.79f,TEXT("reheated_M02"),[this,GoodPeak](){
        return Prep[0]==1 && !AssemblyDefects[0].ColdMask && !AssemblyDefects[0].bColdSolderJoint &&
            ChipReflowTempC[0][1]==*GoodPeak && ChipReflowTempC[0][2]>=215.f && ChipReflowTempC[0][2]<=235.f;
    });
    Stroke(68.05f,MemoryPad(1)+FVector(0.,0.,-1.31),.52f);
    Key(69.01f,EKeys::Enter,1.f);
    Verify37(70.27f,TEXT("restored_prep"),[this,&Sim](){
        return Prep[0]==3 && Sim.CraftMarksForJob(0)==Craft::Prep && !Sim.HasResult() &&
            PlacedPads[0].Count()==2 && AssemblyDefects[0].ThermalPasteCoverage>=.90f;
    });
    Drop(70.61f,580,440,3,2);
    Drop(71.67f,580,440,4,2);
    At(72.81f,[this](){TestPointer={1040,449};bTestPointer=bTestPress=bTestHeld=true;});
    Fasten(73.29f,true);
    Stroke(76.72f,{-5.95,-3.7,-1.47},.5f,5);
    Key(77.88f,EKeys::SpaceBar);
    Verify37(78.85f,TEXT("repair_needs_retest"),[this,&Sim](){
        return View==EView::Test && ReadyRig37() && !Sim.HasResult() && !Sim.IsRunning() &&
            Runs37.Serial==2 && Runs37.Latest.FaultTick==154 && Sim.Cash()==461;
    });
    // Rejoin the exact Eli pass, pin, late printer, pickup and approval sequence.
    ReadbackDelay+=36.f;
}

// Called after the normal shipping controls have collected and approved
// Eli's order. StarterPlayback's Check helper intentionally requires job 0.
const auto Nora37=[&](){
    const auto Eli=MakeShared<FRun37>();
    const auto StockRun37=MakeShared<FRun37>();
    const auto Tuned=MakeShared<FRun37>();
    const auto PreBonusCash=MakeShared<int32>(0);
    const auto Save37=[this](){
        if(SlotStatus[1]!=ESaveStatus::Valid || ActiveSlot!=INDEX_NONE) return false;
        ActiveSlot=1;
        const bool Written=SaveProgress(true);
        ActiveSlot=INDEX_NONE;
        FCompanySave Disk;
        return Written && LoadCompany(1,Disk)==ESaveStatus::Valid && Disk.Work.Runs37==Runs37;
    };
    Verify37(69.75f,TEXT("Eli_shipped"),[this,&Sim,Eli,Save37](){
        *Eli=Runs37.Latest;
        return Save37() && Eli->Id==3 && Eli->Job==0 && Eli->Passed && Eli->FaultTick<0 &&
            Eli->Defects.ColdMask==0 && Eli->Premium==24 && Eli->Net==108 && Eli->Spec.MemoryGB==4 &&
            Runs37.Previous.FaultTick==154 && Runs37.Pin==*Eli && Runs37.Shipped[0]==*Eli &&
            Sim.Statement().Orders==1 && Sim.Cash()==648;
    });
    At(69.93f,[Passed](){ UE_LOG(LogTemp,Display,TEXT("CRAFT_QA STARTER_PASS %d"),int(*Passed)); });
    Look(70.08f,-165,-32,5.55f,-16.f);
    Key(70.42f,EKeys::E);
    Key(71.43f,EKeys::Three);
    Click(71.99f,1250,664);
    Verify37(72.52f,TEXT("Nora_referral"),[this,&Sim](){
        return View==EView::Desk && bMailOpen && InboxRow==3 && Sim.CanBeginNextOrder();
    });
    Shot(72.77f,TEXT("NoraBrief.png"));
    // A custom profile on the prior card must never silently follow the buyer.
    At(72.82f,[this](){ ActiveTuning={10,125,0,0,9}; });
    Key(72.90f,EKeys::Enter);
    Verify37(73.56f,TEXT("Nora_accepted"),[this,&Sim](){
        return ActiveTuning.IsStock() && !HasLastPassing && bSupplierTab && Sim.JobIndex()==1 && Sim.GetOrder().Lab.Selection()==1 &&
            Sim.Cash()==648 && Sim.Required(2)==4 && Sim.CartTotal()==0 && Sim.Kit()==EKit::Empty &&
            Sim.GetOrder().Lab.Board().PowerWatts==120 && !IsSecured() && !bRigConnected;
    });
    for(int I=0;I<PartCount;++I) Key(73.9f+I*.43f,EKeys::A);
    Verify37(76.02f,TEXT("Nora_cart"),[&Sim,PreBonusCash](){
        *PreBonusCash=648-Sim.PartsCost();
        return Sim.CartReady() && Sim.CartTotal()==Sim.PartsCost() && Sim.CartCount(2)==4 && Sim.Cash()==648;
    });
    Shot(76.08f,TEXT("NoraCart.png"));
    Key(76.27f,EKeys::B);
    Verify37(76.69f,TEXT("Nora_checkout"),[this,&Sim,PreBonusCash](){
        return bOrdersTab && Sim.Kit()==EKit::Ordered && Sim.Cash()==*PreBonusCash;
    });
    Key(76.97f,EKeys::Escape);
    Key(77.34f,EKeys::Escape);
    At(77.68f,[&Sim](){ Sim.Advance(FCompanySimulation::DeliverySeconds); });
    Look(77.85f,-295,-65,-59.f,-46.f);
    Key(78.22f,EKeys::E);
    Key(78.83f,EKeys::E,3.70f);
    Verify37(82.85f,TEXT("Nora_stored"),[&Sim](){
        return Sim.Kit()==EKit::Stored && Sim.UnpackedCount()==8;
    });
    Look(83.02f,-295,-65,-113.f,-28.f);
    Key(83.35f,EKeys::E);
    Look(83.89f,-175,460,0.f,-28.f);
    Key(84.20f,EKeys::E);
    Key(84.95f,EKeys::E);
    Verify37(85.84f,TEXT("Nora_empty_mat"),[this,&Sim](){
        return View==EView::Lab && Sim.Kit()==EKit::AtBench && !Sim.Fitted() && NeedsStencil();
    });
    Key(86.14f,EKeys::Enter,.91f);
    // Quick Fit unlocked by the first sale, once for the die and once per bank.
    for(int I=0;I<=4;++I)
    {
        const float T=87.52f+I*.68f;
        Key(T,EKeys::F);
        Verify37(T+.43f,TEXT("Nora_fit"),[this,&Sim,I](){
            return !NeedsStencil() && Sim.ChipsFitted()==I && Sim.Fitted()==(I==4 ? 2 : 1);
        });
    }
    Key(91.07f,EKeys::Enter,14.70f);
    Verify37(106.12f,TEXT("Nora_joints"),[this](){
        if(Prep[1]!=1 || AssemblyDefects[1].ColdMask) return false;
        for(int I=0; I<=4; ++I)
            if(ChipReflowTempC[1][I]<215.f || ChipReflowTempC[1][I]>235.f) return false;
        return true;
    });
    for(int I=0;I<4;++I) Key(106.46f+I*.66f,EKeys::Enter,.30f);
    Verify37(109.14f,TEXT("Nora_pads"),[this](){return Prep[1]==2 && PlacedPads[1].Count()==4;});
    Key(109.38f,EKeys::Enter,1.f);
    Key(110.86f,EKeys::F);
    Verify37(111.36f,TEXT("Nora_prep"),[this,&Sim](){
        return Prep[1]==3 && AssemblyDefects[1].bCoolerFilmRemoved && Sim.CraftMarksForJob(1)==Craft::Prep;
    });
    Key(111.62f,EKeys::F);
    Key(112.34f,EKeys::F);
    Key(113.10f,EKeys::Enter);
    for(int I=0;I<4;++I) Key(113.70f+I*.76f,EKeys::Enter,.32f);
    Verify37(116.78f,TEXT("Nora_four_screws"),[this,&Sim](){
        return Sim.Assembled() && IsSecured() && DriverStart<0. && !bRiserSeated && !bRigConnected;
    });
    Stroke(117.07f,{-5.95,-3.7,-1.47},.52f,5);
    Key(118.11f,EKeys::SpaceBar);
    Verify37(118.49f,TEXT("partial_lead_denied"),[this,&Sim](){
        return View==EView::Lab && bRiserSeated && !bRigConnected && !ReadyRig37() &&
            !Sim.IsRunning() && !Sim.HasResult() && Runs37.Serial==3;
    });
    Shot(118.70f,TEXT("NoraLead.png"));
    Stroke(119.32f,{6.45,5.78,-.89},.52f,6);
    At(120.35f,[this](){
        bTestPointer=bTestPress=true;
        TestPointer=PowerPoint37;
    });
    At(120.56f,[this](){bTestPointer=bTestPress=false;});
    Verify37(121.23f,TEXT("Nora_power"),[this](){
        return View==EView::Test && ReadyRig37() && ActiveTuning==FGpuTuning::Stock() && Runs37.Active.Id==4;
    });
    Shot(121.24f,TEXT("NoraPost.png"));
    Verify37(134.39f,TEXT("Nora_stock"),[this,&Sim,Eli,StockRun37,PreBonusCash](){
        *StockRun37=Runs37.Latest;
        return View==EView::Test && StockRun37->Job==1 && StockRun37->Id==4 && StockRun37->Passed && StockRun37->FaultTick<0 &&
            StockRun37->Spec.MemoryGB==8 && StockRun37->Tune==FGpuTuning::Stock() && StockRun37->PeakWatts>115.f &&
            !StockRun37->Challenge && Runs37.Previous==*Eli && Runs37.Pin==*Eli && Runs37.Shipped[0]==*Eli &&
            !Sim.TuningBonusSpent() && Sim.Cash()==*PreBonusCash;
    });
    Shot(134.59f,TEXT("NoraStock.png"));
    Key(134.93f,EKeys::M);
    // Increment controls in Relay's tuning strip. No direct tuning writes.
    for(int I=0;I<3;++I) Click(135.54f+I*.41f,530,594);
    for(int I=0;I<2;++I) Click(136.90f+I*.41f,146,684);
    Verify37(137.73f,TEXT("Nora_pin_and_sliders"),[this,StockRun37](){
        return Runs37.Pin==*StockRun37 && Runs37.Latest==*StockRun37 &&
            ActiveTuning.ClockOffsetMHz()==75 && ActiveTuning.PowerLimitPct==90 && !ActiveTuning.MemClockSteps;
    });
    Key(138.09f,EKeys::SpaceBar);
    Verify37(150.85f,TEXT("Nora_hairpin"),[this,&Sim,StockRun37,Tuned,PreBonusCash](){
        *Tuned=Runs37.Latest;
        return Tuned->Job==1 && Tuned->Id==5 && Tuned->Passed && Tuned->FaultTick<0 &&
            Tuned->Spec==StockRun37->Spec && Tuned->SQ==StockRun37->SQ && Tuned->Defects==StockRun37->Defects &&
            Tuned->Tune.ClockOffsetMHz()==75 && Tuned->Tune.PowerLimitPct==90 &&
            Tuned->Hairpin>=60.f && Tuned->PeakWatts<=115.f && Tuned->Score==Sim.GetOrder().Lab.LastScore() &&
            Runs37.Previous==*StockRun37 && Runs37.Pin==*StockRun37 && Tuned->Challenge==25 &&
            Sim.TuningBonusSpent()==25 && Sim.Cash()==*PreBonusCash+25 && Sim.Statement().Orders==1;
    });
    Shot(151.03f,TEXT("NoraTuned.png"));
    Click(151.55f,1170,800);
    Verify37(152.30f,TEXT("Nora_repeat_started"),[this,&Sim](){
        return Sim.IsRunning() && Runs37.Active.Id==6 && Runs37.Active.Job==1;
    });
    Verify37(164.28f,TEXT("Nora_paid_once"),[this,&Sim,StockRun37,Tuned,Eli,PreBonusCash,Save37](){
        const auto& R=Runs37.Latest;
        return R.Id==6 && R.Job==1 && R.Passed && !R.Challenge && R.Score==Tuned->Score &&
            R.Tune==Tuned->Tune && R.Hairpin==Tuned->Hairpin && R.PeakWatts==Tuned->PeakWatts &&
            Runs37.Previous==*Tuned && Runs37.Pin==*StockRun37 && Runs37.Shipped[0]==*Eli &&
            Sim.Cash()==*PreBonusCash+25 && Sim.TuningBonusSpent()==25 && Sim.Statement().Orders==1 && Save37();
    });
    Shot(164.46f,TEXT("NoraRepeat.png"));
    Key(165.10f,EKeys::H);
    // Select the bottom edge of the last visible row first. This used
    // to highlight the best run but miss the click, especially at 4K.
    Click(165.42f,212.,746.);
    At(165.68f,[this,Passed](){
        if(!bTestLog || LogLayout!=108) { *Passed=false; UE_LOG(LogTemp,Error,TEXT("Relay history last row missed")); }
    });
    Key(165.79f,EKeys::Three);
    Key(166.03f,EKeys::F);
    Verify37(166.37f,TEXT("Nora_same_board"),[this](){
        return bTestLog && LogLayout==102 && Runs37.Pin.Id==4 && LogPosition*12.f>=7.1f && LogPosition*12.f<=8.4f;
    });
    Shot(166.49f,TEXT("NoraCompare.png"));
    Key(166.83f,EKeys::Four);
    Shot(167.31f,TEXT("EliCompare.png"));
    Key(167.71f,EKeys::Enter);
    Key(168.54f,EKeys::Tab);
    Key(168.94f,EKeys::Right);
    Verify37(169.22f,TEXT("keyboard_draft_only"),[this,&Sim](){
        return !bTestLog && ActiveTuning.ClockOffsetMHz()==100 && Runs37.Latest.Tune.ClockOffsetMHz()==75 &&
            Sim.MeetsSpec() && Runs37.Latest.Score==Sim.GetOrder().Lab.LastScore();
    });
    Verify37(169.58f,TEXT("pin_reload"),[this,&Sim](){
        const auto Expected=Runs37;
        OpenTitle();
        if(bTitle) { SelectedSlot=1; StartSlot(false); }
        const bool Opened=!bTitle && ActiveSlot==1 && !bSaveFailed;
        ActiveSlot=INDEX_NONE;
        return Opened && Expected==Runs37 && Sim.MeetsSpec() && Sim.TuningBonusSpent()==25 && ReadyRig37();
    });
    // After the sale challenge, check real repair input in the isolated QA profile.
    At(170.04f,[this](){
        bMuted=true; bReducedMotion=true;
        GConfig->SetString(TEXT("Workshop.Bindings"),TEXT("Tool"),TEXT("K"),GGameUserSettingsIni);
        GConfig->SetString(TEXT("Workshop.Bindings"),TEXT("Undo"),TEXT("V"),GGameUserSettingsIni);
        Walker->Bindings.Load();
    });
    Look(170.25f,-175,460,0.f,-28.f);
    Key(170.65f,EKeys::R);
    Key(171.53f,EKeys::V);
    Verify37(171.89f,TEXT("remap_disconnect"),[this,&Sim](){
        return bReducedMotion && bMuted && View==EView::Lab && !bRigConnected && IsSecured() &&
            Sim.MeetsSpec() && Walker->Bindings.Bench(EKeys::Enter)==EKeys::K;
    });
    Key(172.05f,EKeys::V);
    Verify37(172.62f,TEXT("broken_seal_save"),[this,&Sim,Save37](){
        return !ScrewCount[1] && !Sim.HasResult() && Sim.TuningBonusSpent()==25 &&
            !ReadyRig37() && !Sim.CertifiedPremium() && Save37();
    });
    Key(172.95f,EKeys::V);
    Key(173.47f,EKeys::V);
    const auto OriginalPeak=MakeShared<float>(0.f);
    Verify37(174.02f,TEXT("two_joints"),[this,&Sim,OriginalPeak](){
        if(Sim.Fitted()!=2 || PlacedPads[1].Count()!=4 || Sim.HasResult() || Prep[1]!=2) return false;
        *OriginalPeak=ChipReflowTempC[1][3];
        auto& D=AssemblyDefects[1];
        D.ColdMask=6; D.bColdSolderJoint=true;
        ChipReflowTempC[1][1]=169.f; ChipReflowTempC[1][2]=181.f;
        Sim.SetCraft(Sim.CraftMarksForJob(1)&~Craft::Joints,Sim.Revision());
        return *OriginalPeak>=215.f;
    });
    const auto PickJoint37=[this,&At](float Time,int Site){
        At(Time,[this,Site](){
            const FVector Mark=MemoryPad(Site-1)+FVector(.64,-.62,-1.385);
            const auto V=ViewCamera->GetActorQuat().UnrotateVector(BenchPose().TransformPosition(Mark)-ViewCamera->GetActorLocation());
            const double Focal=800./FMath::Tan(FMath::DegreesToRadians(double(ViewCamera->GetCameraComponent()->FieldOfView)*.5));
            bTestPointer=bTestPress=true;
            TestPointer=FVector2D(800.+V.Y*Focal/V.X,450.-V.Z*Focal/V.X);
        });
        At(Time+.14f,[this](){bTestPointer=bTestPress=false;});
    };
    PickJoint37(174.39f,2);
    Verify37(174.74f,TEXT("picked_second"),[this,Save37](){
        return BenchRepairSlot[1]==3 && !Prep[1] && PlacedPads[1].Count()==3 && !PlacedPads[1].Has(1) &&
            ChipReflowTempC[1][1]==169.f && ChipReflowTempC[1][2]==25.f && Save37();
    });
    Key(174.94f,EKeys::K,3.14f);
    Verify37(178.39f,TEXT("first_still_bad"),[this,OriginalPeak,Save37](){
        return Prep[1]==1 && AssemblyDefects[1].ColdMask==2 && AssemblyDefects[1].bColdSolderJoint &&
            ChipReflowTempC[1][1]==169.f && ChipReflowTempC[1][2]>=215.f &&
            ChipReflowTempC[1][3]==*OriginalPeak && PlacedPads[1].Count()==3 && Save37();
    });
    PickJoint37(178.82f,1);
    Key(179.40f,EKeys::K,3.14f);
    Verify37(182.98f,TEXT("both_fixed"),[this,&Sim,OriginalPeak,Save37](){
        return Prep[1]==1 && !AssemblyDefects[1].ColdMask && !AssemblyDefects[1].bColdSolderJoint &&
            PlacedPads[1].Count()==2 && PlacedPads[1].Has(2) && PlacedPads[1].Has(3) &&
            ChipReflowTempC[1][3]==*OriginalPeak && !Sim.MeetsSpec() && Runs37.Pin.Id==4 &&
            Sim.TuningBonusSpent()==25 && Save37();
    });
    Verify37(183.43f,TEXT("rework_reload"),[this,&Sim,OriginalPeak](){
        OpenTitle();
        if(bTitle) { SelectedSlot=1; StartSlot(false); }
        const bool Opened=!bTitle && ActiveSlot==1 && !bSaveFailed;
        ActiveSlot=INDEX_NONE;
        return Opened && Sim.Fitted()==2 && !Sim.MeetsSpec() && Runs37.Pin.Id==4 &&
            PlacedPads[1].Count()==2 && Prep[1]==1 && ChipReflowTempC[1][3]==*OriginalPeak &&
            Sim.TuningBonusSpent()==25 && !AssemblyDefects[1].ColdMask;
    });
    // Test injected pointer paint under zoom on the repaired board. Seed a rogue
    // conductive droplet separately, without granting a paid interface kit.
    Look(184.03f,-175,460,0.f,-28.f);
    Key(184.4f,EKeys::E);
    Key(185.52f,EKeys::K,.31f); Key(186.16f,EKeys::K,.31f);
    Verify37(186.76f,TEXT("pads_refit"),[this](){
        return Prep[1]==2 && View==EView::Lab && PlacedPads[1].Count()==4 &&
            AssemblyDefects[1].ThermalPasteCoverage==0.f && !AssemblyDefects[1].bThermalPasteApplied;
    });
    Key(186.98f,EKeys::RightMouseButton,1.77f);
    At(187.40f,[this](){
        const auto V=ViewCamera->GetActorQuat().UnrotateVector(BenchPose().TransformPosition(FVector(0.,0.,-1.385))-ViewCamera->GetActorLocation());
        const double Focal=800./FMath::Tan(FMath::DegreesToRadians(double(ViewCamera->GetCameraComponent()->FieldOfView)*.5));
        bTestPointer=bTestPress=bTestHeld=true;
        TestPointer=FVector2D(800.+V.Y*Focal/V.X,450.-V.Z*Focal/V.X);
    });
    At(187.75f,[this](){ bTestPointer=bTestPress=bTestHeld=false; });
    Verify37(188.08f,TEXT("zoom_paint"),[this](){
        const float Coverage=AssemblyDefects[1].ThermalPasteCoverage;
        UE_LOG(LogTemp,Display,TEXT("POWER37 brush zoom=%.3f die=%.5f"),BenchZoomAlpha,Coverage);
        return BenchZoomAlpha>.85f && Coverage>.003f && Coverage<.08f && !AssemblyDefects[1].bLiquidMetalShort;
    });
    const auto CleanCenter=MakeShared<float>(0.f);
    Verify37(189.11f,TEXT("spill_saved"),[this,CleanCenter,Save37](){
        *CleanCenter=AssemblyDefects[1].ThermalPasteCoverage;
        const FVector2D Spot(.06,.50);
        StampPasteCanvas(1,Spot,Spot,true,false);
        return AssemblyDefects[1].bLiquidMetalShort && Save37();
    });
    Key(189.45f,EKeys::B);
    Verify37(189.8f,TEXT("no_tape_over_spill"),[this](){
        return !AssemblyDefects[1].bBarrierTapeApplied && AssemblyDefects[1].bLiquidMetalShort;
    });
    Key(190.05f,EKeys::C);
    Key(190.46f,EKeys::K,.65f);
    Verify37(191.48f,TEXT("swab_spill"),[this,CleanCenter,Save37](){
        UE_LOG(LogTemp,Display,TEXT("POWER37 swab=%d spill=%d die=%.5f previous=%.5f held=%d charge=%.2f"),int(bAlcoholEraser),
            int(AssemblyDefects[1].bLiquidMetalShort),AssemblyDefects[1].ThermalPasteCoverage,*CleanCenter,int(bToolHeld),ToolCharge);
        return bAlcoholEraser && !AssemblyDefects[1].bLiquidMetalShort &&
            AssemblyDefects[1].ThermalPasteCoverage==*CleanCenter && *CleanCenter>0.f && Save37();
    });
    Key(191.82f,EKeys::C);
    Key(192.23f,EKeys::K,1.f);
    Verify37(193.56f,TEXT("refresh_compound"),[this](){
        return Prep[1]==3 && AssemblyDefects[1].ThermalPasteCoverage==1.f &&
            !AssemblyDefects[1].bLiquidMetalShort && !bAlcoholEraser;
    });
    // A replacement cold plate ships with the liner still attached.
    At(193.78f,[this,&Sim](){
        AssemblyDefects[1].bCoolerFilmRemoved=false;
        Sim.SetCraft(Sim.CraftMarksForJob(1)&~Craft::Film,Sim.Revision());
    });
    Key(194.06f,EKeys::K);
    Key(194.52f,EKeys::K);
    Verify37(194.94f,TEXT("missed_liner"),[this,&Sim](){
        return Sim.Fitted()==3 && !AssemblyDefects[1].bCoolerFilmRemoved &&
            !(Sim.CraftMarksForJob(1)&Craft::Film) && !ReadyRig37();
    });
    Key(195.21f,EKeys::V);
    Key(195.82f,EKeys::K,1.f);
    Click(197.26f,1405,465);
    Verify37(197.69f,TEXT("peel_tab"),[this,&Sim](){
        return Sim.Fitted()==2 && Prep[1]==3 && AssemblyDefects[1].bCoolerFilmRemoved &&
            !bPartLatched && !bHoldingPart && !Sim.HasResult() && (Sim.CraftMarksForJob(1)&Craft::Film);
    });
    At(198.30f,[Passed](){
        UE_LOG(LogTemp,Display,TEXT("CRAFT_QA RESULT %d"),int(*Passed));
        if(*Passed) UE_LOG(LogTemp,Display,TEXT("VECTRA_POWER37_PASS"));
        FPlatformMisc::RequestExit(false);
    });
};
