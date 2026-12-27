// The same signed study remains selected when returning from the path.
// Record progress only on receipt, never from a prospect or a pending test.
const int32 Delivered=Sim.JobIndex()+int32(Sim.AtDestination());
const int32 PlanCount=Sim.JobCount();
const int32 PlanTarget=FMath::Min(Delivered,PlanCount-1);
const bool PairsReady=Sim.PairUnlocked();
const bool NeedsSetup=!Sim.Equipment().BuildReady();
const bool ReviewMail=Sim.CanBeginNextOrder() || !Purchased || HasReply;
auto Destination=[&](int32 Row)
{
    const int32 Buyer=Sim.Foundry().Cards[Row].Buyer;
    if (Buyer) return FString(Buyer==1 ? TEXT("Jae Park") : TEXT("Sam Rivera"));
    const int32 GBSize=Sim.JobBoard(Row).MemoryGB;
    return FString(GBSize==4 ? TEXT("Eli") : GBSize==8 ? TEXT("Nora") :
        (Delivered>=2 || Row<=Delivered) ? TEXT("Maya (Northline)") : TEXT("Retail partner"));
};
ResearchUI.Rect(116,264,870,490,StudioPanel);
ResearchUI.Type(TEXT("CUSTOMER APPROVALS"),146,302,21,StudioWhite,700);
ResearchUI.Type(Digits(Delivered)+TEXT(" / ")+Digits(PlanCount),950,302,23,StudioLime,600,1);
ResearchUI.Rect(146,331,804,4,StudioRule);
if(Delivered) ResearchUI.Rect(146,331,804.f*Delivered/PlanCount,4,StudioLime);
for(int32 I=0;I<PlanCount;++I)
{
    const int32 TestScore=Sim.Foundry().Cards[I].Score;
    const bool Done=I<Delivered,Next=I==Delivered;
    const float RowY=378.f+I*68.f;
    const auto InkColor=Done || Next ? StudioWhite : StudioMuted;
    if(Next) ResearchUI.Rect(136,RowY-29,828,58,StudioRule);
    ResearchUI.Type(Done ? TEXT("APPROVED") : Next ? TEXT("CURRENT") : TEXT("LOCKED"),150,RowY,18,
        Done || Next ? StudioLime : StudioMuted);
    ResearchUI.Type(Destination(I),293,RowY,22,InkColor,600,0,164);
    ResearchUI.Type(GB(Sim.Capacity(I)),484,RowY,21,InkColor);
    ResearchUI.Type(Digits(TestScore ? TestScore : Sim.JobBoard(I).Score)+TEXT(" pts"),710,RowY,20,InkColor,500,1);
    ResearchUI.Type(Money(Sim.DealNet(I))+TEXT(" margin"),944,RowY,20,InkColor,500,1,199);
}
ResearchUI.Body(TEXT("Roadmap:  Apartment  →  Garage  →  Warehouse  →  Campus  →  Mega Corp"),146,723,18,StudioMuted,0,792);
ResearchUI.Body(TEXT("Untested scores use the reference build. Margins include earned craft bonuses."),146,681,18,StudioMuted,0,792);
ResearchUI.Rect(1010,264,468,490,StudioPanel);
ResearchUI.Type(PairsReady ? TEXT("PARTNER PRODUCTION") : TEXT("NEXT DELIVERY"),1040,302,20,StudioLime);
const int32 PlanCapacity=Sim.Capacity(PlanTarget);
ResearchUI.Type(PairsReady ? TEXT("Two cards per contract") : Destination(PlanTarget)+TEXT("  /  ")+GB(PlanCapacity),
    1040,350,27,StudioWhite,700,0,405);
const auto Cedar=Vectra::FPairOrders::Quote(Vectra::PairCedar);
const auto Financed=Vectra::FPairOrders::Quote(Vectra::PairJon);
const auto MarginLine=[&](const FString& What,int Value,int Y)
{
    ResearchUI.Body(What,1040,Y,21,StudioBody,0,273);
    ResearchUI.Type(Money(Value),1447,Y,22,StudioWhite,500,1);
};
if(PairsReady)
{
    MarginLine(TEXT("Fund Cedar yourself"),Cedar.Upfront,405);
    MarginLine(TEXT("Self-funded profit"),Cedar.Profit,451);
    MarginLine(TEXT("Profit with Jon"),Financed.Profit,497);
}
else
{
    MarginLine(TEXT("Parts budget"),Sim.ProductCost(PlanTarget),405);
    MarginLine(TEXT("Pickup payment"),Sim.PriceFor(PlanTarget)+Sim.CraftPremium(PlanTarget),451);
    MarginLine(TEXT("Order margin"),Sim.DealNet(PlanTarget),497);
    if(Sim.JobBoard(PlanTarget).MemoryGB==32)
        ResearchUI.Body(TEXT("OC Champion bonus paid separately"),1040,518,16,StudioLime,0,405);
}
ResearchUI.Rect(1040,534,408,1,StudioRule);
ResearchUI.Body(PairsReady ? TEXT("Jon covers the initial cost.") : TEXT("1 active order at a time — approval unlocks"),1040,570,21,StudioMuted,0,405);
ResearchUI.Type(PairsReady ? Money(Financed.Fee)+TEXT(" fee per financed pair") :
    PlanTarget+1<PlanCount ? Destination(PlanTarget+1)+TEXT("  /  ")+GB(Sim.Capacity(PlanTarget+1))
    : FString(TEXT("Partner production")),1040,607,23,StudioWhite,600,0,405);
const bool PathHot=Over(1040,652,408,62);
ResearchUI.Field(1040,652,408,62,PathHot ? StudioLime : StudioRule,StudioInk,PathHot);
ResearchUI.Type(NeedsSetup ? TEXT("ENTER   EQUIP WORKSHOP") : PairsReady ? TEXT("ENTER   PAIR CONTRACTS") :
    ReviewMail ? TEXT("ENTER   OPEN MAIL") : TEXT("ENTER   VIEW ORDER"),1063,683,21,StudioWhite,600,0,330);
ResearchUI.Arrow(1415,683,StudioLime,9);
if((Click && PathHot) || Pressed(EKeys::Enter))
{
    OpenPage(NeedsSetup ? 8 : PairsReady ? 3 : ReviewMail ? 1 : 3);
    if(!NeedsSetup && PairsReady) bPairView=true;
    else if(!NeedsSetup && ReviewMail) {InboxRow=0;bMailOpen=true;ReadMail|=CustomerBit;}
    VisualStudy=0;
    AllowClickAt=Clock+.52;
}
return;
