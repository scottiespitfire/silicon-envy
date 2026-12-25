#pragma once

#include <cmath>
#include <cstdio>
#include <initializer_list>

// Two standalone cartridges. All motion is driven by the console clock.
// Draw has no side effects, so idle previews cannot take a turn.
namespace Vectra::AfterHours
{
    namespace Water
    {
        inline float Bound(float V, float Lo, float Hi) { return V < Lo ? Lo : V > Hi ? Hi : V; }
        inline int Horizontal(int Keys) { return ((Keys >> 1) & 1) - (Keys & 1); }
        inline bool Near(float X, float Y, float R) { return X*X + Y*Y <= R*R; }

        template<class T>
        void Spark(T& P,float X,float Y,float R,unsigned C)
        {
            P.Tri(X-R,Y,X,Y-R*1.55f,X+R,Y,C);
            P.Tri(X-R,Y,X,Y+R*1.55f,X+R,Y,C);
        }

        template<class T>
        void Gem(T& P,float X,float Y,float R,unsigned Shine,unsigned Shade)
        {
            P.Tri(X-R,Y,X-R*.56f,Y-R*.61f,X+R,Y,Shine);
            P.Tri(X-R*.56f,Y-R*.61f,X+R*.56f,Y-R*.61f,X+R,Y,Shine);
            P.Tri(X-R,Y,X,Y+R,X+R,Y,Shade);
            P.Tri(X-R*.45f,Y,X,Y+R,X+R*.45f,Y,Shine);
        }
    }

    struct FDeep
    {
        int Score=0;
        bool Over=false;
        float X=480.f,Y=78.f,Air=100.f,Time=0.f;
        float Heading=1.f,Ping=0.f,PingX=0.f,PingY=0.f,Shock=0.f;
        int Reef=0,Found=0,Cargo=0,Value=0;
        float Dazed[5]{};
        static constexpr int All=255;
        static constexpr float Surface=78.f;

        struct FPoint { float X,Y; };
        FPoint Treasure(int I) const
        {
            constexpr FPoint Locations[]={{480,184},{240,262},{116,422},{388,450},
                                         {553,328},{710,220},{842,380},{680,456}};
            auto A=Locations[I];
            if(Reef==1) A.X=960.f-A.X;
            if(Reef==2) A.X+=80.f*std::sin(float(I)*1.71f+.5f);
            return A;
        }

        FPoint Jelly(int I) const
        {
            const float Phase=Time*(.75f+float(Reef)*.12f)+float(I)*2.91f;
            return {170.f+float(I)*154.f+123.f*std::sin(Phase),
                    299.f+106.f*std::cos(Phase*1.35f+float(I))};
        }

        void Tick(float Seconds,int Held,int Pressed)
        {
            if(Over || !(Seconds>0.f)) return;
            Time+=Seconds;
            Shock=Water::Bound(Shock-Seconds,0.f,2.f);
            Ping=Water::Bound(Ping-Seconds,0.f,4.f);
            const int DX=Water::Horizontal(Held);
            const int DY=Water::Horizontal(Held>>2);
            if(DX) Heading=float(DX);
            const float Step=Seconds*(DX && DY ? 131.5f : 186.f);
            X=Water::Bound(X+Step*float(DX),44.f,916.f);
            Y=Water::Bound(Y+Step*float(DY),Surface,492.f);

            const bool Pulse=((Pressed|Held)&16) && Ping<=0.f;
            if(Pulse) { Ping=4.f; PingX=X; PingY=Y; }
            for(int I=0;I<5;++I)
            {
                const FPoint J=Jelly(I);
                Dazed[I]=Water::Bound(Dazed[I]-Seconds,0.f,2.f);
                if(Pulse && Water::Near(J.X-X,J.Y-Y,185.f)) Dazed[I]=2.f;
                if(Dazed[I]<=0.f && Shock<=0.f && Water::Near(J.X-X,J.Y+5.f-Y,32.f))
                {
                    Air-=21.f;
                    Shock=1.55f;
                }
            }

            if(Y<=Surface)
            {
                Air=Water::Bound(Air+78.f*Seconds,0.f,100.f);
                // A longer trip is riskier, but earns a greater haul.
                Score+=Value;
                Cargo=Value=0;
                if(Found==All)
                {
                    if(Reef==2) { Over=true; return; }
                    ++Reef;
                    Found=0;
                }
                return;
            }
            Air=Water::Bound(Air-Seconds*(5.3f+.004f*Y+float(Reef)),0.f,100.f);
            if(Air<=0.f) { Over=true; return; }
            for(int I=0;I<8;++I)
            {
                const auto A=Treasure(I);
                if(!(Found&(1<<I)) && Water::Near(A.X-X,A.Y-Y,31.f))
                {
                    Found|=1<<I;
                    Value+=50*(1+int(A.Y/150.f)+Reef)+25*Cargo;
                    ++Cargo;
                }
            }
        }

        template<class T>
        void Draw(T& P) const
        {
            using namespace Water;
            constexpr unsigned Seas[][7]={
                {0x39cddd,0x209cbf,0x157ea9,0x125d92,0x18457a,0x142f59,0x0d1e40},
                {0x59e4bd,0x2bbaa8,0x159888,0x117772,0x0b555d,0x123954,0x12223d},
                {0xf3a7bd,0xc67cb3,0x96509d,0x683e91,0x4e327b,0x30275d,0x1f1946}
            };
            const auto& Sea=Seas[Reef];
            P.Rect(0,0,960,540,0x0c2035);
            for(int I=0;I<7;++I)
                P.Rect(0,64.f+68.f*float(I),960,68,Sea[I]);
            for(int I=0;I<6;++I)
            {
                const float U=110.f+float(I)*139.f+9.f*std::sin(Time*.41f+float(I));
                P.Tri(U,64,U+61,64,U-94,304,Sea[2]);
                P.Tri(U,64,U+61,64,U-45,209,Sea[1]);
                P.Tri(U,64,U+61,64,U-26,150,Sea[0]);
            }
            P.Rect(0,62,960,6,0xabffff);
            for(int I=0;I<15;++I)
            {
                const float U=float(I)*64.f+30.f;
                P.Disc(U,69.f+std::sin(U+Time*3.f)*2,29,3,0xa1f7fd);
                P.Rect(U-9,80+4*std::sin(Time+U),33,2,0x79e1ef);
            }
            // Schools of silver minnows pass behind the wreck.
            for(int I=0;I<10;++I)
            {
                const float U=480+304*std::sin(Time*.32f)+float(I%5)*41-80;
                const float V=149+float(I/5)*30+14*std::sin(float(I)+Time*2);
                const float S=std::cos(Time*.32f);
                P.Disc(U,V,10,3,0x87d2d5);
                P.Tri(U-S*6,V,U-S*15,V-4,U-S*15,V+4,0x70ced1);
            }
            P.Tri(0,266,306,495,0,514,Sea[5]);
            P.Tri(960,282,645,485,960,501,Sea[5]);
            P.Tri(0,325,169,499,0,514,Sea[6]);
            P.Tri(960,345,791,499,960,514,Sea[6]);
            P.Line(312,495,259,346,7,0x132240);
            P.Line(227,404,328,370,5,0x132240);
            P.Tri(270,392,302,461,199,445,0x274169);
            P.Tri(277,394,294,437,351,413,0x274169);
            P.Tri(177,474,394,434,316,521,0x101d38);
            P.Line(174,474,390,434,6,0x31507b);
            for(int I=0;I<5;++I)
                P.Disc(235+float(I)*25,481-float(I)*5,6,6,0x435687);
            P.Rect(0,506,960,34,0x08172d);
            for(int I=0;I<12;++I)
            {
                const float U=40.f+80.f*float(I);
                P.Tri(U-40,508,U+40,508,U+17,480+12*std::sin(U),0x08172d);
                const float K=24.f+12.f*std::sin(U);
                const float V=520.f-K;
                const unsigned C=I%2 ? 0x925996u : 0x258791u;
                P.Line(U,520,U,V-8,6,C);
                P.Line(U,V+13,U-15,V,5,C);
                P.Line(U-15,V,U-15,V-10,5,C);
                P.Line(U,V+19,U+14,V+4,5,C);
                P.Line(U+14,V+4,U+14,V-5,5,C);
            }
            for(int I=0;I<8;++I)
            {
                if(Found&(1<<I)) continue;
                const auto A=Treasure(I);
                const float S=std::sin(Time*3+float(I));
                Gem(P,A.X,A.Y,17,0x092741,0x092741);
                Gem(P,A.X,A.Y,13,0xfff9a3,0xff9f24);
                Spark(P,A.X+12,A.Y-11,3+2*S,0xffffee);
            }
            for(int I=0;I<5;++I)
            {
                const auto J=Jelly(I);
                const bool Still=Dazed[I]>0.f;
                const unsigned C=Still ? 0x6aafcb : 0xff5e9b;
                const unsigned Hi=Still ? 0xaff6ff : 0xffc4cc;
                for(int K=-1;K<=1;++K)
                {
                    const float U=J.X+11*float(K);
                    const float W=Still ? 0.f : 6*std::sin(5*Time+float(K)+float(I));
                    P.Line(U,J.Y+1,U+W,J.Y+13,4,C);
                    P.Line(U+W,J.Y+13,U,J.Y+23,3,Hi);
                }
                P.Disc(J.X,J.Y-4,19,15,C);
                P.Disc(J.X,J.Y+2,20,7,Hi);
                P.Disc(J.X-6,J.Y-11,6,3,Hi);
                if(Still) P.Line(J.X-7,J.Y+1,J.X+7,J.Y+1,3,0x203855);
                else
                {
                    P.Disc(J.X-6,J.Y+1,2,3,0x261542);
                    P.Disc(J.X+6,J.Y+1,2,3,0x261542);
                }
            }
            if(Ping>3.45f)
            {
                const float R=(4.f-Ping)*336.f;
                for(int I=0;I<48;++I)
                {
                    const float A=float(I)*.1309f;
                    const float U=PingX+R*std::cos(A),V=PingY+R*std::sin(A);
                    if(U>3 && U<957 && V>66 && V<537)
                        P.Rect(U-2,V-2,4,4,0xb4ffff);
                }
            }

            // Two short fins, a brass pressure hull and a glass bubble canopy.
            const float H=Heading;
            const unsigned Hull=Shock>1.f ? 0xff625d : 0xffc344;
            P.Tri(X-H*10,Y,X-H*31,Y-16,X-H*31,Y+14,0xf28732);
            P.Line(X-H*34,Y-7,X-H*34,Y+7,4,0xfff3bc);
            P.Disc(X,Y,27,16,0x102342);
            P.Disc(X,Y,25,14,Hull);
            P.Disc(X+H*12,Y-3,13,13,0x1b3053);
            P.Disc(X+H*12,Y-3,10,10,0x49bfe7);
            P.Disc(X+H*14,Y-6,5,4,0xc0ffff);
            P.Rect(X-9,Y+9,18,4,0xe57130);
            P.Line(X-H*5,Y,X-H*15,Y,4,0xa95736);
            for(int I=0;I<3;++I)
            {
                const float Age=std::fmod(Time*1.4f+float(I)/3.f,1.f);
                const float U=X-H*(37+23*Age);
                if(U>4 && U<956 && Y-29*Age>70)
                    P.Disc(U,Y-29*Age,2+Age,2+Age,0x9cecf4);
            }
            const bool Low=Air<28;
            P.Label(16,16,24,Low ? "UP!" : "AIR",Low ? 0xffaf71 : 0xc4fbff);
            P.Rect(82,21,172,15,0x37526c);
            if(Air>0) P.Rect(82,21,1.72f*Air,15,Low ? 0xff9a63 : 0x65e9d2);
            P.Label(282,16,24,"SONAR",0xbcebf4);
            P.Rect(378,21,83,15,0x37526c);
            if(Ping<4.f) P.Rect(378,21,83.f-20.75f*Ping,15,Ping>0.f ? 0x6899c7 : 0xaffffa);
            char Info[40]{};
            std::snprintf(Info,sizeof(Info),"REEF %d   HAUL +%d",Reef+1,Value);
            P.Label(495,16,23,Info,0xffeca4);
            for(int I=0;I<8;++I)
            {
                const bool Got=(Found&(1<<I))!=0;
                Gem(P,788+float(I)*22,27,9,Got ? 0xfff390 : 0x52668a,Got ? 0xffab25 : 0x29415c);
            }
        }
    };

    struct FBass
    {
        enum class EPhase { Aim, Cast, Drift, Bite, Reel, Landed, Escaped };
        int Score=0;
        bool Over=false;
        EPhase Phase=EPhase::Aim;
        int Species=1,Caught=0,Album=0,Points=0,Length=0;
        float Time=0.f,Age=0.f,Aim=548.f,Wait=0.f,Quality=0.f;
        float Tension=.42f,Reeled=0.f,Slack=0.f;
        bool Perfect=false;

        static constexpr const char* SpeciesName(int Kind)
        {
            return Kind==0 ? "BLUEGILL" : Kind==1 ? "LARGEMOUTH" : "PIKE";
        }

        float Spot(int I) const
        {
            return 345.f+float(I)*203.f+std::sin(Time*(.66f+float(I)*.11f)+float(I)*2.45f)*51.f;
        }

        static float LakeY(float U) { return 397.f-(U-260.f)*.145f; }

        void Next(EPhase Destination) { Phase=Destination; Age=0.f; }

        void Tick(float Seconds,int Held,int Pressed)
        {
            if(Over || !(Seconds>0.f)) return;
            Age+=Seconds;
            Time+=Seconds;
            const bool Tap=(Pressed&16)!=0;
            switch(Phase)
            {
            case EPhase::Aim:
                Aim=Water::Bound(Aim+float(Water::Horizontal(Held))*310.f*Seconds,260.f,866.f);
                if(Tap)
                {
                    float Gap=1000.f;
                    for(int I=0;I<3;++I)
                    {
                        const float Distance=std::abs(Spot(I)-Aim);
                        if(Distance<Gap) { Gap=Distance; Species=I; }
                    }
                    Quality=Water::Bound(1.f-Gap/68.f,0.f,1.f);
                    Wait=1.35f+1.55f*(1.f-Quality)+.48f*std::sin(Time*2.14f);
                    Next(EPhase::Cast);
                }
                break;
            case EPhase::Cast:
                if(Age>=.54f) Next(EPhase::Drift);
                break;
            case EPhase::Drift:
                if(Tap) Next(EPhase::Aim);
                else if(Age>=Wait) Next(EPhase::Bite);
                break;
            case EPhase::Bite:
                if(Tap)
                {
                    Perfect=Age<.36f;
                    Tension=.42f;
                    Reeled=Slack=0.f;
                    Next(EPhase::Reel);
                }
                else if(Age>=1.25f-.14f*float(Species)) Next(EPhase::Escaped);
                break;
            case EPhase::Reel:
            {
                const float Kind=float(Species);
                const bool Pull=(Held&16)!=0;
                // Surges pull against the line even while the player gives slack.
                const float Surge=std::sin(Age*(3.1f+Kind)+Kind)*(.14f+.13f*Kind);
                Tension=Water::Bound(Tension+Seconds*(Surge+(Pull ? .46f+.09f*Kind : -.52f)),0.f,1.f);
                Slack=Tension<=.06f ? Slack+Seconds : 0.f;
                if(Tension>=1.f || Slack>.95f) { Next(EPhase::Escaped); break; }
                if(Tension>=.22f && Tension<=.79f)
                    Reeled+=Seconds*(Pull ? .58f : .18f)/(1.f+.32f*Kind);
                if(Reeled>=1.f)
                {
                    Reeled=1.f;
                    Length=15+Species*19+int(14*Quality)+(Perfect ? 4 : 0);
                    Points=Length*3+((Album&(1<<Species)) ? 0 : 100);
                    Album|=1<<Species;
                    Score+=Points;
                    ++Caught;
                    Next(EPhase::Landed);
                }
                break;
            }
            case EPhase::Landed:
                if(Age>=2.5f || (Tap && Age>.5f))
                {
                    if(Caught>=5) Over=true;
                    else Next(EPhase::Aim);
                }
                break;
            case EPhase::Escaped:
                if(Age>=1.35f || (Tap && Age>.3f)) Next(EPhase::Aim);
                break;
            }
        }

        template<class T>
        static void Fish(T& P,int Kind,float X,float Y,float Scale)
        {
            constexpr unsigned Backs[]={0x418ca4,0x577f4d,0x29726b};
            constexpr unsigned Sides[]={0xf6a44a,0xb6ca65,0x8db878};
            const unsigned Back=Backs[Kind],Side=Sides[Kind];
            const float A=(34.f+13.f*float(Kind))*Scale,B=(24.f-5.f*float(Kind))*Scale;
            P.Tri(X+A*.5f,Y,X+A*1.48f,Y-B*.86f,X+A*1.36f,Y+B*.83f,Back);
            P.Tri(X-A*.59f,Y-B*.44f,X+A*.18f,Y-B*1.5f,X+A*.74f,Y-B*.44f,Back);
            P.Disc(X,Y,A,B,Back);
            P.Disc(X,Y+B*.26f,A*.96f,B*.73f,Side);
            P.Disc(X-A*.17f,Y+B*.58f,A*.68f,B*.34f,0xffde99);
            P.Tri(X-A*.31f,Y+B*.12f,X+A*.26f,Y+B*.54f,X+A*.01f,Y-B*.23f,Back);
            P.Disc(X-A*.62f,Y-B*.18f,4*Scale,4*Scale,0xfff6cf);
            P.Disc(X-A*.65f,Y-B*.18f,2.25f*Scale,2.25f*Scale,0x202439);
            if(Kind==0) P.Disc(X-A*.35f,Y-B*.21f,4*Scale,5*Scale,0x162941);
            if(Kind==1) P.Line(X-A*.21f,Y,X+A*.9f,Y,3*Scale,0x305746);
            if(Kind==2)
                for(int I=0;I<5;++I)
                    P.Disc(X+A*(.14f*float(I)+.19f),Y-B*.16f,2*Scale,2*Scale,0xffdf82);
        }

        template<class T>
        void Draw(T& P) const
        {
            // Dusk at the mill pond. Reflections ripple around three feeding lanes.
            P.Rect(0,0,960,540,0x493f72);
            constexpr unsigned Sky[]={0x956289,0xbf7488,0xd78081,0xf49878,0xffae74,0xffcc80};
            constexpr unsigned Lake[]={0xbd7a83,0x956d87,0x786389,0x665e86,0x4f557a,0x414c72,0x304468,0x27395d};
            for(int I=0;I<6;++I) P.Rect(0,54.f+22*float(I),960,22,Sky[I]);
            P.Disc(648,137,52,52,0xffe395);
            P.Disc(648,137,41,41,0xfff7bb);
            P.Rect(538,118,109,4,0xffd286);
            P.Rect(671,147,95,3,0xffe0a1);
            for(int I=0;I<5;++I)
            {
                const float U=220.f+36*float(I),V=97.f+15*std::sin(float(I));
                const float Wing=V-5*std::sin(Time*3+float(I));
                P.Line(U-8,Wing,U,V,2,0x41345d);
                P.Line(U,V,U+8,Wing,2,0x41345d);
            }
            P.Tri(0,91,424,186,0,186,0x945978);
            P.Tri(0,186,310,131,554,186,0x9c5d78);
            P.Tri(960,83,581,186,960,186,0x995575);
            P.Tri(960,114,725,186,960,186,0x65466c);
            P.Tri(0,116,374,186,0,186,0x714969);
            for(int I=0;I<8;++I) P.Rect(0,180.f+45*float(I),960,45,Lake[I]);
            for(int I=0;I<37;++I)
            {
                const float U=18+25.5f*float(I);
                const float Scale=1.f+.47f*std::sin(U);
                const float Top=174.f-(9.f+.00046f*(U-541)*(U-541))*Scale*.77f;
                P.Tri(U-16,181,U,Top,U+16,181,0x393758);
                P.Tri(U-12,181,U,203-(Top-145)*.24f,U+12,181,0x845875);
            }
            // A lit boathouse across the water.
            P.Rect(126,145,68,36,0x433054);
            P.Tri(113,148,160,118,208,148,0x28294b);
            P.Rect(174,122,9,20,0x28294b);
            P.Rect(103,177,117,5,0x2a2b44);
            for(int I=0;I<3;++I)
            {
                const float U=133+21*float(I);
                P.Rect(U,153,12,13,0xffca78);
                P.Rect(U,194+3*std::sin(Time+U),14,3,0xffb16a);
            }
            for(int I=0;I<18;++I)
            {
                const float V=190+11*float(I);
                const float W=50+32*std::sin(V*.44f+Time);
                P.Rect(651+std::sin(V)*24-W*.5f,V,W,3,I<9 ? 0xffd183 : 0xd28a86);
            }
            for(int I=0;I<28;++I)
            {
                const float U=43+float((I*239)%859), V=202+float((I*91)%244);
                P.Rect(U+6*std::sin(Time+U),V,18+float(I%5)*4,2,0x9583a1);
            }

            // Planked pier, angler and bent rod.
            constexpr unsigned Ink=0x19253e;
            P.Rect(0,355,185,26,Ink);
            for(int I=0;I<6;++I) P.Rect(30*float(I),351,28,8,0xbb7462);
            for(const float U : {39.f,147.f})
            {
                P.Rect(U,342,18,93,Ink);
                P.Rect(U+2,342,15,4,0xed996e);
                P.Rect(U-4,437,29,4,0x171f3a);
            }
            P.Line(136,331,151,352,15,Ink);
            P.Line(144,320,174,351,12,0x303449);
            P.Line(133,323,148,279,29,Ink);
            P.Line(133,319,144,284,20,0xd2694f);
            P.Disc(148,265,14,16,Ink);
            P.Disc(148,254,16,9,Ink);
            P.Rect(128,254,47,5,Ink);
            P.Rect(138,250,20,3,0xd2694f);
            P.Line(144,286,171,300,9,Ink);
            P.Line(171,300,190,280,8,Ink);
            const bool Cast=Phase==EPhase::Cast;
            const bool Fight=Phase==EPhase::Reel;
            const bool Bite=Phase==EPhase::Bite;
            const bool Aiming=Phase==EPhase::Aim;
            const float RodY=Fight ? 194+35*Tension : 182;
            P.Line(171,302,224,216,5,Ink);
            P.Line(224,216,250,RodY,4,Ink);
            P.Disc(183,296,8,8,0xc37a63);
            P.Disc(183,296,5,5,Ink);
            for(int I=0;I<3;++I)
            {
                const float U=Spot(I),V=LakeY(U);
                const float R=27+9*std::sin(Time*2+float(I));
                P.Disc(U,V,R,8,0xefbb9f);
                P.Disc(U,V,R-4,6,0x645880);
                P.Disc(U+6,V-1,12,3,0xe99689);
                if(Aiming) Fish(P,I,U,V+40,.63f);
            }
            float U=Aim,V=LakeY(U);
            if(Aiming)
            {
                P.Tri(U-12,V-32,U+12,V-32,U,V-14,0xfff3a4);
                P.Line(U-5,V,U+5,V,3,Ink);
                P.Line(U,V-5,U,V+5,3,Ink);
            }
            if(Cast || Phase==EPhase::Drift || Bite || Fight)
            {
                if(Cast)
                {
                    const float F=Age/.54f;
                    U=250+(Aim-250)*F;
                    V=RodY+(V-RodY)*F-364*F*(1-F);
                }
                else if(Fight)
                {
                    U=Aim+(219-Aim)*Reeled;
                    V=LakeY(U)+std::sin(Age*7)*18;
                    Fish(P,Species,U,V,1.f);
                }
                else V+=Bite ? 18.f : std::sin(Time*5)*3.f;
                P.Line(250,RodY,U,V,2,0xfff5c1);
                if(!Fight)
                {
                    P.Disc(U,V,8,11,0xffefe0);
                    P.Disc(U,V-4,8,7,0xe74042);
                    P.Line(U,V-19,U,V-8,3,0xfff3ae);
                }
                if(Bite)
                {
                    P.Disc(U,V-66,22,22,Ink);
                    P.Line(U,V-80,U,V-65,6,0xffed9d);
                    P.Disc(U,V-56,3,3,0xffed9d);
                }
            }
            if(Phase==EPhase::Landed)
            {
                P.Disc(499,327,149,90,0x202e4b);
                P.Disc(499,327,144,85,0x38506b);
                Fish(P,Species,481,327,1.89f);
                Water::Spark(P,416,278,7,0xffeb8c);
                Water::Spark(P,563,382,5,0xffeb8c);
            }

            P.Rect(0,0,960,54,Ink);
            for(int I=0;I<3;++I)
            {
                const float X=23+float(I)*235;
                const bool Seen=(Album&(1<<I))!=0;
                Water::Spark(P,X,27,7,Seen ? 0xffdb72 : 0x6c7f9a);
                P.Label(X+18,13,23,SpeciesName(I),Seen ? 0xffe79e : 0xf4ecda);
            }
            char Status[72]{};
            std::snprintf(Status,sizeof(Status),"FISH %d / 5",Caught);
            P.Label(762,13,23,Status,0xffdf96);
            P.Rect(0,461,960,79,Ink);
            if(Fight)
            {
                P.Label(25,485,24,Tension<.22f ? "REEL" : Tension>.79f ? "EASE OFF" : "TENSION",0xffdeb1);
                P.Rect(189,490,390,15,0xbc6271);
                P.Rect(189+.22f*390,490,.57f*390,15,0x57ccac);
                P.Tri(274,507,264,518,284,518,0xbbffff);
                P.Tri(497,507,487,518,507,518,0xbbffff);
                P.Rect(185+390*Tension,482,8,31,0xfff7d7);
                P.Label(622,485,24,"CATCH",0xffdeb1);
                P.Rect(734,490,197,15,0x455575);
                if(Reeled>0.f) P.Rect(734,490,197*Reeled,15,0xffde82);
            }
            else if(Phase==EPhase::Landed)
            {
                std::snprintf(Status,sizeof(Status),"%s    %d cm    +%d    %s",SpeciesName(Species),
                              Length,Points,Perfect ? "CLEAN HOOK" : "LANDED");
                P.Label(56,483,26,Status,0xffe49d);
            }
            else
            {
                const char* Cue=Aiming ? "AIM FOR THE RIPPLES" : Cast ? "CASTING" :
                    Bite ? "BITE!   HOOK NOW" : Phase==EPhase::Drift ? "WATCH THE FLOAT" : "GOT AWAY";
                P.Label(56,483,26,Cue,Bite ? 0xffde78 : 0xffebd6);
            }
        }
    };
}
