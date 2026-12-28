// Portable C++20 model checks. No engine, saved profile or private media.
#include <cassert>
#include <cstdint>
#include <cstdio>
using uint8=std::uint8_t;
using uint16=std::uint16_t;
using int32=std::int32_t;
#include "../Source/Vectra/BenchFault47.h"
#include "../Source/Vectra/RoomTone54.h"

int main()
{
    using namespace Vectra;
    using namespace Vectra::Acoustics;
    using E=EHouse54;
    using R=ESpace;
    assert(Apartment54(R::Dry,-190.f,300.f,0.f)==R::Workshop);
    assert(Apartment54(R::Workshop,-240.f,215.f,0.f)==R::Workshop);
    assert(Apartment54(R::Living,-240.f,215.f,0.f)==R::Living);
    assert(Apartment54(R::Living,-64.f,122.f,0.f)==R::Kitchen);
    assert(Apartment54(R::Kitchen,-161.f,18.f,0.f)==R::Kitchen);
    assert(Apartment54(R::Living,-161.f,18.f,0.f)==R::Living);
    assert(Apartment54(R::Living,-219.f,-156.f,.79f)==R::Landing);
    assert(Apartment54(R::Living,-219.f,-156.f,.12f)==R::Living);
    assert(Apartment54(R::Living,99.f,0.f,0.f)==R::Dry);
    assert(Response54(R::OpenBay).Seconds<Response54(R::Garage).Seconds);
    assert(Response54(R::Living).High<Response54(R::Kitchen).High);
    assert(Response54(R::EngineeringLab).Seconds<Response54(R::ProductionHall).Seconds);
    assert(Response54(R::Offices).Seconds<Response54(R::Workshop).Seconds);

    auto Tune=FGpuTuning::Stock();
    assert(ElectricDrive54(Tune)==0.f);
    Tune.ClockOffsetSteps=6;
    const float Core=ElectricDrive54(Tune);
    Tune.MemClockSteps=5;
    assert(Core>0.f && ElectricDrive54(Tune)>Core);
    Tune.MemClockSteps=Tune.ClockOffsetSteps=10;
    Tune.PowerLimitPct=125;
    assert(ElectricDrive54(Tune)==1.f);
    Tune=FGpuTuning::Stock();
    Tune.UnderSteps=10;
    assert(ElectricDrive54(Tune)<0.f);
    Tune.Fan40=36;
    assert(ElectricDrive54(Tune)<0.f);

    // Count the first shift at several frame rates. Replay from a cold
    // clock right before each edge and compare it to the continuous run.
    for(int Hz:{30,60,144})
    {
        int Events[9]{};
        FHouseSchedule54 Schedule;
        for(int Frame=0;Frame<2350*Hz;++Frame)
        {
            const double Now=Frame/double(Hz);
            const double Hour=(583.+Now/3.)/60.;
            const auto Cue=Schedule.Poll(Now,Hour,1,-20.,false,true,true);
            if(Cue==E::Quiet) continue;
            ++Events[int(Cue)];
            FHouseSchedule54 Copy;
            Copy.Poll(Now-.2,Hour-.2/180.,1,-20.,false,true,true);
            assert(Copy.Poll(Now,Hour,1,-20.,false,true,true)==Cue);
            assert(Copy.Variant==Schedule.Variant);
            assert(Schedule.Poll(Now,Hour,1,-20.,false,true,true)==E::Quiet);
        }
        assert(Events[int(E::Key)] && Events[int(E::TV)] && Events[int(E::Laundry)]);
        assert(Events[int(E::Hall)] && Events[int(E::Ignition)] && Events[int(E::Robin)]);
    }
    FHouseSchedule54 Door;
    const auto Poll=[&](double Seconds,double Depart,bool Clear=true)
    {
        return Door.Poll(Seconds,11.,1,Depart,false,false,Clear);
    };
    assert(Poll(5.,-20.)==E::Quiet);
    assert(Poll(6.,6.)==E::Quiet);
    assert(Poll(7.9,6.)==E::Dog);
    assert(Poll(8.,6.)==E::Quiet);
    assert(Poll(9.,8.)==E::Quiet);
    assert(Poll(10.,8.)==E::Quiet);
    assert(Poll(140.,-20.)==E::Quiet);
    assert(Poll(141.,141.)==E::Quiet);
    assert(Poll(142.9,141.)==E::Van);
    assert(Poll(6.,6.)==E::Quiet);
    assert(Poll(7.9,6.)==E::Quiet);
    assert(Poll(20.,-20.)==E::Quiet);
    assert(Poll(21.,21.)==E::Quiet);
    assert(Poll(22.9,21.,false)==E::Quiet);
    assert(Poll(23.,21.)==E::Quiet);

    FRoof54 Roof;
    assert(Roof.Filter(0.f)==0.f);
    double Power=0.;
    for(int I=0;I<48000;++I)
    {
        const float X=Roof.Filter(I==0 ? 1.f : 0.f);
        assert(std::isfinite(X) && std::abs(X)<1.);
        if(I>0) Power+=X*X;
        if(I>4800) assert(std::abs(X)<.0001f);
    }
    assert(Power>.001 && Power<.3);
    std::puts("PASS room transitions, rain tail, shift timing, courier, repeats and load response");
}
