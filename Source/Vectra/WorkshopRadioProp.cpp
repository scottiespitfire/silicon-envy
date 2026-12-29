#include "WorkshopRadioProp.h"
#include "WorkshopPawn.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace VectraRadioProp
{
    using FBatch = UInstancedStaticMeshComponent;
    const FName LampsTag(TEXT("WorkshopRadioLamps"));
    const FName VolumeTag(TEXT("WorkshopRadioVolume"));

    // The controls face +Y. Tip them up toward a standing listener.
    const FRotator Panel(-12.,-90.,0.);
    constexpr double DialY = 9.22;
    constexpr double DialZ = -2.28;
    constexpr double VolumeY = 2.95;

    FTransform Pointer(int32 Volume)
    {
        const FRotator Turn(0.,0.,24.*(FMath::Clamp(Volume,0,10)-5));
        const FVector P=FVector(-2.38,VolumeY,DialZ)+Turn.RotateVector({0.,0.,.89});
        return FTransform(Turn,P,FVector(.105,.21,.86)/100.);
    }

    void Put(FBatch* Batch, FVector P, FVector Size, FRotator R = FRotator::ZeroRotator)
    {
        Batch->AddInstance(FTransform(R,P,Size/100.));
    }

    void Rod(FBatch* Batch, FVector A, FVector B, double Width)
    {
        const FVector Axis = B-A;
        const FQuat Turn = FQuat::FindBetweenNormals(FVector::UpVector,Axis.GetSafeNormal());
        Batch->AddInstance(FTransform(Turn,(A+B)*.5,FVector(Width,Width,Axis.Size())/100.));
    }

    // The indicator is a single non-shadowing emissive batch. No render target,
    // light component, timer or frame update is needed when the music is playing.
    void Tune(FBatch* Lamps, int32 Preset)
    {
        Lamps->ClearInstances();
        if (Preset<1 || Preset>4) return;

        // Seven-segment preset number. The black window behind the digits is
        // exposed when the receiver is turned off.
        constexpr int32 Masks[] = {0x3f,0x06,0x5b,0x4f,0x66};
        for (int I=0; I<2; ++I)
        {
            const int32 Segments = Masks[I==0 ? 0 : Preset];
            const double Y = 8.16+2.38*I;
            const auto Segment = [&](int32 Bit,double DY,double DZ,bool Horizontal)
            {
                if (Segments & (1<<Bit))
                    Put(Lamps,{-.76,Y+DY,3.04+DZ},
                        Horizontal ? FVector(.06,1.26,.22) : FVector(.06,.23,1.04));
            };
            Segment(0,0,1.29,true);
            Segment(1,.74,.645,false);
            Segment(2,.74,-.645,false);
            Segment(3,0,-1.29,true);
            Segment(4,-.74,-.645,false);
            Segment(5,-.74,.645,false);
            Segment(6,0,0,true);
        }
        // Small signal bars and a second indicator on the top preset keys.
        for (int I=0; I<4; ++I)
        {
            const double Height = .45+.44*I;
            Put(Lamps,{-.76,2.06+.86*I,1.82+Height*.5},{.06,.48,Height});
        }
        Put(Lamps,{4.,.5+3.*Preset,7.01},{1.12,.35,.057});
        const double Angle = (Preset-2.5)*60.;
        const FRotator R(0.,0.,Angle);
        Put(Lamps,FVector(-2.69,DialY,DialZ)+R.RotateVector({0.,0.,1.52}),{.07,.22,.78},R);
    }
}

bool Vectra::AimRadio(FVector OfficeEye,FVector OfficeAim,const FTransform& RigToOffice)
{
    // Project in the original rig frame. Turning the stand does not change
    // the knob's reachable face or the distance allowed for the interaction.
    const FVector From=RigToOffice.InverseTransformPosition(OfficeEye)-RadioLocation();
    const FVector Sight=RigToOffice.InverseTransformVectorNoScale(OfficeAim);
    if(From.Y<=0. || Sight.Y>=-.2) return false;
    const double Distance=-From.Y/Sight.Y;
    const FVector Hit=From+Distance*Sight;
    return Distance<264. && FMath::Abs(Hit.X)<17. && FMath::Abs(Hit.Z)<11.;
}

void Vectra::SetRadioIndicator(AActor* Rig, int32 Station)
{
    using namespace VectraRadioProp;
    if (!Rig) return;
    TInlineComponentArray<FBatch*> Batches(Rig);
    for (FBatch* Batch : Batches)
    {
        if (Batch->ComponentHasTag(LampsTag))
        {
            Tune(Batch,Station);
            return;
        }
    }
}

void Vectra::SetRadioVolume(AActor* Rig,int32 Volume)
{
    using namespace VectraRadioProp;
    if (!IsValid(Rig)) return;
    TInlineComponentArray<FBatch*> Batches(Rig);
    for (FBatch* Batch:Batches)
    {
        if (!Batch->ComponentHasTag(VolumeTag)) continue;
        Batch->UpdateInstanceTransform(0,Pointer(Volume),false,true,true);
        return;
    }
}

bool Vectra::AdjustRadioVolume(AActor* Rig,APlayerController* Player,int32& Volume)
{
    if (!IsValid(Rig) || !IsValid(Player)) return false;
    const auto Pressed=[Player](const FKey& Key){ const auto* Owner54=Cast<AWorkshopPawn>(Player->GetPawn()); return Player->WasInputKeyJustPressed(Owner54 ? Owner54->Bindings.Pointer(Key) : Key); };
    const bool Up=Pressed(EKeys::MouseScrollUp) || Pressed(EKeys::Equals) || Pressed(EKeys::Add);
    const bool Down=Pressed(EKeys::MouseScrollDown) || Pressed(EKeys::Hyphen) || Pressed(EKeys::Subtract);
    const int32 Next=FMath::Clamp(Volume+int32(Up)-int32(Down),0,10);
    if (Volume==Next) return false;
    Volume=Next;
    SetRadioVolume(Rig,Volume);
    return true;
}

void Vectra::BuildRadioProp(AActor* Rig, UStaticMesh* Cube, UStaticMesh* Cylinder,
                            UStaticMesh* Sphere, UMaterialInterface* Paint)
{
    using namespace VectraRadioProp;
    if (!Rig || !Rig->GetRootComponent() || !Cube || !Cylinder || !Paint) return;
    TArray<FBatch*> Batches;
    const auto Finish = [&](UStaticMesh* Shape,FLinearColor Tint,float Roughness,float Metal=0.f,
                            float Grain=0.f,float Emission=0.f)
    {
        auto* Batch = NewObject<FBatch>(Rig);
        Batch->SetupAttachment(Rig->GetRootComponent());
        Batch->SetMobility(EComponentMobility::Movable);
        Batch->SetRelativeLocationAndRotation(RadioLocation(),Panel);
        Batch->SetStaticMesh(Shape);
        Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Batch->SetGenerateOverlapEvents(false);
        Batch->SetCanEverAffectNavigation(false);
        Batch->SetLightingChannels(true,true,false);
        Batch->SetCastShadow(Emission==0.f);
        auto* M = UMaterialInstanceDynamic::Create(Paint,Batch);
        M->SetVectorParameterValue(TEXT("Color"),Tint);
        M->SetScalarParameterValue(TEXT("Roughness"),Roughness);
        M->SetScalarParameterValue(TEXT("Metallic"),Metal);
        M->SetScalarParameterValue(TEXT("Grain"),Grain);
        M->SetScalarParameterValue(TEXT("Detail"),Emission>0.f ? 0.f : .24f);
        M->SetScalarParameterValue(TEXT("Emission"),Emission);
        Batch->SetMaterial(0,M);
        Batches.Add(Batch);
        return Batch;
    };
    const FLinearColor Walnut(.20f,.074f,.031f), Black(.009f,.013f,.018f),
                       Satin(.52f,.47f,.39f), Graphite(.047f,.061f,.068f);
    auto* Case = Finish(Cube,Walnut,.52f,0.f,.84f);
    auto* Corners = Finish(Cylinder,Walnut,.52f,0.f,.56f);
    auto* Face = Finish(Cube,Graphite,.43f);
    auto* Slot = Finish(Cube,Black,.31f);
    auto* Rubber = Finish(Cylinder,Black,.68f);
    auto* Trim = Finish(Cube,Satin,.43f,1.f);
    auto* Chrome = Finish(Cylinder,Satin,.38f,1.f);
    auto* Cloth = Finish(Cylinder,{.092f,.073f,.062f},.93f);
    auto* Lamps = Finish(Cube,{1.f,.39f,.065f},.44f,0.f,0.f,1.6f);
    Lamps->ComponentTags.Add(LampsTag);

    // Walnut enclosure. The short end rails meet the rounded corners at
    // tangents, with the rails stepped in slightly at the front and back.
    const FRotator Front(90.,0.,0.);
    Put(Case,{4.75,0,0},{9.5,27.6,13.});
    for (double S : {-1.,1.})
    {
        Put(Case,{4.75,S*14.4,0},{9.46,1.2,10.6});
        for (double T : {-1.,1.})
            Put(Corners,{4.75,S*13.8,T*5.3},{2.4,2.4,9.42},Front);
    }
    Put(Trim,{-.085,0,0},{.2,28.14,11.96});
    Put(Face,{-.238,0,0},{.15,27.81,11.63});
    Put(Slot,{-.34,6.42,3.04},{.12,12.33,4.07});
    Put(Trim,{-.47,6.42,3.04},{.22,11.94,3.75});
    Put(Slot,{-.64,6.42,3.04},{.16,11.62,3.48});

    // A circular, cloth-backed grille with individual stamped horizontal ribs.
    Put(Chrome,{-.45,-7.28,0},{10.91,10.91,.34},Front);
    Put(Rubber,{-.62,-7.28,0},{10.54,10.54,.18},Front);
    Put(Cloth,{-.71,-7.28,0},{10.09,10.09,.1},Front);
    for (int I=-7; I<=7; ++I)
    {
        const double Z = I*.63;
        const double Chord = 2.*FMath::Sqrt(25.-Z*Z);
        Put(Face,{-.88,-7.28,Z},{.27,Chord,.25});
    }
    Put(Trim,{-.42,-.85,0},{.22,.075,9.4});
    for (double Y : {-13.34,13.34})
        for (double Z : {-5.21,5.21})
        {
            Put(Chrome,{-.38,Y,Z},{.42,.42,.17},Front);
            Put(Slot,{-.48,Y,Z},{.05,.29,.073},{0.,0.,Y*Z});
        }

    // Concentric bezels, a knurled tuning knob and a smaller volume knob.
    Put(Rubber,{-.66,DialY,DialZ},{4.72,4.72,.76},Front);
    Put(Chrome,{-1.82,DialY,DialZ},{4.04,4.04,1.66},Front);
    Put(Rubber,{-2.62,DialY,DialZ},{3.41,3.41,.11},Front);
    for (int I=0; I<28; ++I)
    {
        const FRotator R(0.,0.,360.*I/28.);
        Put(Face,FVector(-1.77,DialY,DialZ)+R.RotateVector({0.,0.,2.02}),{1.24,.11,.073},R);
    }
    for (int I=-7; I<=7; ++I)
    {
        const FRotator R(0.,0.,I*15.);
        Put(Trim,FVector(-.36,DialY,DialZ)+R.RotateVector({0.,0.,2.78}),
            {.09,I%4 ? .086 : .18,I%4 ? .22 : .46},R);
    }
    Put(Rubber,{-.62,2.95,-2.28},{3.56,3.56,.68},Front);
    Put(Chrome,{-1.58,2.95,-2.28},{2.88,2.88,1.39},Front);
    Put(Rubber,{-2.29,VolumeY,DialZ},{2.65,2.65,.10},Front);
    auto* Marker=Finish(Cube,{.97f,.75f,.36f},.34f,.06f,0.f,.45f);
    Marker->ComponentTags.Add(VolumeTag);
    Marker->AddInstance(Pointer(10));
    for (int I=0;I<=10;++I)
    {
        const FRotator R(0.,0.,24.*(I-5));
        Put(Trim,FVector(-.405,VolumeY,DialZ)+R.RotateVector({0.,0.,2.18}),
            {.095,I%5 ? .076 : .16,I%5 ? .25 : .45},R);
    }
    for (int I=1; I<=4; ++I)
    {
        Put(Slot,{4.,.5+3.*I,6.54},{2.84,2.84,.11});
        Put(Face,{4.,.5+3.*I,6.77},{2.64,2.6,.44});
    }
    for (int I=0; I<7; ++I)
        Put(Slot,{3.1+.63*I,-3.86,6.53},{.28,7.,.085});

    // Cut each foot to the console plane in world vertical despite the pitch.
    const FVector Up = Panel.UnrotateVector(FVector::UpVector);
    for (double X : {1.45,8.05})
        for (double Y : {-12.5,12.5})
        {
            const FVector Top(X,Y,-6.44);
            const double Drop = RadioLocation().Z+Panel.RotateVector(Top).Z-RadioConsoleHeight;
            const FVector Floor = Top-Up*Drop;
            Rod(Rubber,Floor,Top,1.84);
            Rod(Chrome,Floor+Up*.41,Floor+Up*.55,1.87);
        }

    // The rear right hinge clears the row of preset keys. Lean the aerial
    // away from the TV, keeping its tip inside the console footprint.
    const FVector Base(7.41,12.34,7.27);
    Put(Rubber,Base-FVector(0.,0.,.56),{1.79,1.79,.58});
    Put(Chrome,Base-FVector(0.,0.,.12),{1.36,1.36,.42});
    const FVector Axis = FVector(.04,.155,1.).GetSafeNormal();
    Rod(Chrome,Base,Base+Axis*10.,.48);
    Rod(Rubber,Base+Axis*9.88,Base+Axis*10.36,.52);
    Rod(Chrome,Base+Axis*10.29,Base+Axis*19.,.31);
    Put(Finish(Sphere ? Sphere : Cylinder,Black,.5f),Base+Axis*19.,{.72,.72,.72});
    Tune(Lamps,1);
    for (FBatch* Batch : Batches) Batch->RegisterComponent();
}
