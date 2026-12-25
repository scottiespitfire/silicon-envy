#pragma once
#include "WorkshopPalette.h"
#include "WorkshopType.h"
#include "WorkshopShapes.h"
#include "IdentityResources.h"
#include "Engine/Texture2D.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "Fonts/FontMeasure.h"

namespace VectraUI
{
    // Opt-in palette for approved screens. Old station colors remain local.
    inline const FLinearColor StudioInk=Swatch(0x101719);
    inline const FLinearColor StudioLime=Swatch(0xC0F65B);
    inline const FLinearColor StudioWhite=Swatch(0xFBF9F0);
    inline const FLinearColor StudioBody=Swatch(0xF3F4EE);
    inline const FLinearColor StudioMuted=Swatch(0xB1C0C0);
    inline const FLinearColor StudioPanel=Swatch(0x182225);
    inline const FLinearColor StudioRule=Swatch(0x394748);

    // All coordinates are logical pixels, projected once at final display
    // resolution. Type anchors are vertically centered. Glyphs stay at 1:1.
    class FStudioUI
    {
        UCanvas* Target;
        float X0,Y0,S;
        TSharedRef<FSlateFontMeasure> Measure;
        FVector2D Pos(float X,float Y) const
        {
            return FVector2D(FMath::RoundToFloat(X0+X*S),FMath::RoundToFloat(Y0+Y*S));
        }
        void Write(const FString& Str,float X,float MidY,float Size,FLinearColor Tint,
                   float Align,float Limit,FSlateFontInfo Font) const
        {
            if (Str.IsEmpty() || Size<=0) return;
            FVector2D Extent=Measure->Measure(Str,Font);
            if (Limit>0 && Extent.X>S*Limit)
            {
                Font.Size=FMath::Max(7.f,FMath::FloorToFloat(Font.Size*S*Limit/float(Extent.X)));
                Extent=Measure->Measure(Str,Font);
            }
            const FVector2D Origin(FMath::RoundToDouble(X0+X*S-Align*Extent.X),
                                   FMath::RoundToDouble(Y0+MidY*S-Extent.Y*.5));
            FCanvasTextItem Glyphs(Origin,FText::FromString(Str),Font,Tint);
            Target->DrawItem(Glyphs);
        }
    public:
        FStudioUI(UCanvas* InTarget,float Left,float Top,float Scale)
            :Target(InTarget),X0(Left),Y0(Top),S(Scale),
             Measure(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()) {}
        void Rect(float X,float Y,float W,float H,FLinearColor Color) const
        {
            if (W<=0 || H<=0) return;
            const auto A=Pos(X,Y), B=Pos(X+W,Y+H);
            FCanvasTileItem Tile(A,FVector2D(FMath::Max(1.,B.X-A.X),FMath::Max(1.,B.Y-A.Y)),Color);
            Tile.BlendMode=SE_BLEND_Translucent;
            Target->DrawItem(Tile);
        }
        void Line(float X,float Y,float X2,float Y2,FLinearColor Color,float Width=1.f) const
        {
            FCanvasLineItem Edge(Pos(X,Y),Pos(X2,Y2));
            Edge.SetColor(Color);
            Edge.LineThickness=FMath::Max(1.f,Width*S);
            Target->DrawItem(Edge);
        }
        void Type(const FString& Str,float X,float MidY,float Height,FLinearColor Tint,
                  int32 Weight=600,float Align=0.f,float Limit=0.f) const
        {
            Write(Str,X,MidY,Height,Tint,Align,Limit,StudioFace(S,Height,Weight));
        }
        void Body(const FString& Str,float X,float MidY,float Height,FLinearColor Tint,
                  float Align=0.f,float Limit=0.f) const
        {
            Write(Str,X,MidY,Height,Tint,Align,Limit,TextFace(S,Height));
        }
        void Chip(float X,float Y,float W,float H,FLinearColor Color,float Cut=9.f) const
        {
            // Opposite cut corners, batched as one convex polygon.
            Cut=FMath::Clamp(Cut,0.f,FMath::Min(W,H)*.5f);
            const FVector2D V[]={Pos(X,Y),Pos(X+W-Cut,Y),Pos(X+W,Y+Cut),
                                  Pos(X+W,Y+H),Pos(X+Cut,Y+H),Pos(X,Y+H-Cut)};
            FCanvasTriangleItem Draw(V[0],V[1],V[2],FCanvasTileItem(V[0],FVector2D(1.,1.),Color).Texture);
            Draw.BlendMode=SE_BLEND_Translucent;
            Draw.TriangleList.Reset(4);
            for(int I=1;I<5;++I)
            {
                auto& Face=Draw.TriangleList.AddDefaulted_GetRef();
                Face.V0_Pos=V[0]; Face.V1_Pos=V[I]; Face.V2_Pos=V[I+1];
                Face.V0_UV=Face.V1_UV=Face.V2_UV=FVector2D::ZeroVector;
                Face.V0_Color=Face.V1_Color=Face.V2_Color=Color;
            }
            Target->DrawItem(Draw);
        }
        void Field(float X,float Y,float W,float H,FLinearColor Edge,FLinearColor Fill,bool Focused) const
        {
            // Round the outside edges once. A separately rounded inner width
            // can consume the entire trailing edge at fractional UI scales.
            const auto A=Pos(X,Y), B=Pos(X+W,Y+H);
            const double Border=FMath::Max(1.,FMath::RoundToDouble(S*(Focused ? 1.8 : 1.)));
            const auto Size=B-A;
            if (Size.X<=2*Border || Size.Y<=2*Border) return;
            FCanvasTileItem Frame(A,Size,Edge);
            Target->DrawItem(Frame);
            FCanvasTileItem Interior(A+FVector2D(Border,Border),Size-FVector2D(2*Border,2*Border),Fill);
            Target->DrawItem(Interior);
        }
        void Arrow(float X,float Y,FLinearColor Ink,float Size=12.f) const
        {
            Line(X-Size,Y,X+Size,Y,Ink,3);
            Line(X,Y-Size,X+Size,Y,Ink,3);
            Line(X,Y+Size,X+Size,Y,Ink,3);
        }
        void Logo(float X,float Y,float W,bool Icon=false) const
        {
            auto* Texture=StudioLogo(Icon);
            if (Texture && Texture->GetResource() && Texture->GetSizeX()>0)
            {
                const float H=W*Texture->GetSizeY()/float(Texture->GetSizeX());
                FCanvasTileItem Tile(Pos(X,Y),Texture->GetResource(),Pos(X+W,Y+H)-Pos(X,Y),FLinearColor::White);
                Tile.BlendMode=SE_BLEND_Translucent;
                Target->DrawItem(Tile);
            }
            else if (!Icon) Type(TEXT("SILICON ENVY"),X,Y+W*.1f,W*.12f,StudioWhite,700,0.f,W);
        }
    };
}
