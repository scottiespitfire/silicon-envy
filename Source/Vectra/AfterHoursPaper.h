#pragma once

#include <cmath>
#include <cstdio>
#include <initializer_list>

namespace Vectra::AfterHours
{
    namespace PaperRoom
    {
        constexpr unsigned Ink=0x202a39, Paper=0xfff6df, Brass=0xf2b35e, Teal=0x51cbbf;
        constexpr float Turn=6.28318530718f;
        constexpr float Limit(float V,float A,float B) { return V<A ? A : V>B ? B : V; }
        inline float Power(float Hold) { return 1.f-std::abs(1.f-std::fmod(Hold,2.f)); }

        template<class T>
        void Number(T& P,float X,float Y,const char* Prefix,int V,const char* Unit,unsigned Color=Paper)
        {
            char Words[48];
            std::snprintf(Words,sizeof Words,"%s%d%s",Prefix,V,Unit);
            P.Label(X,Y,21,Words,Color);
        }

        template<class T>
        void Meter(T& P,float Strength,float ZoneA,float ZoneB)
        {
            P.Rect(0,487,960,53,Ink);
            P.Label(24,501,20,"POWER",Paper);
            P.Rect(110,506,256,13,0x4c5965);
            P.Rect(110+256*ZoneA,504,256*(ZoneB-ZoneA),17,Teal);
            P.Rect(107+256*Strength,499,6,27,Paper);
        }

        template<class T>
        void Fan(T& P,float X,float Y,float S,float Phase)
        {
            P.Rect(X-7*S,Y+21*S,14*S,48*S,Ink);
            P.Rect(X-29*S,Y+62*S,58*S,9*S,0x38545b);
            P.Rect(X-32*S,Y+66*S,64*S,5*S,Ink);
            P.Disc(X,Y,44*S,44*S,Ink);
            P.Disc(X,Y,41*S,41*S,0x547378);
            P.Disc(X,Y,38*S,38*S,0x203d4b);
            for(int I=0;I<5;++I)
            {
                const float A=Phase+Turn*float(I)/5;
                const float U=std::cos(A)*S,V=std::sin(A)*S;
                P.Tri(X,Y,X+U*33-V*8,Y+V*33+U*8,X+U*17+V*15,Y+V*17-U*15,0x84d7c8);
                P.Tri(X+U*33-V*8,Y+V*33+U*8,X+U*34+V*10,Y+V*34-U*10,
                      X+U*17+V*15,Y+V*17-U*15,0x4bafa8);
            }
            for(int I=0;I<16;++I)
            {
                const float A=Turn*float(I)/16;
                P.Line(X,Y,X+40*S*std::cos(A),Y+40*S*std::sin(A),1.5f*S,Ink);
            }
            P.Disc(X,Y,10*S,10*S,Ink);
            P.Disc(X,Y,6*S,6*S,Brass);
        }

        template<class T>
        void Window(T& P,float X,float Y,float W,float H)
        {
            // Late sun in the west, dark eaves and a pair of chimney pots.
            P.Rect(X-10,Y-10,W+20,H+20,0x534243);
            P.Rect(X-7,Y-7,W+14,H+14,0xf0ba80);
            P.Rect(X,Y,W,H,0x82b5ba);
            P.Rect(X,Y+H*.31f,W,H*.69f,0xeeaa83);
            P.Rect(X,Y+H*.49f,W,H*.51f,0xf8c982);
            P.Disc(X+.74f*W,Y+.36f*H,H*.158f,H*.158f,0xffefb9);
            for(int I=0;I<7;++I)
            {
                const float A=X+W*.143f*float(I);
                P.Tri(A,Y+H*.78f,A+.094f*W,Y+H*(I%2 ? .54f : .63f),
                      A+.143f*W,Y+H*.78f,0x797589);
            }
            P.Rect(X,Y+H*.72f,W,H*.28f,0x607478);
            for(int I=0;I<2;++I)
            {
                const float A=X+(.08f+float(I)*.53f)*W;
                P.Rect(A,Y+H*.79f,.29f*W,.21f*H,0x9a665e);
                P.Rect(A+.18f*W,Y+H*.61f,.05f*W,.18f*H,0x503f4a);
                P.Tri(A-.04f*W,Y+H*.8f,A+.12f*W,Y+H*.61f,A+.33f*W,Y+H*.8f,0x463c49);
                P.Rect(A+.09f*W,Y+.85f*H,.06f*W,.08f*H,0xfcc76d);
            }
            P.Rect(X+.48f*W,Y,10,H,0xffdca6);
            P.Rect(X,Y+.49f*H,W,8,0xffdca6);
            P.Rect(X-18,Y+H,W+36,13,0x966044);
            P.Rect(X-18,Y+H,W+36,4,0xffd8a2);
        }
    }

    // Fan Flight. Each fold trades launch speed for lift and pitch authority.
    // World units are screen pixels, positive y downward. The fan's plume
    // leans to the right and fades above the top of the window.
    struct FPlane
    {
        static constexpr int Flights=5;
        struct FMotion { float X=91,Y=293,U=0,V=0; };
        FMotion A;
        int Score=0, Round=0, Fold=1, Landings=0, Rings=0;
        bool Over=false, Drawing=false, Air=false, Gust=false;
        float Hold=0, Angle=.33f, Clock=0, Elapsed=0, Rest=0;
        const char* Result="";
        static constexpr float GateX[3]={223,473,695};
        float GateY(int I) const
        {
            constexpr float Courses[Flights][3]={{226,187,251},{209,166,219},{253,213,270},
                                                 {186,215,184},{237,156,247}};
            return Courses[Round][I];
        }
        float Books() const { return 318.f-13.f*float(Round%3); }
        float Lamp() const { return 107.f+13.f*float((Round*3)%4); }
        float Carton() const { return 383.f-21.f*float(Round%2); }
        float GoalX() const { return 830.f+float((Round*3)%5)*9.f; }

        FMotion Launch(float Force) const
        {
            const float Speed=(168+133*Force)*(Fold==0 ? 1.14f : Fold==1 ? 1.f : .88f);
            return {91,293,Speed*std::cos(Angle),-Speed*std::sin(Angle)};
        }

        float Advance(FMotion& B,float Dt,float Pitch) const
        {
            const float Height=333-B.Y;
            const float Center=321+Height*.46f;
            const float Width=49+Height*.23f;
            float Lift=0;
            if(Height>16 && Height<221)
                Lift=PaperRoom::Limit(1-std::abs(B.X-Center)/Width,0,1)*
                     PaperRoom::Limit((221-Height)/105,0,1);
            const float Wing=Fold==0 ? .00128f : Fold==1 ? .00214f : .00303f;
            const float Control=Fold==0 ? 124.f : Fold==1 ? 172.f : 204.f;
            B.V+=Dt*(182-Wing*B.U*B.U-.34f*B.V-172*Lift+Pitch*Control);
            B.U+=Dt*(-.073f*B.U+.086f*B.V+84*Lift);
            B.U=PaperRoom::Limit(B.U,97,333);
            B.X+=B.U*Dt;
            B.Y+=B.V*Dt;
            return Lift;
        }

        void End(const char* Reason)
        {
            Result=Reason;
            Air=false;
            Rest=1.12f;
        }

        void Tick(float Seconds,int Held,int Pressed)
        {
            if(Over || !(Seconds>0.f)) return;
            const float Dt=PaperRoom::Limit(Seconds,0,.05f);
            Clock+=Dt;
            if(Rest>0)
            {
                Rest-=Dt;
                if(Rest<=0)
                {
                    Rest=0;
                    if(Round==Flights-1) { Over=true; return; }
                    ++Round;
                    A={};
                    Elapsed=0;
                    Gust=false;
                    Rings=0;
                    Result="";
                }
                return;
            }
            const int Keys=Held|Pressed;
            const float Pitch=float((Keys&8)!=0)-float((Keys&4)!=0);
            if(!Air)
            {
                if(Pressed&1) Fold=(Fold+2)%3;
                if(Pressed&2) Fold=(Fold+1)%3;
                Angle=PaperRoom::Limit(Angle-Pitch*.91f*Dt,-.22f,.87f);
                if(Keys&16) { Hold=std::fmod(Hold+Dt*.91f,2.f); Drawing=true; }
                else if(Drawing)
                {
                    A=Launch(PaperRoom::Power(Hold));
                    Air=true;
                    Hold=0;
                    Drawing=false;
                }
                return;
            }
            const int Steps=int(std::ceil(Dt*120.f));
            for(int N=0;N<Steps && Air;++N)
            {
                const auto Prev=A;
                const float Lift=Advance(A,Dt/float(Steps),Pitch);
                Elapsed+=Dt/float(Steps);
                if(!Gust && Lift>.15f) { Gust=true; Score+=80; }
                for(int I=0;I<3;++I)
                    if(Prev.X<GateX[I] && A.X>=GateX[I] && std::abs(A.Y-GateY(I))<44)
                    {
                        Rings|=1<<I;
                        Score+=120;
                    }
                const float Dx=A.X-321,Dy=A.Y-333;
                if(A.Y<76) End("Ceiling");
                else if(Dx*Dx+Dy*Dy<48*48) End("Fan guard");
                else if(A.X>242 && A.X<450 && A.Y>400) End("Desk");
                else if(A.X>521 && A.X<642 && A.Y>Books()-5) End("Books");
                else if(A.X>517 && A.X<625 && A.Y<Lamp()+3) End("Lamp");
                else if(A.Y>=Carton() && std::abs(A.X-GoalX())<63)
                {
                    if(Prev.Y<Carton() && std::abs(A.X-GoalX())<55)
                    {
                        ++Landings;
                        const bool Clean=Rings==7 && Gust;
                        Score+=Clean ? 500 : 400;
                        End(Clean ? "Perfect!  +500" : "In the box!  +400");
                    }
                    else End("Carton edge");
                }
                else if(A.Y>451 || A.X>921) End("Missed the box");
            }
        }

        template<class T>
        void Draw(T& P) const
        {
            using namespace PaperRoom;
            P.Rect(0,0,960,540,0xba8066);
            P.Rect(0,48,960,394,0xcc976f);
            for(int I=0;I<21;++I) P.Rect(19+46*float(I),48,2,394,0xd09e78);
            P.Rect(0,425,960,16,0x89513e);
            P.Rect(0,441,960,46,0x704239);
            for(int I=0;I<10;++I) P.Rect(0,441+float(I)*5,960,2,0x80493a);
            Window(P,184,89,329,258);
            // Little framed mountain print.
            P.Rect(742,91,137,118,0x6c4038);
            P.Rect(750,99,121,102,Paper);
            P.Rect(760,109,101,82,0x76b9b4);
            P.Disc(838,130,11,11,Brass);
            P.Tri(760,191,797,122,829,191,0x38656b);
            P.Tri(785,145,797,122,808,145,Paper);
            P.Tri(790,191,825,147,861,191,0x224754);

            const float H=Lamp();
            P.Rect(567,49,6,H-67,Ink);
            P.Disc(570,H-4,19,13,0xffe984);
            P.Tri(519,H,552,H-44,619,H,Ink);
            P.Tri(552,H-44,586,H-44,619,H,Ink);
            P.Rect(519,H-5,100,7,Brass);
            P.Rect(257,410,19,48,0x55373a);
            P.Rect(409,410,19,48,0x55373a);
            P.Rect(242,404,208,15,0x513532);
            P.Rect(242,404,208,5,0xf4be79);
            Fan(P,321,333,1,Clock*4.3f);
            for(int I=0;I<13;++I)
            {
                const float Tm=std::fmod(Clock*1.14f+float(I)*.24f,1.f);
                const float X=342+Tm*64+float((I*7)%5)*12-25;
                const float Y=291-Tm*143;
                P.Line(X,Y,X+8,Y-16,3,0x85e5df);
            }
            const float V=Books();
            const float W=(456-V)/9.f;
            for(int I=0;I<9;++I)
            {
                const float U=523+float((I*13)%17);
                const float Y=V+float(I)*W;
                P.Rect(U,Y,101,W,I%3==0 ? 0x1d5261 : I%3==1 ? 0xb34c32 : 0x704359);
                P.Rect(U+18,Y+4,78,W-7,0xf4cd91);
                P.Rect(U+6,Y+3,3,W-6,Brass);
            }
            const float G=GoalX(), B=Carton();
            P.Rect(G-59,B,118,458-B,0xae632e);
            P.Rect(G-57,B+5,114,448-B,0xcf8746);
            P.Rect(G-13,B+6,26,448-B,0xe5af6a);
            P.Rect(G-59,B,118,9,0x603935);
            for(float Sign:{-1.f,1.f})
            {
                P.Line(G+Sign*58,B,G+Sign*84,B-19,7,0xf4be79);
                P.Line(G+Sign*16,B-33,G,B-16,5,Paper);
            }
            P.Line(G,B-51,G,B-16,5,Paper);
            for(int I=0;I<3;++I)
            {
                const unsigned C=(Rings&(1<<I)) ? Teal : 0xffd259;
                for(int J=0;J<18;++J)
                {
                    const float L=Turn*float(J)/18;
                    const float R=Turn*float(J+1)/18;
                    const float X=GateX[I],Y=GateY(I);
                    P.Line(X+17*std::cos(L),Y+45*std::sin(L),X+17*std::cos(R),Y+45*std::sin(R),9,Ink);
                    P.Line(X+17*std::cos(L),Y+45*std::sin(L),X+17*std::cos(R),Y+45*std::sin(R),5,C);
                }
                if(Rings&(1<<I)) P.Label(GateX[I]-22,GateY(I)-12,18,"+120",Ink);
            }
            if(!Air && Rest==0 && !Over)
            {
                auto Demo=Launch(Drawing ? Power(Hold) : .53f);
                for(int I=1;I<=76;++I)
                {
                    Advance(Demo,.01f,0);
                    if(Demo.Y<68 || Demo.Y>450) break;
                    if(I%7==0) P.Disc(Demo.X,Demo.Y,3,3,Ink);
                }
            }
            const float Direction=Air || Rest>0 || Over ? std::atan2(A.V,A.U) : -Angle;
            const float U=std::cos(Direction), Z=std::sin(Direction);
            const float Span=Fold==0 ? 12.f : Fold==1 ? 19.f : 24.f;
            const auto Sheet=[&](float X,float Y,float J,float K,unsigned C)
            {
                P.Tri(A.X+U*32,A.Y+Z*32,A.X+X*U-Y*Z,A.Y+X*Z+Y*U,A.X+J*U-K*Z,A.Y+J*Z+K*U,C);
            };
            Sheet(-24,-Span,-7,4,Paper);
            Sheet(-7,4,-19,13,0x527fa3);
            Sheet(-19,13,-27,1,0x294968);
            Sheet(-16,3,-28,-4,0xc4e6f0);
            Sheet(-24,-Span,-23,-Span+5,0xdd5730);
            P.Rect(0,0,960,49,Ink);
            Number(P,22,12,"FLIGHT ",Round+1," / 5");
            P.Label(235,12,21,Fold==0 ? "DART" : Fold==1 ? "GLIDER" : "WIDE WING",Brass);
            Number(P,480,12,"PITCH ",int(-Direction*360/Turn)," deg");
            Number(P,772,12,"LANDED ",Landings,"");
            Meter(P,Power(Hold),.49f,.57f);
            if(Rest>0 || Over) P.Label(412,500,21,Result,Paper);
            else P.Label(412,500,21,Gust ? "UPDRAFT   +80" : Air ? "IN FLIGHT" : "READY",Teal);
            Number(P,779,500,"RINGS ",(Rings&1)+((Rings>>1)&1)+((Rings>>2)&1)," / 3",Brass);
        }
    };

    // Bin Shot. X is across the room, D is distance from the player, and
    // Z is height. All motion and scoring use centimetres, not image pixels.
    struct FBasket
    {
        static constexpr float Gravity=981.f, Hand=74.f, Rim=48.f, Mouth=22.f, Radius=5.f;
        static constexpr float SinPitch=.5735764f, CosPitch=.8191520f; // 35 degrees
        static constexpr int Attempts=7;
        struct FBall
        {
            float X=0,D=0,Z=Hand,U=0,V=0,W=0;
        };
        FBall Ball;
        int Score=0, Made=0, Shot=0;
        bool Over=false, Drawing=false, Air=false, Bank=false, Good=false;
        float Hold=0, Clock=0, Distance=280, Angle=0, Rest=0, Spin=0;
        const char* Note="";

        static float Scale(float D) { return 2.5f/(1.f+.0025f*D); }
        static float ScreenY(float D,float Z) { return 123.f+(179.f-Z)*Scale(D); }
        float Target() const
        {
            constexpr float Lane[Attempts]={0,24,-34,18,-21,33,-28};
            return Lane[Shot];
        }
        float Wind() const
        {
            constexpr float Draft[Attempts]={0,27,-31,0,38,-48,51};
            return Draft[Shot];
        }
        float ChairX() const { return 80.f*std::sin(Clock*1.71f+float(Shot)); }
        float RangePower() const
        {
            // Invert the vertical trajectory at the rim. This guide ignores
            // the chair, lateral gust and yaw, all of which the player can see.
            const float T=std::sqrt(2*(Hand-Rim+Distance*SinPitch/CosPitch)/Gravity);
            return (Distance/(CosPitch*T)-340.f)/462.f;
        }
        FBall Launch(float Strength) const
        {
            const float Speed=340+462*Strength;
            return {0,0,Hand,Speed*CosPitch*std::sin(Angle),
                    Speed*CosPitch*std::cos(Angle),Speed*SinPitch};
        }
        void Advance(FBall& B,float Dt) const
        {
            B.X+=Dt*(B.U+.5f*Wind()*Dt);
            B.D+=Dt*B.V;
            B.Z+=Dt*(B.W-.5f*Gravity*Dt);
            B.W-=Gravity*Dt;
            B.U+=Wind()*Dt;
        }
        void Settle(const char* Result)
        {
            Air=false;
            Rest=1.4f;
            Note=Result;
        }
        void Tick(float Seconds,int Held,int Pressed)
        {
            if(Over || !(Seconds>0.f)) return;
            const float Dt=PaperRoom::Limit(Seconds,0,.05f);
            Clock=std::fmod(Clock+Dt,5000.f);
            if(Rest>0)
            {
                Rest-=Dt;
                if(Rest<=0)
                {
                    Rest=0;
                    if(Shot==Attempts-1) { Over=true; return; }
                    ++Shot;
                    Ball={};
                    Spin=0;
                    Bank=Good=false;
                    Note="";
                }
                return;
            }
            const int Keys=Held|Pressed;
            if(!Air)
            {
                const float Turn=float((Keys&2)!=0)-float((Keys&1)!=0);
                const float Range=float((Keys&4)!=0)-float((Keys&8)!=0);
                Angle=PaperRoom::Limit(Angle+Dt*Turn*(Drawing ? .28f : .49f),-.33f,.33f);
                Distance=PaperRoom::Limit(Distance+Dt*Range*127.f,180,520);
                if(Keys&16) { Drawing=true; Hold=std::fmod(Hold+Dt*.81f,2.f); }
                else if(Drawing)
                {
                    Ball=Launch(PaperRoom::Power(Hold));
                    Spin=0;
                    Drawing=false;
                    Hold=0;
                    Air=true;
                }
                return;
            }
            const int Steps=int(std::ceil(Dt*180.f));
            for(int I=0;I<Steps && Air;++I)
            {
                const FBall Old=Ball;
                Advance(Ball,Dt/float(Steps));
                Spin+=Dt*16/float(Steps);
                const float Seat=Distance*.5f;
                if(Shot>=3 && Old.D<Seat && Ball.D>=Seat && std::abs(Ball.X-ChairX())<29 && Ball.Z<116)
                {
                    Settle("Chair back");
                    break;
                }
                if(Old.Z>Rim && Ball.Z<=Rim)
                {
                    const float F=(Old.Z-Rim)/(Old.Z-Ball.Z);
                    const float X=Old.X+F*(Ball.X-Old.X)-Target();
                    const float D=Old.D+F*(Ball.D-Old.D)-Distance;
                    const float Gap=std::sqrt(X*X+D*D);
                    if(Gap<=Mouth-Radius)
                    {
                        Good=true;
                        ++Made;
                        // Keep the longest clean make, including an inward rim bounce.
                        const int Length=int(std::round(std::sqrt(Distance*Distance+Target()*Target())));
                        if(Length>Score) Score=Length;
                        Ball={Target(),Distance,Rim-5,0,0,0};
                        Settle(Bank ? "Rim bounce!" : "Clean shot!");
                    }
                    else if(Gap<Mouth+Radius && !Bank)
                    {
                        // A shot grazing the inner lip can drop back into the basket.
                        Ball.Z=Rim+.1f;
                        Ball.W=-.22f*Ball.W;
                        const float Kick=Gap<Mouth ? -93.f : 131.f;
                        Ball.U=X/Gap*Kick;
                        Ball.V=D/Gap*Kick;
                        Bank=true;
                    }
                }
                if(Air && (Ball.Z<=Radius || Ball.D>=Distance+105))
                {
                    Ball.Z=Radius;
                    Settle(Bank ? "Off the rim" : Ball.D<Distance-Mouth ? "Short" :
                           Ball.D>Distance+Mouth ? "Too long" : "Wide");
                }
            }
        }

        template<class T>
        void Bin(T& P,bool Front) const
        {
            using namespace PaperRoom;
            const float S=Scale(Distance), X=480+Target()*S,Y=ScreenY(Distance,Rim);
            if(!Front)
            {
                P.Disc(X,Y+48*S,32*S,6*S,0x453a44);
                P.Rect(X-17*S,Y,34*S,48*S,0x255656);
                for(float Sign:{-1.f,1.f})
                    P.Tri(X+Sign*22*S,Y,X+Sign*16*S,Y,X+Sign*17*S,Y+48*S,0x255656);
                P.Disc(X,Y,24*S,7*S,Teal);
                P.Disc(X,Y,21*S,5*S,Ink);
            }
            else
            {
                for(int I=-4;I<=4;++I)
                {
                    const float U=float(I);
                    P.Line(X+U*4*S,Y+7*S,X+U*3*S,Y+45*S,S,0x509b85);
                }
                for(int J=0;J<5;++J)
                {
                    const float W=20.f-float(J);
                    P.Rect(X-W*S,Y+(9+float(J)*9)*S,2*W*S,1.4f*S,0x153d46);
                }
                for(int I=0;I<16;++I)
                {
                    const float A=Turn*float(I)/32,B=Turn*float(I+1)/32;
                    P.Line(X+22*S*std::cos(A),Y+6*S*std::sin(A),X+22*S*std::cos(B),
                           Y+6*S*std::sin(B),2.8f*S,Brass);
                }
            }
        }
        template<class T>
        void Chair(T& P) const
        {
            if(Shot<3) return;
            const float D=Distance*.5f, S=Scale(D),X=480+ChairX()*S,Y=ScreenY(D,111);
            P.Rect(X-3*S,Y+60*S,6*S,45*S,PaperRoom::Ink);
            for(float Side:{-1.f,1.f})
            {
                P.Line(X,Y+95*S,X+Side*23*S,Y+106*S,4*S,PaperRoom::Ink);
                P.Disc(X+Side*23*S,Y+107*S,4*S,4*S,0x182638);
            }
            P.Rect(X-25*S,Y+57*S,50*S,10*S,0x563b45);
            P.Rect(X-24*S,Y,48*S,59*S,0x4a333e);
            P.Rect(X-22*S,Y+2*S,44*S,55*S,0x964b4e);
            P.Rect(X-20*S,Y+3*S,40*S,3*S,0xde8f68);
            for(int I=-2;I<=2;++I)
                P.Rect(X+(float(I)*8-1)*S,Y+7*S,2*S,46*S,0x743e43);
        }
        template<class T>
        void Scrap(T& P) const
        {
            using namespace PaperRoom;
            const float S=Scale(Ball.D),X=480+Ball.X*S,Y=ScreenY(Ball.D,Ball.Z);
            const float R=(Air || Rest>0 || Over) ? S*Radius : 25.f;
            if(X<R+2 || X>958-R || Y<60+R || Y>481-R) return;
            constexpr unsigned Tone[]={0xffefd0,0xbdbfb5,0xe8dbc1,0xfffef0,0xc4d1d0,0xf1e8cc};
            P.Disc(X,Y,R+1,R+1,Ink);
            for(int I=0;I<12;++I)
            {
                const float U=Spin+Turn*float(I)/12,V=U+Turn/12;
                const float R1=I%2 ? R : R*.88f, R2=I%2 ? R*.88f : R;
                P.Tri(X+.13f*R,Y-.18f*R,X+R1*std::cos(U),Y+R1*std::sin(U),
                      X+R2*std::cos(V),Y+R2*std::sin(V),Tone[I%6]);
            }
        }
        template<class T>
        void Draw(T& P) const
        {
            using namespace PaperRoom;
            P.Rect(0,0,960,540,0x374a5e);
            P.Rect(0,47,960,219,0x50697d);
            P.Rect(0,257,960,230,0x956856);
            P.Rect(0,242,960,17,0x56444a);
            for(int I=0;I<9;++I)
                P.Line(329+float(I)*38,259,5+float(I)*118,485,2,0x765049);
            for(float V:{284.f,321.f,371.f,439.f}) P.Rect(0,V,960,2,0x805a4b);
            P.Tri(114,452,480,284,846,452,0x344856);
            P.Rect(267,337,426,121,0x344856);
            P.Rect(222,398,516,60,0x344856);
            P.Rect(174,437,612,24,0x34515d);
            P.Rect(192,445,576,4,0x90a18a);
            Window(P,605,73,275,132);
            // Books and a record sleeve on two wall shelves.
            for(int J=0;J<2;++J)
            {
                const float Shelf=151+float(J)*70;
                P.Rect(50,Shelf,230,10,0x4b3440);
                P.Rect(50,Shelf,230,3,0xe1a062);
                constexpr unsigned Spines[]={0xbb5c3e,0xcf984d,0x24475b,0xf0c192,0x63394c};
                for(int I=0;I<11;++I)
                {
                    const float Height=29+float((I*31+J*11)%23);
                    const float U=68+float(I)*17;
                    P.Rect(U,Shelf-Height,16,Height,Spines[(I+J)%5]);
                    P.Rect(U+2,Shelf-Height+6,12,3,0xf2ce8c);
                }
            }
            if(Wind()!=0)
            {
                const float Side=Wind()>0 ? 1.f : -1.f;
                const float X=480-365*Side;
                P.Rect(X-76,349,152,58,0x422f3b);
                P.Rect(X-76,349,152,8,0xf6b76d);
                Fan(P,X,272,1.09f,Clock*5.f);
                for(int I=0;I<7;++I)
                {
                    const float U=X+Side*(60+std::fmod(Clock*140+21*float(I),112.f));
                    const float V=254+float(I%3)*19;
                    P.Line(U,V,U+Side*26,V,3,Teal);
                }
            }
            P.Rect(0,0,960,49,Ink);
            Number(P,19,11,"SHOT ",Shot+1," / 7");
            Number(P,245,11,"RANGE ",int(std::round(Distance))," cm",Brass);
            Number(P,513,11,"MADE ",Made,"");
            Number(P,704,11,"BEST ",Score," cm",Teal);
            if(!Air && Rest==0 && !Over)
            {
                // The dot trail forecasts the rising portion of the arc. The
                // falling half and moving chair still have to be read by eye.
                auto B=Launch(Drawing ? Power(Hold) : RangePower());
                for(int I=0;I<19;++I)
                {
                    Advance(B,.031f);
                    if(B.W<-75 || B.D>Distance) break;
                    const float U=480+B.X*Scale(B.D), V=ScreenY(B.D,B.Z);
                    P.Disc(U,V,3,3,Paper);
                }
                const float Cross=480+std::tan(Angle)*Distance*Scale(Distance);
                P.Line(Cross,179,Cross,214,3,Brass);
                P.Line(Cross-13,197,Cross+13,197,3,Brass);
            }
            const float Shadow=ScreenY(Ball.D,0);
            const float SX=480+Ball.X*Scale(Ball.D);
            if(Shadow<477 && SX>21 && SX<939) P.Disc(SX,Shadow,19,5,0x203643);
            Bin(P,false);
            const bool Beyond=Ball.D>Distance*.5f;
            if(Beyond) Scrap(P);
            Bin(P,true);
            Chair(P);
            if(!Beyond) Scrap(P);
            Meter(P,Power(Hold),RangePower()-.03f,RangePower()+.03f);
            if(Rest>0 || Over) P.Label(403,501,21,Note,Paper);
            else P.Label(403,501,21,Air ? "IN FLIGHT" : "READY",Paper);
            Number(P,698,501,"WIND ",int(Wind())," cm/s2",Teal);
        }
    };
}
