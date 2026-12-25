#pragma once

#include <cmath>

namespace Vectra::AfterHours
{
    namespace ReefArt
    {
        inline unsigned Blend(unsigned A,unsigned B,float Ratio)
        {
            const auto Channel=[=](unsigned Shift)
            {
                const float U=float((A>>Shift)&255u),V=float((B>>Shift)&255u);
                return unsigned(U+(V-U)*Ratio+.5f)<<Shift;
            };
            return Channel(16)|Channel(8)|Channel(0);
        }

        // A blade bends progressively from its rooted end. The leading edge
        // and the darker fold behind it share the same centre vein.
        template<class T>
        void Grass(T& P,float X,float Y,float Height,float Lean,float Phase,bool Front)
        {
            float A=X,B=Y;
            for(int I=1;I<=5;++I)
            {
                const float F=float(I)*.2f;
                const float U=X+Lean*F+F*18*std::sin(Phase-4*F),V=Y-F*Height;
                const float Width=3.f+6.f*std::sin(F*3.f);
                P.Tri(A-Width,B,A+Width,B,U+Width,V,Front ? 0x12646c : 0x0a4058);
                P.Tri(A-Width,B,U-Width,V,U+Width,V,Front ? 0x28937f : 0x12516b);
                P.Line(A,B,U,V,2,Front ? 0x6cc596 : 0x197e8c);
                A=U; B=V;
            }
            P.Tri(A-4,B+2,A+4,B+2,A+Lean*.3f,B-19,Front ? 0x54b097 : 0x18627a);
        }

        template<class T>
        void Coral(T& P,float X,float Y,float Scale,float Phase)
        {
            for(int I=-3;I<=3;++I)
            {
                const float S=float(I);
                const float U=X+S*25*Scale,V=Y-(65+13*std::sin(S*4)+25*std::cos(S))*Scale;
                const float W=3*std::sin(Phase+S);
                P.Line(X,Y,U,Y-31*Scale,10*Scale,0xb93b5d);
                P.Line(U,Y-31*Scale,U+W,V,9*Scale,0xed625d);
                P.Line(U-2,Y-31*Scale,U+W-2,V,3*Scale,0xffad73);
                for(int J=-1;J<=1;++J)
                {
                    const float End=U+W+float(J)*10*Scale;
                    const float Tip=V-(13+4*std::cos(S+float(J)))*Scale;
                    P.Line(U+W,V+3,End,Tip,5*Scale,0xff905e);
                    P.Line(End,Tip,End,Tip-6*Scale,5*Scale,0xffc779);
                }
            }
        }

        template<class T>
        void Butterfly(T& P,float X,float Y,float Scale,float Heading,float Phase,bool Gold)
        {
            // Foreshorten the body at each turn. Only the near eye is visible.
            const float S=Scale;
            const float D=S*Heading/std::sqrt(.11f+Heading*Heading);
            const float Tail=D*(71+6*std::sin(Phase));
            constexpr unsigned Ink=0x152844;
            const unsigned Back=Gold ? 0xffa32f : 0x357ded;
            const unsigned Edge=Gold ? 0xe45234 : 0x4045b9;
            const unsigned Side=Gold ? 0xffdb52 : 0x3ad4ed;
            P.Tri(X-D*22,Y,X-Tail,Y-25*S,X-Tail,Y+25*S,Edge);
            P.Tri(X-D*24,Y,X-Tail+D*3,Y-21*S,X-Tail+D*3,Y+21*S,Side);
            P.Tri(X-D*39,Y-16*S,X+D*9,Y-34*S,X-D*43,Y-49*S,Back);
            P.Tri(X-D*39,Y+16*S,X+D*5,Y+26*S,X-D*32,Y+43*S,Edge);
            const float Width=S*(12+34*std::abs(D)/S);
            P.Disc(X,Y,Width,35*S,Back);
            P.Disc(X,Y+5*S,Width*.94f,29*S,Side);
            P.Disc(X+D*4,Y+18*S,Width*.72f,14*S,Gold ? 0xffed9b : 0x98f3ec);
            P.Tri(X-D*28,Y-25*S,X-D*11,Y-33*S,X-D*23,Y+30*S,Ink);
            P.Tri(X-D*3,Y-33*S,X+D*9,Y-32*S,X-D*1,Y+31*S,Ink);
            P.Tri(X+D*17,Y-30*S,X+D*31,Y-24*S,X+D*31,Y+24*S,Ink);
            P.Tri(X+D*17,Y-30*S,X+D*18,Y+27*S,X+D*31,Y+24*S,Ink);
            P.Tri(X+D*12,Y+4*S,X-D*16,Y+(11+6*std::sin(Phase))*S,X-D*10,Y-5*S,Back);
            P.Tri(X+D*32,Y-4*S,X+D*53,Y+6*S,X+D*32,Y+15*S,Side);
            const float Eye=X+D*28;
            P.Disc(Eye,Y-6*S,7*S,7*S,0xfff8d5);
            P.Disc(Eye,Y-6*S,5*S,5*S,Ink);
            P.Disc(Eye+D*2,Y-8*S,1.9f*S,1.9f*S,0xffffff);
            P.Line(X+D*42,Y+8*S,X+D*50,Y+6*S,2*S,Ink);
        }
    }

    // Every frequency is a whole number of cycles per 24-second program.
    // No stream, texture, wall-clock dependency or frame-to-frame state.
    template<class T>
    const char* Reef(T& P,float Time)
    {
        using namespace ReefArt;
        const float T0=std::fmod(Time,24.f);
        const float A=T0*.2617993878f;
        P.Rect(0,0,960,540,0x072440);
        for(int I=0;I<30;++I)
        {
            const float F=float(I)/29.f;
            const unsigned Sea=F<.4f ? Blend(0x37cec8,0x106894,F*2.5f) :
                                       Blend(0x106894,0x081b40,(F-.4f)/.6f);
            const float Y=18*float(I);
            P.Rect(0,Y,960,18,Sea);
            // Sunbeams refract at the surface, growing softer with depth.
            if(I<21)
            {
                for(int J=0;J<6;++J)
                {
                    const float Q=float(J);
                    const float X=178+130*Q+24*std::sin(2*A+Q);
                    const float Slope=.25f+.09f*std::sin(A+Q*3);
                    const float U=X-Y*Slope,V=U-18*Slope;
                    const float Width=19+12*std::cos(Q*7+2*A)+Y*.105f;
                    const unsigned Ray=Blend(Sea,0xb9ffde,(1-F*1.4f)*(.12f+.04f*std::sin(3*A+Q)));
                    P.Tri(U,Y,U+Width,Y,V+Width+1.89f,Y+18,Ray);
                    P.Tri(U,Y,V+Width+1.89f,Y+18,V,Y+18,Ray);
                }
            }
        }
        for(int I=0;I<40;++I)
        {
            const float K=float(I);
            const float U=32+float((I*131)%837)+22*std::sin(K+3*A);
            const float V=6+float((I*29)%49)+4*std::cos(3*K+6*A);
            const float W=22+21*std::sin(4*A+K);
            P.Tri(U,V,U+W,V-2,U+2*W,V+1,0x7decdb);
        }
        for(int I=0;I<48;++I)
        {
            const float U=17+float(I)*19.5f+12*std::sin(float(I)+A);
            const float V=72+float((I*149)%346)+17*std::cos(float(I)+2*A);
            P.Rect(U,V,2,2,I%2 ? 0x6dcaca : 0x4097ab);
        }

        // Distant reef shelves frame the open swimming lane.
        for(int I=0;I<12;++I)
        {
            const float U=40+float(I)*80;
            const float V=370-81*std::cos(float(I)*.55f)+19*std::sin(U);
            P.Tri(U-40,V,U+40,V+36,U+40,492,0x103c5c);
            P.Tri(U-40,V,U-40,492,U+40,492,0x103c5c);
            P.Tri(U-40,V,U+11,V-23,U+40,V+36,0x18516a);
            P.Tri(U-40,V,U+11,V-23,U+6,V-10,0x217185);
            Grass(P,U,V+33,59+19*std::sin(U),7,2*A+U,false);
        }
        // The sweep of the school propagates from its leading fish.
        for(int I=0;I<19;++I)
        {
            const float K=float(I);
            const float F=A*2+K*.052f;
            const float U=480+352*std::sin(F)+22*std::sin(K*31);
            const float V=136+48*std::sin(F*2)+29*std::sin(K*7)+11*std::cos(F);
            const float Heading=std::cos(F);
            const float D=Heading/std::sqrt(.09f+Heading*Heading);
            const float Flick=23+3*std::sin(A*36+K);
            P.Tri(U-D*5,V,U-D*Flick,V-7,U-D*Flick,V+7,0x85dbe1);
            P.Disc(U,V,3+12*std::abs(D),5,0x4cb0c1);
            P.Tri(U-D*11,V,U+D*14,V,U,V+5,0xe4fdf1);
            P.Line(U-9*D,V-1,U+8*D,V-2,2,0x9aeee6);
            P.Rect(U+9*D-1.5f,V-2,3,3,0x083758);
        }
        P.Rect(0,470,960,70,0x071c34);
        for(int I=0;I<8;++I)
        {
            const float U=60+120*float(I);
            const float V=468+24*std::sin(U);
            P.Disc(U,V,60,32,0x0a2a42);
            P.Tri(U-60,V,U+60,V,U,515,0x0a2a42);
        }
        Coral(P,137,450,1.19f,A*3);
        Coral(P,799,471,1.38f,A*3+.66f);
        Coral(P,603,518,.84f,A*3+1.37f);
        // Long fronds move in the same current as the short coral tips.
        for(int I=0;I<8;++I)
        {
            const float K=float(I);
            const float U=I<4 ? 48+K*42 : 915-(K-4)*41;
            Grass(P,U,500,112+65*std::cos(K*1.52f),I<4 ? 17.f : -23.f,3*A+K,true);
        }
        Butterfly(P,476+303*std::sin(A+1.2f),310+59*std::sin(2*A+2.4f),.84f,
                  std::cos(A+1.2f),31*A,false);
        Butterfly(P,480+338*std::sin(A-.44f),254+47*std::sin(2*A-.34f),1.29f,
                  std::cos(A-.44f),29*A,true);
        Butterfly(P,480+320*std::sin(A-.85f),287+55*std::sin(2*A-1.02f),.91f,
                  std::cos(A-.85f),32*A,true);

        // Bubbles rise in separate columns. They taper out at either end.
        for(int I=0;I<16;++I)
        {
            const float K=float(I);
            const float Age=std::fmod(T0*.125f+K*.281f,1.f);
            const float R=(2.9f+1.68f*std::cos(K))*std::sin(Age*3.14159265f);
            if(R<.35f) continue;
            const float U=(I%2 ? 760.f : 225.f)+17*std::sin(8*A+K)+13*std::cos(K*13);
            const float V=441-415*Age;
            P.Disc(U,V,R,R,0x85dddf);
            P.Disc(U+.11f*R,V+.17f*R,R*.7f,R*.7f,0x2c94ae);
        }
        for(int I=0;I<16;++I)
        {
            const float U=30+60*float(I);
            const float V=502+19*std::cos(U);
            P.Tri(U-30,540,U,V,U+30,540,0x061323);
            P.Tri(U-30,540,U,V,U+7,540,0x102d3b);
        }
        if(T0<6.f) return "A silver school turns beneath the sunlit surface.";
        if(T0<12.f) return "A pair of golden butterflyfish cruises above the reef.";
        if(T0<18.f) return "Look for the blue fish weaving past the coral.";
        return "Bubbles climb through the shifting ribbons of light.";
    }
}
