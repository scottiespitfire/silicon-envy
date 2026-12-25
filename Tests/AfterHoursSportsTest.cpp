#include "../Source/Vectra/AfterHoursSports.h"
#include <cassert>
#include <cstdio>
#include <cstring>

namespace
{
    struct FCapture
    {
        int Faces=0;
        float BlueNose=0, RedNose=0;
        double Motion=0;
        void Vertex(float X,float Y,unsigned C)
        {
            assert(X>=0 && X<=960 && Y>=0 && Y<=540 && C<=0xffffff);
            Motion+=double(X)*X+double(Y)*Y;
        }
        void Rect(float X,float Y,float W,float H,unsigned C)
        {
            assert(W>0 && H>0);
            Vertex(X,Y,C);
            Vertex(X+W,Y+H,C);
            Faces+=2;
            if(W==9 && H==86)
            {
                if(Y<270) BlueNose=X+W;
                else RedNose=X+W;
            }
        }
        void Line(float X,float Y,float U,float V,float W,unsigned C)
        {
            assert(W>0);
            Vertex(X,Y,C); Vertex(U,V,C);
            Faces+=2;
        }
        void Tri(float X,float Y,float U,float V,float A,float B,unsigned C)
        {
            Vertex(X,Y,C); Vertex(U,V,C); Vertex(A,B,C);
            ++Faces;
        }
        void Disc(float X,float Y,float W,float H,unsigned C)
        {
            assert(W>0 && H>0);
            Vertex(X-W,Y-H,C); Vertex(X+W,Y+H,C);
            Faces+=W+H>75 ? 32 : 14;
        }
    };
}

int main()
{
    using Vectra::AfterHours::Sports;
    int Peak=0, Changes=0;
    const char* Last="";
    double Previous=0;
    for(int I=0;I<24*60;++I)
    {
        FCapture Screen;
        const char* Caption=Sports(Screen,float(I)/60);
        assert(Caption && *Caption && std::strlen(Caption)<=72);
        for(const char* S=Caption;*S;++S) assert(*S>=32 && *S<127);
        if(std::strcmp(Last,Caption)!=0) ++Changes;
        Last=Caption;
        if(I<19*60 || I>=21*60) assert(Screen.Motion!=Previous);
        Previous=Screen.Motion;
        assert(Screen.Faces>100 && Screen.Faces<=3200);
        if(Screen.Faces>Peak) Peak=Screen.Faces;
        if(I==6*60) assert(Screen.RedNose>Screen.BlueNose);
        if(I==11*60 || (I>=19*60 && I<21*60))
            assert(Screen.BlueNose==658 && Screen.RedNose==644);
    }
    FCapture A,B;
    const auto* C=Sports(A,0);
    const auto* D=Sports(B,24);
    assert(A.Motion==B.Motion && !std::strcmp(C,D));
    std::printf("County Line Finish: 1440 frames, %d captions, peak %d triangles. Live and replay agree.\n",Changes,Peak);
}
