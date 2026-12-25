#pragma once

#include <cmath>
#include <cstdio>
#include <initializer_list>

namespace Vectra::AfterHours
{
    namespace AimArt
    {
        constexpr float Tau=6.28318530718f;
        constexpr float Clamp(float V,float A,float B) { return V<A ? A : V>B ? B : V; }

        struct FPoint
        {
            float X=0.f,Y=0.f;
            FPoint operator+(FPoint B) const { return {X+B.X,Y+B.Y}; }
            FPoint operator-(FPoint B) const { return {X-B.X,Y-B.Y}; }
            FPoint operator*(float V) const { return {X*V,Y*V}; }
            float Dot(FPoint B) const { return X*B.X+Y*B.Y; }
            float Length() const { return std::sqrt(Dot(*this)); }
        };
        inline FPoint Direction(float Radians) { return {std::cos(Radians),std::sin(Radians)}; }

        // A continuously moving power bar lets a player wait for another pass.
        inline float Strength(float Hold)
        {
            return 1.f-std::abs(1.f-std::fmod(Hold,2.f));
        }
        template<class T>
        void Data(T& P,float X,float Y,float Size,const char* Prefix,int N,const char* Unit,unsigned Ink)
        {
            char Text[48];
            std::snprintf(Text,sizeof Text,"%s%d%s",Prefix,N,Unit);
            P.Label(X,Y,Size,Text,Ink);
        }
        template<class T>
        void Wood(T& P)
        {
            P.Rect(0,0,960,540,0x331c25);
            for(int I=0;I<16;++I)
            {
                const float X=float(I)*60;
                P.Rect(X+1,0,58,540,I%3==1 ? 0x522d2b : I%3 ? 0x67362b : 0x5e3029);
                P.Rect(X+2,0,3,540,0x794132);
                P.Rect(X+54,0,3,540,0x45252a);
                for(int J=0;J<3;++J)
                {
                    const float V=18+float((I*71+J*39)%151);
                    P.Rect(X+13+float(J)*13,V,2,170+float((I*23)%138),0x713a30);
                }
            }
        }
    }

    // Nine darts in three visits. Values proceed clockwise from the top.
    // One aim step is in screen space. The throw itself uses SI units.
    struct FDarts
    {
        using FPoint=AimArt::FPoint;
        static constexpr FPoint Center{300,270};
        static constexpr float Sector=AimArt::Tau/20;
        static constexpr int Ring[20]={20,1,18,4,13,6,10,15,2,17,3,19,7,16,8,11,14,9,12,5};
        static constexpr int Total=9;
        int Score=0;
        bool Over=false;
        int Count=0, Marks[Total]{};
        FPoint Hits[Total]{}, Aim=Center, Destination=Center;
        float Clock=0, Hold=0, Flight=0, Duration=0, Drop=0;
        bool Drawing=false;

        static int Value(FPoint Hit)
        {
            const FPoint R=Hit-Center;
            const float D=R.Length();
            if(D>209) return 0;
            if(D<=11) return 50;
            if(D<=24) return 25;
            const float A=std::atan2(R.X,-R.Y);
            const int Index=(int(std::floor(A/Sector+.5f))+20)%20;
            return Ring[Index]*(D>=192 ? 2 : D>=117 && D<=134 ? 3 : 1);
        }

        FPoint Reticle() const
        {
            const float Wobble=Drawing ? 1.f+AimArt::Clamp(Hold-1.f,0,1) : .45f;
            return Aim+FPoint{5.6f*std::sin(Clock*3.82f),3.7f*std::cos(Clock*4.6f)}*Wobble;
        }

        void Tick(float Seconds,int Held,int Pressed)
        {
            using namespace AimArt;
            if(Over || !(Seconds>0)) return;
            const float Dt=Clamp(Seconds,0,.05f);
            Clock=std::fmod(Clock+Dt,1000.f);
            if(Flight>0)
            {
                Flight-=Dt;
                if(Flight<=0)
                {
                    Flight=0;
                    Hits[Count]=Destination;
                    Marks[Count]=Value(Destination);
                    Score+=Marks[Count];
                    Over=++Count==Total;
                }
                return;
            }
            const int Keys=Held|Pressed;
            const FPoint Stick{float((Keys&2)!=0)-float((Keys&1)!=0),
                               float((Keys&8)!=0)-float((Keys&4)!=0)};
            const float Step=(Drawing ? 79.f : 202.f)*Dt*(Stick.Dot(Stick)>1 ? .707107f : 1.f);
            Aim=Aim+Stick*Step;
            Aim.X=Clamp(Aim.X,88,512);
            Aim.Y=Clamp(Aim.Y,58,482);
            if(Keys&16)
            {
                Drawing=true;
                Hold=Clamp(Hold+Dt*1.12f,0,1000);
            }
            else if(Drawing)
            {
                // The wrist compensates for a nominal 12.2 m/s throw across 2.37 m.
                // Flight times above that reference result in a lower hit.
                const float Velocity=8.4f+5.7f*Strength(Hold);
                constexpr float GravityPx=4.905f*209.f/.170f;
                constexpr float Nominal=2.37f/12.2f;
                Duration=2.37f/Velocity;
                Flight=Duration;
                Drop=GravityPx*Duration*Duration;
                Destination=Reticle()+FPoint{0,Drop-GravityPx*Nominal*Nominal};
                Drawing=false;
                Hold=0;
            }
        }

        template<class T>
        static void Dart(T& P,FPoint Point,float S,unsigned Color)
        {
            const float U=Point.X,V=Point.Y;
            if(U<4 || U+45*S>959 || V<4 || V+42*S>539) return;
            P.Line(U,V,U+32*S,V+30*S,6*S,0x171925);
            P.Line(U,V,U+30*S,V+28*S,2*S,0xfbf6d7);
            P.Line(U+7*S,V+7*S,U+18*S,V+17*S,5*S,0xd99e49);
            P.Tri(U+21*S,V+20*S,U+41*S,V+25*S,U+45*S,V+42*S,Color);
            P.Tri(U+21*S,V+20*S,U+29*S,V+40*S,U+45*S,V+42*S,0x244167);
            P.Line(U+23*S,V+22*S,U+43*S,V+41*S,2*S,0xc0eeec);
        }

        template<class T>
        void Draw(T& P) const
        {
            using namespace AimArt;
            constexpr unsigned Ink=0x151923, Ivory=0xffe6b5, Red=0xf15249, Mint=0x6ee4b8;
            constexpr unsigned Flights[3]={0x44e4fe,0xffb735,0xf187e7};
            Wood(P);
            P.Disc(305,277,256,256,0x341a21);
            P.Disc(300,270,255,255,0xba8244);
            P.Disc(300,270,250,250,Ink);
            P.Disc(300,270,213,213,0xb19f82);
            // Four radial strips per wedge. Split each once for a rounded rim.
            constexpr float Radii[]={0,117,134,192,209};
            for(int I=0;I<20;++I)
            {
                const float A=Sector*float(I)-Tau*.25f;
                for(int J=0;J<2;++J)
                {
                    const FPoint L=Direction(A+float(J-1)*Sector*.5f);
                    const FPoint R=Direction(A+float(J)*Sector*.5f);
                    for(int K=0;K<4;++K)
                    {
                        const unsigned C=(K&1) ? ((I&1) ? 0x178366 : 0xd63d38) :
                                                 ((I&1) ? Ivory : 0x242329);
                        const FPoint A1=Center+L*Radii[K], B1=Center+R*Radii[K];
                        const FPoint A2=Center+L*Radii[K+1], B2=Center+R*Radii[K+1];
                        P.Tri(A1.X,A1.Y,A2.X,A2.Y,B2.X,B2.Y,C);
                        if(K>0) P.Tri(A1.X,A1.Y,B2.X,B2.Y,B1.X,B1.Y,C);
                    }
                }
                const FPoint Wire=Center+Direction(A-Sector*.5f)*209.f;
                P.Line(300,270,Wire.X,Wire.Y,1.35f,0xc6a87b);
                const FPoint N=Center+Direction(A)*231.f;
                Data(P,N.X-(Ring[I]<10 ? 7.f : 14.f),N.Y-14,23,"",Ring[I],"",Ivory);
            }
            P.Disc(300,270,25,25,Ivory);
            P.Disc(300,270,24,24,0x168568);
            P.Disc(300,270,12,12,Ivory);
            P.Disc(300,270,11,11,Red);
            for(int I=Count>0 ? ((Count-1)/3)*3 : 0;I<Count;++I)
                if(Marks[I] && !(Drawing && Count%3==0)) Dart(P,Hits[I],1,Flights[I%3]);

            if(Flight>0)
            {
                const float T=1-Flight/Duration;
                FPoint Tip=FPoint{511,463}*(1-T)+Destination*T;
                Tip.Y-=Drop*T*(1-T);
                Dart(P,Tip,2.1f-T*1.1f,Flights[Count%3]);
            }
            else if(!Over)
            {
                const FPoint R=Reticle();
                for(int I=0;I<4;++I)
                {
                    const FPoint V=Direction(float(I)*Tau*.25f);
                    const FPoint A=R+V*7.f, B=R+V*21.f;
                    P.Line(A.X,A.Y,B.X,B.Y,6,Ink);
                    P.Line(A.X,A.Y,B.X,B.Y,3,0x63edff);
                }
                P.Disc(R.X,R.Y,3,3,0xffffff);
            }

            // A chalkboard records each three-dart visit, including misses.
            P.Rect(581,32,347,480,0x361a20);
            P.Rect(577,27,347,480,0xae733b);
            P.Rect(582,32,337,470,Ink);
            P.Rect(589,39,323,456,0x15332f);
            Data(P,613,57,26,"DART ",Count<Total ? Count+1 : Count," / 9",Ivory);
            for(int I=0;I<3;++I)
            {
                const float Y=116+float(I)*67;
                P.Rect(613,Y-8,276,2,0x517066);
                int Sum=0;
                for(int J=0;J<3;++J)
                {
                    const int Index=I*3+J;
                    const float U=617+58*float(J);
                    if(Index<Count)
                    {
                        Sum+=Marks[Index];
                        Data(P,U,Y+4,24,"",Marks[Index],"",Marks[Index] ? Ivory : 0xff8984);
                    }
                    else if(Index==Count) Dart(P,{U,Y+4},.77f,Flights[J]);
                    else P.Rect(U+4,Y+19,13,2,0x638679);
                }
                P.Rect(785,Y+1,2,38,0x517066);
                if(Count>I*3) Data(P,804,Y+4,25,"",Sum,"",Mint);
            }
            P.Rect(613,309,276,2,0x517066);
            if(Count) Data(P,613,323,20,"LAST HIT   ",Marks[Count-1],"",Ivory);
            const float Power=Strength(Hold);
            P.Label(613,390,19,"THROW",Ivory);
            Data(P,819,390,19,"",int(Power*100)," %",Mint);
            P.Rect(613,424,276,25,Ink);
            P.Rect(616+270*.62f,427,270*.095f,19,Mint);
            P.Rect(613+Power*270,419,6,35,Ivory);
            P.Tri(785,463,807,463,796,454,Mint);
        }
    };

    // Six-ball solo break. Integrate contacts at 240 Hz or better. No score
    // is awarded for the cue ball, which returns only once the table is still.
    struct FPool
    {
        using FPoint=AimArt::FPoint;
        static constexpr float L=76, R=884, Top=87, Bottom=491, Radius=15;
        static constexpr FPoint Pockets[]={{L,Top},{480,Top},{R,Top},
                                           {L,Bottom},{480,Bottom},{R,Bottom}};
        static constexpr int Limit=12;
        struct FBall
        {
            FPoint At,Velocity{};
            bool Sunk=false;
            float Roll=0;
        };
        FBall Balls[7]={{{278,289}},{{650,289}},{{676.5f,273.8f}},{{676.5f,304.2f}},
                         {{703,258.6f}},{{703,289}},{{703,319.4f}}};
        int Score=0, Turns=0, Sunk=0, Run=0;
        bool Over=false, Moving=false, Drawing=false, Scratch=false;
        float Angle=.032f, Hold=0;

        static void Bounce(FBall& A,FBall& B)
        {
            const FPoint Delta=B.At-A.At;
            if(Delta.Dot(Delta)>=4*Radius*Radius) return;
            const float D=Delta.Length();
            const FPoint N=D>.0001f ? Delta*(1.f/D) : FPoint{1,0};
            const FPoint Fix=N*(Radius-.5f*D);
            A.At=A.At-Fix;
            B.At=B.At+Fix;
            const float Closing=(A.Velocity-B.Velocity).Dot(N);
            if(Closing<=0.f) return;
            const FPoint Impulse=N*(.986f*Closing);
            A.Velocity=A.Velocity-Impulse;
            B.Velocity=B.Velocity+Impulse;
        }

        void Cushion(int I)
        {
            auto& B=Balls[I];
            if(B.Sunk) return;
            for(const auto Mouth:Pockets)
            {
                const float Reach=Mouth.X==480 ? 25.f : 29.f;
                if((B.At-Mouth).Length()>Reach) continue;
                B.Sunk=true;
                B.Velocity={};
                if(!I) Scratch=true;
                else
                {
                    ++Sunk;
                    Score+=100+50*Run++;
                }
                return;
            }
            const auto Rail=[](float& D,float& V,float MinPos,float MaxPos)
            {
                if(D<MinPos) { D=MinPos; V=.82f*std::abs(V); }
                else if(D>MaxPos) { D=MaxPos; V=-.82f*std::abs(V); }
            };
            Rail(B.At.X,B.Velocity.X,L+Radius,R-Radius);
            Rail(B.At.Y,B.Velocity.Y,Top+Radius,Bottom-Radius);
        }

        void SpotCue()
        {
            // An object ball can exclude at most one of these seven locations.
            for(int I=0;I<7;++I)
            {
                const FPoint Spot{278,289+float((I+1)/2)*(I%2 ? -61.f : 61.f)};
                bool Clear=true;
                for(int J=1;J<=6;++J)
                    if(!Balls[J].Sunk && (Balls[J].At-Spot).Length()<2*Radius) Clear=false;
                if(Clear) { Balls[0]=FBall{Spot}; return; }
            }
        }

        void Roll(float Dt)
        {
            for(int I=0;I<=6;++I)
            {
                auto& B=Balls[I];
                if(B.Sunk) continue;
                const float Speed=B.Velocity.Length();
                B.At=B.At+B.Velocity*Dt;
                B.Roll+=(B.Velocity.X+B.Velocity.Y)*Dt/Radius;
                B.Velocity=Speed>5 ? B.Velocity*(1.f-263.f*Dt/Speed) : FPoint{};
                Cushion(I);
            }
            for(int I=0;I<6;++I)
                if(!Balls[I].Sunk)
                    for(int J=I+1;J<=6;++J)
                        if(!Balls[J].Sunk) Bounce(Balls[I],Balls[J]);
            bool Still=true;
            for(int I=0;I<=6;++I)
            {
                Cushion(I);
                if(Balls[I].Velocity.Length()>.001f) Still=false;
            }
            if(!Still) return;
            Moving=false;
            if(Scratch)
            {
                Score=Score>=75 ? Score-75 : 0;
                SpotCue();
            }
            if(Sunk==6) Score+=300+(Limit-Turns)*100;
            Over=Turns>=Limit || Sunk==6;
        }

        void Tick(float Seconds,int Held,int Pressed)
        {
            using namespace AimArt;
            if(Over || !(Seconds>0)) return;
            const float Dt=Clamp(Seconds,0,.05f);
            if(Moving)
            {
                const int Steps=int(std::ceil(Dt*240.f));
                for(int I=0;I<Steps && Moving;++I) Roll(Dt/float(Steps));
                return;
            }
            const int Keys=Held|Pressed;
            const float Turn=float((Keys&2)!=0)-float((Keys&1)!=0);
            const float Trim=float((Keys&8)!=0)-float((Keys&4)!=0);
            Angle=std::fmod(Angle+Dt*(Turn*1.84f+Trim*.19f),Tau);
            if(Keys&16)
            {
                Drawing=true;
                Hold=std::fmod(Hold+Dt*.94f,2.f);
            }
            else if(Drawing)
            {
                Balls[0].Velocity=Direction(Angle)*(181.f+1175.f*Strength(Hold));
                ++Turns;
                Run=0;
                Scratch=Drawing=false;
                Moving=true;
                Hold=0;
            }
        }

        // Predict only the first contact, leaving angle and cushion play to the player.
        static float Ray(FPoint A,FPoint N)
        {
            float Length=1500.f;
            const auto Shorten=[&](float D){ if(D<Length) Length=D; };
            if(N.X>.0001f) Shorten((R-Radius-A.X)/N.X);
            if(N.X<-.0001f) Shorten((L+Radius-A.X)/N.X);
            if(N.Y>.0001f) Shorten((Bottom-Radius-A.Y)/N.Y);
            if(N.Y<-.0001f) Shorten((Top+Radius-A.Y)/N.Y);
            return Length>0.f ? Length : 0.f;
        }

        template<class T>
        void Guide(T& P) const
        {
            using namespace AimArt;
            constexpr unsigned Ivory=0xffedbe;
            const FPoint A=Balls[0].At, N=Direction(Angle);
            float Len=Ray(A,N);
            int Hit=0;
            for(int I=1;I<=6;++I)
            {
                if(Balls[I].Sunk) continue;
                const FPoint D=Balls[I].At-A;
                const float Along=D.Dot(N), Gap=4*Radius*Radius-D.Dot(D)+Along*Along;
                if(Along<=0 || Gap<0) continue;
                const float Reach=Clamp(Along-std::sqrt(Gap),0,1200);
                if(Reach<Len) { Hit=I; Len=Reach; }
            }
            for(float D=20;D+9<Len;D+=17)
            {
                const FPoint U=A+N*D,V=U+N*9.f;
                P.Line(U.X,U.Y,V.X,V.Y,2,0xb7efc6);
            }
            const FPoint End=A+N*Len;
            for(int I=0;I<16;++I)
            {
                const FPoint U=End+Direction(float(I)*Tau/16)*Radius;
                const FPoint V=End+Direction(float(I+1)*Tau/16)*Radius;
                P.Line(U.X,U.Y,V.X,V.Y,2,Ivory);
            }
            if(Hit)
            {
                const FPoint B=Balls[Hit].At;
                const FPoint Out=(B-End)*(1.f/(2*Radius));
                const FPoint Tip=B+Out*Clamp(Ray(B,Out),0,104);
                P.Line(B.X,B.Y,Tip.X,Tip.Y,3,0xffca62);
            }
            const float Pull=17+28*Strength(Hold);
            const float Length=Clamp(Ray(A,N*(-1))+57,Pull+12,230);
            const FPoint Tip=A-N*Pull, Butt=A-N*Length;
            P.Line(Butt.X,Butt.Y,Tip.X,Tip.Y,9,0x48262c);
            P.Line(Butt.X,Butt.Y,Tip.X,Tip.Y,6,0xf1ba75);
            P.Line(Tip.X,Tip.Y,Tip.X-N.X*7,Tip.Y-N.Y*7,7,0x80d7ff);
        }

        template<class T>
        void Draw(T& P) const
        {
            using namespace AimArt;
            constexpr unsigned Ink=0x101923, Ivory=0xfff3ce, Brass=0xffce77;
            constexpr unsigned Paint[]={Ivory,0xf8b43d,0x4491e2,0xe94a51,0xb461ce,0xff7b35,0x41c074};
            Wood(P);
            P.Rect(19,40,922,494,0x261d28);
            P.Rect(22,43,916,488,0xbf834f);
            P.Rect(26,47,908,480,0x773e31);
            P.Rect(31,52,898,470,0x924c35);
            P.Rect(48,63,864,449,0x2a3032);
            P.Rect(54,67,852,440,0x08534e);
            P.Rect(L,Top,R-L,Bottom-Top,0x13786b);
            P.Rect(L,Top,R-L,5,0x0c605a);
            P.Rect(L,Top,4,Bottom-Top,0x0c605a);
            P.Rect(L,Bottom-2,R-L,3,0x49a27c);
            P.Rect(276,92,2,397,0x348c76);
            P.Disc(278,289,4,4,0x58ad95);
            P.Disc(650,289,4,4,0x58ad95);
            for(int I=1;I<8;++I)
                if(I!=4)
                {
                    const float U=L+101*float(I);
                    for(float V:{55.f,518.f})
                    {
                        P.Tri(U-5,V,U,V-4,U+5,V,Brass);
                        P.Tri(U-5,V,U,V+4,U+5,V,Brass);
                    }
                }
            for(float U:{38.f,922.f})
                for(int I=1;I<=3;++I) P.Disc(U,Top+101*float(I),4,4,Brass);
            for(auto Mouth:Pockets)
            {
                const float D=Mouth.X==480 ? 25.f : 29.f;
                P.Disc(Mouth.X,Mouth.Y,D+5,D+5,0x291f24);
                P.Disc(Mouth.X,Mouth.Y,D+2,D+2,0xc29257);
                P.Disc(Mouth.X,Mouth.Y,D,D,0x0a121c);
            }
            if(!Moving && !Over) Guide(P);
            for(int I=0;I<=6;++I)
            {
                const auto& B=Balls[I];
                if(B.Sunk) continue;
                const float U=B.At.X,V=B.At.Y;
                P.Disc(U+2,V+4,16,15,0x074a46);
                P.Disc(U,V,15,15,0x182936);
                P.Disc(U,V-1,14,14,Paint[I]);
                P.Disc(U-4,V-6,6,3,Ivory);
                if(I)
                {
                    const float Spin=std::cos(B.Roll);
                    P.Disc(U+3,V+2+Spin*4,6,6,Ivory);
                    P.Disc(U+3,V+2+Spin*4,3,3,Ink);
                }
                else P.Disc(U+5*std::sin(B.Roll),V+4*std::cos(B.Roll),3,3,0xdd4646);
            }
            P.Rect(0,0,960,39,Ink);
            Data(P,25,7,20,"SHOTS ",Limit-Turns,"",Ivory);
            Data(P,204,7,20,"SUNK ",Sunk," / 6",Ivory);
            if(Scratch) P.Label(402,7,20,"SCRATCH",0xff946b);
            else if(Run>1) Data(P,402,7,20,"COMBO x",Run,"",Brass);
            P.Label(627,7,20,"POWER",Ivory);
            P.Rect(712,13,217,13,0x2a4650);
            if(Hold>0 && Strength(Hold)>0) P.Rect(712,13,217*Strength(Hold),13,Brass);
            for(int I=1;I<5;++I) P.Rect(712+float(I)*43,13,2,13,Ink);
        }
    };
}
