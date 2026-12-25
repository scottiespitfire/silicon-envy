#include "../Source/Vectra/AfterHoursPaper.h"
#include <cassert>
#include <cstdio>
#include <cstring>

namespace
{
    using namespace Vectra::AfterHours;
    constexpr float Dt=1.f/60.f;
    struct FScreen
    {
        int Faces=0;
        void Check(float X,float Y,unsigned C)
        {
            if(!(X>=0 && X<=960 && Y>=0 && Y<=540)) std::printf("Bad vertex %f,%f\n",X,Y);
            assert(X>=0 && X<=960 && Y>=0 && Y<=540 && C<=0xffffff);
        }
        void Rect(float X,float Y,float W,float H,unsigned C)
        {
            Check(X,Y,C); Check(X+W,Y+H,C);
            assert(W>0 && H>0);
            Faces+=2;
        }
        void Tri(float X,float Y,float U,float V,float A,float B,unsigned C)
        {
            Check(X,Y,C); Check(U,V,C); Check(A,B,C);
            ++Faces;
        }
        void Disc(float X,float Y,float W,float H,unsigned C)
        {
            Check(X-W,Y-H,C); Check(X+W,Y+H,C);
            Faces+=W+H>75 ? 32 : 14;
        }
        void Label(float X,float Y,float Size,const char* Text,unsigned C)
        {
            Check(X,Y,C);
            assert(Size>=18 && Text && *Text);
        }
        void Line(float X,float Y,float U,float V,float W,unsigned C)
        {
            Check(X,Y,C); Check(U,V,C); assert(W>0);
            Faces+=2;
        }
    };
    int Peak=0;
    template<class T> void Frame(const T& Game)
    {
        FScreen P;
        Game.Draw(P);
        assert(P.Faces>200 && P.Faces<2000);
        if(P.Faces>Peak) Peak=P.Faces;
    }
    template<class T> void Release(T& Game,int Ticks)
    {
        for(int I=0;I<Ticks;++I) Game.Tick(Dt,16,0);
        assert(!Game.Air && Game.Drawing);
        Game.Tick(Dt,0,0);
        assert(Game.Air && !Game.Drawing);
    }
    template<class T> void Cancel(T& Game)
    {
        Game.Tick(Dt,16,16);
        assert(Game.Drawing);
        Game.Hold=0;
        Game.Drawing=false;
        Game.Tick(Dt,0,0);
        assert(!Game.Air && !Game.Score);
    }
    template<class T> void Wait(T& Game,bool Draw=true)
    {
        for(int I=0;I<600 && Game.Air;++I)
        {
            Game.Tick(Dt,0,0);
            if(Draw && I%3==0) Frame(Game);
        }
        assert(!Game.Air && Game.Rest>0);
        for(int I=0;I<110 && Game.Rest>0;++I) Game.Tick(Dt,0,0);
    }
    void Planes()
    {
        FPlane G;
        Frame(G);
        Cancel(G);
        G.Tick(Dt,1,1);
        assert(G.Fold==0);
        G.Tick(Dt,2,2);
        assert(G.Fold==1);
        G.Tick(Dt,4,0);
        assert(G.Angle>.33f);
        G.Tick(Dt,8,0);
        int Best=0,Landings=0,Charge=0;
        for(int Ticks=1;Ticks<=66;++Ticks)
        {
            FPlane P;
            Release(P,Ticks);
            Wait(P);
            if(P.Landings) ++Landings;
            if(P.Score>Best) { Best=P.Score; Charge=Ticks; }
        }
        std::printf("Default plane: %d landing powers, best %d at %d frames\n",Landings,Best,Charge);
        assert(Landings && Charge>=32 && Charge<=38);
        FPlane Rising;
        Release(Rising,Charge);
        auto Diving=Rising;
        for(int I=0;I<30;++I)
        {
            Rising.Tick(Dt,4,0);
            Diving.Tick(Dt,8,0);
        }
        assert(Rising.Air && Diving.Air && Rising.A.Y<Diving.A.Y);
        int Paths=0,Perfect=0;
        for(int F=0;F<3;++F)
            for(int A=-28;A<=30;A+=2)
                for(int H=8;H<=66;H+=2)
                {
                    FPlane P;
                    for(int K=0;K<F;++K) P.Tick(Dt,2,2);
                    for(int K=0;K<std::abs(A);++K) P.Tick(Dt,A<0 ? 8 : 4,0);
                    Release(P,H);
                    Wait(P,false);
                    Paths+=P.Landings;
                    if(P.Score==940) ++Perfect;
                }
        assert(Paths>0 && Perfect>0);
        for(int I=0;I<5;++I)
        {
            bool Reachable=false;
            for(int H=1;H<=66;++H)
            {
                FPlane P;
                P.Round=I;
                Release(P,H);
                Wait(P,false);
                if(P.Landings) Reachable=true;
            }
            assert(Reachable);
            Release(G,Charge);
            Wait(G);
        }
        assert(G.Over);
        Frame(G);
        std::printf("Fold and pitch sweep: %d landings, %d perfect routes\n",Paths,Perfect);
    }
    void Hoops()
    {
        FBasket B;
        Frame(B);
        Cancel(B);
        Release(B,int(std::round(B.RangePower()*60/.81f)));
        Wait(B);
        assert(B.Score==280 && B.Made==1);
        for(int I=1;I<7;++I)
        {
            for(int K=0;K<172;++K) B.Tick(Dt,I%2 ? 5 : 10,0);
            assert(B.Distance==(I%2 ? 520 : 180));
            Frame(B);
            Release(B,I%2 ? 74 : 1);
            Wait(B);
        }
        assert(B.Over && B.Score>=280);
        int Clean=0,Banks=0,Blocked=0;
        for(int I=0;I<7;++I)
            for(int H=1;H<=74;++H)
            {
                FBasket P;
                P.Shot=I;
                P.Distance=I==0 ? 520.f : 180.f;
                P.Clock=2.5f;
                Release(P,H);
                while(P.Air) { P.Tick(Dt,0,0); Frame(P); }
                if(P.Bank) ++Banks;
                if(!std::strcmp(P.Note,"Chair back")) ++Blocked;
                if(P.Score==520) ++Clean;
            }
        std::printf("Basket: %d maximum-range makes, %d rim hits, %d chair strikes\n",Clean,Banks,Blocked);
        assert(Clean && Banks && Blocked);
    }
}

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    Planes();
    Hoops();
    std::printf("Paper cartridges passed. Peak %d triangles\n",Peak);
}
