#include "../Source/Vectra/AfterHoursLeisure.h"
#include <cassert>
#include <cstring>

using namespace Vectra::AfterHours;
namespace
{
    constexpr float Step=1.f/60.f;
    struct FProbe
    {
        int Shapes=0,Triangles=0,Labels=0;
        void Point(float X,float Y)
        {
            assert(X>=0 && X<=960 && Y>=0 && Y<=540);
        }
        void Rect(float X,float Y,float W,float H,unsigned C)
        {
            if(!Shapes) assert(X==0 && Y==0 && W==960 && H==540);
            assert(W>0 && H>0 && C<=0xffffffu);
            Point(X,Y); Point(X+W,Y+H); ++Shapes; Triangles+=2;
        }
        void Disc(float X,float Y,float RX,float RY,unsigned C)
        {
            assert(RX>0 && RY>0 && C<=0xffffffu);
            Point(X-RX,Y-RY); Point(X+RX,Y+RY); ++Shapes; Triangles+=20;
        }
        void Line(float X,float Y,float X2,float Y2,float W,unsigned C)
        {
            assert(W>0 && C<=0xffffffu);
            Point(X,Y); Point(X2,Y2); ++Shapes; Triangles+=2;
        }
        void Tri(float X,float Y,float X2,float Y2,float X3,float Y3,unsigned C)
        {
            assert(C<=0xffffffu);
            Point(X,Y); Point(X2,Y2); Point(X3,Y3); ++Shapes; ++Triangles;
        }
        void Label(float X,float Y,float Size,const char* Text,unsigned C)
        {
            assert(Size>=20 && C<=0xffffffu && *Text);
            Point(X,Y);
            Point(X+float(std::strlen(Text))*Size*.62f,Y+Size);
            for(const char* It=Text;*It;++It) assert(*It>=' ' && *It<='~');
            ++Labels;
        }
    };

    int Frames=0,MaxShapes=0,MaxTriangles=0;
    template<class Game> void Check(const Game& G)
    {
        FProbe P;
        G.Draw(P);
        ++Frames;
        if(MaxShapes<P.Shapes) MaxShapes=P.Shapes;
        if(MaxTriangles<P.Triangles) MaxTriangles=P.Triangles;
        assert(P.Shapes>35 && P.Shapes<=450 && P.Triangles<=2100 && P.Labels>0 && P.Labels<=40);
    }

    template<class Game> void Press(Game& G,int Keys)
    {
        G.Tick(Step,Keys,Keys);
    }
    void VerifyDeck(const FSolitaire& G)
    {
        int Count[52]{};
        for(int N:G.Deck)
        {
            assert(N>=0 && N<52);
            ++Count[N];
        }
        for(int N:Count) assert(N==1);
    }

    void Golf()
    {
        using GolfGame=FSolitaire;
        assert(GolfGame::Adjacent(0,12) && GolfGame::Adjacent(12,13));
        assert(GolfGame::Adjacent(38,37) && !GolfGame::Adjacent(0,13));
        assert(!GolfGame::Adjacent(1,12));
        GolfGame G;
        Check(G);
        assert(G.Legal(G.Column));
        for(int I=0;I<250;++I)
        {
            const int Start=G.Column;
            Press(G,1);
            assert(G.Column==(Start+6)%7);
            VerifyDeck(G);
            Press(G,4);
            assert(G.Legal(G.Column) && G.Left==35 && G.Score==0 && G.Stock==16);
            Check(G);
        }
        G=GolfGame{};
        const int First=G.Top(G.Column);
        Press(G,16);
        assert(G.Left==34 && G.Stock==16 && G.Waste==First && G.Score==100);
        G.Tick(Step,16,0);
        Press(G,4);
        assert(G.Left==34 && G.Deal==0);
        const int Next=G.Deck[36];
        Press(G,8);
        assert(G.Stock==15 && G.Waste==Next && !G.Run);
        bool Won=false,Lost=false,Illegal=false;
        GolfGame Seed;
        for(int Deal=0;Deal<3000 && !(Won && Lost && Illegal);++Deal)
        {
            G=Seed;
            VerifyDeck(G);
            assert(G.Playable());
            int Moves=0;
            while(!G.Over)
            {
                assert(++Moves<=51);
                int Choice=-1;
                for(int I=0;I<7;++I)
                    if(G.Legal(I) && (Choice<0 || G.Height[I]>G.Height[Choice])) Choice=I;
                const auto Before=G;
                if(!Illegal && !G.Playable())
                {
                    Press(G,16);
                    assert(G.Left==Before.Left && G.Score==Before.Score && G.Refusal>0);
                    Illegal=true;
                }
                if(Choice<0)
                {
                    Press(G,8);
                    assert(G.Stock==Before.Stock-1 && G.Score==Before.Score && !G.Run);
                }
                else
                {
                    while(G.Column!=Choice) Press(G,2);
                    Press(G,16);
                    assert(G.Left==Before.Left-1 && G.Waste==Before.Top(Choice));
                    assert(G.Score==Before.Score+100+20*Before.Run+(G.Left ? 0 : G.Stock*150));
                }
                Check(G);
            }
            const auto Before=G;
            Press(G,8); Press(G,4); Press(G,16);
            assert(G.Waste==Before.Waste && G.Stock==Before.Stock && G.Score==Before.Score);
            if(G.Left==0)
            {
                Won=true;
                std::printf("Golf table cleared with deal %d and %d points.\n",Deal,G.Score);
            }
            if(G.Left>0) { assert(!G.Playable() && !G.Stock); Lost=true; }
            Press(Seed,4);
            assert(Seed.Deal==unsigned(Deal+1));
        }
        assert(Won && Lost && Illegal);
    }

    void GoTo(FJigsaw& G,int Destination)
    {
        for(int I=0;I<3 && G.Cursor%4!=Destination%4;++I) Press(G,2);
        for(int I=0;I<2 && G.Cursor/4!=Destination/4;++I) Press(G,8);
        assert(G.Cursor==Destination);
    }
    void Puzzle()
    {
        FJigsaw G;
        assert(!G.Matched());
        Check(G);
        for(int I=0;I<12;++I)
        for(int J=0;J<12;++J)
        {
            auto Pair=G;
            GoTo(Pair,I); Press(Pair,16);
            GoTo(Pair,J); Press(Pair,16);
            const int Prior=Pair.Score;
            GoTo(Pair,J); Press(Pair,16);
            GoTo(Pair,I); Press(Pair,16);
            assert(Pair.Score==Prior && !Pair.Matched() && Pair.Picked==-1);
            for(int K=0;K<12;++K) assert(G.Piece[K]==Pair.Piece[K]);
        }
        Press(G,1); Press(G,4);
        assert(G.Cursor==11);
        Press(G,16); Check(G);
        G.Tick(Step,16,0);
        assert(G.Picked==11);
        Press(G,16);
        assert(G.Picked<0 && !G.Swaps);
        Press(G,16);
        const auto Saved=G;
        Press(G,2); Press(G,16);
        assert(G.Swaps==1 && G.Piece[11]==Saved.Piece[8] && G.Piece[8]==Saved.Piece[11]);
        G=Saved;
        Press(G,16);
        for(int I=0;I<12;++I)
        {
            if(G.Piece[I]==I) continue;
            const int Prior=G.Matched();
            GoTo(G,I);
            Press(G,16);
            const int Desired=G.Piece[I];
            GoTo(G,Desired);
            Check(G);
            Press(G,16);
            assert(G.Matched()>Prior);
            Check(G);
            if(G.Piece[I]!=I) --I;
        }
        assert(G.Over && G.Matched()==12 && G.Swaps<=11);
        assert(G.Score==1200+(24-G.Swaps)*50);
        const auto Final=G;
        Press(G,1); Press(G,16);
        assert(G.Picked==-1 && G.Score==Final.Score && G.Cursor==Final.Cursor);
        std::printf("Jigsaw completed in %d swaps for %d points.\n",G.Swaps,G.Score);
    }
}

int main()
{
    Golf();
    Puzzle();
    std::printf("Checked %d frames. Peak %d shapes, %d estimated triangles.\n",Frames,MaxShapes,MaxTriangles);
}
