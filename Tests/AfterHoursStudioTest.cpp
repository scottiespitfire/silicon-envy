#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../Source/Vectra/Entertainment.h"
#include "../Source/Vectra/AfterHoursLens.h"
#include <cassert>
#include <cstdio>

int main()
{
    using namespace Vectra::AfterHours;
    FLens Frame;
    assert(!Frame.Discard() && !Frame.Reviewing);
    Frame.Adjust(100,-100,100);
    assert(Frame.Distance()==35 && Frame.Degrees()==16 && Frame.Light==4);
    Frame.Adjust(-100,100,-100);
    assert(Frame.Distance()==5000 && Frame.Degrees()==94 && Frame.Light==-4);
    for(int I=0;I<8;++I) assert(Frame.Add() && Frame.Selected==I && Frame.Count==I+1);
    assert(!Frame.Add());
    Frame.Toggle();
    assert(!Frame.Add());
    Frame.Pinned=6;
    Frame.Browse(1);
    assert(Frame.Selected==0);
    assert(!Frame.Discard() && Frame.RemovePending);
    Frame.Browse(1);
    assert(!Frame.RemovePending && Frame.Count==8);
    assert(!Frame.Discard() && Frame.Discard() && Frame.Pinned==5 && Frame.Count==7);
    Frame.Browse(4);
    assert(!Frame.Discard() && Frame.Discard() && Frame.Pinned==-1);
    for(int I=0; I<6; ++I) assert(!Frame.Discard() && Frame.Discard());
    assert(Frame.Count==0 && !Frame.Selected && !Frame.Discard());
    std::puts("PASS lens limits, 8-shot album, wrap, full, pin tracking, cancel and removal");

    FConsole Host;
    Host.Open();
    Host.Hobbies();
    assert(Host.Selected==12);
    Host.Launch(Host.Selected);
    assert(Host.Score(12)==15);
    for(int Hand=0;Hand<5;++Hand)
    {
        const int Score=Host.Score(12);
        assert(Host.Best[12]==0);
        Host.Tick(.05f,16,16);
        Host.Close();
        Host.Tick(2.f,0,0);
        Host.Open();
        Host.Launch(12);
        assert(Score==Host.Score(12));
        Host.Pause();
        Host.Tick(2.f,16,16);
        Host.Pause();
        for(int I=0;I<15;++I) Host.Tick(.05f,0,0);
        assert(std::abs(Host.Score(12)-Score)<=1);
        assert(Host.Finished(12)==(Hand==4));
        Host.Tick(.05f,16,16);
    }
    assert(Host.Best[12]==Host.Score(12));
    int Saved[6]{};
    Host.ExportBest(Saved);
    for(int Value:Saved) assert(!Value);
    Host.Restart();
    assert(Host.Playing() && Host.Score(12)==15);
    std::puts("PASS High Wire, 5 exits mid-flip, exactly 5 results, no cash or external high-score state");

    FKeys Studio;
    for(int Id=0;Id<24;++Id)
    {
        int Peak=0;
        assert(Studio.Sample(Id,0)==0 && Studio.Sample(Id,FKeys::Samples-1)==0);
        for(int T=0;T<FKeys::Samples;++T)
        {
            const int Magnitude=std::abs(int(Studio.Sample(Id,T)));
            if(Magnitude>Peak) Peak=Magnitude;
        }
        assert(Peak>1000 && Peak<23000);
    }
    for(int I=0;I<16;++I) Studio.Strike(I%8);
    assert(Studio.Length==16 && !Studio.Cursor);
    Studio.Tick(.01f,8,8);
    assert(Studio.Playing && Studio.TakeSound()==0);
    for(int I=1;I<33;++I)
    {
        for(int K=0;K<6;++K) Studio.Tick(.05f,0,0);
        assert(Studio.TakeSound()==I%8);
        assert(Studio.TakeSound()==-1);
    }
    Studio.Strike(7);
    assert(Studio.Tape[0]==0 && !Studio.Cursor);
    Host.Launch(14);
    Host.Strike(3);
    assert(Host.TakeSound()==3);
    Host.Pause();
    Host.Strike(5);
    assert(Host.TakeSound()==-1);
    std::puts("PASS 24 tones, 16-step loop, two repeats, live overdub isolation and pause");
}
