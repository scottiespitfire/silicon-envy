#pragma once

#include <cmath>
#include <cstdio>
#include <random>

namespace Vectra::AfterHours
{
    // High Wire. All chips are local to one five-call scorecard.
    struct FHighWire
    {
        static constexpr int Turns=5;
        static constexpr int MaxRisk=3;
        static constexpr float FlipTime=.44f;
        int Score=15;
        bool Over=false;
        int Deck[52]{};
        int Turn=0, Risk=1, Change=0;
        bool Higher=true, Revealed=false;
        float Flip=0.f;
        unsigned Deal=0;

        FHighWire() : FHighWire(std::random_device{}()) {}
        explicit FHighWire(unsigned InitialSeed) : Seed(InitialSeed) { NewDeal(); }
        void NewDeal()
        {
            // An independent random starting seed prevents memorising the first
            // five draws on relaunch. Advance the seed for subsequent hands.
            ++Deal;
            for(int I=0;I<52;++I) Deck[I]=I;
            // Unrestricted Fisher-Yates, including legitimate repeat ranks.
            std::mt19937 Engine(Seed+(Deal-1u)*0x9e3779b9u);
            for(int I=51;I>0;--I)
            {
                const int J=std::uniform_int_distribution<int>(0,I)(Engine);
                const int Temp=Deck[I];
                Deck[I]=Deck[J];
                Deck[J]=Temp;
            }
            Score=15;
            Over=Revealed=false;
            Turn=Change=0;
            Risk=1;
            Flip=0.f;
            Higher=Deck[0]%13<=6;
        }

        struct FOdds { int High=0, Low=0, Equal=0; };
        FOdds Odds() const
        {
            FOdds Counts;
            for(int I=Turn+1;I<52;++I)
            {
                const int Difference=Deck[I]%13-Deck[Turn]%13;
                if(Difference>0) ++Counts.High;
                else if(Difference<0) ++Counts.Low;
                else ++Counts.Equal;
            }
            return Counts;
        }

        void Tick(float Seconds,int /*Held*/,int Pressed)
        {
            if(Over) return;
            if(Flip>0.f)
            {
                Flip-=Seconds;
                if(Flip>0.f) return;
                Flip=0.f;
                Revealed=true;
                const int Difference=Deck[Turn+1]%13-Deck[Turn]%13;
                Change=Difference==0 ? 0 : ((Difference>0)==Higher ? Risk : -Risk);
                Score+=Change;
                Over=Turn+1==Turns;
                return;
            }
            if(Revealed)
            {
                if(Pressed&16)
                {
                    ++Turn;
                    Higher=Deck[Turn]%13<=6;
                    Revealed=false;
                    Change=0;
                    Risk=1;
                }
                return;
            }
            if((Pressed&12)==4) Higher=true;
            if((Pressed&12)==8) Higher=false;
            if((Pressed&3)==1 && Risk>1) --Risk;
            if((Pressed&3)==2 && Risk<MaxRisk) ++Risk;
            if(Pressed&16) Flip=FlipTime;
        }

    private:
        unsigned Seed;
        static constexpr unsigned Paper=0xfff2d4, Gold=0xffce78, Midnight=0x182036;
        static constexpr unsigned Ruby=0xc83f53, Sea=0x8ee7cc;

        template<class T>
        static void Star(T& P,float X,float Y,float R,unsigned Ink)
        {
            P.Tri(X,Y-R,X-R*.28f,Y,X+R*.28f,Y,Ink);
            P.Tri(X,Y+R,X-R*.28f,Y,X+R*.28f,Y,Ink);
            P.Tri(X-R*.77f,Y,X,Y-R*.26f,X,Y+R*.26f,Ink);
            P.Tri(X+R*.77f,Y,X,Y-R*.26f,X,Y+R*.26f,Ink);
        }

        template<class T>
        static void Suit(T& P,int Kind,float X,float Y,float R,float ScaleX,unsigned Ink)
        {
            const float W=R*ScaleX;
            if(Kind==0 || Kind==2)
            {
                const float Side=Kind==0 ? 1.f : -1.f;
                for(float D : {-1.f,1.f})
                    P.Disc(X+.42f*D*W,Y-.32f*Side*R,.56f*W,.55f*R,Ink);
                P.Tri(X-.91f*W,Y-.06f*Side*R,X+.91f*W,Y-.06f*Side*R,X,Y+Side*R,Ink);
            }
            else if(Kind==1)
            {
                P.Tri(X,Y-R,X-.8f*W,Y,X+.8f*W,Y,Ink);
                P.Tri(X,Y+R,X-.8f*W,Y,X+.8f*W,Y,Ink);
            }
            else
            {
                P.Disc(X,Y-.52f*R,.48f*W,.48f*R,Ink);
                for(float D : {-1.f,1.f})
                    P.Disc(X+D*.47f*W,Y+.19f*R,.52f*W,.52f*R,Ink);
            }
            if(Kind>=2) P.Tri(X,Y-.26f*R,X-.42f*W,Y+R,X+.42f*W,Y+R,Ink);
        }

        template<class T>
        static void Court(T& P,int Rank,int Kind,float X,float Y,float S,unsigned Ink)
        {
            // Three profiles, a plume for the jack and a forked beard for the king.
            P.Disc(X,Y,72*S,88,0xf5d9a4);
            P.Disc(X,Y,66*S,82,Ink);
            P.Disc(X-5*S,Y-3,40*S,53,Midnight);
            P.Tri(X-52*S,Y+54,X+5*S,Y-10,X+52*S,Y+54,Midnight);
            P.Disc(X+8*S,Y-9,25*S,34,0xffc891);
            P.Tri(X+20*S,Y-15,X+44*S,Y,X+22*S,Y+3,0xffc891);
            P.Disc(X+21*S,Y-12,3*S,4,Midnight);
            P.Line(X+17*S,Y+8,X+29*S,Y+7,3*S,Ruby);
            P.Disc(X-16*S,Y-14,14*S,28,Midnight);
            if(Rank==9)
            {
                P.Disc(X-4*S,Y-47,38*S,19,0x36a99f);
                P.Line(X-11*S,Y-43,X-40*S,Y-68,4*S,Gold);
                P.Disc(X-40*S,Y-65,10*S,18,Paper);
            }
            else
            {
                for(int I=-1;I<=1;++I)
                {
                    const float A=X+float(I)*24*S;
                    P.Tri(A-14*S,Y-34,A+14*S,Y-34,A+float(I)*6*S,Y-(I==0?72:62),Gold);
                }
                P.Disc(X,Y-48,5*S,6,Ink);
            }
            P.Line(X-39*S,Y-34,X+37*S,Y-34,6*S,Gold);
            if(Rank==11)
            {
                P.Tri(X-7*S,Y-6,X+31*S,Y+16,X+26*S,Y+46,0xffebce);
                P.Tri(X-7*S,Y-6,X+22*S,Y+15,X+8*S,Y+46,0xffebce);
            }
            if(Rank==10) P.Disc(X-10*S,Y+3,5*S,7,Gold);
            P.Tri(X-42*S,Y+48,X+42*S,Y+48,X,Y+80,Gold);
            Suit(P,Kind,X,Y+59,10,S,Ink);
        }

        template<class T>
        static void Card(T& P,int Id,float X,float Y,float S,bool Face)
        {
            // Chamfered edges and a fixed felt shadow make the turn readable at a glance.
            const auto Cut=[&](float W,float H,float Offset,unsigned Ink)
            {
                const float A=X-W*S,B=X+W*S,C=Y-H+Offset,D=Y+H+Offset;
                P.Rect(A,C+10,2*W*S,2*H-20,Ink);
                P.Rect(A+10*S,C,(2*W-20)*S,2*H,Ink);
                P.Tri(A,C+10,A+10*S,C,A+10*S,C+10,Ink);
                P.Tri(B,C+10,B-10*S,C,B-10*S,C+10,Ink);
                P.Tri(A,D-10,A+10*S,D,A+10*S,D-10,Ink);
                P.Tri(B,D-10,B-10*S,D,B-10*S,D-10,Ink);
            };
            Cut(106,149,11,0x112738);
            Cut(106,149,5,0xc5ab88);
            Cut(106,149,0,Paper);
            if(!Face)
            {
                Cut(100,143,0,0x943950);
                Cut(94,137,0,Gold);
                Cut(92,135,0,0x693451);
                for(int I=-3;I<=3;++I)
                    for(int J=-5;J<=5;++J)
                        if((I+J)%2==0)
                            Star(P,X+float(I)*24*S,Y+float(J)*23,8*S,0xbc6465);
                for(float D : {-1.f,1.f})
                {
                    P.Tri(X-85*S,Y,X+85*S,Y,X,Y+121*D,Gold);
                    P.Tri(X-80*S,Y,X+80*S,Y,X,Y+114*D,0x273655);
                    P.Tri(X-59*S,Y,X+59*S,Y,X,Y+94*D,0xab4057);
                    P.Tri(X-52*S,Y,X+52*S,Y,X,Y+87*D,0x703457);
                }
                P.Disc(X,Y,43*S,43,Gold);
                P.Disc(X,Y,39*S,39,Midnight);
                Star(P,X,Y,34*S,Paper);
                P.Disc(X,Y,6*S,6,Gold);
                return;
            }
            const int Kind=Id/13,Rank=Id%13;
            const unsigned Ink=Kind<2 ? Ruby : Midnight;
            static constexpr const char* Names[]={"2","3","4","5","6","7","8","9","10","J","Q","K","A"};
            for(float D : {-1.f,1.f})
            {
                const float U=X+D*78*S,V=Y+D*112;
                if(S>.68f) P.Label(U-(Rank==8?17:10)*S,V-17,32*S,Names[Rank],Ink);
                Suit(P,Kind,U,V-D*33,11,S,Ink);
                Star(P,X-D*78*S,V,10*S,0xd2a865);
            }
            if(Rank==12)
            {
                P.Disc(X,Y,68*S,82,0xf1daad);
                P.Disc(X,Y,63*S,77,Paper);
                Suit(P,Kind,X,Y,55,S,Ink);
                Star(P,X,Y,18*S,Gold);
            }
            else if(Rank>=9) Court(P,Rank,Kind,X,Y,S,Ink);
            else
            {
                const int Count=Rank+2;
                const int Rows=Count<4?2:Count<6?2:Count<8?3:4;
                for(int Row=0;Row<Rows;++Row)
                {
                    const float V=Y-91+182.f*float(Row)/float(Rows-1);
                    if(Count<4) Suit(P,Kind,X,V,24,S,Ink);
                    else for(float D : {-1.f,1.f}) Suit(P,Kind,X+D*39*S,V,18,S,Ink);
                }
                if(Count%2) Suit(P,Kind,X,Y,18,S,Ink);
                if(Count==10) for(float D : {-1.f,1.f}) Suit(P,Kind,X,Y+D*60,18,S,Ink);
            }
        }

    public:
        template<class T> void Draw(T& P) const
        {
            P.Rect(0,0,960,540,0x103541);
            // A striped big top with two suspended strands of lights.
            for(int I=0;I<20;++I)
            {
                const float X=float(I)*48;
                P.Tri(X,0,X+48,0,480,540,0x143d47);
            }
            for(int I=0;I<32;++I)
            {
                const float X=float(I)*30;
                const auto Sag=[](float A){return 12.f+45.f*std::abs(std::sin(A*.006544985f));};
                P.Line(X,Sag(X),X+30,Sag(X+30),2,0xa1845e);
                P.Disc(X+15,Sag(X+15),4,4,I%2?Gold:Sea);
            }
            for(float X : {29.f,273.f,528.f})
            {
                Star(P,X,119,11,Gold);
                Star(P,X,388,11,Gold);
            }
            P.Label(53,65,19,"SHOWING",Paper);
            P.Label(325,65,19,Revealed?"DRAWN":"NEXT CARD",Paper);
            Card(P,Deck[Turn],148,255,1,true);
            const float F=Flip/FlipTime;
            const float Width=std::abs(std::cos(3.14159265f*F));
            Card(P,Deck[Turn+1],402,255,Width<.026f?.026f:Width,Revealed || (Flip>0 && F<.5f));
            P.Rect(548,76,372,344,0x0d2835);
            P.Rect(548,76,372,3,Gold);
            char Text[64]{};
            std::snprintf(Text,sizeof Text,"TURN   %d / 5",Turn+1);
            P.Label(568,95,21,Text,Paper);
            std::snprintf(Text,sizeof Text,"%d CHIPS",Score);
            P.Label(774,95,21,Text,Gold);
            P.Label(568,135,17,Revealed?"ODDS AT CALL":"DRAW ODDS",Sea);
            P.Label(786,135,17,"ACE HIGH",Sea);
            const FOdds Counts=Odds();
            const auto Row=[&](float Y,int Direction,const char* Name,int Count,bool Picked)
            {
                const unsigned Ink=Picked?Midnight:Paper;
                P.Rect(566,Y,336,58,Picked?Sea:0x1e4651);
                if(Direction)
                {
                    const float D=float(Direction);
                    P.Tri(592,Y+27-11*D,580,Y+27+8*D,604,Y+27+8*D,Ink);
                }
                else for(float D : {-4.f,4.f}) P.Rect(582,Y+25+D,20,4,Ink);
                P.Label(617,Y+10,21,Name,Ink);
                std::snprintf(Text,sizeof Text,"%d / %d",Count,51-Turn);
                P.Label(789,Y+10,21,Text,Ink);
                P.Rect(617,Y+42,259,4,Picked?0x5caa9f:0x112e39);
                if(Count) P.Rect(617,Y+42,259*float(Count)/float(51-Turn),4,Picked?Midnight:Gold);
            };
            Row(168,1,"HIGHER",Counts.High,Higher);
            Row(231,0,"TIE PUSH",Counts.Equal,false);
            Row(294,-1,"LOWER",Counts.Low,!Higher);
            P.Label(569,374,19,"RISK",Paper);
            for(int I=0;I<MaxRisk;++I)
            {
                const float X=656+43.f*float(I);
                P.Disc(X,383,17,17,I<Risk?Gold:0x345868);
                P.Disc(X,383,12,12,Midnight);
                if(I<Risk) Star(P,X,383,10,Gold);
            }
            std::snprintf(Text,sizeof Text,"+%d / -%d",Risk,Risk);
            P.Label(791,372,21,Text,Paper);
            P.Rect(0,445,960,95,Midnight);
            P.Rect(0,445,960,3,Gold);
            if(Revealed)
            {
                if(Change) std::snprintf(Text,sizeof Text,"%s    %+d",Change>0?"CORRECT":"MISS",Change);
                else std::snprintf(Text,sizeof Text,"TIE    0");
                P.Label(48,477,26,Text,Paper);
                P.Label(560,477,24,Over?"FIVE TURNS COMPLETE":"SPACE    Next turn",Gold);
            }
            else
            {
                P.Label(48,478,23,Higher?"Calling higher":"Calling lower",Paper);
                P.Label(305,480,19,"Free score chips only",Sea);
                P.Label(560,477,24,Flip>0.f?"Turning card":"SPACE    Reveal",Gold);
            }
        }
    };
}
