#pragma once
#include <cmath>

namespace Vectra::AfterHours
{
    // Box Office / 24 s. All motion is evaluated from the playhead so the
    // player can seek, pause, or watch a thumbnail without a second world.
    template<class T>
    const char* Comedy(T& P,float Time)
    {
        constexpr unsigned Night=0x172942, Plum=0x432E45, Cream=0xFFF2BD;
        constexpr unsigned White=0xFFF9E7, Ginger=0xEC8532, Toast=0xA34A32;
        constexpr float Tau=6.28318530718f;
        const float At=std::fmod(Time,24.f);
        const auto Ramp=[&](float Start,float Length)
        {
            const float U=(At-Start)/Length;
            return U<=0.f ? 0.f : U>=1.f ? 1.f : U;
        };
        const auto Ease=[&](float Start,float Length)
        {
            const float U=Ramp(Start,Length);
            return U*U*(3.f-2.f*U);
        };
        const auto Arc=[&](float Start,float Length)
        {
            const float U=Ramp(Start,Length);
            return 4.f*U*(1.f-U);
        };
        const float Cycle=At*Tau/24.f;

        // Blue hour above a row of distant apartment buildings.
        P.Rect(0,0,960,540,0x32575A);
        P.Rect(0,0,960,16,0x1E404B);
        for(int I=0;I<16;++I) P.Rect(float(I)*60.f,16,2,335,0x2A4C55);
        P.Rect(48,29,319,249,0x223947);
        P.Rect(55,22,305,243,0xDDA579);
        P.Rect(66,33,283,220,0x544E7F);
        P.Rect(66,104,283,149,0x9F6589);
        P.Rect(66,145,283,108,0xE28887);
        P.Rect(66,172,283,81,0xF9A47D);
        P.Disc(128,83,31,31,0xFFDC83);
        P.Disc(128,83,26,26,Cream);
        for(int I=0;I<17;++I)
        {
            const float X=82.f+float((I*59)%249);
            const float Y=44.f+float((I*17)%87);
            const float Glow=2.f+std::sin(Cycle*5.f+float(I));
            P.Rect(X,Y,Glow,Glow,Cream);
        }
        for(int I=0;I<10;++I)
        {
            const float X=67.f+28.f*float(I), Y=150.f+float((I*37)%54);
            P.Rect(X,Y,28,253.f-Y,I%2 ? 0x443C64 : 0x303756);
            P.Rect(X+5,Y-6,10,7,0x303756);
            for(int J=0;J<4;++J)
                if((J+I)%3) P.Rect(X+6.f+float(J%2)*11.f,Y+8.f+float(J/2)*13.f,5,7,Cream);
        }
        P.Rect(66,231,283,22,Night);
        P.Rect(197,31,11,231,0xC58F67);
        P.Rect(66,119,283,8,0xDDA579);
        P.Rect(38,254,340,10,Cream);
        P.Rect(38,264,340,9,0xB96552);
        // A plant by the glass, a floating shelf and a fast office clock.
        for(int I=-3;I<=3;++I)
        {
            const float X=288.f+float(I)*15.f+3.f*std::sin(Cycle*2.f+float(I));
            const float Y=167.f+float(I*I)*4.f;
            P.Line(288,236,X,Y,4,0x284E48);
            P.Disc(X,Y,11,17,I%2?0x417F68:0x75B17D);
        }
        P.Rect(266,222,44,31,0xE88A64);
        P.Rect(262,218,52,8,0xFFC588);
        P.Rect(680,158,232,13,0x213746);
        P.Rect(676,151,234,10,0xCC8C65);
        constexpr unsigned Books[]={0xEF925E,0xCE5671,0x66AC9B,0xE9CD80};
        for (int I=0;I<8;++I)
        {
            const float X=694.f+float(I)*16.f,H=53.f+float((I*13)%36);
            const unsigned Hue=Books[I%4];
            P.Rect(X,151.f-H,15,H,Hue);
            P.Rect(X+3,160.f-H,9,4,Plum);
            P.Rect(X+3,135,9,3,Plum);
        }
        P.Line(833,90,857,148,17,0xDD734B);
        P.Disc(529,96,59,59,0x253D4B);
        P.Disc(529,91,57,57,0xCD8554);
        P.Disc(529,91,49,49,Cream);
        for(int I=0;I<12;++I)
        {
            const float A=Tau*float(I)/12.f;
            P.Disc(529.f+40.f*std::sin(A),91.f-40.f*std::cos(A),2,2,Plum);
        }
        P.Line(529,91,529.f+34.f*std::sin(Cycle*12),91.f-34.f*std::cos(Cycle*12),3,Toast);
        P.Line(529,91,529.f+25.f*std::sin(Cycle),91.f-25.f*std::cos(Cycle),6,Plum);
        P.Disc(529,91,5,5,Plum);
        P.Rect(0,334,960,15,0xD69B70);
        P.Rect(0,349,960,191,0xAC664C);
        for(int I=0;I<5;++I)
        {
            const float Y=349.f+float(I)*39.f;
            P.Rect(0,Y,960,3,0x864745);
            for (int J=0;J<3;++J)
                P.Rect(51.f+float(I%2)*132.f+float(J)*312.f,Y,4,I==4 ? 35.f:39.f,0x864745);
        }
        P.Disc(486,431,430,86,0x794245);
        P.Disc(486,426,426,84,0xB74B47);
        P.Disc(486,426,399,73,0xF3AC6C);
        P.Disc(486,426,390,69,0xA44446);
        for (int I=0;I<11;++I)
        {
            const float X=211+float(I)*55;
            P.Tri(X-10,461,X,452,X+10,461,0xE18158);
            P.Tri(X-10,461,X,470,X+10,461,0xE18158);
        }

        const float Travel=342.f*Ease(12.f,1.8f)-631.f*Ease(14.1f,2.2f)+289.f*Ease(16.6f,1.6f);
        const float Lean=Arc(12.f,1.8f)-Arc(14.1f,2.2f)+Arc(16.6f,1.6f);
        const float OnBoard=Ease(10.3f,.45f)-Ease(18.4f,.45f);
        const float BoxX=457.f+Travel, Floor=426.f-32.f*OnBoard+3.f*Lean*std::sin(Cycle*72);
        const float Robot=114.f+343.f*(Ease(8.7f,2.f)-Ease(18.5f,2.f))+Travel;
        P.Disc(BoxX,429,129,18,0x75343A);
        P.Disc(Robot,440,96,13,0x642F3C);
        P.Disc(Robot,424,92,18,Night);
        P.Rect(Robot-92,405,184,19,Night);
        P.Disc(Robot,405,92,16,0x76BFC1);
        P.Disc(Robot,402,82,13,0xB5F4E7);
        P.Disc(Robot,400,26,6,0x417888);
        P.Rect(Robot-62,422,124,7,0x375269);
        P.Rect(Robot-11+std::sin(Cycle*15)*41.f,423,22,4,0x95FFBD);
        const float Lip=Floor-105;
        P.Rect(BoxX-102,Lip-23,204,108,0xA06036);
        P.Rect(BoxX-98,Lip-19,196,95,0x60383A);
        P.Tri(BoxX-101,Lip,BoxX-101,Lip-23,BoxX-139,Lip+13,0xD18A40);
        P.Tri(BoxX+101,Lip,BoxX+101,Lip-23,BoxX+139,Lip+13,0xD18A40);

        // The previous and next jumps share the same floor and seat heights.
        const float In=Ease(4.15f,1.05f)-Ease(20.7f,1.05f);
        const float Jump=Arc(4.15f,1.05f)+Arc(20.7f,1.05f);
        const float Crouch=Arc(3.6f,.55f)+Arc(5.2f,.66f)+Arc(20.15f,.55f)+Arc(21.75f,.66f);
        const float CX=751.f+(BoxX-751.f)*In-10.f*Lean;
        const float CY=321.f+(Lip-45.f-321.f)*In-128.f*Jump+32.f*Crouch+2.f*std::sin(Cycle*8);
        const float Look=Ease(2.f,.3f)-Ease(5.2f,.25f)+Lean;
        const float Tail=std::sin(Cycle*5)*14.f;
        if(In<.98f) P.Disc(CX,422,83.f-57.f*Jump,11,0x76343D);
        const float Reach=(1.f-In)*136.f+In*69.f;
        P.Line(CX+43,CY+77,CX+Reach,CY+64,21,Toast);
        P.Line(CX+Reach,CY+64,CX+Reach+Tail,CY+18,21,Ginger);
        P.Disc(CX+Reach+Tail,CY+18,11,12,Cream);
        P.Disc(CX,CY+53,65,53,Ginger);
        P.Disc(CX,CY+60,37,44,Cream);
        const float Foot=CY+93-32*Crouch;
        P.Disc(CX-38,Foot,25,13,Cream); P.Disc(CX+38,Foot,25,13,Cream);
        for (float Direction=-1.f;Direction<=1.f;Direction+=2.f)
        {
            const float Ear=CX+Direction*52.f;
            P.Tri(Ear-Direction*40,CY-32,Ear+Direction*14,CY-73,Ear+Direction*12,CY-4,Ginger);
            P.Tri(Ear-Direction*29,CY-29,Ear+Direction*9,CY-58,Ear+Direction*3,CY-9,0xEB7363);
        }
        P.Disc(CX,CY,72,53,Ginger);
        for(int I=-1;I<=1;++I)
        {
            const float X=CX+float(I)*16.f;
            P.Tri(X-6,CY-49,X+6,CY-49,X,CY-22,Toast);
        }
        const float Blink=Arc(1.f,.24f)+Arc(5.3f,.24f)+Arc(8.f,.24f)+Arc(19.f,.24f)+Arc(23.f,.24f);
        for (float Direction=-1.f;Direction<=1.f;Direction+=2.f)
        {
            const float Eye=CX+Direction*30;
            P.Disc(Eye,CY-3,18,18.f-16.f*Blink,White);
            P.Disc(Eye-6.f*Look,CY-3,10,13.f-12.f*Blink,Night);
            if(Blink<.5f) P.Disc(Eye-6.f*Look+3,CY-8,4,4,White);
            P.Disc(CX+Direction*12,CY+24,20,14,Cream);
            P.Line(CX+Direction*42,CY+18,CX+Direction*83,CY+10,2,Plum);
            P.Line(CX+Direction*42,CY+22,CX+Direction*81,CY+30,2,Plum);
        }
        P.Tri(CX-8,CY+14,CX+8,CY+14,CX,CY+23,Toast);
        P.Rect(BoxX-102,Lip,204,105,0xDF964C);
        P.Rect(BoxX-102,Lip,204,10,0xF9C880);
        P.Rect(BoxX+79,Lip,23,105,0xB6753F);
        P.Rect(BoxX-87,Lip+27,81,54,White);
        for(int I=0;I<12;++I)
            P.Rect(BoxX-79+float(I)*5,Lip+37,float(I%3+1),23,Plum);
        P.Rect(BoxX-79,Lip+68,42,4,Toast);
        for(int I=0;I<2;++I)
        {
            const float X=BoxX+19+float(I)*31.f;
            P.Tri(X-12,Lip+48,X,Lip+30,X+12,Lip+48,Toast);
            P.Rect(X-4,Lip+46,8,29,Toast);
        }
        if(In>.997f && Jump<.08f)
        {
            P.Disc(CX-42,Lip+4,17,12,Cream);
            P.Disc(CX+42,Lip+4,17,12,Cream);
        }

        if (At<3.5f) return "Our new CEO asked for a corner office.";
        if (At<6.4f) return "We found her one with four corners.";
        if (At<9.2f) return "Then she asked for a company car.";
        if (At<12.f) return "We had to borrow one from Facilities.";
        if (At<15.4f) return "Her first trip was to the kitchen.";
        if (At<18.6f) return "Her second trip was also to the kitchen.";
        if (At<21.8f) return "The board voted to cut travel expenses.";
        return "She fired the board.";
    }
}
