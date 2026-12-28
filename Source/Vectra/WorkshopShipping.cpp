#include "WorkshopShipping.h"
#include "WorkshopMovement.h"
#include "WorkshopRooms.h"
#include "ModularBay.h"
#include "GPUHardware.h"

#include "Camera/CameraComponent.h"
#include "CompanySimulation.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace VectraShipping
{
    // Centimetres from the apartment origin. Both cartons use the same drop
    // point, with the smaller return mailer resting on the floor.
    const FVector Desk(9.,53.,80.);
    const FVector Printer(-20.,53.,83.);
    const FTransform Door(FRotator(0.,90.,0.),FVector(-220.,-274.,6.22));
    const FName MakerSlip(TEXT("MailerMaker"));
    const FName ModelSlip(TEXT("MailerModel"));

    // Matching finishes are shared across the printer, the ejected label,
    // and both states of the die-cut mailer. Batch by shape and material.
    struct FBuilder
    {
        enum ETone { Kraft, Flute, Tape, Foam, Ink, Shell, Trim, Paper, Amber, Lamp, Count };
        UMaterialInstanceDynamic* Finish[Count]{};
        UInstancedStaticMeshComponent* Batches[2][Count]{};
        AActor* Office;
        AActor* Owner = nullptr;
        UStaticMesh* Box;
        UStaticMesh* Round;

        FBuilder(AActor* Room, UStaticMesh* Cube, UStaticMesh* Cylinder, UMaterialInterface* Paint)
            : Office(Room), Box(Cube), Round(Cylinder)
        {
            const FLinearColor Tint[Count] = {
                {.43f,.233f,.106f}, {.63f,.397f,.194f}, {.73f,.522f,.284f},
                {.042f,.052f,.061f}, {.009f,.014f,.017f}, {.63f,.65f,.62f},
                {.111f,.143f,.153f}, {.91f,.902f,.846f}, {.98f,.581f,.033f}, {.45f,.86f,.026f}
            };
            for(int I=0; I<Count; ++I)
            {
                auto* M=UMaterialInstanceDynamic::Create(Paint,Office);
                M->SetVectorParameterValue(TEXT("Color"),Tint[I]);
                M->SetScalarParameterValue(TEXT("Metallic"),0.f);
                M->SetScalarParameterValue(TEXT("Roughness"),I==Foam ? .96f : I==Tape ? .28f : I<=Flute ? .79f : .5f);
                M->SetScalarParameterValue(TEXT("Detail"),I==Foam ? 1.f : I<=Flute ? .73f : .16f);
                M->SetScalarParameterValue(TEXT("Emission"),I==Lamp ? .66f : 0.f);
                Finish[I]=M;
            }
        }

        AActor* Spawn(const FTransform& Local, bool Hidden=false)
        {
            Owner=Office->GetWorld()->SpawnActor<AActor>();
            if(!Owner) return nullptr;
            auto* Root=NewObject<USceneComponent>(Owner);
            Root->SetMobility(EComponentMobility::Movable);
            Owner->SetRootComponent(Root);
            Root->RegisterComponent();
            Owner->SetActorTransform(Local*Office->GetActorTransform());
            Owner->SetActorHiddenInGame(Hidden);
            return Owner;
        }

        void Put(ETone Tone, FVector P, FVector Size, FRotator R=FRotator::ZeroRotator, bool Cylinder=false)
        {
            auto*& M=Batches[Cylinder ? 1 : 0][Tone];
            if(!M)
            {
                M=NewObject<UInstancedStaticMeshComponent>(Owner);
                M->SetupAttachment(Owner->GetRootComponent());
                M->SetMobility(EComponentMobility::Movable);
                M->SetStaticMesh(Cylinder ? Round : Box);
                M->SetMaterial(0,Finish[Tone]);
                if(Tone==Kraft) M->ComponentTags.Add(VectraHardware::PackTag);
                if(Tone==Tape) M->ComponentTags.Add(VectraHardware::BandTag);
                M->SetLightingChannels(true,true,false);
                M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                M->SetCanEverAffectNavigation(false);
            }
            M->AddInstance(FTransform(R,P,Size/100.));
        }

        void Register()
        {
            for(auto& Row : Batches)
                for(auto*& M : Row)
                {
                    if(M) M->RegisterComponent();
                    M=nullptr;
                }
        }

        // A small anti-static warning printed on the liner and the outer lid.
        void Caution(FVector Base, FRotator Tilt)
        {
            auto Mark=[&](ETone Tone, FVector P, FVector Size, double Angle=0.) {
                const FQuat Rot=Tilt.Quaternion()*FRotator(0,Angle,0).Quaternion();
                Put(Tone,Base+Tilt.RotateVector(P),Size,Rot.Rotator());
            };
            Mark(Amber,{0,0,0},{5.1,5.1,.055});
            Mark(Ink,{-1.61,0,.04},{.22,4.39,.05});
            for(double S : {-1.,1.})
                Mark(Ink,{.24,1.06*S,.04},{4.45,.22,.05},-S*30.);
            Mark(Ink,{.07,0,.04},{1.55,.33,.05});
            Mark(Ink,{-1.08,0,.04},{.35,.35,.05});
        }

        // The same thermal image leaves the print head and lands on the lid.
        // White stock, service stripe, VX mark, address block and tracking bars.
        void Waybill(FVector Center, double Pitch)
        {
            const FRotator Tilt(Pitch,0,0);
            auto Print=[&](ETone Tone, double X, double Y, double H, double W, double Angle=0.) {
                const FQuat Rot=Tilt.Quaternion()*FRotator(0,Angle,0).Quaternion();
                Put(Tone,Center+Tilt.RotateVector({X,Y,.057}),{H,W,.042},Rot.Rotator());
            };
            Put(Paper,Center,{11.2,8.7,.082},Tilt);
            Print(Ink,5.,0.,.36,7.93);
            for(double S : {-1.,1.})
            {
                Print(Ink,3.51,-3.06+S*.35,1.97,.30,S*22.);
                Print(Ink,3.51,-1.35,2.17,.29,S*34.);
            }
            Print(Ink,4.02,1.77,.71,4.21);
            Print(Ink,3.0,1.37,.29,3.41);
            Print(Ink,2.11,0.,.13,7.92);
            for(int I=0; I<4; ++I)
            {
                const double Width=I==0 ? 5.08 : I==3 ? 2.97 : 4.03;
                Print(Ink,1.46-I*.77,-3.89+Width*.5,I==0 ? .43 : .21,Width);
            }
            Print(Ink,.36,2.85,2.43,1.97);
            Print(Ink,-1.52,0.,.15,7.9);
            for(int I=0; I<28; ++I)
                Print(Ink,-3.21,(I-13.5)*.276,2.29,(I%5==0 || I%3==1) ? .21 : .094);
            for(int I=0; I<7; ++I) Print(Ink,-4.92,(I-3)*1.02,.23,.75);
        }

        void MakerPanel(FVector At,FRotator Pose)
        {
            // The two stamps sit on a dark, unvarnished panel. Leave the
            // courier label, warning triangle and owner's edition slip intact.
            Put(Ink,At,{4.2,11.6,.05},Pose);
            auto* Die=NewObject<UProceduralMeshComponent>(Owner);
            Die->SetupAttachment(Owner->GetRootComponent());
            Die->SetMobility(EComponentMobility::Movable);
            Die->SetRelativeLocationAndRotation(At,Pose);
            Die->SetCanEverAffectNavigation(false);
            Die->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Die->SetCastShadow(false);
            Die->SetVisibleInRayTracing(false);
            Die->SetLightingChannels(true,true,false);
            Die->ComponentTags.Add(VectraHardware::DieTag);
            Die->SetMaterial(0,Finish[Tape]);
            VectraHardware::FMetalwork Border;
            Border.Line({-1.55,-.55,.042},{1.55,-.55,.042},.065);
            Border.Line({-1.65,-5.12,.042},{1.65,-5.12,.042},.14);
            Border.Write(Die);
            Die->RegisterComponent();
        }

        void Mailer(bool Open)
        {
            // Outside 22 x 39 x 10. Matching folded kraft edges at both ends.
            Put(Kraft,{0,0,-4.73},{22,39,.52});
            for(double S : {-1.,1.})
            {
                Put(Kraft,{S*10.76,0,-.05},{.48,39,8.84});
                Put(Kraft,{0,S*19.02,-.05},{21.04,.96,8.84});
                Put(Flute,{0,S*19.02,4.385},{21.04,.96,.05});
                Put(Flute,{S*10.76,0,4.385},{.48,39,.05});
                Put(Tape,{-11.03,S*14.58,-.11},{.1,2.83,8.9});
            }
            if(Open)
            {
                // The PCB's low I/O bracket meets the liner at z = -2.20.
                // Slot clears the 30 cm fans, contacts, and output bracket.
                Put(Ink,{0,0,-3.335},{21.04,37.08,2.27});
                for(double S : {-1.,1.})
                {
                    Put(Foam,{0,S*17.04,.86},{21.02,2.98,6.12});
                    for(double End : {-1.,1.})
                        Put(Foam,{S*8.77,End*9.33,.86},{3.46,12.4,6.12});
                    // Lowered finger wells on each long edge of the card.
                    Put(Foam,{S*8.77,0,-1.55},{3.46,6.26,1.3});
                    Put(Amber,{S*8.75,0,-.84},{1.14,5.64,.13});
                }
                const FRotator Hinge(65.,0,0);
                const FVector Fold(10.78,0,4.65);
                auto Lid=[&](ETone Tone, FVector P, FVector Size) {
                    Put(Tone,Fold+Hinge.RotateVector(P),Size,Hinge);
                };
                Lid(Kraft,{11.,0,0},{22.,38.97,.5});
                Lid(Flute,{21.94,0,0},{.15,38.95,.55});
                Lid(Flute,{.36,0,.28},{.21,38.78,.11});
                Lid(Foam,{11.,0,.76},{19.8,36.4,1.04});
                for(int I=-3; I<=3; ++I)
                    for(double S : {-1.,1.})
                        Lid(Ink,{11.+I*2.4,S*10.41,1.303},{.54,13.98,.054});
                Caution(Fold+Hinge.RotateVector({11.,0,1.3}),Hinge);
                MakerPanel(Fold+Hinge.RotateVector({17.9,-7.56,1.359}),Hinge);
                // A matching packing slip faces the player while the lid is
                // open, opposite the maker stamp and clear of the ESD mark.
                Lid(Paper,{17.9,7.56,1.39},{5.64,12.36,.07});
                Lid(Tape,{20.41,7.56,1.44},{.20,11.49,.027});
                for(const bool Maker : {true,false})
                {
                    auto* Text=NewObject<UTextRenderComponent>(Owner);
                    Text->SetupAttachment(Owner->GetRootComponent());
                    Text->SetMobility(EComponentMobility::Movable);
                    Text->SetRelativeLocationAndRotation(Fold+Hinge.RotateVector({Maker ? 19.05 : 16.69,7.56,1.47}),
                        Hinge.Quaternion()*FRotator(90.,180.,0.).Quaternion());
                    Text->SetHorizontalAlignment(EHTA_Center);
                    Text->SetVerticalAlignment(EVRTA_TextCenter);
                    Text->SetCanEverAffectNavigation(false);
                    Text->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                    Text->SetCastShadow(false);
                    Text->SetTextRenderColor(Maker ? FColor(51,51,42) : FColor(22,29,29));
                    Text->SetText(FText::GetEmpty());
                    Text->ComponentTags.Add(Maker ? MakerSlip : ModelSlip);
                    Text->RegisterComponent();
                }
            }
            else
            {
                Put(Kraft,{0,0,4.65},{22.,39.,.5});
                Put(Flute,{-11.04,0,4.65},{.12,38.95,.5});
                for(double S : {-1.,1.})
                {
                    Put(Tape,{0,S*14.58,4.95},{22.14,2.83,.11});
                    Put(Tape,{11.03,S*14.58,-.06},{.1,2.83,9.9});
                    Put(Tape,{-11.09,S*14.58,4.56},{.11,2.83,.83});
                }
                Caution({1.,-8.,4.925},FRotator::ZeroRotator);
                MakerPanel({7.48,-6.4,4.924},FRotator::ZeroRotator);
                // Separate edition slip under the anti-static symbol, clear
                // of the tape and courier label on the opposite side.
                Put(Paper,{-5.72,-6.4,4.935},{5.64,12.36,.07});
                Put(Ink,{-3.32,-6.4,4.982},{.15,11.49,.022});
                Waybill({.17,4.28,4.94},0.);
            }
            Register();
        }

        // Compact home thermal printer. A strip of backing stays in the slot
        // after peeling off the address label. The paper clears the desk edge.
        void PrintHead()
        {
            // Seat the feet on the timber. Tuck the roller body inside the
            // existing 16 cm placement outline, clear of the mailer.
            Put(Ink,{0,0,-7.36},{12.7,13.1,.74});
            for(double X:{-5.35,5.35}) for(double Y:{-5.64,5.64})
                Put(Trim,{X,Y,-7.83},{1.66,1.61,.34});
            Put(Trim,{0,0,-5.14},{15.05,15.3,3.74});
            Put(Ink,{0,0,-2.92},{14.52,14.83,.73});
            Put(Shell,{.04,0,.85},{14.98,15.21,6.87});
            Put(Trim,{.22,0,4.35},{14.58,14.92,.23});
            Put(Shell,{.26,0,4.94},{14.56,14.94,1.04});
            Put(Shell,{.26,0,5.72},{13.96,14.31,.54});
            Put(Trim,{1.32,0,6.01},{5.2,10.1,.13});
            Put(Ink,{1.32,0,6.08},{4.73,9.57,.1});
            Put(Trim,{1.71,0,6.16},{2.94,8.98,.09});
            Put(Trim,{-4.46,0,6.04},{2.74,2.74,.21},{0,0,0},true);
            Put(Lamp,{-4.46,0,6.18},{1.95,1.95,.12},{0,0,0},true);
            Put(Ink,{-4.46,0,6.25},{1.59,1.59,.13},{0,0,0},true);
            Put(Shell,{-4.46,0,6.34},{.61,.61,.08},{0,0,0},true);
            for(double S : {-1.,1.})
            {
                Put(Trim,{2.73,S*7.61,.19},{3.54,.31,2.29});
                Put(Ink,{2.73,S*7.81,.19},{2.8,.15,1.48});
                for(int I=0; I<5; ++I)
                    Put(Ink,{1.65+I*.73,S*7.66,-5.31},{.25,.09,1.84});
                Put(Trim,{-7.57,S*6.72,-1.45},{.67,1.43,2.61});
            }
            Put(Trim,{-7.51,0,-1.63},{.33,12.16,2.11});
            Put(Ink,{-7.74,0,-1.77},{.34,11.38,1.03});
            // A pair of raised guides flanks the exit slot. They frame the
            // leading edge without encroaching on the 8.7 cm peel path.
            for(double S:{-1.,1.})
                Put(Trim,{-7.85,S*5.39,-2.28},{.26,1.23,.34});
            // Leave the backing just beneath the stock as it exits the slot.
            const FTransform Sheet=Vectra::PrintedLabelPose(1.f);
            Put(Paper,Sheet.TransformPosition({5.77,0.,-.096}),{.52,8.69,.1},Sheet.Rotator());
            Register();
        }
    };

    void Show(AActor* Actor, bool Visible)
    {
        if(Actor && Actor->IsHidden()==Visible) Actor->SetActorHiddenInGame(!Visible);
    }

    // Room meshes intentionally have collision disabled. Use the nearest
    // surface of each fixture and the projected reach of the whole rotated
    // item. A centre ray alone misses the far corner of the parcel on a turn.
    FTransform HandPose(AActor* Office, const FTransform& Eyes, const FTransform& Held, const FVector& Half,
                        const FTransform& DeskPose,bool DeskOnly=false)
    {
        const FVector Eye=Eyes.GetTranslation();
        const FVector Arm=Eyes.TransformVectorNoScale(Held.GetTranslation());
        const FQuat Rotation=Eyes.GetRotation()*Held.GetRotation();
        const double MaxReach=DeskOnly ? 1.15*(Arm.Size()+Half.Size())+1.25 : 75.;
        double Limit=1.15;
        struct FFixture { FVector Low,High; };
        auto Avoid=[&](const FFixture& Fixture,const FTransform& Anchor=FTransform::Identity)
        {
            const FVector To=Anchor.TransformPosition(FBox(Fixture.Low,Fixture.High).GetClosestPointTo(Anchor.InverseTransformPosition(Eye)))-Eye;
            const double Distance=To.Size();
            if(Distance>MaxReach || Distance<.001) return;
            const FVector Normal=To/Distance;
            const double Reach=FMath::Max(0.,FVector::DotProduct(Arm,Normal))+
                FVector::DotProduct(Half,Rotation.UnrotateVector(Normal).GetAbs());
            if(Reach>0.) Limit=FMath::Min(Limit,(Distance-1.25)/Reach);
        };
        // Office-local cm. Leave both openings clear. Include the window
        // catches, curtain folds, the computer, printer and the raised lid.
        static const FFixture Fixtures[]={
            {{-450,-220,0},{-424,710,285}},
            {{-430,-225,0},{60,-198,285}},
            {{-430,685,0},{56,710,285}},
            {{-430,211,0},{-350,229,285}},
            {{-125,211,0},{60,229,285}},
            {{-116,158,0},{22,214,222}}, // Kitchen sink, counter and upper cabinets
            {{56,-220,0},{74,564,285}},
            {{56,682,0},{74,710,285}},
            {{33,155,0},{43,199,235}},
            {{33,-199,0},{43,-155,235}},
            {{70,736,0},{322,745,185}}
        };
        if(!DeskOnly) for(const auto& Fixture : Fixtures) Avoid(Fixture);
        static const FFixture AtDesk[]={
            {{-40,-90,0},{40,90,90}},
            {{-2,33,75},{30,73,106}},
            {{16,-46,75},{34,18,131}}
        };
        // The tabletop volume includes the printer. Project against each
        // oriented fixture so a long side cannot sweep through a held parcel.
        for(const auto& Fixture : AtDesk) Avoid(Fixture,DeskPose);
        // Ease in over the last 15% of free reach without overshooting the
        // safe plane. Shorten the first-person projection with the reach so
        // the near edge stays visible, with a small inward tuck at the elbow.
        const auto Fit=[&](){
            if(Limit>=1.15) return Held;
            const double Scale=Limit<.85 ? FMath::Max(.41,Limit) : 1.-FMath::Square(1.15-Limit)/.60;
            const FVector Tuck=Held.GetTranslation()*(1.-.04*(1.-Scale))-FVector(0,0,1.5*(1.-Scale));
            return FTransform(Held.GetRotation(),Tuck*Scale,FVector(Scale));
        };
        // Equipment cartons also pass the raised monitor on their way to
        // the bench. Follow the PC's own offset, including a rotated preview.
        const auto Gear=Vectra::GetWorkshopBayFixtures(Office);
        if(Gear.bBench && Gear.bComputer)
            Avoid({{6,368,80},{35,414,123}},Gear.ComputerTransform);
        if(DeskOnly)
        {
            Avoid({{5,-88,75},{39,-54,113}},DeskPose); // Desk fan
            return Fit();
        }
        if(Gear.bBench)
        {
            Avoid({{-40,365,0},{40,555,90}},Gear.Transform);
            Avoid({{0,511,80},{34,552,138}},Gear.Transform);
        }
        if(Eye.Y<278.)
        {
            constexpr auto Stand=WorkshopMovement::TVConsole;
            if(const auto* Console=Office->FindComponentByTag<USceneComponent>(TEXT("HomeConsole")))
                Avoid({{Stand.MinX,Stand.MinY,0.},{Stand.MaxX,Stand.MaxY,78.}},Console->GetRelativeTransform());
            if(const auto* Panel=Office->FindComponentByTag<USceneComponent>(TEXT("HomeTVPanel")))
                Avoid({{-49.1,-7.,-28.25},{49.1,.5,28.25}},Panel->GetRelativeTransform());
            constexpr auto Body=WorkshopMovement::ChairBody;
            if(const auto* Chair=Office->FindComponentByTag<USceneComponent>(TEXT("HomeDeskChair")))
                Avoid({{Body.MinX,Body.MinY,0},{Body.MaxX,Body.MaxY,110}},Chair->GetRelativeTransform());
            if(const auto* Seat=Office->FindComponentByTag<USceneComponent>(TEXT("HomeSofa")))
                Avoid({{-428.,-77.,0.},{-354.,77.,85.}},Seat->GetRelativeTransform());
        }
        if(FMath::Abs(Eye.X-65.)<80. && Eye.Y>365.)
        {
            static const FName Slider(TEXT("ApartmentPatioLeaf"));
            if(const auto* Leaf=Office->FindComponentByTag<USceneComponent>(Slider))
            {
                const double Y=Leaf->GetRelativeLocation().Y;
                Avoid({{61,564+Y,2},{69,682+Y,218}});
            }
        }

        return Fit();
    }

    void Place(AActor* Office, AActor* Item, UCameraComponent* Hand, const FTransform& Rest,
               const FTransform& Held, const FVector& Half,const FTransform& DeskPose)
    {
        if(!Item || !Item->GetRootComponent()) return;
        auto* Root=Item->GetRootComponent();
        const bool Handoff=Root->GetAttachParent()!=Hand;
        if(Handoff)
        {
            if(Hand) Item->AttachToComponent(Hand,FAttachmentTransformRules::SnapToTargetNotIncludingScale);
            else Item->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
        }
        bool Outside=false;
        if(Hand)
        {
            const FTransform Eyes=Hand->GetComponentTransform().GetRelativeTransform(Office->GetActorTransform());
            const FTransform Pose=HandPose(Office,Eyes,Held,Half,DeskPose);
            if(!Root->GetRelativeTransform().Equals(Pose)) Item->SetActorRelativeTransform(Pose);
            Outside=Eyes.GetTranslation().X>65.;
        }
        else if(!Item->GetActorTransform().Equals(Rest)) Item->SetActorTransform(Rest);
        // Rebatch lighting only at a handoff or crossing the sliding door.
        const auto* Sample=Hand ? Item->FindComponentByClass<UInstancedStaticMeshComponent>() : nullptr;
        if(Handoff || (Sample && Sample->LightingChannels.bChannel2!=Outside))
        {
            // Include the procedural cooler, rotor hubs and lettering when
            // crossing the threshold. Keep their authored shadow settings.
            TInlineComponentArray<UPrimitiveComponent*> Meshes(Item);
            for(auto* Mesh : Meshes)
            {
                if(Mesh->IsA<UInstancedStaticMeshComponent>()) Mesh->SetCastShadow(Hand==nullptr);
                Mesh->SetLightingChannels(!Outside,!Outside,Outside);
            }
        }
    }
}

void Vectra::MatchOpenMailer(const FShippingProps& Props,const FString& Maker,const FString& Model,int32 MemoryGB)
{
    AActor* Box=Props.Carton.Get();
    if(!Box) return;
    const auto Write=[Box](FName Tag,const FString& Value,float Height)
    {
        if(auto* Text=Box->FindComponentByTag<UTextRenderComponent>(Tag))
        {
            Text->SetText(FText::FromString(Value));
            Text->SetWorldSize(Height);
            const double Width=Text->GetTextLocalSize().Y;
            if(Width>11.45) Text->SetWorldSize(float(Height*11.45/Width));
        }
    };
    Write(VectraShipping::MakerSlip,Maker,1.53f);
    Write(VectraShipping::ModelSlip,Model+FString::Printf(TEXT("  /  %d GB"),MemoryGB),1.93f);
}

Vectra::FShippingProps Vectra::BuildShipping(AActor* Office, UStaticMesh* Cube, UStaticMesh* Cylinder, UMaterialInterface* Paint)
{
    using namespace VectraShipping;
    FShippingProps Props;
    if(!Office || !Office->GetWorld() || !Office->GetRootComponent() || !Cube || !Cylinder || !Paint)
        return Props;
    Props.Office=Office;
    FBuilder Builder(Office,Cube,Cylinder,Paint);
    Props.Carton=Builder.Spawn(FTransform(Desk));
    if(Props.Carton.IsValid()) Builder.Mailer(true);
    Props.Printer=Builder.Spawn(FTransform(Printer));
    if(Props.Printer.IsValid()) Builder.PrintHead();
    Props.Label=Builder.Spawn(FTransform(Printer),true);
    if(Props.Label.IsValid())
    {
        Builder.Waybill(FVector::ZeroVector,0.);
        Builder.Register();
    }
    Props.Parcel=Builder.Spawn(Door,true);
    if(Props.Parcel.IsValid()) Builder.Mailer(false);
    return Props;
}

FTransform Vectra::HeldEquipmentPose(AActor* Office,UCameraComponent* Camera,const FTransform& DeskPose,bool Large)
{
    const FVector Size=Large ? FVector(.72,.94,.6) : FVector(.62,.81,.55);
    const auto& Lens=Camera->GetComponentTransform();
    const auto Eyes=Lens.GetRelativeTransform(Office->GetActorTransform());
    // Shipment() includes seam tape and a raised address label beyond the
    // cardboard. Project each scaled half extent before shortening the grip.
    const auto Grip=VectraShipping::HandPose(Office,Eyes,FTransform(FVector(53.,0.,-24.)),
        Size*FVector(23.,16.4,16.4),DeskPose,true);
    return FTransform(Lens.GetRotation(),Lens.TransformPosition(Grip.GetTranslation()),Size*Grip.GetScale3D());
}

FTransform Vectra::PrintedLabelPose(float PrintProgress)
{
    // The rollers advance the barcode first. After the brief mechanical
    // catch the last feed exposes the address and leaves the peel edge free.
    const double T=FMath::Clamp(double(PrintProgress),0.,1.);
    const double Feed=.72*FMath::SmoothStep(.06,.63,T)+.28*FMath::SmoothStep(.68,.95,T);
    const FRotator Tilt(23.,0.,0.);
    const FVector Ready(-13.31,0.,-4.17);
    return FTransform(Tilt,Ready+Tilt.RotateVector({11.5*(1.-Feed),0.,0.}));
}

void Vectra::UpdateShipping(const FShippingProps& Props, EDispatch Dispatch, AActor* ReferenceRig,
                            UCameraComponent* Camera, bool bWalking, float PrintProgress,const FTransform& DeskPose,
                            FVector PrinterSpot,bool HasMailer,bool InTransit)
{
    using namespace VectraShipping;
    AActor* Office=Props.Office.Get();
    if(!Office) return;
    const bool CardInHand=Dispatch==EDispatch::Carrying;
    const bool PaperInHand=Dispatch==EDispatch::LabelInHand;
    const bool CardInBox=Dispatch==EDispatch::Packed || Dispatch==EDispatch::Printed || PaperInHand;
    const bool Sealed=Dispatch==EDispatch::Sealed;
    const bool BoxInHand=Dispatch==EDispatch::Labelled;
    const bool AtDoor=Dispatch==EDispatch::Staged || Dispatch==EDispatch::Scheduled;
    const FTransform Room=Office->GetActorTransform();
    const FTransform DeskWorld=DeskPose*Room;
    const FTransform Drop=FTransform(Desk)*DeskWorld;
    // Keep even a blocked preview attached to the tabletop. The live label
    // and its printed backing use the same local feed pose as the housing.
    const FTransform Device=FTransform(PrinterSpot)*DeskWorld;
    if(auto* Item=Props.Printer.Get(); Item && !Item->GetActorTransform().Equals(Device)) Item->SetActorTransform(Device);
    if(auto* Item=Props.Carton.Get(); Item && !Item->GetActorTransform().Equals(Drop)) Item->SetActorTransform(Drop);
    Place(Office,ReferenceRig,CardInHand ? Camera : nullptr,Drop,
          FTransform(FRotator(17.,-4.,-3.),FVector(36.,1.,-13.7)),{6.75,15.1,3.},DeskPose);
    Place(Office,Props.Label.Get(),PaperInHand ? Camera : nullptr,
          PrintedLabelPose(Dispatch==EDispatch::Printed ? PrintProgress : 1.f)*Device,
          FTransform(FRotator(47.,-8.,-5.),FVector(29.,7.,-8.)),{5.65,4.4,.1},DeskPose);
    if(!InTransit)
        Place(Office,Props.Parcel.Get(),BoxInHand ? Camera : nullptr,Sealed ? Drop : Door*Room,
              FTransform(FRotator(8.,-2.,-2.),FVector(38.5,1.,-16.9)),{11.2,19.55,5.1},DeskPose);
    Show(Props.Carton.Get(),(HasMailer && Dispatch==EDispatch::Bench) || CardInHand || CardInBox);
    Show(Props.Label.Get(),Dispatch==EDispatch::Printed || (PaperInHand && bWalking && Camera));
    Show(ReferenceRig,CardInBox || (CardInHand && bWalking && Camera));
    if(!InTransit) Show(Props.Parcel.Get(),Sealed || AtDoor || (BoxInHand && bWalking && Camera));
}
