#pragma once

#include "CanvasItem.h"
#include "Engine/Canvas.h"

namespace VectraUI
{
    // Canvas thick lines and untextured K2 triangles can discard alpha.
    // Batch these soft edges and gradients on the engine's white tile.
    class FCanvasFill
    {
        FCanvasTriangleItem Item;

        void Triangle(FVector2D A,FVector2D B,FVector2D C,FLinearColor CA,FLinearColor CB,FLinearColor CC)
        {
            FCanvasUVTri& Face=Item.TriangleList.AddDefaulted_GetRef();
            Face.V0_Pos=A; Face.V1_Pos=B; Face.V2_Pos=C;
            Face.V0_UV=Face.V1_UV=Face.V2_UV=FVector2D::ZeroVector;
            Face.V0_Color=CA; Face.V1_Color=CB; Face.V2_Color=CC;
        }
    public:
        explicit FCanvasFill(int32 Capacity=256)
            : Item(FVector2D::ZeroVector,FVector2D::ZeroVector,FVector2D::ZeroVector,
                FCanvasTileItem(FVector2D::ZeroVector,FVector2D(1.,1.),FLinearColor::White).Texture)
        {
            Item.BlendMode=SE_BLEND_Translucent;
            Item.TriangleList.Reset(Capacity);
        }
        void Gradient(double X,double Y,double EndX,double EndY,FLinearColor Top,FLinearColor Bottom)
        {
            const FVector2D A(X,Y), B(EndX,Y), C(EndX,EndY), D(X,EndY);
            Triangle(A,B,C,Top,Top,Bottom);
            Triangle(A,C,D,Top,Bottom,Bottom);
        }
        void HGradient(double X,double Y,double EndX,double EndY,FLinearColor Left,FLinearColor Right)
        {
            const FVector2D A(X,Y), B(EndX,Y), C(EndX,EndY), D(X,EndY);
            Triangle(A,B,C,Left,Right,Right);
            Triangle(A,C,D,Left,Right,Left);
        }

        // Geometry is authored in final pixels, including the antialiased rim.
        void SoftRect(float X,float Y,float W,float H,float Radius,FLinearColor Tint,
                      float FadeX=1.f,float FadeY=1.f)
        {
            const FVector2D Center(X+.5*W,Y+.5*H);
            const FLinearColor Clear=Tint.CopyWithNewOpacity(0.f);
            const int32 Segments=FMath::Clamp(FMath::CeilToInt(Radius*.3f),4,14);
            FVector2D Prior=Center, Outer=Center, First=Center, FirstOuter=Center;
            for (int32 J=0; J<4; ++J)
            {
                const FVector2D Corner(X+(J==0||J==3 ? W-Radius : Radius),Y+(J<2 ? H-Radius : Radius));
                for (int32 K=0; K<=Segments; ++K)
                {
                    const double T=(J+double(K)/Segments)*UE_DOUBLE_PI*.5;
                    const FVector2D N(FMath::Cos(T),FMath::Sin(T));
                    const FVector2D P=Corner+N*Radius;
                    const FVector2D Q=P+FVector2D(N.X*FadeX,N.Y*FadeY);
                    if (!J && !K) { First=P; FirstOuter=Q; }
                    else
                    {
                        Triangle(Center,Prior,P,Tint,Tint,Tint);
                        Triangle(Prior,Outer,Q,Tint,Clear,Clear);
                        Triangle(Prior,Q,P,Tint,Clear,Tint);
                    }
                    Prior=P; Outer=Q;
                }
            }
            Triangle(Center,Prior,First,Tint,Tint,Tint);
            Triangle(Prior,Outer,FirstOuter,Tint,Clear,Clear);
            Triangle(Prior,FirstOuter,First,Tint,Clear,Tint);
        }

        // Anti-aliased line segment with rounded end caps in final pixels.
        void Segment(float X0,float Y0,float X1,float Y1,float Width,FLinearColor Tint,float Fade=.75f)
        {
            const FVector2D A(X0,Y0), B(X1,Y1);
            const FVector2D Delta=B-A;
            const double Len=Delta.Size();
            const double R=FMath::Max(.25,double(Width)*.5);
            const FLinearColor Clear=Tint.CopyWithNewOpacity(0.f);
            if (Len<1e-3)
            {
                SoftRect(float(X0-R),float(Y0-R),float(R*2.),float(R*2.),float(R),Tint,Fade,Fade);
                return;
            }
            const FVector2D Dir=Delta/Len;
            const FVector2D N(-Dir.Y,Dir.X);
            const double F=FMath::Max(0.,double(Fade));
            const FVector2D A0=A-N*R, A1=A+N*R, B0=B-N*R, B1=B+N*R;
            const FVector2D A0O=A-N*(R+F), A1O=A+N*(R+F), B0O=B-N*(R+F), B1O=B+N*(R+F);
            Triangle(A0,B0,B1,Tint,Tint,Tint);
            Triangle(A0,B1,A1,Tint,Tint,Tint);
            Triangle(A0,A0O,B0O,Tint,Clear,Clear);
            Triangle(A0,B0O,B0,Tint,Clear,Tint);
            Triangle(A1,B1,B1O,Tint,Tint,Clear);
            Triangle(A1,B1O,A1O,Tint,Clear,Clear);
            constexpr int32 Cap=6;
            for (int32 End=0; End<2; ++End)
            {
                const FVector2D C=End ? B : A;
                const FVector2D BaseDir=End ? Dir : -Dir;
                const FVector2D Side=End ? -N : N;
                for (int32 K=0; K<Cap; ++K)
                {
                    const double T0=(-0.5+double(K)/Cap)*UE_DOUBLE_PI;
                    const double T1=(-0.5+double(K+1)/Cap)*UE_DOUBLE_PI;
                    const FVector2D D0=BaseDir*FMath::Cos(T0)+Side*FMath::Sin(T0);
                    const FVector2D D1=BaseDir*FMath::Cos(T1)+Side*FMath::Sin(T1);
                    const FVector2D P0=C+D0*R, P1=C+D1*R;
                    const FVector2D Q0=C+D0*(R+F), Q1=C+D1*(R+F);
                    Triangle(C,P0,P1,Tint,Tint,Tint);
                    Triangle(P0,Q0,Q1,Tint,Clear,Clear);
                    Triangle(P0,Q1,P1,Tint,Clear,Tint);
                }
            }
        }
        void Flush(UCanvas* Target)
        {
            if (!Item.TriangleList.IsEmpty()) Target->DrawItem(Item);
            Item.TriangleList.Reset();
        }
    };
}
