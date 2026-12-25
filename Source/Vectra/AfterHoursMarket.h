#pragma once
#include <cmath>

namespace Vectra::AfterHours
{
    // Midnight Market, a fictional infomercial. The desk fan's overdrive
    // lifts individual pages, then the catalogue offers its own solution.
    template<class T> const char* Market(T& P,float Time)
    {
        constexpr unsigned Plum=0x351D55,Gold=0xFFBF4D,Mint=0x73E8CE,Coral=0xFB6057,Paper=0xFFF6D7;
        Time=std::fmod(Time,24.f);
        for (int I=0;I<12;++I)
            P.Rect(80.f*I,0,80,540,I%2 ? 0x382365 : 0x402470);
        const float Pulse=std::sin(Time*2.f);
        for(int I=0; I<21; ++I)
        {
            const float X=float((I*231+68)%954),Y=float((I*139+19)%369);
            const float R=6.f+5.f*std::sin(Time*3.f+I);
            P.Tri(X-R,Y,X,Y-R*1.5f,X+R,Y,Gold);
            P.Tri(X-R,Y,X,Y+R*1.5f,X+R,Y,Gold);
        }
        P.Disc(287,234,223,223,0x75359A);
        P.Disc(287,234,195,195,0xAC52A5);
        P.Rect(0,389,960,151,0xCF6F63);
        P.Rect(0,448,960,92,0xFBAD86);
        P.Rect(0,502,960,38,0xC15672);
        P.Disc(274,454,203,25,0xAB4F64);
        P.Rect(246,246,52,173,Plum);
        P.Rect(250,246,32,173,Mint);
        P.Disc(275,427,141,34,Plum);
        P.Disc(275,420,136,31,Mint);
        const float Wind=Time<5.f ? 0.f : Time<10.f ? .3f : Time<19.f ? 1.f : .08f;
        for(int I=0;I<3;++I)
            P.Rect(220+42.f*I,404,30,18,(I==0 ? Wind<.3f : I==1 ? Wind==.3f : Wind>.3f) ? Coral : Plum);
        const float X=276.f+Wind*4.f*std::sin(42.f*Time),Y=214.f;
        P.Disc(X,Y,153,164,Plum);
        P.Disc(X,Y,146,157,Mint);
        P.Disc(X,Y,133,145,0x245670);
        for(int I=0;I<4;++I)
        {
            const float A=I*1.5707963f+Time*(1.f+Wind*11.f);
            const float U=std::cos(A),V=std::sin(A);
            const float B=X+87*U,C=Y+95*V;
            P.Tri(X,Y,B-38*V,C+38*U,B+38*V,C-38*U,Paper);
            P.Disc(B,C,39,40,Paper);
        }
        for (int I=-4; I<=4; ++I)
        {
            const float H=std::sqrt(145.f*145.f-900.f*I*I);
            P.Line(X+27*I,Y-H,X+27*I,Y+H,4,Plum);
        }
        P.Disc(X,Y,32,34,Plum);
        P.Disc(X,Y,27,29,Gold);
        P.Disc(X-9,Y-5,3,6,Plum);
        P.Disc(X+9,Y-5,3,6,Plum);
        P.Rect(X-5,Y+9,10,4,Plum);
        for(int I=0;I<14;++I)
        {
            const float U=std::fmod(51.f*I+Time*(90+Wind*315.f),550.f);
            const float V=110.f+I*16.f+7*std::sin(Time*4.f+I);
            P.Rect(446+U,V,Wind*(46+18*(I%3)),2.f,0xB5B5EC);
        }
        P.Disc(676,453,152,20,0xB5545C);
        for(int I=0;I<8;++I)
        {
            float F=(Time-10.f-I*.72f)*.4f;
            if (F<0.f || Time>18.f) F=0.f;
            if (F>1.f) continue;
            const float U=553+538*F+I*1.7f;
            const float V=428-I*7.f-F*(291+84*std::sin(Time*4+I))-
                (I==7 && Time>=5.f && Time<10.f ? 4.f+4.f*std::sin(Time*11.f) : 0.f);
            P.Tri(U,V,U+211,V-8-54*F,U+242,V+20,Paper);
            P.Tri(U,V,U+242,V+20,U+29,V+40,0xF5D399);
            P.Line(U,V+1,U+211,V-7-54*F,2,Plum);
        }
        if(Time>=18.f)
        {
            const float H=Time<19.f ? (19.f-Time)*420.f : 0.f;
            P.Disc(678,361-H,82,27,Plum);
            P.Rect(596,292-H,164,65,Plum);
            P.Disc(678,347-H,78,26,Coral);
            P.Rect(600,290-H,156,60,Coral);
            P.Disc(678,290-H,78,25,Gold);
            P.Disc(678,278-H,40,23,Plum);
            P.Disc(678,274-H,31,18,Mint);
            P.Tri(682,315-H,658,338-H,687,338-H,Paper);
            P.Tri(700,335-H,672,362-H,680,335-H,Paper);
        }
        P.Rect(0,512,960,5,Mint);
        for(int I=0;I<8;++I) P.Rect(280+51.f*I,511,28+5*Pulse,8,Gold);
        static const char* const Lines[]={
            "Midnight Market presents the Desk Gale. Three speeds. One small desk.",
            "First, a gentle breeze. Watch those little corners flutter.",
            "Now, for anyone who has ever wanted a clean desk...",
            "There goes the paperwork. And there goes the warranty.",
            "Good news. Our next item lands in just a moment.",
            "The Desk Gale paperweight. Sold separately, of course."
        };
        return Lines[Time<4 ? 0 : Time<8 ? 1 : Time<11 ? 2 : Time<15 ? 3 : Time<19 ? 4 : 5];
    }
}
