#include "../Source/Vectra/AfterHoursCards.h"
#include <cassert>
#include <cstring>

using Vectra::AfterHours::FHighWire;

struct FTestTable
{
    int Tris=0, Captions=0;
    static void Point(float X,float Y)
    {
        assert(X>=0 && Y>=0 && X<=960 && Y<=540);
    }
    void Rect(float X,float Y,float W,float H,unsigned)
    {
        Point(X,Y); Point(X+W,Y+H);
        assert(W>0 && H>0);
        Tris+=2;
    }
    void Disc(float X,float Y,float RX,float RY,unsigned)
    {
        assert(RX>0 && RY>0);
        Point(X-RX,Y-RY); Point(X+RX,Y+RY);
        Tris+=RX+RY>75?32:14;
    }
    void Line(float A,float B,float C,float D,float Width,unsigned)
    {
        Point(A,B); Point(C,D);
        assert(Width>0);
        Tris+=2;
    }
    void Tri(float A,float B,float C,float D,float E,float F,unsigned)
    {
        Point(A,B); Point(C,D); Point(E,F);
        ++Tris;
    }
    void Label(float X,float Y,float Size,const char* Words,unsigned)
    {
        Point(X,Y+Size);
        assert(Size>0 && Words && *Words);
        for(const char* C=Words; *C; ++C) assert(*C>=32 && *C<127);
        ++Captions;
    }
};

static int Peak=0;
static void CheckDraw(const FHighWire& Game)
{
    FTestTable P;
    Game.Draw(P);
    assert(P.Captions>10 && P.Tris>100 && P.Tris<=3200);
    if(P.Tris>Peak) Peak=P.Tris;
}

static void CheckCards(const FHighWire& Game)
{
    int Remaining[13]{};
    bool Seen[52]{};
    for(int Card : Game.Deck)
    {
        assert(Card>=0 && Card<52 && !Seen[Card]);
        Seen[Card]=true;
        ++Remaining[Card%13];
    }
    for(int I=0;I<=Game.Turn;++I) --Remaining[Game.Deck[I]%13];
    const int Rank=Game.Deck[Game.Turn]%13;
    int Low=0;
    for(int R=0;R<Rank;++R) Low+=Remaining[R];
    const auto Actual=Game.Odds();
    assert(Actual.Low==Low && Actual.Equal==Remaining[Rank]);
    assert(Actual.High+Actual.Low+Actual.Equal==51-Game.Turn);
    assert((Rank==0)==(Actual.Low==0) || Game.Turn==4);
    assert((Rank==12)==(Actual.High==0) || Game.Turn==4);
}

int main()
{
    FHighWire Game(0x3455ac21u);
    FHighWire Twin(0x3455ac21u);
    FHighWire Other(11u);
    assert(std::memcmp(Game.Deck,Twin.Deck,sizeof Game.Deck)==0);
    assert(std::memcmp(Game.Deck,Other.Deck,sizeof Game.Deck)!=0);
    constexpr float Dt=1.f/60.f;
    const auto Key=[&](int Mask){Game.Tick(Dt,Mask,Mask);};
    const auto Hold=[&](){ for(int I=0;I<120;++I) Game.Tick(Dt,31,0); };
    assert(Game.Deal==1 && Game.Score==15 && !Game.Over);
    Hold();
    assert(!Game.Revealed && !Game.Flip && Game.Risk==1);
    Key(1); assert(Game.Risk==1);
    Key(2); Key(2); Key(2); assert(Game.Risk==3);
    Key(1); assert(Game.Risk==2);
    Key(4); assert(Game.Higher);
    Key(8); assert(!Game.Higher);
    Key(16);
    assert(Game.Flip>0);
    int RepeatRanks=0;
    int Positive=0,Negative=0,Ties=0;
    bool Faces[52]{};
    for(int Round=0;Round<1024;++Round)
    {
        const int Previous=Game.Deck[0]%13;
        Game.NewDeal();
        assert(std::memcmp(Game.Deck,Twin.Deck,sizeof Game.Deck)!=0);
        Twin.NewDeal();
        assert(std::memcmp(Game.Deck,Twin.Deck,sizeof Game.Deck)==0);
        if(Game.Deck[0]%13==Previous) ++RepeatRanks;
        assert(!Game.Over && !Game.Revealed && Game.Flip==0 && Game.Score==15 && Game.Turn==0);
        int Expected=15;
        for(int Call=0;Call<5;++Call)
        {
            assert(Game.Turn==Call && Game.Risk==1 && !Game.Revealed && !Game.Over);
            Faces[Game.Deck[Call]]=true;
            CheckCards(Game);
            if(Round<128) CheckDraw(Game);
            const int Risk=1+(Round+Call)%3;
            const bool Higher=(Round+Call)%2==0;
            for(int I=1;I<Risk;++I) Key(2);
            Key(Higher?4:8);
            const int Delta=Game.Deck[Call+1]%13-Game.Deck[Call]%13;
            const int Gain=Delta==0 ? 0 : ((Delta>0)==Higher ? Risk : -Risk);
            if(Gain>0) ++Positive;
            else if(Gain<0) ++Negative;
            else ++Ties;
            Key(16);
            for(int I=0;I<30 && Game.Flip>0.f;++I)
            {
                if(Round<6) CheckDraw(Game);
                assert(Game.Score==Expected && !Game.Revealed);
                Key(Higher?25:22);
                assert(Game.Risk==Risk && Game.Higher==Higher);
            }
            Expected+=Gain;
            Hold();
            assert(Game.Score==Expected && Game.Change==Gain && Game.Revealed);
            assert(Game.Turn==Call && Game.Over==(Call==4));
            if(Round<128) CheckDraw(Game);
            Key(16);
            Hold();
            assert(Game.Score==Expected);
        }
        assert(Game.Over && Game.Score>=0 && Game.Score<=30);
    }
    for(bool Shown : Faces) assert(Shown);
    assert(Ties>0 && Positive>0 && Negative>0 && RepeatRanks>0);
    std::printf("High Wire passed 1024 deals, %d higher/lower hits, %d misses, %d ties, %d peak sampled triangles.\n",
        Positive,Negative,Ties,Peak);
}
