#include "BenchWidget.h"

#include "VectraLab.h"
#include "WorkshopPalette.h"
#include "Components/WidgetComponent.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SLeafWidget.h"

namespace Vectra
{
    class SBenchFace final : public SLeafWidget
    {
    public:
        SLATE_BEGIN_ARGS(SBenchFace) {}
        SLATE_END_ARGS()

        void Construct(const FArguments&)
        {
            SetVisibility(EVisibility::HitTestInvisible);
        }

        bool UpdateFace(const FBenchFace& Next)
        {
            if (Face.IsSet() && Face.GetValue()==Next) return false;
            Face = Next;
            Invalidate(EInvalidateWidgetReason::Paint);
            return true;
        }

        virtual FVector2D ComputeDesiredSize(float) const override { return {320.,180.}; }

        virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
                              FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
        {
            if (!Face.IsSet()) return Layer;
            const auto* Brush = FCoreStyle::Get().GetBrush("WhiteBrush");
            const auto Rect = [&](double X, double Y, double W, double H, FLinearColor Tint)
            {
                const auto G = Geometry.ToPaintGeometry(FVector2f(W,H),FSlateLayoutTransform(FVector2f(X,Y)));
                FSlateDrawElement::MakeBox(Out,Layer,G,Brush,ESlateDrawEffect::None,Tint);
            };
            // Square caps match the original canvas strokes and close the joins.
            const auto Stroke = [&](FVector2D A, FVector2D B, double Thickness, FLinearColor Tint)
            {
                const FVector2D D = B-A;
                const FVector2D Size(D.Size()+Thickness,Thickness);
                const FVector2D Corner = (A+B-Size)*.5;
                const auto G = Geometry.ToPaintGeometry(FVector2f(Size),FSlateLayoutTransform(FVector2f(Corner)));
                FSlateDrawElement::MakeRotatedBox(Out,Layer,G,Brush,ESlateDrawEffect::None,
                    float(FMath::Atan2(D.Y,D.X)),TOptional<FVector2f>(),FSlateDrawElement::RelativeToElement,Tint);
            };
            Face.GetValue().Paint(Rect,Stroke);
            return Layer;
        }

    private:
        TOptional<FBenchFace> Face;
    };
}

void AVectraLab::SyncBenchWidget()
{
    static const bool Pilot = FParse::Param(FCommandLine::Get(),TEXT("VectraWidgetPilot"));
    if (!Pilot || !Mode || !Office || !Office->GetRootComponent()) return;
    const auto& Company = Mode->Simulation;
    const bool Show = !bTitle && Company.Kit()==Vectra::EKit::AtBench &&
        Company.Dispatch()==Vectra::EDispatch::Bench &&
        (View==EView::Walk || GetWorld()->GetTimeSeconds()<StationReadyAt);
    if (!Show)
    {
        if (BenchWidget && BenchWidget->IsVisible()) BenchWidget->SetVisibility(false);
        return;
    }

    if (!BenchWidget)
    {
        auto* Screen = NewObject<UWidgetComponent>(Office);
        Screen->SetupAttachment(Office->GetRootComponent());
        Screen->SetWidgetSpace(EWidgetSpace::World);
        // 43.2 x 24.3 cm, facing -X and 0.5 mm in front of the existing glass.
        Screen->SetRelativeLocationAndRotation(FVector(17.45,391.,109.),FRotator(0.,180.,0.));
        Screen->SetRelativeScale3D(FVector(.135));
        Screen->SetPivot({.5,.5});
        Screen->SetDrawAtDesiredSize(false);
        Screen->SetDrawSize({320.,180.});
        Screen->SetRenderTargetPixelsPerCentimeter(4.5f);
        Screen->SetBlendMode(EWidgetBlendMode::Opaque);
        Screen->SetBackgroundColor(VectraUI::Graphite);
        Screen->SetCastShadow(false);
        Screen->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Screen->SetGenerateOverlapEvents(false);
        Screen->SetCanEverAffectNavigation(false);
        Screen->SetWindowFocusable(false);
        Screen->SetManuallyRedraw(true);
        Screen->SetSlateWidget(SNew(Vectra::SBenchFace));
        Screen->RegisterComponent();
        Screen->SetTickMode(ETickMode::Disabled);
        BenchWidget = Screen;
        UE_LOG(LogTemp,Display,TEXT("VECTRA_WIDGET_PILOT passive bench display registered"));
    }

    const FVector GlassPosition=Home.BayPoint(FVector(17.45,391.,109.)+Home.ToolDelta(DisplayedWorktop,Vectra::EquipComputer));
    const FRotator GlassTurn(0.,180.+Home.BayYaw(),0.);
    if (BenchWidget->GetRelativeLocation()!=GlassPosition || !GlassTurn.Equals(BenchWidget->GetRelativeRotation()))
        BenchWidget->SetRelativeLocationAndRotation(GlassPosition,GlassTurn);
    const bool Reveal = !BenchWidget->IsVisible();
    if (Reveal) BenchWidget->SetVisibility(true);
    const auto Face = StaticCastSharedPtr<Vectra::SBenchFace>(BenchWidget->GetSlateWidget());
    if (Face && (Face->UpdateFace(Vectra::FBenchFace(Company,bRigConnected)) || Reveal))
    {
        BenchWidget->SetRedrawTime(Company.IsRunning() ? 1.f/15.f : 0.f);
        BenchWidget->RequestRenderUpdate();
    }
}
