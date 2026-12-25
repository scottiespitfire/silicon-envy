#include "../Source/Vectra/AfterHoursAim.h"
#include <cassert>
#include <cstdio>

namespace
{
    using namespace Vectra::AfterHours;
    constexpr float Dt=1.f/60.f;
    struct FScreen
    {
        int Faces=0, Text=0;
        static void Vertex(float X,float Y,unsigned C)
        {
            assert(X>=0 && X<=960 && Y>=0 && Y<=540 && C<=0xffffff);
        }
        void Rect(float X,float Y,float W,float H,unsigned C)
        {
            Vertex(X,Y,C); Vertex(X+W,Y+H,C);
            assert(W>0 && H>0);
            Faces+=2;
        }
        void Disc(float X,float Y,float W,float H,unsigned C)
        {
            Vertex(X-W,Y-H,C); Vertex(X+W,Y+H,C);
            assert(W>0 && H>0);
            Faces+=W+H>75 ? 32 : 14;
        }
        void Tri(float X,float Y,float U,float V,float A,float B,unsigned C)
        {
            Vertex(X,Y,C); Vertex(U,V,C); Vertex(A,B,C);
            ++Faces;
        }
        void Line(float X,float Y,float U,float V,float W,unsigned C)
        {
            Vertex(X,Y,C); Vertex(U,V,C);
            assert(W>0);
            Faces+=2;
        }
        void Label(float X,float Y,float H,const char* T,unsigned C)
        {
            Vertex(X,Y,C);
            assert(H>=18 && T && *T);
            ++Text;
        }
    };
    int Peak=0;
    template<class T>
    void Frame(const T& Game)
    {
        FScreen Screen;
        Game.Draw(Screen);
        if(Screen.Faces>Peak) Peak=Screen.Faces;
        assert(Screen.Faces>250 && Screen.Faces<2000 && Screen.Text>1);
    }

    void Darts()
    {
        using D=FDarts;
        assert(D::Value(D::Center)==50);
        assert(D::Value({300,250})==25);
        assert(D::Value({300,60})==0);
        for(int I=0;I<20;++I)
        {
            const auto V=AimArt::Direction(float(I-5)*D::Sector);
            assert(D::Value(D::Center+V*100)==D::Ring[I]);
            assert(D::Value(D::Center+V*124)==3*D::Ring[I]);
            assert(D::Value(D::Center+V*201)==2*D::Ring[I]);
        }
        D Game;
        Frame(Game);
        for(int Visit=0;Visit<9;++Visit)
        {
            for(int I=0;I<36;++I) Game.Tick(Dt,16,0);
            assert(Game.Drawing && !Game.Over && Game.Count==Visit);
            Game.Tick(Dt,0,0);
            assert(Game.Flight>0 && Game.Count==Visit);
            for(int I=0;I<21;++I) { Game.Tick(Dt,0,0); Frame(Game); }
            assert(Game.Count==Visit+1 && Game.Marks[Visit]==50);
        }
        Game.Tick(Dt,31,31);
        assert(Game.Over && Game.Score==450 && !Game.Drawing);
        D Slow;
        for(int I=0;I<100;++I) Slow.Tick(Dt,10,0);
        assert(Slow.Aim.X==512 && Slow.Aim.Y==482);
        Slow.Tick(Dt,0,16);
        for(int I=0;I<23;++I) { Slow.Tick(Dt,0,0); Frame(Slow); }
        assert(Slow.Hits[0].Y>Slow.Aim.Y && Slow.Count==1 && Slow.Score==0);
        std::printf("Darts: all 20 sectors, 9 bullseyes, deliberate miss passed\n");
    }

    void Shoot(FPool& Table,int Frames)
    {
        const int Prior=Table.Turns;
        for(int I=0;I<Frames;++I) Table.Tick(Dt,16,0);
        Frame(Table);
        Table.Tick(Dt,0,0);
        assert(Table.Moving && Table.Turns==Prior+1);
        for(int I=0;I<450 && Table.Moving;++I)
        {
            Table.Tick(Dt,31,31);
            if(I%5==0) Frame(Table);
        }
        assert(!Table.Moving && Table.Turns==Prior+1 && !Table.Balls[0].Sunk);
        Frame(Table);
    }
    void Pool()
    {
        FPool Game;
        Frame(Game);
        Game.Tick(Dt,2,0);
        const float Coarse=Game.Angle-.032f;
        const float Start=Game.Angle;
        Game.Tick(Dt,4,0);
        assert(Start>Game.Angle && Start-Game.Angle<Coarse*.2f);
        for(int I=0;I<12 && !Game.Over;++I)
        {
            Shoot(Game,63);
            for(int K=0;K<39;++K) Game.Tick(Dt,2,0);
        }
        assert(Game.Over && (Game.Sunk==6 || Game.Turns==12));

        FPool Contact;
        Contact.Balls[0].At={480,282};
        Contact.Balls[1].At={480,195};
        Contact.Angle=-AimArt::Tau*.25f;
        Shoot(Contact,29);
        assert(Contact.Sunk==1 && Contact.Score==100 && !Contact.Scratch);
        Contact.Balls[0].At={480,282};
        Contact.Balls[2].At={278,289};
        Shoot(Contact,25);
        assert(Contact.Scratch && Contact.Score==25 && Contact.Balls[0].At.Y!=289);
        Contact.Balls[0].At={480,282};
        Contact.Balls[2].At={480,192};
        for(int I=3;I<7;++I) Contact.Balls[I].Sunk=true;
        Contact.Sunk=5;
        Shoot(Contact,26);
        assert(Contact.Over && Contact.Sunk==6 && Contact.Score==1325);
        for(int I=0;I<22;++I) Contact.Tick(Dt,16,16);
        assert(Contact.Score==1325 && Contact.Turns==3);

        for(auto Mouth:FPool::Pockets)
        {
            FPool Rim;
            Rim.Balls[1].At=Mouth;
            Rim.Cushion(1);
            Rim.Cushion(1);
            assert(Rim.Sunk==1 && Rim.Score==100);
        }
        FPool Rail;
        Rail.Balls[0].At={79,235};
        Rail.Balls[0].Velocity={-160,30};
        Rail.Cushion(0);
        assert(Rail.Balls[0].Velocity.X>0 && Rail.Balls[0].Velocity.Y==30);
        int Potted=0;
        for(int I=-16;I<=16;++I)
        {
            FPool Rack;
            Rack.Angle=.004f*float(I);
            Shoot(Rack,63);
            Potted+=Rack.Sunk;
        }
        std::printf("Pool: 33 breaks, %d pockets, scratch recovery and clear passed\n",Potted);
    }
}

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    Darts();
    Pool();
    std::printf("Aim cartridges passed, peak %d triangles\n",Peak);
}
