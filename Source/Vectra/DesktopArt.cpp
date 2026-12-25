#include "DesktopArt.h"

#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "IdentityResources.h"
#include "WorkshopPalette.h"
#include <initializer_list>

namespace VectraUI::Artwork
{
    using FPoint=FVector2D;
    using FTint=FLinearColor;

    // Generate at the final pixel scale. A translucent one-pixel fringe keeps
    // sloping edges smooth, including when UI scale is non-integral.
    struct FDrawing
    {
        TArray<FCanvasUVTri>& Faces;
        FPoint Origin;
        double Scale;

        FPoint Pixel(double X,double Y) const { return Origin+FPoint(X,Y)*Scale; }

        void Tri(FPoint A,FPoint B,FPoint C,FTint A0,FTint B0,FTint C0)
        {
            auto& Face=Faces.AddDefaulted_GetRef();
            Face.V0_Pos=A; Face.V1_Pos=B; Face.V2_Pos=C;
            Face.V0_UV=Face.V1_UV=Face.V2_UV=FPoint::ZeroVector;
            Face.V0_Color=A0; Face.V1_Color=B0; Face.V2_Color=C0;
        }

        void Quad(FPoint A,FPoint B,FPoint C,FPoint D,FTint First,FTint Last)
        {
            Tri(A,B,C,First,First,Last);
            Tri(A,C,D,First,Last,Last);
        }

        void Edge(FPoint A,FPoint B,FTint A0,FTint B0,FPoint Out)
        {
            const FTint A1=A0.CopyWithNewOpacity(0.f),B1=B0.CopyWithNewOpacity(0.f);
            Tri(A,B,B+Out,A0,B0,B1);
            Tri(A,B+Out,A+Out,A0,B1,A1);
        }

        // Convex contours, in either winding. Vertex colors follow the same
        // vertical gradient at every corner, including the antialiased edge.
        void Shape(const FPoint* P,int Count,FTint Top,FTint Bottom,double Feather=1.)
        {
            double Low=P[0].Y,High=Low;
            FPoint Center(0.,0.);
            for(int I=0;I<Count;++I)
            {
                Low=FMath::Min(Low,P[I].Y);
                High=FMath::Max(High,P[I].Y);
                Center+=P[I];
            }
            Center/=double(Count);
            const auto Tint=[&](FPoint Q){return FMath::Lerp(Top,Bottom,float((Q.Y-Low)/FMath::Max(.001,High-Low)));};
            for(int I=0;I<Count;++I)
            {
                const FPoint A=P[I],B=P[(I+1)%Count];
                if(I>0 && I<Count-1) Tri(P[0],A,B,Tint(P[0]),Tint(A),Tint(B));
                const FPoint N=FPoint(A.Y-B.Y,B.X-A.X).GetSafeNormal();
                Edge(A,B,Tint(A),Tint(B),N*((N|(A-Center))<0. ? -Feather : Feather));
            }
        }

        void Poly(std::initializer_list<FPoint> P,FTint Start,FTint End)
        {
            Shape(P.begin(),int(P.size()),Start,End);
        }

        void Line(FPoint Start,FPoint End,double Width,FTint Color)
        {
            const FPoint Normal=FPoint(Start.Y-End.Y,End.X-Start.X).GetSafeNormal();
            const double W=FMath::Max(.35,(Width*Scale-.65)*.5);
            const FPoint Offset=Normal*W;
            Quad(Start-Offset,End-Offset,End+Offset,Start+Offset,Color,Color);
            Edge(Start-Offset,End-Offset,Color,Color,-Normal);
            Edge(Start+Offset,End+Offset,Color,Color,Normal);
        }

        void Rounded(double X,double Y,double W,double H,double Radius,FTint First,FTint Last)
        {
            const int N=FMath::Clamp(FMath::CeilToInt32(Radius*Scale*.75),7,15);
            FPoint Ring[64];
            for(int J=0;J<4;++J)
            {
                const double CX=X+(J==0||J==3 ? W-Radius : Radius);
                const double CY=Y+(J<2 ? H-Radius : Radius);
                for(int I=0;I<=N;++I)
                {
                    const double A=(J+double(I)/N)*UE_DOUBLE_PI*.5;
                    Ring[J*(N+1)+I]=Pixel(CX+Radius*FMath::Cos(A),CY+Radius*FMath::Sin(A));
                }
            }
            Shape(Ring,(N+1)*4,First,Last);
        }
    };

    // Cache geometry only, never the canvas or its resources. There are five
    // icon sizes per app and five catalogue cards. No texture streaming or
    // material compilation is needed when the player opens the computer.
    struct FStamp
    {
        FPoint Origin=FPoint::ZeroVector;
        double Scale=0.;
        TArray<FCanvasUVTri> Faces;

        template<class Paint>
        void Draw(UCanvas* Screen,double X,double Y,double Size,Paint Make,const FTexture* Image=nullptr)
        {
            if(!Screen || Size<=0.) return;
            if(Scale!=Size || Origin!=FPoint(X,Y))
            {
                Faces.Reset();
                Origin=FPoint(X,Y);
                Scale=Size;
                FDrawing Drawing{Faces,Origin,Scale};
                Make(Drawing);
            }
            if(Faces.IsEmpty()) return;
            const FPoint Zero=FPoint::ZeroVector;
            const FCanvasTileItem WhiteTile(Zero,FPoint(1.,1.),FTint::White);
            FCanvasTriangleItem Batch(Zero,Zero,Zero,Image ? Image : WhiteTile.Texture);
            Batch.BlendMode=SE_BLEND_Translucent;
            Swap(Batch.TriangleList,Faces);
            Screen->DrawItem(Batch);
            Swap(Batch.TriangleList,Faces);
        }
    };

    static void AppGlyph(FDrawing& D,int32 App)
    {
        const uint32 High[]={0x6ECFFF,0x53F0CA,0xFFBC63,0xBEA8FF,0xFF9B7B,0x22836C,0x66D8FF,0x1F3B36,0x4B3D86,0x21635A};
        const uint32 Low[]={0x1862EE,0x007E91,0xE54A23,0x5C38D0,0xCB174C,0x083339,0x3652BF,0x0D1B1C,0x1B1738,0x0E2B2A};
        const auto P=[&](double X,double Y){return D.Pixel(X,Y);};
        const auto Snow=Swatch(0xFCFEFF);
        const auto Rim=FTint::White.CopyWithNewOpacity(.38f);
        D.Rounded(1.,2.1,62.,62.,14.,FTint(0,0,0,.16f),FTint(0,0,0,.44f));
        D.Rounded(1.,.6,62.,62.,14.,Swatch(High[App-1]),Swatch(Low[App-1]));
        D.Rounded(1.8,1.3,60.4,60.,13.2,Rim,FTint(1,1,1,.04f));
        D.Rounded(2.5,2.5,59.,58.,12.5,Swatch(High[App-1]),Swatch(Low[App-1]));

        if(App==1)
        {
            // Folded paper and an inset flap over a deep blue pocket.
            D.Rounded(10,17.7,44,32.2,4.5,Swatch(0x3675C2),Swatch(0x184D95));
            D.Rounded(10,16,44,32,4.5,Swatch(0xEDF8FF),Swatch(0x96C8FF));
            D.Poly({P(11.6,46.3),P(32,29),P(52.4,46.3),P(50.6,47.8),P(13.4,47.8)},
                Swatch(0xB6D9FF),Snow);
            D.Poly({P(10.4,19.2),P(53.6,19.2),P(53.6,22.5),P(32,38.3),P(10.4,22.5)},
                Swatch(0x3477E6),Swatch(0x2055BB));
            D.Poly({P(10.9,18.7),P(13.5,16),P(50.5,16),P(53.1,18.7),P(32,34.1)},
                Snow,Swatch(0xD3EDFF));
        }
        else if(App==2)
        {
            // A compass rose with a warm leading needle and a white counterweight.
            D.Rounded(9.5,10.6,45.,45.,22.5,Swatch(0x0B919A),Swatch(0x07536F));
            D.Rounded(9.5,9.2,45.,45.,22.5,Snow,Swatch(0xA8FFFF));
            D.Rounded(13.1,12.8,37.8,37.8,18.9,Swatch(0x084F72),Swatch(0x0F9AAF));
            if(D.Scale>.8)
                for(int I=0;I<12;++I)
                {
                    const double T=I*UE_DOUBLE_PI/6.;
                    const FPoint V(FMath::Cos(T),FMath::Sin(T));
                    D.Line(P(32,31.7)+V*(D.Scale*14.8),P(32,31.7)+V*(D.Scale*17.8),1.3,Swatch(0x83EADD));
                }
            D.Poly({P(19,44.7),P(27,26.5),P(37,36.7)},Snow,Swatch(0xB6FFF1));
            D.Poly({P(27,26.5),P(45,18.6),P(37,36.7)},Swatch(0xFFD178),Swatch(0xFF5B38));
            D.Rounded(28.9,28.6,6.2,6.2,3.1,Snow,Snow);
        }
        else if(App==3)
        {
            // Taped carton viewed along the same seam as the shipping prop.
            D.Poly({P(11,21),P(32,10.7),P(53,21),P(32,31.4)},Snow,Swatch(0xFFE1AC));
            D.Poly({P(11,21),P(32,31.4),P(32,54),P(11,42.5)},Swatch(0xFFEABF),Swatch(0xFFB35A));
            D.Poly({P(32,31.4),P(53,21),P(53,42.5),P(32,54)},Swatch(0xE58C32),Swatch(0xA5311A));
            D.Poly({P(18.2,17.5),P(24.8,14.3),P(45.8,24.6),P(39.2,27.8)},
                Swatch(0xD57636),Swatch(0xB94A25));
            D.Poly({P(39.2,27.8),P(45.8,24.6),P(45.8,33.5),P(39.2,36.7)},Swatch(0xFFE0A3),Snow);
            D.Line(P(15.5,36.2),P(24.8,40.8),2.6,Swatch(0xB25A28));
        }
        else if(App==4)
        {
            // A shared round joint covers the wedge between oblique segments.
            // The arrowhead overlaps the shaft even at taskbar scale.
            const FTint Pale=Swatch(0xD9C9FF);
            for(int I=0;I<3;++I)
                D.Rounded(12.+I*15.,40.-6.5*I,10.,11.+6.5*I,2.,Snow,Pale);
            const FPoint Steps[]={P(12.5,33),P(23,23.5),P(32,26.5),P(47,15)};
            for(int I=0;I<3;++I) D.Line(Steps[I],Steps[I+1],4.2,Snow);
            D.Rounded(10.4,30.9,4.2,4.2,2.1,Snow,Snow);
            D.Rounded(20.9,21.4,4.2,4.2,2.1,Snow,Snow);
            D.Rounded(29.9,24.4,4.2,4.2,2.1,Snow,Snow);
            D.Poly({P(39.,11.9),P(52.5,11.),P(49.7,24.)},Snow,Snow);
        }
        else if(App==5)
        {
            // A pocket cinema with a recessed screen and coral playhead.
            D.Rounded(8.5,14.5,47,37,9,Swatch(0xE74850),Swatch(0xA31648));
            D.Rounded(8.5,12.5,47,37,9,Snow,Swatch(0xFFE2CD));
            D.Poly({P(26,21),P(43,31),P(26,41)},Swatch(0xFB684E),Swatch(0xCF194B));
        }
        else if(App==6)
        {
            // Two solder pads and a bent copper trace, like the puzzle.
            const FTint Gold=Swatch(0xFFCE6D), Lit=Swatch(0xBAFF62), Dark=Swatch(0x104040);
            const FTint Trace=Swatch(0x57B7A1);
            D.Line(P(11,15),P(19,15),2.4,Trace);
            D.Line(P(18,14),P(18,28),2.4,Trace);
            D.Line(P(41,36),P(41,51),2.4,Trace);
            D.Line(P(40,50),P(53,50),2.4,Trace);
            D.Rounded(15,42,17,5,2.5,Lit,Lit);
            D.Rounded(27,17,5,30,2.5,Lit,Lit);
            D.Rounded(27,17,22,5,2.5,Lit,Lit);
            for (int I=0; I<2; ++I)
            {
                const double U=I ? 48. : 15., V=I ? 19.5 : 44.5;
                const FTint Pin=I ? Lit : Gold;
                D.Rounded(U-7,V-7,14,14,7,Pin,Pin);
                D.Rounded(U-3.2,V-3.2,6.4,6.4,3.2,Dark,Dark);
            }
        }
        else if(App==7)
        {
            // A folded paper glider banking above the cloud shelf.
            const FTint Cloud=Swatch(0xA1E0FF);
            D.Rounded(34,45,21,6,3,Cloud,Cloud);
            D.Rounded(40,39,11,11,5.5,Cloud,Cloud);
            D.Poly({P(9,30),P(54,10),P(40,41)},Snow,Swatch(0xD6F9FF));
            D.Poly({P(22,35),P(54,10),P(28,37),P(22,48)},Swatch(0x7FC3FE),Swatch(0xA0DCFF));
            D.Poly({P(22,48),P(28,36),P(32,38)},Swatch(0x404BB1),Swatch(0x6985F2));
            D.Line(P(10,44),P(17,37),2.4,Snow);
            D.Line(P(12,51),P(17,46),2.4,Snow);
        }
        else if(App==8)
        {
            // Workshop: stepped PCB progression path with glowing nodes.
            const FTint Lime=Swatch(0xC0F65B), LimeLow=Swatch(0x88CE36), Rail=Swatch(0x2F5E52);
            D.Line(P(16,45),P(32,45),3.2,Rail);
            D.Line(P(32,45),P(32,32),3.2,Rail);
            D.Line(P(32,32),P(48,32),3.2,LimeLow);
            D.Line(P(48,32),P(48,19),3.2,Lime);
            D.Rounded(9.5,39.5,13,13,4.2,FTint(0,0,0,.28f),FTint(0,0,0,.4f));
            D.Rounded(9.5,38.5,13,13,4.2,Lime,LimeLow);
            D.Rounded(25.5,26.5,13,13,4.2,FTint(0,0,0,.28f),FTint(0,0,0,.4f));
            D.Rounded(25.5,25.5,13,13,4.2,Lime,LimeLow);
            D.Rounded(41.5,13.5,13,13,4.2,FTint(0,0,0,.28f),FTint(0,0,0,.4f));
            D.Rounded(41.5,12.5,13,13,4.2,Snow,Swatch(0xD8ECDF));
            D.Rounded(13.5,42.5,5,5,1.5,Swatch(0x11241E),Swatch(0x11241E));
            D.Rounded(29.5,29.5,5,5,1.5,Swatch(0x11241E),Swatch(0x11241E));
            D.Rounded(45.5,16.5,5,5,1.5,LimeLow,Swatch(0x63A326));
        }
        else if(App==9)
        {
            // After Hours: glowing crescent moon and lime arcade spark.
            const FTint MoonHi=Swatch(0xEFE4FF), MoonLo=Swatch(0xB89CF5), Lime=Swatch(0xC0F65B);
            D.Rounded(11.5,12.2,41,41,20.5,FTint(0,0,0,.24f),FTint(0,0,0,.38f));
            D.Rounded(11.5,10.8,41,41,20.5,MoonHi,MoonLo);
            D.Rounded(23.5,6.5,33,33,16.5,Swatch(0x3B2E69),Swatch(0x211B40));
            D.Rounded(40.8,14.5,3.4,15,1.7,Lime,Swatch(0x8FE042));
            D.Rounded(35.,20.3,15,3.4,1.7,Lime,Swatch(0x8FE042));
            D.Rounded(16,45.5,4,4,2,Swatch(0xDFC9FF),Swatch(0x9E85DA));
            D.Rounded(49,40.5,3,3,1.5,Lime,Lime);
        }
        else if(App==10)
        {
            // SecondSpin: vinyl/turntable disc with warm cream rim and tonearm.
            const FTint CreamHi=Swatch(0xFFE8BC), CreamLo=Swatch(0xE8B46D), Groove=Swatch(0x0F2B28);
            const FTint Lime=Swatch(0xC0F65B);
            D.Rounded(11,12.6,42,42,21,FTint(0,0,0,.26f),FTint(0,0,0,.4f));
            D.Rounded(11,11,42,42,21,CreamHi,CreamLo);
            D.Rounded(16.5,16.5,31,31,15.5,Swatch(0x1B4A44),Groove);
            D.Rounded(20.5,20.5,23,23,11.5,Swatch(0x255E56),Swatch(0x12322E));
            D.Rounded(25.5,25.5,13,13,6.5,Lime,Swatch(0x89CF38));
            D.Rounded(29.8,29.8,4.4,4.4,2.2,Groove,Groove);
            D.Line(P(47.5,15.5),P(51.,28.),2.6,Snow);
            D.Line(P(51.,28.),P(40.5,29.5),2.4,Snow);
            D.Rounded(44.5,12.5,6,6,3,Snow,Swatch(0xD8E6DF));
        }
        else
        {
            // Cecil Pantry: crisp green tote bag with lime handle and check mark.
            const FTint Spring=Swatch(0xC0ED9A), SpringLo=Swatch(0x7FC95E), Ink=Swatch(0x10241E);
            D.Rounded(21.5,11.,21.,19.,9.5,Spring,SpringLo);
            D.Rounded(25.5,15.,13.,14.,6.,Ink,Ink);
            D.Rounded(12.,22.8,40.,31.,7.,FTint(0,0,0,.26f),FTint(0,0,0,.42f));
            D.Rounded(12.,21.,40.,31.,7.,Spring,SpringLo);
            D.Rounded(15.5,24.5,33.,24.,4.5,Swatch(0x18382F),Ink);
            D.Line(P(23.5,37.),P(29.5,42.5),3.2,Spring);
            D.Line(P(29.5,42.5),P(40.5,31.),3.2,Snow);
        }
    }
}

void VectraUI::DrawAppIcon(UCanvas* Screen,int32 App,float X,float Y,float Size,float Scale)
{
    if(App<1 || App>11) return;
    static Artwork::FStamp Cache[11][5];
    // Group by role so a notification cannot evict the dock's smaller glyph.
    const int32 Role=Size<=26 ? 0 : Size<=28 ? 1 : Size<=34 ? 2 : Size<=44 ? 3 : 4;
    Cache[App-1][Role].Draw(Screen,X,Y,Size*Scale/64.,[App](Artwork::FDrawing& D){ Artwork::AppGlyph(D,App); });
}

namespace VectraUI::Artwork
{
    // A single oblique view and softbox light keep all five pieces visually
    // comparable. Detail follows the delivered components and the bench model.
    struct FProduct
    {
        FDrawing& D;
        const FTint Black=Swatch(0x080F18), Rubber=Swatch(0x161F2C), GraphiteEdge=Swatch(0x344150);
        const FTint Steel=Swatch(0x859BB1), Silver=Swatch(0xD4E5F0), Bright=Swatch(0xF5FCFF);
        const FTint Solder=Swatch(0xFFD07D), Brass=Swatch(0xC97828), Pipe=Swatch(0xAD4E23);
        const FTint Mask=Swatch(0x0E6857), Dark=Swatch(0x0A332D), Trace=Swatch(0x50B096);
        const FTint Green=Swatch(0xBEF044);

        FPoint P(double U,double V,double Z=0.) const
        {
            return D.Pixel(U-.225*V,.088*U+.81*V-Z);
        }

        void Plate(double X,double Y,double W,double H,double Z,FTint Tint)
        {
            D.Quad(P(X,Y,Z),P(X+W,Y,Z),P(X+W,Y+H,Z),P(X,Y+H,Z),Tint,Tint);
        }

        void FeatheredQuad(FPoint A,FPoint B,FPoint C,FPoint D0,FTint Top,FTint Bottom)
        {
            D.Quad(A,B,C,D0,Top,Bottom);
            const FPoint Center=(A+B+C+D0)*.25;
            const FPoint Pts[4]={A,B,C,D0};
            const FTint Tints[4]={Top,Top,Bottom,Bottom};
            for(int I=0;I<4;++I)
            {
                const FPoint Q0=Pts[I], Q1=Pts[(I+1)&3];
                const FPoint N=FPoint(Q0.Y-Q1.Y,Q1.X-Q0.X).GetSafeNormal();
                D.Edge(Q0,Q1,Tints[I],Tints[(I+1)&3],N*((N|(Q0-Center))<0. ? -.85 : .85));
            }
        }

        void Block(double X,double Y,double W,double H,double Top,double Depth,FTint Face,FTint Base,FTint Side)
        {
            const double End=X+W,Front=Y+H,Bottom=Top-Depth;
            const bool Big=W*D.Scale>6. || H*D.Scale>6.;
            if(Big)
            {
                FeatheredQuad(P(X,Front,Top),P(End,Front,Top),P(End,Front,Bottom),P(X,Front,Bottom),Side,Black);
                FeatheredQuad(P(End,Y,Top),P(End,Front,Top),P(End,Front,Bottom),P(End,Y,Bottom),Base,Side);
                FeatheredQuad(P(X,Y,Top),P(End,Y,Top),P(End,Front,Top),P(X,Front,Top),Face,Base);
            }
            else
            {
                D.Quad(P(X,Front,Top),P(End,Front,Top),P(End,Front,Bottom),P(X,Front,Bottom),Side,Black);
                D.Quad(P(End,Y,Top),P(End,Front,Top),P(End,Front,Bottom),P(End,Y,Bottom),Base,Side);
                D.Quad(P(X,Y,Top),P(End,Y,Top),P(End,Front,Top),P(X,Front,Top),Face,Base);
            }
        }

        void Disc(double X,double Y,double Radius,double Z,FTint Inside,FTint Outside)
        {
            const int N=Radius>18 ? 72 : Radius>5 ? 40 : 14;
            const auto Center=P(X,Y,Z);
            FPoint Prev=P(X+Radius,Y,Z);
            for(int K=1;K<=N;++K)
            {
                const double A=K*2.*UE_DOUBLE_PI/N;
                const auto Next=P(X+Radius*FMath::Cos(A),Y+Radius*FMath::Sin(A),Z);
                D.Tri(Center,Prev,Next,Inside,Outside,Outside);
                if(Radius>5)
                {
                    const FPoint EdgeN=FPoint(Prev.Y-Next.Y,Next.X-Prev.X).GetSafeNormal();
                    const double Sign=(EdgeN|(Prev-Center))<0. ? -.85 : .85;
                    D.Edge(Prev,Next,Outside,Outside,EdgeN*Sign);
                }
                Prev=Next;
            }
        }

        void Studio(double W,double H)
        {
            D.Rounded(-157,-62,314,124,5,Swatch(0x53667A),Swatch(0x27323F));
            // Project a contact shadow with a soft penumbra under each item.
            const FTint Tint(0,0,0,.45f);
            const FPoint Contact[]={P(-W,-H,-5),P(W,-H,-5),P(W,H,-5),P(-W,H,-5)};
            D.Shape(Contact,4,Tint,Tint,6.*D.Scale);
        }

        void Board(bool Compact,bool SlotPowered)
        {
            Studio(115,41);
            Block(-117,-44,234,86,4,4,Mask,Dark,Trace);
            Block(-79,41,86,8,4,3,Dark,Mask,Black);
            for(int I=0;I<30;++I) if(I!=7)
                Block(-77+2.8*I,41,2.27,7,4.5,.6,Solder,Brass,Pipe);

            for(double Sign : {-1.,1.})
            {
                for(int J=0;J<11;++J)
                {
                    const double V=-33.+6.28*J;
                    const auto End=P(Sign*61,V,4);
                    D.Line(P(Sign*22,V*.66,4),P(Sign*48,V*.66,4),1.05,Trace);
                    D.Line(P(Sign*48,V*.66,4),End,1.05,Trace);
                    D.Line(End,P(Sign*101,V,4),1.0,Trace);
                    Block(Sign*73-4.,V-2.5,8.,4.8,6,2,Steel,Rubber,Black);
                    Block(Sign*62-3.,V-2.,6.,4.,6,2,GraphiteEdge,Black,Black);
                    Plate(Sign*89-1.9,V-1.2,3.8,2.4,5,Solder);
                }
                // VX 10 has four footprints. VX 90 adds four side positions.
                for(double Side : {-1.,1.})
                {
                    for(int Axis=Compact ? 1 : 0;Axis<2;++Axis)
                    {
                        const double U=Axis ? Sign*10. : Sign*36.;
                        const double V=Axis ? Side*32. : Side*10.;
                        Plate(U-8.7,V-8.4,17.4,16.8,4,Rubber);
                        for(int R=0;R<5;++R) for(int C=0;C<5;++C)
                            Plate(U-7.+R*3.,V-7.+C*3.,1.9,1.8,4,Solder);
                    }
                    Disc(Sign*107,Side*35,4.5,4,Brass,Solder);
                    Disc(Sign*107,Side*35,2.65,4,Black,Rubber);
                }
            }
            Block(-22,-22,44,44,5,1,GraphiteEdge,Black,Black);
            for(int U=-6;U<=6;++U) for(int V=-6;V<=6;++V)
                if(FMath::Abs(U)>2 || FMath::Abs(V)>2) Plate(U*3.-.88,V*3.-.88,1.73,1.73,5,Solder);
            Block(-117,-44,4,86,10,9,Bright,Steel,GraphiteEdge);
            for(int I=0;I<4;++I) Block(-112.,-35.+I*19.,9.,13.,9.,6.,Silver,Steel,Black);
            if(!SlotPowered)
            {
                Block(66,-45,29,10,9,6,GraphiteEdge,Black,Rubber);
                for(int J=0;J<6;++J) Plate(69.+4*J,-43,2.4,5,9,Black);
            }
        }

        void Processor()
        {
            Studio(55,53);
            Block(-57,-55,114,110,2,5,Mask,Dark,Black);
            for(double Side : {-1.,1.})
            {
                for(int I=0;I<13;++I)
                {
                    const double V=-40.+6.4*I;
                    for(int Axis=0;Axis<2;++Axis)
                    {
                        const double X=Axis ? V : Side*50.,Y=Axis ? Side*49. : V;
                        Block(X-2.,Y-2.8,4.,5.6,4.,2.,Silver,Steel,Black);
                        Plate(X-2.,Y-1.5,4.,3.,4.,GraphiteEdge);
                    }
                }
                Disc(Side*51.,-50.,2.2,3.,Solder,Brass);
            }
            Block(-43,-42,86,84,6,4,GraphiteEdge,Black,Black);
            Block(-37,-36,74,72,9,4,Bright,Steel,GraphiteEdge);
            D.Poly({P(-34,-33,9),P(34,-33,9),P(34,33,9),P(-34,33,9)},Swatch(0x71D5DC),Swatch(0x16365E));
            for(int I=0;I<12;++I)
            {
                const double X=-30+5.*I;
                D.Line(P(X,-31,9),P(X,31,9),.53,FTint(.14f,.69f,.91f,.15f));
            }
            const FTint Gleam(1.f,1.f,1.f,.49f),Tint(.41f,.86f,1.f,.03f);
            D.Poly({P(-33,-32,9),P(-13,-32,9),P(32,28,9),P(32,32,9),P(11,32,9)},Gleam,Tint);
            D.Poly({P(-9,-32,9),P(-5,-32,9),P(33,19,9),P(33,24,9)},Gleam,Tint);
            for(int I=0;I<3;++I) D.Line(P(-12.+I*7.,8.,9),P(-4.+I*7.,-8.,9),4.,Silver);
            D.Poly({P(-55.,42.,3),P(-44.,53.,3),P(-55.,53.,3)},Solder,Brass);
        }

        void Memory(int32 PackageGB)
        {
            Studio(66,49);
            for(int I=0;I<16;++I) Disc(-60.+I*8.,49,3.1,-4,Silver,Steel);
            Block(-68,-49,136,98,1,6,Solder,Brass,Pipe);
            Block(-66,-48,132,96,8,8,Swatch(0x3E515F),Black,GraphiteEdge);
            D.Line(P(-65,-47,8),P(65,-47,8),1.3,Steel);
            D.Line(P(-65,-47,8),P(-65,47,8),1.3,Steel);
            Disc(-53,-35,4.2,8,Steel,Black);
            Disc(-53,-35,2.95,8,Black,GraphiteEdge);
            for(int I=0;I<3;++I)
                D.Line(P(-44.+7*I,6,8),P(-36.+7*I,-15,8),4.,I==1 ? Silver : Green);

            // Print the capacity of one package, separate from total VRAM.
            const auto Etch=[&](double U,double V,double W,double H){Plate(U,V,W,H,8,Silver);};
            if(PackageGB==2)
            {
                Etch(-13,-15,16,3.4); Etch(-.5,-15,3.5,12);
                Etch(-13,-6.2,16,3.4); Etch(-13,-6.2,3.5,12);
                Etch(-13,2.6,16,3.4);
            }
            else
            {
                Etch(-13,-15,3.6,14); Etch(-13,-4,16,3.6); Etch(-3,-15,3.6,21);
            }
            Etch(8,-15,15,3.4); Etch(8,-15,3.5,21); Etch(8,2.6,15,3.4);
            Etch(19.5,-5.5,3.5,11.5); Etch(15,-6,8,3.3);
            // A solid upright and two unequal bowls distinguish the B from an 8.
            Etch(29,-15,3.5,21);
            Etch(29,-15,8,3.4); Etch(29,-6.2,9.5,3.4); Etch(29,2.6,9.5,3.4);
            for(int I=0;I<2;++I)
            {
                const double X=37.+I*1.5, Y=-8.9+I*8.8;
                const auto ArcPoint=[&](int Step,double Radius){
                    const double Angle=(Step/10.-.5)*UE_DOUBLE_PI;
                    return P(X+Radius*FMath::Cos(Angle),Y+Radius*FMath::Sin(Angle),8);
                };
                for(int J=0;J<10;++J)
                    D.Quad(ArcPoint(J,6.1),ArcPoint(J+1,6.1),ArcPoint(J+1,2.7),ArcPoint(J,2.7),Silver,Silver);
            }
            for(int I=0;I<21;++I)
            {
                const double U=-42.+I*4.1;
                Plate(U,16.,I%3==0 ? 2.8 : 1.5,5.,8,Steel);
            }
            Plate(-42,26,42.,1.4,8,Steel);
        }

        void Heatsink()
        {
            Studio(116,39);
            Block(-114,-26,228,68,2,6,Steel,GraphiteEdge,Black);
            for(int I=0;I<4;++I)
            {
                const double V=-18.+16*I;
                Block(-126,V,252,9,10,7,Solder,Pipe,Brass);
                Plate(-126,V+1.5,252,1.7,10,Silver);
            }
            for(int I=0;I<45;++I)
            {
                const double U=-112.+5.*I;
                Block(U,-26,2.2,68,23,21,Silver,Steel,GraphiteEdge);
                D.Line(P(U,-26,23),P(U,42,23),1.1,Bright);
                D.Line(P(U,41.8,23),P(U,41.8,1),1.1,Steel);
            }
            for(double S : {-1.,1.})
            {
                Block(S*78-2.,-26.,5.,68.,24.,2.,Solder,Brass,Pipe);
                Block(S*111-2.,-26.,5.,68.,24.,2.,Bright,Silver,GraphiteEdge);
            }
            Block(-24,43,48,6,13,11,Solder,Pipe,Brass);
            Plate(-24,43.5,48,1.9,13,Silver);
            D.Line(P(-16,49,8),P(16,49,8),2.,Brass);
        }

        void Rotor(double U)
        {
            Disc(U,0,44.,5,Steel,Silver);
            Disc(U,0,42.7,5,GraphiteEdge,Black);
            Disc(U,0,41.3,5,Rubber,Black);
            const auto Tip=[&](double A,double R){return P(U+R*FMath::Cos(A),R*FMath::Sin(A),6.);};
            for(int I=0;I<11;++I)
            {
                const double A=2.*UE_DOUBLE_PI*I/11.;
                // Each three-section airfoil curves away from the hub. The
                // negative gap, brushed leading edge and darker root survive
                // downsampling even when the product is only 200 pixels wide.
                const float Light=float(.5+.5*FMath::Cos(A+1.75));
                const FTint Face=FMath::Lerp(Swatch(0x344457),Swatch(0x73879D),Light);
                const FTint Lip=FMath::Lerp(Swatch(0x7892AB),Swatch(0xBFD4E2),Light);
                const auto A0=Tip(A,12.), A1=Tip(A+.06,23.), A2=Tip(A+.24,34.), A3=Tip(A+.40,40.2);
                const auto B0=Tip(A+.36,12.), B1=Tip(A+.45,23.), B2=Tip(A+.63,34.), B3=Tip(A+.72,39.1);
                D.Quad(A0,B0,B1,A1,GraphiteEdge,Face);
                D.Quad(A1,B1,B2,A2,Face,Face);
                D.Quad(A2,B2,B3,A3,Face,GraphiteEdge);
                D.Line(A0,A1,1.,Steel);
                D.Line(A1,A2,1.3,Lip);
                D.Line(A2,A3,1.5,Lip);
                D.Line(A3,B3,1.1,Steel);
            }
            Disc(U,0,15.,6,Black,GraphiteEdge);
            Disc(U,0,13.9,7,Steel,Silver);
            Disc(U,0,12.3,7,Rubber,Black);
        }

        void HubPrints()
        {
            // The original processor icon follows the same oblique projection
            // as each fan. Keep the texture resource outside the stamp cache.
            const FPoint UV[]={{0,0},{1,0},{1,1},{0,1}};
            for(double Hub : {-65.,65.})
            {
                const auto Corner=[&](int I){return P(Hub+(UV[I].X-.5)*19.,(UV[I].Y-.5)*19.,7.);};
                for(int J=1;J<3;++J)
                {
                    D.Tri(Corner(0),Corner(J),Corner(J+1),FTint::White,FTint::White,FTint::White);
                    auto& Face=D.Faces.Last();
                    Face.V0_UV=UV[0]; Face.V1_UV=UV[J]; Face.V2_UV=UV[J+1];
                }
            }
        }

        void Shroud()
        {
            Studio(121,46);
            Block(-123,-47,246,94,3,9,Steel,GraphiteEdge,Black);
            Block(-122,-46,244,92,5,3,GraphiteEdge,Rubber,GraphiteEdge);
            D.Line(P(-121,-46,5),P(121,-46,5),1.6,Silver);
            D.Line(P(-121,46,5),P(121,46,5),1.,Steel);
            D.Line(P(-66,47,-.4),P(106,47,-.4),2.,Green);
            D.Poly({P(-29,-46,5),P(-8,-46,5),P(29,46,5),P(8,46,5)},Bright,Steel);
            D.Line(P(-31,-46,5),P(6,46,5),2.3,Green);
            D.Line(P(-6,-46,5),P(31,46,5),1.2,Black);
            for(double S : {-1.,1.})
            {
                for(int I=0;I<14;++I)
                    D.Line(P(S*116-1.,-34+I*4.9,5),P(S*116+1.,-31+I*4.9,5),3.,Black);
                for(double End : {-1.,1.})
                {
                    const double X=S*116.,Y=End*40.;
                    Disc(X,Y,3.3,5,Steel,Black);
                    Disc(X,Y,2.,5,Silver,Steel);
                    D.Line(P(X-1.5,Y-.7,5),P(X+1.5,Y+.7,5),.9,Black);
                }
                Rotor(S*65.);
            }
        }
    };
}

void VectraUI::DrawRetailPart(UCanvas* Screen,int32 PartId,float X,float Y,float Scale,
                              int32 PackageGB,bool SlotPowered)
{
    if(PartId<0 || PartId>4) return;
    // Resuming a different company can change the product without changing
    // its screen position. Give each distinct PCB and memory stamp a key.
    static Artwork::FStamp Cache[8];
    const int32 Key=PartId==0 && PackageGB==2 ? (SlotPowered ? 5 : 6) :
        PartId==2 && PackageGB==2 ? 7 : PartId;
    Cache[Key].Draw(Screen,X,Y,Scale,[PartId,PackageGB,SlotPowered](Artwork::FDrawing& Drawing)
    {
        Artwork::FProduct Product{Drawing};
        switch(PartId)
        {
            case 0: Product.Board(PackageGB==2,SlotPowered); break;
            case 1: Product.Processor(); break;
            case 2: Product.Memory(PackageGB); break;
            case 3: Product.Heatsink(); break;
            case 4: Product.Shroud(); break;
        }
    });
    if(PartId==4)
    {
        auto* Logo=StudioLogo(true);
        if(!Logo || !Logo->GetResource()) return;
        static Artwork::FStamp Prints;
        Prints.Draw(Screen,X,Y,Scale,[](Artwork::FDrawing& Drawing){
            Artwork::FProduct{Drawing}.HubPrints();
        },Logo->GetResource());
    }
}
