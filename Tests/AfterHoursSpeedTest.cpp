#include "../Source/Vectra/AfterHoursSpeed.h"
#include <cassert>
#include <cstdio>

namespace
{
    using namespace Vectra::AfterHours;
    constexpr float Dt=1.f/60.f;
    struct FScreen
    {
        int Faces=0, Text=0;
        void Vertex(float X,float Y,unsigned Color) const
        {
            if(!(X>=-.01f && X<=960.01f && Y>=-.01f && Y<=540.01f))
                std::printf("Out of canvas: %.4f %.4f\n",X,Y);
            assert(X>=-.01f && X<=960.01f && Y>=-.01f && Y<=540.01f);
            assert(Color<=0xffffff);
        }
        void Rect(float X,float Y,float W,float H,unsigned C)
        {
            assert(W>0 && H>0);
            Vertex(X,Y,C); Vertex(X+W,Y+H,C);
            Faces+=2;
        }
        void Disc(float X,float Y,float W,float H,unsigned C)
        {
            assert(W>0 && H>0);
            Vertex(X-W,Y-H,C); Vertex(X+W,Y+H,C);
            Faces+=W+H>75 ? 32 : 14;
        }
        void Line(float X,float Y,float U,float V,float W,unsigned C)
        {
            assert(W>0);
            Vertex(X,Y,C); Vertex(U,V,C);
            Faces+=2;
        }
        void Tri(float X,float Y,float U,float V,float A,float B,unsigned C)
        {
            Vertex(X,Y,C); Vertex(U,V,C); Vertex(A,B,C);
            ++Faces;
        }
        void Label(float X,float Y,float S,const char* T,unsigned C)
        {
            assert(S>=18 && T && *T);
            Vertex(X,Y,C);
            for(;*T;++T) assert(*T>=32 && *T<127);
            ++Text;
        }
    };
    int Peak=0;
    template<class T> void Frame(const T& Game)
    {
        FScreen P;
        Game.Draw(P);
        assert(P.Text>0 && P.Faces>150 && P.Faces<2000);
        if(P.Faces>Peak) Peak=P.Faces;
    }
    template<class T> void Finish(T Game)
    {
        for(int I=0;I<60*240 && !Game.Over;++I)
        {
            Game.Tick(Dt,0,0);
            if(I%4==0) Frame(Game);
        }
        assert(Game.Over && Game.Score>0);
        int Score=Game.Score;
        Game.Tick(Dt,31,31);
        assert(Game.Over && Game.Score==Score);
        Frame(Game);
    }
    void Race()
    {
        FTurbo G;
        Frame(G);
        Finish(G);
        // Test the same encounter as a collision, close overtake and clean pass.
        for(int I=0;I<3;++I)
        {
            FTurbo C;
            C.Traffic[0].Ahead=.01f;
            C.Offset=float(I)*.38f;
            C.Tick(Dt,0,0);
            assert(C.Event==I+1 && C.Bonus==(I==0 ? 0 : I==1 ? 250 : 100));
            assert((C.Remaining<30)==(I==0));
            C.Tick(Dt,0,0);
            assert(C.Passes==(I==0 ? 0 : 1));
            Frame(C);
        }
        for(int I=0;I<36;++I) G.Tick(Dt,I<18 ? 18 : 17,0);
        assert(G.Charge>.99f);
        G.Tick(Dt,4,0);
        assert(G.Turbo>1.f);
        for(int I=0;I<40;++I) G.Tick(Dt,4,0);
        assert(G.Speed>46);
        for(int I=0;I<70;++I) G.Tick(Dt,8,0);
        assert(G.Speed<30);

        // Reach at least two time extensions by steering and using the gas.
        FTurbo Lap;
        for(int I=0;I<60*125 && !Lap.Over;++I)
        {
            float Z=500.f;
            int Lane=0;
            for(const auto& C:Lap.Traffic)
                if(C.Ahead>0 && C.Ahead<Z) { Z=C.Ahead; Lane=C.Lane; }
            const float Target=Lane==0 ? .61f : 0.f;
            const float Error=Target-Lap.Offset-Lap.Slide*.065f;
            Lap.Tick(Dt,4|(Error>.04f ? 2 : Error<-.04f ? 1 : 0),0);
            Frame(Lap);
        }
        assert(Lap.Stage>=3 && Lap.Passes>30);
        std::printf("Race stage %d, passes %d, score %d\n",Lap.Stage,Lap.Passes,Lap.Score);
    }
    void Chase()
    {
        FNeon G;
        Frame(G);
        Finish(G);
        G.Tick(Dt,4,4);
        for(int I=0;I<19;++I) G.Tick(Dt,4,0);
        assert(G.Jumps==1 && G.Y<340);
        G.Tick(Dt,4,4);
        const float FirstVelocity=G.Vy;
        G.Tick(Dt,4,4);
        assert(G.Jumps==2 && G.Vy>FirstVelocity);
        for(int I=0;I<20;++I) G.Tick(Dt,8,0);
        assert(G.Low && G.Jumps==0 && G.Y==G.FloorY);

        for(int I=0;I<2;++I)
        {
            FNeon C;
            C.Guard[0]={C.X+13,FNeon::EPatrol::Rail};
            for(int J=0;J<8;++J) C.Tick(Dt,I==0 ? 0 : 8,0);
            assert(C.Hearts==2+I);
            Frame(C);
        }
        FNeon F;
        for(int I=0;I<148;++I) F.Tick(Dt,16,0);
        assert(!F.Guard[0].Active && F.Points>=100 && F.Stars==3 && F.Hearts==3);
        FNeon Scout;
        Scout.Guard[0]={Scout.X+445,FNeon::EPatrol::Scout};
        for(int I=0;I<45;++I) Scout.Tick(Dt,0,0);
        assert(Scout.Guard[0].Bolt>Scout.X);
        for(int I=0;I<45;++I) Scout.Tick(Dt,8,0);
        assert(Scout.Hearts==3);

        // Survive the opening quartet by reading the obstacles on approach.
        FNeon Run;
        for(int I=0;I<600;++I)
        {
            int Held=16, Pressed=0;
            for(const auto& C:Run.Guard)
            {
                const float Lead=C.X-Run.X;
                if(C.Kind==FNeon::EPatrol::Saw && Lead<78 && Lead>65 && Run.Jumps==0) Pressed=4;
                if(C.Kind==FNeon::EPatrol::Rail && Lead<120 && Lead>-91) Held|=8;
                if(C.Bolt>Run.X-48 && C.Bolt<Run.X+110) Held|=8;
            }
            Run.Tick(Dt,Held,Pressed);
            Frame(Run);
        }
        assert(Run.Hearts==3 && Run.Score>400);
        std::printf("Rooftops %d hearts, %d stars, score %d\n",Run.Hearts,Run.Stars,Run.Score);
    }
}

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    Race();
    Chase();
    std::printf("Speed cartridges passed, peak %d triangles\n",Peak);
}
