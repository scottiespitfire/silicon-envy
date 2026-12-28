// Mail must compare equally priced parts and base pickups. No reputational
// boost, quote headroom or unearned Relay bonus belongs in a draft margin.
#include "StudioCompany43.h"

namespace
{
using namespace StudioTests;

void CheckLetter(const Sim& Inbox,int Buyer,int Payment,int Cost)
{
    const auto Before=Inbox.Snapshot();
    const int Job=Inbox.MailOfferJob47();
    const int Base=Buyer ? Inbox.QuoteFor(Job,Buyer,0) : Inbox.PriceFor(Job);
    const int Basket=Inbox.CanBeginNextOrder() ? Inbox.NextPartsCost() : Inbox.ProductCost(Job);
    assert(Base==Payment && Basket==Cost && Inbox.Snapshot()==Before);
    auto Draft=Inbox;
    if(Buyer) assert(Draft.DraftMail47(Buyer,Draft.Revision()));
    else assert(Draft.BeginNextOrder(Draft.Revision()));
    assert(Draft.JobIndex()==Job && Draft.PriceFor(Job)==Base && Draft.PartsCost()==Basket);
    assert(Draft.Cash()==Inbox.Cash() && Draft.CertifiedPremium()==0 && Draft.DealNet(Job)==Payment-Cost);
    Reopen(Draft);
    assert(Draft.BuyKit(Draft.Revision()) && Draft.Cash()==Inbox.Cash()-Basket);
    assert(!Draft.DraftMail47(FEdition::Jules47,Draft.Revision()) && !Draft.JulesLead47(2) && !Draft.JulesLead47(3));
    std::printf("%s $%d pickup - $%d parts = $%d\n",Inbox.BuyerName(Job,Buyer),Base,Basket,Base-Basket);
}

void StudioJob(Sim& S,int FinishRPM)
{
    assert(S.DraftMail47(FEdition::Jules47,S.Revision()));
    const int Open=S.Cash();
    assert(S.BuyKit(S.Revision()));
    S.Advance(Sim::DeliverySeconds);
    assert(S.Unpack(S.Revision()) && S.TakeKit(S.Revision()) && S.SetDown(S.Revision()));
    for(int I=0;I<S.Required(MemoryItem)+3;++I) assert(S.FitNext(S.Revision()));
    assert(S.StartBenchmark(S.Revision()));
    S.ScheduleBenchmark(-1,S.RequiredScore());
    S.Advance(Sim::BenchmarkSeconds);
    assert(S.MeetsSpec() && S.SetCraft(Craft::All|Craft::Quiet,S.Revision()));
    S.RecordPeak(115,69,FinishRPM);
    const int Earned=S.CertifiedPremium();
    assert(S.LiftCard(S.Revision()) && S.PackCard(S.Revision()) && S.PrintLabel(S.Revision()));
    assert(S.TakeLabel(S.Revision()) && S.ApplyLabel(S.Revision()) && S.TakeParcel(S.Revision()));
    assert(S.StageBox(S.Revision()) && S.SchedulePickup(S.Revision()));
    S.Advance(Sim::PickupSeconds);
    assert(S.Cash()==Open+134+Earned && !S.JulesLead47(2) && !S.JulesLead47(3));
    S.Advance(float(S.EffectiveTransitDuration()));
    assert(S.Cash()==Open+134+Earned && S.CanBeginNextOrder());
    Reopen(S);
}
}

int main()
{
    using namespace StudioTests;
    auto Inbox=Sim::NewCompany();
    for(int I=0;I<EquipmentCount;++I) assert(Inbox.PurchaseEquipment(I,Inbox.Revision()));
    Ship(Inbox);
    assert(!Inbox.CanBeginNextOrder() && !Inbox.JulesAvailable47());
    Inbox.Advance(float(Inbox.EffectiveTransitDuration()));
    Reopen(Inbox);
    assert(Inbox.CanBeginNextOrder() && Inbox.JulesAvailable47());
    CheckLetter(Inbox,0,249,135);
    CheckLetter(Inbox,FEdition::Jules47,269,135);

    // Unpaid Foundry changes travel with the board, never with a different buyer's bid.
    auto Edited=Inbox;
    assert(Edited.BeginNextOrder(Edited.Revision()) && Edited.SetOption(3,2,Edited.Revision()));
    assert(Edited.Offer(0,5,false,Edited.Revision()) && Edited.PriceFor(1)==254);
    CheckLetter(Edited,FEdition::Jules47,269,144);
    auto Researched=Inbox;
    assert(Researched.Study(3,Researched.Revision()));
    CheckLetter(Researched,0,249,133);
    CheckLetter(Researched,FEdition::Jules47,269,133);

    auto Miss=Inbox;
    StudioJob(Miss,Miss.JulesLimit47(1));
    assert(!Miss.JulesLead47(2) && !Miss.JulesLead47(3) && Miss.JulesAvailable47());
    StudioJob(Inbox,Inbox.JulesLimit47(1)-1);
    assert(Inbox.JulesLead47(2) && Inbox.JulesLead47(3) && !Inbox.JulesAvailable47());
    CheckLetter(Inbox,0,660,512);
    CheckLetter(Inbox,2,674,512);
    CheckLetter(Inbox,3,666,512);
    assert(Inbox.BeginNextOrder(Inbox.Revision()) && Inbox.SetCapacity(true,Inbox.Revision()));
    CheckLetter(Inbox,2,732,556);
    CheckLetter(Inbox,3,678,556);
    assert(Inbox.Offer(2,0,true,Inbox.Revision()) && !Inbox.JulesLead47(2) && Inbox.JulesLead47(3));
    assert(!Inbox.DraftMail47(2,Inbox.Revision()));
    std::puts("Story51 offers PASS");
}
