#ifdef NDEBUG
#undef NDEBUG
#endif
#include "WorkshopEquipment.h"
#include "CompanySimulation.h"
#include <cassert>
#include <climits>
#include <cstdio>

using namespace Vectra;

int main()
{
    FEquipmentDelivery Boxes;
    Boxes.Order(EquipBench,0.);
    assert(!Boxes.Collect(14.99,false) && Boxes.Ready(15.)==1);
    Boxes.Order(EquipPrinter,16.);
    assert(Boxes.Ready(16.)==1 && !Boxes.Collect(16.,true));
    assert(Boxes.Collect(16.,false) && Boxes.Next()==EquipBench);
    Boxes.Order(EquipComputer,17.);
    auto Restored=Boxes;
    Restored.Held=0;
    assert(Restored.Collect(29.,false) && Restored.Held==1);
    Restored.Place();
    assert(!Restored.Collect(30.,false) && !Restored.Collect(30.,true));
    assert(Restored.Collect(31.,true) && Restored.Next()==EquipPrinter);
    Restored.Place();
    assert(Restored.Collect(31.,false) && Restored.Next()==EquipComputer);
    Restored.Place();
    assert(Restored==FEquipmentDelivery{});
    const auto Company = FCompanySimulation::NewCompany();
    const int Reserve = Company.PartsReserve();
    const int Budget = Company.Cash() - Reserve - EquipmentCost;
    static_assert(EquipmentCount == 8 && EquipmentAll == 255 && EquipmentCost == 210);
    assert(Company.Cash() == 750 && Reserve == 404 && Budget == 136);

    // Every reachable saved state and every next action, including printer first.
    int Reachable = 0;
    for (int Mask = 0; Mask <= EquipmentAll; ++Mask)
    {
        const FWorkshopEquipment Gear{Mask};
        const bool Legal = Mask == 0 || Mask == 128 || (Mask & 1);
        assert(Gear.Valid() == Legal);
        if (Legal) ++Reachable;
        int Paid = 0, Owned = 0;
        for (int I = 0; I < EquipmentCount; ++I)
        {
            const bool Present = Legal && (Mask & (1 << I));
            assert(Gear.Has(I) == Present);
            if (!Present) continue;
            Paid += EquipmentCatalog[I].Price;
            ++Owned;
        }
        assert(Gear.Count() == Owned && Gear.Spent() == Paid);
        assert(Gear.Remaining() == EquipmentCost - Paid && Gear.Complete() == (Mask == 255));
        for (int I = 0; I < EquipmentCount; ++I)
        {
            const bool Allowed = Legal && !(Mask & (1 << I)) &&
                (I == EquipBench || I == EquipPrinter || (Mask & 1));
            const int Cash = Company.Cash() - Budget - Paid;
            auto Next = Gear;
            assert(!Next.Buy(I, Cash - 1, Reserve) && Next == Gear);
            assert(Next.CanBuy(I, Cash, Reserve) == Allowed);
            assert(Next.Buy(I, Cash, Reserve) == Allowed);
            if (!Allowed) { assert(Next == Gear); continue; }
            assert(Next.Valid() && Next.Mask == (Mask | (1 << I)));
            assert(Next.Count() == Owned + 1);
            assert(Next.Spent() == Paid + EquipmentCatalog[I].Price);
            assert(Cash - EquipmentCatalog[I].Price == Reserve + Next.Remaining());
            const auto Saved = Next;
            assert(!Next.Buy(I, INT_MAX, 0) && Next == Saved);
        }
    }
    assert(Reachable == 130);
    FWorkshopEquipment Legacy{EquipmentLegacy};
    assert(Legacy.Valid() && Legacy.Complete() && Legacy.Count() == 8);
    assert(Legacy.Spent() == 0 && Legacy.Remaining() == 0);
    for (int I = 0; I < EquipmentCount; ++I)
        assert(Legacy.Has(I) && !Legacy.Buy(I, INT_MAX, 0));
    const int Bad[] = {INT_MIN, -2, 256, INT_MAX};
    for (int Value : Bad)
    {
        FWorkshopEquipment Corrupt{Value};
        assert(!Corrupt.Valid() && !Corrupt.Buy(EquipBench, INT_MAX, 0));
        FWorkshopEquipment Gear;
        assert(!Gear.Has(Value) && !Gear.Buy(Value, INT_MAX, 0));
    }
    FWorkshopEquipment Empty;
    assert(!Empty.Buy(-1, INT_MAX, 0) && !Empty.Buy(EquipmentCount, INT_MAX, 0));
    assert(!Empty.Buy(EquipBench, INT_MIN, 1) && !Empty.Buy(EquipBench, INT_MAX, -1));
    assert(!Empty.Buy(EquipBench, INT_MAX, INT_MAX));

    // Even the full grocery allowance leaves exactly enough to cross into
    // 16 GB production. No grocery spend leaves both initial quotes open.
    int Cash = Company.Cash() - EquipmentCost - Budget;
    for (int Job = 0; Job < Company.JobCount(); ++Job)
    {
        const auto& Board = Company.JobBoard(Job);
        assert(Cash >= Board.CostUSD);
        if (Job == 2) assert(Cash == Board.CostUSD && Cash == 512);
        Cash -= Board.CostUSD;
        Cash += FFirstOrder::UnitPrice(Board.Score);
    }
    assert(Cash == 1014 && Company.Pairs().CanStart(PairCedar, Cash));
    assert(Cash + Budget == 1150 && Company.Pairs().CanStart(PairDrift, Cash + Budget));
    std::puts("Workshop equipment passed. 130 states, $210 equipment, $404 reserve, $136 flexible.");
}
