// A second fixture builds a high-temperature first order through the normal
// company commands. It never writes a slot or changes the previous garage save.
const auto BeforeRepair45=MakeShared<int>(0);
Check39(79.03f,TEXT("return_claim"),[this,&Sim,BeforeRepair45](){
    if(ActiveSlot!=INDEX_NONE) return false;
    auto Customer45=FCompanySimulation::NewCompany();
    auto& C45=Customer45;
    for(int I45=0;I45<EquipmentCount;++I45) if(!C45.PurchaseEquipment(I45,C45.Revision())) return false;
    if(!C45.Offer(1,0,false,C45.Revision()) || !C45.BuyKit(C45.Revision())) return false;
    C45.Advance(FCompanySimulation::DeliverySeconds);
    if(!C45.Unpack(C45.Revision()) || !C45.TakeKit(C45.Revision()) || !C45.SetDown(C45.Revision())) return false;
    for(int I45=0;I45<C45.Required(MemoryItem)+3;++I45) if(!C45.FitNext(C45.Revision())) return false;
    if(!C45.StartBenchmark(C45.Revision())) return false;
    C45.Advance(FCompanySimulation::BenchmarkSeconds);
    if(!C45.SetCraft(Craft::All,C45.Revision())) return false;
    C45.RecordPeak(60,90,1450);
    if(!C45.LiftCard(C45.Revision())) return false;
    C45.RecordTurn41(35);
    if(!C45.PackCard(C45.Revision()) || !C45.PrintLabel(C45.Revision()) || !C45.TakeLabel(C45.Revision()) ||
       !C45.ApplyLabel(C45.Revision()) || !C45.TakeParcel(C45.Revision()) || !C45.StageBox(C45.Revision()) ||
       !C45.SchedulePickup(C45.Revision())) return false;
    C45.Advance(FCompanySimulation::PickupSeconds);
    C45.Advance(float(C45.EffectiveTransitDuration()));
    C45.Advance(220.f);
    *BeforeRepair45=C45.Cash();
    return Sim.Restore(C45.Snapshot()) && Sim.ServiceStage41(0)==EService41::Claim && Sim.ServiceCost41(0)==12 && Walker->bHasBench;
});
Look(79.31f,-350,-82,-99.f,-43.f);
At(79.57f,[this](){
    const auto Aim45=(Office->GetActorLocation()+FVector(-367.,-184.,57.5)-Walker->EyeLocation()).Rotation();
    Walker->SetLook(Aim45.Yaw,Aim45.Pitch);
});
Key(79.91f,EKeys::E);
Check39(80.35f,TEXT("return_pick"),[this](){return ReturnJob45==0 && ReturnCard45 && !bReturnWork45;});
Look(80.58f,-175,460,0.f,-28.f);
Key(81.07f,EKeys::E);
Check39(81.65f,TEXT("return_inspect"),[this,&Sim,BeforeRepair45](){
    return bReturnWork45 && Sim.Cash()==*BeforeRepair45 && Sim.ServiceStage41(0)==EService41::Inspected;
});
Key(81.90f,EKeys::Enter,2.f);
Shot(84.32f,TEXT("Return45.png"));
Key(84.76f,EKeys::Enter);
Check39(85.45f,TEXT("return_fixed"),[this,&Sim,BeforeRepair45](){
    FCompanySimulation Copy45;
    return !bReturnWork45 && ReturnJob45==INDEX_NONE && Sim.ServiceStage41(0)==EService41::Repaired &&
        Sim.Cash()==*BeforeRepair45-12 && !Sim.Resolve41(0,true,Sim.Revision()) &&
        Copy45.Restore(Sim.Snapshot()) && Copy45.Cash()==Sim.Cash();
});
