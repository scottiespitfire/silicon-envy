#include "../Source/Vectra/GaragePlan44.h"
#include <cassert>
#include <cstdio>
#include <limits>

using Plan=Vectra::FGaragePlan44;

static void CheckStep(double X,double Y,double Dx,double Dy,double EndX,double EndY)
{
    assert(Plan::Clear(X,Y));
    Plan::Move(X,Y,Dx,Dy);
    assert(Plan::Clear(X,Y));
    assert(std::abs(X-EndX)<1.e-7 && std::abs(Y-EndY)<1.e-7);
}

int main()
{
    static_assert(Plan::Clear(-365.,0.));
    static_assert(!Plan::Clear(-480.,0.) && !Plan::Clear(480.,0.));
    static_assert(!Plan::Clear(0.,-360.) && !Plan::Clear(0.,360.));
    static_assert(!Plan::Clear(145.,-268.) && !Plan::Clear(66.,-265.35));
    static_assert(!Plan::Clear(-170.,-270.) && !Plan::Clear(-110.,254.));
    static_assert(!Plan::Clear(384.,-231.) && !Plan::Clear(391.,215.));
    static_assert(Plan::Clear(410.,-12.) && Plan::Clear(410.,12.));
    static_assert(!Plan::Clear(410.,-12.01) && !Plan::Clear(410.,12.01));
    static_assert(!Plan::Clear(-430.,-180.) && Plan::Clear(-427.,-180.));

    // Walk a complete shift using only cardinal inputs. Return to the door
    // and turn around at the original spawn without any position reset.
    double X=-365.,Y=0.;
    const auto Walk=[&](double ToX,double ToY)
    {
        assert(X==ToX || Y==ToY);
        for(int N=0; N<300 && (X!=ToX || Y!=ToY); ++N)
        {
            const auto Key=[](double Remaining){ return Remaining>4. ? 4. : Remaining< -4. ? -4. : Remaining; };
            Plan::Move(X,Y,Key(ToX-X),Key(ToY-Y));
            assert(Plan::Clear(X,Y));
        }
        assert(X==ToX && Y==ToY);
    };
    assert(Plan::Station(X,Y,0.)==-1 && Plan::Station(X,Y,180.)==0);
    Walk(-170.,0.); Walk(-170.,-165.);
    assert(Plan::Station(X,Y,-90.)==1 && Plan::Station(X,Y,90.)==-1);
    Walk(145.,-165.);
    assert(Plan::Station(X,Y,270.)==2);
    Walk(270.,-165.);
    assert(Plan::Station(X,Y,0.)==3);
    Walk(270.,0.);
    assert(Plan::Station(X,Y,0.)==-1);
    Walk(270.,165.);
    assert(Plan::Station(X,Y,360.)==4);
    Walk(-110.,165.); Walk(-110.,150.);
    assert(Plan::Station(X,Y,90.)==5);
    Walk(-110.,0.); Walk(-365.,0.);
    assert(Plan::Station(X,Y,-540.)==0);

    // Every front edge, shell hardware, and the lane between the racks.
    CheckStep(-365.,0.,-1000.,0.,-439.,0.);
    CheckStep(-365.,-180.,-1000.,0.,-427.,-180.);
    CheckStep(-170.,0.,0.,-1000.,-170.,-235.);
    CheckStep(145.,0.,0.,-1000.,145.,-235.);
    CheckStep(-110.,0.,0.,1000.,-110.,224.);
    CheckStep(0.,-220.,1000.,0.,350.,-220.);
    CheckStep(0.,165.,1000.,0.,350.,165.);
    CheckStep(0.,0.,1000.,0.,442.,0.);
    CheckStep(420.,0.,0.,1000.,420.,12.);
    CheckStep(420.,0.,0.,-1000.,420.,-12.);
    // A segment can cross a table even if its destination is clear.
    assert(Plan::Clear(431.,0.));
    CheckStep(330.,-140.,101.,140.,350.,0.);
    CheckStep(340.,-22.,20.,20.,360.,-2.); // tangent
    CheckStep(340.,-22.2,20.,20.,350.,-2.2);
    CheckStep(0.,0.,900.,-420.,350.,-316.); // slide, then wall
    CheckStep(350.,-165.,500.,100.,350.,-65.);
    CheckStep(350.,-65.,-80.,0.,270.,-65.);
    assert(Plan::Station(-170.,0.,-90.)==-1);
    assert(Plan::Station(350.,-235.,0.)==3);
    assert(Plan::Station(350.,230.,0.)==4);
    assert(Plan::Station(425.,0.,180.)==-1);
    assert(Plan::Station(-422.,120.,180.)==-1);
    const double Invalid=std::numeric_limits<double>::quiet_NaN();
    assert(!Plan::Clear(Invalid,0.) && Plan::Station(X,Y,Invalid)==-1);
    CheckStep(-365.,0.,Invalid,2.,-365.,0.);
    for(int Cart=0;Cart<3;++Cart)
    {
        const double At=Plan::CartX(Cart);
        assert(Plan::Clear(At,185.,Cart) && !Plan::Clear(At,285.,Cart));
        assert(Plan::Clear(At-70.5,251.5,Cart));
        double CX=At,CY=185.;
        Plan::Move(CX,CY,0.,400.,Cart);
        assert(CX==At && CY==251.5 && Plan::Clear(CX,CY,Cart));
        assert(!Plan::Clear(At,251.51,Cart));
        assert(Plan::Clear(At,285.,(Cart+1)%3));
    }
    std::puts("GaragePlan44 PASS");
}
