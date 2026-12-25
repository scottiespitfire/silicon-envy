#pragma once
#include <cstdio>

namespace Vectra::AfterHours
{
    struct FChess
    {
        // a8 is 0. Positive pieces belong to the player.
        struct FPosition
        {
            int B[64]={-4,-2,-3,-5,-6,-3,-2,-4,-1,-1,-1,-1,-1,-1,-1,-1,
                0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
                0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
                1,1,1,1,1,1,1,1,4,2,3,5,6,3,2,4};
            int Rights=15, Pass=-1, Quiet=0;
            static int Mag(int X) { return X<0 ? -X : X; }
            static int Sign(int X) { return (X>0)-(X<0); }
            static int RightFor(int I) { return I==0?1:I==7?2:I==56?4:I==63?8:0; }
            bool Attacks(int A,int D) const
            {
                if (A==D || !B[A]) return false;
                const int X=D%8-A%8,Y=D/8-A/8,U=Mag(X),V=Mag(Y),Piece=Mag(B[A]);
                if (Piece==1) return U==1 && Y==-Sign(B[A]);
                if (Piece==2) return U*V==2;
                if (Piece==6) return U<=1 && V<=1;
                if (!((Piece!=4 && U==V) || (Piece!=3 && U*V==0))) return false;
                const int Step=Sign(X)+8*Sign(Y);
                for (int I=A+Step;I!=D;I+=Step) if (B[I]) return false;
                return true;
            }
            bool Threat(int D,int Enemy) const
            {
                for(int I=0;I<64;++I) if (B[I]*Enemy>0 && Attacks(I,D)) return true;
                return false;
            }
            bool InCheck(int Side) const
            {
                for (int I=0;I<64;++I) if (B[I]==6*Side) return Threat(I,-Side);
                return true;
            }
            bool Try(int A,int D,int Side,FPosition& Out,int Crown=5) const
            {
                if (A<0 || A>=64 || D<0 || D>=64 || B[A]*Side<=0 || B[D]*Side>0 || Mag(B[D])==6) return false;
                const int Piece=Mag(B[A]), Delta=D-A;
                int Remove=-1,Rook=-1,Landing=-1,Target=-1;
                if (Piece==1)
                {
                    const int Step=-8*Side;
                    if (D%8==A%8)
                    {
                        if (B[D]) return false;
                        if (Delta==2*Step && A/8==(Side==1?6:1) && !B[A+Step]) Target=A+Step;
                        else if (Delta!=Step) return false;
                    }
                    else
                    {
                        if (!Attacks(A,D)) return false;
                        if (!B[D])
                        {
                            if (D!=Pass || B[D-Step]!=-Side) return false;
                            Remove=D-Step;
                        }
                    }
                }
                else if (Piece==6 && A==(Side==1?60:4) && Mag(Delta)==2)
                {
                    const int Dir=Sign(Delta);
                    Rook=A+(Dir<0?-4:3);
                    Landing=A+Dir;
                    if (!(Rights&RightFor(Rook)) || B[Rook]!=4*Side || B[D] || B[Landing] ||
                        (Dir<0 && B[A-3]) || InCheck(Side) || Threat(Landing,-Side)) return false;
                }
                else if (!Attacks(A,D)) return false;
                Out=*this;
                Out.B[D]=Piece==1 && (D<8 || D>=56) ? Crown*Side : B[A];
                Out.B[A]=0;
                if(Remove>=0) Out.B[Remove]=0;
                if(Rook>=0) { Out.B[Landing]=B[Rook]; Out.B[Rook]=0; }
                Out.Pass=Target;
                Out.Rights&=~(RightFor(A)|RightFor(D));
                if (Piece==6) Out.Rights&=Side==1?3:12;
                Out.Quiet=Piece==1 || B[D] ? 0 : Quiet+1;
                return !Out.InCheck(Side);
            }
            bool HasMove(int Side) const
            {
                FPosition Next;
                for (int A=0;A<64;++A) if (B[A]*Side>0)
                    for (int D=0;D<64;++D) if (Try(A,D,Side,Next)) return true;
                return false;
            }
            bool Dead() const
            {
                int Minor=0, Knights=0, BishopColors=0;
                for (int I=0;I<64;++I)
                {
                    const int V=Mag(B[I]);
                    if (!V || V==6) continue;
                    if (V==1 || V>=4) return false;
                    ++Minor;
                    if (V==2) ++Knights;
                    else BishopColors|=1<<((I+I/8)%2);
                }
                return Minor<=1 || (!Knights && BishopColors!=3);
            }
        };
        // Store exact positions since the last capture or pawn advance.
        // Include en passant only when a legal capture actually exists.
        struct FRepeat
        {
            unsigned char Packed[32]{};
            int Castle=0, EnPassant=-1, Side=1;
            bool operator==(const FRepeat&) const = default;
            explicit FRepeat(const FPosition& Pos,int NextSide)
                : Castle(Pos.Rights),Side(NextSide)
            {
                for(int I=0;I<32;++I)
                    Packed[I]=static_cast<unsigned char>(Pos.B[2*I]+6+16*(Pos.B[2*I+1]+6));
                if (Pos.Pass<0) return;
                FPosition Test;
                for (int A=0;A<64;++A)
                    if (Pos.B[A]==Side && Pos.Try(A,Pos.Pass,Side,Test)) EnPassant=Pos.Pass;
            }
            FRepeat()=default;
        };
        FPosition Board{};
        FRepeat History[101]={FRepeat(Board,1)};
        int HistoryCount=1;
        int Score=0, Cursor=52, From=-1, Last=-1, Start=-1, Promote=0, Result=0;
        bool Over=false;
        float Wait=0.f;
        static constexpr int Value[]={0,1,3,3,5,9,50};
        void Play(int A,int D,int Side,const FPosition& Next)
        {
            if (Side==1)
            {
                Score+=Value[FPosition::Mag(Board.B[D])]*100;
                if (Board.B[A]==1 && D==Board.Pass) Score+=100;
            }
            Board=Next;
            Start=A; Last=D; From=-1; Promote=0;
            if (!Board.HasMove(-Side))
            {
                Result=Board.InCheck(-Side)?Side:0;
                Over=true;
                if (Result==1) Score+=2000;
            }
            else
            {
                if (Board.Quiet==0) HistoryCount=0;
                const FRepeat Key(Board,-Side);
                int Prior=0;
                for (int I=0;I<HistoryCount;++I) if (History[I]==Key) ++Prior;
                Over=Board.Dead() || Board.Quiet>=100 || Prior>=2;
                if (!Over) History[HistoryCount++]=Key;
            }
            Wait=(Side==1 && !Over) ? .45f : 0.f;
        }
        void Reply()
        {
            FPosition Next,Best;
            int Highest=-100000,Source=-1,Destination=-1;
            for (int A=0;A<64;++A) if (Board.B[A]<0)
                for (int D=0;D<64;++D) if (Board.Try(A,D,-1,Next))
                {
                    const bool Check=Next.InCheck(1);
                    const int Danger=Next.Threat(D,1)?Value[-Next.B[D]]:0;
                    const int Gain=Value[Board.B[D]]+(Board.B[A]==-1 && D==Board.Pass ? 1:0);
                    const int Center=14-FPosition::Mag(2*(D%8)-7)-FPosition::Mag(2*(D/8)-7);
                    int Rank=100*Gain-85*Danger+Center+(Check?18:0);
                    if (Board.B[A]==-1 && D>=56) Rank+=800;
                    if (Board.B[A]==-6 && FPosition::Mag(D-A)==2) Rank+=16;
                    if (Check && !Next.HasMove(1)) Rank=9999;
                    if (Rank>Highest) { Highest=Rank; Best=Next; Source=A; Destination=D; }
                }
            if (Source>=0) Play(Source,Destination,-1,Best);
        }
        void Tick(float Seconds,int,int Pressed)
        {
            if (Over || !(Seconds>0.f)) return;
            if (Wait>0.f) { Wait-=Seconds; if (Wait<=0.f) Reply(); return; }
            const int DX=((Pressed&2)!=0)-((Pressed&1)!=0),DY=((Pressed&8)!=0)-((Pressed&4)!=0);
            if (Promote) Promote=2+(Promote-2+4-DX-DY)%4;
            else Cursor=(Cursor/8+8+DY)%8*8+(Cursor%8+8+DX)%8;
            if (!(Pressed&16)) return;
            if (Board.B[Cursor]>0) { From=From==Cursor?-1:Cursor; return; }
            FPosition Next;
            if (!Board.Try(From,Cursor,1,Next,Promote?Promote:5)) return;
            if (!Promote && Board.B[From]==1 && Cursor<8) { Promote=5; return; }
            Play(From,Cursor,1,Next);
        }
        template<class T> void Draw(T& P) const
        {
            constexpr unsigned Dark=0x122B37,Paper=0xFFF6DF,Mint=0xAEF7B9,Gold=0xFDC65A;
            P.Rect(0,0,960,540,Dark);
            P.Rect(25,25,490,490,0x8DA6A2);
            FPosition Temp;
            for (int I=0;I<64;++I)
            {
                const float X=30.f+60.f*float(I%8),Y=30.f+60.f*float(I/8);
                const bool Focus=I==Cursor;
                P.Rect(X,Y,60,60,Focus ? Gold : I==From ? Mint : (I==Last || I==Start) ? 0xCA946D :
                    ((I/8+I)%2 ? 0x5B8C87 : 0xDDD4B6));
                if (Board.B[I])
                {
                    const unsigned Ink=Board.B[I]>0 ? Dark : Paper, Fill=Board.B[I]>0 ? Paper : Dark;
                    const int Kind=FPosition::Mag(Board.B[I]);
                    const float Radius=Kind==1?15.f:19.f;
                    P.Rect(X+11,Y+45,38,6,Ink);
                    P.Rect(X+13,Y+45,34,4,Fill);
                    P.Disc(X+30,Y+31,Radius+2,Radius+2,Ink);
                    P.Disc(X+30,Y+31,Radius,Radius,Fill);
                    if (Kind==6)
                    {
                        P.Rect(X+27,Y+4,6,14,Fill);
                        P.Rect(X+23,Y+8,14,5,Fill);
                    }
                    if (Kind==5)
                        for (int J=-1;J<=1;++J)
                        {
                            const float Peak=X+30.f+13.f*float(J);
                            P.Disc(Peak,Y+8,3,3,Fill);
                            P.Rect(Peak-2,Y+8,4,12,Fill);
                        }
                    if (Kind==4)
                        for(int J=0;J<3;++J) P.Rect(X+15.f+float(J)*12.f,Y+8,7,12,Fill);
                    if (Kind==3) P.Disc(X+30,Y+9,5,5,Fill);
                    if (Kind==2) P.Rect(X+14,Y+8,10,10,Fill);
                    char Letter[2]={" PNBRQK"[Kind],0};
                    P.Label(X+22,Y+17,26,Letter,Ink);
                }
                if (From>=0 && Board.Try(From,I,1,Temp))
                {
                    if (!Board.B[I]) P.Disc(X+30,Y+30,7,7,Dark);
                    else P.Rect(X+5,Y+51,50,6,0xF45442);
                }
                if (Focus)
                {
                    P.Rect(X+2,Y+2,56,3,Dark); P.Rect(X+2,Y+55,56,3,Dark);
                    P.Rect(X+2,Y+2,3,56,Dark); P.Rect(X+55,Y+2,3,56,Dark);
                }
            }
            P.Label(560,53,21,"WHITE  /  YOU",Mint);
            const char* Title=Over ? (Result==1?"You win":Result==-1?"Black wins":"Draw") :
                Wait>0.f?"Thinking...":Promote?"Promote pawn":Board.InCheck(1)?"Check!":From>=0?"Move piece":"Your move";
            P.Label(556,89,38,Title,Paper);
            P.Rect(560,157,344,2,0x547D83);
            if (Promote)
            {
                constexpr const char* Names[]={"Knight","Bishop","Rook","Queen"};
                P.Label(560,195,30,Names[Promote-2],Gold);
                P.Label(560,252,21,"Arrows choose a piece",Paper);
            }
            else
            {
                P.Label(560,185,23,"K  King     Q  Queen",Paper);
                P.Label(560,227,23,"R  Rook     B  Bishop",Paper);
                P.Label(560,269,23,"N  Knight   P  Pawn",Paper);
            }
            if (Last>=0)
            {
                char Note[32];
                std::snprintf(Note,sizeof(Note),"Last move    %c%d - %c%d",'a'+Start%8,8-Start/8,'a'+Last%8,8-Last/8);
                P.Label(560,352,22,Note,Gold);
            }
            P.Label(560,429,21,"Dots show legal moves.",Mint);
            P.Label(560,466,21,"Red bars mark captures.",Mint);
        }
    };

    struct FDominoes
    {
        struct FTile { int A=0,B=0; };
        FTile Stack[28]{},Line[28]{},Hand[2][28]{};
        int Count[2]={7,7}, Stock=14, Size=0, Cursor=0, End=0, Passes=0, Score=0, Result=0;
        float Wait=0.f, Alert=0.f;
        bool Over=false;

        unsigned DealSeed=76319u;
        FDominoes() : FDominoes(76319u) {}
        explicit FDominoes(unsigned Seed) : DealSeed(Seed)
        {
            int N=0;
            for(int A=0;A<=6;++A) for (int B=A;B<=6;++B) Stack[N++]={A,B};
            for(int I=27;I>0;--I)
            {
                Seed=Seed*1664525u+1013904223u;
                const int J=int((Seed>>8)%unsigned(I+1));
                const FTile Temp=Stack[I]; Stack[I]=Stack[J]; Stack[J]=Temp;
            }
            for(int I=0;I<14;++I) Hand[I%2][I/2]=Stack[14+I];
        }
        void NewDeal() { *this=FDominoes(DealSeed+1u); }
        bool Fits(FTile Tile,int Edge) const
        {
            if(!Size) return true;
            const int Want=Edge?Line[Size-1].B:Line[0].A;
            return Tile.A==Want || Tile.B==Want;
        }
        bool Can(int Side) const
        {
            for(int I=0;I<Count[Side];++I) if(Fits(Hand[Side][I],0) || Fits(Hand[Side][I],1)) return true;
            return false;
        }
        int Pips(int Side) const
        {
            int Sum=0;
            for(int I=0;I<Count[Side];++I) Sum+=Hand[Side][I].A+Hand[Side][I].B;
            return Sum;
        }
        void Finish(int Side)
        {
            if (!Count[Side] || Passes==2)
            {
                Over=true;
                Result=!Count[Side] ? (Side==0?1:-1) : (Pips(1)>Pips(0))-(Pips(1)<Pips(0));
                if (Result>0) Score+=100+Pips(1)*5;
            }
            Wait=Side==0 && !Over ? .6f : 0.f;
            if (Cursor>=Count[0]) Cursor=0;
        }
        void Turn(int Side,int Index,int Edge)
        {
            if (!Can(Side))
            {
                if (Stock)
                {
                    Hand[Side][Count[Side]++]=Stack[--Stock];
                    Passes=0;
                    if (Side==1) Wait=.35f;
                    else Cursor=Count[Side]-1;
                    return;
                }
                ++Passes;
                Finish(Side);
                return;
            }
            FTile Tile=Hand[Side][Index];
            if (!Fits(Tile,Edge)) { Alert=.75f; return; }
            if(Size && (Edge ? Tile.A!=Line[Size-1].B : Tile.B!=Line[0].A)) Tile={Tile.B,Tile.A};
            if(!Edge) for(int I=Size;I>0;--I) Line[I]=Line[I-1];
            Line[Edge?Size:0]=Tile;
            ++Size;
            --Count[Side];
            for(int I=Index;I<Count[Side];++I) Hand[Side][I]=Hand[Side][I+1];
            if (!Side) Score+=10+Tile.A+Tile.B;
            Passes=0; Alert=0.f;
            Finish(Side);
        }
        void Tick(float Seconds,int,int Pressed)
        {
            if (Over || !(Seconds>0.f)) return;
            if (Alert>0.f) Alert-=Seconds;
            if (Wait>0.f)
            {
                Wait-=Seconds;
                if (Wait>0.f) return;
                int Best=-1,Pick=0,Edge=0;
                for(int I=0;I<Count[1];++I) for(int K=0;K<2;++K)
                {
                    const FTile Tile=Hand[1][I];
                    if(Fits(Tile,K) && Tile.A+Tile.B>Best)
                    { Best=Tile.A+Tile.B; Pick=I; Edge=K; }
                }
                Turn(1,Pick,Edge);
                return;
            }
            if (Pressed&1) Cursor=(Cursor+Count[0]-1)%Count[0];
            if (Pressed&2) Cursor=(Cursor+1)%Count[0];
            if (Pressed&4) End=0;
            if (Pressed&8) End=1;
            if (Pressed&16) Turn(0,Cursor,End);
        }
        template<class T>
        void Draw(T& P) const
        {
            constexpr unsigned Dark=0x102A31,Paper=0xFFF0CE,Gold=0xFFC35C;
            P.Rect(0,0,960,540,0x1A5350);
            P.Rect(0,0,960,64,Dark);
            P.Rect(0,352,960,188,Dark);
            auto DrawTile=[&](float X,float Y,float U,FTile Tile,unsigned Ink)
            {
                P.Rect(X+2,Y+3,U*2,U,0x071C22);
                P.Rect(X,Y,U*2,U,Ink);
                P.Rect(X+U-1,Y+2,2,U-4,0x937F67);
                for(int K=0;K<2;++K)
                {
                    const int V=K?Tile.B:Tile.A;
                    for (int I=0;I<9;++I)
                    {
                        const bool Dot=(I==4 && V%2) || ((I==0 || I==8) && V>=2) ||
                            ((I==2 || I==6) && V>=4) || ((I==3 || I==5) && V==6);
                        if(Dot) P.Disc(X+U*(float(K)+.22f+.28f*float(I%3)),Y+U*(.22f+.28f*float(I/3)),U*.083f,U*.083f,Dark);
                    }
                }
            };
            char Text[60];
            std::snprintf(Text,sizeof(Text),"RIVAL  %02d     DRAW  %02d     YOUR PIPS  %02d",Count[1],Stock,Pips(0));
            P.Label(34,17,24,Text,Paper);
            if (Size)
            {
                std::snprintf(Text,sizeof(Text),"LEFT  %d",Line[0].A);
                P.Label(43,83,25,Text,End?Paper:Gold);
                std::snprintf(Text,sizeof(Text),"RIGHT  %d",Line[Size-1].B);
                P.Label(768,83,25,Text,End?Gold:Paper);
                for (int I=0;I<Size;++I)
                {
                    const float X=35.f+89.f*float(I%10),Y=139.f+61.f*float(I/10);
                    if (I==0 || I==Size-1) P.Rect(X,Y+45,84,4,((!End && I==0)||(End && I==Size-1))?Gold:0x6DACA1);
                    DrawTile(X,Y,42,Line[I],Paper);
                }
            }
            else P.Label(192,195,30,"Open with any tile from your hand.",Paper);
            const char* Status=Over ? (Result>0?"You win!":Result<0?"Rival wins":"A draw") : Wait>0.f?"Rival is playing..." :
                !Can(0) ? (Stock?"No match. Draw a tile.":"No match. Pass your turn.") :
                Alert>0.f?"That end needs a different number.":"Match an end to empty your hand.";
            P.Label(38,370,24,Status,Gold);
            const int Begin=Cursor/8*8;
            std::snprintf(Text,sizeof(Text),"%02d / %02d",Count[0]?Cursor+1:0,Count[0]);
            P.Label(770,370,23,Text,Paper);
            for(int I=Begin;I<Count[0] && I<Begin+8;++I)
            {
                const float X=37.f+112.f*float(I-Begin),Y=I==Cursor?428.f:444.f;
                DrawTile(X,Y,51,Hand[0][I],I==Cursor?Gold:Paper);
                if (Fits(Hand[0][I],End)) P.Rect(X,Y+58,102,5,0x8EEEC7);
            }
        }
    };
}
