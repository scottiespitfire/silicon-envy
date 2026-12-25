#include "../Source/Vectra/AfterHoursWater.h"
#include <cassert>
#include <cstring>

using namespace Vectra::AfterHours;
namespace
{
    constexpr float Step=1.f/60.f;
    struct FProbe
    {
        int Shapes=0,Triangles=0,Labels=0;
        void Point(float X,float Y)
        {
            assert(X>=0 && X<=960 && Y>=0 && Y<=540);
        }
        void Rect(float X,float Y,float W,float H,unsigned C)
        {
            if(!Shapes) assert(X==0 && Y==0 && W==960 && H==540);
            assert(W>0 && H>0 && C<=0xffffffu);
            Point(X,Y); Point(X+W,Y+H); ++Shapes; Triangles+=2;
        }
        void Disc(float X,float Y,float RX,float RY,unsigned C)
        {
            assert(RX>0 && RY>0 && C<=0xffffffu);
            Point(X-RX,Y-RY); Point(X+RX,Y+RY); ++Shapes; Triangles+=20;
        }
        void Line(float X,float Y,float X2,float Y2,float W,unsigned C)
        {
            assert(W>0 && C<=0xffffffu);
            Point(X,Y); Point(X2,Y2); ++Shapes; Triangles+=2;
        }
        void Tri(float X,float Y,float X2,float Y2,float X3,float Y3,unsigned C)
        {
            assert(C<=0xffffffu);
            Point(X,Y); Point(X2,Y2); Point(X3,Y3); ++Shapes; ++Triangles;
        }
        void Label(float X,float Y,float Size,const char* Text,unsigned C)
        {
            assert(Size>=20 && C<=0xffffffu && *Text);
            Point(X,Y);
            Point(X+float(std::strlen(Text))*Size*.62f,Y+Size);
            for(const char* It=Text;*It;++It) assert(*It>=' ' && *It<='~');
            ++Labels;
        }
    };

    int Frames=0,MaxShapes=0,MaxTriangles=0;
    template<class Game> void Check(const Game& G)
    {
        FProbe P;
        G.Draw(P);
        ++Frames;
        if(MaxShapes<P.Shapes) MaxShapes=P.Shapes;
        if(MaxTriangles<P.Triangles) MaxTriangles=P.Triangles;
        assert(P.Shapes>80 && P.Shapes<=450 && P.Triangles<2000 && P.Labels>0 && P.Labels<=30);
    }

    void Dive()
    {
        FDeep G;
        Check(G);
        G.Tick(0,31,31);
        assert(G.Time==0 && G.Ping==0);
        for(int I=0;I<36;++I) G.Tick(Step,8,0);
        assert(G.Cargo==1 && G.Value>0 && !G.Score);
        for(int I=0;I<37;++I) G.Tick(Step,4,0);
        assert(!G.Value && G.Score==100);
        for(int I=0;I<36;++I) G.Tick(Step,8,0);
        assert(G.Cargo==0);
        for(int I=0;I<1000;++I) G.Tick(Step,0,0);
        assert(G.Over && !G.Air && G.Score==100);
        const float End=G.Time;
        G.Tick(Step,31,31);
        assert(G.Time==End && G.Score==100);
        Check(G);

        FDeep Hit;
        auto J=Hit.Jelly(1);
        Hit.X=J.X; Hit.Y=J.Y;
        auto Safe=Hit;
        Safe.Tick(Step,16,16);
        Hit.Tick(Step,0,0);
        assert(Safe.Dazed[1]>0 && Safe.Air>99.f && Hit.Air<80.f && Hit.Shock>0);
        Hit.Tick(Step,0,0);
        assert(Hit.Air>78.f);

        // Complete all reefs with only direction and pulse inputs.
        G={};
        for(int Reef=0;Reef<3;++Reef)
        for(int I=0;I<8;++I)
        {
            const auto T=G.Treasure(I);
            const int Prior=G.Score;
            assert(G.Reef==Reef);
            for(int N=0;N<400 && (std::abs(T.X-G.X)>2.f || G.Air<99 || G.Ping>0);++N)
                G.Tick(Step,std::abs(T.X-G.X)>2.f ? (T.X<G.X ? 1 : 2) : 0,0);
            for(int N=0;N<150 && !G.Cargo;++N)
            {
                G.Tick(Step,G.Y>176 ? 24 : 8,0);
                Check(G);
            }
            assert(G.Cargo==1 && G.Score==Prior);
            for(int N=0;N<150 && G.Y>G.Surface;++N) G.Tick(Step,4,0);
            assert(G.Score>Prior);
        }
        assert(G.Over && G.Found==G.All);
        Check(G);
        std::printf("Deep Descent cleared three reefs and banked %d points.\n",G.Score);
    }

    using Phase=FBass::EPhase;
    void WaitFor(FBass& G,Phase Goal)
    {
        for(int N=0;N<360 && G.Phase!=Goal;++N)
        {
            G.Tick(Step,0,0);
            Check(G);
        }
        assert(G.Phase==Goal);
    }

    void Lake()
    {
        FBass G;
        Check(G);
        for(int I=0;I<600;++I) G.Tick(Step,0,0);
        assert(G.Phase==Phase::Aim && !G.Over);
        G.Tick(Step,16,16);
        WaitFor(G,Phase::Drift);
        G.Tick(Step,16,16);
        assert(G.Phase==Phase::Aim && !G.Score);
        G.Tick(Step,16,16);
        WaitFor(G,Phase::Bite);
        WaitFor(G,Phase::Escaped);
        WaitFor(G,Phase::Aim);
        for(const int Keys : {0,16})
        {
            G.Tick(Step,16,16);
            WaitFor(G,Phase::Bite);
            G.Tick(Step,16,16);
            for(int N=0;N<240 && G.Phase==Phase::Reel;++N) G.Tick(Step,Keys,0);
            assert(G.Phase==Phase::Escaped && !G.Score && !G.Caught);
            WaitFor(G,Phase::Aim);
        }
        for(int I=0;I<5;++I)
        {
            const int Kind=I%3;
            for(int N=0;N<180 && std::abs(G.Spot(Kind)-G.Aim)>4.f;++N)
            {
                G.Tick(Step,G.Spot(Kind)<G.Aim ? 1 : 2,0);
                Check(G);
            }
            G.Tick(Step,16,16);
            assert(G.Species==Kind && G.Quality>.85f);
            WaitFor(G,Phase::Bite);
            for(int N=0;N<(I==1 ? 39 : 7);++N) G.Tick(Step,0,0);
            G.Tick(Step,16,16);
            assert(G.Perfect==(I!=1));
            const int Prior=G.Score;
            bool Pull=true;
            for(int N=0;N<420 && G.Phase==Phase::Reel;++N)
            {
                if(G.Tension>.73f) Pull=false;
                if(G.Tension<.28f) Pull=true;
                G.Tick(Step,Pull ? 16 : 0,0);
                Check(G);
            }
            assert(G.Phase==Phase::Landed && G.Score==Prior+G.Points && G.Caught==I+1);
            assert(G.Points==3*G.Length+(I<3 ? 100 : 0));
            for(int N=0;N<160;++N) G.Tick(Step,0,0);
        }
        assert(G.Over && G.Album==7);
        const auto Final=G;
        G.Tick(Step,16,16);
        assert(G.Score==Final.Score && G.Time==Final.Time);
        std::printf("Bass Lake landed five fish across three species for %d points.\n",G.Score);
    }
}

int main()
{
    Dive();
    Lake();
    std::printf("Checked %d frames. Peak %d shapes, %d estimated triangles.\n",Frames,MaxShapes,MaxTriangles);
}
