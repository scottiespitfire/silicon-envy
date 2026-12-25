#ifdef NDEBUG
#undef NDEBUG
#endif
#include "LayoutPresets.h"
#include "CompanySimulation.h"
#include "PlantPlacement.h"
#include <cassert>
#include <cstdio>

using namespace Vectra;

int main()
{
    static_assert(FLayoutPresets::Count==3);
    FLayoutPreset Draft{};
    Draft.Bits=1u<<5;
    Draft.Positioned=1;
    Draft.RugX=-141.;
    Draft.RugYaw=17.;
    assert(WorkshopMovement::FindPotSpot(Draft.Seats,0));
    assert(WorkshopMovement::FindPotSpot(Draft.Seats,1));
    int Purchased=0;
    for(int Mask=EquipmentLegacy;Mask<=EquipmentAll+1;++Mask)
    {
        FLayoutPresets Book{};
        const auto Empty=Book;
        if(!FWorkshopEquipment{Mask}.Valid())
        {
            assert(!Book.Store(0,Draft,Mask) && Book==Empty);
            continue;
        }
        auto Sim=FCompanySimulation::NewCompany(Mask==EquipmentLegacy);
        if(Mask!=EquipmentLegacy)
        {
            ++Purchased;
            for(int I=0;I<EquipmentCount;++I)
                if(Mask&(1<<I)) assert(Sim.PurchaseEquipment(I,Sim.Revision()));
        }
        assert(Sim.Equipment().Mask==Mask);
        Sim.Advance(12.f);
        assert(Sim.WaterPlant(Sim.Revision(),true));
        Sim.Advance(4.f);
        assert(Sim.PlantAgeDays(true)<Sim.PlantAgeDays(false));
        const auto Saved=Sim.Snapshot();
        assert(Book.Store(0,Draft,Mask) && Book.Valid());
        const int Required=Mask==EquipmentLegacy ? EquipmentAll : Mask;
        assert(Book.Slots[0].Used && Book.Slots[0].Required==Required);
        const auto Original=Book;
        FCompanySimulation Reopened;
        assert(Reopened.Restore(Saved));
        for(int Installed=EquipmentLegacy;Installed<=EquipmentAll+1;++Installed)
        {
            FLayoutPreset Live{};
            const unsigned Switches=static_cast<unsigned>(Installed)&31u;
            Live.Bits=Switches;
            const auto Before=Live;
            const bool Allowed=FWorkshopEquipment{Installed}.Valid() && (Installed&Required)==Required;
            assert(Book.Recall(0,Installed,Live)==Allowed);
            if(!Allowed) assert(Live==Before);
            else
            {
                assert(Live.Bits==(Draft.Bits|Switches) && Live.Seats==Draft.Seats);
                assert(Live.Positioned && Live.RugX==Draft.RugX && Live.RugYaw==Draft.RugYaw);
            }
        }
        assert(Book==Original && Reopened.Snapshot()==Saved && Sim.Snapshot()==Saved);
    }
    assert(Purchased==130);

    FLayoutPresets Book{};
    FLayoutPreset Live{};
    Live.Seats.ToolX[EquipComputer]=2.;
    Live.Seats.PrinterX=-19.;
    Live.Seats.PrinterY=72.;
    const auto Later=Live;
    assert(Book.Store(0,Draft,0) && Book.Store(1,Live,EquipmentAll));
    const auto Saved=Book;
    // The later printer is legal by itself but its feed stroke hits the saved right pot.
    auto Conflict=Later;
    Conflict.Seats.PrinterX=-20.;
    Conflict.Seats.PrinterY=40.;
    const auto BeforeConflict=Conflict;
    assert(!Book.Recall(0,EquipmentAll,Conflict) && Conflict==BeforeConflict);
    auto Invalid=Draft;
    Invalid.Bits=3u<<5;
    assert(!Book.Store(1,Invalid,EquipmentAll) && Book==Saved);
    for(int Index=-1;Index<=3;++Index)
    {
        if(Index==0 || Index==1) continue;
        assert(!Book.Recall(Index,EquipmentAll,Live) && Live==Later);
        if(Index!=2) assert(!Book.Store(Index,Draft,0));
    }
    assert(Book==Saved && Book.Recall(0,EquipmentAll,Live));
    assert(Live.Seats.ToolX[EquipComputer]==2. && Live.Seats.PrinterX==-19. && Live.Seats.PrinterY==72.);
    assert(Live.Seats.OnDesk[0] && Live.Seats.OnDesk[1]);
    assert(Book.Store(2,Live,EquipmentAll));
    assert(Book.Store(0,FLayoutPreset{},EquipmentAll));
    assert(Book.Slots[1]==Saved.Slots[1] && Book.Valid());
    assert(Book.Recall(0,EquipmentAll,Live) && Live.Seats==FLayoutPreset{}.Seats);
    assert(Book.Recall(1,EquipmentAll,Live) && Live.Seats==Later.Seats);
    assert(Book.Recall(2,EquipmentAll,Live) && Live.Seats.OnDesk[0] && Live.Seats.OnDesk[1]);
    std::puts("PASS - three layout slots, 130 purchases, legacy, missing gear, switches and separate plant care.");
}
