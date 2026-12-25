#include "WorkshopMonitor.h"

#include "CoreMinimal.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Actor.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/App.h"
#include "ProceduralMeshComponent.h"
#include "MonitorGeometry.inl"

namespace VectraMonitor
{
    struct FDesktopSection
    {
        TArray<FVector> Points;
        TArray<FVector> Normals;
        TArray<FVector2D> UV;
        TArray<FProcMeshTangent> Tangents;
        TArray<int32> Faces;

        void Add(FVector P, FVector N, FVector2D Tex)
        {
            Points.Add(P);
            UV.Add(Tex);
            Normals.Add(N);
            // Match the generator's dominant-axis UV projection.
            const FVector Abs = N.GetAbs();
            const bool Side = Abs.Y >= Abs.X && Abs.Y >= Abs.Z;
            const FVector UAxis = Side ? FVector::ForwardVector : FVector::RightVector;
            const FVector VAxis = Abs.Z > FMath::Max(Abs.X,Abs.Y)
                ? -FVector::ForwardVector : -FVector::UpVector;
            const FVector T = FVector::VectorPlaneProject(UAxis, N).GetSafeNormal();
            Tangents.Emplace(T, FVector::DotProduct(FVector::CrossProduct(N,T), VAxis) < 0.);
        }

        void Commit(UProceduralMeshComponent* Mesh, int32 Slot, UMaterialInterface* Paint,
                    FLinearColor Tint, float Roughness, float Metallic, float Detail, float Emission) const
        {
            Mesh->CreateMeshSection(Slot, Points, Faces, Normals, UV, TArray<FColor>(), Tangents, false);
            auto* Surface = UMaterialInstanceDynamic::Create(Paint, Mesh);
            Surface->SetVectorParameterValue(TEXT("Color"), Tint);
            Surface->SetScalarParameterValue(TEXT("Roughness"), Roughness);
            Surface->SetScalarParameterValue(TEXT("Metallic"), Metallic);
            Surface->SetScalarParameterValue(TEXT("Detail"), Detail);
            Surface->SetScalarParameterValue(TEXT("Grain"), 0.f);
            Surface->SetScalarParameterValue(TEXT("Emission"), Emission);
            Mesh->SetMaterial(Slot, Surface);
        }
    };

    // A small, static desktop for the walking camera. Coordinates are
    // 1600 x 900 inside the exact glass area. The desk HUD owns interaction.
    struct FScreenLayer : FDesktopSection
    {
        double Depth = 19.97;

        int32 Pixel(FVector2D P)
        {
            const int32 Id = Points.Num();
            Add(FVector(Depth, -44.+P.X*.0375, 127.875-P.Y*.0375),
                -FVector::ForwardVector, FVector2D(P.X/1600., P.Y/900.));
            return Id;
        }

        void Line(double X, double Y, double EndX, double EndY, double Width)
        {
            const FVector2D A(X,Y), B(EndX,EndY);
            const FVector2D Offset = FVector2D(Y-EndY,EndX-X).GetSafeNormal() * (.5*Width);
            const int32 Start = Pixel(A-Offset);
            Pixel(B-Offset);
            Pixel(B+Offset);
            Pixel(A+Offset);
            Faces.Append({Start, Start+2, Start+1, Start, Start+3, Start+2});
        }

        void Rect(double X, double Y, double W, double H)
        {
            Line(X,Y+.5*H,X+W,Y+.5*H,H);
        }

        void Envelope(double X, double Y, double Size)
        {
            const double H = Size*.7, W = Size*.12;
            Rect(X,Y,Size,W);
            Rect(X,Y+H-W,Size,W);
            Rect(X,Y+W,W,H-2*W);
            Rect(X+Size-W,Y+W,W,H-2*W);
            Line(X+W*.5,Y+W*.5,X+Size*.5,Y+H*.6,W);
            Line(X+Size-W*.5,Y+W*.5,X+Size*.5,Y+H*.6,W);
        }
    };

    static void DrawDesktop(UProceduralMeshComponent* Mesh, UMaterialInterface* Paint)
    {
        int32 Slot=0;
        double Z=19.97;
        auto Panel=[&](FLinearColor Tint,auto Draw)
        {
            FScreenLayer Plane;
            Plane.Depth=Z;
            Draw(Plane);
            Plane.Commit(Mesh,Slot++,Paint,Tint,1.f,0.f,0.f,1.f);
            Z-=.018;
        };
        // Match the live dark-studio Silicon Envy desktop wallpaper (midnight
        // slate/teal gradient, soft pale moon, distant ridges, crisp dock).
        for (int32 I=0;I<6;++I)
        {
            const float T=I/5.f;
            Panel(FLinearColor(.010f+.018f*T,.022f+.036f*T,.032f+.042f*T),[&](FScreenLayer& P)
            { P.Rect(0,90.*I,1600,90.5); });
        }
        Panel({.82f,.89f,.86f},[](FScreenLayer& P){
            for (int32 I=-14;I<15;++I)
            {
                const double W=FMath::Sqrt(56.*56.-16.*I*I);
                P.Rect(1080-W,210+4*I,2.*W,4.2);
            }
        });
        for(int32 Row=0;Row<3;++Row)
        {
            const FLinearColor Ridge[]={ {.018f,.038f,.049f},{.012f,.027f,.035f},{.007f,.016f,.022f} };
            Panel(Ridge[Row],[&](FScreenLayer& P){
                for(int32 I=0;I<100;++I)
                {
                    const double Top=380.+52.*Row-0.95*FMath::Abs(I-62)
                        +16.*FMath::Sin(I*.20+Row*2.7)+6.*FMath::Sin(I*.58+Row);
                    P.Rect(16.*I,Top,16.2,540.-Top);
                }
            });
        }
        Panel({.008f,.024f,.031f},[](FScreenLayer& P){ P.Rect(0,531,1600,303); });
        Panel({.005f,.010f,.014f},[](FScreenLayer& P){ P.Rect(0,832,1600,68); });
        // Subtle Silicon Envy lime brand bars on the taskbar left.
        Panel({.54f,.92f,.10f},[](FScreenLayer& P){
            for(int32 I=0;I<3;++I) P.Line(34.+I*14.,882.,48.+I*14.,850.,7.);
        });
        const FLinearColor Icon[]={ {.18f,.62f,1.f},{.16f,.82f,.60f},{.99f,.58f,.2f},{.68f,.54f,1.f} };
        for(int32 I=0;I<4;++I)
            Panel(Icon[I],[&](FScreenLayer& P){ P.Rect(86.,78.+I*180.,77,77); P.Rect(720.+I*53,848,33,33); });
        Panel({.87f,.90f,.91f},[](FScreenLayer& P){
            P.Envelope(99,99,52);
            for(int32 I=0;I<4;++I) P.Rect(85.,168.+I*180.,80,8);
            P.Rect(1426,860,118,8);
            for(int32 I=0;I<9;++I) P.Rect(1028.+44.*FMath::Sin(I*2.),545.+I*15,96.-I*8,2.5);
        });
    }

    // The walk camera sees the entire glass at roughly a tenth of the
    // desktop resolution. Use the same envelope silhouette, with no tiny
    // text or time-based effects. All three layers share one visibility bit.
    static void DrawMailNotice(UProceduralMeshComponent* Mesh, UMaterialInterface* Paint)
    {
        FScreenLayer Tile, Letter, Badge;
        Tile.Depth=19.64;
        Tile.Rect(634,292,332,248);
        Tile.Commit(Mesh,0,Paint,{.004f,.009f,.012f},1.f,0.f,0.f,1.f);
        Letter.Depth=19.62;
        Letter.Envelope(684,337,232);
        Letter.Commit(Mesh,1,Paint,{.89f,.91f,.84f},1.f,0.f,0.f,1.f);
        Badge.Depth=19.60;
        // Solid unread dot at the folded corner. No animation or bloom flare.
        for (int32 I=-11;I<=11;++I)
        {
            const double W=FMath::Sqrt(46.*46.-16.*I*I);
            Badge.Rect(927-W,320+4*I,2.*W,4.1);
        }
        Badge.Commit(Mesh,2,Paint,{.54f,.92f,.10f},1.f,0.f,0.f,1.f);
    }

    static TWeakObjectPtr<AActor> LiveOffice;
    static TWeakObjectPtr<UProceduralMeshComponent> LiveDesktop;
    static TWeakObjectPtr<UTextureRenderTarget2D> LiveRT;
    static TWeakObjectPtr<UMaterialInstanceDynamic> LiveDisplay;
    static float LiveGain = 0.32f;
}

void Vectra::BuildMonitor(AActor* Office, UMaterialInterface* Paint)
{
    using namespace VectraMonitor;
    if (!Office || !Office->GetRootComponent() || !Paint) return;
    const auto MakeMesh = [Office](bool bCastShadow)
    {
        auto* Part = NewObject<UProceduralMeshComponent>(Office);
        Part->SetupAttachment(Office->GetRootComponent());
        Part->SetMobility(EComponentMobility::Movable);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCanEverAffectNavigation(false);
        Part->SetLightingChannels(true,true,false);
        Part->SetCastShadow(bCastShadow);
        Part->ComponentTags.Add(TEXT("HomeOfficeGroup"));
        return Part;
    };

    auto* Mesh = MakeMesh(true);
    TArray<int32> Remap;
    for (int32 Slot=0; Slot<int32(UE_ARRAY_COUNT(Sections)); ++Slot)
    {
        const auto& Source = Sections[Slot];
        Remap.Init(INDEX_NONE, UE_ARRAY_COUNT(Vertices));
        FDesktopSection Data;
        Data.Faces.Reserve(Source.Count);
        for (int32 I=Source.First; I<Source.First+Source.Count; ++I)
        {
            const int32 Original = Indices[I];
            int32& Local = Remap[Original];
            if (Local == INDEX_NONE)
            {
                const auto& V = Vertices[Original];
                Local = Data.Points.Num();
                Data.Add({V.X,V.Y,V.Z}, FVector(V.NX,V.NY,V.NZ).GetSafeNormal(), {V.U,V.V});
            }
            Data.Faces.Add(Local);
        }
        const bool Glass = Slot==0;
        const bool Light = Slot==7;
        const FLinearColor Tint = Glass ? FLinearColor(.002f,.003f,.004f)
                                        : FLinearColor(Source.R,Source.G,Source.B);
        Data.Commit(Mesh, Slot, Paint, Tint, Glass ? 0.08f : Source.Roughness, Glass ? 0.12f : Source.Metallic,
                    Glass || Light ? 0.f : .29f, Glass ? 0.f : (Light ? 1.6f : 0.f));
    }
    Mesh->RegisterComponent();

    // Each section uses the entire component's bounds during VSM culling.
    // The physical glass already casts the shadow for all desktop pixels.
    auto* Desktop = MakeMesh(false);
    bool bLiveReady = false;
    if (FApp::CanEverRender() && FSlateApplication::IsInitialized())
    {
        if (auto* WidgetMat = LoadObject<UMaterialInterface>(nullptr,
            TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Opaque.Widget3DPassThrough_Opaque")))
        {
            auto* RT = NewObject<UTextureRenderTarget2D>(Desktop);
            auto* Display = UMaterialInstanceDynamic::Create(WidgetMat, Desktop);
            if (RT && Display)
            {
                RT->ClearColor = FLinearColor::Black;
                RT->bForceLinearGamma = false;
                RT->SRGB = true;
                RT->bNeedsTwoCopies = false;
                RT->bAutoGenerateMips = false;
                RT->InitCustomFormat(1920, 1080, PF_B8G8R8A8, false);
                RT->UpdateResourceImmediate(true);

                const TArray<FVector> QuadPoints = {
                    {19.97, -44., 127.875}, {19.97, 16., 127.875},
                    {19.97,  16.,  94.125}, {19.97, -44., 94.125}
                };
                const TArray<FVector2D> QuadUV = { {0., 0.}, {1., 0.}, {1., 1.}, {0., 1.} };
                const TArray<int32> QuadFaces = { 0, 2, 1, 0, 3, 2 };
                TArray<FVector> QuadNormals;
                QuadNormals.Init(-FVector::ForwardVector, 4);
                Desktop->CreateMeshSection(0, QuadPoints, QuadFaces, QuadNormals, QuadUV,
                    TArray<FColor>(), TArray<FProcMeshTangent>(), false);

                Display->SetTextureParameterValue(TEXT("SlateUI"), RT);
                Display->SetVectorParameterValue(TEXT("BackColor"), FLinearColor::Black);
                Display->SetVectorParameterValue(TEXT("TintColorAndOpacity"), FLinearColor(LiveGain, LiveGain, LiveGain, 1.f));
                Desktop->SetMaterial(0, Display);

                LiveOffice = Office;
                LiveDesktop = Desktop;
                LiveRT = RT;
                LiveDisplay = Display;
                bLiveReady = true;
            }
        }
    }
    if (!bLiveReady)
    {
        LiveOffice = nullptr;
        LiveDesktop = nullptr;
        LiveRT = nullptr;
        LiveDisplay = nullptr;
        DrawDesktop(Desktop, Paint);
    }
    Desktop->RegisterComponent();

    // Preserve CustomerMailNotice tag for HomePlayback attachment checks, always hidden
    // because the unified live desktop UI renders the Mail icon badge and notification card.
    auto* Notice=MakeMesh(false);
    Notice->ComponentTags.Add(TEXT("CustomerMailNotice"));
    Notice->SetVisibility(false);
    DrawMailNotice(Notice,Paint);
    Notice->RegisterComponent();
}

UPrimitiveComponent* Vectra::MonitorScreenMesh(AActor* Office)
{
    using namespace VectraMonitor;
    if (!IsValid(Office) || LiveOffice.Get() != Office) return nullptr;
    return LiveDesktop.Get();
}

bool Vectra::BeginMonitorCanvas(AActor* Office, UCanvas*& OutCanvas, FDrawToRenderTargetContext& OutContext)
{
    using namespace VectraMonitor;
    OutCanvas = nullptr;
    if (!IsValid(Office) || !FApp::CanEverRender() || !FSlateApplication::IsInitialized()) return false;
    if (LiveOffice.Get() != Office) return false;
    auto* ScreenMesh = LiveDesktop.Get();
    auto* RenderTex = LiveRT.Get();
    UWorld* WorldPtr = Office->GetWorld();
    if (!IsValid(ScreenMesh) || !IsValid(RenderTex) || !IsValid(WorldPtr) || WorldPtr->bIsTearingDown) return false;
    FVector2D CanvasSize;
    UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(ScreenMesh, RenderTex, OutCanvas, CanvasSize, OutContext);
    return IsValid(OutCanvas);
}

void Vectra::EndMonitorCanvas(AActor* Office, const FDrawToRenderTargetContext& Context)
{
    using namespace VectraMonitor;
    if (!IsValid(Office) || LiveOffice.Get() != Office) return;
    if (auto* ScreenMesh = LiveDesktop.Get())
    {
        UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(ScreenMesh, Context);
    }
}

void Vectra::SetMonitorBrightness(AActor* Office, float Gain)
{
    using namespace VectraMonitor;
    LiveGain = FMath::Clamp(Gain, 0.08f, 1.2f);
    if (!IsValid(Office) || LiveOffice.Get() != Office) return;
    if (auto* Display = LiveDisplay.Get())
    {
        Display->SetVectorParameterValue(TEXT("TintColorAndOpacity"), FLinearColor(LiveGain, LiveGain, LiveGain, 1.f));
    }
}

void Vectra::ShowCustomerMail(AActor* Office, bool /*Unread*/)
{
    // Giant center mail badge retired; the unified live desktop UI handles unread mail visuals.
    static TWeakObjectPtr<AActor> LastOffice;
    static TWeakObjectPtr<UProceduralMeshComponent> LastNotice;
    if (!Office) return;
    if (LastOffice.Get() != Office)
    {
        LastOffice = Office;
        LastNotice = Office->FindComponentByTag<UProceduralMeshComponent>(TEXT("CustomerMailNotice"));
    }
    if (auto* Notice = LastNotice.Get())
    {
        if (Notice->IsVisible()) Notice->SetVisibility(false);
    }
}

#include "../../Tools/Blender/FanGeometry.inl"

// Preserve Blender's local housing coordinates. Only the impeller moves.
// Keep the cage in the shadow pass, without invalidating it for blade motion.
USceneComponent* Vectra::BuildFan(AActor* Office, UMaterialInterface* Paint)
{
    if (!Office || !Paint) return nullptr;
    const FVector Pivot(0.,0.,20.9);
    USceneComponent* Parent = Office->GetRootComponent();
    TArray<int32> Remap;
    for (int32 Piece=0; Piece<2; ++Piece)
    {
        const bool Rotating=Piece==1;
        auto* Mesh=NewObject<UProceduralMeshComponent>(Office);
        Mesh->SetupAttachment(Parent);
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetRelativeLocationAndRotation(Rotating ? Pivot : FVector(22.,-71.,75.),
            Rotating ? FRotator::ZeroRotator : FRotator(0.,-19.,0.));
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetCastShadow(!Rotating);
        if(!Rotating) Mesh->ComponentTags.Add(TEXT("HomeOfficeGroup"));
        Mesh->SetLightingChannels(true,true,false);
        const int32 First=Rotating ? VectraFan::FirstRotorSection : 0;
        const int32 Last=Rotating ? UE_ARRAY_COUNT(VectraFan::Sections) : VectraFan::FirstRotorSection;
        for (int32 I=First; I<Last; ++I)
        {
            const auto& Section=VectraFan::Sections[I];
            VectraMonitor::FDesktopSection Data;
            Remap.Init(INDEX_NONE,UE_ARRAY_COUNT(VectraFan::Vertices));
            Data.Faces.Reserve(Section.Count);
            for (int32 J=Section.First; J<Section.First+Section.Count; ++J)
            {
                const int32 Global=VectraFan::Indices[J];
                int32& Index=Remap[Global];
                if (Index==INDEX_NONE)
                {
                    const auto& V=VectraFan::Vertices[Global];
                    Index=Data.Points.Num();
                    Data.Add(FVector(V.X,V.Y,V.Z)-(Rotating ? Pivot : FVector::ZeroVector),
                        FVector(V.NX,V.NY,V.NZ).GetSafeNormal(),{V.U,V.V});
                }
                Data.Faces.Add(Index);
            }
            Data.Commit(Mesh,I-First,Paint,FLinearColor(Section.R,Section.G,Section.B),
                Section.Roughness,Section.Metallic,.24f,0.f);
        }
        Mesh->RegisterComponent();
        Parent=Mesh;
    }
    return Parent;
}
