#pragma once

#include <cmath>
#include <cstdio>
#include <initializer_list>

namespace Vectra::AfterHours
{
    // A no-clock balancing puzzle. Two sloping cards form one support.
    // Each completed row carries the flat cards for the next storey.
    struct FHouse
    {
        static constexpr int Sections=9;
        struct FSite { float X,Y; bool Bridge; };
        static constexpr FSite Sites[Sections]={
            {190,452,false},{322,452,false},{454,452,false},
            {256,332,true},{388,332,true},
            {256,327,false},{388,327,false},
            {322,207,true},{322,202,false}
        };
        int Score=0, Placed=0;
        bool Over=false, Slipped=false;
        float Shift=-26, Lean=14, Drop=0;
        bool Stable() const
        {
            return std::abs(Shift)<=6.f && std::abs(Lean)<=5.f;
        }
        void Tick(float Seconds,int Held,int Pressed)
        {
            if(Over) return;
            if(Drop>0)
            {
                Drop-=Seconds;
                if(Drop>0) return;
                Drop=0;
                if(!Stable()) { Slipped=true; return; }
                Score+=100-int(std::abs(Shift)*4+std::abs(Lean)*5+.5f);
                ++Placed;
                if(Placed==Sections) { Over=true; return; }
                static constexpr int StartX[]={-26,33,-35,29,-30,39,-25,26,37};
                static constexpr int StartTilt[]={14,-16,-13,17,15,-19,12,-15,18};
                Shift=float(StartX[Placed]);
                Lean=float(StartTilt[Placed]);
                return;
            }
            if(Slipped)
            {
                if(Pressed&16) Slipped=false;
                return;
            }
            // Up moves the apex left, or raises the right end of a bridge.
            // A single tap changes either adjustment by one division at 60 Hz.
            const int Keys=Held|Pressed;
            Shift+=60*Seconds*float(((Keys&2)!=0)-((Keys&1)!=0));
            Lean+=60*Seconds*float(((Keys&8)!=0)-((Keys&4)!=0));
            if(Shift>48) Shift=48;
            if(Shift< -48) Shift=-48;
            if(Lean>24) Lean=24;
            if(Lean< -24) Lean=-24;
            if(Pressed&16) Drop=.32f;
        }

    private:
        static constexpr unsigned Cream=0xffefcd, Honey=0xffcb73;
        static constexpr unsigned Ink=0x192433, Mint=0x87ebc3;

        template<class T>
        static void Room(T& P)
        {
            // Late evening, a brass desk lamp and an apartment skyline.
            P.Rect(0,0,960,540,0x392c40);
            P.Rect(115,0,484,368,0x231f30);
            P.Rect(128,0,458,354,0x21344f);
            P.Rect(128,103,458,251,0x28405d);
            P.Rect(128,186,458,168,0x37516a);
            P.Disc(479,88,43,43,0x475b74);
            P.Disc(479,88,36,36,0xf7d99d);
            P.Disc(465,77,30,30,0x21344f);
            for(int I=0;I<29;++I)
            {
                const float X=145+float((I*183)%428),Y=17+float((I*107)%173);
                if(X<428 || X>530 || Y>144) P.Disc(X,Y,1.5f,1.5f,0xc3d9d8);
            }
            for(int I=0;I<11;++I)
            {
                const float X=128+float(I)*41,Y=206+float((I*71)%89);
                P.Rect(X,Y,41,354-Y,I%2?0x1b293e:0x203249);
                P.Rect(X+7,Y-9,17,9,0x1b293e);
                for(int J=0;J<4;++J)
                    if((I+J)%3) P.Rect(X+7+16*float(J%2),Y+9+14*float(J/2),7,8,
                        (I+J)%5?0x48637b:0xd7a86b);
            }
            P.Rect(350,0,12,354,0x1a2538);
            P.Rect(128,171,458,9,0x1a2538);
            P.Rect(100,350,510,12,0x976050);
            P.Rect(100,362,510,9,0x251e2a);
            // Walnut surface and stitched leather blotter.
            P.Rect(0,374,960,166,0x844935);
            for(int I=0;I<13;++I)
            {
                const float Y=378+float(I)*12;
                P.Rect(0,Y,960,3,I%2?0xa35e3f:0x703a31);
                P.Rect(float((I*87)%510),Y+6,84,2,0x643332);
            }
            P.Rect(96,387,531,134,0x412632);
            P.Rect(96,383,531,133,0x184042);
            P.Rect(102,389,519,121,0x28605b);
            for(int I=0;I<43;++I)
            {
                const float X=108+12*float(I);
                P.Rect(X,394,6,1.5f,0x88b296);
                P.Rect(X,504,6,1.5f,0x88b296);
            }
            P.Disc(68,428,59,13,0x522e2d);
            P.Disc(68,419,54,13,0x281e29);
            P.Disc(68,414,49,11,0xcd874a);
            P.Disc(68,411,42,9,0x6d4034);
            P.Line(71,410,28,246,15,0x271e2b);
            P.Line(28,246,90,111,15,0x271e2b);
            P.Line(68,410,25,246,5,0xffb95c);
            P.Line(25,246,87,111,5,0xffb95c);
            P.Disc(28,246,17,17,0x985036);
            P.Disc(28,246,10,10,Honey);
            P.Disc(90,111,17,17,Honey);
            P.Tri(67,130,155,95,169,165,0x44665d);
            P.Tri(67,130,169,165,84,198,0x2b4848);
            P.Disc(131,174,20,20,0xfff4b2);
            P.Line(81,199,171,164,7,Honey);
            // Fanned deck at the right edge of the desk.
            for(int I=0;I<6;++I)
            {
                const float X=555+float(I%2)*3,Y=448-float(I)*5;
                P.Rect(X,Y,86,36,0xae774f);
                P.Rect(X,Y,86,34,Cream);
            }
            P.Rect(562,427,78,26,0xb3454c);
            P.Tri(580,440,619,440,600,430,Honey);
            P.Tri(580,440,619,440,600,450,Honey);
        }

        template<class T>
        static void Sheet(T& P,float AX,float AY,float BX,float BY,int Style,bool Loose)
        {
            // Use a common receding edge on every plane, including the line
            // art, so suit marks follow the actual tilt of the card.
            const auto X=[&](float U,float V){return AX+(BX-AX)*U+56*V;};
            const auto Y=[&](float U,float V){return AY+(BY-AY)*U-24*V;};
            const auto Panel=[&](float U,float V,unsigned Color)
            {
                P.Tri(X(U,V),Y(U,V),X(1-U,V),Y(1-U,V),X(U,1-V),Y(U,1-V),Color);
                P.Tri(X(1-U,1-V),Y(1-U,1-V),X(1-U,V),Y(1-U,V),X(U,1-V),Y(U,1-V),Color);
            };
            const auto Diamond=[&](float U,float V,float W,float H,unsigned Color)
            {
                P.Tri(X(U-W,V),Y(U-W,V),X(U,V-H),Y(U,V-H),X(U,V+H),Y(U,V+H),Color);
                P.Tri(X(U+W,V),Y(U+W,V),X(U,V-H),Y(U,V-H),X(U,V+H),Y(U,V+H),Color);
            };
            const unsigned Pattern=Style==1?0xb7424a:0x315785;
            P.Line(AX,AY+2,BX,BY+2,5,0x69483b);
            P.Line(BX,BY+2,BX+56,BY-22,5,0x69483b);
            Panel(0,0,Cream);
            Panel(.035f,.065f,Pattern);
            Panel(.049f,.09f,Honey);
            Panel(.062f,.115f,Pattern);
            Diamond(.5f,.5f,.35f,.35f,Cream);
            Diamond(.5f,.5f,.29f,.29f,Pattern);
            Diamond(.5f,.5f,.18f,.18f,Honey);
            Diamond(.5f,.5f,.09f,.09f,Pattern);
            for(float U : {.15f,.85f})
                for(float V : {.22f,.78f}) Diamond(U,V,.05f,.05f,Cream);
            P.Line(AX,AY,BX,BY,Loose?4.f:2.f,Loose?Mint:Cream);
        }

        template<class T>
        static void Piece(T& P,int Index,float Dx,float Tilt,float Lift,bool Loose)
        {
            const FSite Site=Sites[Index];
            const float X=Site.X+Dx,Y=Site.Y-Lift;
            if(Site.Bridge)
                Sheet(P,X-71,Y-Tilt,X+71,Y+Tilt,2,Loose);
            else
            {
                Sheet(P,X+Tilt,Y-120,X+49,Y,2,Loose);
                Sheet(P,X-49,Y,X+Tilt,Y-120,1,Loose);
            }
        }

        template<class T>
        static void Gauge(T& P,float Y,float Value,float Limit,float Scale,
            const char* Title,const char* Less,const char* More)
        {
            const bool Good=std::abs(Value)<=Limit;
            P.Label(697,Y,17,Title,Cream);
            P.Label(836,Y,17,Good?"SET":Value>0?Less:More,Good?Mint:Honey);
            P.Rect(699,Y+40,224,4,0x566075);
            P.Rect(811-Limit*Scale,Y+34,2*Limit*Scale,16,0x398976);
            P.Line(811,Y+31,811,Y+53,2,Mint);
            const float Pin=811+Value*Scale;
            P.Tri(Pin-7,Y+26,Pin+7,Y+26,Pin,Y+36,Good?Mint:Honey);
            P.Rect(Pin-2,Y+35,4,17,Good?Mint:Honey);
        }

    public:
        template<class T> void Draw(T& P) const
        {
            Room(P);
            for(int I=0;I<3;++I)
                P.Disc(Sites[I].X+28,443,88,19,0x1f494a);
            for(int I=0;I<Placed;++I) Piece(P,I,0,0,0,false);
            const bool Ready=Stable();
            if(!Over)
            {
                const FSite Site=Sites[Placed];
                const float Rim=Site.Bridge?71.f:49.f;
                const float X=Site.X,Y=Site.Y;
                for(float Side : {-1.f,1.f})
                {
                    const float A=X+Side*Rim;
                    P.Line(A-11,Y,A+11,Y,4,Mint);
                    P.Line(A,Y+6,A,Y-6,3,Mint);
                    if(!Site.Bridge)
                        for(int J=0;J<10;++J)
                        {
                            const float U=.1f*float(J);
                            P.Line(A+(X-A)*U,Y-120*U,A+(X-A)*(U+.05f),Y-120*(U+.05f),2,0xa2d1bb);
                        }
                }
                const float Phase=Drop>0 ? 1-Drop/.32f : 0;
                float Lift=15*(1-Phase*Phase);
                float Offset=Shift, Tilt=Lean;
                if(Ready)
                {
                    Offset*=1-Phase;
                    Tilt*=1-Phase;
                }
                else if(Slipped || Phase>.65f)
                {
                    const float Move=Slipped?1.f:(Phase-.65f)/.35f;
                    const float Side=(Shift<0)?-1.f:1.f;
                    Offset+=Side*Move*14;
                    Tilt+=Side*Move*11;
                    Lift=9+Move*11;
                }
                Piece(P,Placed,Offset,Tilt,Lift,true);
            }
            P.Rect(660,0,300,540,Ink);
            P.Rect(660,0,3,540,Honey);
            P.Rect(688,38,245,3,0x48516a);
            P.Label(696,57,18,"ON THE DESK",Honey);
            char Text[48]{};
            std::snprintf(Text,sizeof Text,"%d / 9 placed",Placed);
            P.Label(696,90,27,Text,Cream);
            for(int I=0;I<Sections;++I)
            {
                const float X=696+26.f*float(I);
                P.Rect(X,140,20,9,I<Placed?Mint:I==Placed?Honey:0x465367);
            }
            if(Over)
            {
                P.Label(696,202,25,"House complete",Mint);
                P.Label(696,260,19,"Three storeys",Cream);
                P.Label(696,292,19,"Fifteen cards",Cream);
                std::snprintf(Text,sizeof Text,"%d / 900",Score);
                P.Label(696,365,32,Text,Honey);
                return;
            }
            P.Label(696,182,25,Sites[Placed].Bridge?"Flat bridge":"Leaning pair",Cream);
            Gauge(P,247,Shift,6,2,"POSITION","LEFT","RIGHT");
            Gauge(P,326,Lean,5,4,"BALANCE","UP","DOWN");
            P.Rect(688,410,245,3,0x48516a);
            P.Label(696,431,20,Slipped?"Cards slipped":Drop>0?"Lowering":Ready?"Balanced":"Align both marks",
                Ready?Mint:Honey);
            if(Drop<=0) P.Label(696,469,19,Slipped?"SPACE    Retry":"SPACE    Place",Cream);
        }
    };
}
