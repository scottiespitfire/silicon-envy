#include "StudioCompany43.h"
#include "Sam54.h"

using namespace StudioTests;

int main()
{
    // The ordinary route remains available even to players who picked
    // neither Jules nor the editor. A draft isn't an introduction.
    auto Other=Graduate();
    assert(!FSamHistory54(Other).Customer() && !FSamHistory54(Other).Referred);
    assert(Other.Buy43(1,Other.Revision()) && Other.Lease44(Other.Revision()) && Other.Hire44(Other.Revision()));
    Reopen(Other);
    assert(!FSamHistory54(Other).Customer() && Other.Team44().Hired);

    auto Customer=Sim::NewCompany(true);
    assert(Customer.Offer(2,0,false,Customer.Revision()) && Customer.SetCapacity(true,Customer.Revision()));
    assert(!FSamHistory54(Customer).Customer());
    for(int I=0;I<Customer.JobCount();++I)
    {
        if(I) assert(Customer.BeginNextOrder(Customer.Revision()));
        if(I==2) assert(Customer.Offer(2,0,false,Customer.Revision()));
        Ship(Customer);
        if(I==0) assert(!FSamHistory54(Customer).Customer());
        Customer.Advance(float(Customer.EffectiveTransitDuration()));
        Reopen(Customer);
        const FSamHistory54 Past(Customer);
        assert(Past.First==0 && Past.Orders==(I<2 ? 1 : 2) && Past.Last==(I<2 ? 0 : 2));
        assert(Customer.ApprovalFor47(Past.First).GB==8);
    }
    const int Cash=Customer.Cash();
    assert(Customer.Buy43(1,Customer.Revision()) && Customer.Lease44(Customer.Revision()));
    const int Before=Customer.Cash();
    assert(Before<Cash && Customer.Hire44(Customer.Revision()) && !Customer.Hire44(Customer.Revision()));
    Reopen(Customer);
    assert(Customer.Cash()==Before-FTeam44::Onboard && Customer.Team44().Hired && FSamHistory54(Customer).Orders==2);

    FSamShift54 Shift;
    using Cue=FSamShift54::ERemark;
    Shift.JustHired=true;
    assert(Shift.Observe(0.,FLine45::Idle,true,false,false)==Cue::None);
    assert(Shift.Observe(1.,FLine45::Idle,true,true,false)==Cue::Introduction);
    Shift.Replied(1.,Cue::Introduction);
    assert(!Shift.JustHired && Shift.Remembered);
    assert(Shift.Observe(12.,FLine45::Idle,true,true,true)==Cue::None);
    assert(Shift.Observe(48.,FLine45::Idle,true,true,true)==Cue::Late);
    Shift.Replied(48.,Cue::Late);
    assert(Shift.Observe(96.,FLine45::Idle,true,true,true)==Cue::None);
    assert(Shift.Observe(97.,FLine45::Testing,true,true,false)==Cue::None);
    assert(Shift.Observe(98.,FLine45::Tested,true,true,false)==Cue::None);
    assert(Shift.Observe(99.,FLine45::Testing,true,true,false)==Cue::None);
    assert(Shift.Observe(99.05,FLine45::Tested,true,true,false)==Cue::Pass);
    Shift.Replied(99.05,Cue::Pass);
    assert(Shift.Observe(99.1,FLine45::Tested,true,true,false)==Cue::None);
    std::puts("SAM54_PASS");
}
