#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../Source/Vectra/AfterHoursBoard.h"
#include <cassert>

namespace
{
    using namespace Vectra::AfterHours;
    constexpr float Step=1.f/60.f;
    struct FBounds
    {
        void Rect(float X,float Y,float W,float H,unsigned)
        {
            assert(X>=0 && Y>=0 && W>0 && H>0 && X+W<=960 && Y+H<=540);
        }
        void Disc(float X,float Y,float U,float V,unsigned Color)
        { Rect(X-U,Y-V,U*2,V*2,Color); }
        void Label(float X,float Y,float Font,const char* Text,unsigned)
        { assert(X>=0 && X<960 && Y>=0 && Y+Font<=540 && *Text); }
    };

    using FPos=FChess::FPosition;
    int CountMoves(const FPos& Pos,int Side,int Depth)
    {
        int Count=0;
        FPos Next;
        for (int A=0;A<64;++A) if (Pos.B[A]*Side>0)
            for(int D=0;D<64;++D) if (Pos.Try(A,D,Side,Next))
            {
                const bool Promotion=Pos.B[A]==Side && (D<8 || D>=56);
                if (Depth==1) Count+=Promotion?4:1;
                else
                {
                    Count+=CountMoves(Next,-Side,Depth-1);
                    if (Promotion) for(int K=2;K<5;++K)
                    {
                        assert(Pos.Try(A,D,Side,Next,K));
                        Count+=CountMoves(Next,-Side,Depth-1);
                    }
                }
            }
        return Count;
    }
    void Chess()
    {
        FBounds P;
        FChess Game;
        Game.Draw(P);
        assert(CountMoves(Game.Board,1,1)==20);
        assert(CountMoves(Game.Board,1,2)==400);
        assert(CountMoves(Game.Board,1,3)==8902);
        assert(CountMoves(Game.Board,1,4)==197281);
        Game.Tick(Step,0,16);
        assert(Game.From==52);
        Game.Tick(Step,0,16);
        assert(Game.From==-1);
        Game.Tick(Step,0,16);
        Game.Tick(Step,0,4);
        Game.Tick(Step,0,4);
        Game.Draw(P);
        Game.Tick(Step,0,16);
        assert(Game.Board.B[36]==1 && Game.Board.Pass==44 && Game.Wait>0);
        for(int I=0;I<60;++I) Game.Tick(Step,16,0);
        assert(Game.Wait<=0 && Game.Board.B[Game.Last]<0 && Game.From==-1);
        Game.Draw(P);

        // Test both castling directions, an attacked crossing and en passant
        // that would leave the king exposed along his rank.
        FPos Open,Next;
        for(int& Piece:Open.B) Piece=0;
        Open.B[60]=6; Open.B[4]=-6; Open.B[56]=Open.B[63]=4;
        assert(Open.Try(60,62,1,Next) && Next.B[61]==4 && Next.B[63]==0 && Next.Rights==3);
        assert(Open.Try(60,58,1,Next) && Next.B[59]==4 && Next.B[56]==0);
        Open.B[5]=-4;
        assert(!Open.Try(60,62,1,Next));
        Open.B[5]=Open.B[60]=0; Open.B[24]=6; Open.B[26]=1; Open.B[27]=-1;
        Open.Pass=19;
        assert(Open.Try(26,19,1,Next) && Next.B[27]==0 && Next.B[19]==1 && Next.Pass==-1);
        Open.B[31]=-4;
        assert(!Open.Try(26,19,1,Next));
        Open.B[8]=1;
        for(int K=2;K<=5;++K) assert(Open.Try(8,0,1,Next,K) && Next.B[0]==K);
        Game.Board=Open;
        Game.Cursor=8;
        Game.Tick(Step,0,16);
        Game.Tick(Step,0,4);
        Game.Tick(Step,0,16);
        assert(Game.Promote==5);
        Game.Draw(P);
        Game.Tick(Step,0,2);
        Game.Tick(Step,0,16);
        assert(Game.Board.B[0]==4 && Game.Promote==0);

        FChess Mate;
        auto Move=[&](int A,int D,int Side){
            assert(Mate.Board.Try(A,D,Side,Next));
            Mate.Play(A,D,Side,Next);
        };
        Move(53,45,1); Move(12,28,-1); Move(54,38,1); Move(3,39,-1);
        assert(Mate.Over && Mate.Result==-1 && Mate.Board.InCheck(1));
        Mate=FChess{};
        for (int I=0;I<2;++I)
        {
            assert(!Mate.Over);
            Move(62,45,1); Move(6,21,-1); Move(45,62,1); Move(21,6,-1);
        }
        assert(Mate.Over && Mate.Result==0);
        std::puts("Chess: 197281 four-ply leaves, CPU, checkmate, repetition, castle, en passant, all promotions passed.");
    }

    void Dominoes()
    {
        FBounds P;
        FDominoes Initial,Repeat;
        bool Different=false;
        Repeat.NewDeal();
        for(int I=0;I<7;++I)
            if (Repeat.Hand[0][I].A!=Initial.Hand[0][I].A || Repeat.Hand[0][I].B!=Initial.Hand[0][I].B) Different=true;
        assert(Different && Repeat.DealSeed==Initial.DealSeed+1u);
        Initial.NewDeal();
        for(int I=0;I<7;++I)
            assert(Repeat.Hand[0][I].A==Initial.Hand[0][I].A && Repeat.Hand[0][I].B==Initial.Hand[0][I].B);
        int Wins=0,Losses=0,Draws=0;
        for(unsigned Round=1;Round<=128;++Round)
        {
            FDominoes D(Round);
            D.Draw(P);
            for (int Frame=0;Frame<3000 && !D.Over;++Frame)
            {
                int Press=0;
                if (D.Wait<=0)
                {
                    if (!D.Can(0) || D.Fits(D.Hand[0][D.Cursor],D.End)) Press=16;
                    else if (D.Fits(D.Hand[0][D.Cursor],1-D.End)) Press=D.End?4:8;
                    else Press=2;
                    D.Draw(P);
                }
                D.Tick(Step,16,Press);
                assert(D.Count[0]+D.Count[1]+D.Stock+D.Size==28);
                for(int I=1;I<D.Size;++I) assert(D.Line[I-1].B==D.Line[I].A);
                assert(D.Score>=0 && D.Stock>=0);
            }
            assert(D.Over && (!D.Count[0] || !D.Count[1] || D.Passes==2));
            D.Draw(P);
            const int Score=D.Score;
            D.Tick(Step,16,16);
            assert(Score==D.Score);
            if (D.Result>0) ++Wins;
            else if (D.Result<0) ++Losses;
            else ++Draws;
        }
        assert(Wins && Losses);
        std::printf("Dominoes: 128 matches, %d wins, %d losses, %d draws. Chain and inventory intact.\n",Wins,Losses,Draws);
    }
}
int main()
{
    Chess();
    Dominoes();
}
