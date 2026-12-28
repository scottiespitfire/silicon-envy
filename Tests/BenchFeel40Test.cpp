#include "../Source/Vectra/BenchFeel39.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>

using namespace Vectra::Bench39;

int main()
{
    FHeatCount50 Mix;
    Mix.Read(214.9f); Mix.Read(215.f); Mix.Read(235.f); Mix.Read(250.f); Mix.Read(250.01f);
    assert(Mix.Cold==1 && Mix.Set==3 && Mix.Burnt==1 && !Mix.Releasable());
    FHeatCount50 LastBurn;
    LastBurn.Read(224.f); LastBurn.Read(223.f); LastBurn.Read(252.f);
    assert(LastBurn.Releasable() && LastBurn.Set==2 && LastBurn.Burnt==1 && !LastBurn.Cold);
    assert(!FinishHeat40(LastBurn.Releasable(),false,true,false));
    assert(FinishHeat40(LastBurn.Releasable(),false,false,false));
    FGesture40 G;
    G.Cool();
    assert(G.Print(.44,true)==0.f);
    for(int I=0;I<300;++I) assert(G.Print(.45,false)<.02f);
    assert(G.Print(1.,false)<.6f && G.Print(0.,false)==1.f);
    assert(G.Print(1.,true)==0.f && G.Print(-.2,false)==1.f);
    // A zoom/pan beneath a stationary pointer must not move the squeegee.
    for(const int Direction:{-1,1})
    {
        const double Start=580.-Direction*108.;
        assert(G.Sweep46(Start,480.,580.,440.,true)==0.f);
        for(int I=0;I<300;++I)
            assert(G.Sweep46(Start,480.,580.-I*Direction,440.+I,false)==0.f);
        assert(G.Sweep46(580.,480.,580.,440.,false)==.5f);
        assert(G.Sweep46(580.+Direction*108.,480.,580.,440.,false)==1.f);
        assert(G.Sweep46(Start,480.,580.,440.,true)==0.f);
        assert(G.Sweep46(580.,552.,580.,440.,false)<0.f);
    }
    static_assert(OnJoint(0,2.78,-2.78) && !OnJoint(0,2.8,0.));
    static_assert(OnJoint(1,.90,1.13) && !OnJoint(1,1.13,.90));
    static_assert(OnJoint(5,1.13,.90) && !OnJoint(5,.90,1.13));
    static_assert(!OnJoint(-1,0.,0.) && !OnJoint(9,0.,0.));

    // The CraftRoute drop positions are at a 44 degree field of view.
    const double F=800./std::tan(22.*std::acos(-1.)/180.);
    const double C=std::sqrt(.75);
    const double D=87.5+.5*4.16+1.73*C;
    const double Y=450.-F*(C*4.16-.865+1.65)/D;
    assert(std::abs(Y-355.)<1.);
    assert(std::abs(800.-F*(9.722+1.29)/D-561.)<1.);
    assert(std::abs(800.-F*(9.722-1.29)/D-617.)<1.);
    assert(OnSite(1,0,.67,.85) && !OnSite(1,0,.85,.67));
    assert(OnSite(1,4,.85,.67) && !OnSite(1,4,.67,.85));
    assert(!OnSite(1,0,0.,1.29) && !OnSite(0,0,1.6,0.));
    assert(PeelProgress(64.,-48.)==1. && PeelProgress(-64.,48.)==0.);
    for(int P=-800;P<=800;P+=50)
        for(double Z=72.;Z<=104.;Z+=2.)
            for(double T=0.;T<=1.;T+=.125)
            {
                const double Now=F+T*1700.;
                const double Offset=PivotPan(P,Z,32.5*T,F,Now);
                assert(std::abs((P*Z/F-Offset)*Now/(Z-32.5*T)-P)<1.e-9);
            }
    float A=25.f,B=25.f;
    while(A<220.f) G.Heat(0,.01f,A);
    const float First=A;
    assert((FHeatReading40{G.Live[0],A}.Cue()==EHeatCue40::Release));
    for(int I=0;I<120;++I) G.Heat(1,.01f,B);
    assert(A==First && B<150.f && G.Live[0]<120.f);
    // A previously set package can cool completely while the others are
    // still unfinished. Re-aim must not resurrect the release cue or smoke.
    for(int I=0;I<60;++I) G.Heat(-1,.05f,A);
    assert(G.Live[0]==25.f && A==First);
    const float Restart=G.Heat(0,.01f,A);
    const FHeatReading40 Cooled{Restart,A};
    assert(G.LastJoint==0 && Joint(Restart)==EHeat::Cold && !Cooled.ShowFlux());
    assert(Cooled.Cue()==EHeatCue40::Set && Cooled.Peak==First);
    assert((FHeatReading40{G.Live[1],B}.Cue()==EHeatCue40::Warm));
    G.Heat(0,.01f,A);
    assert(A==First && Joint(A)==EHeat::Target);
    for(int I=0;I<400;++I) G.Heat(0,.01f,A);
    assert(A==272.f && Joint(A)==EHeat::Scorched);
    for(int I=0;I<50;++I) G.Heat(-1,.08f,A);
    assert(A==272.f && G.Live[0]==25.f && G.Live[1]==25.f);
    assert((FHeatReading40{G.Live[0],A}.Cue()==EHeatCue40::Repair && Service(A,false)));
    static_assert(FHeatReading40{215.f,215.f}.Cue()==EHeatCue40::Release);
    static_assert(FHeatReading40{235.f,235.f}.Cue()==EHeatCue40::Release);
    static_assert(FHeatReading40{235.01f,235.01f}.Cue()==EHeatCue40::Lift);
    static_assert(FHeatReading40{250.01f,250.01f}.Cue()==EHeatCue40::Burnt);
    static_assert(DisplayC40(214.99f)==214 && DisplayC40(235.f)==235);
    static_assert(DisplayC40(235.01f)==236 && DisplayC40(250.01f)==251);
    // Leave the last chip while still holding the wand, then release.
    static_assert(!FinishHeat40(true,true,true,false));
    static_assert(!FinishHeat40(true,false,true,false));
    static_assert(FinishHeat40(true,false,false,false));
    static_assert(!FinishHeat40(false,false,false,false));
    static_assert(FinishHeat40(true,false,true,true));
    for(const int Hz:{24,30,45,60,90,120})
    {
        int FirstBurn=0;
        for(const int Site:{0,2,4,8})
        {
            G.Cool();
            float Peak=25.f;
            int Frames=0;
            while(Peak<=250.f && Frames<4*Hz)
            {
                G.Heat(Site,1.f/Hz,Peak);
                assert(!FinishHeat40(Peak>=215.f,true,true,false));
                ++Frames;
            }
            assert(Joint(Peak)==EHeat::Scorched && G.LastJoint==Site);
            if(!Site) FirstBurn=Frames;
            assert(Frames==FirstBurn);
            float Idle=25.f;
            G.Heat(-1,1.f/Hz,Idle);
            assert(!FinishHeat40(true,false,true,false) && G.Live[Site]<Peak);
            assert(FinishHeat40(true,false,false,false) && Service(Peak,false));
        }
        G.Cool();
        for(int J=0;J<5;++J)
        {
            float Peak=25.f;
            int Frames=0;
            while(Peak<224.f) { G.Heat(J,1.f/Hz,Peak); ++Frames; }
            assert(Joint(Peak)==EHeat::Target && Frames/float(Hz)<2.8f);
        }
    }
    int Keys[4]={0,1,2,3};
    do
    {
        const unsigned Order=Keys[0]|(Keys[1]<<2)|(Keys[2]<<4)|(Keys[3]<<6);
        for(int N=1;N<=4;++N)
            for(int S=0;S<N;++S)
            {
                const auto Result=BackOut(Order,N,S);
                for(int I=0;I<4;++I)
                {
                    const int Index=I==N-1 ? S : I<S || I>=N ? I : I+1;
                    assert(int(Result>>(2*I))%4==Keys[Index]);
                }
            }
    } while(std::next_permutation(Keys,Keys+4));
    std::puts("BenchFeel40 PASS: sweep, zoom, alignment, peel, heat and 240 screw removals");
}
