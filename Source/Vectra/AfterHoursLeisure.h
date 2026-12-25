#pragma once

#include <cstdio>

namespace Vectra::AfterHours
{
    namespace Leisure
    {
        // Local shuffle for an explicit new deal. Opening the shelf or
        // repainting a suspended game never changes the deal.
        inline void Shuffle(int* Values,int Count,unsigned Deal)
        {
            for(int I=0;I<Count;++I) Values[I]=I;
            unsigned State=318247u+Deal*137731u;
            for(int I=Count-1;I>0;--I)
            {
                State=State*1664525u+1013904223u;
                const int K=int((State>>8)%unsigned(I+1));
                const int Temp=Values[I];
                Values[I]=Values[K];
                Values[K]=Temp;
            }
        }
    }

    struct FSolitaire
    {
        // Golf solitaire with wraparound ranks. Deck entries 0..34 belong
        // to the seven stacks. The waste starts at 35, leaving 16 draws.
        int Score=0;
        bool Over=false;
        int Deck[52]{},Height[7]{};
        int Column=3,Waste=0,Stock=16,Left=35,Run=0;
        unsigned Deal=0;
        float Refusal=0.f;

        FSolitaire() { NewDeal(); }

        static bool Adjacent(int A,int B)
        {
            const int Delta=(13+A%13-B%13)%13;
            return Delta==1 || Delta==12;
        }
        int Top(int I) const { return Height[I] ? Deck[I*5+Height[I]-1] : -1; }
        bool Legal(int I) const { return Height[I]>0 && Adjacent(Top(I),Waste); }
        bool Playable() const
        {
            for(int I=0;I<7;++I) if(Legal(I)) return true;
            return false;
        }
        void NewDeal()
        {
            Leisure::Shuffle(Deck,52,Deal);
            for(auto& H:Height) H=5;
            // Cut to a playable start. All 52 cards are still unique.
            Waste=Deck[35];
            if(!Playable())
            {
                for(int I=0;I<52;++I)
                {
                    if(!Adjacent(Deck[I],Waste)) continue;
                    const int Temp=Deck[I];
                    Deck[I]=Deck[19];
                    Deck[19]=Temp;
                    break;
                }
            }
            Column=3;
            while(!Legal(Column)) Column=(Column+1)%7;
            Refusal=0.f;
        }

        void Tick(float Seconds,int /*Held*/,int Pressed)
        {
            if(Over || !(Seconds>0.f)) return;
            if(Refusal>0.f) Refusal-=Seconds;
            if((Pressed&4) && Left==35 && Stock==16)
            {
                ++Deal;
                NewDeal();
                return;
            }
            if(Pressed&3)
            {
                Column=(Column+7+((Pressed>>1)&1)-(Pressed&1))%7;
                Refusal=0.f;
            }
            if(Pressed&16)
            {
                if(!Legal(Column)) { Refusal=.65f; return; }
                Waste=Top(Column);
                --Height[Column];
                --Left;
                Score+=100+20*Run;
                ++Run;
                Refusal=0.f;
                if(!Left) Score+=150*Stock;
            }
            else if((Pressed&8) && Stock>0)
            {
                Waste=Deck[52-Stock];
                --Stock;
                Run=0;
                Refusal=0.f;
            }
            Over=!Left || (!Stock && !Playable());
        }

        template<class T>
        static void Pip(T& P,int Suit,float X,float Y,float R,unsigned C)
        {
            if(Suit==0)
            {
                P.Tri(X,Y-R,X-R*.84f,Y,X+R*.84f,Y,C);
                P.Tri(X,Y+R,X-R*.84f,Y,X+R*.84f,Y,C);
            }
            else if(Suit==1)
            {
                P.Disc(X,Y-R*.43f,R*.53f,R*.53f,C);
                P.Disc(X-R*.48f,Y+R*.08f,R*.51f,R*.51f,C);
                P.Disc(X+R*.48f,Y+R*.08f,R*.51f,R*.51f,C);
                P.Tri(X,Y,X-R*.35f,Y+R,X+R*.35f,Y+R,C);
            }
            else
            {
                const float D=Suit==2 ? R : -R;
                P.Disc(X-R*.45f,Y-D*.33f,R*.55f,R*.55f,C);
                P.Disc(X+R*.45f,Y-D*.33f,R*.55f,R*.55f,C);
                P.Tri(X-R*.94f,Y-D*.1f,X+R*.94f,Y-D*.1f,X,Y+D,C);
                if(Suit==3) P.Tri(X,Y,X-R*.36f,Y+R,X+R*.36f,Y+R,C);
            }
        }
        template<class T>
        static void Face(T& P,int Card,float X,float Y,bool Exposed)
        {
            constexpr const char* Ranks[]={"A","2","3","4","5","6","7","8","9","10","J","Q","K"};
            const int Suit=Card/13;
            const unsigned Ink=Suit%2 ? 0x172943 : 0xbb3441;
            P.Rect(X,Y,110,142,0x0a2935);
            P.Rect(X+2,Y+2,106,137,Exposed ? 0xfff9e8 : 0xd8e3cf);
            P.Label(X+11,Y+4,25,Ranks[Card%13],Ink);
            Pip(P,Suit,X+89,Y+18,11,Ink);
            if(Exposed)
            {
                Pip(P,Suit,X+55,Y+82,29,Ink);
                P.Line(X+28,Y+122,X+82,Y+122,2,0xd6c5a2);
            }
        }

        template<class T>
        void Draw(T& P) const
        {
            P.Rect(0,0,960,540,0x0e4244);
            for(int I=0;I<12;++I)
                P.Rect(float(I)*80,0,40,347,0x104849);
            for(int I=0;I<7;++I)
            {
                const float X=35+float(I)*130;
                const float Y=24+float(Height[I]>0 ? Height[I]-1 : 0)*38;
                const bool Chosen=Column==I;
                P.Rect(X,24,110,142,0x103839);
                P.Rect(X+3,27,104,136,0x145053);
                if(Chosen)
                {
                    const unsigned Mark=Refusal>0 ? 0xff8d70 : 0xffdc70;
                    P.Rect(X-6,Y-6,122,154,Mark);
                    P.Tri(X+45,Y+153,X+65,Y+153,X+55,Y+165,Mark);
                }
                for(int J=0;J<Height[I];++J)
                    Face(P,Deck[5*I+J],X,24+float(J)*38,J==Height[I]-1);
                if(!Height[I]) P.Rect(X,24,110,142,0x153b3d);
                if(Legal(I))
                    P.Line(X+24,Y+132,X+86,Y+132,5,0x159373);
            }

            P.Rect(0,347,960,193,0x0b2632);
            P.Rect(0,347,960,3,0xc79c55);
            P.Rect(35,371,110,142,0x163e4d);
            if(Stock)
            {
                P.Rect(35,371,110,142,0xf0cb87);
                P.Rect(39,375,102,134,0x2c486c);
                for(int I=0;I<6;++I)
                {
                    const float X=49+16*float(I);
                    P.Line(X,393,X,491,2,0x51698b);
                }
                Pip(P,0,90,440,38,0xf3c67a);
                Pip(P,0,90,440,29,0x1b3755);
            }
            char Counter[52]{};
            std::snprintf(Counter,sizeof(Counter),"%d",Stock);
            P.Label(Stock>=10 ? 75.f : 82.f,426,25,Counter,0xffedd2);
            Face(P,Waste,193,371,true);
            P.Tri(158,433,158,451,180,442,0xffd572);
            std::snprintf(Counter,sizeof(Counter),"%d LEFT      RUN %d",Left,Run);
            P.Label(354,382,28,Counter,0xffe5ac);
            P.Label(354,432,24,Over ? (Left ? "NO MOVES LEFT" : "TABLE CLEARED") :
                Refusal>0 ? "ONE RANK HIGHER OR LOWER" :
                !Playable() ? "DRAW FROM THE STOCK" : "UP OR DOWN ONE RANK",0xf4f9ec);
            P.Label(354,474,22,Left==35 && Stock==16 ? "UP TO RESHUFFLE" :
                !Stock ? "STOCK EMPTY" : "ACE CONNECTS TO KING AND TWO",0x96daca);
        }
    };

    struct FJigsaw
    {
        int Score=0;
        bool Over=false;
        int Piece[12]{};
        int Cursor=0,Picked=-1,Swaps=0;

        FJigsaw()
        {
            Leisure::Shuffle(Piece,12,4);
            // Every location needs attention, even on the first puzzle.
            for(int I=0;I<12;++I)
            {
                if(Piece[I]!=I) continue;
                const int J=(I+1)%12;
                Piece[I]=Piece[J];
                Piece[J]=I;
            }
        }

        int Matched() const
        {
            int Right=0;
            for(int I=0;I<12;++I) if(Piece[I]==I) ++Right;
            return Right;
        }
        void Tick(float Seconds,int /*Held*/,int Pressed)
        {
            if(Over || !(Seconds>0.f)) return;
            const int DX=((Pressed>>1)&1)-(Pressed&1);
            const int DY=((Pressed>>3)&1)-((Pressed>>2)&1);
            Cursor=(Cursor%4+DX+4)%4+4*((Cursor/4+DY+3)%3);
            if(!(Pressed&16)) return;
            if(Picked<0) { Picked=Cursor; return; }
            if(Picked!=Cursor)
            {
                const int Temp=Piece[Picked];
                Piece[Picked]=Piece[Cursor];
                Piece[Cursor]=Temp;
                if(Swaps<9999) ++Swaps;
                const int Fit=Matched();
                // Score the best partial solution, never repeated swaps.
                if(Score<Fit*100) Score=Fit*100;
                Over=Fit==12;
                if(Over && Swaps<24) Score+=50*(24-Swaps);
            }
            Picked=-1;
        }

        // Draw the same continuous illustration into each individual tile and
        // into the reference. Clipping is done in picture coordinates so the
        // beam, rigging and waves meet even under fractional UI scaling.
        template<class T> struct FTile
        {
            T& P;
            float X,Y,U,V,W,H,K;
            struct FVertex { float A,B; };
            static float Distance(FVertex A,int Edge,float Side)
            {
                const float D=(Edge<2 ? A.A : A.B)-Side;
                return Edge%2 ? -D : D;
            }
            void Rect(float A,float B,float Width,float Height,unsigned RGB)
            {
                const float Right=A+Width<U+W ? A+Width : U+W;
                const float Bottom=B+Height<V+H ? B+Height : V+H;
                if(A<U) A=U;
                if(B<V) B=V;
                if(A<Right && B<Bottom)
                    P.Rect(X+(A-U)*K,Y+(B-V)*K,(Right-A)*K,(Bottom-B)*K,RGB);
            }
            void Tri(float A,float B,float C,float D,float E,float F,unsigned RGB)
            {
                // Convex triangle clipped by four half planes has at most
                // seven vertices. Intersections at an endpoint get emitted once.
                FVertex Poly[2][8]{};
                Poly[0][0]={A,B}; Poly[0][1]={C,D}; Poly[0][2]={E,F};
                const float Sides[]={U,U+W,V,V+H};
                int N=3;
                for(int Edge=0;Edge<4;++Edge)
                {
                    auto* In=Poly[Edge%2];
                    auto* Out=Poly[1-Edge%2];
                    int Count=0;
                    auto Previous=In[N-1];
                    float L=Distance(Previous,Edge,Sides[Edge]);
                    for(int I=0;I<N;++I)
                    {
                        const auto Current=In[I];
                        const float R=Distance(Current,Edge,Sides[Edge]);
                        if((L<0 && R>0) || (L>0 && R<0))
                        {
                            const float Q=L/(L-R);
                            Out[Count++]={Previous.A+(Current.A-Previous.A)*Q,
                                          Previous.B+(Current.B-Previous.B)*Q};
                        }
                        if(R>=0) Out[Count++]=Current;
                        Previous=Current;
                        L=R;
                    }
                    N=Count;
                    if(N<3) return;
                }
                auto* Points=Poly[0];
                for(int I=0;I<N;++I)
                {
                    Points[I].A=X+(Points[I].A-U)*K;
                    Points[I].B=Y+(Points[I].B-V)*K;
                }
                for(int I=1;I+1<N;++I)
                    P.Tri(Points[0].A,Points[0].B,Points[I].A,Points[I].B,
                          Points[I+1].A,Points[I+1].B,RGB);
            }

            void Art()
            {
                // Lantern Point, an original four-by-three postcard.
                constexpr unsigned Midnight=0x132644, Twilight=0x495188;
                constexpr unsigned Brick=0xda5943, Sky=0xffc682, Cream=0xffefbb;
                Rect(0,0,640,480,Twilight);
                Rect(0,0,640,64,0x363f76);
                Rect(0,128,640,64,0x926395);
                Rect(0,192,640,66,0xe99584);
                // Moon and cloud banks.
                Rect(464,48,54,76,Cream);
                Rect(453,59,76,54,Cream);
                Tri(453,59,464,59,464,48,Cream);
                Tri(518,48,518,59,529,59,Cream);
                Tri(453,113,464,124,464,113,Cream);
                Tri(518,113,529,113,518,124,Cream);
                Rect(500,106,98,6,0xdd94ac);
                Rect(547,96,84,5,0xffc5b1);
                for(int I=0;I<10;++I)
                {
                    const float A=19+float(I)*62,B=14+float((I*31)%51);
                    Rect(A-5,B,12,2,0xffefc4);
                    Rect(A,B-5,2,12,0xffefc4);
                }
                Rect(0,102,124,9,0xc795b7);
                Rect(64,89,77,7,0xd6a3bc);
                Tri(198,131,640,146,640,244,0xf5b680);
                Tri(198,131,640,177,640,202,0xffe5a2);
                Tri(0,170,216,265,0,262,0x594979);
                Tri(640,191,349,269,640,264,0x77527b);
                Tri(268,263,377,227,490,264,0xa9617b);
                Tri(640,213,430,263,640,268,Twilight);
                // A pair of distant gulls.
                for(int I=0;I<2;++I)
                {
                    const float A=319+float(I)*61,B=92+float(I)*22;
                    Tri(A-21,B-9,A,B+6,A,B,Midnight);
                    Tri(A+17,B-11,A,B+6,A,B,Midnight);
                }
                // Bay and bands of moonlight.
                Rect(0,259,640,221,0x3386a2);
                Rect(0,293,640,187,0x23708b);
                Rect(0,336,640,144,0x195578);
                Rect(0,390,640,90,0x173e61);
                Rect(0,259,640,4,Sky);
                for(int I=0;I<9;++I)
                {
                    const float A=429+float((I*31)%58),B=269+float(I)*14;
                    Rect(A,B,66+float((I*13)%27),4,I<5 ? Sky : 0xef917a);
                }
                // Windward cliffs.
                Tri(0,226,331,325,0,341,Midnight);
                Tri(0,302,381,411,0,410,0x213457);
                Tri(98,291,327,306,256,259,Midnight);
                Tri(169,253,313,293,83,279,0x385270);
                Tri(0,236,140,294,0,329,0x36536f);
                Tri(77,355,151,298,228,370,0x33446b);
                for(int I=0;I<4;++I)
                {
                    const float A=18+float(I)*34,B=227+float(I)*12;
                    Tri(A-23,B+26,A,B-57+float(I%2)*30,A+22,B+26,Midnight);
                }
                // White tower, red daymark and lantern room.
                Tri(180,146,208,146,161,279,Cream);
                Tri(208,146,161,279,231,279,Cream);
                Tri(203,146,214,279,231,279,0xd8a3a0);
                Rect(175,190,40,34,Brick);
                Rect(207,190,9,34,0xa4414f);
                Rect(187,239,15,40,Midnight);
                Rect(190,164,8,15,Midnight);
                Rect(165,145,62,9,Midnight);
                Rect(175,116,40,29,Midnight);
                Rect(180,119,30,22,0xffbb55);
                Rect(188,119,14,22,0xffffcb);
                Tri(165,116,195,89,226,116,Brick);
                Rect(193,76,4,22,Midnight);
                Rect(221,236,47,43,0xecad91);
                Tri(210,240,243,213,275,240,Brick);
                Rect(235,249,14,14,Midnight);
                // Sloop heading out to the point.
                Rect(419,236,4,122,Midnight);
                Tri(413,246,413,331,348,331,Cream);
                Tri(429,272,429,330,470,330,0xff9363);
                Tri(419,239,419,252,390,239,Brick);
                Tri(334,340,362,365,497,340,Midnight);
                Tri(362,365,471,365,497,340,Midnight);
                Rect(345,345,142,5,Brick);
                Rect(387,368,94,4,0x9fdedb);
                // Foaming waves cross the seams in the foreground.
                Tri(0,378,301,470,0,480,0x127887);
                Tri(189,480,441,403,478,480,0x25828c);
                Tri(395,462,640,376,640,480,0x2c95a0);
                Tri(443,437,640,386,532,406,0xb5e4cc);
                Tri(122,397,333,455,202,410,0x80c7c1);
                Tri(0,430,274,480,0,480,Midnight);
                Tri(256,480,570,447,640,480,Midnight);
            }
        };

        template<class T>
        void Draw(T& P) const
        {
            constexpr unsigned Gold=0xffcb75, Mint=0x89edd6;
            P.Rect(0,0,960,540,0x122236);
            P.Rect(11,17,668,506,0x263a4c);
            for(int I=0;I<12;++I)
            {
                const int Id=Piece[I];
                const float X=Over ? 25+float(I%4)*160 : 16+float(I%4)*166;
                const float Y=Over ? 30+float(I/4)*160 : 24+float(I/4)*166;
                if(!Over)
                {
                    const bool Focus=I==Cursor;
                    const bool Held=I==Picked;
                    if(Focus || Held)
                    {
                        P.Rect(X-4,Y-4,168,168,Held ? Gold : Mint);
                        P.Rect(X-1,Y-1,162,162,0x17263d);
                    }
                }
                FTile<T>{P,X,Y,float(Id%4)*160,float(Id/4)*160,160,160,1}.Art();
                if(Over) continue;
                if(Id==I)
                {
                    P.Tri(X,Y,X+29,Y,X,Y+29,0x0c2e3b);
                    P.Line(X+5,Y+9,X+9,Y+13,3,Mint);
                    P.Line(X+9,Y+13,X+16,Y+5,3,Mint);
                }
                if(I==Picked)
                {
                    P.Tri(X+62,Y+3,X+98,Y+3,X+80,Y+23,0x0c2e3b);
                    P.Tri(X+69,Y+4,X+91,Y+4,X+80,Y+16,Gold);
                }
            }
            P.Label(699,37,24,"LANTERN POINT",0xffe9c6);
            P.Rect(695,84,248,188,0xfee6b2);
            FTile<T>{P,699,88,0,0,640,480,.375f}.Art();
            char Counter[32]{};
            std::snprintf(Counter,sizeof(Counter),"%d / 12 FIT",Matched());
            P.Label(699,303,24,Counter,Mint);
            for(int I=0;I<12;++I)
                P.Rect(699+float(I)*20,343,16,8,Piece[I]==I ? Mint : 0x435065);
            std::snprintf(Counter,sizeof(Counter),"%d SWAPS",Swaps);
            P.Label(699,374,23,Counter,0xfff4da);
            P.Label(699,449,22,Over ? "COMPLETE" : Picked<0 ? "PICK A TILE" :
                Picked==Cursor ? "PUT BACK" : "SWAP TILES",Gold);
        }
    };
}
