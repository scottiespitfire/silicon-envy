#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../Source/Vectra/AfterHoursComedy.h"
#include <cassert>
#include <cstdio>
#include <cstring>

namespace
{
    struct FFrame
    {
        int Tris=0;
        float MinX=960.f,MinY=540.f,MaxX=0.f,MaxY=0.f;
        void Point(float X,float Y)
        {
            assert(X>=0.f && X<=960.f && Y>=0.f && Y<=540.f);
            if(X<MinX) MinX=X;
            if(Y<MinY) MinY=Y;
            if(X>MaxX) MaxX=X;
            if(Y>MaxY) MaxY=Y;
        }
        void Rect(float X,float Y,float W,float H,unsigned)
        {
            assert(W>0.f && H>0.f);
            Point(X,Y); Point(X+W,Y+H);
            Tris+=2;
        }
        void Disc(float X,float Y,float RX,float RY,unsigned)
        {
            assert(RX>0.f && RY>0.f);
            Point(X-RX,Y-RY); Point(X+RX,Y+RY);
            Tris+=RX+RY>75.f?32:14;
        }
        void Tri(float X,float Y,float A,float B,float C,float D,unsigned)
        {
            Point(X,Y); Point(A,B); Point(C,D); ++Tris;
        }
        void Line(float X,float Y,float A,float B,float W,unsigned)
        {
            assert(W>0.f);
            Point(X,Y); Point(A,B); Tris+=2;
        }
    };
}
int main()
{
    const char* Last="";
    int Changes=0, Peak=0, Longest=0;
    for(int I=0;I<24*120;++I)
    {
        FFrame Scene;
        const char* Text=Vectra::AfterHours::Comedy(Scene,float(I)/120.f);
        assert(Scene.MinX==0.f && Scene.MaxX==960.f && Scene.MinY==0.f && Scene.MaxY==540.f);
        assert(Text && *Text && std::strlen(Text)<=72);
        for(const char* Letter=Text;*Letter;++Letter) assert(*Letter>=32 && *Letter<=126);
        if(std::strcmp(Text,Last)) ++Changes;
        Last=Text;
        if(int(std::strlen(Text))>Longest) Longest=int(std::strlen(Text));
        if(Scene.Tris>Peak) Peak=Scene.Tris;
    }
    FFrame Start,End;
    assert(!std::strcmp(Vectra::AfterHours::Comedy(Start,0.f),Vectra::AfterHours::Comedy(End,24.f)));
    assert(Changes==8 && Peak<=3200 && Start.Tris==End.Tris);
    std::printf("Box Office / 2880 frames / %d captions / %d chars max / %d triangles peak\n",Changes,Longest,Peak);
}
