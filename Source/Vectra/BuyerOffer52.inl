// Non-shipping TestStarter. Build the first receipt in the isolated company
// using the normal contract commands. Never use a player slot or assign a grade.
Check(.35f,TEXT("Eli sale and five-star introduction"),[this,&Sim](){
    if(View!=EView::Walk || Sim.Cash()!=750 || Sim.ApprovedCount()!=0) return false;
    for(int Item52=0;Item52<EquipmentCount;++Item52)
        if(!Sim.PurchaseEquipment(Item52,Sim.Revision())) return false;
    if(!Sim.BuyKit(Sim.Revision())) return false;
    Sim.Advance(FCompanySimulation::DeliverySeconds);
    if(!Sim.Unpack(Sim.Revision()) || !Sim.TakeKit(Sim.Revision()) || !Sim.SetDown(Sim.Revision())) return false;
    for(int Fit52=0;Fit52<Sim.Required(MemoryItem)+3;++Fit52)
        if(!Sim.FitNext(Sim.Revision())) return false;
    FBenchTuningConfig Config52;
    Config52.Product=Sim.BuildSpec();
    const auto Run52=ReadBenchmarkRun(Sim.GetOrder().Lab.Board(),{},1.f,Config52,FAssemblyDefects::Clean());
    if(!Run52.Stable || !Run52.Final.PassedSpec || !Sim.StartBenchmark(Sim.Revision())) return false;
    Sim.ScheduleBenchmark(Run52.FirstFaultTick,Run52.Final.Metrics.TunedScore);
    Sim.Advance(FCompanySimulation::BenchmarkSeconds);
    if(!Sim.MeetsSpec() || !Sim.SetCraft(Craft::All,Sim.Revision()) ||
       !Sim.LiftCard(Sim.Revision()) || !Sim.PackCard(Sim.Revision()) || !Sim.PrintLabel(Sim.Revision()) ||
       !Sim.TakeLabel(Sim.Revision()) || !Sim.ApplyLabel(Sim.Revision()) || !Sim.TakeParcel(Sim.Revision()) ||
       !Sim.StageBox(Sim.Revision()) || !Sim.SchedulePickup(Sim.Revision())) return false;
    Sim.Advance(FCompanySimulation::PickupSeconds);
    if(Sim.Cash()!=648 || Sim.Lead52(0)!=-1 || Sim.CanBeginNextOrder()) return false;
    Sim.Advance(float(Sim.EffectiveTransitDuration()));
    SyncWorkshop();
    return Sim.ApprovedCount()==1 && Sim.RatingFor(0)==5 && Sim.Lead52(0)==3 && Sim.Lead52(1)==-1 &&
        Sim.PriceFor(0)==189 && Sim.CraftPremium(0)==24 && Sim.ProductCost(0)==105 && Sim.DealNet(0)==108 &&
        Sim.Cash()==648 && Sim.Statement().Orders==1;
});

// Use the real desk, click Mail and open Eli's receipt. The blank second
// lead must not trigger Nora's stock action or charge for Hana's parts.
Look(.68f,-165.,-32.,5.55f,-16.2f);
Key(1.02f,EKeys::E);
Check(1.92f,TEXT("desktop with unread feedback"),[this](){
    return View==EView::Desk && bDesktop && !(ReadMail&8);
});
Click(2.08f,193.,165.);
Key(2.58f,EKeys::Enter);
const auto Receipt52=[this,&Sim](){
    const unsigned Before52=Sim.Revision();
    const auto Offer52=Sim.PreviewBrief52(0);
    UE_LOG(LogTemp,Display,TEXT("BUYER52 receipt stars=%d paid=%d net=%d referral=%d gb=%d quote=%d parts=%d margin=%d cash=%d"),
        Sim.RatingFor(0),Sim.PriceFor(0)+Sim.CraftPremium(0),Sim.DealNet(0),Offer52.Buyer,Offer52.GB,
        Offer52.Pickup,Offer52.PartsUSD,Offer52.Margin(),Sim.Cash());
    return View==EView::Desk && !bDesktop && bMailOpen && InboxRow==0 && (ReadMail&8) && !bAlbum39 &&
        Sim.CanBeginNextOrder() && Sim.RatingFor(0)==5 && Offer52.Affordable && !Offer52.Repeat &&
        Offer52.Buyer==3 && Offer52.GB==8 && Offer52.Pickup==286 && Offer52.PartsUSD==150 &&
        Offer52.Margin()==136 && Sim.PreviewBrief52(1).Buyer<0 && Sim.Cash()==648 && Sim.Revision()==Before52;
};
Check(3.02f,TEXT("Hana quote in the five-star receipt"),Receipt52);
Click(3.26f,960.,616.);
Check(3.65f,TEXT("blank second referral is inert"),Receipt52);
Shot(3.81f,TEXT("Buyer52Receipt.png"));

// The standard Check helper pins job zero. From this click forward the
// active edition must be the second one, with the first receipt untouched.
const auto Verify52=[this,&At,&Sim,Passed](float Time52,const TCHAR* Step52,TFunction<bool()> Expect52){
    At(Time52,[this,&Sim,Passed,Step52,Expect52](){
        if(!bTitle && !bSettings && ActiveSlot==INDEX_NONE && View==EView::Desk &&
           Sim.JobIndex()==1 && Sim.GetOrder().Lab.Selection()==1 && Sim.ApprovedCount()==1 &&
           Sim.RatingFor(0)==5 && Sim.DealNet(0)==108 && Sim.Statement().Orders==1 && Expect52()) return;
        *Passed=false;
        UE_LOG(LogTemp,Error,TEXT("Starter path failed at %s (job %d buyer %d cash %d cart %d supplier %d orders %d)"),
            Step52,Sim.JobIndex(),Sim.BuildSpec().Buyer,Sim.Cash(),Sim.CartTotal(),int(bSupplierTab),int(bOrdersTab));
    });
};
// Default and explicit selection must resolve to the same quote. The
// optional pointer variant preserves the original direct-row regression.
if(FParse::Param(FCommandLine::Get(),TEXT("BuyerRow53"))) Click(4.10f,1034.,568.);
else Key(4.10f,EKeys::Enter);
const auto Hana52=[&Sim](){
    const auto& Card52=Sim.BuildSpec();
    return Card52.Buyer==3 && Card52.Bid==Sim.PriceLimit(3) && Card52.Power==2 && Card52.Cooler==2 &&
        Sim.Foundry().Fans(1)==3 && Sim.Capacity(1)==8 && Sim.PriceFor(1)==286 && Sim.PartsCost()==150 &&
        Sim.ProductCost(1)==150 && Sim.DealNet(1)==136 && Sim.CraftPremium(1)==0;
};
const auto EmptyDraft52=[this,&Sim,Hana52](){
    return bSupplierTab && !bMailOpen && !bHouseholdShop && VenturePage==INDEX_NONE && Hana52() &&
        Sim.Kit()==EKit::Empty && !Sim.CartTotal() && Sim.Cash()==648;
};
Verify52(4.51f,TEXT("receipt opens a free Hana draft"),EmptyDraft52);
Click(4.88f,1284.,711.);
Verify52(5.26f,TEXT("checkout rejects an incomplete Hana cart"),EmptyDraft52);
for(int Line52=0;Line52<PartCount;++Line52) Key(5.52f+Line52*.42f,EKeys::A);
Verify52(7.62f,TEXT("full cart matches Mail before payment"),[this,&Sim,Hana52](){
    return bSupplierTab && Hana52() && Sim.CartReady() && Sim.CartTotal()==150 && Sim.Cash()==648;
});
Shot(7.78f,TEXT("Buyer52Draft.png"));
Click(8.12f,1284.,711.);
Verify52(8.64f,TEXT("only checkout debits the quoted parts cost"),[this,&Sim,Hana52](){
    UE_LOG(LogTemp,Display,TEXT("BUYER52 confirmed buyer=%d quote=%d parts=%d margin=%d cash=%d"),
        Sim.BuildSpec().Buyer,Sim.PriceFor(1),Sim.CartTotal(),Sim.DealNet(1),Sim.Cash());
    return bOrdersTab && Hana52() && Sim.Kit()==EKit::Ordered && Sim.Cash()==498 && Sim.CartTotal()==150;
});
At(9.f,[Passed](){
    if(*Passed) { UE_LOG(LogTemp,Display,TEXT("VECTRA_BUYER52_PASS")); }
    else { UE_LOG(LogTemp,Error,TEXT("Starter path failed at Buyer52")); }
    FPlatformMisc::RequestExit(false);
});
