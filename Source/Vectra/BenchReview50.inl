// TestStarter, isolated QA. Independent first contracts, always with an empty save slot.
// Only the assembly is seeded. Relay produces its own result, trace, bonus and review.
const auto Prepare50=[this,&Sim](int Case50)
{
    if(View!=EView::Walk || ActiveSlot!=INDEX_NONE) return false;
    const bool Reflow50=Case50==3;
    Sim=FCompanySimulation::NewCompany();
    for(int I50=0;I50<EquipmentCount;++I50)
        if(!Sim.PurchaseEquipment(I50,Sim.Revision())) return false;
    if(!Sim.Offer(1,0,false,Sim.Revision()) || (Case50==2 && !Sim.SetCapacity(true,Sim.Revision())) ||
       !Sim.BuyKit(Sim.Revision())) return false;
    Sim.Advance(FCompanySimulation::DeliverySeconds);
    if(!Sim.Unpack(Sim.Revision()) || !Sim.TakeKit(Sim.Revision()) || !Sim.SetDown(Sim.Revision())) return false;
    const int Fits50=Sim.Required(MemoryItem)+(Reflow50 ? 1 : 3);
    for(int I50=0;I50<Fits50;++I50) if(!Sim.FitNext(Sim.Revision())) return false;
    if(!Reflow50 && Case50 && !Sim.SetCraft(Craft::Prep,Sim.Revision())) return false;

    Runs37={};
    ResetJobTune40();
    CurrentSiliconQuality(0);
    CurrentAssemblyDefects(0);
    ResetAssemblyDefects(0,Reflow50);
    bStenciled[0]=true;
    Prep[0]=Reflow50 ? 0 : 3;
    ScrewCount[0]=Reflow50 ? 0 : 4;
    bRigConnected=!Reflow50;
    bRiserSeated=bTestLog=bBenchGuide=bCraftEvaluated=false;
    bRecordPrompt46=true;
    WalkPrompt46.Reset();
    SyncWorkshop();
    RefreshParts(false);
    SetView(Reflow50 ? EView::Lab : EView::Test);
    return Walker->bHasBench && (Reflow50 ? Sim.Fitted()==2 && !NeedsStencil() : ReadyRig37());
};
if(FParse::Param(FCommandLine::Get(),TEXT("VectraRepair52")))
{
    // Start with a real passing lap. Push the memory slider with the +
    // button, then compare a protected scan without replacing the lap.
    const auto Lap52=MakeShared<FRun37>();
    const auto Cash52=MakeShared<int>(0);
    Look(.35f,-175.,460.,0.f,-28.f);
    Check(.75f,TEXT("repair rig ready"),[Prepare50](){return Prepare50(2);});
    Key(1.70f,EKeys::SpaceBar);
    Check(2.23f,TEXT("repair baseline running"),[this,&Sim](){
        if(!Sim.IsRunning() || !Runs37.Active.Id) return false;
        Sim.Advance(FCompanySimulation::BenchmarkSeconds-1.2f);
        return Sim.IsRunning();
    });
    Check(3.68f,TEXT("capture certified baseline"),[this,&Sim,Lap52,Cash52](){
        *Lap52=Runs37.Latest;
        *Cash52=Sim.Cash();
        return View==EView::Test && Runs37.BestCertified50() && Lap52->Passed && ActiveTuning.IsStock();
    });
    for(int I52=0;I52<10;++I52) Click(4.f+.30f*I52,982.,594.);
    Check(7.f,TEXT("memory slider reaches +500"),[this](){return ActiveTuning.MemClockSteps==10;});
    Key(7.25f,EKeys::D);
    Key(7.65f,EKeys::Two);
    Key(8.05f,EKeys::SpaceBar);
    Key(9.25f,EKeys::C);
    Check(9.61f,TEXT("cannot compare incomplete check"),[this](){
        return RelayPanel39.Page==2 && RelayPanel39.Running && !RelayPanel39.Comparison52.Ticks;
    });
    Check(14.48f,TEXT("tuned scan has timing errors"),[this](){
        const auto& Scan52=RelayPanel39.Data;
        return !RelayPanel39.Running && Scan52.Finished52(2) && Scan52.TimingErrors52 && Scan52.Errors>0;
    });
    Key(14.75f,EKeys::C);
    Check(15.12f,TEXT("stock comparison preserves tuning and certified lap"),[this,&Sim,Lap52,Cash52](){
        const auto& Stock52=RelayPanel39.Comparison52;
        UE_LOG(LogTemp,Display,TEXT("REPAIR52 errors=%d stock=%d ticks=%d retained=%d"),
            RelayPanel39.Data.Errors,Stock52.Errors,Stock52.Ticks,int(Runs37.Latest==*Lap52));
        return Stock52.Clear(2) && RelayPanel39.Data.Errors>0 && ActiveTuning.MemClockSteps==10 &&
            Runs37.Latest==*Lap52 && Runs37.BestCertified50() && Sim.Cash()==*Cash52 && Sim.MeetsSpec();
    });
    Shot(15.22f,TEXT("Repair52Stock.png"));
    Click(16.55f,1060.,797.);
    Check(16.89f,TEXT("hide comparison by pointer"),[this](){
        return !RelayPanel39.Comparison52.Ticks && RelayPanel39.Data.Errors>0;
    });
    Key(17.10f,EKeys::D);
    Key(17.52f,EKeys::Escape);
    Look(18.10f,-175.,460.,0.f,-28.f);

    // Finish a real sweep early. Both banks are cold, the GPU is set.
    // Fit pads before repair to prove that only the selected pad lifts.
    Check(18.60f,TEXT("fresh two-bank reflow"),[Prepare50](){return Prepare50(3);});
    Key(19.65f,EKeys::Enter,2.98f);
    Click(23.06f,1345.,400.);
    Check(23.62f,TEXT("two open joints after early finish"),[this](){
        return Prep[0]==1 && AssemblyDefects[0].EffectiveColdMask()==6 &&
            Bench39::Joint(ChipReflowTempC[0][0])==Bench39::EHeat::Target;
    });
    Key(23.94f,EKeys::Enter);
    Key(24.40f,EKeys::Enter);
    Key(24.90f,EKeys::Tab);
    Check(25.20f,TEXT("Tab highlights M01 without lifting"),[this](){
        return Prep[0]==2 && Gesture40.RepairFocus52==1 && PlacedPads[0].Count()==2;
    });
    Key(25.44f,EKeys::Tab);
    Check(25.74f,TEXT("Tab highlights M02 without lifting"),[this](){
        return Gesture40.RepairFocus52==2 && PlacedPads[0].Count()==2 && !BenchRepairSlot[0];
    });
    Shot(25.85f,TEXT("Repair52Focus.png"));
    Key(27.22f,EKeys::J);
    Check(27.55f,TEXT("only M02 pad lifts"),[this](){
        return !Prep[0] && BenchRepairSlot[0]==3 && PlacedPads[0].Has(0) && !PlacedPads[0].Has(1) &&
            ChipReflowTempC[0][2]==25.f && AssemblyDefects[0].EffectiveColdMask()==6;
    });
    Key(27.86f,EKeys::Enter,3.15f);
    Check(31.42f,TEXT("M02 conducts while M01 still needs repair"),[this,&Sim](){
        UE_LOG(LogTemp,Display,TEXT("REPAIR52 remaining=%d pads=%d M02=%.1f"),
            int(AssemblyDefects[0].EffectiveColdMask()),PlacedPads[0].Count(),double(ChipReflowTempC[0][2]));
        return Prep[0]==1 && !BenchRepairSlot[0] && AssemblyDefects[0].EffectiveColdMask()==2 &&
            PlacedPads[0].Count()==1 && PlacedPads[0].Has(0) && !(Sim.CraftMarksForJob(0)&Craft::Joints) &&
            Bench39::Joint(ChipReflowTempC[0][2])==Bench39::EHeat::Target;
    });
    Key(31.76f,EKeys::J);
    Key(32.25f,EKeys::Enter,3.15f);
    Check(35.88f,TEXT("second repair restores joint mark only"),[this,&Sim](){
        return Prep[0]==1 && !BenchRepairSlot[0] && !AssemblyDefects[0].EffectiveColdMask() &&
            !PlacedPads[0].Count() && (Sim.CraftMarksForJob(0)&(Craft::Joints|Craft::Pads))==Craft::Joints;
    });
    At(36.25f,[Passed](){
        if(*Passed) { UE_LOG(LogTemp,Display,TEXT("VECTRA_REPAIR52_PASS")); }
        else { UE_LOG(LogTemp,Error,TEXT("Starter path failed at Repair52")); }
        FPlatformMisc::RequestExit(false);
    });
    return;
}
for(int Case50=0;Case50<3;++Case50)
{
    const float T50=.75f+7.f*Case50;
    const FString Name50=Case50==0 ? TEXT("Jae50Score4") : Case50==1 ? TEXT("Jae50Certified4") : TEXT("Jae50Certified8");
    Look(T50-.35f,-175.,460.,0.f,-28.f);
    Check(T50,TEXT("Jae stock assembly"),[Prepare50,Case50](){return Prepare50(Case50);});
    Key(T50+.95f,EKeys::SpaceBar);
    Check(T50+1.48f,TEXT("Relay armed"),[this,&Sim](){
        if(View!=EView::Test || !Sim.IsRunning() || !Runs37.Active.Id) return false;
        // Skip idle time only. Normal simulation ticks finish the run.
        Sim.Advance(FCompanySimulation::BenchmarkSeconds-1.2f);
        return Sim.IsRunning();
    });
    Check(T50+2.88f,TEXT("Jae pre-lift review"),[this,&Sim,Case50](){
        const auto& R50=Runs37.Latest;
        const int Turn50=Runs37.PreviewTurn50(Sim);
        const auto Draft50=FRunBook37::JaeDraft50(Sim,Case50==2);
        const int Stars50=Sim.RatingFor(0,Turn50);
        UE_LOG(LogTemp,Display,TEXT("BENCH50 case=%d GB=%d measured=%.2f draft=%.2f preview=%d marks=%d stars=%d net=%d premium=%d"),
            Case50,Sim.Capacity(0),double(R50.Hairpin),double(Draft50.TurnLow),Turn50,int(Runs37.Marks40),Stars50,R50.Net,R50.Premium);
        return View==EView::Test && Sim.MeetsSpec() && R50.Id && R50.Passed && Sim.Dispatch()==EDispatch::Bench &&
            Sim.Capacity(0)==(Case50==2 ? 8 : 4) && !Sim.TurnFPS41(0) && Turn50==int(R50.Hairpin) &&
            Turn50==int(Draft50.TurnLow) && Turn50>0 && (Turn50>=Sim.TurnGoal41(0))==(Case50==2) &&
            bool(Runs37.Marks40&Craft::Stable)==bool(Case50) && Runs37.BestCertified50()==bool(Case50) &&
            Stars50==3+Case50 && R50.Net==Sim.ProjectedProfit(0) && R50.Net==Draft50.BaseNet+R50.Premium &&
            (R50.Premium>0)==bool(Case50);
    });
    Shot(T50+3.04f,Name50+TEXT("Relay.png"));
    Key(T50+3.34f,EKeys::B);
    Check(T50+4.05f,TEXT("Jae card still on mat"),[this](){return View==EView::Lab && IsSecured();});
    Shot(T50+4.15f,Name50+TEXT("Mat.png"));
    Key(T50+4.39f,EKeys::Escape);
    Look(T50+4.94f,-175.,460.,0.f,-28.f);
    Check(T50+5.28f,TEXT("Jae pickup prompt"),[this,&Sim,Case50](){
        UE_LOG(LogTemp,Display,TEXT("BENCH50 prompt=%s"),*WalkPrompt46);
        return View==EView::Walk && !Sim.TurnFPS41(0) &&
            WalkPrompt46.Contains(Case50 ? TEXT("certified") : TEXT("Score only"));
    });
    Shot(T50+5.36f,Name50+TEXT("Lift.png"));
    Key(T50+5.58f,EKeys::E);
    Check(T50+5.93f,TEXT("Jae review survives actual lift"),[this,&Sim,Case50](){
        return Sim.Dispatch()==EDispatch::Carrying && Sim.TurnFPS41(0)==int(Runs37.Latest.Hairpin) &&
            Sim.RatingFor(0)==3+Case50 && Sim.PriorityMet(0)==(Case50==2);
    });
    Key(T50+6.14f,EKeys::E);
    Check(T50+6.53f,TEXT("Jae return restores preview"),[this,&Sim,Case50](){
        return Sim.Dispatch()==EDispatch::Bench && !Sim.TurnFPS41(0) && Runs37.PreviewTurn50(Sim)>0 &&
            Sim.RatingFor(0,Runs37.PreviewTurn50(Sim))==3+Case50;
    });
}

// Stop accessible sweep after two sites. Deliberately overheat the last package
// with the physical wand. A burnt site can be released but never earns a mark.
Check(21.8f,TEXT("fresh Jae solder sites"),[Prepare50](){return Prepare50(3);});
Key(22.85f,EKeys::Enter,5.55f);
const auto Heat50=[this](){
    Bench39::FHeatCount50 Counts50;
    for(int I50=0;I50<3;++I50) Counts50.Read(ChipReflowTempC[0][I50]);
    UE_LOG(LogTemp,Display,TEXT("BENCH50 reflow=%.1f/%.1f/%.1f set=%d cold=%d burnt=%d"),
        ChipReflowTempC[0][0],ChipReflowTempC[0][1],ChipReflowTempC[0][2],Counts50.Set,Counts50.Cold,Counts50.Burnt);
    return Counts50;
};
Check(28.78f,TEXT("assisted sweep paused"),[this,Heat50](){
    const auto Counts50=Heat50();
    return !Prep[0] && Counts50.Set==2 && Counts50.Cold==1 && !Counts50.Releasable();
});
Shot(28.90f,TEXT("Jae50Paused.png"));
At(29.20f,[this](){
    bTestPress=bTestPointer=bTestHeld=true;
    TestPointer=FVector2D(92,229);
});
At(29.43f,[this](){
    const auto Site50=BenchPose().TransformPosition(MemoryPad(1)+FVector(0.,0.,-1.474));
    const auto V50=ViewCamera->GetActorQuat().UnrotateVector(Site50-ViewCamera->GetActorLocation());
    const double Lens50=800./FMath::Tan(FMath::DegreesToRadians(double(ViewCamera->GetCameraComponent()->FieldOfView)*.5));
    TestPointer=FVector2D(800.+V50.Y*Lens50/V50.X,450.-V50.Z*Lens50/V50.X);
});
Check(33.18f,TEXT("two set sites and one burnt while held"),[this,Heat50](){
    const auto Counts50=Heat50();
    return Counts50.Set==2 && Counts50.Burnt==1 && Counts50.Releasable() && !Prep[0] &&
        bToolHeld && bReflowHeatActive && !bBenchKeyTool && AssemblyDefects[0].bBoardScorch;
});
Shot(33.29f,TEXT("Jae50Burnt.png"));
At(33.56f,[this](){ bTestHeld=false; });
At(33.76f,[this](){ bTestPointer=false; });
Check(34.33f,TEXT("release retains scorch without joint mark"),[this,&Sim](){
    return Prep[0]==1 && !bReflowHeatActive && AssemblyDefects[0].bBoardScorch && !(Sim.CraftMarksForJob(0)&Craft::Joints);
});
Shot(34.48f,TEXT("Jae50Rework.png"));
At(35.8f,[Passed](){
    if(*Passed) { UE_LOG(LogTemp,Display,TEXT("VECTRA_BENCH_REVIEW50_PASS")); }
    else { UE_LOG(LogTemp,Error,TEXT("Starter path failed at bench review 50")); }
    FPlatformMisc::RequestExit(false);
});
