#include "VectraLab.h"

#include "BenchWidget.h"
#include "WorkshopPalette.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/WidgetComponent.h"
#include "Engine/Canvas.h"
#include "GameFramework/PlayerController.h"

void AVectraLab::DrawRigDisplay()
{
    if (!Mode || !Office || !Canvas || !Canvas->SceneView || !PlayerOwner || !PlayerOwner->PlayerCameraManager) return;
    const auto& Company = Mode->Simulation;
    if (!Company.Equipment().Has(Vectra::EquipComputer) || WaitingEquipment.Has(Vectra::EquipComputer)) return;
    if (BenchWidget && BenchWidget->IsVisible() && BenchWidget->GetRenderTarget()) return;

    // The workshop instances have no collision for a visibility trace. Restrict
    // the display to the same side of the dividing wall as the installed bench.
    // Reject rear/grazing views and any tray carried in front of the camera.
    const FVector Origin = Office->GetActorLocation();
    const FVector Eye = PlayerOwner->PlayerCameraManager->GetCameraLocation() - Origin;
    const FVector Glass=Home.ComputerPoint({17.5,391.,109.});
    const FVector Ray = Home.BayTurn().UnrotateVector(Glass - Eye);
    const bool SameRoom=Home.BayPose().Y>220. ? Eye.Y>232. : Eye.Y<220.;
    if (!SameRoom || Eye.Z < 96. || Ray.X < 24. || Ray.X < .37 * Ray.Size() ||
        (Carry && !Carry->IsHidden())) return;
    const FVector Forward = Home.BayTurn().UnrotateVector(PlayerOwner->PlayerCameraManager->GetCameraRotation().Vector());
    // The entire glass must be ahead of the near plane during camera blends.
    const double Nearest = FVector::DotProduct(Forward,Ray) - 21.6*FMath::Abs(Forward.Y) - 12.15*FMath::Abs(Forward.Z);
    if (Nearest <= 10.) return;

    // Project every vertex on the monitor plane, including the thickness of
    // diagonal lines. A screen-space outline would creep over the thin bezel.
    const FVector UpperLeft = Origin + Glass + Home.BayTurn().RotateVector(FVector(0.,-21.6,12.15));
    const auto Pixel = [&](FVector2D P)
    {
        const FVector Q = Canvas->Project(UpperLeft + Home.BayTurn().RotateVector(FVector(0.,P.X*.135,-P.Y*.135)));
        return FVector2D(Q.X,Q.Y);
    };
    FBox2D Bounds(ForceInit);
    for (double U : {0.,320.})
        for (double V : {0.,180.}) Bounds += Pixel({U,V});
    if (Bounds.Max.X <= 0. || Bounds.Max.Y <= 0. || Bounds.Min.X >= Canvas->ClipX ||
        Bounds.Min.Y >= Canvas->ClipY || Bounds.GetSize().X < 35.) return;

    TArray<FCanvasUVTri> Tris;
    Tris.Reserve(300);
    const auto Triangle = [&](FVector2D A, FVector2D B, FVector2D C, FLinearColor Tint)
    {
        FCanvasUVTri& Face = Tris.AddDefaulted_GetRef();
        Face.V0_Pos=A; Face.V1_Pos=B; Face.V2_Pos=C;
        Face.V0_Color=Face.V1_Color=Face.V2_Color=Tint;
    };
    const auto Quad = [&](FVector2D A, FVector2D B, FVector2D C, FVector2D D, FLinearColor Tint)
    {
        A=Pixel(A); B=Pixel(B); C=Pixel(C); D=Pixel(D);
        Triangle(A,B,C,Tint);
        Triangle(A,C,D,Tint);
    };
    const auto Rect = [&](double X, double Y, double W, double H, FLinearColor Tint)
    {
        Quad({X,Y},{X+W,Y},{X+W,Y+H},{X,Y+H},Tint);
    };
    const auto Stroke = [&](FVector2D A, FVector2D B, double Thickness, FLinearColor Tint)
    {
        const FVector2D Along = (B-A).GetSafeNormal() * (.5*Thickness);
        const FVector2D Across(-Along.Y,Along.X);
        Quad(A-Along-Across,B+Along-Across,B+Along+Across,A-Along+Across,Tint);
    };

    Vectra::FBenchFace(Company,Runs37,bRigConnected,BenchFailDetail,bReducedMotion).Paint(Rect,Stroke);
    Canvas->K2_DrawTriangle(nullptr,MoveTemp(Tris));
}

void Vectra::FBenchFace::Paint(TFunctionRef<void(double,double,double,double,FLinearColor)> Rect,
                              TFunctionRef<void(FVector2D,FVector2D,double,FLinearColor)> Stroke) const
{
    using namespace VectraUI;
    if (!Run.Id)
    {
        // Minimal dark Relay standby fallback (real Slate Relay UI renders via BenchWidget).
        Rect(2,2,316,176,Graphite);
        Rect(2,2,316,24,SurfaceUI);
        Rect(2,26,316,1,Hairline);
        Rect(14,38,292,102,SurfaceUI);
        for(int I=0; I<3; ++I) Rect(117.+I*31.,86,22,5,MutedUI);
        Rect(14,148,292,16,SurfaceUI);
        Rect(14,148,Connected ? 292 : 64,2,Signal);
        return;
    }
    const auto Reading = Run.Sample(Progress).Reading;
    const FLinearColor Ink = Running ? Signal : Run.FaultTick>=0 ? FaultRed : Run.Passed ? ReadoutWhite : WarnAmber;
    const float ScaleW = 20.f * FMath::CeilToFloat(FMath::Max(40.f,
        FMath::Max(float(Run.Spec.PowerWatts), FMath::Max(Run.PeakWatts,Reading.Watts))) * 1.08f / 20.f);
    Rect(2,2,316,176,Graphite);
    Rect(14,55,292,94,SurfaceUI);
    for(int I=1; I<4; ++I) Rect(14,55.+23.5*I,292,1.2,Hairline);

    // Three seven-segment digits remain on the glass even during the oblique
    // cut from the card. The final value is the last sample, not the rating.
    constexpr uint8 Segments[] = {0x3f,0x06,0x5b,0x4f,0x66,0x6d,0x7d,0x07,0x7f,0x6f};
    const int32 Watts = FMath::Clamp(FMath::RoundToInt(Reading.Watts),0,999);
    for(int I=0, Place=100; I<3; ++I, Place/=10)
    {
        if (Watts < Place && I < 2) continue;
        const uint8 Bits = Segments[(Watts/Place)%10];
        const double X = 15.+I*25.;
        if (Bits&1)  Rect(X+2,11,16,4,Ink);
        if (Bits&2)  Rect(X+16,14,4,13,Ink);
        if (Bits&4)  Rect(X+16,30,4,13,Ink);
        if (Bits&8)  Rect(X+2,42,16,4,Ink);
        if (Bits&16) Rect(X,30,4,13,Ink);
        if (Bits&32) Rect(X,14,4,13,Ink);
        if (Bits&64) Rect(X+2,26.5,16,4,Ink);
    }
    Stroke({94,26},{99,43},3.5,MutedUI);
    Stroke({99,43},{105,32},3.5,MutedUI);
    Stroke({105,32},{111,43},3.5,MutedUI);
    Stroke({111,43},{116,26},3.5,MutedUI);
    if (Running)
        for(int I=0; I<3; ++I) Rect(282.+I*9.,32.-6.*I,5,9.+6.*I,Ink);
    else if (Run.FaultTick>=0)
    {
        Stroke({282,19},{304,41},4.5,Ink);
        Stroke({282,41},{304,19},4.5,Ink);
    }
    else if (!Run.Passed)
        Rect(280,28,24,5,Ink);
    else
    {
        Stroke({280,29},{289,38},4.5,Ink);
        Stroke({289,38},{304,18},4.5,Ink);
    }

    // Same tick spacing as the widget. Never draw past a fault.
    constexpr int32 Samples = BenchRunTicks / 3;
    const auto Point = [&](float T)
    {
        const float W = T==Progress ? Reading.Watts : Run.Sample(T).Reading.Watts;
        return FVector2D(18.+284.*T,145.-86.*FMath::Clamp(W/ScaleW,0.f,1.f));
    };
    FVector2D Last = Point(0.f);
    for(int32 I=1; I<=Samples; ++I)
    {
        const float T = FMath::Min(Progress,float(I)/Samples);
        const FVector2D Next = Point(T);
        if (T>0.f) Stroke(Last,Next,3.4,Ink);
        Last = Next;
        if (T>=Progress) break;
    }
    Rect(Last.X-3.,Last.Y-3.,6,6,Ink);
    Rect(14,159,292,6,Hairline);
    if (Progress>0.f) Rect(14,159,292.*Progress,6,Ink);
}
