#include "../Source/Vectra/AfterHoursReef.h"
#include <cassert>
#include <cstdio>
#include <cstring>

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
int main()
{
    int Peak=0,Segments=0;
    const char* LastCaption="";
    double Previous=0.;
    for(int Frame=0;Frame<1440;++Frame)
    {
        FProbe Canvas;
        const char* Caption=Vectra::AfterHours::Reef(Canvas,float(Frame)/60.f);
        assert(Caption && *Caption && std::strlen(Caption)<=72);
        for(const char* Text=Caption;*Text;++Text) assert(*Text>=' ' && *Text<='~');
        if(std::strcmp(Caption,LastCaption)!=0)
        {
            LastCaption=Caption;
            ++Segments;
        }
        assert(Canvas.Trace!=Previous);
        Previous=Canvas.Trace;
        if(Canvas.Triangles>Peak) Peak=Canvas.Triangles;
    }
    FProbe Start,End;
    const char* A=Vectra::AfterHours::Reef(Start,0.f);
    const char* B=Vectra::AfterHours::Reef(End,24.f);
    assert(!std::strcmp(A,B) && Start.Trace==End.Trace && Start.Triangles==End.Triangles);
    assert(Segments==4);
    std::printf("Reef 24-second loop checked at 60Hz. %d captions. Peak %d triangles.\n",Segments,Peak);
    std::fflush(stdout);
    assert(Peak<=3200);
}
