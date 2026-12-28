#include "BenchWidget.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"

#include "VectraLab.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "WorkshopPalette.h"
#include "WorkshopType.h"
#include "Components/WidgetComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SLeafWidget.h"

namespace Vectra
{
    namespace
    {
        FString FormatDigits(int32 Value)
        {
            const bool Neg = Value < 0;
            FString Raw = FString::FromInt(FMath::Abs(Value));
            FString Out;
            for (int32 I = 0; I < Raw.Len(); ++I)
            {
                if (I > 0 && ((Raw.Len() - I) % 3) == 0) Out += TEXT(",");
                Out.AppendChar(Raw[I]);
            }
            return Neg ? (TEXT("-") + Out) : Out;
        }
    }

    // Renders the real Relay UI (header, gauges, telemetry graph, 7 channels, pre-test tuning / live / summary)
    // directly into the 3D workbench monitor's sRGB-calibrated Unlit WidgetComponent render target.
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
            if (Face.IsSet() && Face.GetValue() == Next) return false;
            Face = Next;
            Invalidate(EInvalidateWidgetReason::Paint);
            return true;
        }

        virtual FVector2D ComputeDesiredSize(float) const override { return {960., 540.}; }

        virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
                              FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
        {
            if (!Face.IsSet()) return Layer;
            using namespace VectraUI;
            const FBenchFace& F = Face.GetValue();
            const auto* Brush = FCoreStyle::Get().GetBrush("WhiteBrush");

            // Logical coordinates match TestMonitor.inl (1440 x 810 inner frame mapped cleanly onto 960 x 540).
            constexpr float S = 960.f / 1440.f; // 0.66667
            const auto Box = [&](float X, float Y, float W, float H, FLinearColor Tint)
            {
                const auto G = Geometry.ToPaintGeometry(FVector2f(W * S, H * S), FSlateLayoutTransform(FVector2f(X * S, Y * S)));
                FSlateDrawElement::MakeBox(Out, Layer, G, Brush, ESlateDrawEffect::None, Tint);
            };
            const auto Stroke = [&](FVector2D A, FVector2D B, float Thickness, FLinearColor Tint)
            {
                const FVector2D SA = A * S, SB = B * S;
                const FVector2D D = SB - SA;
                const float Thick = FMath::Max(1.f, Thickness * S);
                const FVector2D Size(D.Size() + Thick, Thick);
                const FVector2D Corner = (SA + SB - Size) * 0.5;
                const auto G = Geometry.ToPaintGeometry(FVector2f(Size), FSlateLayoutTransform(FVector2f(Corner)));
                FSlateDrawElement::MakeRotatedBox(Out, Layer, G, Brush, ESlateDrawEffect::None,
                    float(FMath::Atan2(D.Y, D.X)), TOptional<FVector2f>(), FSlateDrawElement::RelativeToElement, Tint);
            };
            const auto DrawLabel = [&](const FString& Str, float X, float Y, float SizePx, FLinearColor Tint, bool Mono, bool Bold = false)
            {
                const FSlateFontInfo Font = Mono ? NumberFace(S, SizePx) : TextFace(S, SizePx, Bold);
                const auto G = Geometry.ToPaintGeometry(FVector2f(640.f * S, (SizePx + 12.f) * S), FSlateLayoutTransform(FVector2f(X * S, Y * S)));
                FSlateDrawElement::MakeText(Out, Layer + 1, G, Str, Font, ESlateDrawEffect::None, Tint);
            };

            const auto& Run = F.Run;
            const bool Trace = Run.Id>0;
            const bool Failed = Trace && Run.FaultTick>=0;
            const float P = F.Progress;
            const bool Boot = F.Running && P*FCompanySimulation::BenchmarkSeconds<1.12f;
            const auto TunedAt = Trace ? Run.Sample(P) : FTunedBenchResult{};
            const auto& R = TunedAt.Reading;
            const FBenchTuningConfig Limits{};
            const FString Dash=TEXT("\u2014");
            const float ScaleW = 20.f * FMath::CeilToFloat(FMath::Max(40.f,
                FMath::Max(float(Run.Spec.PowerWatts), FMath::Max(Run.PeakWatts,R.Watts))) * 1.08f / 20.f);

            // Outer frame & top Relay header bar (matches TestMonitor.inl 1:1)
            Box(0, 0, 1440, 810, Graphite);
            Box(0, 0, 1440, 81, SurfaceUI);
            for (int32 I = 0; I < 3; ++I)
                Stroke({43. + I * 10., 52.}, {56. + I * 10., 29.}, 6.f, I == 1 ? ReadoutWhite : Signal);
            DrawLabel(TEXT("Relay"), 99, 22, 31, ReadoutWhite, false, true);
            Box(200, 25, 1, 30, Hairline);
            DrawLabel(TEXT("Simulated card test"), 222, 27, 22, ReadoutWhite, false, true);

            // Top 4 telemetry gauges (BOARD POWER / GPU TEMP / VRAM TEMP / CORE CLOCK)
            for (float DivX : {466.f, 588.f, 710.f, 832.f, 954.f}) Box(DivX, 20, 1, 40, Hairline);
            const FLinearColor TempCol = R.Celsius > Limits.CrashTempC ? FaultRed : (R.Celsius >= Limits.ThrottleStartTempC ? WarnAmber : ReadoutWhite);
            const FLinearColor VramCol = TunedAt.Metrics.VramTempC > 105.f ? FaultRed : (TunedAt.Metrics.VramTempC >= 95.f ? WarnAmber : ReadoutWhite);
            const FLinearColor ClkCol = TunedAt.Metrics.ClockUnstable ? FaultRed : (TunedAt.Metrics.ThermalThrottle ? WarnAmber : ReadoutWhite);
            const auto TopGauge = [&](float GX, const TCHAR* Name, const FString& Val, FLinearColor ValCol)
            {
                DrawLabel(Name, GX, 14, 13, MutedUI, true);
                DrawLabel(Trace ? Val : Dash, GX, 38, 19, Trace ? ValCol : MutedUI, true);
            };
            TopGauge(480, TEXT("POWER"), FString::Printf(TEXT("%d W"), FMath::RoundToInt(R.Watts)), TunedAt.Metrics.PowerUnstable ? WarnAmber : ReadoutWhite);
            TopGauge(602, TEXT("GPU TEMP"), FString::Printf(TEXT("%.1f \u00B0C"), R.Celsius), TempCol);
            TopGauge(724, TEXT("VRAM TEMP"), FString::Printf(TEXT("%.1f \u00B0C"), TunedAt.Metrics.VramTempC), VramCol);
            TopGauge(846, TEXT("CORE CLK"), FString::Printf(TEXT("%s MHz"), *FormatDigits(FMath::RoundToInt(R.ClockMHz))), ClkCol);

            const FLinearColor BadgeCol = Failed ? FaultRed : !Trace ? MutedUI :
                !F.Running && !Run.Passed ? WarnAmber : Signal;
            const FLinearColor BadgeBg = FMath::Lerp(SurfaceUI, BadgeCol, .12f);
            const TCHAR* BadgeText = Boot ? TEXT("POWER ON") : F.Running ? TEXT("LIVE") :
                Failed ? TEXT("FAULT") : Trace ? TEXT("LAST RUN") : TEXT("IDLE");
            const FString Card = Trace ? FString::Printf(TEXT("#%02d  /  %d GB"),Run.Id,Run.Spec.MemoryGB) :
                F.Connected ? TEXT("Connected") : TEXT("No active test");
            DrawLabel(Card, 974, 28, 19, ReadoutWhite, false, true);
            Box(1243, 20, 151, 40, BadgeBg);
            Box(1258, 35, 10, 10, BadgeCol);
            DrawLabel(BadgeText, 1278, 29, 17, BadgeCol, true);

            Box(0, 80, 1440, 1, Hairline);
            Box(972, 81, 1, 615, Hairline);

            // Left headline: Board power + big readout + duration
            DrawLabel(Trace && !F.Running ? TEXT("Last run  /  Board power") : TEXT("Board power"), 46, 106, 26, ReadoutWhite, false, true);
            DrawLabel(Trace ? FString::Printf(TEXT("%d W"), FMath::RoundToInt(R.Watts)) : Dash, 44, 140, 50, BadgeCol, true);
            Box(735, 113, 1, 64, Hairline);
            DrawLabel(F.Running ? TEXT("ELAPSED") : Failed ? TEXT("FAULT AT") : TEXT("DURATION"), 756, 113, 15, MutedUI, true);
            DrawLabel(Trace ? FString::Printf(TEXT("%.2f s"), P * FCompanySimulation::BenchmarkSeconds) : Dash, 756, 142, 28, Failed ? FaultRed : ReadoutWhite, true);

            // Main telemetry graph (Board power trace)
            constexpr float GX = 110.f, GY = 212.f, GW = 810.f, GH = 196.f;
            for (int32 I = 0; I <= 4; ++I)
            {
                const float V = GY + I * 0.25f * GH;
                Box(GX, V, GW, 1, Hairline);
                if (Trace) DrawLabel(FString::FromInt(FMath::RoundToInt(ScaleW * (1.f - I * 0.25f))), 48, V - 9.f, 15, MutedUI, true);
            }
            for (int32 I = 0; I <= 6; ++I)
                DrawLabel(FString::FromInt(2 * I) + TEXT("s"), GX + GW * I / 6.f - 8.f, GY + GH + 9.f, 14, MutedUI, true);

            const FLinearColor TraceCol = Failed ? FaultRed : Signal;
            const FLinearColor FillCol = FMath::Lerp(Graphite, TraceCol, 0.12f);
            // Every third tick of the 20 Hz simulation, plus the exact current or fault sample.
            constexpr int32 Samples = BenchRunTicks / 3;
            FVector2D PrevPt(GX, GY + GH);
            for (int32 I = 0; Trace && I <= Samples; ++I)
            {
                const float T = FMath::Min(P, float(I) / Samples);
                const float Watts = T==P ? R.Watts : Run.Sample(T).Reading.Watts;
                const float PY = GY + GH * (1.f - FMath::Clamp(Watts / ScaleW, 0.f, 1.f));
                const FVector2D CurPt(GX + GW * T, PY);
                if (I > 0)
                {
                    const float FillY = float(FMath::Max(PrevPt.Y,CurPt.Y)) + 2.f;
                    if (FillY < GY+GH) Box(PrevPt.X,FillY,FMath::Max(1.f,float(CurPt.X-PrevPt.X)-1.f),GY+GH-FillY,FillCol);
                    Stroke(PrevPt, CurPt, 2.6f, TraceCol);
                }
                PrevPt = CurPt;
                if (T >= P) break;
            }

            // Right column: 7 telemetry channel cards (matches TestMonitor.inl)
            DrawLabel(F.Running ? TEXT("TELEMETRY") : !Trace ? TEXT("IDLE") : Failed ? TEXT("AT FAULT") : TEXT("LAST RUN"), 1004, 104, 16, MutedUI, true);
            struct FChan { const TCHAR* Name; const TCHAR* Unit; float Ceil; float FBenchReading::* Field; bool Dec; };
            const FChan Chans[] = {
                {TEXT("Board power"), TEXT("W"), 450.f, &FBenchReading::Watts, false},
                {TEXT("GPU temp"), TEXT("\u00B0C"), 110.f, &FBenchReading::Celsius, true},
                {TEXT("Frame rate"), TEXT("FPS"), 180.f, &FBenchReading::FPS, false},
                {TEXT("GPU load"), TEXT("%"), 100.f, &FBenchReading::Usage, false},
                {TEXT("Core clock"), TEXT("MHz"), 3200.f, &FBenchReading::ClockMHz, false},
                {TEXT("Fan speed"), TEXT("RPM"), 3600.f, &FBenchReading::FanRPM, false},
                {TEXT("VRAM in use"), TEXT("GB"), 32.f, &FBenchReading::VRAMGB, true}
            };
            for (int32 I = 0; I < UE_ARRAY_COUNT(Chans); ++I)
            {
                const float RowY = 148.f + I * 75.f;
                const bool Active = (I == 0);
                Box(995, RowY, 419, 64, Active ? FMath::Lerp(SurfaceUI, Signal, 0.08f) : SurfaceUI);
                if (Active) Box(995, RowY + 8, 3, 48, Signal);
                DrawLabel(Chans[I].Name, 1012, RowY + 20, 19, Active ? Signal : ReadoutWhite, false, Active);
                const float Val = R.*Chans[I].Field;
                const FString ValStr = Chans[I].Dec ? FString::Printf(TEXT("%.1f %s"), Val, Chans[I].Unit)
                                                    : FString::Printf(TEXT("%s %s"), *FormatDigits(FMath::RoundToInt(Val)), Chans[I].Unit);
                DrawLabel(Trace ? ValStr : Dash, 1278, RowY + 20, 19, Active ? Signal : ReadoutWhite, true);
            }

            Box(44, 438, 880, 140, SurfaceUI);
            Box(44, 438, 880, 2, BadgeCol);
            if (Boot)
            {
                const int32 Banks=Run.Spec.ChipsRequired();
                const int32 Seen=F.ReducedMotion ? Banks : FMath::Min(Banks,1+FMath::FloorToInt(P*FCompanySimulation::BenchmarkSeconds*Banks/.90f));
                const int32 Detected=FMath::Min(Seen*Run.Spec.PackageGB,TunedAt.Metrics.EffectiveVramGB);
                DrawLabel(TEXT("POWER ON  /  MEMORY CHECK"),65,460,18,Signal,true);
                DrawLabel(FString::Printf(TEXT("%d / %d GB"),Detected,Run.Spec.MemoryGB),65,496,36,ReadoutWhite,true);
            }
            else if (Trace)
            {
                DrawLabel(F.Running ? TEXT("ACTIVE TUNING") : TEXT("LAST RUN  /  TUNING"),65,460,18,MutedUI,true);
                DrawLabel(FString::Printf(TEXT("CORE %+d MHz    MEM %+d MHz    POWER %d%%"),
                    Run.Tune.ClockOffsetMHz(), Run.Tune.MemClockOffsetMHz(), Run.Tune.PowerLimitPct),
                    65,505,23,ReadoutWhite,true);
            }
            else
            {
                DrawLabel(TEXT("AWAITING A TEST"),65,460,18,MutedUI,true);
                DrawLabel(TEXT("Measurements appear after power-on."),65,505,23,ReadoutWhite,false);
            }

            // Bottom summary strip
            Box(44, 594, 880, 88, SurfaceUI);
            if (Failed)
            {
                DrawLabel(F.FaultDetail,60,610,21,FaultRed,false,true);
                DrawLabel(TEXT("Test stopped  /  Inspect the card before restarting."),60,644,17,MutedUI,false);
            }
            else if (F.Running)
            {
                DrawLabel(FString::Printf(TEXT("RUNNING 12 s BENCHMARK   \u2022   %d%%"), FMath::FloorToInt(P * 100.f)), 60, 610, 21, Signal, true);
                Box(60, 650, 840, 8, Hairline);
                Box(60, 650, 840.f * P, 8, Signal);
            }
            else if (Trace)
            {
                DrawLabel(FString::Printf(TEXT("%s   /   %s PTS   (TARGET %s PTS)"),
                    Run.Passed ? TEXT("PASS") : TEXT("BELOW SPEC"), *FormatDigits(Run.Score), *FormatDigits(Run.Target)),
                    60, 610, 22, BadgeCol, true);
                DrawLabel(F.Removed ? TEXT("Card removed  /  Last test retained") :
                    Run.Passed ? TEXT("Test complete  /  Result saved") : TEXT("Check the buyer target and retest."),
                    60,644,17,ReadoutWhite,false);
            }
            else
            {
                DrawLabel(FString::Printf(TEXT("TARGET %s PTS   /   %d GB VRAM"),*FormatDigits(F.RequiredScore),F.RequiredVRAM),60,610,21,Signal,true);
                DrawLabel(F.Removed ? TEXT("Card removed") : F.Connected ? TEXT("Open Relay to power on the card.") :
                    TEXT("Assemble the card and connect the test rig."),60,644,17,ReadoutWhite,false);
            }

            // Bottom bar
            Box(0, 696, 1440, 114, SurfaceUI);
            Box(0, 696, 1440, 1, Hairline);
            DrawLabel(F.Removed ? TEXT("Rig idle") : TEXT("Relay"),46,738,22,Signal,false,true);
            DrawLabel(TEXT("Simulated workload"),560,740,20,MutedUI,false);
            return Layer + 2;
        }

    private:
        TOptional<FBenchFace> Face;
    };
}

void AVectraLab::SyncBenchWidget()
{
    if (!Mode || !Office || !Office->GetRootComponent()) return;
#if !UE_BUILD_SHIPPING
    // The legacy monitor fixture compares projected and widget glass.
    static const bool ProjectedOnly = FParse::Param(FCommandLine::Get(),TEXT("VectraMonitorTest")) &&
        !FParse::Param(FCommandLine::Get(),TEXT("VectraWidgetPilot"));
    if (ProjectedOnly) return;
#endif
    const auto& Company = Mode->Simulation;
    const bool HasPC = Company.Equipment().Has(Vectra::EquipComputer) && !WaitingEquipment.Has(Vectra::EquipComputer);
    // Keep the opaque display in front of the glass after the focus blend.
    // Hiding it exposes an otherwise completely covered reflected surface.
    const bool Focused = View == EView::Test && GetWorld()->GetTimeSeconds() >= StationReadyAt;
    const bool Show = !bTitle && !bAtGarage44 && HasPC && (View == EView::Walk || View == EView::Lab ||
        View == EView::Test || GetWorld()->GetTimeSeconds() < StationReadyAt);
    if (!Show)
    {
        if (BenchWidget && BenchWidget->IsVisible()) BenchWidget->SetVisibility(false);
        bSampledLive53 = false;
        return;
    }

    if (!BenchWidget)
    {
        auto* Screen = NewObject<UWidgetComponent>(Office);
        Screen->SetupAttachment(Office->GetRootComponent());
        Screen->SetWidgetSpace(EWidgetSpace::World);
        // 43.2 x 24.3 cm glass facing -X, 0.5 mm in front of the bezel glass.
        Screen->SetRelativeLocationAndRotation(FVector(17.45, 391., 109.), FRotator(0., 180., 0.));
        Screen->SetRelativeScale3D(FVector(43.2 / 960.0));
        Screen->SetPivot({0.5, 0.5});
        Screen->SetDrawAtDesiredSize(false);
        Screen->SetDrawSize({960., 540.});
        Screen->SetBlendMode(EWidgetBlendMode::Opaque);
        if (auto* UnlitMat = LoadObject<UMaterialInterface>(nullptr,
            TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Opaque.Widget3DPassThrough_Opaque")))
        {
            Screen->SetMaterial(0, UnlitMat);
        }
        Screen->SetBackgroundColor(VectraUI::Graphite);
        const float Gain = FMath::Clamp(MonitorScreenBrightness, 0.12f, 1.2f);
        Screen->SetTintColorAndOpacity(FLinearColor(Gain, Gain, Gain, 1.f));
        GlassGain53 = Gain;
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
    }

    const FVector GlassPosition = Home.BayPoint(FVector(17.45, 391., 109.) + Home.ToolDelta(DisplayedWorktop, Vectra::EquipComputer));
    const FRotator GlassTurn(0., 180. + Home.BayYaw(), 0.);
    if (BenchWidget->GetRelativeLocation() != GlassPosition || !GlassTurn.Equals(BenchWidget->GetRelativeRotation()))
        BenchWidget->SetRelativeLocationAndRotation(GlassPosition, GlassTurn);
    const float Gain = FMath::Clamp(MonitorScreenBrightness, 0.12f, 1.2f);
    if (Gain != GlassGain53)
    {
        BenchWidget->SetTintColorAndOpacity(FLinearColor(Gain, Gain, Gain, 1.f));
        GlassGain53 = Gain;
    }
    const bool Reveal = !BenchWidget->IsVisible();
    if (Reveal) BenchWidget->SetVisibility(true);

    // The HUD owns the high resolution live readout while seated. Reuse the
    // last world texture underneath and resync immediately on standing.
    const bool Live53 = Company.IsRunning();
    const double Now53 = GetWorld()->GetTimeSeconds();
    if (!Reveal && BenchWidget->GetRenderTarget())
    {
        if (Focused)
        {
            bSampledLive53 = false;
            return;
        }
        if (Live53 && bSampledLive53 && Now53 < NextGlassSample53 && Now53 >= NextGlassSample53 - 1.) return;
        // Avoid copying the entire run and dirtying Slate while the glass is
        // completely behind the viewer. Preserve the last frame for reflections.
        if (Live53 && PlayerOwner && PlayerOwner->PlayerCameraManager)
        {
            const auto* Camera53 = PlayerOwner->PlayerCameraManager.Get();
            const FVector ToScreen53 = BenchWidget->GetComponentLocation() - Camera53->GetCameraLocation();
            if (FVector::DotProduct(ToScreen53, Camera53->GetCameraRotation().Vector()) < -26.)
            {
                bSampledLive53 = false;
                return;
            }
        }
    }
    bSampledLive53 = Live53;
    NextGlassSample53 = Now53 + 1. / 15.;
    const Vectra::FBenchFace Snapshot(Company,Runs37,bRigConnected,BenchFailDetail,bReducedMotion);
    const auto Face = StaticCastSharedPtr<Vectra::SBenchFace>(BenchWidget->GetSlateWidget());
    if (Face && (Face->UpdateFace(Snapshot) || Reveal))
    {
        // Throttle snapshot creation, not delivery. Final results and a return
        // from the seated HUD must publish in the very next widget update.
        BenchWidget->SetRedrawTime(0.f);
        BenchWidget->RequestRenderUpdate();
    }
}
