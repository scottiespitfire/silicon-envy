#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../Source/Vectra/Entertainment.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>

struct FPaint
{
    int Count=0;
    int ShotCount=-1;
    void Track(float V) { assert(std::isfinite(V)); ++Count; }
    void Rect(float X,float Y,float W,float H,unsigned) { Track(X+Y+W+H); }
    void Line(float X,float Y,float A,float B,float W,unsigned) { Track(X+Y+A+B+W); }
    void Tri(float X,float Y,float A,float B,float C,float D,unsigned) { Track(X+Y+A+B+C+D); }
    void Disc(float X,float Y,float W,float H,unsigned) { Track(X+Y+W+H); }
    void Label(float X,float Y,float S,const char* Words,unsigned)
    {
        assert(Words); Track(X+Y+S);
        if (std::strncmp(Words,"DART ",5)==0) ShotCount=std::atoi(Words+5)-1;
        if (std::strncmp(Words,"SHOTS ",6)==0) ShotCount=12-std::atoi(Words+6);
    }
};

int main()
{
    Vectra::FEntertainment Host;
    for (int Table : {6,7})
    {
        Vectra::AfterHours::FConsole Play;
        Play.Open();
        Play.Launch(Table);
        const auto CheckShots=[&](int Expected){
            for (int I=0;I<6;++I) Play.Tick(.1f,0,0);
            FPaint Paint;
            Play.Draw(Table,Paint);
            assert(Paint.ShotCount==Expected);
        };
        for (int Interrupt=0;Interrupt<4;++Interrupt)
        {
            Play.Tick(.1f,16,16);
            if (Interrupt==0) { Play.Pause(); Play.Pause(); }
            if (Interrupt==1) { Play.Back(); Play.Launch(Table); }
            if (Interrupt==2) { Play.Close(); Play.Open(); Play.Launch(Table); }
            if (Interrupt==3) Play.CancelCharge(); // Settings
            Play.Tick(.1f,16,0); // Space is still down when play resumes.
            CheckShots(0);
        }
        Play.Tick(1.f/240.f,16,16); // Unconsumed input on a fast display.
        Play.CancelCharge();
        CheckShots(0);
        Play.Tick(.1f,16,16);
        Play.Tick(.05f,0,0);
        Play.CancelCharge(); // Already in flight.
        CheckShots(1);
    }
    std::puts("PASS darts and pool cancel interrupted charges, preserve committed shots");
    {
        Vectra::FEntertainment Seats;
        auto& Play=Seats.Console;
        Play.Open();
        Play.Launch(0);
        for (int I=0;I<48;++I) Play.Tick(1.f/60.f,4,I==0?4:0);
        assert(Play.Score(0)>0);
        Play.Close();
        Play.Open();
        Play.Move(1,0);
        Play.Launch(Play.Selected);
        for (int I=0;I<26;++I) Play.Tick(1.f/60.f,0,0);
        for (int I=0;I<56;++I) Play.Tick(1.f/60.f,8,0);
        for (int I=0;I<40;++I) Play.Tick(1.f/60.f,0,0);
        for (int I=0;I<84;++I) Play.Tick(1.f/60.f,4,0);
        assert(Play.Best[1]>0 && Play.Best[0]>0);
    }
    auto& Shelf=Host.Console;
    Host.PlayClip(1);
    Host.Watch(2.f);
    Host.Moves=7;
    Shelf.Launch(0);
    assert(!Shelf.IsOpen() && !Shelf.Playing());
    Shelf.Open();
    Shelf.Move(-1,-1);
    assert(Shelf.Selected==5);
    Shelf.NextPage();
    assert(Shelf.Selected==11);
    Shelf.Move(1,1);
    assert(Shelf.Selected==6);
    Shelf.NextPage();
    assert(Shelf.Selected==12);
    Shelf.NextPage();
    assert(Shelf.Selected==0);
    Shelf.Launch(-1);
    Shelf.Launch(18);
    assert(Shelf.Active==-1);
    Shelf.Launch(2);
    Shelf.Tick(1.f/240,16,16);
    assert(Shelf.Score(2)==0);
    for(int I=0;I<3;++I) Shelf.Tick(1.f/240,0,0);
    assert(Shelf.Score(2)==1 && Shelf.Best[2]==1);
    Shelf.NextPage();
    Shelf.Move(1,0);
    assert(Shelf.Selected==2);
    Shelf.Restart();
    assert(Shelf.Score(2)==1);
    Shelf.Pause();
    Shelf.Tick(20.f,16,16);
    assert(!Shelf.Playing() && Shelf.Score(2)==1);
    Shelf.Back();
    Shelf.Back();
    Shelf.Tick(10.f,16,16);
    assert(!Shelf.IsOpen());
    Shelf.Open();
    Shelf.Launch(2);
    assert(Shelf.Score(2)==1);
    Shelf.Pause();
    Shelf.Restart();
    assert(Shelf.Score(2)==0 && Shelf.Best[2]==1);
    Shelf.Launch(10);
    Shelf.Tick(.05f,16,0);
    assert(Shelf.Score(10)==0);
    Shelf.Tick(.05f,16,16);
    assert(Shelf.Score(10)>0);
    Shelf.Pause();
    Shelf.Restart();
    assert(Shelf.Score(10)==0 && Shelf.Playing());
    int Records[6]{};
    Shelf.ExportBest(Records);
    Vectra::FEntertainment Next;
    assert(Next.Console.ImportBest(Records));
    Records[5]=-1;
    Records[2]=100;
    assert(!Next.Console.ImportBest(Records));
    Records[5]=100000000;
    assert(!Next.Console.ImportBest(Records));
    assert(Next.Console.Best[2]==1 && Next.Console.Best[10]==0 && !Next.Console.IsOpen());
    for(int I=0;I<Shelf.GameCount;++I)
    {
        Shelf.Open();
        Shelf.Launch(I);
        assert(Shelf.Started[I] && Shelf.Playing());
        Shelf.Tick(std::numeric_limits<float>::quiet_NaN(),31,31);
        for(int Tick=0;Tick<900;++Tick)
        {
            int Bits=1<<((Tick/17)%5);
            Shelf.Tick(1.f/60.f,Bits,Tick%17==0 ? Bits : 0);
            if(Tick%30==0)
            {
                FPaint Paint;
                Shelf.Draw(I,Paint);
                assert(Paint.Count>=10);
                if(Shelf.Finished(I)) Shelf.Restart();
                const int Score=Shelf.Score(I);
                Shelf.Close();
                Shelf.Tick(.1f,31,31);
                Shelf.Open();
                Shelf.Launch(I);
                assert(Shelf.Playing() && Score==Shelf.Score(I));
            }
        }
    }
    assert(Host.Moves==7 && Host.ClipTime==2.f && Host.bPlaying);
    Host.bBroadcast=true;
    Host.PlayClip(2);
    assert(!Host.bBroadcast && Host.ClipIndex==2);
    for(int Channel=0;Channel<4;++Channel)
    {
        int Changes=0;
        const char* Previous="";
        for(int Frame=0;Frame<1440;++Frame)
        {
            FPaint Paint;
            const float Time=Frame/60.f;
            using namespace Vectra::AfterHours;
            const char* Words=Channel==0 ? Comedy(Paint,Time) : Channel==1 ? Reef(Paint,Time) :
                Channel==2 ? Sports(Paint,Time) : Market(Paint,Time);
            assert(Words && *Words && Paint.Count>=20);
            if(std::strcmp(Previous,Words)) ++Changes;
            Previous=Words;
        }
        assert(Changes>=3);
    }
    std::puts("PASS 5760 captioned frames across channels 8, 10, 12 and 15");
    std::puts("PASS 18 activities, 540 interruption resumes, 240 Hz taps, pause and reset, 6 saved highs, app isolation");
}
