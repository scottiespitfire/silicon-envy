// The same signed study remains selected when returning from the path.
// Record progress only on receipt, never from a prospect or a pending test.
const int32 Delivered=Sim.JobIndex()+int32(Sim.AtDestination());
const int32 PlanCount=Sim.JobCount();
const int32 PlanTarget=FMath::Min(Delivered,PlanCount-1);
const auto Budget40=[&](int32 Job40)
{
    return Sim.CanBeginNextOrder() && Job40==Sim.JobIndex()+1 ? Sim.NextPartsCost() : Sim.ProductCost(Job40);
};
const bool PairsReady=Sim.PairUnlocked();
const bool NeedsSetup=!Sim.Equipment().BuildReady();
const bool ReviewMail=Sim.CanBeginNextOrder() || !Purchased || HasReply;
auto Destination=[&](int32 Row)
{
    const int32 Buyer=Sim.Foundry().Cards[Row].Buyer;
    if (Buyer) return FString(UTF8_TO_TCHAR(Sim.BuyerName(Row,Buyer)));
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
    const float RowY=373.f+I*64.f;
    const auto InkColor=Done || Next ? StudioWhite : StudioMuted;
    if(Next) ResearchUI.Rect(136,RowY-29,828,58,StudioRule);
    ResearchUI.Type(Done ? TEXT("APPROVED") : !Next ? TEXT("LOCKED") : Sim.CanBeginNextOrder() ? TEXT("OFFER") : Paid ? TEXT("PAID") : Purchased ? TEXT("ORDER") : TEXT("DRAFT"),150,RowY,18,
        Done || Next ? StudioLime : StudioMuted);
    ResearchUI.Type(Destination(I),293,RowY,22,InkColor,600,0,164);
    ResearchUI.Type(GB(Sim.Capacity(I)),484,RowY,21,InkColor);
    ResearchUI.Type(Digits(TestScore ? TestScore : Sim.JobBoard(I).Score)+TEXT(" pts"),710,RowY,20,InkColor,500,1);
    const int32 Awards40=Done || (Paid && I==Sim.JobIndex()) ? Sim.CraftPremium(I) : I==Sim.JobIndex() ? Sim.CertifiedPremium() : 0;
    ResearchUI.Type(Money(Sim.PriceFor(I)+Awards40-Budget40(I))+TEXT(" margin"),944,RowY,20,InkColor,500,1,199);
}
// The property and terms come from the same company that signs the quote.
// These shortcuts only open a review. They never authorize a purchase.
const bool AtGarage45=Sim.InGarage43();
const bool NeedsRig45=!Sim.Expansion43().Has(1);
const bool MissingReflow45=!Sim.Expansion43().Has(0);
const bool Working45=Sim.Line45().Active>=0;
const bool ShowRAndD45=!PairsReady && !Sim.Research42().Released;
const int Page45=AtGarage45 ? (Working45 || !MissingReflow45 ? 3 : 1) :
    ShowRAndD45 ? 0 : PairsReady ? (NeedsRig45 ? 1 : 2) : MissingReflow45 ? 1 : 2;
const int Upgrade45=PairsReady && NeedsRig45 ? 1 : 0;
const bool Link45=Over(146,700,802,42);
FString Advice45;
if(AtGarage45)
{
    if(Working45) Advice45=TEXT("Current lot    /    ")+FString(UTF8_TO_TCHAR(Vectra::FLine45::Buyer(Sim.Line45().Active)))+
        TEXT("    /    ")+Digits(Vectra::FLine45::Qty(Sim.Line45().Active))+(Vectra::FLine45::Qty(Sim.Line45().Active)==1 ? TEXT(" card") : TEXT(" cards"));
    else if(MissingReflow45) Advice45=TEXT("Reflow station   ")+Money(Sim.EquipmentCost43(0))+TEXT("    /    Grow from 1 to 4 cards per lot");
    else Advice45=TEXT("Garage    /    ")+Digits(Sim.Expansion43().Capacity())+TEXT(" cards per lot    /    ")+
        (Sim.Team44().Hired ? TEXT("Sam available") : TEXT("Owner operated"));
}
else if(PairsReady && NeedsRig45) Advice45=TEXT("Qualification rig   ")+Money(Sim.EquipmentCost43(1))+TEXT("    /    Required for the garage");
else if(PairsReady) Advice45=Sim.Pairs().Active>=0 ? FString(TEXT("Finish your current pair before moving production.")) :
    TEXT("Garage setup   ")+Money(Vectra::FTeam44::Lease)+TEXT("    /    No recurring garage fee");
else if(!Delivered) Advice45=TEXT("First approval unlocks R&D and 2 Foundry points. Untested scores are estimates.");
else if(ShowRAndD45) Advice45=Sim.Research42().Draft ? TEXT("Resume your design    /    Complete both proofs before release.") : TEXT("Research unlocked    /    Compare designs before committing.");
else if(MissingReflow45) Advice45=Delivered<2 ? FString(TEXT("Second approval unlocks the reflow station.")) :
    TEXT("Reflow station   ")+Money(Sim.EquipmentCost43(0))+TEXT("    /    Prepare for larger lots");
else Advice45=TEXT("Finish all customer approvals to qualify for a garage.");
ResearchUI.Body(Advice45,146,675,19,StudioBody,0,797);
ResearchUI.Chip(146,700,802,42,Link45 ? StudioLime : StudioRule,6);
const TCHAR* const Routes45[]={TEXT("Y    Compare designs"),TEXT("Y    Review equipment"),TEXT("Y    Review garage"),TEXT("Y    Review production")};
ResearchUI.Type(Routes45[Page45],166,721,19,Link45 ? StudioInk : StudioWhite,600,0,323);
ResearchUI.Type(AtGarage45 ? TEXT("Garage  /  Warehouse  /  Campus  /  Mega Corp") : TEXT("Apartment  /  Garage next"),
    925,721,17,Link45 ? StudioInk : StudioMuted,500,1,401);
if((Click && Link45) || Pressed(EKeys::Y))
{
    OpenPage(0);
    bDesktop=false;
    CompanyPage42=Page45;
    Asset43=Upgrade45; Quote43=INDEX_NONE; AssetNote43.Reset();
    const auto& Plan45=Sim.Research42();
    Study42=Plan45.Draft ? Plan45.Draft : 1;
    Trial42=Plan45.Proofs==1;
    StudyNote42.Reset(); StudyAt42=-1.;
    if(Page45==3)
    {
        const auto& PathLine45=Sim.Line45();
        if(PathLine45.Active>=0) Order45=PathLine45.Active;
        else for(int Candidate45=0;Candidate45<Vectra::FLine45::BuyerCount;++Candidate45)
        {
            const int Size45=Vectra::FLine45::Qty(Candidate45);
            if(!(PathLine45.Done&Size45) && Size45<=Sim.Expansion43().Capacity())
            {
                Order45=Candidate45;
                Quantity45=FMath::Max(1,Size45-int(PathLine45.Stock));
                break;
            }
        }
    }
    VisualStudy=0; AllowClickAt=Clock+.52;
    return;
}
ResearchUI.Rect(1010,264,468,490,StudioPanel);
ResearchUI.Type(PairsReady ? TEXT("PARTNER PRODUCTION") : TEXT("NEXT DELIVERY"),1040,302,20,StudioLime);
const int32 PlanCapacity=Sim.Capacity(PlanTarget);
ResearchUI.Type(PairsReady ? TEXT("Two cards per contract") : Destination(PlanTarget)+TEXT("  /  ")+GB(PlanCapacity),
    1040,350,27,StudioWhite,700,0,405);
const auto Cedar=Sim.Quote44(Vectra::PairCedar);
const auto Financed=Sim.Quote44(Vectra::PairJon);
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
    const int32 Due40=Sim.PriceFor(PlanTarget)+(PlanTarget!=Sim.JobIndex() ? 0 : Paid ? Sim.CraftPremium(PlanTarget) : Sim.CertifiedPremium());
    MarginLine(TEXT("Parts budget"),Budget40(PlanTarget),405);
    MarginLine(TEXT("Pickup payment"),Due40,451);
    MarginLine(TEXT("Order margin"),Due40-Budget40(PlanTarget),497);
    if(Sim.JobBoard(PlanTarget).MemoryGB==32)
        ResearchUI.Body(TEXT("OC Champion bonus paid separately"),1040,518,16,StudioLime,0,405);
}
ResearchUI.Rect(1040,534,408,1,StudioRule);
ResearchUI.Body(PairsReady ? (AtGarage45 ? TEXT("Garage saves ")+Money(Vectra::FPairOrders::Quote(Vectra::PairCedar).Upfront-Cedar.Upfront)+TEXT(" per pair.") : TEXT("Jon covers the initial cost.")) : TEXT("1 active order at a time — approval unlocks"),1040,570,21,StudioMuted,0,405);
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
