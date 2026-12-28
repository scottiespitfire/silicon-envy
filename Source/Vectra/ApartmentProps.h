#pragma once

#include "InteriorJoinery.h"
#include "Components/TextRenderComponent.h"

namespace HomeInterior
{
    // One procedural section per finish and independently positioned group.
    // Small print and page edges do not need shadow or reflection geometry.
    struct FDetail : InteriorJoinery::FSurface
    {
        void Panel(FVector Center,FVector U,FVector V)
        {
            const int32 Start=Points.Num();
            const FVector N=(U^V).GetSafeNormal(),T=U.GetSafeNormal();
            for(double B:{-1.,1.}) for(double A:{-1.,1.})
            {
                Points.Add(Center+U*A+V*B);
                Normals.Add(N);
                Tangents.Emplace(T,false);
                UV.Emplace((A+1.)*U.Size()/20.,(B+1.)*V.Size()/20.);
            }
            Indices.Append({Start,Start+2,Start+1,Start+1,Start+2,Start+3});
        }

        void Block(FVector P,FVector Size)
        {
            for(int32 I=0;I<3;++I)
            {
                FVector A(0.),B(0.),C(0.);
                A[I]=Size[I]*.5;
                B[(I+1)%3]=Size[(I+1)%3]*.5;
                C[(I+2)%3]=Size[(I+2)%3]*.5;
                Panel(P+A,B,C);
                Panel(P-A,B,-C);
            }
        }

        void Mount(AActor* Owner,USceneComponent* Parent,UMaterialInterface* Base,FLinearColor Tint,
                   float Rough,float Detail,bool Exterior=false,bool Shadows=false,float Metal=0.f,
                   FName Group=NAME_None)
        {
            if(Points.IsEmpty()) return;
            KitchenGeometry::FBuilder Maker{Owner,Base,nullptr};
            auto* Mat=Maker.Finish(Tint,Rough,Metal);
            Mat->SetScalarParameterValue(TEXT("Detail"),Detail);
            Mat->SetScalarParameterValue(TEXT("SurfaceSlot"),7.f);
            if(!Group.IsNone()) Mat->SetScalarParameterValue(TEXT("World"),0.f);
            auto* Part=Maker.Skin(Parent,Mat,*this);
            if(!Group.IsNone()) Part->ComponentTags.Add(Group);
            Part->SetLightingChannels(!Exterior,!Exterior,Exterior);
            Part->SetCastShadow(Shadows);
            Part->SetVisibleInRayTracing(false);
        }
    };

    struct FReading
    {
        FDetail Paper,Linen,Indigo,Ochre,Sea,Oxblood,Slate;

        // Local +Y faces the reader. Two thin cover boards enclose a separate
        // page block with cream gilded page texture, ribbed raised spine cords,
        // woven headbands, and optional crisp spine titles.
        void Volume(int32 Style,FVector Origin,FRotator Rotation,double W,double D,double H,
                    AActor* LabelOwner=nullptr,USceneComponent* LabelParent=nullptr,const TCHAR* SpineTitle=nullptr)
        {
            FDetail* Stock[]={&Indigo,&Sea,&Ochre,&Oxblood,&Linen,&Slate,&Indigo};
            auto& Cloth=*Stock[FMath::Abs(Style)%7];
            const bool LightCover=(&Cloth==&Linen);
            auto& Print=LightCover ? Indigo : (&Cloth==&Ochre ? Slate : Linen);
            const int32 P0=Paper.Points.Num(),C0=Cloth.Points.Num(),I0=Print.Points.Num();
            const double R=W*.5,Board=W<3. ? .15 : .21;
            // Inner cream page block with subtle recessed fore-edge.
            Paper.Block({0.,-D*.5-.08,H*.5},{W-2.*Board-.06,D-.58,H-.62});
            for(double Side:{-1.,1.})
                Cloth.Block({Side*(R-Board*.5),-D*.5,H*.5},{Board,D,H});
            // Smooth 14-segment curved cloth spine with subtle shoulder hinge crease.
            const int32 Base=Cloth.Points.Num();
            constexpr int32 SpineSegs=14;
            for(int32 Row=0;Row<=1;++Row)
            for(int32 K=0;K<=SpineSegs;++K)
            {
                const double A=UE_DOUBLE_PI*K/SpineSegs;
                const double X=FMath::Cos(A),Y=FMath::Sin(A);
                const FVector Normal=FVector(.40*X,R*Y,0.).GetSafeNormal();
                Cloth.Vertex({R*X,.40*Y-.03,Row*H},Normal,FVector(-Normal.Y,Normal.X,0.),K,SpineSegs,Row);
            }
            for(int32 K=0;K<SpineSegs;++K)
            {
                const FVector A=Cloth.Points[Base+K],B=Cloth.Points[Base+K+1];
                const FVector Width=(B-A)*.5;
                const double Back=.18+(A.Y+B.Y)*.25;
                const FVector Top=(A+B)*.5+FVector(0.,-Back,H);
                Cloth.Panel(Top,-Width,{0.,Back,0.});
                Cloth.Panel(Top-FVector(0.,0.,H),Width,{0.,Back,0.});
            }
            // Raised cloth binding cords & woven top/bottom headbands!
            for(double HZ:{.22,H-.22})
                Print.Tube({{-R*.72,.18,HZ},{R*.72,.18,HZ}},.12,FVector::UpVector,8);
            const int32 Cords=(H>18. && Style%2==0) ? 4 : 2;
            for(int32 C=0;C<Cords;++C)
            {
                const double CZ=H*(0.16+0.68*(double(C)/(Cords>1 ? Cords-1 : 1)));
                Cloth.Tube({{-R*.82,.26,CZ},{R*.82,.26,CZ}},.11,FVector::UpVector,8);
            }
            // Deep and shallow paper signatures catch light cleanly on the top edge.
            for(int32 J=1;J<6;++J)
            {
                const double X=(W-2.*Board)*(.165*J-.495);
                Paper.Block({X,-.5*D-.06,H-.26},{.065,D-.66,.07});
            }
            // Foil-stamped publisher bands & emblem lines on the curved spine.
            auto Band=[&](double Z,double Width,double Height)
            {
                Print.Panel({0.,.405,Z},{-.5*Width,0.,0.},{0.,0.,Height*.5});
            };
            Band(1.65,W*.56,.16);
            Band(H-1.75,W*.68,.12);
            if(Style%3==0) Band(2.35,W*.36,.52);
            else if(Style%3==1) Band(H*.5,W*.58,.09);
            // Crisp jacket graphic composition on outer exposed cover board.
            for(int32 J=0;J<4;++J)
                Print.Panel({R+.015,-D*(.56+.05*J),H*(.72-.065*J)},
                    {0.,D*(.28-.04*J),0.},{0.,0.,J==0 ? .58 : .18});
            for(int32 J=0;J<5;++J)
            {
                const double Height=H*(.16+.09*FMath::Sin(Style+1.1*J));
                Print.Panel({R+.015,-D*(.24+.11*J),H*.15+Height*.5},
                    {0.,D*.036,0.},{0.,0.,Height*.5});
            }
            Paper.Pose(P0,Origin,Rotation);
            Cloth.Pose(C0,Origin,Rotation);
            Print.Pose(I0,Origin,Rotation);

            // Real crisp embossed spine title on upright shelf books.
            if(LabelOwner && LabelParent && SpineTitle && W>=2.4)
            {
                auto* TR=NewObject<UTextRenderComponent>(LabelOwner);
                TR->SetupAttachment(LabelParent);
                TR->SetMobility(EComponentMobility::Movable);
                TR->SetRelativeLocation(Origin+Rotation.RotateVector(FVector(0.,.45,H*.52)));
                TR->SetRelativeRotation(Rotation+FRotator(0.,90.,90.));
                TR->SetHorizontalAlignment(EHTA_Center);
                TR->SetVerticalAlignment(EVRTA_TextCenter);
                TR->SetTextRenderColor(LightCover ? FColor(28,38,48) : FColor(238,226,196));
                TR->SetWorldSize(FMath::Clamp(float(W*.44),1.05f,1.65f));
                TR->SetCastShadow(false);
                TR->SetCanEverAffectNavigation(false);
                TR->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                TR->SetText(FText::FromString(SpineTitle));
                TR->RegisterComponent();
            }
        }

        void Mount(AActor* Owner,USceneComponent* Root,UMaterialInterface* Paint,FName Group=NAME_None)
        {
            auto Bind=[&](FDetail& Surface,FLinearColor Tint,float Rough,float Detail,bool Shadows=false)
            {
                Surface.Mount(Owner,Root,Paint,Tint,Rough,Detail,false,Shadows,0.f,Group);
            };
            // The page blocks in the movable stack also cast a contact
            // shadow on their current support. Keep the binding details cheap.
            Bind(Paper,{.79f,.71f,.54f},.86f,.68f,true);
            Bind(Linen,{.83f,.78f,.66f},.72f,.42f);
            Bind(Indigo,{.032f,.068f,.108f},.56f,.52f);
            Bind(Ochre,{.56f,.22f,.06f},.62f,.36f);
            Bind(Sea,{.058f,.195f,.152f},.68f,.58f);
            Bind(Oxblood,{.28f,.055f,.065f},.58f,.48f);
            Bind(Slate,{.14f,.17f,.195f},.64f,.46f);
        }
    };

    inline void Shelves(AActor* Owner,USceneComponent* Stack,UMaterialInterface* Paint)
    {
        static const TCHAR* RailTitles[10]={
            TEXT("MANUAL"),TEXT("CUDA"),TEXT("PCB LAB"),TEXT("CIRCUITS"),TEXT("ELKTON"),
            TEXT("RASTER"),TEXT("VECTORS"),TEXT("THERMAL"),TEXT("ATLAS"),TEXT("SIGNALS")
        };
        FReading ConsoleBooks;
        const double Widths[]={4.16,3.25,3.9,2.85,4.99,3.81,3.35,2.5,4.06,3.11};
        double X=-101.;
        for(int32 I=0;I<10;++I)
        {
            const double W=Widths[I];
            // Only the final book leans inward. Fit all ten between the stops
            // at -101.04 and -63.90 and rest the lower corner on the shelf.
            const double Lean=I==9 ? 1.77 : 0.;
            const double Push=.65*FMath::Sin(2.7*I);
            const double Lift=.5*W*FMath::Sin(FMath::DegreesToRadians(Lean));
            ConsoleBooks.Volume(I,{X+W*.5,-191.5+Push,34.+Lift},{float(Lean),0.,0.},
                W,14.8+I%3,19.1+(I*7)%9,nullptr,nullptr,nullptr);
            X+=W+(I==8 ? .59 : .055);
        }
        // Vertices use the same apartment coordinates as the cabinet. Keep
        // each root-relative transform at identity for the shared pivot.
        ConsoleBooks.Mount(Owner,Owner->GetRootComponent(),Paint,TEXT("HomeConsole"));

        // Fixed bedroom rail, clear of the loose stack at its near end.
        FReading Books;
        double Y=435.;
        for(int32 I=0;I<10;++I)
        {
            const double W=Widths[9-I]*.83;
            // Local +X points toward -Y on this rail. Lean the last volume
            // back into its neighbour, resting on the inside bottom corner.
            const double Lean=I==9 ? -3.39 : 0.;
            const double Pull=.6*FMath::Sin(1.9*I);
            const double Lift=.5*W*FMath::Abs(FMath::Sin(FMath::DegreesToRadians(Lean)));
            Books.Volume(I+3,{-411.93+Pull,Y+W*.5,152.+Lift},{float(Lean),-90.,0.},
                W,12.7+I%3,16.+(I*7)%8,Owner,Owner->GetRootComponent(),RailTitles[I]);
            Y+=W+(I==4 ? .42 : (I==8 ? .95 : .11));
        }
        Books.Mount(Owner,Owner->GetRootComponent(),Paint);

        FReading Paperbacks;
        double Z=0.;
        for(int32 I=0;I<3;++I)
        {
            const FRotator Pose(90.,I*9.-10.,0.);
            const double W=3.42-.36*I;
            const FVector Center(.55*I-.5,0.,Z+W*.5);
            Paperbacks.Volume(I+2,Center-Pose.RotateVector({0.,-6.8,10.3}),Pose,W,13.6,20.6);
            Z+=W;
        }
        Paperbacks.Mount(Owner,Stack,Paint);
    }

    inline USceneComponent* RailRoot(AActor* Owner,USceneComponent* Parent,const TCHAR* Name,FVector P)
    {
        auto* Pivot=NewObject<USceneComponent>(Owner);
        Pivot->SetupAttachment(Parent);
        Pivot->SetMobility(EComponentMobility::Movable);
        Pivot->ComponentTags.Add(FName(Name));
        Pivot->SetRelativeLocation(P);
        Pivot->RegisterComponent();
        return Pivot;
    }

    inline void StationKit(AActor* Owner,UMaterialInterface* Paint)
    {
        // All of the outside hardware moves as one clamp. Only the cup rotor spins.
        auto* Root=RailRoot(Owner,Owner->GetRootComponent(),TEXT("WeatherMast"),{317.,335.,98.});
        FDetail Dark,Shell,Metal,Marker,Spinner;
        Dark.Block({2.,0.,1.6},{14.,13.,3.2});
        Dark.Block({-3.,0.,-3.1},{3.,10.,6.4});
        Metal.Tube({{-3.,0.,-4.},{4.,0.,-4.}},.72,FVector::UpVector,12);
        Metal.Tube({{0.,0.,2.},{0.,0.,69.}},1.24,FVector::RightVector,20);
        for(double Z:{5.,30.,63.})
            Dark.Tube({{0.,0.,Z},{0.,0.,Z+3.}},1.72,FVector::RightVector,20);
        // Ventilated radiation shield, offset from the readout.
        Metal.Tube({{0.,0.,52.},{0.,10.,52.}},1.,FVector::UpVector);
        Dark.Block({0.,10.,48.},{6.7,6.7,13.});
        for(int K=0;K<7;++K)
            Shell.Housing({0.,10.,42.+2.*K},{10.,10.,1.1},.47);
        Marker.Block({-3.4,10.,48.},{.45,3.,9.});
        // Hooded panel and tactile selector below the glass.
        Shell.Housing({-2.,0.,24.},{6.,26.,21.},1.15);
        Dark.Housing({-5.,0.,25.},{1.1,24.,16.},.48);
        Dark.Block({-4.,0.,34.4},{8.,27.,.83});
        Marker.Block({-5.1,0.,15.2},{.77,5.,1.25});
        for(double Y:{-8.,8.}) Dark.Block({-5.1,Y,15.2},{.8,4.,1.25});
        auto* Cups=RailRoot(Owner,Root,TEXT("WeatherRotor"),{0.,0.,68.});
        Spinner.Bead({0.,0.,0.},2.2,2.4);
        for(int I=0;I<3;++I)
        {
            const double A=I*UE_DOUBLE_PI/3.;
            const FVector D(FMath::Cos(A),FMath::Sin(A),0.),T(-D.Y,D.X,0.);
            Spinner.Tube({D,D*11.5},.46,FVector::UpVector,10);
            // Hollow cup, rolled rim and a curved closed back.
            const auto Tip=D*11.5;
            TArray<FVector> Rim;
            for(int J=0;J<=6;++J)
            {
                const double a=J*1.56/6.;
                for(int L=0;L<=16;++L)
                {
                    const double B=L*UE_DOUBLE_PI/8.;
                    const auto R=D*FMath::Cos(B)+FVector::UpVector*FMath::Sin(B);
                    const auto Tangent=-D*FMath::Sin(B)+FVector::UpVector*FMath::Cos(B);
                    const auto N=R*FMath::Cos(a)+T*FMath::Sin(a);
                    Spinner.Vertex(Tip+N*3.6,N,Tangent,L,16,J);
                    if(J==0) Rim.Add(Tip+N*3.6);
                }
            }
            Spinner.Tube(Rim,.21,T,6);
            for(int J=0;J<=6;++J)
            {
                const double a=J*1.56/6.;
                for(int L=0;L<=16;++L)
                {
                    const double B=-L*UE_DOUBLE_PI/8.;
                    const auto R=D*FMath::Cos(B)+FVector::UpVector*FMath::Sin(B);
                    const auto N=R*FMath::Cos(a)+T*FMath::Sin(a);
                    Spinner.Vertex(Tip+N*3.42,-N,D*FMath::Sin(B)-FVector::UpVector*FMath::Cos(B),L,16,J);
                }
            }
        }
        Dark.Mount(Owner,Root,Paint,{.018f,.031f,.039f},.41f,.14f,true,true,.31f);
        Shell.Mount(Owner,Root,Paint,{.59f,.61f,.56f},.49f,.17f,true,true);
        Metal.Mount(Owner,Root,Paint,{.24f,.29f,.31f},.28f,.19f,true,true,.78f);
        Marker.Mount(Owner,Root,Paint,{.85f,.31f,.047f},.42f,.1f,true);
        Spinner.Mount(Owner,Cups,Paint,{.041f,.066f,.084f},.41f,.16f,true,false,.35f);

        // A separate indoor receiver sits on the fixed sill, in front of the sash.
        auto* Receiver=RailRoot(Owner,Owner->GetRootComponent(),TEXT("WeatherSill"),{-267.,690.,122.});
        FDetail Case,Face;
        Case.Housing({0.,0.,8.},{26.,6.,16.},.9);
        Face.Housing({0.,-3.,8.},{24.6,1.,14.5},.45);
        Face.Block({0.,0.,.52},{27.,7.,1.});
        Case.Mount(Owner,Receiver,Paint,{.39f,.26f,.155f},.51f,.34f,false,true);
        Face.Mount(Owner,Receiver,Paint,{.013f,.021f,.022f},.45f,.12f);
        auto* Unlit=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineMaterials/UnlitText.UnlitText"));
        for(int I=0;I<2;++I)
        {
            auto* LCD=NewObject<UTextRenderComponent>(Owner);
            LCD->SetMobility(EComponentMobility::Movable);
            LCD->SetupAttachment(I ? Receiver : Root);
            LCD->SetRelativeLocationAndRotation(I ? FVector(0.,-3.62,8.) : FVector(-5.65,0.,25.),
                FRotator(0.,I ? -90. : 180.,0.));
            LCD->ComponentTags.Add(I ? TEXT("WeatherIndoor") : TEXT("WeatherOutdoor"));
            LCD->SetCastShadow(false);
            LCD->SetCanEverAffectNavigation(false);
            LCD->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            LCD->SetHorizontalAlignment(EHTA_Center);
            LCD->SetVerticalAlignment(EVRTA_TextCenter);
            LCD->SetTextRenderColor(FColor(193,244,146));
            LCD->SetWorldSize(3.35f);
            LCD->SetText(FText::GetEmpty());
            if(Unlit) LCD->SetTextMaterial(Unlit);
            LCD->RegisterComponent();
        }
    }

    // Clamp to the fixed rail, clear of the sliding gate and the break shelf.
    inline void BalconyScope(AActor* Owner,UMaterialInterface* Paint)
    {
        FDetail Graphite,Enamel,Brass,Glass;
        const FVector Pivot(316.,488.,137.);
        const FVector Axis(.8660254,0.,.5),Side(0.,1.,0.),Up(-.5,0.,.8660254);
        Graphite.Block({320.,488.,96.},{17.,15.,5.});
        Graphite.Block({323.,488.,88.},{6.,11.,13.});
        Graphite.Tube({{316.,488.,98.},{316.,488.,128.}},3.1,Side,24);
        for(double Sign:{-1.,1.})
        {
            const FVector Offset=Side*Sign;
            Graphite.Tube({Pivot-FVector(0.,0.,13.),Pivot-FVector(0.,0.,11.)+Offset*8.,Pivot+Offset*8.},1.45,Side,16);
            Brass.Tube({Pivot+Offset*6.,Pivot+Offset*10.},2.3,Up,24);
            Graphite.Tube({Pivot+Offset*10.,Pivot+Offset*11.},1.35,Up,20);
        }
        const auto Sleeve=[&](FDetail& Part,double A,double B,double Radius){
            Part.Tube({Pivot+Axis*A,Pivot+Axis*B},Radius,Side,40);
        };
        Sleeve(Enamel,-18.,22.,6.7);
        Sleeve(Graphite,-21.,-17.8,6.85);
        Sleeve(Graphite,-24.,-20.9,3.6);
        Sleeve(Brass,-26.,-24.,2.5);
        Sleeve(Graphite,-30.,-26.,2.15);
        Sleeve(Glass,-30.1,-30.,1.86);
        Glass.Bead(Pivot-Axis*30.03,1.86,1.86);
        Graphite.Bead(Pivot-Axis*18.,6.72,6.72);
        Sleeve(Graphite,-1.,1.,6.95);
        Sleeve(Graphite,20.,26.,7.4);
        Sleeve(Brass,19.,20.,6.93);
        Sleeve(Glass,25.8,26.1,6.92);
        Glass.Bead(Pivot+Axis*22.1,6.94,6.94);
        for(int I=0;I<4;++I) Sleeve(Graphite,-29.7+I*.66,-29.38+I*.66,2.31);
        const FVector Finder=Pivot+Up*10.-Axis*9.;
        Graphite.Tube({Finder-Up*4.,Finder},1.15,Side,12);
        Graphite.Tube({Finder-Axis*6.,Finder+Axis*6.},1.75,Side,20);
        Brass.Tube({Finder+Axis*5.,Finder+Axis*6.},1.82,Side,20);
        auto* Root=RailRoot(Owner,Owner->GetRootComponent(),TEXT("BalconyOptics"),FVector::ZeroVector);
        Graphite.Mount(Owner,Root,Paint,{.018f,.033f,.043f},.41f,.31f,true,true,.56f);
        Enamel.Mount(Owner,Root,Paint,{.69f,.7f,.61f},.27f,.11f,true,true,.22f);
        Brass.Mount(Owner,Root,Paint,{.61f,.32f,.077f},.29f,.21f,true,true,.82f);
        Glass.Mount(Owner,Root,Paint,{.026f,.116f,.19f},.09f,.03f,true,false,.73f);
    }

    inline void BalconyShelf(AActor* Owner,UMaterialInterface* Paint)
    {
        FDetail Ceramic,Ash,Paper,Ink,Foil,Cork;
        const FVector Bowl(306.,399.,100.);
        // A glazed dish with a recessed well, a low foot and three rests
        // pressed into the lip. Slope the normals down into each hollow.
        const FVector2D Profile[]={{0.,.23},{4.7,.23},{4.82,0.},{5.27,0.},{5.4,.16},
            {6.4,.48},{7.04,.97},{7.44,1.84},{7.53,2.78},{7.42,3.08},
            {7.21,3.19},{6.44,3.19},{6.18,3.06},{6.03,2.84},{5.93,1.67},
            {5.58,1.21},{5.07,.92},{4.53,.81},{0.,.81}};
        constexpr int32 Count=UE_ARRAY_COUNT(Profile),Segments=96;
        for(int32 Row=0;Row<Count;++Row)
        {
            const auto P=Profile[Row];
            const FVector2D Delta=Profile[FMath::Min(Count-1,Row+1)]-Profile[FMath::Max(0,Row-1)];
            for(int32 J=0;J<=Segments;++J)
            {
                const double A=2.*UE_DOUBLE_PI*J/Segments;
                const FVector Axis(FMath::Cos(A),FMath::Sin(A),0.);
                const FVector Tangent(-Axis.Y,Axis.X,0.);
                const double Groove=.79*FMath::SmoothStep(1.61,2.72,P.Y)*FMath::Exp(14.*(FMath::Cos(3.*A)-1.));
                const double Slope=Groove*42.*FMath::Sin(3.*A)/FMath::Max(P.X,1.);
                const FVector N=Axis*Delta.Y-(FVector::UpVector-Tangent*Slope)*Delta.X;
                Ceramic.Vertex(Bowl+Axis*P.X+FVector(0.,0.,P.Y-Groove),N.GetSafeNormal(),
                    (Tangent+FVector::UpVector*Slope).GetSafeNormal(),J,Segments,Row);
            }
        }
        // Soft organic ash flecks & tiny charred embers (replaces square blocks).
        FRandomStream Flecks(5541);
        for(int32 J=0;J<28;++J)
        {
            const double T=J*2.39996;
            const double R=.45+Flecks.FRand()*3.85;
            const FVector P=Bowl+FVector(.29+R*FMath::Cos(T),R*FMath::Sin(T),.808);
            const double W=.11+Flecks.FRand()*.22;
            const double H=.05+Flecks.FRand()*.09;
            (J%4==0 ? Ink : Ash).Bead(P,W,H);
        }
        // Subtle settled soft ash mound beside the spent filter tip.
        Ash.Bead(Bowl+FVector(.35,.22,.82),.95,.24);
        Ash.Bead(Bowl+FVector(.82,-.18,.81),.62,.17);
        Ash.Bead(Bowl+FVector(-.15,.55,.81),.54,.15);
        Ink.Bead(Bowl+FVector(.52,.04,.85),.34,.11);
        // One spent, cold filter in the bottom of the tray.
        const FVector Stub=Bowl+FVector(-1.5,-1.25,1.21);
        const FVector Along(.62,.785,0.);
        Cork.Tube({Stub,Stub+Along*1.82},.397,FVector::UpVector,12);
        Paper.Tube({Stub-Along*.06,Stub+Along*.05},.403,FVector::UpVector,12);
        Ash.Tube({Stub+Along*1.77,Stub+Along*2.44},.394,FVector::UpVector,12);
        Ash.Bead(Stub+Along*2.39,.386,.36);
        Paper.Bead(Stub,.397,.385);
        const int32 P0=Paper.Points.Num(),I0=Ink.Points.Num(),C0=Cork.Points.Num();
        // Open paper sleeve. Keep the exposed foil and torn edge separate
        // from the matte card so highlights survive a change of weather.
        Paper.Housing({.64,0.,1.34},{7.14,5.56,2.68},.14);
        Ink.Housing({2.78,0.,2.69},{2.91,5.53,.055},.075);
        Ink.Block({1.12,0.,2.698},{.09,5.49,.048});
        for(int32 J=0;J<6;++J)
            Ink.Block({-.39,J*.41-1.18,2.692},{1.39-.12*(J%4),.14,.045});
        Foil.Block({-3.04,0.,.074},{2.07,5.23,.14});
        for(double S:{-1.,1.}) Paper.Block({-3.55,2.69*S,.78},{1.45,.14,1.55});
        for(int32 J=0;J<6;++J)
        {
            const double Y=(J-2.5)*.81;
            const double X=-4.12-.21*FMath::Sin(2.*J);
            const FVector End(X,Y,.54);
            Cork.Tube({End,{-2.86,Y,.54}},.386,FVector::UpVector,12);
            Paper.Bead(End,.35,.349);
            if(J==2 || J==5) continue;
            Cork.Tube({{X+.23,Y,1.31},{-2.86,Y,1.31}},.39,FVector::UpVector,12);
            Paper.Bead({X+.23,Y,1.31},.359,.35);
        }
        // Soft creased inner foil lip (replaces sharp rectangular stair-steps).
        for(int32 J=0;J<9;++J)
        {
            const double Y=J*.57-2.28;
            Foil.Housing({-3.22+.16*FMath::Sin(J*1.3),Y,1.76+.045*FMath::Cos(2.*J)},{.94,.62,.12},.045);
        }
        const FVector Pack(305.,413.5,100.);
        const FRotator Angle(0.,13.,0.);
        Paper.Pose(P0,Pack,Angle);
        Ink.Pose(I0,Pack,Angle);
        Foil.Pose(0,Pack,Angle);
        Cork.Pose(C0,Pack,Angle);
        // Rounded lighter barrel, metal shroud, thumb wheel and gas button.
        const int32 BodyBegin=Cork.Points.Num(),CapBegin=Foil.Points.Num(),WheelBegin=Ink.Points.Num();
        Cork.Housing({-.65,0.,.73},{5.77,2.05,1.46},.66);
        Ink.Housing({2.24,0.,.73},{.63,2.12,1.53},.18);
        Foil.Housing({3.01,.32,.78},{1.48,1.46,1.51},.24);
        Ink.Tube({{3.27,-.4,.32},{3.27,-.4,1.53}},.48,FVector::RightVector,14);
        Ink.Block({3.22,.41,1.543},{.56,.39,.031});
        Foil.Block({2.68,-.86,.89},{.54,.67,.77});
        const FVector Lighter(297.,405.9,100.);
        const FRotator Tilt(0.,-13.,0.);
        Cork.Pose(BodyBegin,Lighter,Tilt);
        Ink.Pose(WheelBegin,Lighter,Tilt);
        Foil.Pose(CapBegin,Lighter,Tilt);
        auto* Root=Owner->GetRootComponent();
        Ceramic.Mount(Owner,Root,Paint,{.048f,.093f,.101f},.218f,.11f,true,true);
        Ash.Mount(Owner,Root,Paint,{.193f,.181f,.169f},.93f,.89f,true);
        Paper.Mount(Owner,Root,Paint,{.69f,.637f,.506f},.7f,.46f,true,true);
        Ink.Mount(Owner,Root,Paint,{.022f,.04f,.049f},.59f,.21f,true);
        Foil.Mount(Owner,Root,Paint,{.58f,.56f,.49f},.32f,.48f,true,false,1.f);
        Cork.Mount(Owner,Root,Paint,{.5f,.187f,.049f},.63f,.53f,true,true);
    }
}
