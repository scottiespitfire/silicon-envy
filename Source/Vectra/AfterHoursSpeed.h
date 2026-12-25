#pragma once

#include <cmath>
#include <cstdio>
#include <initializer_list>

namespace Vectra::AfterHours
{
    namespace SpeedArt
    {
        constexpr float Bound(float X, float A, float B) { return X<A ? A : (X>B ? B : X); }

        // One solid trapezoid. Used for the perspective strips and sprite silhouettes.
        template<class T>
        void Band(T& P, float X, float Y, float R, float U, float V, float S, unsigned Ink)
        {
            P.Tri(X-R,Y,X+R,Y,U-S,V,Ink);
            P.Tri(X+R,Y,U+S,V,U-S,V,Ink);
        }

        template<class T>
        void Number(T& P, float X, float Y, const char* Prefix, int Value, const char* Unit, unsigned Ink)
        {
            char Caption[48];
            std::snprintf(Caption,sizeof Caption,"%s%d%s",Prefix,Value,Unit);
            P.Label(X,Y,21.f,Caption,Ink);
        }

        // Keep scrolling rectangular scenery off the host's bezel.
        template<class T>
        void Strip(T& P, float X, float Y, float W, float H, unsigned Ink)
        {
            float L=Bound(X,0,960), R=Bound(X+W,0,960);
            if(R>L) P.Rect(L,Y,R-L,H,Ink);
        }
    }

    // A flying start on a three-lane country road. Distances are in metres.
    // Lane centres are +/-0.61 and 0 in road half-widths, independent of perspective.
    struct FTurbo
    {
        struct FCar
        {
            float Ahead;
            int Lane;
            unsigned Paint;
        };
        FCar Traffic[6]={{51,0,0x44d6f6},{101,-1,0xffce43},{151,1,0xe5ece3},
                         {201,-1,0xa191ff},{251,0,0x44d6f6},{301,1,0xffce43}};
        int Score=0;
        bool Over=false;
        int Stage=1, Passes=0, Bonus=0;
        float Remaining=33.f, Distance=0.f, NextGate=950.f, Speed=31.f;
        float Offset=0.f, Slide=0.f, Charge=0.f, Turbo=0.f, Impact=0.f;
        float Callout=0.f;
        int Event=0;
        unsigned Pattern=5149u;

        static float Curve(float D)
        {
            return .65f*std::sin(D*.012f)+.35f*std::sin(D*.032f+.5f);
        }

        void Tick(float Seconds, int Held, int Pressed)
        {
            using SpeedArt::Bound;
            if(Over || !(Seconds>0.f)) return;
            const float Dt=Bound(Seconds,0.f,.05f);
            const int Keys=Held|Pressed;
            const float Steer=float((Keys&2)!=0)-float((Keys&1)!=0);
            const bool Brake=(Keys&8)!=0;
            const bool Drift=(Keys&16)!=0 && !Brake && Impact<=0.f && Turbo<=0.f;
            Remaining-=Dt;
            Impact=Bound(Impact-Dt,0,2);
            Callout=Bound(Callout-Dt,0,2);
            Turbo=Bound(Turbo-Dt,0,2);

            if(Drift)
            {
                if(Steer!=0.f) Charge=Bound(Charge+Dt*1.9f,0,1);
            }
            else if(Charge>0.f)
            {
                if(Charge>=.99f && !Brake) Turbo=1.55f;
                Charge=0;
            }
            const float Target=Brake ? 18.f : Turbo>0.f ? 59.f : Drift ? 32.f : (Keys&4) ? 46.f : 35.f;
            Speed+=Bound(Target-Speed,-32.f*Dt,((Turbo>0.f) ? 58.f : 15.f)*Dt);
            Slide+=(Steer*(Drift ? 2.8f : 2.1f)-Slide)*Dt*(Drift ? 6.f : 13.f);
            // Banking into the next bend counters the pull towards its outside edge.
            Offset+=Dt*(Slide-Curve(Distance)*Speed*Speed*.00052f);
            if(std::abs(Offset)>.87f)
            {
                Speed=Bound(Speed-47.f*Dt,15.f,60.f);
                Offset=Bound(Offset,-.97f,.97f);
                Charge=0;
                Turbo=0;
            }
            Distance+=Speed*Dt;

            // Each vehicle gets exactly one pass test as its axle crosses ours.
            // All move at the same speed so a later car cannot catch an earlier one.
            float Last=0.f;
            for(auto& Car:Traffic)
            {
                const float Before=Car.Ahead;
                Car.Ahead-=(Speed-12.f)*Dt;
                if(Car.Ahead>Last) Last=Car.Ahead;
                if(Before<=0.f || Car.Ahead>0.f) continue;
                const float Gap=std::abs(Offset-.61f*float(Car.Lane));
                if(Gap<.305f)
                {
                    Remaining-=4.f;
                    Impact=1.05f;
                    Speed=15.f;
                    Turbo=Charge=0;
                    Slide=-.8f*Slide;
                    Event=1;
                }
                else
                {
                    ++Passes;
                    Event=Gap<.44f ? 2 : 3;
                    Bonus+=Event==2 ? 250 : 100;
                }
                Callout=.85f;
            }
            for(auto& Car:Traffic)
                if(Car.Ahead < -6.f)
                {
                    Pattern=Pattern*1664525u+1013904223u;
                    const float Spacing=Bound(48.f-float(Stage)*3.f,26.f,48.f);
                    Last+=Spacing+float((Pattern>>8)%8);
                    Car.Ahead=Last;
                    Car.Lane=int((Pattern>>16)%3)-1;
                }
            if(Remaining>0.f && Distance>=NextGate)
            {
                NextGate+=950.f;
                ++Stage;
                Remaining=Bound(Remaining+Bound(27.f-float(Stage),17.f,25.f),0,38);
                Bonus+=500;
                Event=4;
                Callout=1.45f;
            }
            Score=Bonus+int(Distance);
            if(Remaining<=0.f) { Remaining=0; Over=true; }
        }

        template<class T>
        static void Coupe(T& P, float X, float Y, float S, unsigned Paint, float Lean, bool Lit)
        {
            using SpeedArt::Band;
            const unsigned Ink=0x181a31;
            const float Hood=X+Lean*S;
            P.Disc(X,Y-3*S,63*S,8*S,0x242539);
            for(float Side:{-1.f,1.f})
                P.Rect(X+(40*Side-9)*S,Y-27*S,18*S,27*S,Ink);
            Band(P,Hood,Y-65*S,34*S,X,Y-35*S,55*S,Ink);
            Band(P,Hood,Y-62*S,33*S,X,Y-33*S,51*S,Paint);
            Band(P,Hood,Y-58*S,29*S,X,Y-39*S,41*S,0x223857);
            Band(P,Hood,Y-57*S,27*S,X,Y-52*S,30*S,0x7098af);
            P.Rect(X-56*S,Y-39*S,112*S,30*S,Ink);
            P.Rect(X-54*S,Y-37*S,108*S,24*S,Paint);
            P.Rect(X-51*S,Y-34*S,102*S,4*S,0xffe3b2);
            P.Rect(X-52*S,Y-28*S,104*S,13*S,Ink);
            for(float Side:{-1.f,1.f})
            {
                const float Tail=X+35*Side*S;
                P.Rect(Tail-13*S,Y-26*S,26*S,8*S,Lit ? 0xffef92 : 0xff4656);
                P.Rect(Tail-1*S,Y-26*S,3*S,8*S,Ink);
                P.Rect(X+(43*Side-8)*S,Y-12*S,16*S,4*S,0x918a92);
            }
            P.Rect(X-12*S,Y-26*S,24*S,10*S,0xffefc7);
        }

        template<class T>
        void Draw(T& P) const
        {
            using namespace SpeedArt;
            constexpr unsigned Ink=0x181a31, Cream=0xfff1c9;
            // Late-summer fields, layered ridges and a water tower.
            P.Rect(0,0,960,540,0xdca64d);
            P.Rect(0,0,960,164,0x769cc9);
            P.Rect(0,72,960,92,0xec9e96);
            P.Rect(0,108,960,56,0xffbc82);
            P.Disc(707,108,47,47,0xffefb4);
            for(int I=0;I<7;++I)
            {
                float X=15+float(I)*126-13*Curve(Distance);
                P.Rect(X,61+float(I%3)*15,63,4,0xffdfbc);
                P.Rect(X+24,57+float(I%3)*15,27,4,0xffdfbc);
            }
            for(int I=0;I<8;++I)
            {
                const float X=float(I)*120;
                const float H=101+float((I*47)%32);
                P.Tri(X,158,X+60-19*Curve(Distance),H,X+120,158,0x8d7094);
                P.Tri(X+60-19*Curve(Distance),H,X+73,158,X+120,158,0xbc8290);
                P.Tri(X,158,X+92,123+float(I%2)*10,X+120,158,0x595776);
            }
            P.Rect(0,146,960,24,0x405267);
            const float Tower=188.f-35.f*Curve(Distance);
            for(float Side:{-1.f,1.f})
                P.Line(Tower+Side*9,107,Tower+Side*15,152,3,0x594664);
            P.Line(Tower-10,115,Tower+13,142,2,0x594664);
            P.Line(Tower+10,115,Tower-13,142,2,0x594664);
            Band(P,Tower,93,19,Tower,115,13,0xa14654);
            P.Rect(Tower-18,96,36,6,0xffe2ae);
            P.Tri(Tower-22,93,Tower,82,Tower+22,93,0x503950);
            P.Rect(0,160,960,16,0x839053);
            P.Rect(0,178,960,7,0xc3a34f);

            // Project the same horizon, lanes, white lines and shoulders as the cars.
            const auto Scale=[](float Z) { return 28.f/(28.f+Z); };
            const auto Ground=[](float S) { return 140.f+305.f*S; };
            const float Bend=Curve(Distance+20.f);
            const float Sweep=Curve(Distance+107.f);
            const auto Road=[Bend,Sweep](float S)
            {
                const float A=1.f-S;
                return 480.f+A*((A<0 ? 137.f : 248.f)*Bend+96.f*A*Sweep);
            };
            constexpr float Far=.098f, Near=400.f/305.f;
            const float Phase=std::fmod(Distance,6.f);
            float A=Far;
            for(int I=45;I>=-2;--I)
            {
                const float Z=float(I)*6.f-Phase;
                const float B=Bound(Scale(Z),Far,Near);
                if(B<=A) continue;
                const float U=Road(A), V=Road(B), Y=Ground(A), H=Ground(B);
                const bool Light=((I+int(Distance/6.f))&1)!=0;
                Band(P,U,Y,324*A,V,H,324*B,Light ? Cream : 0xdd5746);
                Band(P,U,Y,301*A,V,H,301*B,Light ? 0x4a495d : 0x46465a);
                if(Light)
                    for(float Side:{-1.f,1.f})
                        Band(P,U+Side*93*A,Y,4*A,V+Side*93*B,H,4*B,Cream);
                A=B;
            }

            // The next checkpoint is a painted line across all three lanes.
            const float Gate=Scale(NextGate-Distance);
            if(Gate>Far)
            {
                for(int I=-6;I<6;++I)
                    for(int J=0;J<2;++J)
                        P.Rect(Road(Gate)+float(I)*49*Gate,Ground(Gate)-float(J)*10*Gate,
                            49*Gate,10*Gate,((I+J)&1) ? Ink : Cream);
            }
            for(int I=12;I>=0;--I)
            {
                const float Z=float(I)*18.f-std::fmod(Distance,18.f);
                if(Z<-4.f) continue;
                const float S=Scale(Z), Y=Ground(S);
                for(float Side:{-1.f,1.f})
                {
                    const float X=Road(S)+Side*381*S;
                    if(X<50*S || X>960-50*S) continue;
                    if(((I+int(Distance/18.f))%3)==0)
                    {
                        P.Rect(X-6*S,Y-46*S,12*S,46*S,0x794840);
                        P.Tri(X-44*S,Y-32*S,X,Y-148*S,X+44*S,Y-32*S,0x1c5454);
                        P.Tri(X-36*S,Y-62*S,X,Y-162*S,X+8*S,Y-62*S,0x507858);
                    }
                    else
                    {
                        P.Rect(X-5*S,Y-46*S,10*S,46*S,Cream);
                        P.Rect(X-5*S,Y-40*S,10*S,11*S,0xc4443b);
                    }
                }
            }
            for(const auto& Car:Traffic)
            {
                if(Car.Ahead<0.f || Car.Ahead>245.f) continue;
                const float S=Scale(Car.Ahead);
                Coupe(P,Road(S)+183.f*float(Car.Lane)*S,Ground(S),S,Car.Paint,0,false);
            }
            const float X=480+Offset*300;
            if(Turbo>0.f)
                for(float Side:{-1.f,1.f})
                {
                    const float Exhaust=X+Side*41;
                    P.Tri(Exhaust-9,440,Exhaust+9,440,Exhaust,484+9*std::sin(Distance),0x62edff);
                    P.Tri(Exhaust-5,440,Exhaust+5,440,Exhaust,470,Cream);
                }
            else if(Charge>0 || std::abs(Offset)>.87f)
                for(float Side:{-1.f,1.f})
                    for(int I=1;I<=3;++I)
                    {
                        const float F=std::fmod(Distance*.25f+float(I),3.f);
                        P.Disc(X+Side*(41+6*F)-Slide*F*8,438+F*17,8+3*F,4+3*F,0xcdabb0);
                    }
            Coupe(P,X,445,1,Impact>0 ? 0xb04956 : 0xff5132,Slide*7.f,Speed<28);
            P.Rect(X-55,401,110,5,Ink);
            P.Rect(X-55,400,110,2,0xffb249);
            P.Rect(X-6,383,12,4,Cream);

            P.Rect(20,16,154,36,Ink);
            P.Rect(394,16,172,36,Ink);
            P.Rect(758,16,182,36,Ink);
            Number(P,34,21,"",int(Speed*2.237f)," MPH",Cream);
            Number(P,409,21,"TIME ",int(std::ceil(Remaining))," s",Remaining<=6 ? 0xff8e70 : Cream);
            Number(P,770,21,"GATE ",int(std::ceil(NextGate-Distance))," m",Cream);
            P.Rect(20,488,220,37,Ink);
            P.Label(31,494,19,Turbo>0 ? "TURBO" : "DRIFT",Cream);
            P.Rect(104,501,124,11,0x514a63);
            if(Charge>0 || Turbo>0)
                P.Rect(104,501,124*(Turbo>0 ? Turbo/1.55f : Charge),11,Charge>=.99f ? Cream : 0x45d6ea);
            P.Rect(752,488,188,37,Ink);
            Number(P,764,494,"STAGE ",Stage,"",Cream);
            if(Callout>0)
            {
                P.Rect(348,68,264,35,Ink);
                P.Label(363,73,20,Event==1 ? "CONTACT   -4 SEC" : Event==2 ? "CLOSE PASS  +250" :
                    Event==3 ? "OVERTAKE    +100" : "CHECKPOINT  +500",Event==1 ? 0xff8e70 : Cream);
            }
        }
    };

    // Rooftop chase. The moving world is measured in screen pixels.
    // Orange teeth are solid, cyan rails have room underneath for a slide.
    struct FNeon
    {
        enum class EPatrol { Saw, Rover, Rail, Scout };
        static constexpr float FloorY=440.f;
        struct FPatrol
        {
            float X;
            EPatrol Kind;
            unsigned Stars=7;
            bool Active=true;
            // A scout telegraphs a single horizontal shot before it fires.
            float Lock=-1.f;
            float Bolt=-1.f;
            float Burst=0.f;

            float Center(float Clock) const
            {
                if(Kind==EPatrol::Scout) return 308.f+22.f*std::sin(Clock*3.f);
                return Kind==EPatrol::Rail ? 399.f : 418.f;
            }
            float PrizeY(int I) const
            {
                if(Kind==EPatrol::Rail) return 426.f;
                if(Kind==EPatrol::Rover) return 398.f;
                return (Kind==EPatrol::Scout ? 224.f : 329.f)+(I==1 ? 0.f : 24.f);
            }
        };
        struct FRound { float X=-1.f, Y=0.f; };
        FPatrol Guard[4]={{606,EPatrol::Rover},{1062,EPatrol::Saw},
                          {1498,EPatrol::Rail},{1960,EPatrol::Scout}};
        FRound Shots[8]{};
        int Score=0, Hearts=3, Jumps=0, Stars=0, Points=0;
        bool Over=false, Low=false;
        unsigned Order=137;
        float X=176.f, Y=FloorY, Vy=0.f, Run=0.f, Clock=0.f;
        float Fire=0.f, Shield=0.f, Kick=0.f, Flash=0.f, Slide=0.f;

        void Damage()
        {
            if(Shield>0.f || Over) return;
            Shield=1.32f;
            Over=--Hearts==0;
        }

        void Tick(float Seconds, int Held, int Pressed)
        {
            using SpeedArt::Bound;
            if(Over || !(Seconds>0.f)) return;
            const float Dt=Bound(Seconds,0,.05f);
            const int Keys=Held|Pressed;
            Clock+=Dt;
            const float Scroll=Dt*Bound(196.f+Run*.0055f,196,345);
            Run+=Scroll;
            Shield=Bound(Shield-Dt,0,2);
            Fire=Bound(Fire-Dt,0,1);
            Kick=Bound(Kick-Dt,0,1);
            Flash=Bound(Flash-Dt,0,1);
            X=Bound(X+Dt*285.f*(float((Keys&2)!=0)-float((Keys&1)!=0)),82,637);
            if((Pressed&4) && Jumps<2)
            {
                ++Jumps;
                Vy=-654.f;
                Kick=.2f;
            }
            else if((Pressed&8) && Y<FloorY) Vy=745.f;
            Vy+=1690.f*Dt;
            Y+=Vy*Dt;
            if(Y>=FloorY) { Y=FloorY; Vy=0; Jumps=0; }
            if(!(Keys&8) || Y<FloorY) Slide=0.f;
            else if(Pressed&8) Slide=.65f;
            Low=(Keys&8) && Y==FloorY && Slide>0.f;
            if(Low) Slide-=Dt;
            const float Top=Y-(Low ? 23.f : 57.f);
            if((Keys&16) && Fire<=0.f)
                for(auto& Round:Shots)
                    if(Round.X<0)
                    {
                        Round={X+25,Y-(Low ? 12.f : 30.f)};
                        Fire=.182f;
                        break;
                    }
            for(auto& Round:Shots)
                if(Round.X>=0)
                {
                    Round.X+=763.f*Dt;
                    if(Round.X>955) Round.X=-1;
                }
            float Rear=0;
            for(auto& G:Guard)
            {
                G.X-=Scroll;
                if(G.X>Rear) Rear=G.X;
                G.Burst=Bound(G.Burst-Dt,0,1);
                const float D=G.X-X;
                const float Mid=G.Center(Clock);
                if(G.Active && (G.Kind==EPatrol::Rover || G.Kind==EPatrol::Scout))
                {
                    for(auto& Round:Shots)
                        if(Round.X>=0 && std::abs(Round.X-G.X)<34.f && std::abs(Round.Y-Mid)<22.f)
                        {
                            G.Active=false;
                            G.Burst=.32f;
                            Round.X=-1;
                            Points+=G.Kind==EPatrol::Scout ? 200 : 100;
                            break;
                        }
                    if(G.Active && G.Kind==EPatrol::Scout)
                    {
                        if(D<480.f && D>0.f && G.Lock<0.f) G.Lock=.52f;
                        if(G.Lock>0.f)
                        {
                            G.Lock-=Dt;
                            if(G.Lock<=0.f) { G.Bolt=G.X; G.Lock=0.f; }
                        }
                    }
                }
                if(G.Bolt>=0)
                {
                    G.Bolt-=Dt*496.f;
                    if(std::abs(X-G.Bolt)<23 && Top<415 && Y>405)
                    {
                        Damage();
                        G.Bolt=-1;
                    }
                }
                if(G.Active)
                {
                    const float Height=G.Kind==EPatrol::Rail ? 10.f : 20.f;
                    const float Reach=G.Kind==EPatrol::Rail ? 63.f : 39.f;
                    if(std::abs(D)<Reach && Top<Mid+Height && Y>Mid-Height)
                    {
                        Damage();
                        G.Active=false;
                        G.Burst=.28f;
                    }
                }
                if(Over) break;
                for(int I=0;I<3;++I)
                    if((G.Stars&(1u<<I)) && std::abs(D+float(I-1)*56)<24 &&
                        G.PrizeY(I)>Top-12 && G.PrizeY(I)<Y+12)
                    {
                        G.Stars&=~(1u<<I);
                        ++Stars;
                        Points+=25;
                        Flash=.15f;
                    }
            }
            for(auto& G:Guard)
                if(G.X < -96.f)
                {
                    Order=Order*1664525u+1013904223u;
                    Rear+=365.f+float((Order>>8)%111);
                    G=FPatrol{Rear,EPatrol((Order>>22)&3u)};
                }
            Score=Points+int(Run/10.f);
        }

        template<class T>
        void City(T& P) const
        {
            using SpeedArt::Strip;
            P.Rect(0,0,960,540,0x160e3b);
            P.Rect(0,94,960,346,0x291654);
            P.Rect(0,148,960,292,0x542170);
            P.Rect(0,200,960,240,0x922c7d);
            P.Rect(0,247,960,193,0xeb518a);
            for(int I=0;I<45;++I)
            {
                const float U=std::fmod(float(I)*373+960-std::fmod(Run*.016f,960.f),960.f);
                Strip(P,U,8+float((I*53)%165),I%5==0 ? 4.f : 2.f,2,0x9177d3);
            }
            const float Sun=692+13*std::sin(Run*.00043f);
            P.Disc(Sun,172,96,96,0xffb277);
            P.Disc(Sun,172,89,89,0xffdd89);
            for(int I=0;I<7;++I)
                P.Rect(Sun-98,161+float(I)*14,196,2+float(I),I<3 ? 0x542170 : 0x922c7d);
            // Three layers of skyline scroll independently of the roof.
            for(int Layer=0;Layer<3;++Layer)
            {
                const float W=55+float(Layer)*37, Shift=Run*(.058f+float(Layer)*.116f);
                for(int I=0;I<19;++I)
                {
                    const float U=W*float(I)-std::fmod(Shift,W);
                    if(U>=960) break;
                    const unsigned N=unsigned(int(Shift/W)+I);
                    const float Roof=172+float(Layer)*80+float((N*83u+N*N*11u)%94u);
                    const unsigned Color=Layer==0 ? 0x55205e : Layer==1 ? 0x331747 : 0x21133e;
                    Strip(P,U,Roof,W+1,441-Roof,Color);
                    Strip(P,U+10,Roof-12,W*.4f,14,Color);
                    if(Layer==0)
                    {
                        Strip(P,U+16,Roof-53,2,46,Color);
                        Strip(P,U+15,Roof-55,4,4,0xffc391);
                    }
                    if(Layer==2) Strip(P,U+W-10,Roof,4,440-Roof,0x782b7a);
                    for(int K=0;K<4;++K)
                    {
                        const float Window=Roof+8+float(K)*12;
                        if(Window<421)
                            Strip(P,U+8,Window,W*.45f,4,(N+unsigned(K))%4 ? 0x8e417f : 0xf1848c);
                    }
                }
            }
            P.Rect(0,440,960,100,0x100e29);
            P.Rect(0,440,960,5,0x73fff7);
            P.Rect(0,445,960,6,0x315278);
            P.Rect(0,464,960,3,0x844098);
            for(int I=0;I<10;++I)
            {
                const float U=float(I)*112-std::fmod(Run,112.f);
                Strip(P,U,449,104,9,0x292b53);
                Strip(P,U+6,482,96,30,0x201737);
                for(int J=0;J<5;++J)
                    Strip(P,U+14+float(J)*16,488,10,18,0x100e29);
                Strip(P,U+84,522,20,5,0xff5182);
            }
        }

        template<class T>
        void Rider(T& P) const
        {
            constexpr unsigned Dark=0x100e29, Cyan=0x6cfaff, Gold=0xffd785;
            const float Bob=std::sin(Clock*18.f);
            const unsigned Coat=Shield>0.f ? 0xff7796 : 0x3876b7;
            const float H=Y-(Low ? 2.f : 35.f);
            const float Swing=Jumps ? 12.f : Bob*18.f;
            P.Disc(X,444,24,4,0x173853);
            if(Kick>0)
            {
                const float R=1-Kick/.2f;
                P.Line(X-14-R*20,Y+6,X-4,Y+3,3,Cyan);
                P.Line(X+14+R*20,Y+6,X+4,Y+3,3,Cyan);
            }
            for(float Sign:{-1.f,1.f})
            {
                const float Boot=X+Sign*(Low ? 24.f : Swing);
                const float Heel=Y-4-(Low ? 0.f : Jumps ? (Sign+1)*5.f : 5.f-Bob*Sign*5.f);
                P.Line(X,H+9,Boot,Heel,10,Dark);
                P.Line(X,H+9,Boot,Heel,5,0x435484);
                P.Rect(Boot-4,Heel-3,16,6,Dark);
                P.Rect(Boot-4,Heel+2,16,2,Cyan);
            }
            const float Head=Low ? X+13 : X+3;
            const float Brim=Low ? Y-22 : H-19;
            P.Tri(X+10,H+10,X-26,H+16,X,H-6,Dark);
            P.Rect(X-12,H-6,25,19,Dark);
            P.Rect(X-10,H-5,18,15,Coat);
            P.Tri(X-7,H-2,X-52,H-10+4*Bob,X-31,H+3,0xfc3974);
            P.Tri(X-6,H,X-42,H+6-4*Bob,X-13,H-6,0xff9866);
            P.Rect(Head-12,Brim,24,16,Dark);
            P.Rect(Head,Brim+5,13,4,Cyan);
            P.Rect(Head-14,Brim+12,25,5,0xff4b69);
            P.Rect(Head-12,Brim-10,22,12,Dark);
            P.Rect(Head-12,Brim-6,22,4,Gold);
            P.Rect(Head-21,Brim,42,4,Dark);
            const float GunY=Y-(Low ? 12.f : 30.f);
            P.Rect(X+3,GunY-4,28,10,Dark);
            P.Rect(X+12,GunY-4,21,4,Cyan);
            P.Rect(X+6,GunY-1,7,6,Gold);
            if(Fire>.127f) P.Tri(X+33,GunY-7,X+49,GunY,X+33,GunY+6,Gold);
            if(Shield>0)
            {
                P.Line(X-31,Brim-9,X-37,H,3,Cyan);
                P.Line(X-37,H,X-30,Y,3,Cyan);
                P.Line(X+31,Brim-9,X+37,H,3,Cyan);
                P.Line(X+37,H,X+30,Y,3,Cyan);
            }
        }

        template<class T>
        void Draw(T& P) const
        {
            using namespace SpeedArt;
            constexpr unsigned Dark=0x100e29, Gold=0xffdb78, Cyan=0x71fbff, Hot=0xff4264;
            City(P);
            for(const auto& G:Guard)
            {
                const float U=G.X, V=G.Center(Clock);
                if(G.Bolt>=18 && G.Bolt<947)
                {
                    P.Rect(G.Bolt-17,405,29,10,Hot);
                    P.Rect(G.Bolt-17,408,19,4,Gold);
                }
                if(G.Active && U>=52 && U<=908)
                {
                    if(G.Kind==EPatrol::Saw)
                    {
                        for(int I=-1;I<=1;++I)
                        {
                            const float A=U+float(I)*20;
                            P.Tri(A-10,440,A,398,A+10,440,Hot);
                            P.Tri(A-4,430,A,400,A+8,430,Gold);
                        }
                        P.Rect(U-31,431,62,8,Dark);
                        P.Rect(U-29,432,58,4,Hot);
                    }
                    else if(G.Kind==EPatrol::Rail)
                    {
                        P.Rect(U-49,388,98,21,Dark);
                        P.Rect(U-48,389,96,5,Cyan);
                        P.Rect(U-48,406,96,3,Cyan);
                        for(int I=-2;I<=2;++I)
                        {
                            const float A=U+float(I)*17;
                            P.Tri(A-6,396,A+6,396,A,404,Cyan);
                        }
                    }
                    else
                    {
                        const bool Scout=G.Kind==EPatrol::Scout;
                        if(Scout)
                        {
                            P.Line(U-28,V-9,U+27,V-9,5,Dark);
                            P.Rect(U-30,V-15,8,15,Gold);
                            P.Rect(U+22,V-15,8,15,Gold);
                            if(G.Lock>0)
                            {
                                P.Line(U,V+11,U,410,2,Hot);
                                P.Line(U,410,U<X ? U : X,410,2,Gold);
                            }
                        }
                        else
                        {
                            P.Rect(U-28,425,56,14,Dark);
                            for(float F:{-17.f,0.f,17.f}) P.Disc(U+F,432,5,5,0xad5882);
                        }
                        Band(P,U,V-19,15,U,V+12,27,Dark);
                        P.Rect(U-15,V-13,31,21,Hot);
                        P.Rect(U-18,V-9,21,12,Dark);
                        P.Rect(U-16,V-7,11,7,Gold);
                        P.Rect(U+7,V-6,12,10,Dark);
                    }
                }
                if(G.Burst>0 && U>58 && U<902)
                    for(int I=0;I<8;++I)
                    {
                        const float A=float(I)*.785398f, R=48*(1-G.Burst/.32f);
                        P.Rect(U+R*std::cos(A),V+R*std::sin(A),7,6,I%2 ? Hot : Gold);
                    }
                for(int I=0;I<3;++I)
                {
                    const float A=U+float(I-1)*56, B=G.PrizeY(I);
                    if(!(G.Stars&(1u<<I)) || A<12 || A>948) continue;
                    const float W=7+2*std::sin(Clock*6+float(I));
                    P.Tri(A-W,B+6,A,B-11,A+W,B+6,Gold);
                    P.Tri(A-W,B-5,A+W,B-5,A,B+11,Gold);
                    P.Rect(A-2,B-3,4,6,0xfff8d7);
                }
            }
            for(const auto& S:Shots)
                if(S.X>20)
                {
                    P.Rect(S.X-19,S.Y-3,22,6,Cyan);
                    P.Rect(S.X-11,S.Y-2,13,4,0xffffff);
                }
            Rider(P);
            P.Rect(20,14,148,42,Dark);
            for(int I=0;I<3;++I)
            {
                const float A=52+float(I)*42;
                const unsigned Color=I<Hearts ? Hot : 0x4a3456;
                P.Rect(A-12,26,10,11,Color);
                P.Rect(A+2,26,10,11,Color);
                P.Tri(A-14,33,A+14,33,A,47,Color);
            }
            P.Rect(737,14,202,42,Dark);
            Number(P,752,21,"STARS ",Stars,"",Flash>0 ? 0xffffff : Gold);
            for(int I=0;I<2;++I)
                P.Rect(186+float(I)*22,31,16,7,I<2-Jumps ? Cyan : 0x4a3456);
        }
    };
}
