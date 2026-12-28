// Direct Mail drafts must equal a legal hand-built Foundry order. Approval
// can introduce another buyer, but only checkout and pickup move cash.
#include "StudioCompany43.h"

namespace
{
using namespace StudioTests;

void Approve(Sim& S)
{
    Ship(S);
    assert(S.Lead52(0)==-1 && !S.DraftBrief52(0,S.Revision()));
    const int Paid=S.Cash();
    S.Advance(float(S.EffectiveTransitDuration()));
    assert(Paid==S.Cash() && S.AtDestination());
    Reopen(S);
}

Sim Draft(const Sim& Inbox,int Slot,int Who)
{
    const auto Record=Inbox.Snapshot();
    const unsigned Rev=Inbox.Revision();
    auto Brief=Inbox.PreviewBrief52(Slot);
    assert(Brief.Buyer==Who && Brief.Affordable && Record==Inbox.Snapshot());
    auto Order=Inbox;
    assert(!Order.DraftBrief52(Slot,Rev-1) && Order.Snapshot()==Record);
    assert(Order.DraftBrief52(Slot,Rev) && Order.Cash()==Inbox.Cash());
    assert(Brief.GB==Order.Capacity(Order.JobIndex()) && Brief.PartsUSD==Order.PartsCost());
    assert(Brief.Pickup==Order.PriceFor(Order.JobIndex()) && Brief.Margin()==Order.DealNet(Order.JobIndex()));
    assert(Order.BuildSpec().Buyer==Who && Order.BuildSpec().Bid==Order.PriceLimit(Who));
    assert(!Order.DraftBrief52(Slot,Rev) && !Order.DraftBrief52(Slot,Order.Revision()));
    Reopen(Order);
    return Order;
}
}

int main()
{
    using namespace StudioTests;
    auto S=Sim::NewCompany();
    for(int Item=0;Item<EquipmentCount;++Item) assert(S.PurchaseEquipment(Item,S.Revision()));
    assert(!S.DraftBrief52(0,S.Revision()));
    auto Expensive=S;
    assert(Expensive.Offer(0,5,false,Expensive.Revision()));
    Approve(Expensive);
    assert(Expensive.RatingFor(0)==4 && Expensive.Lead52(0)==-1);
    Approve(S);
    assert(S.Cash()==Expensive.Cash()-5 && S.RatingFor(0)==5 && S.Lead52(0)==3);
    assert(S.Lead52(-1)==-1 && S.Lead52(1)==-1 && !S.DraftBrief52(2,S.Revision()));
    auto Quiet=Draft(S,0,3);
    assert(Quiet.PriceFor(1)==286 && Quiet.PartsCost()==150 && Quiet.DealNet(1)==136);
    auto Manual=S;
    assert(Manual.BeginNextOrder(Manual.Revision()));
    assert(Manual.Offer(3,Manual.PriceLimit(3),false,Manual.Revision()));
    assert(Manual.SetOption(5,2,Manual.Revision()) && Manual.SetOption(3,2,Manual.Revision()));
    assert(Manual.Snapshot()==Quiet.Snapshot());
    assert(Manual.Offer(0,0,false,Manual.Revision())); // can still switch buyers
    assert(Manual.Cash()==S.Cash() && Manual.PriceFor(1)==249);
    assert(S.Study(3,S.Revision()) && S.Study(8,S.Revision()));
    assert(Draft(S,0,3).DealNet(1)==143); // $2 cheaper silicon, $5 more room
    const int Before=Quiet.Cash();
    Approve(Quiet);
    assert(Quiet.Cash()==Before+136+Quiet.CraftPremium(1) && Quiet.Lead52(0)==3);
    assert(Draft(Quiet,0,3).JobIndex()==2);

    auto Edit=Sim::NewCompany(true);
    assert(Edit.Offer(2,0,false,Edit.Revision()) && Edit.SetCapacity(true,Edit.Revision()));
    Approve(Edit);
    assert(Edit.Lead52(0)==2 && Edit.Lead52(1)==5);
    assert(Edit.PreviewBrief52(0).Repeat && !Edit.PreviewBrief52(1).Repeat);
    auto Repeat=Draft(Edit,0,2);
    auto Referral=Draft(Edit,1,5);
    assert(Repeat.BuildSpec().Extra && Referral.BuildSpec().ReferenceLayout());
    assert(Repeat.PartsCost()>Referral.PartsCost() && Repeat.DealNet(1)>Referral.DealNet(1));
    // Legacy three-order route can repeat after 16 GB. A completed series cannot.
    Sim Old;
    Approve(Old);
    assert(Draft(Old,0,0).Capacity(1)==24);
    auto Done=Graduate();
    assert(!Done.DraftBrief52(0,Done.Revision()) && Done.Lead52(0)==-1);
    std::puts("BuyerChoice52 PASS");
}
