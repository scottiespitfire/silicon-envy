#pragma once

#include "KitchenGeometry.h"
#include "KitchenRamen.h"
#include "KitchenReservoir.h"

namespace KitchenDetail
{
    // Counter, shelf and grip coordinates are local to the apartment.
    const FVector CoffeeDoor(-2.,180.,168.),RamenDoor(-92.,180.,168.);
    const FVector BeanShelf(-2.,188.8,163.),PacketShelf(-92.,188.8,162.);
    const FVector Machine(5.,169.,116.),TankSeat(-11.48,181.,94.95);
    const FVector Nozzle(5.,168.9,110.22),Hopper(5.,184.6,126.9);

    struct FPantry
    {
        USceneComponent *Doors[2]{},*Bag=nullptr,*Packet=nullptr,*PacketSeal=nullptr,*Tank=nullptr;
        UStaticMeshComponent* Light=nullptr;
        UProceduralMeshComponent *HopperBeans=nullptr,*FallingBeans=nullptr,*TankSurface=nullptr,*TankWater=nullptr,*Crema=nullptr;
        UMaterialInstanceDynamic *JetFinish=nullptr,*SprayFinish=nullptr;

        void BuildPantry(KitchenGeometry::FBuilder& B,UStaticMesh* Cube,UStaticMesh* Cylinder,UStaticMesh* Ball,
            UMaterialInstanceDynamic* Metal,UMaterialInstanceDynamic* Enamel,UMaterialInstanceDynamic* Ink)
        {
            using namespace KitchenGeometry;
            auto* Root=B.Owner->GetRootComponent();
            auto* Wood=B.Finish({.328f,.163f,.083f},.49f);
            Wood->SetScalarParameterValue(TEXT("Detail"),.48f);
            Wood->SetScalarParameterValue(TEXT("Grain"),.23f);
            Wood->SetScalarParameterValue(TEXT("World"),0.f);
            Wood->SetScalarParameterValue(TEXT("MinRoughness"),.30f);
            Wood->SetScalarParameterValue(TEXT("DetailTier"),1.f);
            auto* DarkWood=B.Finish({.14f,.068f,.025f},.63f);
            auto* Amber=B.Finish({.87f,.34f,.039f},.33f);
            auto* Navy=B.Finish({.018f,.051f,.091f},.46f);
            auto* Red=B.Finish({.73f,.046f,.021f},.39f);
            auto* Roast=B.Finish({.081f,.024f,.008f},.29f);
            auto* WarmSteel=B.Finish({.52f,.46f,.403f},.22f,.71f);
            WarmSteel->SetScalarParameterValue(TEXT("Detail"),.32f);
            WarmSteel->SetScalarParameterValue(TEXT("MinRoughness"),.14f);
            WarmSteel->SetScalarParameterValue(TEXT("DetailTier"),1.f);
            auto* Ready=B.Finish({.54f,.91f,.119f},.23f,.08f,.8f);

            // Vertical sliding fronts keep the aisle clear at head height.
            FShape Frame,Inside;
            Frame.Housing({-47.,198.,204.},{135.,32.,36.},.48);
            Frame.Housing({-47.,198.,150.9},{135.,32.,1.8},.4);
            // Full-depth jambs. One return per side avoids coplanar faces
            // and closes the sight line past the tins at an oblique angle.
            for (double X:{-69.5,-24.5})
                Frame.Housing({X,198.,169.},{1.8,32.6,35.6},.4);
            // Full-width back panel and end caps seal the rear side seams completely.
            Inside.Housing({-47.,213.2,169.},{135.8,2.6,36.2},.35);
            for (double X:{-113.72,19.72})
            {
                Frame.Housing({X,197.48,168.94},{1.98,33.4,35.42},.32);
                Inside.Housing({X,180.68,168.82},{1.66,.28,35.12},.10);
            }
            for (double X:{-92.,-47.,-2.}) Frame.Housing({X,181.6,203.9},{44.3,1.6,35.6},.38);
            Frame.Housing({-47.,179.63,168.},{44.3,1.8,35.46},.4);
            // End caps and recessed runners flank each lift panel. The
            // lower lip sits behind the sliding door's full travel.
            Frame.Housing({-47.,197.35,149.62},{134.8,31.2,.92},.39);
            for(double X:{-112.98,-70.8,-23.2,18.98})
            {
                Inside.Housing({X,181.24,168.8},{1.25,.73,33.6},.26);
                Frame.Housing({X,184.,152.52},{1.41,3.,1.4},.32);
            }
            for(double X:{-92.,-47.,-2.})
                Inside.Housing({X,180.7,187.15},{32.7,.26,.41},.10);
            Frame.Veneer();
            B.Skin(Root,Wood,Frame)->ComponentTags.Add(TEXT("HomeCupboards"));
            B.Skin(Root,DarkWood,Inside);
            for (int32 I=0;I<2;++I)
            {
                Doors[I]=B.Group(I==0 ? CoffeeDoor : RamenDoor);
                FShape Slide,Grip;
                Slide.Housing({0.,-.4,0.},{44.3,1.8,35.46},.4);
                Grip.Housing({0.,-3.,-10.8},{15.,1.7,1.47},.56);
                for (double X:{-6.2,6.2}) Grip.Housing({X,-1.8,-10.8},{1.26,2.1,1.24},.23);
                Slide.Veneer(I*17.5);
                B.Skin(Doors[I],Wood,Slide);
                B.Skin(Doors[I],Metal,Grip);
                // Polished edges either side of the painted pull.
                FShape Wear;
                for (double S:{-1.,1.})
                    Wear.Tube({{S*3.07,-3.87,-10.4},{S*4.34,-3.87,-10.39},
                        {S*(I ? 5.1 : 5.81),-3.87,-10.41}},.046,FVector::UpVector,5);
                B.Skin(Doors[I],WarmSteel,Wear);
                // Small colored pulls echo the cupboard contents.
                B.Part(Doors[I],Cube,I==0 ? Amber : Red,{0.,-3.92,-10.8},{5.,.14,1.03});
                FShape Tins,Tops,Contents;
                for (double X:{-15.,15.})
                {
                    const FVector Jar((I==0 ? CoffeeDoor.X : RamenDoor.X)+X,X<0.?189.:193.,151.82);
                    const double H=X<0. ? 13. : 16.;
                    // A spare pair of nested stoneware cups beside the
                    // beans. Porcelain is hollow above the foot.
                    if(I==0 && X>0.)
                    {
                        for(int32 J=0;J<2;++J)
                        {
                            const FVector P=Jar+FVector(-1.,0.,5.46*J);
                            Tins.Revolve(P,{{0.,0.},{2.89,0.},{2.97,.44},{3.54,.87},{4.14,3.6},
                                {4.31,7.02},{4.21,7.21},{3.96,7.19},{3.76,3.57},{3.26,1.13},{0.,.87}},24);
                            Tops.Revolve(P,{{4.23,5.89},{4.34,5.97},{4.37,6.42},{4.28,6.49}},24);
                            Tins.Tube({P+FVector(0.,-4.,5.94),P+FVector(0.,-5.58,6.03),
                                P+FVector(0.,-6.57,5.47),P+FVector(0.,-6.84,4.45),
                                P+FVector(0.,-6.57,3.48),P+FVector(0.,-5.76,2.54),
                                P+FVector(0.,-3.6,2.07)},.46,FVector::ForwardVector,9);
                        }
                        continue;
                    }
                    Tins.Revolve(Jar,{{0.,0.},{4.55,0.},{4.74,.4},{4.74,H},{4.51,H+.3},{0.,H+.3}},24);
                    Tops.Revolve(Jar,{{4.64,H-.9},{4.8,H-.8},{4.8,H+.4},{4.3,H+.79},{0.,H+.79}},24);
                    // Glazed pantry crocks with a rolled foot and lid knob.
                    Tops.Revolve(Jar,{{4.61,.74},{4.78,.82},{4.78,1.06},{4.62,1.12}},24);
                    Tops.Revolve(Jar,{{.84,H+.67},{.87,H+1.29},{1.4,H+1.57},
                        {1.45,H+1.93},{1.18,H+2.18},{0.,H+2.23}},16);
                    // Sprig painted onto the curve of the glaze.
                    const auto Sprig=[&](double U,double V)
                    {
                        return Jar+FVector(4.755*FMath::Sin(U/4.755),-4.755*FMath::Cos(U/4.755),H*.51+V);
                    };
                    Tops.Tube({Sprig(-.4,-2.05),Sprig(0.,-.54),Sprig(.13,1.72)},.082,FVector::RightVector,5);
                    for(int32 J=0;J<5;++J)
                    {
                        const double S=J%2 ? -1. : 1.;
                        const double V=J*.68-1.34;
                        Contents.Tube({Sprig(0.,V),Sprig(.74*S,V+.12),Sprig(1.31*S,V+.73),
                            Sprig(.53*S,V+.48),Sprig(0.,V)},.114,FVector::RightVector,5);
                    }
                    Contents.Revolve(Jar,{{4.765,1.55},{4.765,1.91}},24);
                }
                B.Skin(Root,Enamel,Tins);
                B.Skin(Root,Navy,Tops);
                B.Skin(Root,I==0 ? Amber : Red,Contents);
            }

            // Coffee pouch with a cream medallion and two engraved beans.
            Bag=B.Group(BeanShelf);
            FShape Pouch,Patch,Beans,Seams;
            // A folded base, slack shoulders and pleated sides taper into
            // the zip. Leave the central area flat for the roaster's label.
            constexpr int32 PouchSides=24;
            const auto Fold=[](int32 K,int32 Row)
            {
                constexpr double Zs[]={-11.19,-10.47,-8.28,-6.49,5.97,7.29,8.86,9.66,11.06};
                constexpr double Ds[]={2.83,3.41,3.78,3.61,3.61,3.21,1.23,.46,.46};
                constexpr double Ws[]={5.97,6.26,6.52,6.51,6.51,6.42,6.59,6.65,6.66};
                constexpr double Xs[]={1.,1.,.94,.8,.52,.23,0.,-.23,-.52,-.8,-.94,-1.};
                constexpr double Ys[]={0.,.76,.95,1.,1.,1.,1.,1.,1.,1.,.95,.76};
                const int32 J=K%12;
                const double S=K%24<12 ? 1. : -1.;
                const double Crinkle=Row<3 || Row==5 || Row==6 ? .14*FMath::Sin(3.81*(K%24)+Row) : 0.;
                const double Gusset=!J ? (Row>=6 ? 1.17 : .43) : 0.;
                return FVector(S*Xs[J]*(Ws[Row]-Gusset),S*Ys[J]*(Ds[Row]+Crinkle),Zs[Row]);
            };
            for(int32 Row=0;Row<9;++Row)
            for(int32 K=0;K<=PouchSides;++K)
            {
                const FVector Along=(Fold(K+1,Row)-Fold(K+23,Row)).GetSafeNormal();
                const FVector Rise=Fold(K,FMath::Min(Row+1,8))-Fold(K,FMath::Max(Row-1,0));
                Pouch.Vertex(Fold(K,Row),(Along^Rise).GetSafeNormal(),Along,K,PouchSides,Row);
            }
            Pouch.Housing({0.,0.,-11.03},{11.49,5.51,.28},.7);
            Pouch.Housing({0.,0.,10.93},{13.11,.87,.27},.24);
            Patch.Housing({0.,-3.64,-.2},{10.36,.19,12.1},.08);
            for (double X:{-1.59,1.59})
            {
                B.Part(Bag,Ball,Roast,{X,-3.79,.55},{2.5,.41,4.9},{0.,0.,0.});
                Seams.Tube({{X,-3.99,2.46},{X+.28,-4.02,.51},{X,-3.99,-1.35}},.097,FVector::RightVector);
            }
            Seams.Housing({0.,-3.79,-3.84},{7.9,.15,.68},.06);
            // Resealable pouch. Both ribbed seals follow the bag when lifted.
            for(double Z:{9.84,10.28,10.79})
                Seams.Tube({{-6.13,-.55,Z},{6.13,-.55,Z}},.089,FVector::UpVector,5);
            for(double X:{-4.53,4.53})
                Seams.Tube({{X,-3.76,-5.39},{X,-3.76,5.13}},.081,FVector::RightVector,5);
            // Two-tone wrap strip and rear seam visible as the bag pours.
            for(double Z:{-5.37,5.12})
                Seams.Tube({{-4.54,-3.76,Z},{4.54,-3.76,Z}},.081,FVector::UpVector,5);
            Seams.Tube({{0.,3.68,-8.27},{0.,3.63,5.98},{0.,3.22,7.28},{0.,.46,9.72}},
                .11,FVector::ForwardVector,6);
            for(double S:{-1.,1.})
                Seams.Tube({{S*6.49,-2.81,-8.23},{S*6.48,-2.75,5.91},
                    {S*6.45,-2.41,7.33},{S*6.64,-.37,9.73}},.063,FVector::RightVector,5);
            B.Skin(Bag,Navy,Pouch);
            B.Skin(Bag,Enamel,Patch);
            B.Skin(Bag,Amber,Seams);

            Packet=B.Group(PacketShelf);
            PacketSeal=B.Group(PacketShelf);
            FRamen::Wrapper(B,Packet,PacketSeal,Red,Navy,Enamel,Amber);

            // Compact automatic machine. The drip tray, group, steel wand
            // and side reservoir remain separate from the removable mug.
            FShape Case,Brushed,Slots;
            // Recessed rubber plinth seats the shell on the 91 cm worktop.
            Slots.Housing({1.22,183.9,91.11},{33.81,42.4,.24},.69);
            Case.Housing({1.22,183.9,92.16},{34.3,42.9,2.24},1.09);
            Case.Housing({5.66,192.,106.75},{23.2,25.,28.5},2.11);
            Case.Housing({5.66,183.,117.43},{23.2,36.5,12.03},2.46);
            Case.Revolve({5.,168.9,111.48},{{0.,-1.},{3.6,-1.},{4.01,-.5},{4.05,.66},{0.,.66}});
            Brushed.Housing({5.66,165.,117.65},{22.48,1.24,9.8},.6);
            Brushed.Housing({5.66,183.,123.27},{22.77,35.6,.78},.39);
            Brushed.Housing({5.66,171.33,93.42},{21.6,15.8,.42},.2);
            Brushed.Revolve(Nozzle,{{0.,0.},{.71,0.},{.88,.39},{.88,1.6},{0.,1.6}},24);
            Brushed.Tube({{14.14,170.,112.},{14.14,170.,108.},{15.42,170.,106.},{15.42,170.,99.}},.53,FVector::RightVector);
            for (int32 I=0;I<8;++I) Slots.Housing({5.66,165.+I*1.8,93.65},{19.2,.59,.14},.14);
            Slots.Housing({8.73,164.15,117.66},{11.8,.62,6.31},.29);
            if (B.Mist)
            {
                FShape Marks;
                Marks.Fingerprint({12.72,163.79,117.17},{.87,0.,-.19},{.16,0.,.86});
                Marks.Fingerprint({4.71,163.79,117.36},{.72,0.,.33},{-.27,0.,.68});
                // A broken coffee ring under the foot, revealed on pickup.
                for (double Start:{.26,2.81,4.96})
                {
                    TArray<FVector> Stain;
                    for (int32 I=0;I<15;++I)
                    {
                        const double Angle=Start+I*.077;
                        Stain.Add({5.+2.52*FMath::Cos(Angle),168.9+2.52*FMath::Sin(Angle),93.65});
                    }
                    Marks.Tube(Stain,.068,FVector::UpVector,5);
                }
                B.Skin(Root,B.Finish({.31f,.167f,.08f,.21f}),Marks);
            }
            // Etched index marks around the extraction dial. Kept in the
            // existing dark details section instead of individual components.
            for(int I=-5;I<=5;++I)
            {
                const double A=I*.398;
                const FVector Axis(FMath::Sin(A),0.,FMath::Cos(A));
                const FVector Dial(-.86,164.35,117.72);
                Slots.Tube({Dial+Axis*2.99,Dial+Axis*(I%5==0 ? 3.92 : 3.48)},.093,FVector::RightVector,6);
            }
            // Side cooling louvres and an inset service cover on the
            // exposed right cheek. The water cartridge lifts on the left.
            for(int I=0;I<8;++I)
                Slots.Tube({{17.24,184.,96.8+I*1.47},{17.24,200.,96.8+I*1.47}},
                    .24,FVector::UpVector,6);
            Brushed.Tube({{17.23,183.,94.9},{17.23,201.,94.9},{17.23,201.33,95.23},
                {17.23,201.33,108.2},{17.23,201.,108.53},{17.23,183.,108.53}},.117,FVector::ForwardVector,6);
            for(double X:{-3.28,15.55})
                Slots.Tube({{X-.21,164.32,114.4},{X+.21,164.32,114.4}},.11,FVector::RightVector,6);
            // A click-stop collar, a fine pointer and two cup glyphs etched
            // into the controls. Keep the centre lamp entirely uncovered.
            for(int32 J=0;J<28;++J)
            {
                const double A=J*UE_DOUBLE_PI/14.;
                const FVector P(-.86+2.75*FMath::Cos(A),163.26,117.72+2.75*FMath::Sin(A));
                Brushed.Tube({P,P+FVector(0.,.89,0.)},.061,FVector::ForwardVector,5);
            }
            for(double X:{5.,12.4})
            {
                const double H=X<6.?.22:.52;
                Slots.Tube({{X-.54,163.527,117.59+H},{X-.37,163.527,117.35},
                    {X+.37,163.527,117.35},{X+.54,163.527,117.59+H},
                    {X-.54,163.527,117.59+H}},.076,FVector::RightVector,5);
                Slots.Tube({{X-.57,163.527,117.08},{X+.57,163.527,117.08}},.067,FVector::UpVector,5);
            }
            // Steam wand collar and textured grip stop before the drip tray.
            Brushed.Revolve({15.42,170.,98.64},{{.43,0.},{.73,.12},{.69,.49},{.46,.63}},14);
            for(int I=0;I<4;++I)
                Brushed.Revolve({15.42,170.,99.3+I*.5},{{.95,0.},{1.01,.04},{1.01,.15},{.95,.18}},14);
            // Narrow scrub marks are pressed into the draining slots.
            for(double X:{-4.52,15.84})
                Slots.Tube({{X,164.06,93.65},{X,178.6,93.65}},.092,FVector::UpVector,5);
            Case.Revolve(Hopper,{{0.,-3.29},{5.76,-3.29},{6.,-3.06},{6.,-2.53},{5.68,-2.35},{0.,-2.35}});
            Brushed.Revolve(Hopper,{{6.48,3.17},{6.84,3.28},{6.83,3.49},{6.31,3.58},{6.21,3.31}});
            B.Skin(Root,Ink,Case)->SetCastShadow(true);
            B.Skin(Root,WarmSteel,Brushed);
            B.Skin(Root,Ink,Slots);
            B.Part(Root,Cylinder,Ink,{-.86,164.03,117.72},{5.51,5.51,1.81},{0.,0.,90.});
            B.Part(Root,Cylinder,Metal,{-.86,163.01,117.72},{4.38,4.38,.42},{0.,0.,90.});
            B.Part(Root,Cube,Ink,{-.86,162.77,119.02},{.32,.12,1.12});
            B.Part(Root,Cylinder,Ink,{15.42,170.,100.23},{1.96,1.96,3.19});
            for (double X:{5.,8.7,12.4}) B.Part(Root,Cylinder,Metal,{X,163.76,117.66},{2.21,2.21,.42},{0.,0.,90.});
            Light=B.Part(Root,Cylinder,Ready,{8.7,163.49,117.66},{1.62,1.62,.24},{0.,0.,90.});
            FShape HopperGlass;
            HopperGlass.Revolve(Hopper,{{5.64,-2.46},{6.8,-1.6},{6.8,3.39},{6.27,3.39},{6.27,-1.44},{5.35,-2.35}});
            B.Skin(Root,B.Finish({.116f,.091f,.062f,.22f}),HopperGlass);
            // A continuous bed rests on the burr collar. Beans at the crest
            // sink slightly into the bed as the grinder draws it down.
            Beans.Revolve(FVector::ZeroVector,{{4.95,-.04},{5.83,.93},{5.92,1.19},
                {5.28,1.32},{3.19,1.68},{1.45,1.86},{0.,1.89}});
            for (int32 I=0;I<105;++I)
            {
                const double A=I*2.39996,R=5.56*FMath::Sqrt((I+.22)/105.);
                const FVector P(R*FMath::Sin(A),R*FMath::Cos(A),1.99-.021*R*R+.084*FMath::Sin(I*3.));
                const FVector Across(FMath::Cos(I*5.13),FMath::Sin(I*5.13),0.);
                for (double Side:{-1.,1.})
                    Beans.Bead(P+Across*(Side*.196),.397+.04*FMath::Sin(I*2.8),.335+Side*.022);
            }
            HopperBeans=B.Skin(Root,Roast,Beans);
            HopperBeans->SetRelativeLocation(Hopper);
            FallingBeans=B.Skin(Root,Roast);

            Tank=B.Group(TankSeat);
            FReservoir::Build(B,Tank,Metal,Ink,Enamel);
            TankWater=B.Skin(Tank,B.Finish({.136f,.342f,.43f,.56f}));
            TankSurface=B.Skin(Tank,B.Finish({.13f,.364f,.45f},.14f,.11f));
        }
    };
}
