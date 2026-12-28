#include "StreetSchedule48.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>

using namespace Vectra::Yard::Street;

int main()
{
    // Sample an entire week with fixed and skipped frames. Check that no
    // scheduled pass jumps from the path to the court, even around midnight.
    bool Seen[6]{};
    int Cars=0,Walkers=0;
    for(bool Traffic:{false,true})
    {
        FPass Previous;
        for(int I=0;I<7*4320*12;++I)
        {
            const double Seconds=I/12.;
            const auto Trip=Pass(Seconds,Traffic);
            if(Trip.Kind!=FPass::None)
            {
                Seen[Trip.Kind]=true;
                assert((Trip.Kind<=FPass::Saloon)==Traffic);
                assert(Trip.Style>=0 && Trip.Style<5);
                const auto P=Lane(Trip.X,!Traffic);
                assert(P.X>=-635. && P.X<=2970.);
                assert(P.Y< -990. && P.Y> -2420.);
                assert(P.Height==(Traffic ? -15. : -5.));
                if(Previous.Kind!=FPass::None)
                {
                    const auto A=Lane(Previous.X,!Traffic);
                    const double Step=std::hypot(P.X-A.X,P.Y-A.Y);
                    assert(std::abs(Step-Trip.Speed/12.)<.1);
                    assert(Trip.Direction==Previous.Direction && Trip.Kind==Previous.Kind);
                }
                else
                {
                    if(Traffic) ++Cars; else ++Walkers;
                    if(I>0) assert(P.Y< -1710.);
                }
                const auto Reload=Pass(Seconds,Traffic);
                assert(Reload.Kind==Trip.Kind && Reload.X==Trip.X);
            }
            else if(Previous.Kind!=FPass::None)
                assert(Lane(Previous.X,!Traffic).Y< -1710.);
            Previous=Trip;
        }
    }
    for(int I=1;I<=5;++I) assert(Seen[I]);
    assert(Cars>0 && Walkers>0);
    int Pulses=0;
    double PrevAge=-1.;
    for(int I=0;I<57*13*100;++I)
    {
        const double Age=AgeAt(I*.01);
        const double Glow=Flash(Age);
        assert(Glow>=0. && Glow<=1. && (Age>=0. || Glow==0.));
        if(Age>=0. && PrevAge<0.) ++Pulses;
        assert(std::abs(Glow-Flash(PrevAge))<.07);
        PrevAge=Age;
    }
    assert(Pulses==13);
    double End=0.;
    for(int Day=1;Day<=28;++Day)
    {
        const int Weekday=(Day-1)%7;
        assert(std::abs(Snowpack(Day,Weekday,0.)-End)<1.e-6);
        for(int Minute=0;Minute<=1440;++Minute)
        {
            const double Next=Snowpack(Day,Weekday,Minute/60.);
            assert(Next>=0. && Next<=1. && std::abs(Next-End)<.01);
            End=Next;
        }
    }
    assert(std::abs(End-.56)<1.e-6);
    double Lights=0.;
    for(int Group=0;Group<8;++Group)
    {
        assert(Occupied(Group,1.)==0.);
        assert(Occupied(Group,19.9)==1.);
        Lights+=Occupied(Group,21.4);
    }
    assert(Lights>0. && Lights<8.);
    std::printf("Street schedule passed, %d cars and %d pedestrians or bikes across seven days, 13 pulses and 28 snowpack transitions.\n",Cars,Walkers);
}
