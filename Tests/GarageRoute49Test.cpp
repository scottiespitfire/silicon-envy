#include "../Source/Vectra/GarageRoute49.h"
#include "../Source/Vectra/WorkshopMovement.h"
#include <cassert>
#include <cstdio>
#include <cmath>

using Route=Vectra::FGarageRoute49;
using Plan=Vectra::FGaragePlan44;

struct Walk
{
    double X=175.,Y=617.;
    bool Open=false,Gate=true;
    int Cart=0;
    void Move(double DX,double DY)
    {
        const double A=X,B=Y;
        Route::Move(X,Y,DX,DY,Open,Cart,[&](double& U,double& V,double DU,double DV){
            WorkshopMovement::FTravel T{U,V};
            T.Move(DU,DV,true,Gate,false);
            U=T.X; V=T.Y;
        });
        assert(std::abs(X-A)<=std::abs(DX)+1.e-6 && std::abs(Y-B)<=std::abs(DY)+1.e-6);
        if(X>Route::Yard)
            assert(Route::Spur(X,Y) || Plan::Clear(X-Route::CenterX,Y-Route::CenterY,Cart));
    }
    void Hold(double DX,double DY,int Frames)
    {
        for(int I=0;I<Frames;++I) Move(DX/Frames,DY/Frames);
    }
};

int main()
{
    for(double Offset : {-Route::Mouth, 0., Route::Mouth})
        assert(!Route::RailContact(Route::CenterY+Offset,31.));
    assert(Route::RailContact(158.,12.));
    assert(Route::RailContact(Route::RailLeft,12.) && Route::RailContact(Route::RailRight,12.));
    for(int Cart=0;Cart<3;++Cart) for(int Rate:{15,30,45,60,144})
    {
        Walk W;
        W.Cart=Cart;
        W.Gate=false;
        W.Move(730.,0.);
        assert(W.X==292.);
        W.Gate=true;
        W.Hold(620.,0.,3*Rate);
        Walk Former{900.,158.,true,true,Cart};
        Former.Move(1200.,0.);
        assert(Former.X==Route::Yard && Route::CenterY+380.<-10.);
        W.Hold(0.,Route::CenterY-W.Y,5*Rate);
        assert(std::abs(W.Y-Route::CenterY)<.01);
        W.Hold(650.,0.,3*Rate);
        assert(W.X==Route::Outer && !Route::Inside(W.X));
        W.Open=true;
        W.Hold(300.,0.,2*Rate);
        assert(Route::Inside(W.X) && W.X>1600.);
        W.Move(1400.,0.);
        assert(W.X==Route::CenterX+442.);
        W.Move(-820.,0.);
        assert(W.X>Route::Inner && W.X<1600.);
        W.Move(-125.,0.);
        assert(Route::Spur(W.X,W.Y));
        W.Open=false;
        W.Move(0.,110.);
        assert(W.Y==Route::CenterY+Route::Throat);
        W.Hold(-512.,0.,3*Rate);
        W.Hold(0.,617.-W.Y,2*Rate);
        W.Hold(-710.,0.,4*Rate);
        assert(W.X>101. && W.X<292.);
        for(int Side:{-1,1})
        {
            Walk V{900.,Route::CenterY+Side*30.,true,true,Cart};
            V.Move(1500.,0.);
            assert(V.X==Route::Outer);
            V.Move(0.,Side*220.);
            assert(std::abs(V.Y-Route::CenterY)==Route::Mouth);
            V.Move(-370.,0.);
            V.Move(0.,Side*125.);
            V.Move(1700.,0.);
            assert(V.X<=Route::Yard);
        }
    }
    std::puts("Garage route 49 passed. Patio gate, lease lock, walls, 5 tick rates and 3 trolley positions.");
}
