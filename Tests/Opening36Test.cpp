#include "ArrivalLedger.h"
#include "FounderProfile.h"
#include <cassert>
#include <cstdio>
using namespace Vectra;
int main()
{
    FFounderProfile Founder;
    for(int Story=0;Story<3;++Story)
    {
        Founder.Story=std::uint8_t(Story);
        assert(Founder.AfterScorch(1.f)==(Story==1 ? .95f : .90f));
        assert(Founder.AfterScorch(.76f)==.74f);
    }
    auto S=FCompanySimulation::NewCompany();
    FLedger36 L;
    auto Old=S.Snapshot();
    L.Push(0,0,S.Cash(),1);
    const auto Commit=[&](int Day){
        const auto Next=S.Snapshot();
        L.Capture(Old,Next,Day);
        assert(L.Valid(Next,Day));
        assert(S.Statement().Balance==S.Cash());
        assert(S.Restore(Next) && S.Snapshot()==Next);
        Old=Next;
    };
    for(int I=0;I<EquipPrinter;++I)
    {
        assert(!S.BuyKit(S.Revision()));
        assert(S.PurchaseEquipment(I,S.Revision()));
        Commit(1);
    }
    assert(S.Equipment().BuildReady() && !S.Equipment().Complete() && S.Cash()==566);
    assert(S.BuyKit(S.Revision()) && S.Cash()==461);
    Commit(1);
    S.Advance(15.f);
    assert(S.Unpack(S.Revision()) && S.TakeKit(S.Revision()) && S.SetDown(S.Revision()));
    for(int I=0;I<5;++I) assert(S.FitNext(S.Revision()));
    assert(S.StartBenchmark(S.Revision()));
    S.Advance(12.f);
    assert(S.MeetsSpec() && S.LiftCard(S.Revision()) && S.PackCard(S.Revision()));
    assert(!S.PrintLabel(S.Revision()));
    Commit(1);
    assert(S.PurchaseEquipment(EquipPrinter,S.Revision()) && S.Cash()==435);
    Commit(1);
    assert(S.PrintLabel(S.Revision()) && S.TakeLabel(S.Revision()) && S.ApplyLabel(S.Revision()));
    assert(S.TakeParcel(S.Revision()) && S.StageBox(S.Revision()) && S.SchedulePickup(S.Revision()));
    S.Advance(10.f);
    assert(S.Cash()==624);
    Commit(1);
    S.Advance(30240.f);
    assert(L.Rent(7)==0 && L.Rent(8)==20 && L.Utilities(8)==5);
    assert(!S.PayLease(0,S.Revision()) && !S.PayLease(1000,S.Revision()));
    assert(S.PayLease(20,S.Revision())); L.RentPaid=20; L.Push(6,-20,S.Cash(),8);
    assert(S.PayLease(5,S.Revision())); L.UtilityPaid=5; L.Push(7,-5,S.Cash(),8);
    Commit(8);
    assert(L.Rent(8)==0 && L.Rent(22)==40 && L.Utilities(22)==10);
    assert(S.BeginNextOrder(S.Revision()));
    Commit(8);
    assert(S.Cash()==599 && S.Capacity(1)==8 && S.Statement().Household==25);
    auto Bad=L;
    Bad.Rows[0].Delta+=1;
    assert(!Bad.Valid(Old,8));
    Bad=L; Bad.Count=255; assert(!Bad.Valid(Old,8));
    for(int I=0;I<50;++I) L.Push(5,0,S.Cash(),8);
    assert(L.Count==FLedger36::Capacity && L.Valid(Old,8));
    FEquipmentDelivery D;
    D.Order(EquipBench,0.,10.);
    assert(!D.Ready(9.9) && D.Ready(10.));
    D.Order(EquipPrinter,11.,10.);
    assert(D.Ready(11.)==1 && D.Ready(21.)==129);
    std::puts("PASS delayed printer, first sale, bills, 8 GB referral, reserve and ledger");
}
