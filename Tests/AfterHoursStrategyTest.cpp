#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../Source/Vectra/AfterHoursStrategy.h"
#include <cassert>

namespace
{
    using namespace Vectra::AfterHours;
    constexpr float Step=1.f/60.f;
    struct FBounds
    {
        int Marks=0, Labels=0;
        void Point(float X,float Y)
        {
            assert(X>=0.f && X<=960.f && Y>=0.f && Y<=540.f);
            ++Marks;
        }
        void Rect(float X,float Y,float Width,float Height,unsigned)
        {
            assert(Width>0.f && Height>0.f);
            Point(X,Y); Point(X+Width,Y+Height);
        }
        void Disc(float X,float Y,float RX,float RY,unsigned)
        {
            assert(RX>0.f && RY>0.f);
            Point(X-RX,Y-RY); Point(X+RX,Y+RY);
        }
        void Line(float X,float Y,float A,float B,float W,unsigned)
        {
            assert(W>0.f); Point(X,Y); Point(A,B);
        }
        void Tri(float X,float Y,float A,float B,float C,float D,unsigned)
        {
            Point(X,Y); Point(A,B); Point(C,D);
        }
        void Label(float X,float Y,float S,const char* Text,unsigned)
        {
            assert(S>=20.f && *Text);
            Point(X,Y); ++Labels;
        }
    };

    template<class T>
    void Paint(const T& Game)
    {
        FBounds P;
        Game.Draw(P);
        assert(P.Marks>100 && P.Labels>=3);
    }

    void Kingdoms()
    {
        FKingdoms Check;
        Paint(Check);
        Check.Tick(Step,1,1);
        Check.Tick(Step,16,16);
        assert(Check.Score==0 && Check.Round==1 && Check.Denied>0.f);
        assert(!Check.CanClaim(21,2) && Check.CanClaim(21,1));
        assert(!Check.CanClaim(13,1) && !Check.CanClaim(15,2));
        Check.Tick(Step,2,2);
        Check.Tick(Step,16,16);
        assert(Check.Score==1 && Check.Rival==0 && Check.Think>0.f);
        for (int I=0;I<120;++I) Check.Tick(Step,16,0);
        assert(Check.Round==2 && Check.Score==1 && Check.Rival>0);
        int Wins=0,Losses=0,Draws=0;
        unsigned Seed=17;
        for (int Match=0;Match<512;++Match)
        {
            FKingdoms Game;
            for (int Frame=0;Frame<900 && !Game.Over;++Frame)
            {
                if (Match<2 || !Frame) Paint(Game);
                int Press=0;
                if (Game.Think<=0.f)
                {
                    int Goal=Game.Choice(1);
                    if (Goal>=0 && Match>0)
                    {
                        Seed=Seed*1664525u+1013904223u;
                        Goal=int(Seed%35);
                        while (!Game.CanClaim(Goal,1)) Goal=(Goal+1)%35;
                    }
                    if (Goal>=0)
                    {
                        while (Game.Cursor!=Goal)
                        {
                            const int DX=Goal%7-Game.Cursor%7;
                            const int Dir=DX<0?1:DX>0?2:Goal<Game.Cursor?4:8;
                            const int Before=Game.Cursor;
                            Game.Tick(Step,Dir,Dir);
                            assert(Game.Cursor!=Before);
                        }
                        Press=16;
                    }
                }
                Game.Tick(Step,Press,Press);
            }
            assert(Game.Over && Game.Round==12);
            Paint(Game);
            int Sum[3]{};
            for (int I=0;I<35;++I) Sum[Game.Owner[I]]+=Game.Gem[I];
            assert(Sum[1]==Game.Score && Sum[2]==Game.Rival);
            Game.Tick(Step,16,16);
            assert(Game.Score==Sum[1] && Game.Rival==Sum[2]);
            if (Game.Score>Game.Rival) ++Wins;
            else if (Game.Score<Game.Rival) ++Losses;
            else ++Draws;
        }
        std::printf("Pocket Kingdoms / 512 matches / %d wins %d losses %d draws\n",Wins,Losses,Draws);
        assert(Wins && Losses);
    }

    void Orbital()
    {
        FOrbital Still;
        for (int Frame=0;Frame<2400 && !Still.Over;++Frame)
        {
            Still.Tick(Step,0,0);
            Paint(Still);
        }
        assert(Still.Over && !Still.Shield);
        FOrbital Shot;
        Shot.Spawn=5.f;
        for (auto& D:Shot.Drones) { D.Hull=3; D.X=480.f; D.Y=220.f; }
        Shot.Tick(Step,16,16);
        assert(Shot.Beam>0.f && Shot.Charge==0.f && Shot.Chain==5);
        for (const auto& D:Shot.Drones) assert(!D.Hull);
        for (int Frame=0;Frame<120;++Frame) Shot.Tick(Step,5,0);
        assert(Shot.X==30.f && Shot.Y==265.f && Shot.Charge==1.f);
        for (int Frame=0;Frame<180;++Frame) Shot.Tick(Step,10,0);
        assert(Shot.X==930.f && Shot.Y==455.f);
        FOrbital Pilot;
        int Patterns=0;
        for (int Frame=0;Frame<6000 && !Pilot.Over;++Frame)
        {
            float Lowest=0.f, Aim=Pilot.X;
            for (auto& D:Pilot.Drones) if (D.Hull>0)
            {
                Patterns|=1<<D.Kind;
                if (D.Y>Lowest) { Lowest=D.Y; Aim=D.X; }
            }
            int Input=0;
            if (Aim<Pilot.X-4.f) Input=1;
            if (Aim>Pilot.X+4.f) Input=2;
            if (Lowest && std::fabs(Aim-Pilot.X)<42.f) Input|=16;
            Pilot.Tick(Step,Input,0);
            Paint(Pilot);
        }
        std::printf("Orbital Defense / %d waves / %d shields / score %d\n",Pilot.Wave,Pilot.Shield,Pilot.Score);
        assert(Patterns==7 && Pilot.Wave==6 && Pilot.Score>0 && Pilot.Over && Pilot.Shield>0);
        const int Final=Pilot.Score;
        Pilot.Tick(Step,16,16);
        assert(Final==Pilot.Score);
    }
}
int main()
{
    Kingdoms();
    Orbital();
}
