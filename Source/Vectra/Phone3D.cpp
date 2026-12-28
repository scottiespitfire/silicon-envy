#include "Phone3D.h"
#include "JulesPortrait.h"
#include "IdentityResources.h"
#include "InteriorJoinery.h"
#include "Kitchen.h"
#include "MoveInProps.h"

#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/World.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SLeafWidget.h"

namespace Vectra
{
    namespace PhoneUI
    {
        constexpr float W = 360.f;
        constexpr float H = 720.f;

        const FLinearColor Ink = FLinearColor::FromSRGBColor(FColor(0x0D, 0x13, 0x16));
        const FLinearColor WallTop = FLinearColor::FromSRGBColor(FColor(0x11, 0x1D, 0x22));
        const FLinearColor WallBot = FLinearColor::FromSRGBColor(FColor(0x16, 0x26, 0x24));
        const FLinearColor Panel = FLinearColor::FromSRGBColor(FColor(0x17, 0x21, 0x25));
        const FLinearColor CardBg = FLinearColor::FromSRGBColor(FColor(0x1E, 0x2A, 0x2E));
        const FLinearColor CardSel = FLinearColor::FromSRGBColor(FColor(0x28, 0x3A, 0x35));
        const FLinearColor Rule = FLinearColor::FromSRGBColor(FColor(0x36, 0x45, 0x48));
        const FLinearColor White = FLinearColor::FromSRGBColor(FColor(0xF5, 0xF8, 0xF8));
        const FLinearColor Body = FLinearColor::FromSRGBColor(FColor(0xC6, 0xD2, 0xD4));
        const FLinearColor Muted = FLinearColor::FromSRGBColor(FColor(0xB1, 0xC0, 0xC0));
        const FLinearColor Lime = FLinearColor::FromSRGBColor(FColor(0xC0, 0xF6, 0x5B));
        const FLinearColor Blue = FLinearColor::FromSRGBColor(FColor(0x4C, 0x9A, 0xF0));
        const FLinearColor Amber = FLinearColor::FromSRGBColor(FColor(0xF5, 0xA8, 0x49));
        const FLinearColor Tomato = FLinearColor::FromSRGBColor(FColor(0xE6, 0x55, 0x41));
        const FLinearColor Emerald = FLinearColor::FromSRGBColor(FColor(0x37, 0xBD, 0x86));
        const FLinearColor Gold = FLinearColor::FromSRGBColor(FColor(0xF5, 0xCE, 0x4D));

        class SPhoneScreen final : public SLeafWidget
        {
        public:
            SLATE_BEGIN_ARGS(SPhoneScreen) {}
            SLATE_END_ARGS()

            void Construct(const FArguments&) {}

            bool SetState(const FPhoneScreenState& Next)
            {
                if (bInit && Current == Next) return false;
                Current = Next;
                bInit = true;
                Invalidate(EInvalidateWidgetReason::Paint);
                return true;
            }

            virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(W, H); }

            virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
                                  FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
            {
                const auto* WhiteBrush = FCoreStyle::Get().GetBrush("WhiteBrush");
                const auto Box = [&](float X, float Y, float BW, float BH, FLinearColor Color, int32 L = 0)
                {
                    const auto G = Geometry.ToPaintGeometry(FVector2f(BW, BH), FSlateLayoutTransform(FVector2f(X, Y)));
                    FSlateDrawElement::MakeBox(Out, Layer + L, G, WhiteBrush, ESlateDrawEffect::None, Color);
                };
                const auto Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
                const auto Text = [&](const FString& Str, float X, float Y, float Size, FLinearColor Color, bool Bold = false, bool Center = false, float MaxW = 0.f)
                {
                    if (Str.IsEmpty()) return;
                    FSlateFontInfo Font = Bold ? VectraUI::StudioFace(1.f,Size*1.30f,600) :
                        FCoreStyle::GetDefaultFontStyle("Regular", FMath::RoundToInt(Size));
                    const float Limit = MaxW>0.f ? MaxW : Center ? FMath::Min(X,W-X)*2.f-12.f : W-X-12.f;
                    float Width=float(Measure->Measure(Str,Font).X);
                    if (Width>Limit && Limit>0.f)
                    {
                        Font.Size=FMath::Max(7.f,FMath::FloorToFloat(Font.Size*Limit/Width));
                        Width=float(Measure->Measure(Str,Font).X);
                    }
                    const float DrawX=Center ? X-Width*.5f : X;
                    const FVector2f BoxSize(MaxW > 0.f ? MaxW : 340.f, Size * 1.6f);
                    const auto G = Geometry.ToPaintGeometry(BoxSize, FSlateLayoutTransform(FVector2f(DrawX, Y)));
                    FSlateDrawElement::MakeText(Out, Layer + 3, G, Str, Font, ESlateDrawEffect::None, Color);
                };
                // Slate's MakeText accepts one line. Measure dialogue in the
                // same face used to draw it and wrap before the last line.
                const auto BodyLines=[&](const FString& Str,float X,float Y,float Limit,int32 Rows,FLinearColor Tint,float Size=15.f)
                {
                    TArray<FString> Words;
                    Str.ParseIntoArrayWS(Words);
                    const auto Font=FCoreStyle::GetDefaultFontStyle("Regular",FMath::RoundToInt(Size));
                    FString Run;
                    for (const auto& Word:Words)
                    {
                        const FString Joined=Run.IsEmpty() ? Word : Run+TEXT(" ")+Word;
                        if (Rows>1 && !Run.IsEmpty() && Measure->Measure(Joined,Font).X>Limit)
                        {
                            Text(Run,X,Y,Size,Tint,false,false,Limit);
                            Run=Word; --Rows; Y+=Size*1.6f;
                        }
                        else Run=Joined;
                    }
                    Text(Run,X,Y,Size,Tint,false,false,Limit);
                };

                // Status bar & dynamic island.
                Box(0.f, 0.f, W, H, Current.App == 0 ? WallTop : Ink);
                if (Current.App == 0)
                {
                    // Soft subtle modern OS wallpaper gradient bands.
                    for (int32 S = 0; S < 12; ++S)
                    {
                        const float T = S / 11.f;
                        Box(0.f, T * H, W, H / 11.f + 1.f, FMath::Lerp(WallTop, WallBot, T));
                    }
                    Box(0.f, 430.f, W, 290.f, FLinearColor(0.05f, 0.14f, 0.11f, 0.28f));
                    Box(132.f, 12.f, 96.f, 14.f, FLinearColor(0.008f, 0.010f, 0.012f), 1);
                }
                else
                {
                    Box(0.f, 0.f, W, 52.f, Panel);
                    Box(132.f, 12.f, 96.f, 14.f, FLinearColor(0.008f, 0.010f, 0.012f), 1);
                }
                Text(Current.Clock.IsEmpty() ? TEXT("09:45") : Current.Clock, 22.f, 20.f, 16.f, White, true);
                for (int32 B = 0; B < 3; ++B)
                    Box(278.f + B * 7.f, 34.f - B * 4.f, 4.f, 7.f + B * 4.f, White.CopyWithNewOpacity(.88f), 1);
                Box(306.f, 24.f, 28.f, 14.f, Rule, 1);
                Box(308.f, 26.f, 20.f, 10.f, Lime, 2);
                Box(335.f, 28.f, 3.f, 6.f, Rule, 1);

                // -------------------- HOME SCREEN (APP GRID) --------------------
                if (Current.App == 0)
                {
                    // Glanceable Lock/Home hero widget.
                    Box(22.f, 58.f, W - 44.f, 82.f, CardBg, 1);
                    Box(22.f, 58.f, 4.f, 82.f, Lime, 2);
                    Text(TEXT("APARTMENT 3B"), 38.f, 70.f, 15.f, Lime, true);
                    Text(FString::Printf(TEXT("$%d"), Current.Cash), 38.f, 91.f, 27.f, White, true,false,173);
                    Text(Current.Date, 220.f, 76.f, 14.f, White, true,false,108.f);
                    Text(FString::Printf(TEXT("Day %d"),Current.Day),220.f,106.f,14.f,Body,true,false,108.f);

                    // App positions and hit targets use the same 3 x 3 grid.
                    const auto Line = [&](const TArray<FVector2D>& Pts, FLinearColor Color, float Thickness = 2.5f, int32 L = 3)
                    {
                        FSlateDrawElement::MakeLines(Out, Layer + L, Geometry.ToPaintGeometry(), Pts, ESlateDrawEffect::None, Color, true, Thickness);
                    };
                    const auto StrokeRect = [&](float RX, float RY, float RW, float RH, FLinearColor Color, float Thickness = 2.4f)
                    {
                        Line({{RX, RY}, {RX + RW, RY}, {RX + RW, RY + RH}, {RX, RY + RH}, {RX, RY}}, Color, Thickness);
                    };
                    struct FAppTile { const TCHAR* Name; FLinearColor Tint; bool Badge; };
                    const FAppTile Apps[PhoneLayout::AppCount] = {
                        {TEXT("Chat"),    Blue,    Current.HasAlert},
                        {TEXT("Orders"),  Amber,   Current.HasDelivery},
                        {TEXT("Slice"),   Tomato,  Current.PizzaState == 2},
                        {TEXT("Move-In"), Lime,    false},
                        {TEXT("Shop"),    Emerald, false},
                        {TEXT("Goals"),   Gold,    false},
                        {TEXT("Planner"), Blue,    false},
                        {TEXT("Wallet"),  Emerald, false},
                        {TEXT("Rent"),    Amber,   Current.Rent+Current.Utilities>0},
                    };

                    for (int32 I = 0; I < PhoneLayout::AppCount; ++I)
                    {
                        const float AX = PhoneLayout::Left(I);
                        const float AY = PhoneLayout::Top(I);
                        const float CX = AX + 42.f, CY = AY + 42.f;
                        const bool Sel = Current.HomeCursor == I;
                        const FLinearColor FG = Apps[I].Tint;

                        if (Sel)
                        {
                            Box(AX - 7.f, AY - 7.f, 98.f, 98.f, Lime.CopyWithNewOpacity(.32f), 1);
                            Box(AX - 5.f, AY - 5.f, 94.f, 94.f, Lime.CopyWithNewOpacity(.96f), 1);
                            Box(AX - 2.f, AY - 2.f, 88.f, 88.f, Ink, 1);
                        }
                        Box(AX, AY, 84.f, 84.f, FMath::Lerp(Ink,FG,Sel ? .14f : .065f), 2);
                        Text(FString::FromInt(I+1),AX+6.f,AY+2.f,15.f,Sel ? Lime : Body,true);

                        switch (I)
                        {
                        case 0: // Mail: envelope with V-flap.
                            StrokeRect(CX - 17.f, CY - 12.f, 34.f, 24.f, FG, 2.6f);
                            Line({{CX - 16.f, CY - 11.f}, {CX, CY + 2.f}, {CX + 16.f, CY - 11.f}}, FG, 2.5f);
                            break;
                        case 1: // Orders: parcel box with lid seam & tape strip.
                            StrokeRect(CX - 15.f, CY - 13.f, 30.f, 26.f, FG, 2.6f);
                            Line({{CX - 15.f, CY - 5.f}, {CX + 15.f, CY - 5.f}}, FG, 2.2f);
                            Box(CX - 3.f, CY - 13.f, 6.f, 15.f, FG, 3);
                            Box(CX + 5.f, CY + 4.f, 7.f, 4.f, FG.CopyWithNewOpacity(.75f), 3);
                            break;
                        case 2: // Slice: pizza wedge with crust & pepperoni.
                            Box(CX - 16.f, CY - 13.f, 32.f, 5.f, FG, 3);
                            Line({{CX - 15.f, CY - 8.f}, {CX, CY + 16.f}, {CX + 15.f, CY - 8.f}}, FG, 2.7f);
                            Box(CX - 7.f, CY - 4.f, 5.f, 5.f, FG, 3);
                            Box(CX + 2.f, CY - 2.f, 5.f, 5.f, FG, 3);
                            Box(CX - 2.f, CY + 5.f, 4.f, 4.f, FG, 3);
                            break;
                        case 3: // Move-In: apartment house silhouette.
                            Line({{CX - 18.f, CY - 1.f}, {CX, CY - 16.f}, {CX + 18.f, CY - 1.f}}, FG, 2.8f);
                            Line({{CX - 13.f, CY - 3.f}, {CX - 13.f, CY + 14.f}, {CX + 13.f, CY + 14.f}, {CX + 13.f, CY - 3.f}}, FG, 2.6f);
                            Box(CX - 4.f, CY + 3.f, 8.f, 11.f, FG, 3);
                            break;
                        case 4: // Shop: tote bag with top handle.
                            StrokeRect(CX - 14.f, CY - 4.f, 28.f, 19.f, FG, 2.6f);
                            Line({{CX - 7.f, CY - 4.f}, {CX - 7.f, CY - 12.f}, {CX + 7.f, CY - 12.f}, {CX + 7.f, CY - 4.f}}, FG, 2.6f);
                            Box(CX - 4.f, CY + 2.f, 8.f, 3.f, FG, 3);
                            break;
                        case 5: // Goals: trophy cup.
                            Line({{CX - 10.f, CY - 13.f}, {CX + 10.f, CY - 13.f}, {CX + 8.f, CY + 1.f}, {CX, CY + 5.f}, {CX - 8.f, CY + 1.f}, {CX - 10.f, CY - 13.f}}, FG, 2.4f);
                            Box(CX - 7.f, CY - 11.f, 14.f, 9.f, FG, 3);
                            Line({{CX - 10.f, CY - 10.f}, {CX - 16.f, CY - 8.f}, {CX - 15.f, CY - 1.f}, {CX - 8.f, CY}}, FG, 2.1f);
                            Line({{CX + 10.f, CY - 10.f}, {CX + 16.f, CY - 8.f}, {CX + 15.f, CY - 1.f}, {CX + 8.f, CY}}, FG, 2.1f);
                            Box(CX - 2.f, CY + 5.f, 4.f, 6.f, FG, 3);
                            Box(CX - 9.f, CY + 11.f, 18.f, 4.f, FG, 3);
                            break;
                        case 6:
                            StrokeRect(CX-16,CY-12,32,29,FG);
                            Line({{CX-16,CY-3},{CX+16,CY-3}},FG);
                            for(int32 Side : {-1,1}) Box(CX+Side*9-1,CY-17,3,10,FG,3);
                            Box(CX-8,CY+3,6,6,FG,3);
                            break;
                        case 7:
                            StrokeRect(CX-17,CY-10,34,24,FG);
                            Line({{CX-17,CY-10},{CX+10,CY-17},{CX+10,CY-10}},FG);
                            Box(CX+4,CY-2,15,9,FG,3);
                            break;
                        case 8:
                            StrokeRect(CX-17,CY-14,15,15,FG);
                            Line({{CX-2,CY+1},{CX+14,CY+17},{CX+18,CY+13}},FG,3.f);
                            Line({{CX+8,CY+11},{CX+13,CY+6}},FG,3.f);
                            break;
                        }

                        Text(Apps[I].Name, AX + 42.f, AY + 93.f, 14.f, Sel ? Lime : White, true, true,102);
                        if (Apps[I].Badge)
                        {
                            Box(AX + 66.f, AY - 6.f, 22.f, 22.f, Ink, 3);
                            Box(AX + 69.f, AY - 3.f, 16.f, 16.f, Lime, 3);
                        }
                    }

                    Box(22,550,316,70,CardBg,1);
                    Box(22,550,4,70,Apps[Current.NoticeApp-1].Tint,2);
                    Text(FString::Printf(TEXT("%d   %s"),Current.NoticeApp,Apps[Current.NoticeApp-1].Name),37,555,13,Lime,true);
                    Text(Current.Notice,37,583,15,White,false,false,290);
                    Text(TEXT("Arrows choose    Enter opens"),180,630,15,White,true,true,320);
                    Text(TEXT("1-9 apps     Q close"),180,661,15,Body,true,true,320);
                    Box(120.f, 700.f, 120.f, 6.f, White.CopyWithNewOpacity(.42f), 1);
                    return Layer + 4;
                }

                // -------------------- OPEN APP HEADER BAR --------------------
                const TCHAR* AppTitles[] = {TEXT("Messages"), TEXT("Deliveries"), TEXT("Cherry Hill Slice"), TEXT("Move-In"), TEXT("Balcony Shop"), TEXT("Goals"),TEXT("Calendar"),TEXT("Wallet"),TEXT("Apartment 3B")};
                const FLinearColor AppAccents[] = {Blue, Amber, Tomato, Lime, Emerald, Gold, Blue, Emerald, Amber};
                const int32 AI = FMath::Clamp(Current.App - 1, 0, PhoneLayout::AppCount-1);
                Box(0.f, 52.f, W, 56.f, Panel);
                Box(0.f, 106.f, W, 2.f, AppAccents[AI], 1);
                Box(16.f, 66.f, 58.f, 30.f, CardBg, 1);
                Text(TEXT("< Home"), 45.f, 72.f, 12.f, Body, true, true);
                Text(AppTitles[AI], 214.f, 64.f, 19.f, White, true, true,247);

#include "PhonePages.inl"
                // -------------------- APP 3: SLICE (PIZZA) --------------------
                else if (Current.App == 3)
                {
                    const TCHAR* Names[3] = {TEXT("Classic Cheese"), TEXT("Pepperoni"), TEXT("Garden Veggie")};
                    const TCHAR* Descs[3] = {TEXT("Blistered crust, mozzarella"), TEXT("Cupped crispy pepperoni"), TEXT("Peppers & kalamata olives")};
                    const FLinearColor SwatchCol[3] = {Gold, Tomato, Emerald};
                    for (int32 I = 0; I < 3; ++I)
                    {
                        const float RY = 128.f + I * 98.f;
                        const bool Sel = Current.PizzaRow == I;
                        Box(18.f, RY, W - 36.f, 84.f, Sel ? CardSel : CardBg, 1);
                        Box(18.f, RY, 6.f, 84.f, Sel ? Lime : SwatchCol[I], 2);
                        Text(Names[I], 38.f, RY + 16.f, 19.f, White, true);
                        Text(Descs[I], 38.f, RY + 44.f, 13.f, Body);
                        Text(TEXT("6 slices"), 256.f, RY + 18.f, 12.f, Lime, true);
                    }
                    const bool CanOrder = Current.PizzaState == 0 || Current.PizzaState == 5;
                    Box(18.f, 444.f, W - 36.f, 64.f, CanOrder ? Lime : CardBg, 1);
                    FString BtnLabel = TEXT("ORDER PIZZA  [Enter]");
                    if (Current.PizzaState == 1) BtnLabel = FString::Printf(TEXT("EN ROUTE  %d s"), Current.PizzaEta);
                    else if (Current.PizzaState == 2) BtnLabel = TEXT("AT FRONT DOOR!");
                    else if (Current.PizzaState == 3) BtnLabel = TEXT("CARRYING BOX");
                    else if (Current.PizzaState == 4) BtnLabel = FString::Printf(TEXT("%d SLICES LEFT"), Current.PizzaSlices);
                    else if (Current.PizzaState == 5) BtnLabel = TEXT("ORDER AGAIN  [Enter]");
                    Text(BtnLabel, W * .5f, 464.f, 18.f, CanOrder ? Ink : Lime, true, true);
                    Text(TEXT("Welcome special   /   Free in 15 s"), W * .5f, 528.f, 14.f, Body, false, true,308);
                }
                // -------------------- APP 4: MOVE-IN & PLACEMENT --------------------
                else if (Current.App == 4)
                {
                    Text(FString::Printf(TEXT("%d / 7 unpacked    Enter selects"), Current.UnpackedCount), W * .5f, 114.f, 15.f, Lime, true, true);
                    for (int32 I = 0; I < 7; ++I)
                    {
                        const float RY = 144.f + I * 54.f;
                        const bool Sel = Current.MoveRow == I;
                        const bool Done = (Current.MoveInBits & (1u << I)) != 0;
                        Box(18.f, RY, W - 36.f, 46.f, Sel ? CardSel : CardBg, 1);
                        Box(18.f, RY, 5.f, 46.f, Done ? Lime : Sel ? Amber : Rule, 2);
                        Text(MoveInBoxSpecs[I].Name, 34.f, RY + 11.f, 16.f, Done ? Lime : White, true,false,202);
                        const bool Fixed40=I==4 || I==5;
                        Text(Fixed40 ? (Done ? TEXT("SET") : TEXT("UNPACK")) : Done ? TEXT("MOVE") : TEXT("PLACE"),
                             291.f,RY+12.f,14.f,Done ? Lime : Amber,true,true,91);
                    }
                    Box(18.f, 536.f, W - 36.f, 46.f, Panel, 1);
                    Text(Current.UnpackedCount==7 ? TEXT("All unpacked") : TEXT("Shift + U   Auto-place the rest"), W * .5f, 547.f, 16.f, Current.UnpackedCount==7 ? Body : Lime, true, true,302);
                    if(Current.Feedback.IsEmpty())
                        BodyLines(TEXT("Place items yourself. Lamps, table, art and books have fixed spots."),23,594,314,2,Body,15);
                }
                // -------------------- APP 5: BALCONY SHOP (PAID!) --------------------
                else if (Current.App == 5)
                {
                    Text(FString::Printf(TEXT("Available budget: $%d"), Current.ShopBudget), W * .5f, 122.f, 13.f, Emerald, true, true);
                    struct FShopItem { const TCHAR* Name; const TCHAR* Desc; int32 Price; uint8 Bit; };
                    const FShopItem Items[2] = {
                        {TEXT("Balcony Telescope"), TEXT("21:00–05:00 sky & meteor nights\nRail-mounted optical tube"), 120, 1},
                        {TEXT("Weather Station"), TEXT("Live wind mast + sill repeater\nReal outdoor gusts & rain"), 95, 2},
                    };
                    for (int32 I = 0; I < 2; ++I)
                    {
                        const float RY = 154.f + I * 166.f;
                        const bool Owned = (Current.RailOwned & Items[I].Bit) != 0;
                        const bool Sel = Current.ShopRow == I;
                        const bool CanBuy = !Owned && Current.ShopBudget >= Items[I].Price;
                        Box(18.f, RY, W - 36.f, 146.f, Sel ? CardSel : CardBg, 1);
                        Box(18.f, RY, 5.f, 146.f, Owned ? Lime : CanBuy ? Emerald : Amber, 2);
                        Text(Items[I].Name, 36.f, RY + 16.f, 19.f, White, true);
                        Text(Items[I].Desc, 36.f, RY + 44.f, 12.f, Body);
                        Box(34.f, RY + 92.f, W - 68.f, 40.f, Owned ? Panel : CanBuy ? Lime : Panel, 2);
                        FString Btn = Owned ? TEXT("OWNED & MOUNTED") :
                            CanBuy ? FString::Printf(TEXT("BUY FOR $%d  [Enter]"), Items[I].Price) :
                            FString::Printf(TEXT("NEED $%d MORE"), Items[I].Price - Current.ShopBudget);
                        Text(Btn, W * .5f, RY + 102.f, 14.f, Owned ? Lime : CanBuy ? Ink : Amber, true, true);
                    }
                    Text(TEXT("Your parts reserve stays protected."), W * .5f, 504.f, 13.f, Body, false, true,310);
                }
                // -------------------- APP 6: GOALS & GPU RECORDS --------------------
                else
                {
                    // Page selector strip: [ Goals ] [ Records ]
                    Box(18.f, 118.f, 158.f, 34.f, Current.GoalsPage == 0 ? Lime : CardBg, 1);
                    Box(184.f, 118.f, 158.f, 34.f, Current.GoalsPage == 1 ? Lime : CardBg, 1);
                    Text(Current.GoalsPage==0 ? TEXT("Goals") : TEXT("Tab   Goals"), 97.f, 125.f, 14.f, Current.GoalsPage == 0 ? Ink : White, true, true,149);
                    Text(Current.GoalsPage==1 ? TEXT("Records") : TEXT("Tab   Records"), 263.f, 125.f, 14.f, Current.GoalsPage == 1 ? Ink : White, true, true,149);

                    if (Current.GoalsPage == 1)
                    {
                        auto RecCard = [&](int32 Idx, const TCHAR* Label, const FString& Val, FLinearColor Accent)
                        {
                            const float RY = 166.f + Idx * 68.f;
                            Box(18.f, RY, W - 36.f, 56.f, CardBg, 1);
                            Box(18.f, RY, 5.f, 56.f, Accent, 2);
                            Text(Label, 36.f, RY + 10.f, 12.f, Muted, true);
                            Text(Val, 36.f, RY + 28.f, 18.f, White, true);
                        };
                        RecCard(0, TEXT("FASTEST BENCH FLYBY"), Current.FastestFPS > 0.f ? FString::Printf(TEXT("%.1f FPS"), Current.FastestFPS) : TEXT("Not set yet"), Lime);
                        RecCard(1, TEXT("BEST EFFICIENCY"), Current.BestEfficiency > 0.f ? FString::Printf(TEXT("%.2f FPS/W"), Current.BestEfficiency) : TEXT("Not set yet"), Emerald);
                        RecCard(2, TEXT("QUIETEST PASSING"), Current.QuietestDBA > 0.f ? FString::Printf(TEXT("%.1f dBA"), Current.QuietestDBA) : TEXT("Not set yet"), Blue);
                        RecCard(3, TEXT("BEST ORDER PROFIT"), Current.BestProfitUSD > 0 ? FString::Printf(TEXT("$%d"), Current.BestProfitUSD) : TEXT("Not set yet"), Gold);

                        Box(18.f, 444.f, W - 36.f, 74.f, CardBg, 1);
                        Text(FString::Printf(TEXT("BONUSES EARNED: $%d"), Current.BonusEarnedUSD), 34.f, 456.f, 13.f, Gold, true);
                        BodyLines(Current.ActiveChallenge.IsEmpty() ? FString(TEXT("No active tuning challenge.")) : Current.ActiveChallenge,34,479,290,2,Body,12);
                    }
                    else
                    {
                        const TCHAR* Rank = Current.GoalsDone >= 6 ? TEXT("CHERRY HILL FOUNDER") :
                            Current.GoalsDone >= 4 ? TEXT("RISING BUILDER") :
                            Current.GoalsDone >= 2 ? TEXT("FIRST BUILD") : TEXT("MOVE-IN ROOKIE");
                        Box(18.f, 162.f, W - 36.f, 62.f, CardBg, 1);
                        Text(FString::Printf(TEXT("FOUNDER GOALS   %d / 6"),Current.GoalsDone),34,171,12,Muted,true);
                        Text(Rank, 34.f, 190.f, 18.f, Gold, true);
                        Box(18.f, 230.f, W - 36.f, 7.f, Panel, 1);
                        Box(18.f, 230.f, (W - 36.f) * (Current.GoalsDone / 6.f), 7.f, Lime, 2);

                        const struct { const TCHAR* Name; bool Done; } List[6] = {
                            {TEXT("Set up your apartment"), Current.UnpackedCount >= 7},
                            {TEXT("Buy your first workshop tool"), Current.Equipped50},
                            {TEXT("Order your first GPU parts"), Current.Parts50},
                            {TEXT("Earn a customer approval"), Current.Approved>0},
                            {TEXT("Get five cards approved"), Current.Approved>=5},
                            {TEXT("Lease Garage 03"), Current.Leased50},
                        };
                        for (int32 I = 0; I < 6; ++I)
                        {
                            const float RY = 250.f + I * 48.f;
                            Box(18.f, RY, W - 36.f, 40.f, List[I].Done ? FLinearColor::FromSRGBColor(FColor(0x1B, 0x2F, 0x25)) : CardBg, 1);
                            Box(30.f, RY + 11.f, 18.f, 18.f, List[I].Done ? Lime : Rule, 2);
                            Text(List[I].Name, 58.f, RY + 10.f, 13.f, List[I].Done ? Lime : White, List[I].Done);
                        }
                    }
                    Box(18,548,324,51,Current.Guided ? CardSel : CardBg,1);
                    Text(Current.Guided ? TEXT("T   Tutorial hints on") : TEXT("T   Tutorial hints off"),
                        180,560,15,Current.Guided ? Lime : White,true,true,302);
                    if (Current.Feedback.IsEmpty()) BodyLines(Current.Guided ? Current.Tip : FString(TEXT("Tab switches goals and records.")),23,605,314,2,Body,13);
                }

                if (!Current.Feedback.IsEmpty())
                {
                    Box(22.f, 608.f, W - 44.f, 38.f, Lime, 3);
                    Text(Current.Feedback, W * .5f, 618.f, 13.f, Ink, true, true);
                }

                Text(TEXT("0 or Backspace home    Q close"), W * .5f, 662.f, 15.f, Body, true, true,316);
                Box(120.f, 700.f, 120.f, 6.f, White.CopyWithNewOpacity(.42f), 1);
                return Layer + 4;
            }

        private:
            bool bInit = false;
            FPhoneScreenState Current;
        };

        void BuildHandGrip(AActor* Owner, UMaterialInterface* Paint, Vectra::FFounderMaterials& Look)
        {
            struct FSection { FVector At; double W, H; };
            KitchenGeometry::FShape Skin, Joints, Nail, Sleeve;
            constexpr int32 Sides = 22;
            auto Sweep = [](KitchenGeometry::FShape& Shape, std::initializer_list<FSection> Rows)
            {
                const int32 Last = int32(Rows.size()) - 1;
                const FSection* Row = Rows.begin();
                FVector Axis = FVector::RightVector, Wide = FVector::ForwardVector;
                double Arc=0.;
                for (int32 I = 0; I <= Last; ++I)
                {
                    if(I) Arc+=(Row[I].At-Row[I-1].At).Size();
                    const auto& A = Row[FMath::Max(0, I - 1)];
                    const auto& B = Row[FMath::Min(Last, I + 1)];
                    const FVector Delta = B.At - A.At;
                    const FVector Next = Delta.GetSafeNormal();
                    if (!Next.IsNearlyZero())
                    {
                        Wide = FQuat::FindBetweenNormals(Axis, Next).RotateVector(Wide);
                        Axis = Next;
                    }
                    const FVector Across = Axis ^ Wide;
                    for (int32 J = 0; J <= Sides; ++J)
                    {
                        const double Angle = J * 2. * UE_DOUBLE_PI / Sides;
                        const double C = FMath::Cos(Angle), S = FMath::Sin(Angle);
                        const FVector Rim = Wide * (C * Row[I].W) + Across * (S * Row[I].H);
                        const FVector Radial=Wide*(C*Row[I].H)+Across*(S*Row[I].W);
                        const FVector Gradient=Wide*(C*(B.W-A.W))+Across*(S*(B.H-A.H));
                        const FVector N=(Radial-Axis*((Radial|Gradient)/FMath::Max(.001,Delta.Size()))).GetSafeNormal();
                        Shape.Vertex(Row[I].At+Rim,N,(Axis^N).GetSafeNormal(),J,Sides,I);
                        Shape.UV.Last().Y=Arc*.081;
                    }
                }
            };

            // Sculpted ergonomic palm & wrist behind the chassis.
            Sweep(Skin, {
                {{1.35, 4.4, -3.9}, .35, .35},
                {{1.75, 4.0, -3.7}, 1.30, 2.35},
                {{2.00, 2.9, -4.4}, 1.65, 3.05},
                {{2.15, 2.5, -6.2}, 1.75, 3.15},
                {{2.25, 2.9, -8.8}, 1.90, 3.00},
                {{2.45, 3.4, -11.4}, 2.05, 3.05},
                {{2.75, 4.0, -14.2}, 2.25, 3.25}
            });
            // Natural dark-charcoal woven sleeve cuff entering from lower-right.
            Sweep(Sleeve, {
                {{2.65, 3.85, -13.2}, 2.55, 3.55},
                {{2.70, 3.90, -13.4}, 2.83, 3.78},
                {{2.72, 3.95, -13.6}, 2.81, 3.79},
                {{2.78, 4.02, -13.8}, 2.66, 3.68},
                {{2.91, 4.29, -15.3}, 2.77, 3.73},
                {{2.97, 4.40, -15.6}, 3.04, 4.09},
                {{3.01, 4.51, -16.0}, 3.06, 4.08},
                {{3.05, 4.65, -16.8}, 2.95, 3.95},
                {{3.65, 5.95, -22.8}, 3.45, 4.45}
            });
            // The thumb opposes the middle two pads along the side rail.
            const int32 ThumbStart = Skin.Points.Num();
            Sweep(Skin, {
                {{-.26, 4.04, -1.17}, .03, .04},
                {{-.29, 4.10, -1.24}, .28, .28},
                {{-.30, 4.19, -1.39}, .46, .43},
                {{-.30, 4.28, -1.64}, .55, .55},
                {{-.27, 4.37, -1.97}, .58, .61},
                {{-.19, 4.46, -2.27}, .58, .63},
                {{-.10, 4.54, -2.51}, .60, .65},
                {{ .00, 4.60, -2.73}, .61, .66},
                {{ .12, 4.65, -2.97}, .60, .63},
                {{ .30, 4.72, -3.39}, .66, .69},
                {{ .48, 4.78, -3.95}, .75, .73},
                {{ .72, 4.79, -4.55}, .88, .82},
                {{1.10, 4.66, -5.37}, 1.04, .98},
                {{1.72, 4.23, -6.40}, 1.22, 1.08}
            });
            // Sample the exact swept triangles to fit a thin nail and crease
            // to the visible thumb. The other four nails face away.
            const auto ThumbPatch = [&](KitchenGeometry::FShape& Patch, int32 Row,
                                        double Along, double Width, double Lift)
            {
                constexpr int32 Steps = 10;
                const int32 Band = FMath::FloorToInt(Along);
                const double V = Along - Band;
                for (int32 J = 0; J <= Steps; ++J)
                {
                    const double Around = 11.6 + Width * (2. * J / Steps - 1.);
                    const int32 Side = FMath::FloorToInt(Around);
                    const double U = Around - Side;
                    const int32 A = ThumbStart + Band * (Sides + 1) + Side;
                    const int32 B = A + Sides + 1;
                    const auto Sample = [&](const TArray<FVector>& Grid)
                    {
                        return U + V <= 1. ? Grid[A]*(1.-U-V) + Grid[A+1]*U + Grid[B]*V :
                            Grid[B+1]*(U+V-1.) + Grid[A+1]*(1.-V) + Grid[B]*(1.-U);
                    };
                    const FVector N = Sample(Skin.Normals).GetSafeNormal();
                    const FVector T = (Skin.Points[A+1] - Skin.Points[A]).GetSafeNormal();
                    Patch.Vertex(Sample(Skin.Points) + N*Lift,N,T,J,Steps,Row);
                }
            };
            ThumbPatch(Nail,0,1.92,1.18,.016);
            ThumbPatch(Nail,1,2.00,2.02,.017);
            ThumbPatch(Nail,2,2.34,2.52,.018);
            ThumbPatch(Nail,3,3.00,2.52,.020);
            ThumbPatch(Nail,4,4.00,2.32,.020);
            ThumbPatch(Nail,5,4.36,2.03,.018);
            ThumbPatch(Nail,6,4.58,1.47,.017);
            ThumbPatch(Nail,7,4.68,.62,.016);
            ThumbPatch(Joints,0,6.28,1.74,.015);
            ThumbPatch(Joints,1,6.42,1.69,.015);

            // Stagger and adduct the fingers as they curl around the left
            // edge. The middle pair share a broad contact, the pinky tucks in.
            constexpr double Heights[] = {1.36, -.12, -1.53, -2.82};
            constexpr double Pads[] = {.76, .79, .73, .63};
            constexpr double Reaches[] = {.10, .24, .13, -.09};
            for (int32 F = 0; F < 4; ++F)
            {
                const double Z = Heights[F], R = Pads[F], Reach = Reaches[F];
                const double Bend = .24 - .11 * F;
                Sweep(Skin, {
                    {{-.40-Reach, -3.63, Z+Bend}, .04, .06},
                    {{-.37-Reach, -3.78, Z+Bend*.92}, R*.48, R*.65},
                    {{-.28-Reach, -3.98, Z+Bend*.70}, R*.71, R*.86},
                    {{-.06-Reach, -4.16, Z+Bend*.45}, R*.83, R*.95},
                    {{ .30-Reach, -4.26, Z+Bend*.20}, R*.88, R*1.01},
                    {{ .69, -4.23, Z}, R*.84, R*.98},
                    {{1.04, -4.10, Z-.06}, R*.80, R*.91},
                    {{1.39, -3.82, Z-.12}, R*.91, R*.97},
                    {{1.65, -3.27, Z-.18}, R*.97, R*.98},
                    {{1.92, -1.55, Z-.38}, R*1.02, R*.92},
                    {{2.04, 1.15, Z-.84}, R*1.08, R*.98},
                    {{1.92, 3.05, Z-1.50}, .22, .22}
                });
            }

            // Guarantee zero skin/sleeve vertices cross into the OLED screen footprint.
            for (FVector& P : Skin.Points)
                if (FMath::Abs(P.Y) < 3.60 && FMath::Abs(P.Z) < 7.30 && P.X < 0.20) P.X = 0.20;
            for (FVector& P : Joints.Points)
                if (FMath::Abs(P.Y) < 3.60 && FMath::Abs(P.Z) < 7.30 && P.X < 0.20) P.X = 0.20;
            for (FVector& P : Nail.Points)
                if (FMath::Abs(P.Y) < 3.60 && FMath::Abs(P.Z) < 7.30 && P.X < 0.20) P.X = 0.20;

            KitchenGeometry::FBuilder Maker{Owner, Paint, nullptr};
            auto Add = [&](const KitchenGeometry::FShape& Shape, FLinearColor Tone, float Rough, float Slot, float Detail = .08f, float Emit = 0.f, float MinRough = -1.f, float Metal = 0.f)
            {
                auto* M = UMaterialInstanceDynamic::Create(Paint, Owner);
                M->SetVectorParameterValue(TEXT("Color"), Tone);
                M->SetScalarParameterValue(TEXT("Roughness"), Rough);
                M->SetScalarParameterValue(TEXT("Detail"), Detail);
                M->SetScalarParameterValue(TEXT("SurfaceSlot"), Slot);
                M->SetScalarParameterValue(TEXT("Metallic"), Metal);
                M->SetScalarParameterValue(TEXT("Emission"), Emit);
                if (MinRough >= 0.f) M->SetScalarParameterValue(TEXT("MinRoughness"), MinRough);
                M->SetScalarParameterValue(TEXT("DetailTier"), 1.f);
                auto* Mesh = Maker.Skin(Owner->GetRootComponent(), M, Shape);
                Mesh->SetCastShadow(false);
                Mesh->SetLightingChannels(true, true, true);
                return M;
            };
            // Warm skin with soft sheen/subsurface feel & shaded joint creases.
            Look.Hand=Add(Skin, {.54f,.30f,.20f}, .65f, 11.f, .27f, .005f, .42f);
            Look.Crease=Add(Joints, {.56f, .30f, .20f}, .62f, 11.f, .16f, .02f, .46f);
            Look.Nail=Add(Nail, {.66f,.44f,.34f}, .43f, 11.f, .09f, .005f, .32f);
            Look.Cuff=Add(Sleeve, {.08f,.105f,.115f}, .87f, 2.f, .45f, 0.f);
            if(Look.Cuff.IsValid()) Look.Cuff->SetScalarParameterValue(TEXT("Fabric"),.41f);
        }
    }

    void FPhone3DRig::Build(AActor* OwnerOffice, UStaticMesh* Cube, UStaticMesh* Cylinder, UMaterialInterface* Paint)
    {
        if (!OwnerOffice || !OwnerOffice->GetWorld() || !Cube || !Cylinder || !Paint) return;
        Actor = OwnerOffice->GetWorld()->SpawnActor<AActor>();
        if (!Actor) return;
        auto* Root = NewObject<USceneComponent>(Actor);
        Root->SetMobility(EComponentMobility::Movable);
        Actor->SetRootComponent(Root);
        Root->RegisterComponent();
        Actor->SetActorHiddenInGame(true);

        InteriorJoinery::FSurface Body, Glass, Trim;
        Body.Housing({.05, 0., 0.}, {.85, 7.6, 15.4}, .36);
        Body.Housing({.05, 3.85, 2.2}, {.24, .22, 1.8}, .06);
        Body.Housing({.05, -3.85, 2.8}, {.24, .22, 1.5}, .06);
        Body.Housing({.05, -3.85, .8}, {.24, .22, 1.5}, .06);
        Glass.Housing({-.39, 0., 0.}, {.12, 7.25, 14.95}, .28);
        Trim.Housing({.52, -1.8, 5.1}, {.28, 2.6, 2.9}, .25);
        for (double Z : {5.8, 4.4}) Trim.Ring({.68, -2.0, Z}, .58, .08, 16);

        KitchenGeometry::FBuilder Maker{Actor, Paint, nullptr};
        auto AddPart = [&](InteriorJoinery::FSurface& Surf, FLinearColor Color, float Rough, float Metal, float Detail = .10f, float MinRough = -1.f)
        {
            auto* M = UMaterialInstanceDynamic::Create(Paint, Actor);
            M->SetVectorParameterValue(TEXT("Color"), Color);
            M->SetScalarParameterValue(TEXT("Roughness"), Rough);
            M->SetScalarParameterValue(TEXT("Metallic"), Metal);
            M->SetScalarParameterValue(TEXT("Detail"), Detail);
            if (MinRough >= 0.f) M->SetScalarParameterValue(TEXT("MinRoughness"), MinRough);
            M->SetScalarParameterValue(TEXT("DetailTier"), 1.f);
            M->SetScalarParameterValue(TEXT("Emission"), 0.f);
            auto* Mesh = Maker.Skin(Root, M, Surf);
            Mesh->SetCastShadow(false);
            Mesh->SetLightingChannels(true, true, true);
        };
        AddPart(Body, {.16f, .19f, .22f}, .24f, .94f, .28f, .14f);
        AddPart(Glass, {.014f, .018f, .024f}, .05f, .12f, .04f, .02f);
        AddPart(Trim, {.28f, .31f, .34f}, .18f, .95f, .22f, .10f);

        PhoneUI::BuildHandGrip(Actor, Paint, Look);

        // Soft OLED screen glow gently illuminating thumb and fingertips when raised.
        ScreenGlow = NewObject<UPointLightComponent>(Actor);
        ScreenGlow->SetupAttachment(Root);
        ScreenGlow->SetMobility(EComponentMobility::Movable);
        ScreenGlow->SetRelativeLocation(FVector(-4.5, 0., 0.));
        ScreenGlow->SetCastShadows(false);
        ScreenGlow->bUseInverseSquaredFalloff = false;
        ScreenGlow->SetLightFalloffExponent(2.f);
        ScreenGlow->SetSourceRadius(4.5f);
        ScreenGlow->SetAttenuationRadius(26.f);
        ScreenGlow->SetIndirectLightingIntensity(0.f);
        ScreenGlow->SetLightColor(FLinearColor(.74f, .94f, .88f));
        ScreenGlow->SetIntensity(0.f);
        ScreenGlow->SetLightingChannels(true, true, true);
        ScreenGlow->RegisterComponent();

        auto* Wgt = NewObject<UWidgetComponent>(Actor);
        Wgt->SetupAttachment(Root);
        Wgt->SetWidgetSpace(EWidgetSpace::World);
        Wgt->SetRelativeLocationAndRotation(FVector(-.47, 0., 0.), FRotator(0., 180., 0.));
        Wgt->SetDrawAtDesiredSize(false);
        Wgt->SetDrawSize(FVector2D(PhoneUI::W, PhoneUI::H));
        Wgt->SetRelativeScale3D(FVector(.019f));
        Wgt->SetPivot(FVector2D(.5, .5));
        // UE multiplies the 360 x 720 local DrawSize before applying .019
        // world scale. 3x gives a 1080 x 2160 screen even on a 4K display.
        Wgt->SetRenderTargetPixelsPerCentimeter(3.f);
        Wgt->SetBlendMode(EWidgetBlendMode::Opaque);
        Wgt->SetBackgroundColor(PhoneUI::Ink);
        Wgt->SetCastShadow(false);
        Wgt->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Wgt->SetGenerateOverlapEvents(false);
        Wgt->SetCanEverAffectNavigation(false);
        Wgt->SetWindowFocusable(false);
        Wgt->SetManuallyRedraw(true);
        Wgt->SetSlateWidget(SNew(PhoneUI::SPhoneScreen));
        Wgt->RegisterComponent();
        Wgt->SetTickMode(ETickMode::Disabled);
        Screen = Wgt;
    }

    void FPhone3DRig::Update(UCameraComponent* Eyes, bool bOpen, double Now, float Delta, bool bReducedMotion, const FPhoneScreenState& State)
    {
        if (!Actor || !Eyes) return;
        const float Target = bOpen ? 1.f : 0.f;
        Raise = bReducedMotion ? Target : FMath::FInterpConstantTo(Raise, Target, FMath::Max(Delta, 0.f), 4.8f);
        if (Raise <= 0.005f)
        {
            if (ScreenGlow) ScreenGlow->SetIntensity(0.f);
            if (!Actor->IsHidden()) Actor->SetActorHiddenInGame(true);
            return;
        }
        if (Actor->GetRootComponent()->GetAttachParent() != Eyes)
            Actor->AttachToComponent(Eyes, FAttachmentTransformRules::SnapToTargetNotIncludingScale);

        const float Smooth = bReducedMotion ? Raise : Raise * Raise * (3.f - 2.f * Raise);
        const double Lens = FMath::Tan(FMath::DegreesToRadians(double(Eyes->FieldOfView) * .5)) / .94896;
        const double Sway = bReducedMotion ? 0. : FMath::Sin(Now * 1.4) * .035;
        const double Bob = bReducedMotion ? 0. : FMath::Cos(Now * .9) * .025;

        // Fit the physical handset inside the actual camera frustum. Both the
        // widget and the hit plane ride this transform, including on ultrawide.
        double HalfY40=.534*Lens, HalfX40=.949*Lens;
        if(auto* Controller40=Eyes->GetWorld()->GetFirstPlayerController())
        {
            int32 Width40=0, Height40=0;
            Controller40->GetViewportSize(Width40,Height40);
            FVector RayOrigin40, Ray40;
            if(Width40>0 && Height40>0 && Controller40->DeprojectScreenPositionToWorld(0.f,0.f,RayOrigin40,Ray40))
            {
                FVector ViewOrigin40;
                FRotator Facing40;
                Controller40->GetPlayerViewPoint(ViewOrigin40,Facing40);
                const FVector Local40=Facing40.UnrotateVector(Ray40);
                if(Local40.X>.01 && Local40.Z>.01)
                {
                    HalfX40=FMath::Abs(Local40.Y/Local40.X);
                    HalfY40=Local40.Z/Local40.X;
                }
            }
        }
        const double Reach40=FMath::Max3(14.5,9.35/FMath::Max(.1,HalfY40),6.8/FMath::Max(.1,HalfX40));

        const FVector Lowered(25.0, 11.5 * Lens, -25.0 * Lens);
        const FVector Held(Reach40+.47, FMath::Min(2.7,.16*Reach40*HalfX40)+Sway, -.18+Bob);
        Actor->SetActorRelativeLocation(FMath::Lerp(Lowered, Held, Smooth));
        const FRotator Angle(FMath::Lerp(-18.f, 1.0f, Smooth), FMath::Lerp(-28.f, 5.0f, Smooth), FMath::Lerp(-8.f, -.55f, Smooth));
        Actor->SetActorRelativeRotation(Angle);
        if (ScreenGlow) ScreenGlow->SetIntensity(Smooth * ScreenGlowIntensity);
        if (Actor->IsHidden()) Actor->SetActorHiddenInGame(false);

        if (Screen)
        {
            const auto Face = StaticCastSharedPtr<PhoneUI::SPhoneScreen>(Screen->GetSlateWidget());
            if (Face && (Face->SetState(State) || !Screen->IsVisible()))
            {
                Screen->SetVisibility(true);
                Screen->RequestRenderUpdate();
            }
        }
    }

    bool FPhone3DRig::HitScreen(const FVector& RayOrigin, const FVector& RayDir, FVector2D& OutPixel) const
    {
        if (!Screen || !Actor || Actor->IsHidden() || Raise < 0.85f) return false;
        const FTransform T = Screen->GetComponentTransform();
        const FVector LocalO = T.InverseTransformPosition(RayOrigin);
        const FVector LocalD = T.InverseTransformVectorNoScale(RayDir);
        if (FMath::Abs(LocalD.X) < 1e-4) return false;
        const double Dist = -LocalO.X / LocalD.X;
        if (Dist <= 0.) return false;
        const FVector Hit = LocalO + LocalD * Dist;
        // WidgetComponent DrawSize is (360, 720) with pivot (0.5, 0.5) in component Y/Z local units.
        const double U = 0.5 - (Hit.Y / PhoneUI::W);
        const double V = 0.5 - (Hit.Z / PhoneUI::H);
        if (U < 0. || U > 1. || V < 0. || V > 1.) return false;
        OutPixel = FVector2D(U * PhoneUI::W, V * PhoneUI::H);
        return true;
    }
}
