#include "BenchWidget.h"

#include "VectraLab.h"
#include "BenchmarkTelemetry.h"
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

            const auto& Spec = F.Starter ? StarterBoards[FMath::Clamp(F.Selection, 0, StarterCount - 1)]
                                         : Boards[FMath::Clamp(F.Selection, 0, BoardCount - 1)];
            const bool Failed = !F.Running && F.FailState != EBenchFailReason::None;
            const bool PreTest = !F.Running && !F.Ready && !Failed;
            const float P = F.Running ? F.Progress : Failed ? FMath::Clamp(F.FailProgress, 0.05f, 1.f) : 1.f;
            const auto TunedAt = ReadBenchmarkTuned(Spec, P, F.Tuning, F.SiliconQuality, F.Config, F.Defects);
            const auto& R = TunedAt.Reading;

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
            const FLinearColor TempCol = R.Celsius > F.Config.CrashTempC ? FaultRed : (R.Celsius >= F.Config.ThrottleStartTempC ? WarnAmber : ReadoutWhite);
            const FLinearColor VramCol = TunedAt.Metrics.VramTempC > 105.f ? FaultRed : (TunedAt.Metrics.VramTempC >= 95.f ? WarnAmber : ReadoutWhite);
            const FLinearColor ClkCol = TunedAt.Metrics.ClockUnstable ? FaultRed : (TunedAt.Metrics.ThermalThrottle ? WarnAmber : ReadoutWhite);
            const auto TopGauge = [&](float GX, const TCHAR* Name, const FString& Val, FLinearColor ValCol)
            {
                DrawLabel(Name, GX, 14, 13, MutedUI, true);
                DrawLabel(Val, GX, 38, 19, ValCol, true);
            };
            TopGauge(480, TEXT("POWER"), FString::Printf(TEXT("%d W"), FMath::RoundToInt(R.Watts)), TunedAt.Metrics.PowerUnstable ? WarnAmber : ReadoutWhite);
            TopGauge(602, TEXT("GPU TEMP"), FString::Printf(TEXT("%.1f \u00B0C"), R.Celsius), TempCol);
            TopGauge(724, TEXT("VRAM TEMP"), FString::Printf(TEXT("%.1f \u00B0C"), TunedAt.Metrics.VramTempC), VramCol);
            TopGauge(846, TEXT("CORE CLK"), FString::Printf(TEXT("%s MHz"), *FormatDigits(FMath::RoundToInt(R.ClockMHz))), ClkCol);

            // Status pill (PRE-TEST / LIVE / COMPLETE / CRASHED / SCORCHED / SHORTED)
            const FLinearColor BadgeCol = Failed ? FaultRed : PreTest ? HoverLime : Signal;
            const FLinearColor BadgeBg = Failed ? FMath::Lerp(SurfaceUI, FaultRed, .18f) : FMath::Lerp(SurfaceUI, Signal, .08f);
            const TCHAR* BadgeText = F.Running ? TEXT("LIVE") :
                F.FailState == EBenchFailReason::LiquidMetalShort ? TEXT("SHORTED") :
                F.FailState == EBenchFailReason::ScorchedVRM ? TEXT("SCORCHED") :
                Failed ? TEXT("CRASHED") :
                (F.Stage < 4 || !F.Connected) ? TEXT("STANDBY") :
                PreTest ? TEXT("PRE-TEST") : TEXT("COMPLETE");
            DrawLabel(F.ModelName + FString::Printf(TEXT(" / %d GB"), Spec.MemoryGB), 974, 28, 19, ReadoutWhite, false, true);
            Box(1243, 20, 151, 40, BadgeBg);
            Box(1258, 35, 10, 10, BadgeCol);
            DrawLabel(BadgeText, 1278, 29, 17, BadgeCol, true);

            Box(0, 80, 1440, 1, Hairline);
            Box(972, 81, 1, 615, Hairline);

            // Left headline: Board power + big readout + duration
            DrawLabel(TEXT("Board power"), 46, 106, 26, ReadoutWhite, false, true);
            DrawLabel(FString::Printf(TEXT("%d W"), FMath::RoundToInt(R.Watts)), 44, 140, 50, Failed ? FaultRed : Signal, true);
            Box(735, 113, 1, 64, Hairline);
            DrawLabel(PreTest ? TEXT("PREVIEW") : F.Running ? TEXT("ELAPSED") : Failed ? TEXT("FAULT AT") : TEXT("DURATION"), 756, 113, 15, MutedUI, true);
            DrawLabel(FString::Printf(TEXT("%.2f s"), P * FCompanySimulation::BenchmarkSeconds), 756, 142, 28, Failed ? FaultRed : ReadoutWhite, true);

            // Main telemetry graph (Board power trace)
            constexpr float GX = 110.f, GY = 212.f, GW = 810.f, GH = 196.f;
            for (int32 I = 0; I <= 4; ++I)
            {
                const float V = GY + I * 0.25f * GH;
                Box(GX, V, GW, 1, Hairline);
                DrawLabel(FString::FromInt(FMath::RoundToInt(450.f * (1.f - I * 0.25f))), 48, V - 9.f, 15, MutedUI, true);
            }
            for (int32 I = 0; I <= 6; ++I)
                DrawLabel(FString::FromInt(2 * I) + TEXT("s"), GX + GW * I / 6.f - 8.f, GY + GH + 9.f, 14, MutedUI, true);

            const FLinearColor TraceCol = Failed ? FaultRed : Signal;
            const FLinearColor FillCol = FMath::Lerp(Graphite, TraceCol, 0.12f);
            constexpr int32 Samples = 90;
            FVector2D PrevPt(GX, GY + GH);
            for (int32 I = 0; I <= Samples; ++I)
            {
                const float T = FMath::Min(P, float(I) / Samples);
                const float Watts = ReadBenchmark(Spec, T, F.Tuning, F.SiliconQuality, F.Config, F.Defects).Watts;
                const float PY = GY + GH * (1.f - FMath::Clamp(Watts / 450.f, 0.f, 1.f));
                const FVector2D CurPt(GX + GW * T, PY);
                if (I > 0)
                {
                    if (!PreTest) Box(PrevPt.X, FMath::Max(PrevPt.Y, CurPt.Y) + 2.f, FMath::Max(1.f, CurPt.X - PrevPt.X - 1.f), GY + GH - FMath::Max(PrevPt.Y, CurPt.Y) - 2.f, FillCol);
                    if (!PreTest || (I % 2) == 0) Stroke(PrevPt, CurPt, 2.6f, TraceCol);
                }
                PrevPt = CurPt;
                if (T >= P) break;
            }

            // Right column: 7 telemetry channel cards (matches TestMonitor.inl)
            DrawLabel(F.Running ? TEXT("TELEMETRY") : PreTest ? TEXT("ESTIMATED") : TEXT("FINAL SAMPLE"), 1004, 104, 16, MutedUI, true);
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
                DrawLabel(ValStr, 1278, RowY + 20, 19, Active ? Signal : ReadoutWhite, true);
            }

            // Bottom-left Tuning & Status panel (#16191C / #282D32 / #76B900)
            Box(44, 438, 880, 140, SurfaceUI);
            Box(44, 438, 880, 2, Signal);
            DrawLabel(TEXT("RELAY TUNING"), 58, 448, 16, Signal, true);
            DrawLabel(FString::Printf(TEXT("CORE %+d MHz   \u2022   MEM %+d MHz   \u2022   PL %d%%"),
                F.Tuning.ClockOffsetMHz(), F.Tuning.MemClockOffsetMHz(), F.Tuning.PowerLimitPct), 210, 448, 15, ReadoutWhite, true);
            Box(56, 476, 856, 1, Hairline);
            const auto DrawBar = [&](float BX, float BY, const TCHAR* Name, float Frac, const FString& Val)
            {
                DrawLabel(Name, BX, BY, 14, MutedUI, false, true);
                DrawLabel(Val, BX + 290, BY, 14, Signal, true);
                Box(BX, BY + 24, 380, 5, Hairline);
                Box(BX, BY + 24, 380.f * FMath::Clamp(Frac, 0.f, 1.f), 5, Signal);
            };
            DrawBar(58, 488, TEXT("Core Clock Offset"), float(F.Tuning.ClockOffsetSteps + 4) / 14.f, FString::Printf(TEXT("%+d MHz"), F.Tuning.ClockOffsetMHz()));
            DrawBar(486, 488, TEXT("Memory Clock Offset"), float(F.Tuning.MemClockSteps + 4) / 14.f, FString::Printf(TEXT("%+d MHz"), F.Tuning.MemClockOffsetMHz()));
            DrawBar(58, 534, TEXT("Power Limit"), float(F.Tuning.PowerLimitPct - 80) / 45.f, FString::Printf(TEXT("%d%%"), F.Tuning.PowerLimitPct));
            const TCHAR* FanLabel = F.Tuning.FanCurveMode() == EFanCurveMode::Quiet ? TEXT("Quiet") :
                                    F.Tuning.FanCurveMode() == EFanCurveMode::Aggressive ? TEXT("Aggressive") : TEXT("Balanced");
            DrawBar(486, 534, TEXT("Fan Curve"), F.Tuning.FanCurveMode() == EFanCurveMode::Quiet ? 0.25f : F.Tuning.FanCurveMode() == EFanCurveMode::Aggressive ? 1.f : 0.6f, FanLabel);

            // Bottom summary strip
            Box(44, 594, 880, 88, SurfaceUI);
            const int32 FinalScore = F.LastScore > 0 ? F.LastScore : TunedAt.Metrics.TunedScore;
            if (Failed)
            {
                DrawLabel(F.FailState == EBenchFailReason::LiquidMetalShort ? TEXT("FAIL  /  LIQUID METAL SHORT CIRCUIT") :
                          F.FailState == EBenchFailReason::ScorchedVRM ? TEXT("FAIL  /  SCORCHED VRM (>102 \u00B0C)") :
                          TEXT("FAIL  /  DRIVER TIMEOUT / INSTABILITY CRASH"), 60, 610, 21, FaultRed, false, true);
                DrawLabel(TEXT("Interact [E] to adjust tuning or return to workbench"), 60, 644, 17, MutedUI, false);
            }
            else if (F.Running)
            {
                DrawLabel(FString::Printf(TEXT("RUNNING 12 s BENCHMARK   \u2022   %d%%"), FMath::FloorToInt(P * 100.f)), 60, 610, 21, Signal, true);
                Box(60, 650, 840, 8, Hairline);
                Box(60, 650, 840.f * P, 8, Signal);
            }
            else if (F.Ready)
            {
                const bool Pass = F.MeetsSpec && FinalScore >= F.RequiredScore && TunedAt.PassedSpec;
                DrawLabel(FString::Printf(TEXT("%s   /   %s PTS   (TARGET %s PTS)"),
                    Pass ? TEXT("PASS") : TEXT("BELOW SPEC"), *FormatDigits(FinalScore), *FormatDigits(F.RequiredScore)),
                    60, 610, 22, Pass ? Signal : WarnAmber, true);
                DrawLabel(Pass ? TEXT("Card meets buyer contract — ready to pack") : TEXT("Open Relay [E] to tune clocks and re-test"), 60, 644, 17, ReadoutWhite, false);
            }
            else
            {
                DrawLabel(FString::Printf(TEXT("TARGET %s PTS   \u2022   %d GB VRAM"), *FormatDigits(F.RequiredScore), F.RequiredVRAM), 60, 610, 21, Signal, true);
                DrawLabel(F.Connected ? TEXT("Press E to open Relay, tune clocks & run 12 s benchmark") : TEXT("Assemble card and connect test rig at workbench"), 60, 644, 17, ReadoutWhite, false);
            }

            // Bottom bar
            Box(0, 696, 1440, 114, SurfaceUI);
            Box(0, 696, 1440, 1, Hairline);
            DrawLabel(TEXT("E  Open Relay"), 46, 738, 22, Signal, false, true);
            DrawLabel(F.Starter ? TEXT("Simulated workload  /  VX 10") : TEXT("Simulated workload  /  VX 90"), 560, 740, 20, MutedUI, false);
            return Layer + 2;
        }

    private:
        TOptional<FBenchFace> Face;
    };
}

void AVectraLab::SyncBenchWidget()
{
    if (!Mode || !Office || !Office->GetRootComponent()) return;
    const auto& Company = Mode->Simulation;
    const bool HasPC = Company.Equipment().Has(Vectra::EquipComputer) && !WaitingEquipment.Has(Vectra::EquipComputer);
    const bool Show = !bTitle && HasPC && (View == EView::Walk || View == EView::Lab || GetWorld()->GetTimeSeconds() < StationReadyAt);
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
    BenchWidget->SetTintColorAndOpacity(FLinearColor(Gain, Gain, Gain, 1.f));
    const bool Reveal = !BenchWidget->IsVisible();
    if (Reveal) BenchWidget->SetVisibility(true);

    const int32 ActiveSel = Company.GetOrder().Lab.Selection();
    const Vectra::FGpuTuning BenchTune = Company.IsRunning() ? LastTestedTuning : ActiveTuning;
    const Vectra::FBenchFace Snapshot(
        Company, bRigConnected, BenchTune, CurrentSiliconQuality(ActiveSel),
        GetBenchTuningConfig(), CurrentAssemblyDefects(ActiveSel),
        BenchFailState, BenchFailProgress);
    const auto Face = StaticCastSharedPtr<Vectra::SBenchFace>(BenchWidget->GetSlateWidget());
    if (Face && (Face->UpdateFace(Snapshot) || Reveal))
    {
        BenchWidget->SetRedrawTime(Company.IsRunning() ? 1.f / 15.f : 0.f);
        BenchWidget->RequestRenderUpdate();
    }
}
