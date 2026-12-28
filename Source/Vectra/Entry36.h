#pragma once

#include "ApartmentKeys.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"

namespace Vectra
{
    // The landing exists only while checking in. Its floor and doorway line
    // up with the permanent room, so the walk reveals the real moved boxes.
    struct FEntry36
    {
        TWeakObjectPtr<AActor> Landing;
        TArray<TWeakObjectPtr<USceneComponent>> ClosedLeaf;
        USceneComponent* Door=nullptr;
        USceneComponent* Lever=nullptr;
        FApartmentKeys Keyring;
        double Elapsed=-1.;
        bool Retry=false;
        static constexpr double Duration=4.35;

        bool Active() const { return Landing.IsValid(); }
        void Reset()
        {
            for(auto& Part:ClosedLeaf)
                if(Part.IsValid()) Part->SetVisibility(true);
            ClosedLeaf.Reset();
            if(Active()) Landing->Destroy();
            Landing.Reset();
            Door=Lever=nullptr;
            Keyring={};
            Elapsed=-1.;
            Retry=false;
        }

        void Begin(AActor* Office,UStaticMesh* Cube,UStaticMesh* Cylinder,UMaterialInterface* Paint)
        {
            Reset();
            if(!Office || !Cube || !Cylinder || !Paint) return;
            auto* Hall=Office->GetWorld()->SpawnActor<AActor>();
            if(!Hall) return;
            Landing=Hall;
            auto* Base=NewObject<USceneComponent>(Hall);
            Base->SetMobility(EComponentMobility::Movable);
            Hall->SetRootComponent(Base);
            Base->RegisterComponent();
            Hall->SetActorTransform(Office->GetActorTransform());
            const KitchenGeometry::FBuilder Make{Hall,Paint,nullptr};
            for(auto* Part:Office->GetComponentsByTag(USceneComponent::StaticClass(),TEXT("Entry36Closed")))
            {
                auto* Mesh=CastChecked<USceneComponent>(Part);
                if(Mesh->GetVisibleFlag()) ClosedLeaf.Add(Mesh);
                Mesh->SetVisibility(false);
            }

            auto* Chalk=Make.Finish({.60f,.54f,.43f},.87f);
            auto* Sage=Make.Finish({.089f,.160f,.146f},.55f);
            auto* Pine=Make.Finish({.033f,.067f,.064f},.53f);
            auto* Oak=Make.Finish({.205f,.094f,.048f},.57f);
            auto* Honey=Make.Finish({.326f,.164f,.083f},.52f);
            auto* Black=Make.Finish({.021f,.024f,.028f},.55f);
            auto* Brass=Make.Finish({.72f,.427f,.159f},.34f,.86f);
            auto* Shade=Make.Finish({.89f,.68f,.39f},.72f,0.f,1.34f);
            auto* Sisal=Make.Finish({.34f,.205f,.111f},.94f);
            auto* Runner=Make.Finish({.11f,.072f,.06f},.92f);
            for(auto* Timber:{Oak,Honey})
            {
                Timber->SetScalarParameterValue(TEXT("Grain"),.89f);
                Timber->SetScalarParameterValue(TEXT("Detail"),.59f);
            }
            for(auto* Fabric:{Runner,Sisal})
            {
                Fabric->SetScalarParameterValue(TEXT("Fabric"),1.f);
                Fabric->SetScalarParameterValue(TEXT("Detail"),.96f);
            }
            Chalk->SetScalarParameterValue(TEXT("Detail"),.75f);
            const auto Block=[&](USceneComponent* Parent,UMaterialInterface* Material,FVector P,FVector Size)
            {
                Make.Part(Parent,Cube,Material,P,Size);
            };
            const auto Disc=[&](USceneComponent* Parent,UMaterialInterface* Material,FVector P,double Diameter,double Depth)
            {
                Make.Part(Parent,Cylinder,Material,P,{Diameter,Diameter,Depth},{0.,0.,90.});
            };
            const auto Type=[&](USceneComponent* Parent,FVector P,const TCHAR* Copy,float Height,FColor Tint)
            {
                auto* T=NewObject<UTextRenderComponent>(Hall);
                T->SetupAttachment(Parent);
                T->SetMobility(EComponentMobility::Movable);
                T->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                T->SetCanEverAffectNavigation(false);
                T->SetCastShadow(false);
                T->SetRelativeLocationAndRotation(P,FRotator(0.,-90.,0.));
                T->SetHorizontalAlignment(EHTA_Center);
                T->SetVerticalAlignment(EVRTA_TextCenter);
                T->SetTextRenderColor(Tint);
                T->SetText(FText::FromString(Copy));
                T->SetWorldSize(Height);
                T->RegisterComponent();
            };

            // The letter boxes face down the landing. The edge of the woven
            // mat stops short of the sweep of the outward-opening door.
            Block(Base,Runner,{-190.,-366.,-2.},{520.,280.,4.});
            Block(Base,Chalk,{-190.,-367.,271.},{520.,278.,8.});
            Block(Base,Chalk,{-190.,-507.,133.},{520.,8.,270.});
            for(double X:{-445.,65.}) Block(Base,Sage,{X,-367.,133.},{10.,278.,270.});
            for(double X:{-365.,-75.})
            {
                Block(Base,Chalk,{X,-231.,134.},{154.,2.,268.});
                Block(Base,Sage,{X,-233.,48.},{154.,3.,96.});
                for(int I=-3;I<=3;++I) Block(Base,Pine,{X+I*21.,-235.,48.},{1.8,1.,91.});
                Block(Base,Pine,{X,-236.,5.},{154.,5.,10.});
                Block(Base,Pine,{X,-236.,96.},{154.,6.,6.});
                Block(Base,Honey,{X,-236.5,100.},{154.,7.,2.});
                Block(Base,Pine,{X,-235.,261.},{154.,6.,12.});
            }
            Block(Base,Chalk,{-220.,-231.,244.},{136.,2.,48.});
            for(double X:{-289.,-151.})
            {
                Block(Base,Pine,{X,-233.,110.},{10.,7.,220.});
                Block(Base,Sage,{X,-237.,110.},{6.,1.4,220.});
                Block(Base,Honey,{X,-237.8,110.},{1.,.6,220.});
            }
            Block(Base,Pine,{-220.,-233.,225.},{150.,7.,10.});
            Block(Base,Honey,{-220.,-237.,225.},{146.,1.2,1.});
            Block(Base,Brass,{-220.,-221.,.3},{128.,23.,.6});
            Block(Base,Black,{-220.,-275.,.3},{108.,69.,.6});
            Block(Base,Sisal,{-220.,-275.,.73},{105.,66.,.47});
            for(double Side:{-1.,1.})
            {
                Block(Base,Runner,{-220.,-275.+Side*29.,1.},{98.,1.2,.11});
                Block(Base,Runner,{-220.+Side*48.5,-275.,1.},{1.2,58.,.11});
            }
            Block(Base,Oak,{-357.,-236.,146.},{70.,9.,65.});
            for(int I=0;I<3;++I)
            {
                const double Z=127.+I*19.;
                Block(Base,Pine,{-357.,-241.,Z},{65.,2.,18.});
                Block(Base,Black,{-355.,-242.2,Z+2.},{34.,.6,4.});
                Block(Base,Brass,{-355.,-243.,Z+3.},{35.,1.1,2.8});
                Block(Base,Brass,{-333.,-242.4,Z-3.},{11.,.9,5.});
                Type(Base,{-333.,-243.,Z-3.},I==0 ? TEXT("3C") : I==1 ? TEXT("3B") : TEXT("3A"),3.9f,FColor(24,20,16));
                Disc(Base,Brass,{-383.,-242.7,Z-2.},3.,1.6);
                Block(Base,Black,{-383.,-243.6,Z-2.},{.2,.2,1.37});
            }
            // Warm brass wall lights with a frosted inset and a single
            // local wash. No additional shadow maps or lights at runtime
            // once the landing is released.
            for(double X:{-308.,-132.})
            {
                Block(Base,Pine,{X,-235.,162.},{12.,6.,29.});
                Block(Base,Shade,{X,-241.,162.},{9.,8.,23.});
                for(double Z:{150.,174.}) Block(Base,Brass,{X,-241.,Z},{11.,10.,2.});
                Block(Base,Brass,{X,-245.4,162.},{.72,.8,23.});
            }
            auto* Lamp=NewObject<UPointLightComponent>(Hall);
            Lamp->SetupAttachment(Base);
            Lamp->SetMobility(EComponentMobility::Movable);
            Lamp->SetRelativeLocation({-203.,-359.,193.});
            Lamp->SetCastShadows(false);
            Lamp->bUseInverseSquaredFalloff=false;
            Lamp->SetLightColor({1.f,.83f,.63f});
            Lamp->SetLightFalloffExponent(2.f);
            Lamp->SetSourceRadius(29.f);
            Lamp->SetAttenuationRadius(324.f);
            Lamp->SetIntensity(2.25f);
            Lamp->RegisterComponent();

            // Leaf-local X runs from hinge to latch. Hinge knuckles clear
            // both the trim and the player while the handle is turning.
            Door=Make.Group({-283.,-238.,0.});
            Block(Door,Oak,{63.,2.5,110.5},{126.,5.,217.});
            for(double Z:{56.,162.})
            {
                Block(Door,Honey,{63.,-.6,Z},{97.,1.2,84.});
                Block(Door,Oak,{63.,-1.35,Z},{91.,.86,78.});
                for(double Side:{-1.,1.})
                {
                    Block(Door,Honey,{63.+Side*46.,-1.85,Z},{1.2,.76,79.});
                    Block(Door,Honey,{63.,-1.85,Z+Side*39.5},{93.,.76,1.2});
                }
            }
            for(double Z:{23.,110.,197.})
                Make.Part(Door,Cylinder,Brass,{0.,-.64,Z},{2.4,2.4,10.});
            Block(Door,Brass,{63.,-2.46,177.},{32.,1.45,20.});
            Block(Door,Pine,{63.,-3.28,177.},{30.8,.48,18.8});
            Type(Door,{63.,-3.68,177.},TEXT("3B"),16.f,FColor(255,231,179));
            for(double X:{49.,77.}) Disc(Door,Brass,{X,-3.72,177.},.78,.35);
            Disc(Door,Brass,{63.,-2.3,154.},3.4,1.45);
            Disc(Door,Black,{63.,-3.1,154.},1.9,.29);
            for(double Z:{95.,117.})
            {
                Disc(Door,Black,{119.,-.71,Z},8.,1.45);
                Disc(Door,Brass,{119.,-1.49,Z},7.65,1.15);
                Disc(Door,Oak,{119.,-2.13,Z},4.53,.34);
                Disc(Door,Brass,{119.,-2.43,Z},3.89,.44);
            }
            Block(Door,Black,{119.,-2.71,117.},{.42,.18,2.35});
            Lever=NewObject<USceneComponent>(Hall);
            Lever->SetupAttachment(Door);
            Lever->SetMobility(EComponentMobility::Movable);
            Lever->SetRelativeLocation({119.,-2.55,95.});
            Lever->RegisterComponent();
            Disc(Lever,Brass,{0.,-2.,0.},2.92,5.);
            Block(Lever,Brass,{-5.25,-5.,0.},{13.,2.15,2.35});
            Block(Lever,Oak,{-5.8,-5.28,0.},{10.,2.2,1.78});
            Keyring.Build(Hall,Paint);
            Keyring.Root->SetVisibility(true,true);
        }

        // A narrow path through the actual opening. Step to the handle,
        // give the leaf room to swing out, then pass the cartons on the left.
        void Pose(FVector& Eye,FRotator& Look,float& Fov)
        {
            const double T=FMath::Max(Elapsed,0.);
            const double NearLock=FMath::SmoothStep(0.,.82,T);
            const double Back=FMath::SmoothStep(1.29,2.04,T);
            const double Through=FMath::SmoothStep(1.99,Duration,T);
            Eye=FMath::Lerp(FVector(-208.,-447.,162.),FVector(-177.,-283.,141.),NearLock);
            Eye=FMath::Lerp(Eye,FVector(-177.,-359.,158.),Back);
            Eye=FMath::Lerp(Eye,FVector(-295.,-32.,165.),Through);
            Eye.X-=18.*FMath::Sin(Through*UE_DOUBLE_PI);
            Eye.Z+=.72*FMath::Sin(Through*12.*UE_DOUBLE_PI)*FMath::Sin(Through*UE_DOUBLE_PI);
            const FVector Target=FMath::Lerp(FVector(-217.,-233.,117.),FVector(-164.,-241.,117.),NearLock);
            Look=(Target-Eye).Rotation();
            Look=FMath::Lerp(Look,FRotator(-10.,105.,0.),Back);
            // Follow the hand down from the lock, then return to the hallway sightline.
            Look.Pitch-=11.*FMath::SmoothStep(1.12,1.52,T)*(1.-FMath::SmoothStep(1.74,2.37,T));
            Look=FMath::Lerp(Look,FRotator(-23.,22.,0.),FMath::SmoothStep(2.79,Duration,T));
            Fov=float(87.-23.*NearLock*(1.-Back));
            if(!Active()) return;
            Door->SetRelativeRotation(FRotator(0.,-89.*FMath::SmoothStep(1.64,2.53,T),0.));
            Lever->SetRelativeRotation(FRotator(19.*(FMath::SmoothStep(1.49,1.68,T)-
                FMath::SmoothStep(1.79,2.06,T)),0.,0.));
            const double Turn=FMath::SmoothStep(.84,1.05,T)-FMath::SmoothStep(1.09,1.29,T);
            const double Extract=FMath::SmoothStep(1.29,1.45,T);
            const double Lower=FMath::SmoothStep(1.40,1.75,T);
            // Local brass blade points at 226 degrees. Keep the shaft on
            // the tumbler axis while the bow and 3B tag rotate together.
            const FQuat Twist=FQuat(FVector(0.,1.,0.),(83.-69.*Turn)*UE_DOUBLE_PI/180.)*
                FRotator(0.,-136.,0.).Quaternion();
            const FVector Insert=FVector(1.94,0.,.10)+FRotator(0.,226.,0.).RotateVector({5.15,0.,0.});
            const FVector Tumbler(-164.-13.*Lower,-240.78-12.*Extract-43.*Lower,117.-62.*Lower);
            if(T>=1.75)
            {
                if(Keyring.Root->GetVisibleFlag()) Keyring.Root->SetVisibility(false,true);
            }
            else
            {
                if(!Keyring.Root->GetVisibleFlag()) Keyring.Root->SetVisibility(true,true);
                Keyring.Root->SetRelativeLocationAndRotation(Tumbler-Twist.RotateVector(Insert),Twist);
            }
        }
    };
}
