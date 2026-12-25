#ifdef NDEBUG
#undef NDEBUG
#endif
#include "CourtRounds.h"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace Vectra::CourtPlay;

static void TargetIs(const FRound& Round,FMark Expected)
{
    const auto Spot=Round.Target();
    assert(Spot.X==Expected.X && Spot.Y==Expected.Y);
}

static void Reject(FRound& Round,double X,double Y)
{
    const int Before=Round.Taken, Score=Round.Made;
    const auto Spot=Round.Target();
    assert(!Round.Pending() && !Round.Legal(X,Y) && !Round.Begin(X,Y));
    Round.Resolve(true,true);
    assert(!Round.Pending() && Round.Taken==Before && Round.Made==Score);
    TargetIs(Round,Spot);
}

static void Shoot(FRound& Round,FMark Spot,bool Basket,bool Bank,int Expected)
{
    const int Before=Round.Taken;
    assert(Round.Legal(Spot.X,Spot.Y) && Round.Begin(Spot.X,Spot.Y));
    assert(Round.Pending() && !Round.Finished() && Round.Taken==Before+1);
    assert(!Round.Legal(Spot.X,Spot.Y) && !Round.Begin(Spot.X,Spot.Y));
    Round.Resolve(Basket,Bank);
    Round.Resolve(true,!Bank);
    assert(!Round.Pending() && Round.Made==Expected && Round.Taken==Before+1);
}

static void FreeAndStripe()
{
    FRound R;
    assert(R.Mode==EMode::Free && !R.Pending() && !R.Finished());
    Reject(R,std::numeric_limits<double>::quiet_NaN(),580.);
    Reject(R,657.,std::numeric_limits<double>::infinity());
    for (int I=0; I<15; ++I) Shoot(R,{320.,-75.},true,I%2!=0,I+1);
    assert(!R.Finished());
    assert(R.Begin(0.,0.));
    R.Start(EMode::Stripe);
    R.Resolve(true,true); // Late report after cancellation.
    assert(R.Taken==0 && R.Made==0 && !R.Pending());
    TargetIs(R,{657.,580.});
    Reject(R,619.99,580.);
    Reject(R,695.01,580.);
    Reject(R,657.,521.99);
    Reject(R,657.,638.01);
    Shoot(R,{620.,522.},true,true,1);
    Shoot(R,{695.,638.},false,true,1);
    Shoot(R,{657.,580.},true,false,2);
    Shoot(R,{657.,580.},false,false,2);
    Shoot(R,{657.,580.},true,true,3);
    assert(R.Finished() && R.Taken==5);
    TargetIs(R,{});
    Reject(R,657.,580.);
    R.Start(EMode::Free);
    Shoot(R,{320.,-75.},true,false,1);
}

static void Threes()
{
    FRound R;
    R.Start(EMode::Threes);
    TargetIs(R,{});
    Reject(R,436.99,580.);
    Reject(R,437.,305.99);
    Reject(R,437.,780.01);
    Reject(R,525.,580.); // Exactly on the arc.
    Reject(R,526.,580.);
    Reject(R,555.,420.);
    Shoot(R,{524.99,580.},true,true,1);
    Shoot(R,{555.,400.},true,false,2);
    Shoot(R,{437.,306.},false,false,2);
    Shoot(R,{437.,780.},false,true,2);
    Shoot(R,{437.,580.},true,false,3);
    assert(R.Finished());
    Reject(R,437.,580.);
}

static void World()
{
    FRound R;
    R.Start(EMode::World);
    for (int I=0; I<5; ++I)
    {
        const auto Spot=Marks[I], Other=Marks[(I+1)%5];
        TargetIs(R,Spot);
        Reject(R,Other.X,Other.Y);
        Reject(R,Spot.X+43.01,Spot.Y);
        Reject(R,Spot.X+31.,Spot.Y+31.);
        Shoot(R,{Spot.X+43.,Spot.Y},false,true,I);
        TargetIs(R,Spot);
        Shoot(R,Spot,true,I%2==0,I+1);
    }
    assert(R.Finished() && R.Taken==10);
    TargetIs(R,{});
    Reject(R,Marks[0].X,Marks[0].Y);
    R.Start(EMode::World);
    for (int I=0; I<5; ++I) Shoot(R,Marks[I],true,false,I+1);
    assert(R.Finished() && R.Taken==5);
    R.Start(EMode::World);
    for (int I=0; I<10; ++I) Shoot(R,Marks[0],false,false,0);
    assert(R.Finished() && R.Taken==10);
    Reject(R,Marks[0].X,Marks[0].Y);
}

static void Tricks()
{
    FRound R;
    R.Start(EMode::Tricks);
    TargetIs(R,{});
    Reject(R,1072.01,580.);
    Reject(R,436.99,580.);
    Shoot(R,{1072.,580.},true,false,0);
    Shoot(R,{437.,306.},false,true,0);
    Shoot(R,{800.,580.},true,true,1);
    TargetIs(R,Marks[0]);
    Reject(R,657.,580.);
    Shoot(R,Marks[0],true,true,1);
    TargetIs(R,Marks[0]);
    Shoot(R,{847.,417.},true,false,2);
    TargetIs(R,{});
    Reject(R,525.,580.);
    Shoot(R,{510.,580.},true,true,2);
    Shoot(R,{510.,580.},true,false,3);
    assert(R.Finished() && R.Taken==7);
    Reject(R,510.,580.);
    R.Start(EMode::Tricks);
    for (int I=0; I<10; ++I) Shoot(R,Marks[0],true,false,0);
    assert(R.Finished() && R.Taken==10);
    Reject(R,Marks[0].X,Marks[0].Y);
}

int main()
{
    FreeAndStripe();
    Threes();
    World();
    Tricks();
    std::puts("Court rounds passed: five modes, boundaries, retries, cancellation and scoring.");
}
