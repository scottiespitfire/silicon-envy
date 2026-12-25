#include "../Source/Vectra/AfterHoursHouse.h"
#include <cassert>

using Vectra::AfterHours::FHouse;

struct FDesk
{
    int Tris=0, Labels=0;
    static void Point(float X,float Y)
    {
        assert(X>=0 && Y>=0 && X<=960 && Y<=540);
    }
    void Rect(float X,float Y,float W,float H,unsigned)
    {
        Point(X,Y); Point(X+W,Y+H);
        assert(W>0 && H>0);
        Tris+=2;
    }
    void Disc(float X,float Y,float RX,float RY,unsigned)
    {
        assert(RX>0 && RY>0);
        Point(X-RX,Y-RY); Point(X+RX,Y+RY);
        Tris+=RX+RY>75?32:14;
    }
    void Line(float A,float B,float C,float D,float Width,unsigned)
    {
        Point(A,B); Point(C,D);
        assert(Width>0);
        Tris+=2;
    }
    void Tri(float A,float B,float C,float D,float E,float F,unsigned)
    {
        Point(A,B); Point(C,D); Point(E,F);
        ++Tris;
    }
    void Label(float X,float Y,float Size,const char* Words,unsigned)
    {
        Point(X,Y+Size);
        assert(Size>0 && Words && *Words);
        ++Labels;
    }
};

static int Peak=0;
static void Draw(const FHouse& Game)
{
    FDesk P;
    Game.Draw(P);
    assert(P.Labels>=6 && P.Tris>100 && P.Tris<=3200);
    if(P.Tris>Peak) Peak=P.Tris;
}

int main()
{
    constexpr float Dt=1.f/60.f;
    for(int Offset : {0,1,-1})
    {
        FHouse Game;
        const auto Press=[&](int Mask){Game.Tick(Dt,Mask,Mask);};
        const auto Drop=[&]()
        {
            Press(16);
            assert(Game.Drop>0);
            for(int I=0;I<30;++I)
            {
                Game.Tick(Dt,16,0);
                Draw(Game);
            }
        };
        int Expected=0;
        for(int I=0;I<FHouse::Sections;++I)
        {
            assert(!Game.Stable() && !Game.Over && Game.Placed==I);
            for(int Edge : {5,10})
            {
                for(int K=0;K<110;++K) Game.Tick(Dt,Edge,0);
                assert(std::abs(Game.Shift)==48 && std::abs(Game.Lean)==24);
                Draw(Game);
                Drop();
                assert(Game.Slipped && Game.Placed==I && Game.Score==Expected);
                Press(16);
                assert(!Game.Slipped && !Game.Drop);
            }
            for(int K=0;K<100 && Game.Shift!=6*Offset;++K) Press(Game.Shift>6*Offset?1:2);
            assert(!Game.Stable());
            for(int K=0;K<60 && Game.Lean!=5*Offset;++K) Press(Game.Lean>5*Offset?4:8);
            assert(Game.Stable());
            Drop();
            Expected+=Offset==0?100:51;
            assert(Game.Score==Expected && Game.Placed==I+1 && !Game.Slipped);
        }
        assert(Game.Over && Game.Placed==9);
        for(int J=0;J<120;++J) Press(31);
        assert(Game.Over && Game.Score==Expected && Game.Placed==9);
        Draw(Game);
    }
    std::printf("House of Cards passed three complete builds, 54 retries, perfect 900 and both tolerance edges, %d peak triangles.\n",Peak);
}
