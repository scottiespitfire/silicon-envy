#include "WorkshopDelivery.h"

#include "CoreMinimal.h"
#include "GPUHardware.h"
#include "PartsCatalog.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace
{
    // Local X increases away from the holder. The three full-length pieces
    // have separate wells. The fin stack stands on its edge in the rear slot.
    static_assert(Vectra::FDeliveryPieces::Count == Vectra::PieceCount);
    static_assert(Vectra::FDeliveryPieces::Packages == Vectra::PartCount);
    constexpr int32 FirstChip = 2;
    constexpr int32 LastChip = FirstChip + Vectra::Parts[2].Required - 1;
    static_assert(LastChip==9);
    FVector Pocket(int32 Index)
    {
        if(Index==0) return {-7.15,5.25,.84};
        if(Index==1) return {-7.4,-15.35,.98};
        if(Index==10) return {12.45,5.25,-3.24};
        if(Index==11) return {4.75,5.25,.50};
        return {-.40+((Index-2)%4)*3.61,-17.72+((Index-2)/4)*4.62,.83};
    }

    FVector ChipTrayCenter()
    {
        return (Pocket(FirstChip)+Pocket(LastChip))*.5;
    }

    FName BenchTag(int32 Index)
    {
        return FName(TEXT("TrayComponent"),Index+1);
    }

    // Each visibility state gets independent geometry. Finishes are shared.
    struct FDeliveryBuilder
    {
        enum ETone { Card, Tape, Paper, Steel, Ink, Alloy, Green, Gold, Lime, Copper, Foil, Blue, Oak, Fin, Impeller, Count };
        UMaterialInstanceDynamic* Finish[Count]{};
        UInstancedStaticMeshComponent* Parts[2][Count]{};
        VectraHardware::FMetalwork FanPair;
        UProceduralMeshComponent* PendingFans = nullptr;
        UStaticMesh* Box;
        UStaticMesh* Round;
        AActor* Owner;
        bool Shadows = true;
        FVector Offset = FVector::ZeroVector;

        FDeliveryBuilder(AActor* Office, UStaticMesh* Cube, UStaticMesh* Cylinder, UMaterialInterface* Paint)
            : Box(Cube), Round(Cylinder), Owner(Office)
        {
            const FLinearColor Tints[Count] = {
                {.46f,.251f,.107f}, {.77f,.521f,.246f}, {.81f,.79f,.7f},
                {.084f,.114f,.135f}, {.012f,.017f,.022f}, {.38f,.424f,.46f},
                {.022f,.127f,.089f}, {.73f,.353f,.091f}, {.56f,.91f,.017f},
                {.63f,.219f,.065f}, {.165f,.244f,.284f}, {.059f,.31f,.44f}, {.245f,.125f,.06f},
                {.119f,.133f,.148f}, {.046f,.055f,.067f}
            };
            for(int I=0; I<Count; ++I)
            {
                Finish[I] = UMaterialInstanceDynamic::Create(Paint,Office);
                Finish[I]->SetVectorParameterValue(TEXT("Color"),Tints[I]);
                const bool Metal=I==Alloy || I==Gold || I==Copper || I==Foil;
                Finish[I]->SetScalarParameterValue(TEXT("Roughness"),Metal ? .34f : I==Card ? .79f : I==Tape ? .29f : .55f);
                Finish[I]->SetScalarParameterValue(TEXT("Metallic"),Metal ? .52f : .02f);
                Finish[I]->SetScalarParameterValue(TEXT("Detail"),I==Card ? .8f : .18f);
                Finish[I]->SetScalarParameterValue(TEXT("Grain"),I==Oak ? .69f : 0.f);
            }
            Finish[Fin]->SetScalarParameterValue(TEXT("Roughness"),.59f);
            Finish[Fin]->SetScalarParameterValue(TEXT("Metallic"),.56f);
            Finish[Fin]->SetScalarParameterValue(TEXT("Detail"),.085f);
            Finish[Impeller]->SetScalarParameterValue(TEXT("Roughness"),.30f);
            Finish[Impeller]->SetScalarParameterValue(TEXT("Metallic"),.19f);
            Finish[Impeller]->SetScalarParameterValue(TEXT("Detail"),.14f);
        }

        void Put(ETone Tone, FVector P, FVector Size, FRotator Rot = FRotator::ZeroRotator, bool Cylinder = false)
        {
            auto*& M = Parts[Cylinder ? 1 : 0][Tone];
            if(!M)
            {
                M = NewObject<UInstancedStaticMeshComponent>(Owner);
                M->SetupAttachment(Owner->GetRootComponent());
                M->SetMobility(EComponentMobility::Movable);
                M->SetStaticMesh(Cylinder ? Round : Box);
                M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                M->SetCanEverAffectNavigation(false);
                M->SetLightingChannels(true,true,false);
                M->SetCastShadow(Shadows && Tone!=Fin);
                M->SetMaterial(0,Finish[Tone]);
            }
            M->AddInstance(FTransform(Rot,P+Offset,Size/100.),false);
        }

        void Register(int32 Slot = -1)
        {
            // Give both rotors exactly the same slot as their frame and hubs.
            // The loose moving package and full trays use actor visibility.
            if(PendingFans)
            {
                if(Slot>=0) PendingFans->ComponentTags.Add(BenchTag(Slot));
                PendingFans->RegisterComponent();
                PendingFans=nullptr;
            }
            for(auto& Row : Parts)
            {
                for(auto*& M : Row)
                {
                    if(M)
                    {
                        if(Slot>=0) M->ComponentTags.Add(BenchTag(Slot));
                        M->RegisterComponent();
                    }
                    M = nullptr;
                }
            }
        }

        void Shelf()
        {
            // Open angle-iron shelves, 98 by 41 cm, facing into the office.
            const FVector Base(-350,-194,0);
            for(double Side : {-1.,1.})
            {
                for(double End : {-1.,1.})
                {
                    const FVector Corner = Base+FVector(47*Side,18.5*End,0);
                    Put(Ink,Corner+FVector(0,0,1.6),{4,4,3});
                    Put(Steel,Corner+FVector(0,0,43.5),{3,3,83});
                    for(double Z : {12.,46.,82.})
                        Put(Alloy,Corner+FVector(0,1.5,Z),{1.2,1.2,.45},{0,0,90},true);
                    if(End > 0)
                        for(double Z : {22.,28.,34.,40.,56.,62.,68.,74.})
                            Put(Ink,Corner+FVector(0,1.54,Z),{.64,.14,2.2});
                }
                Put(Steel,Base+FVector(46*Side,0,45),{2.2,35,4});
            }
            for(double Top : {16.,50.,87.})
            {
                Put(Oak,Base+FVector(0,0,Top-1.2),{98,40,2.4});
                Put(Steel,Base+FVector(0,18,Top-4),{91,2.2,3.2});
                Put(Tape,Base+FVector(0,20.04,Top-.65),{97.8,.12,.31});
            }
            // Shipping supplies on the lower levels. Keep the top for the kit.
            for(int I=0; I<5; ++I)
                Put(I%2 ? Tape : Card,Base+FVector(-14,0,17.+I*2),{50,31,2},{0,I*1.4-3,0});
            for(double X : {19.,32.})
            {
                Put(Tape,Base+FVector(X,-3,20),{11,11,8},FRotator::ZeroRotator,true);
                Put(Paper,Base+FVector(X,-3,24),{7,7,.36},FRotator::ZeroRotator,true);
                Put(Ink,Base+FVector(X,-3,24.2),{5.8,5.8,.22},FRotator::ZeroRotator,true);
            }
            for(int I=0; I<3; ++I)
            {
                const double X = 17.+I*9;
                Put(I==1 ? Steel : Ink,Base+FVector(X,0,65),{8.5,29,30});
                Put(Paper,Base+FVector(X,14.6,68),{6,.42,12});
                Put(I==1 ? Lime : Tape,Base+FVector(X,14.87,72),{5,.18,1.4});
                for(int Row=0; Row<3; ++Row)
                    Put(Ink,Base+FVector(X,14.88,69.-1.5*Row),{4.6-.6*Row,.2,.43});
                Put(Alloy,Base+FVector(X,14.6,55),{2.6,2.6,.6},{0,0,90},true);
            }
            // Painted corners outline the tote's landing spot on the shelf.
            for(double X : {-1.,1.})
                for(double Y : {-1.,1.})
                {
                    Put(Lime,Base+FVector(X*19,Y*16.3,87.06),{8,1,.13});
                    Put(Lime,Base+FVector(X*22.5,Y*13.8,87.06),{1,6,.13});
                }
            Put(Paper,Base+FVector(0,20.1,85.3),{28,.33,3});
            Put(Lime,Base+FVector(0,20.4,85.3),{23,.31,1.6});
            Register();
        }

        // Keep the same carton, cut tape and front shipping label through pickup.
        void CartonBody()
        {
            Put(Card,{0,0,-15.82},{45.6,31.6,.52});
            for(double S : {-1.,1.})
            {
                Put(Card,{S*22.54,0,-.18},{.52,30.56,30.76});
                Put(Card,{0,S*15.54,-.18},{45.6,.52,30.76});
                Put(Tape,{S*22.83,0,11.8},{.32,5,8.4});
                Put(Tape,{S*18,15.85,10.1},{3,.24,10.2});
                Put(Tape,{S*18,-15.85,10.1},{3,.24,10.2});
            }
            Put(Paper,{3,15.85,2},{19,.3,13});
            Put(Ink,{6,16.08,6},{9,.22,1.4});
            Put(Lime,{-3,16.08,6},{5,.22,1.6});
            for(int I=0; I<20; ++I)
            {
                const double X = -4.+I*.72;
                const double W = I%3==0 ? .51 : .22;
                Put(Ink,{X,16.07,.1},{W,.22,5.3});
            }
            for(double X : {-14.,-9.})
            {
                Put(Ink,{X,15.88,2},{.73,.31,6.5});
                for(double S : {-1.,1.})
                    Put(Ink,{X+S*.9,15.9,4.2},{.8,.33,2.95},{-S*39,0,0});
            }
        }

        void Shipment()
        {
            CartonBody();
            for(double S : {-1.,1.})
            {
                Put(Card,{0,S*7.98,15.55},{45.6,15.62,.7});
                Put(Tape,{S*18,0,15.96},{3,31.7,.16});
            }
            Put(Tape,{0,0,16.07},{45.8,5,.14});
            Put(Paper,{3,9,16.04},{18,10,.22});
            Put(Ink,{-1,11,16.22},{6,1.1,.18});
            Put(Lime,{8,11,16.22},{5,1.5,.18});
            for(int I=0; I<20; ++I)
                Put(Ink,{-4.+I*.72,7.7,16.21},{I%3==0 ? .51 : .22,3.55,.18});
            Register();
        }

        void OpenShipment()
        {
            CartonBody();
            // The bottom seam is visible through the empty carton after lifting.
            Put(Tape,{0,0,-15.49},{44.4,4.8,.16});
            Put(Card,{0,0,-15.37},{44.4,.19,.12});
            for(double S : {-1.,1.})
            {
                // Short flaps spread to either side, with their creases exposed.
                const FVector Side(S*22.54,0,15.2);
                const FRotator Pitch(S < 0 ? -12. : 6.,0,0);
                Put(Card,Side+Pitch.RotateVector({S*7.75,0,0}),{15.5,30.35,.52},Pitch);
                Put(Tape,Side+Pitch.RotateVector({S*.62,0,.28}),{.34,30.3,.09},Pitch);
                Put(Tape,Side+Pitch.RotateVector({S*15.45,0,0}),{.18,30.3,.54},Pitch);

                // Rear flap stands almost upright against the door. The front
                // folds down so the tray is visible from the approach.
                const FVector Hinge(0,S*15.54,15.2);
                const FRotator Roll(0,0,S < 0 ? 87. : 65.);
                auto Flap = [&](ETone Tone, FVector Offset, FVector Size)
                {
                    Put(Tone,Hinge+Roll.RotateVector(Offset),Size,Roll);
                };
                Flap(Card,{0,S*7.81,0},{45.35,15.62,.52});
                Flap(Tape,{0,S*14.41,-.27},{45.35,2.42,.12});
                Flap(Tape,{0,S*15.61,0},{45.35,.12,.57});
                for(double X : {-18.,18.})
                    Flap(Tape,{X,S*6.6,-.27},{3,13.2,.12});
            }
            Register();
        }

        void Organizer(bool Packed)
        {
            // The cardboard insert and the reusable organizer have identical
            // footprints. A deep, narrow slot takes the sink upright.
            if(Packed)
            {
                Put(Card,{0,0,-4.28},{29.8,43.8,.56});
                for(double S : {-1.,1.})
                {
                    Put(Card,{S*13.2,0,-15.06},{.56,43.8,21});
                    Put(Tape,{0,S*21.28,-.04},{29.8,1.04,7.91});
                    Put(Card,{S*14.46,0,-.25},{.88,41.48,7.50});
                    for(int I=0; I<7; ++I)
                        Put(Card,{S*14.46,-18.+6*I,3.57},{.83,1,.15});
                }
            }
            else
            {
                // Molded ESD anti-static parts organizer with rounded corner bumpers,
                // beveled top rim, and recessed compartment label plates.
                Put(Steel,{0,0,-3.83},{29.8,43.2,.42});
                for(double S : {-1.,1.})
                {
                    Put(Steel,{S*14.5,0,-.44},{.88,42.2,6.46});
                    Put(Steel,{0,S*21.18,-.44},{27.6,.90,6.46});
                    Put(Ink,{S*14.5,0,2.80},{1.02,42.4,.22});
                    Put(Ink,{0,S*21.18,2.80},{27.8,1.02,.22});
                    Put(Lime,{S*14.5,0,2.92},{.76,14.2,.12});
                    Put(Ink,{0,S*21.2,2.92},{7.4,.85,.14});
                    for(double End : {-1.,1.})
                    {
                        // Rounded corner posts + recessed stainless fasteners
                        Put(Steel,{S*14.35,End*21.02,-.44},{1.35,1.35,6.52},FRotator::ZeroRotator,true);
                        Put(Alloy,{S*14.35,End*21.02,2.88},{.52,.52,.10},FRotator::ZeroRotator,true);
                    }
                }
                // Recessed front inventory label plate + compartment micro-labels
                Put(Ink,{-14.97,0,-.27},{.18,17.4,4.8});
                Put(Paper,{-15.08,0,-.35},{.12,14.2,3.1});
                for(int I=0; I<15; ++I)
                    Put(Ink,{-15.17,-5.8+I*.6,-.29},{.08,I%3 ? .2 : .34,2.4});
                Put(Lime,{-15.18,4.93,-.35},{.10,2.81,2.48});
                for(double LY : {-15.4, 5.2})
                    Put(Paper,{-13.8,LY,.82},{1.6,4.2,.08});
            }

            // Dark cutouts are visible in the foam after each item is removed.
            Put(Ink,{-1.83,0,-1.84},{24.31,41.4,4.32});
            Put(Ink,{12.15,-15.47,-1.84},{3.59,10.42,4.32});
            Put(Ink,{12.17,5.28,-3.44},{3.6,30.93,.4});
            const ETone Rim=Packed ? Tape : Foil;
            Put(Rim,{.01,-10.22,.74},{27.95,.38,.81});
            Put(Rim,{-.98,5.22,.74},{.36,30.46,.81});
            Put(Rim,{10.53,5.22,-1.11},{.44,30.46,4.49});
            Put(Rim,{-2.34,-15.46,.74},{.39,10.06,.81});
            for(double S : {-1.,1.})
                Put(Rim,{12.31,5.25+S*14.70,-.74},{3.,.54,5.12});
            for(int I=0;I<FirstChip;++I)
            {
                const FVector P=Pocket(I);
                const FVector Size=I==0 ? FVector(12.51,30.04,.11) : FVector(9.29,9.49,.11);
                Put(Foil,{P.X,P.Y,.39},Size);
                Put(Ink,{P.X,P.Y,.478},Size-FVector(.33,.33,.02));
            }
            const FVector Bay=ChipTrayCenter();
            Put(Foil,{Bay.X,Bay.Y,.39},{14.27,9.07,.11});
            Put(Ink,{Bay.X,Bay.Y,.478},{14.04,8.82,.09});
            Put(Foil,{4.75,5.25,.404},{10.91,29.95,.15});
            for(double Y : {-1.8,12.3})
                Put(Ink,{4.75,Y,.475},{9.47,9.47,.058},FRotator::ZeroRotator,true);
        }

        // A rigid, antistatic carrier with a pull tab travels with the part.
        void Carrier(double DX,double DY,double Base)
        {
            Put(Foil,{0,0,Base+.12},{DX,DY,.24});
            Put(Ink,{0,0,Base+.27},{DX-.27,DY-.27,.07});
            for(double Sign : {-1.,1.})
                Put(Alloy,{Sign*(DX*.5-.084),0,Base+.255},{.16,DY,.12});
            const double Width=FMath::Min(2.85,DY*.44);
            Put(Lime,{-.5*DX+.29,0,Base+.36},{.53,Width,.135});
        }

        void Board()
        {
            Put(Green,{0,0,.14},{11.6,29.6,.28});
            Put(Green,{-6.19,-3.7,.14},{.98,10,.28});
            Put(Foil,{0,-14.86,.65},{11.92,.17,1.37});
            for(int I=0; I<36; ++I)
                if(I!=6 && I!=7) Put(Gold,{-6.22,-8.34+I*.26,.31},{.78,.173,.064});
            // Unpopulated center, two banks of memory pads and power stages.
            Put(Ink,{0,0,.325},{5.85,5.85,.10});
            for(int A=-4;A<=4;++A)
                for(int B=-4;B<=4;++B)
                    if(FMath::Abs(A)>1 || FMath::Abs(B)>1)
                        Put(Gold,{A*.57,B*.57,.397},{.29,.29,.047});
            for(double S : {-1.,1.})
            {
                for(double End : {-1.,1.})
                {
                    Put(Gold,{End*5.1,S*13.95,.327},{.64,.64,.10},FRotator::ZeroRotator,true);
                    Put(Ink,{End*5.1,S*13.95,.405},{.39,.39,.073},FRotator::ZeroRotator,true);
                    const FVector Pad(End*4.04,S*1.32,.323);
                    Put(Ink,Pad,{1.73,2.25,.09});
                    Put(Ink,{End*1.32,S*4.04,.323},{2.25,1.73,.09});
                    for(int I=-1;I<=1;++I)
                        for(int J=-1;J<=1;++J)
                        {
                            Put(Gold,Pad+FVector(I*.43,J*.57,.085),{.25,.25,.071});
                            Put(Gold,{End*1.32+J*.57,S*4.04+I*.43,.407},{.25,.25,.071});
                        }
                    Put(Ink,{End*2.24,S*11.87,.50},{2.2,2.0,.44});
                    Put(Alloy,{End*2.24,S*11.87,.755},{1.08,.15,.09});
                    for(int I=0;I<5;++I)
                        Put(Foil,{End*(I*.64+.48),S*6.4,.34},{.103,2.33,.05},{0,S*End*21,0});
                }
                for(int I=-4;I<=4;++I)
                {
                    Put(Ink,{I*1.12,S*7.9,.551},{1.01,1.16,.55});
                    Put(Alloy,{I*1.12,S*9.17,.546},{.75,.86,.54});
                }
                Put(Paper,{0,S*13.8,.328},{5.5,.22,.085});
            }
        }

        void Die()
        {
            Carrier(9.04,9.28,-.46);
            Put(Green,{0,0,.075},{6.87,6.87,.52});
            Put(Ink,{0,0,.445},{5.87,5.87,.25});
            Put(Alloy,{0,0,.64},{4.08,4.08,.20});
            Put(Blue,{0,0,.788},{3.64,3.64,.13});
            for(double S : {-1.,1.})
            {
                Put(Paper,{S*.29,0,.88},{1.51,.29,.052},{0,-23,0});
                for(int I=-4;I<=4;++I)
                {
                    Put(Alloy,{S*2.43,I*.46,.657},{.31,.17,.17});
                    Put(Alloy,{I*.46,S*2.43,.657},{.17,.31,.17});
                }
                Put(Gold,{S*3.14,S*3.14,.37},{.32,.32,.08});
            }
        }

        // Moulded ESD carrier. The ribs, rim and single pull tab belong to
        // the tray, so empty pockets remain when individual chips are fitted.
        void ChipTray()
        {
            Put(Foil,{0,0,-.19},{14.16,8.93,.23});
            Put(Ink,{0,0,-.04},{13.82,8.59,.08});
            for(double S : {-1.,1.})
            {
                Put(Steel,{S*6.99,0,.22},{.18,8.93,.59});
                Put(Steel,{0,S*4.37,.22},{13.81,.19,.59});
            }
            Put(Steel,{0,0,.18},{13.81,.22,.38});
            for(int I=-1; I<=1; ++I)
                Put(Steel,{3.61*I,0,.18},{.21,8.57,.39});
            Put(Lime,{7.63,0,.056},{1.18,3.28,.23});
            for(int I=-1; I<=1; ++I)
                Put(Ink,{7.69,.49*I,.187},{.61,.13,.05});
        }

        void MemoryChip()
        {
            Put(Gold,{0,0,.13},{1.98,2.38,.24});
            Put(Ink,{0,0,.493},{1.88,2.26,.50});
            Put(Paper,{0,0,.778},{.15,1.09,.081});
            Put(Paper,{.61,.78,.778},{.19,.19,.081});
        }

        void Sink()
        {
            // Match the two 53-fin banks and satin finish on the board. The
            // upright carrier exposes only 8.14 cm of the fin height.
            for(double S : {-1.,1.})
                for(int I=0; I<53; ++I)
                    Put(Fin,{0,S*(.38+I*.259),4.07},{2.4,.080,8.14});
            for(int I=0; I<4; ++I)
                Put(Copper,{1.095,0,.75+I*2.17},{.49,28.55,.43});
            Put(Copper,{1.27,0,4.05},{.23,5.68,5.68});
            for(double S : {-1.,1.})
            {
                Put(Copper,{0,S*9.62,8.21},{2.43,.6,.23});
                Put(Foil,{0,S*14.08,4.1},{2.67,.31,8.22});
            }
        }

        void Shroud()
        {
            // Reuse the actual swept blades at the smaller well spacing. Bake
            // both stationary rotors once and upload one section per carrier.
            if(FanPair.Points.IsEmpty())
            {
                for(double Y : {-7.02,7.02})
                {
                    const int32 First=FanPair.Points.Num();
                    FanPair.Rotor();
                    for(int32 I=First;I<FanPair.Points.Num();++I)
                        FanPair.Points[I]=FanPair.Points[I]*.88+FVector(0,Y,.92);
                }
            }
            PendingFans=NewObject<UProceduralMeshComponent>(Owner);
            PendingFans->SetupAttachment(Owner->GetRootComponent());
            PendingFans->SetMobility(EComponentMobility::Movable);
            PendingFans->SetRelativeLocation(Offset);
            PendingFans->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            PendingFans->SetCanEverAffectNavigation(false);
            PendingFans->SetLightingChannels(true,true,false);
            PendingFans->SetCastShadow(false);
            PendingFans->SetVisibleInRayTracing(false);
            PendingFans->SetMaterial(0,Finish[Impeller]);
            FanPair.Write(PendingFans);
            for(double S : {-1.,1.})
            {
                Put(Steel,{S*5.05,0,.774},{.69,29.52,1.52});
                Put(Steel,{0,S*14.18,.774},{9.42,1.16,1.52});
                Put(Alloy,{S*5.05,0,1.60},{.53,29.41,.13});
                Put(Lime,{0,S*14.2,1.6},{5.9,.44,.14});
                for(double End : {-1.,1.})
                    Put(Ink,{S*4.31,End*14.16,1.578},{.64,.64,.13},FRotator::ZeroRotator,true);
            }
            Put(Steel,{0,0,.75},{9.49,2.85,1.5});
            Put(Lime,{0,0,1.60},{9.98,.28,.183},{0,-12,0});
            for(double Y : {-7.02,7.02})
            {
                Put(Alloy,{0,Y,.47},{9.37,9.37,.88},FRotator::ZeroRotator,true);
                Put(Ink,{0,Y,.905},{9.10,9.10,.07},FRotator::ZeroRotator,true);
                Put(Alloy,{0,Y,1.35},{3.12,3.12,.98},FRotator::ZeroRotator,true);
                Put(Ink,{0,Y,1.91},{2.6,2.6,.15},FRotator::ZeroRotator,true);
                for(double S : {-1.,1.})
                    Put(Lime,{S*.25,Y,2.032},{1.14,.17,.10},{0,S*27,0});
            }
        }

        void Item(int32 Index)
        {
            switch(Vectra::PieceType(Index))
            {
            case 0: Board(); break;
            case 1: Die(); break;
            case 2: MemoryChip(); break;
            case 3: Sink(); break;
            case 4: Shroud(); break;
            }
        }

        void Tray(bool Bench)
        {
            Organizer(false);
            Offset=ChipTrayCenter();
            ChipTray();
            Register();
            for(int32 I=0;I<Vectra::PieceCount;++I)
            {
                // At the bench the PCB is already sitting in the jig.
                if(Bench && I==0) continue;
                Offset=Pocket(I);
                Item(I);
                if(Bench || I==1 || I==5 || I==7 || I==9) Register(I);
            }
            Offset=FVector::ZeroVector;
            if(!Bench) Register();
        }
    };
}

Vectra::FDeliveryProps Vectra::BuildDelivery(AActor* Office, UStaticMesh* Cube, UStaticMesh* Cylinder, UMaterialInterface* Paint)
{
    FDeliveryProps Result;
    if(!Office || !Office->GetRootComponent() || !Office->GetWorld() || !Cube || !Cylinder || !Paint)
        return Result;

    FDeliveryBuilder Builder(Office,Cube,Cylinder,Paint);
    Builder.Shelf();
    auto Spawn = [&](FVector Position, double Yaw, bool Carried = false) -> AActor*
    {
        AActor* Prop = Office->GetWorld()->SpawnActor<AActor>();
        if(!Prop) return nullptr;
        auto* Root = NewObject<USceneComponent>(Prop);
        Root->SetMobility(EComponentMobility::Movable);
        Prop->SetRootComponent(Root);
        Root->RegisterComponent();
        if(!Carried)
        {
            const FTransform Room = Office->GetActorTransform();
            Prop->SetActorLocationAndRotation(Room.TransformPosition(Position),Room.GetRotation()*FRotator(0,Yaw,0).Quaternion());
        }
        Builder.Owner = Prop;
        Builder.Shadows = !Carried;
        return Prop;
    };
    const FVector Drop(-220,-190,16.2);
    Result.GearBox = Spawn({-164,-189,19},0);
    if(Result.GearBox) Builder.Shipment();
    Result.PrinterBox = Spawn({-164,-189,50},0);
    if(Result.PrinterBox) Builder.Shipment();
    Result.Parcel = Spawn(Drop,0);
    if(Result.Parcel) Builder.Shipment();
    Result.OpenCarton = Spawn(Drop,0);
    if(Result.OpenCarton) Builder.OpenShipment();

    Result.BoxContents = Spawn(Drop+FVector(0,0,10),-90);
    if(Result.BoxContents)
    {
        Builder.Organizer(true);
        Builder.Register();
        Result.Pieces.Insert = Result.BoxContents;
    }

    const FVector Shelf(-350,-194,91);
    Result.Stock = Spawn(Shelf,-90);
    if(Result.Stock) Builder.Tray(false);
    Result.BenchKit = Spawn({8,493,85},90);
    if(Result.BenchKit) Builder.Tray(true);
    Result.Carry = Spawn(FVector::ZeroVector,0,true);
    if(Result.Carry) Builder.Tray(false);

    if(AActor* Partial = Spawn(Shelf,-90))
    {
        Builder.Organizer(false);
        Builder.Register();
        Partial->SetActorHiddenInGame(true);
        Result.Pieces.Organizer=Partial;
    }
    int32 FirstPiece=0;
    for(int32 I=0;I<FDeliveryPieces::Packages;++I)
    {
        if(AActor* Piece = Spawn(Drop,-90))
        {
            if(FirstPiece==FirstChip)
            {
                Builder.ChipTray();
                Builder.Register();
                for(int32 Chip=FirstChip; Chip<=LastChip; ++Chip)
                {
                    Builder.Offset=Pocket(Chip)-ChipTrayCenter();
                    Builder.MemoryChip();
                    if(Chip==5 || Chip==7 || Chip==9) Builder.Register(Chip);
                }
                Builder.Offset=FVector::ZeroVector;
            }
            else Builder.Item(FirstPiece);
            Builder.Register();
            Piece->SetActorHiddenInGame(true);
            Result.Pieces.Items[I]=Piece;
        }
        FirstPiece+=Parts[I].Required;
    }
    return Result;
}

void Vectra::UpdateDeliveryPieces(const FDeliveryPieces& Pieces, bool bOpen, int32 Unpacked, float Progress, int32 PurchasedChips)
{
    AActor* Insert=Pieces.Insert.Get();
    AActor* Target=Pieces.Organizer.Get();
    const bool Active=bOpen && Insert && Target;
    if(Target && Target->IsHidden()==Active) Target->SetActorHiddenInGame(!Active);
    Unpacked=FMath::Clamp(Unpacked,0,FDeliveryPieces::Count);
    const double Time=FMath::Clamp(double(Progress),0.,1.);
    const auto Ease=[](double T){
        T=FMath::Clamp(T,0.,1.);
        return T*T*(3.-2.*T);
    };
    // The physical insert always has eight wells. Purchased quantities determine
    // the end of each package in the manifest, never its position in the box.
    int32 EndPiece=0, PhysicalEnd=0;
    for(int32 I=0;I<FDeliveryPieces::Packages;++I)
    {
        const int32 FirstPiece=PhysicalEnd;
        PhysicalEnd+=Parts[I].Required;
        EndPiece+=I==2 ? PurchasedChips : Parts[I].Required;
        AActor* Piece=Pieces.Items[I].Get();
        if(!Piece) continue;
        if(Active)
        {
            const FTransform From=Insert->GetActorTransform();
            const FTransform To=Target->GetActorTransform();
            const FVector Slot=FirstPiece==FirstChip ? ChipTrayCenter() : Pocket(FirstPiece);
            FVector Location=(EndPiece<=Unpacked ? To : From).TransformPosition(Slot);
            FQuat Orientation=From.GetRotation();
            if(EndPiece==Unpacked && Time<1.)
            {
                // Lift vertically clear of neighboring wells, swing toward
                // the holder, then lower into the corresponding shelf slot.
                const double Swing=Ease((Time-.18)/.65);
                const double Lift=Ease(Time/.48);
                const double Settle=Ease((Time-.62)/.38);
                const double Tilt=Ease((Time-.10)/.27)*(1.-Ease((Time-.56)/.25));
                const FVector Start=From.TransformPosition(Slot);
                const FVector End=To.TransformPosition(Slot);
                const FVector Travel=End-Start;
                const FVector Up=From.GetUnitAxis(EAxis::Z);
                const FVector Front=-From.GetUnitAxis(EAxis::X);
                const double Rise=FVector::DotProduct(Travel,Up);
                Location=Start+(Travel-Up*Rise)*Swing + Up*((Rise+28.)*Lift-28.*Settle)
                    + Front*(48.*Tilt);
                Orientation=Orientation*FRotator(23.*Tilt,8.*Tilt,-9.*Tilt).Quaternion();
            }
            Piece->SetActorLocationAndRotation(Location,Orientation);
        }
        if(Piece->IsHidden()==Active) Piece->SetActorHiddenInGame(!Active);
    }
}

void Vectra::UpdateBenchKit(AActor* BenchKit, int32 Fitted, int32 ChipsFitted, int32 PurchasedChips)
{
    if(!BenchKit) return;
    // Only run on changes to fitted state, never while dragging the board.
    // The shroud's tagged slot includes an instanced frame and a procedural
    // rotor pair. Fitting, undoing or restoring a save must toggle both.
    TInlineComponentArray<UPrimitiveComponent*> Components(BenchKit);
    for(auto* Mesh : Components)
    {
        if(Mesh->ComponentTags.IsEmpty()) continue;
        const FName Slot=Mesh->ComponentTags[0];
        const int32 I=Slot.GetNumber()-1;
        if(I<1 || I>=FDeliveryPieces::Count || Slot!=BenchTag(I)) continue;
        const bool Installed=I==1 ? Fitted>=1 : I<10 ? (I-2<ChipsFitted || I-2>=PurchasedChips) : I==10 ? Fitted>=3 : Fitted>=4;
        if(Mesh->IsVisible()==Installed) Mesh->SetVisibility(!Installed);
    }
}
