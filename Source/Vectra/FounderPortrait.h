#pragma once

#include "WorkshopShapes.h"
#include "FounderLook.h"

namespace VectraUI::FounderArt
{
    using Point=FVector2D;
    using Tone=FLinearColor;

    inline Tone Pigment(uint32 Hex)
    {
        return Tone::FromSRGBColor(FColor(uint8(Hex>>16),uint8(Hex>>8),uint8(Hex)));
    }
    inline Tone Blend(Tone A,Tone B,float Amount)
    {
        return A+(B-A)*Amount;
    }

    // Authored at 256 units. A single white-tile batch keeps the illustrated
    // layers in painter order. The feather is measured in final display pixels.
    struct FBrush
    {
        Point Origin;
        double Size,Feather;
        bool Small;
        FCanvasTriangleItem Batch;

        FBrush(float X,float Y,float W)
            : Origin(X,Y),Size(W/256.),Feather(FMath::Min(5.,.89/Size)),Small(W<108.f),
              Batch(Point::ZeroVector,Point::ZeroVector,Point::ZeroVector,
                  FCanvasTileItem(Point::ZeroVector,Point(1.,1.),Tone::White).Texture)
        {
            Batch.BlendMode=SE_BLEND_Translucent;
            Batch.TriangleList.Reset(Small ? 2600 : 6800);
        }
        Point Pixel(Point A) const
        {
            return Origin+Point(FMath::Clamp(A.X,0.,256.),FMath::Clamp(A.Y,0.,256.))*Size;
        }
        void Tri(Point A,Point B,Point C,Tone A0,Tone B0,Tone C0)
        {
            auto& T=Batch.TriangleList.AddDefaulted_GetRef();
            T.V0_Pos=Pixel(A); T.V1_Pos=Pixel(B); T.V2_Pos=Pixel(C);
            T.V0_UV=T.V1_UV=T.V2_UV=Point::ZeroVector;
            T.V0_Color=A0; T.V1_Color=B0; T.V2_Color=C0;
        }
        void Edge(Point A,Point B,Point A1,Point B1,Tone CA,Tone CB)
        {
            Tone ClearA=CA,ClearB=CB;
            ClearA.A=ClearB.A=0.f;
            Tri(A,B,B1,CA,CB,ClearB);
            Tri(A,B1,A1,CA,ClearB,ClearA);
        }
        void Oval(double X,double Y,double RX,double RY,Tone C,double Tilt=0.,bool Bloom=false)
        {
            const int32 Steps=Small ? (RX<13. ? 8 : 16) : (RX<5. ? 10 : RX<21. ? 16 : 28);
            const Point U(FMath::Cos(Tilt),FMath::Sin(Tilt)),V(-U.Y,U.X),Center(X,Y);
            const Tone Rim=Bloom ? C.CopyWithNewOpacity(0.f) : C;
            const double Step=2.*UE_DOUBLE_PI/Steps;
            const double CS=FMath::Cos(Step),SN=FMath::Sin(Step);
            Point Prev=Center+U*RX,Outer=Prev+U*Feather;
            double CosA=1.,SinA=0.;
            for(int32 K=1;K<=Steps;++K)
            {
                const double NextCos=CosA*CS-SinA*SN;
                SinA=CosA*SN+SinA*CS;
                CosA=NextCos;
                const Point DX=U*CosA,DY=V*SinA;
                const Point Next=Center+DX*RX+DY*RY;
                const Point Beyond=Next+(DX+DY)*Feather;
                Tri(Center,Prev,Next,C,Rim,Rim);
                if(!Bloom) Edge(Prev,Next,Outer,Beyond,C,C);
                Prev=Next;
                Outer=Beyond;
            }
        }

        // Connect the edges of two cubic curves. Unlike a polygon fan this
        // also handles a narrow, strongly curved tuft or jaw contour.
        struct FCurve
        {
            Point A,B,C,D;
            Point At(double T) const
            {
                const double S=1.-T;
                return A*(S*S*S)+B*(3.*S*S*T)+C*(3.*S*T*T)+D*(T*T*T);
            }
        };
        void Sweep(const FCurve& L,const FCurve& R,Tone Start,Tone Finish,int32 Segments=12)
        {
            const int32 Count=Small ? FMath::Max(3,Segments/2) : Segments;
            Point LA=L.A,RA=R.A,LO=LA,RO=RA;
            Tone Prior=Start;
            for(int32 I=0;I<=Count;++I)
            {
                const double T=double(I)/Count;
                const Point LB=L.At(T),RB=R.At(T);
                const Point Span=(R.At(FMath::Clamp(T,.07,.93))-L.At(FMath::Clamp(T,.07,.93))).GetSafeNormal();
                const Point L1=LB-Span*Feather,R1=RB+Span*Feather;
                const Tone Next=Blend(Start,Finish,float(T));
                if(I)
                {
                    Tri(LA,RA,RB,Prior,Prior,Next);
                    Tri(LA,RB,LB,Prior,Next,Next);
                    Edge(LA,LB,LO,L1,Prior,Next);
                    Edge(RA,RB,RO,R1,Prior,Next);
                }
                LA=LB; RA=RB; LO=L1; RO=R1; Prior=Next;
            }
        }
        void Arc(Point A,Point B,Point C,double Width,Tone Ink)
        {
            const Point N=Point(A.Y-C.Y,C.X-A.X).GetSafeNormal()*Width;
            const Point P=A+(B-A)*(2./3.),Q=C+(B-C)*(2./3.);
            Sweep({A,P-N*.66,Q-N*.66,C},{A,P+N*.66,Q+N*.66,C},Ink,Ink,8);
        }
    };
}

namespace VectraUI
{
    inline void DrawFounderPortrait(UCanvas* Canvas,float X,float Y,float W,const Vectra::FFounderProfile& F)
    {
        if(!Canvas || W<=0.f) return;
        using namespace FounderArt;
        FBrush P(X,Y,W);
        constexpr uint32 Pigments[]={0x32262A,0x693D2B,0xAD502B,0xD49D5F,0xAFB5BC};
        const Tone Skin=Pigment(Vectra::FounderSkin[FMath::Clamp(int32(F.Skin),0,5)]);
        const Tone Hair=Pigment(Pigments[FMath::Clamp(int32(F.HairColor),0,4)]);
        const Tone Shirt=Pigment(Vectra::FounderCotton[FMath::Clamp(int32(F.Shirt),0,5)]);
        const Tone Ink=Pigment(0x231C27),Warm=Pigment(0x752E2E),White=Pigment(0xFFF6E8);
        const Tone Shadow=Blend(Skin,Pigment(0x48191D),.41f);
        const Tone Deep=Blend(Skin,Pigment(0x34131D),.69f);
        const Tone Glow=Blend(Skin,Pigment(0xFFD5A1),.19f);
        const Tone Root=Blend(Hair,Pigment(0x141323),.52f);
        const Tone Silk=Blend(Hair,Pigment(0xFFDFBC),.115f);
        const Tone Cuff=Blend(Shirt,Pigment(0x121A21),.56f);
        const Tone Thread=Blend(Shirt,Pigment(0xFFF0CC),.17f);
        const int Style=int32(F.Hair);
        const bool Long=Style==3 || Style==5;
        const bool Fine=Long || Style==4;
        const double Chin=Fine ? 181. : 185.;

        // Silhouette behind the ears and shoulders.
        if(Long)
        {
            P.Oval(128,109,76,87,Root);
            for(double S:{-1.,1.})
            {
                if(Style==3)
                {
                    P.Oval(128+S*59,122,24,60,Root,S*.03);
                    P.Oval(128+S*60,143,22,36,Hair,S*.04);
                }
                else
                {
                    P.Oval(128+S*61,142,27,70,Root,-S*.15);
                    P.Oval(128+S*66,167,30,43,Hair,-S*.39);
                    P.Oval(128+S*64,188,34,31,Root,S*.15);
                }
            }
        }
        if(Style==4)
        {
            P.Oval(145,38,39,32,Root,-.25);
            P.Oval(140,34,35,27,Hair,-.26);
            P.Arc({113,39},{133,1},{167,20},7.,Silk);
            P.Oval(135,52,34,8,Shirt,-.14);
        }
        if(Style==2)
        {
            P.Oval(128,83,79,65,Root);
            for(int I=0;I<=12;++I)
            {
                const double A=I*UE_DOUBLE_PI/12.;
                P.Oval(128.-69.*FMath::Cos(A),97.-64.*FMath::Sin(A),
                    16.+I%3,18.+I%4,I<7 ? Hair : Root);
            }
        }

        // A chore jacket over a soft ribbed crew neck. Curves land flush
        // against the bottom of the supplied square without a clipping rect.
        P.Sweep({{128,182},{50,192},{24,201},{16,256}},
                {{128,182},{206,192},{232,201},{240,256}},Shirt,Cuff,18);
        P.Sweep({{128,185},{68,193},{53,210},{48,256}},
                {{128,185},{187,193},{199,210},{206,256}},Thread,Shirt);
        P.Sweep({{128,187},{106,189},{93,214},{85,256}},
                {{128,187},{150,189},{163,214},{171,256}},Cuff,Pigment(0x18242A));
        for(double S:{-1.,1.})
        {
            P.Sweep({{128+S*31,181},{128+S*48,190},{128+S*62,207},{128+S*38,256}},
                    {{128+S*31,181},{128+S*14,199},{128+S*25,231},{128+S*34,256}},
                    Thread,Shirt,9);
            P.Arc({128+S*65,204},{128+S*84,221},{128+S*85,255},2.5,Cuff);
        }
        P.Oval(128,198,34,24,Cuff);
        P.Oval(128,195,30,22,Shadow);
        P.Sweep({{101,148},{104,176},{103,190},{99,198}},
                {{155,148},{152,176},{153,190},{157,198}},Deep,Skin);
        P.Arc({100,201},{127,232},{156,201},3.,Thread);
        P.Oval(130,169,29,27,Deep,.06);

        for(double S:{-1.,1.})
        {
            P.Oval(128+S*58,122,14,20,Shadow,S*.22);
            P.Oval(128+S*59,120,12,18,Skin,S*.22);
            P.Oval(128+S*61,121,6,10,Deep.CopyWithNewOpacity(.59f),S*.28);
            P.Oval(128+S*59,126,5,6,Skin);
        }
        // Soft planes of cheek and jaw, lit from the upper left.
        const double Jaw=Fine ? 45. : 30.;
        P.Oval(128,93,61,63,Glow);
        P.Sweep({{67,91},{67,145},{Jaw+43,Chin-13},{122,Chin}},
                {{189,91},{190,145},{213-Jaw,Chin-13},{134,Chin}},Glow,Skin,16);
        P.Oval(128,Chin-9.,20,9.9,Skin);
        P.Sweep({{186,75},{190,143},{212-Jaw,Chin-13.},{139,Chin-2.}},
                {{186,75},{184,135},{200-Jaw,Chin-17.},{139,Chin-2.}},
                Shadow.CopyWithNewOpacity(.47f),Shadow.CopyWithNewOpacity(.70f));
        P.Oval(106,86,38,42,White.CopyWithNewOpacity(.14f),.2,true);
        for(double S:{-1.,1.})
            P.Oval(128+S*36,135,17,11,Pigment(0xD34B42).CopyWithNewOpacity(.27f),-.2*S,true);

        // The beard follows the jaw, leaving a shaped opening for the smile.
        if(F.FacialHair==2)
        {
            P.Sweep({{69,117},{76,158},{102,193},{129,190}},
                    {{69,117},{92,158},{119,144},{129,176}},Root,Hair);
            P.Sweep({{187,117},{180,158},{154,193},{127,190}},
                    {{187,117},{164,158},{137,144},{127,176}},Root,Hair);
            P.Oval(128,175,26,16,Hair);
            P.Oval(128,159,21,9,Skin);
            P.Arc({106,177},{122,188},{139,181},2.3,Silk);
        }

        // Almond eyes and individual catchlights retain a clear gaze when
        // reduced to the account badge. Keep the iris inside the almond.
        for(double S:{-1.,1.})
        {
            const double Ex=128+S*25.,Ey=112.+S*.43;
            const Tone Brow=Blend(Hair,Ink,.53f);
            P.Oval(Ex,Ey+2.4,17,10,Deep.CopyWithNewOpacity(.22f),0.,true);
            P.Sweep({{Ex-14,Ey},{Ex-7,Ey-11},{Ex+7,Ey-11},{Ex+14,Ey}},
                    {{Ex-14,Ey},{Ex-6,Ey+10},{Ex+7,Ey+10},{Ex+14,Ey}},Pigment(0xD5B8AA),White,10);
            P.Oval(Ex-.6,Ey-.44,7.25,7.38,Ink);
            P.Oval(Ex-.6,Ey+.28,5.98,6.,Pigment(0x764434));
            P.Oval(Ex-.74,Ey-.72,4.46,5.26,Pigment(0x1C1721));
            P.Oval(Ex-2.83,Ey-3.26,1.87,1.87,White);
            if(!P.Small) P.Oval(Ex+2.62,Ey+2.63,.92,.92,White.CopyWithNewOpacity(.85f));
            P.Arc({Ex-14.6,Ey+.34},{Ex-2,Ey-16.85},{Ex+14.6,Ey+.31},Fine ? 3.6 : 2.7,Ink);
            P.Arc({Ex-S*14,Ey-16},{Ex+S*4,Ey-24.3},{Ex+S*18,Ey-15.4},Fine ? 4.4 : 6.5,Brow);
            if(!P.Small)
            {
                P.Arc({Ex-11,Ey+8.7},{Ex,Ey+13.3},{Ex+10,Ey+8.4},1.22,Shadow);
                if(Fine) P.Arc({Ex+S*8,Ey-5.5},{Ex+S*14,Ey-.7},{Ex+S*17,Ey-6.3},1.84,Ink);
                for(int32 D=0;D<3;++D)
                    P.Oval(128+S*(28.+D*4.2),133.+(D%2)*2.,.89,.78,Deep.CopyWithNewOpacity(.38f));
            }
        }
        P.Sweep({{128,112},{130,124},{123,132},{120,136}},
                {{128,112},{128,124},{137,130},{136,136}},
                Shadow.CopyWithNewOpacity(0.f),Shadow.CopyWithNewOpacity(.77f));
        P.Oval(127,134.,7.5,5.1,Skin);
        P.Oval(125.4,132.,4.8,2.76,White.CopyWithNewOpacity(.35f),-.15,true);
        P.Arc({120,135},{128,142},{136,135},2.61,Deep);
        P.Oval(121,135.4,1.79,1.07,Deep);
        P.Oval(135,135.4,1.79,1.07,Deep);
        P.Oval(128,163,13,4.2,Deep.CopyWithNewOpacity(.24f),0.,true);
        P.Sweep({{109,150},{122,155},{134,156},{147,149}},
                {{109,150},{119,164},{137,165},{147,149}},Blend(Skin,Warm,.77f),Blend(Skin,Warm,.52f),12);
        P.Arc({109,150},{128,172},{147,149},6.7,Blend(Skin,Warm,.53f));
        P.Arc({108,149},{127,164},{148,148},4.,Deep);
        P.Arc({114,153},{128,162},{142,152.4},2.12,White);
        if(F.FacialHair)
        {
            for(double S:{-1.,1.})
            {
                P.Sweep({{128,143},{128+S*11,138},{128+S*19,148},{128+S*22,154}},
                        {{128,143},{128+S,152},{128+S*16,148},{128+S*22,154}},Hair,Root,9);
                if(!P.Small) P.Arc({128+S*4,144},{128+S*10,142},{128+S*16,148},1.24,Silk);
            }
        }

        // Front shapes are independent of complexion, brows and facial hair.
        if(Style==1)
        {
            P.Oval(130,53,60,27,Root,.19);
            P.Sweep({{66,114},{41,45},{91,9},{148,22}},
                    {{66,114},{83,55},{144,92},{148,22}},Hair,Root,17);
            P.Sweep({{72,74},{84,3},{133,35},{156,16}},
                    {{72,74},{112,60},{151,86},{156,16}},Hair,Root,14);
            P.Sweep({{149,49},{180,35},{201,62},{187,112}},
                    {{149,49},{161,70},{181,79},{187,112}},Hair,Root);
            P.Arc({76,62},{101,31},{146,37},4.1,Silk);
        }
        else if(Style==2)
        {
            P.Oval(125,56,62,26,Hair);
            for(int32 J=0;J<8;++J)
            {
                const double U=J/7.,A=69+118*U,B=89.-31.*FMath::Sin(U*UE_DOUBLE_PI);
                P.Oval(A,B,12.8,15.2,J%3 ? Hair : Root);
                if(!P.Small) P.Arc({A-9,B},{A-4,B-13},{A+7,B-7},2.73,Silk);
            }
        }
        else if(Fine)
        {
            const double Part=Style==4 ? 134. : 143.;
            for(double S:{-1.,1.})
            {
                const double Tip=Style==3 ? 154. : Style==4 ? 105. : 168.;
                P.Sweep({{Part,28},{128+S*41,13},{128+S*89,54},{128+S*61,Tip}},
                        {{Part,28},{Part+S*4,71},{128+S*60,56},{128+S*61,Tip}},
                        S<0 ? Hair : Root,Hair,18);
                P.Arc({Part+S*4,35},{128+S*51,30},{128+S*65,92},3.33,Silk);
                if(Style==5)
                {
                    P.Sweep({{128+S*68,92},{128+S*81,138},{128+S*34,147},{128+S*58,208}},
                            {{128+S*68,92},{128+S*56,144},{128+S*13,164},{128+S*58,208}},Hair,Root,15);
                }
            }
        }
        else
        {
            P.Arc({72,82},{124,-3},{185,82},9.,Shadow.CopyWithNewOpacity(.27f));
            P.Oval(108,61,24,10,White.CopyWithNewOpacity(.16f),-.45,true);
        }
        if(F.Glasses)
        {
            const bool Round=F.Glasses==1;
            const Tone Frame=Round ? Pigment(0x503D33) : Pigment(0x172632);
            P.Arc({121,111},{128,106},{135,111},4.08,Frame);
            for(double S:{-1.,1.})
            {
                const double CX=128+S*26.,CY=113.;
                P.Arc({CX+S*17,108},{CX+S*30,106},{CX+S*36,111},4.7,Frame);
                const int32 Count=P.Small ? 18 : 36;
                Point Prior(0.,0.),Outer(0.,0.),InnerAA(0.,0.),OuterAA(0.,0.);
                for(int32 K=0;K<=Count;++K)
                {
                    const double A=2.*UE_DOUBLE_PI*K/Count;
                    const Point N(FMath::Cos(A),FMath::Sin(A));
                    const double T=Round ? 1. : 1./FMath::Sqrt(FMath::Sqrt(
                        FMath::Square(N.X*N.X)+FMath::Square(N.Y*N.Y)));
                    const Point Shift=Point(N.X*18.8,N.Y*(Round ? 18.7 : 14.1))*T;
                    const Point Q=Point(CX,CY)+Shift,R=Q+N*(Round ? 2.13 : 3.13);
                    const Point C=Q-N*P.Feather,D=R+N*P.Feather;
                    if(K)
                    {
                        P.Tri(Prior,Q,R,Frame,Frame,Frame);
                        P.Tri(Prior,R,Outer,Frame,Frame,Frame);
                        P.Edge(Prior,Q,InnerAA,C,Frame,Frame);
                        P.Edge(Outer,R,OuterAA,D,Frame,Frame);
                    }
                    Prior=Q; Outer=R; InnerAA=C; OuterAA=D;
                }
                if(!P.Small) P.Arc({CX-16,112},{CX-12,102},{CX-6,102},2.6,White.CopyWithNewOpacity(.53f));
            }
        }
        Canvas->DrawItem(P.Batch);
        if(!P.Small)
        {
            // Small enamel pin on the jacket in the apartment's lime accent.
            FCanvasFill Pin(144);
            const float Unit=W/256.f;
            Pin.SoftRect(X+58*Unit,Y+224*Unit,15*Unit,13*Unit,3*Unit,Cuff);
            for(int32 K=0;K<3;++K)
                Pin.Segment(X+(61+3*K)*Unit,Y+233*Unit,X+(64+3*K)*Unit,Y+228*Unit,1.6f*Unit,Pigment(0xC0F65B),.54f);
            Pin.Flush(Canvas);
        }
    }
}
