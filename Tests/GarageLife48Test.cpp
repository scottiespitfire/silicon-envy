#include "../Source/Vectra/GarageLife48.h"
#include <cassert>
#include <cstdio>
#include <cmath>

using Life=Vectra::FGarageLife48;
using Plan=Vectra::FGaragePlan44;
using Line=Vectra::FLine45;

static void Check(const Life::FPose& P)
{
    assert(std::isfinite(P.Yaw));
    for(int Cart=0;Cart<3;++Cart)
    {
        assert(Life::Open(P.X,P.Y,Cart));
        for(int I=0;I<8;++I)
        {
            const double X=P.X+39.*std::cos(I*.785398),Y=P.Y+39.*std::sin(I*.785398);
            if(!Plan::Clear(X,Y,Cart)) continue;
            const auto Side=Life::GiveWay(P,X,Y,Cart);
            assert(Side.Yielding && Plan::Clear(Side.X,Side.Y,Cart));
            assert(std::hypot(Side.X-X,Side.Y-Y)>56.);
        }
    }
}

int main()
{
    // A player directly in the middle of a straight run should see a
    // continuous sidestep, never a swap through the camera.
    Life::FPose LastStep{-160.,0.,0.};
    for(int I=0;I<=320;++I)
    {
        const auto Raw=Life::Walk({-160.,0.,0.},{160.,0.,0.},I/320.);
        const auto P=Life::GiveWay(Raw,0.,0.,0);
        assert(std::hypot(P.X,P.Y)>=56.);
        assert(std::hypot(P.X-LastStep.X,P.Y-LastStep.Y)<2.);
        LastStep=P;
    }
    static_assert(!Plan::Clear(-440.,150.) && Plan::Clear(-439.,150.));
    for(int Equipment=0;Equipment<8;++Equipment) for(int Buyer=0;Buyer<4;++Buyer)
    {
        Line L;
        Line::FContext C{true,8,0,true,Equipment,18.,5000};
        assert(L.Act(Line::Buy,Line::Qty(Buyer),C));
        assert(L.Act(Line::Start,Buyer,C));
        Line Solo=L;
        assert(Solo.Act(Line::Assemble,0,C));
        assert(L.Act(Line::Delegate,0,C));
        const Line Before=L;
        int Tasks=0,Loads=0;
        auto Last=Life::Mat;
        const int Duration=L.AssemblySeconds()+L.TestSeconds();
        for(int I=0;I<=Duration*40;++I)
        {
            const double Now=C.Now+I/40.;
            const auto P=Life::Sample(L,Now,false);
            Check(P);
            assert(std::hypot(P.X-Last.X,P.Y-Last.Y)<4.);
            Last=P;
            Tasks|=1<<int(P.Task);
            Loads|=1<<int(P.Load);
            const auto Quiet=Life::Sample(L,Now,true);
            assert(Quiet.X==Life::Mat.X && Quiet.Y==Life::Mat.Y && Quiet.Load==Life::ELoad::Empty);
            assert(Life::Sample(Solo,Now,false).Task==Life::ETask::Stand);
        }
        assert(L==Before && Loads==15 && Tasks==31 && Last.Y==Life::Scale.Y);
        C.Now+=Duration;
        assert(L.Act(Line::Ship,0,C));
        for(int I=0;I<=L.ShipSeconds()*40;++I)
        {
            const auto P=Life::Sample(L,C.Now+I/40.,false);
            Check(P);
            assert(std::hypot(P.X-Last.X,P.Y-Last.Y)<4.);
            Last=P;
        }
        assert(Last.Y==Life::Mat.Y);
        C.Now+=L.ShipSeconds();
        assert(L.Act(Line::Collect,0,C));
        assert(Life::Sample(L,C.Now+29.,false).Task==Life::ETask::Coffee);
        assert(Life::Sample(L,C.Now+29.,true).Task==Life::ETask::Stand);
        for(int I=0;I<=40*40;++I) Check(Life::Sample(L,C.Now+I/40.,false));
    }
    std::puts("32 delegated runs, solo and reduced motion, 3 trolley locations, owner clearance and coffee breaks passed.");
}
