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
