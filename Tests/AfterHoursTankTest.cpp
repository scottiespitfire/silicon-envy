#include "../Source/Vectra/AfterHoursTank.h"
#include <cassert>
#include <cstdio>
#include <limits>

namespace
{
    struct FProbe
    {
        int Commands=0,Triangles=0;
        double Trace=0.;
        void Point(float X,float Y)
        {
            assert(X>=0 && X<=960 && Y>=0 && Y<=540);
            Trace+=double(X)*.63+double(Y)*.37;
        }
        void Rect(float X,float Y,float W,float H,unsigned C)
        {
            if(!Commands) assert(X==0 && Y==0 && W==960 && H==540);
            assert(W>0 && H>0 && C<=0xffffffu);
            Point(X,Y); Point(X+W,Y+H);
            ++Commands; Triangles+=2;
        }
        void Disc(float X,float Y,float RX,float RY,unsigned C)
        {
            assert(RX>0 && RY>0 && C<=0xffffffu);
            Point(X-RX,Y-RY); Point(X+RX,Y+RY);
            ++Commands; Triangles+=(RX+RY>75.f ? 32 : 14);
        }
        void Line(float X,float Y,float X2,float Y2,float W,unsigned C)
        {
            assert(W>0 && C<=0xffffffu);
            Point(X,Y); Point(X2,Y2); ++Commands; Triangles+=2;
        }
        void Tri(float X,float Y,float X2,float Y2,float X3,float Y3,unsigned C)
        {
            assert(C<=0xffffffu);
            Point(X,Y); Point(X2,Y2); Point(X3,Y3); ++Commands; ++Triangles;
        }
    };
}

using Vectra::AfterHours::FTank;
struct FEditorProbe : FProbe
{
    int Labels=0;
    void Label(float X,float Y,float Size,const char* Text,unsigned C)
    {
        Point(X,Y);
        assert(Size>0 && Text && *Text && C<=0xffffffu);
        for(;*Text;++Text) assert(*Text>=32 && *Text<127);
        ++Labels;
    }
};
int main()
{
    FTank G;
    using M=FTank::EMode;
    auto Press=[&](int Key){ G.Tick(1.f/60.f,Key,Key); };
    const auto Original=G.Layout;
    FEditorProbe Start;
    G.Draw(Start);
    assert(G.Mode==M::Watch && !Start.Labels);
    G.Tick(std::numeric_limits<float>::infinity(),16,16);
    G.Tick(0.f,16,16);
    assert(G.Mode==M::Watch && !G.Seconds);
    Press(16); Press(16); Press(16);
    assert(G.Layout.Bed[13]==FTank::Kelp);
    Press(8); Press(8);
    for(int I=0;I<4;++I) Press(2);
    Press(16); Press(4); Press(16);
    assert(G.Picked==13);
    Press(2); Press(16);
    assert(G.Layout.Bed[13]==FTank::Wood && G.Layout.Bed[14]==FTank::Kelp);
    Press(16); Press(8); Press(8);
    assert(G.Mode==M::Palette && G.Picked<0);
    Press(2); Press(16); Press(4); Press(16);
    assert(G.Layout.Bed[14]==FTank::Empty);
    Press(8); Press(8); Press(2); Press(16);
    assert(G.Mode==M::Stock);
    FEditorProbe FishPicker;
    G.Draw(FishPicker);
    assert(FishPicker.Labels==5);
    Press(8); Press(8);
    assert(G.Layout.Fish[0]==0);
    Press(2); Press(4); Press(4);
    assert(G.Layout.Fish[1]==2);
    Press(16); Press(2); Press(16); Press(2); Press(16); Press(2); Press(16);
    assert(G.Layout.Light==1 && G.Layout.Floor==1 && G.Layout.Flow==2);
    Press(2);
    for(int I=0;I<9;++I) Press(16);
    assert(!G.Changes && G.Layout==Original);
    FProbe Display;
    G.DrawWater(Display,24.f);
    assert(Display.Trace==Start.Trace);
    Press(2); Press(16);
    assert(G.Mode==M::Watch);
    Press(4); Press(1); Press(8);
    assert(G.FoodX<480 && G.FoodAge==0 && G.Layout.Light==1);
    const float FirstMeal=G.FoodX;
    Press(2); Press(8);
    assert(G.FoodX==FirstMeal);
    for(int I=0;I<120;++I) G.Tick(1.f/60.f,2,0);
    assert(G.Feeder==810.f);
    for(int I=0;I<20;++I) Press(4);
    assert(G.Changes==12);
    Press(16); Press(1); Press(1);
    assert(G.Tool==FTank::UndoTool);
    for(int I=0;I<12;++I)
    {
        const int Lamp=G.Layout.Light;
        Press(16);
        assert(G.Layout.Light==(Lamp+3)%4);
    }
    assert(!G.Changes);
    FProbe WithMeal;
    G.DrawWater(WithMeal,0);
    assert(WithMeal.Trace==Display.Trace);
    int Peak=0;
    G.Layout.Flow=2;
    for(int I=0;I<4;++I) G.Layout.Fish[I]=G.Capacity(I);
    for(int Frame=0;Frame<5760;++Frame)
    {
        for(int& Cell:G.Layout.Bed) Cell=Frame/1440+1;
        G.Mode=Frame%2==0 ? M::Watch : M::Arrange;
        G.FoodX=Frame%720<360 ? 150.f : 810.f;
        G.FoodAge=float(Frame%360)/60.f;
        G.Seconds=float(Frame%1440)/60.f;
        FEditorProbe View;
        G.Draw(View);
        assert(View.Labels==(Frame%2 ? 13 : 0));
        if(View.Triangles>Peak) Peak=View.Triangles;
    }
    std::printf("Tank controls and 5760 full frames tested. Peak %d triangles.\n",Peak);
    std::fflush(stdout);
    assert(Peak<=3200 && G.Score==0 && !G.Over);
}
