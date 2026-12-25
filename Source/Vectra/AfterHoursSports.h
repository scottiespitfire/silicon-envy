#pragma once

#include <cmath>
#include <initializer_list>

namespace Vectra::AfterHours
{
    namespace CountyLine
    {
        constexpr unsigned Ink=0x142136, White=0xffedcb, Gold=0xffc75b;
        constexpr unsigned Red=0xe03932, Blue=0x059eb8;
        constexpr float Clamp(float V,float A,float B) { return V<A ? A : V>B ? B : V; }

        template<class T>
        void Strip(T& P,float X,float Y,float W,float H,unsigned C)
        {
            const float L=Clamp(X,0,960), R=Clamp(X+W,0,960);
            if(R>L) P.Rect(L,Y,R-L,H,C);
        }

        template<class T>
        void Stripe(T& P,float X,float Y,float S,bool Seven)
        {
            // The number on the door is also painted on the roof for the line camera.
            if(Seven)
            {
                P.Rect(X-12*S,Y-14*S,24*S,7*S,Ink);
                P.Line(X+9*S,Y-10*S,X-6*S,Y+14*S,7*S,Ink);
            }
            else
                for(float Side:{-1.f,1.f})
                    P.Rect(X+(Side*7-4)*S,Y-14*S,8*S,28*S,Ink);
        }

        template<class T>
        void Coast(T& P,float Travel)
        {
            P.Rect(0,0,960,540,0x4f566a);
            P.Rect(0,0,960,225,0x95bbca);
            P.Rect(0,72,960,154,0xf1ad8e);
            P.Rect(0,118,960,114,0xffcb8d);
            P.Disc(740,128,69,69,0xffedab);
            for(int I=0;I<9;++I)
            {
                const float U=138*float(I)-std::fmod(Travel*.035f,138.f);
                Strip(P,U,42+float(I%3)*28,84,7,0xffdeaa);
                Strip(P,U+24,39+float(I%3)*28,33,4,0xffdeaa);
                if(U>70 && U<890)
                {
                    P.Tri(U-69,210,U,132+float(I%2)*26,U+69,210,0x826782);
                    P.Tri(U-69,210,U,132+float(I%2)*26,U-16,210,0x655b7a);
                }
            }
            P.Rect(0,184,960,57,0x376175);
            P.Rect(0,207,960,36,0x559597);
            for(int I=0;I<19;++I)
                Strip(P,53*float(I)-std::fmod(Travel*.18f,53.f),213+float(I%3)*11,32,3,0xffdda0);
            // Distant steel truss bridge and its two towers.
            const float Bridge=596-std::fmod(Travel*.085f,322.f);
            for(float Side:{-1.f,1.f})
            {
                const float U=Bridge+Side*137;
                P.Rect(U-8,106,16,103,0x424969);
                P.Rect(U+5,106,4,103,0xffbc78);
                for(int I=-3;I<=3;++I)
                    P.Line(U,111,U+float(I)*39,175,3,0x444869);
            }
            P.Rect(0,172,960,9,0x313c58);
            P.Rect(0,172,960,2,0xffdfa7);
            P.Rect(0,239,960,61,0x788850);
            P.Rect(0,244,960,48,0x303748);
            for(int I=0;I<16;++I)
            {
                const float U=66*float(I)-std::fmod(Travel*.86f,66.f);
                Strip(P,U,225,6,67,Ink);
                Strip(P,U+1,250,62,30,I%2 ? 0xb54839 : 0xffd595);
            }
            P.Rect(0,226,960,4,Ink);
            P.Rect(0,286,960,10,0xe39f59);
            P.Rect(0,298,960,5,White);
            P.Rect(0,393,960,106,0x424b60);
            P.Rect(0,498,960,8,White);
            P.Rect(0,506,960,34,0x9b844c);
            for(int I=0;I<10;++I)
            {
                const float U=117*float(I)-std::fmod(Travel*1.24f,117.f);
                Strip(P,U,394,56,5,0xdba684);
                Strip(P,U+12,507,108,16,0xaa443f);
                Strip(P,U+28,525,94,7,0xfaac62);
            }
        }

        template<class T>
        void Coupe(T& P,float X,float Y,float S,float Rotation,bool Seven)
        {
            const unsigned Body=Seven ? Blue : Red;
            const unsigned Glow=Seven ? 0x78eada : 0xff9759;
            const unsigned Base=Seven ? 0x07536c : 0xa92b43;
            const auto Box=[&](float A,float B,float W,float H,unsigned C) {
                P.Rect(X+A*S,Y+B*S,W*S,H*S,C);
            };
            const auto Shape=[&](float A,float B,float U,float V,float I,float J,unsigned C) {
                P.Tri(X+A*S,Y+B*S,X+U*S,Y+V*S,X+I*S,Y+J*S,C);
            };
            P.Disc(X,Y-2*S,177*S,11*S,0x222c43);
            // Rear wing, swept roof and front splitter.
            Box(-139,-100,8,48,Ink);
            Box(-163,-103,55,10,Ink);
            Box(-163,-103,55,3,Glow);
            Box(-152,-65,277,50,Base);
            Shape(-150,-64,-70,-106,49,-106,Body);
            Shape(-150,-64,47,-107,113,-65,Body);
            Box(-80,-108,129,5,Glow);
            Shape(-112,-68,-65,-100,1,-100,Ink);
            Shape(-113,-68,-2,-100,-7,-68,Ink);
            Shape(8,-100,46,-100,93,-68,Ink);
            Shape(8,-100,93,-68,4,-68,Ink);
            Shape(46,-97,85,-70,64,-70,0x6384a6);
            Shape(-63,-98,-28,-98,-85,-78,0x5983a2);
            P.Disc(X+23*S,Y-81*S,12*S,12*S,Gold);
            Box(20,-86,17,6,0x31354e);
            Box(-152,-66,259,43,Body);
            Shape(104,-66,154,-52,103,-23,Body);
            Box(112,-52,42,35,Body);
            Box(-152,-66,252,5,Glow);
            Box(-150,-51,16,10,White);
            Box(126,-49,27,8,0xfff7cc);
            Box(-152,-25,307,11,Base);
            Box(-146,-16,306,6,Ink);
            Box(-75,-24,143,4,Glow);
            Shape(-79,-26,-43,-60,46,-60,White);
            Shape(-79,-26,46,-60,17,-26,White);
            Shape(-77,-31,-79,-45,-55,-49,Gold);
            Box(-38,-64,45,42,White);
            Stripe(P,X-16*S,Y-43*S,S,Seven);
            Box(43,-72,21,9,Glow);
            Box(47,-64,5,7,Ink);
            for(float Side:{-1.f,1.f})
            {
                const float U=X+Side*102*S,V=Y-27*S;
                P.Disc(U,V,32*S,30*S,Base);
                P.Disc(U,V,28*S,28*S,Ink);
                P.Disc(U,V,21*S,21*S,0x9da6ae);
                P.Disc(U,V,18*S,18*S,0x344055);
                for(int I=0;I<5;++I)
                {
                    const float A=Rotation+float(I)*1.256637f;
                    P.Line(U,V,U+17*S*std::cos(A),V+17*S*std::sin(A),4*S,White);
                }
                P.Disc(U,V,6*S,6*S,Gold);
            }
        }

        template<class T>
        void FromAbove(T& P,float X,float Y,bool Seven)
        {
            // Both front splitters are exactly 150 pixels ahead of the axle reference.
            const unsigned Body=Seven ? Blue : Red;
            const unsigned Edge=Seven ? 0x73edda : 0xff9465;
            const auto Box=[&](float A,float B,float W,float H,unsigned C) {
                P.Rect(X+A,Y+B,W,H,C);
            };
            Box(-148,-53,291,122,0x222c44);
            Box(-140,-59,278,118,Body);
            Box(132,-48,16,96,Body);
            Box(141,-43,9,86,Ink);
            Box(-154,-64,14,128,Ink);
            Box(-155,-59,4,118,Edge);
            for(float Side:{-1.f,1.f})
            {
                Box(-138,Side*52-4,267,8,Edge);
                Box(-125,Side*59-4,44,8,Ink);
                Box(85,Side*59-4,44,8,Ink);
                Box(126,Side*37-9,14,18,White);
                Box(-140,Side*39-8,9,16,0xffce61);
                Box(24,Side*60-8,13,16,Ink);
                Box(-130,Side*12-4,267,8,White);
                Box(97,Side*29-6,12,12,Ink);
            }
            Box(-96,-45,174,90,Ink);
            Box(-62,-40,94,80,Body);
            Box(-48,-29,68,58,White);
            Stripe(P,X-14,Y,1.53f,Seven);
            Box(-91,-36,21,72,0x365570);
            Box(40,-38,31,76,0x395a76);
            P.Tri(X+40,Y-38,X+71,Y-38,X+40,Y+36,0x587d94);
            Box(112,-16,12,32,Ink);
        }

        template<class T>
        void LineCamera(T& P,float RaceTime,bool Freeze)
        {
            P.Rect(0,0,960,540,0x253752);
            for(int I=0;I<47;++I)
            {
                const float U=16+20*float(I);
                for(int Row=0;Row<3;++Row)
                {
                    const float V=16+18*float(Row);
                    const int N=I*7+Row*11;
                    P.Rect(U-8,V-6,16,12,N%3==0 ? Gold : N%4==0 ? Blue : N%5==0 ? Red : 0x586279);
                    P.Rect(U-5,V-8,10,8,Ink);
                }
            }
            P.Rect(0,68,960,402,0x495369);
            P.Rect(0,80,960,8,White);
            P.Rect(0,452,960,8,White);
            P.Rect(0,266,960,5,0x555f72);
            for(int I=0;I<16;++I)
            {
                const float U=60*float(I);
                P.Rect(U,66,60,12,I%2 ? White : Red);
                P.Rect(U,462,60,12,I%2 ? White : Red);
                P.Rect(U+6,483,51,41,0x394a61);
                P.Rect(U+7,483,3,40,0x697688);
            }
            // Track the leaders up to the finish, then hold the line camera still.
            const float Pan=Clamp(-RaceTime-1.1f,0,10);
            const float Line=658+Pan*251;
            const float X=Line-150+251*RaceTime;
            const float Gap=14+23*RaceTime;
            const float RedX=X-Gap;
            for(int I=-5;I<11;++I)
                Strip(P,Line+float(I)*157,267,55,4,0xc4b7ac);
            if(Line<960)
            {
                for(int I=0;I<18;++I)
                    for(int J=0;J<2;++J)
                        Strip(P,Line+float(J)*20,90+float(I)*20,20,20,((I+J)%2) ? White : Ink);
            }
            FromAbove(P,X,175,true);
            FromAbove(P,RedX,363,false);
            if(Freeze)
            {
                P.Rect(656,82,4,381,Gold);
                P.Line(644,317,644,417,4,White);
                P.Tri(644,304,635,285,653,285,White);
                P.Tri(658,113,648,93,668,93,Gold);
                P.Rect(644,277,14,4,Gold);
            }
        }
    }

    // County Line Finish, 24 s. The live and replay cuts share one race clock.
    // At race time zero the nose of No. 7 reaches the stripe, 14 pixels ahead.
    template<class T>
    const char* Sports(T& P,float Time)
    {
        using namespace CountyLine;
        const float Tm=std::fmod(Time,24.f);
        if(Tm>=6 && Tm<12)
        {
            LineCamera(P,Tm-11,false);
            if(Tm<8) return "Eleven leads off the bridge. Seven swings to the outside.";
            if(Tm<10.5f) return "Seven is closing fast. Watch the top lane!";
            return "Side by side at the stripe! We'll need the overhead camera.";
        }
        if(Tm>=17 && Tm<21)
        {
            LineCamera(P,Clamp((Tm-19)*.38f,-1,0),Tm>=19);
            return Tm<19 ? "Roll it back. Watch the front splitter on the blue car." :
                           "There! Seven takes the county sprint by half a wheel.";
        }
        const bool Replay=Tm>=12 && Tm<17;
        const float RaceTime=Replay ? (Tm-17)*.30f : Tm-11;
        const float Travel=Tm*210.f+(Replay ? -160.f*(Tm-12) : 0);
        Coast(P,Travel);
        if(Tm<17)
        {
            const float X=Replay ? 466.f+11*RaceTime : 390+Tm*8;
            const float Size=Replay ? 1.76f : 1.08f;
            Coupe(P,X,363,Size,Travel*.036f,true);
            Coupe(P,X-14-23*RaceTime,476,Size*1.11f,Travel*.036f,false);
            if(Replay) return "Slow motion. Eleven still has the lead here.";
            return Tm<3 ? "Final lap at County Line. Car eleven has held off every attack." :
                          "But look at that blue coupe slip into the tow.";
        }
        // Winner's lap. Paper streamers fall independently of the camera pan.
        Coupe(P,382+(Tm-21)*57,454,1.93f,Travel*.031f,true);
        for(int I=0;I<61;++I)
        {
            const float A=float(I);
            const float X=7+std::fmod(A*317+2200-103*(Tm-21),939.f);
            const float Y=7+std::fmod(A*139+(Tm-21)*(84+float(I%5)*12),514.f);
            P.Line(X,Y,X+6+5*std::sin(Tm*8+A),Y+7,4,I%3 ? Gold : White);
        }
        return "Number seven wins it on the last stretch. What a drive!";
    }
}
