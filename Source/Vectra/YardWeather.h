#pragma once

#include "CoreMinimal.h"
#include "WorldClock.h"
#include "KitchenGeometry.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace Vectra::Yard
{
    using FBatch = UInstancedStaticMeshComponent;

    // Keep the quick gust and the slower lull on the same clock and phases
    // as the exterior paths in EnvironmentalAudio.cpp.
    inline double BreezeAt(double T)
    {
        return .5+.25*FMath::Sin(.29*T)+.15*FMath::Sin(.101*T+.8)+.10*FMath::Sin(.53*T+2.);
    }
    inline double GustAt(double T)
    {
        return FMath::Sin(.97*T)+.38*FMath::Sin(2.4*T);
    }

    // Small moving details and distant lights do not need collision, shadows,
    // ray tracing or a place in the distance field.
    struct FPalette
    {
        AActor* Owner;
        UStaticMesh *Cube,*Cylinder,*Sphere;
        UMaterialInterface* Paint;

        FBatch* Create(UStaticMesh* Mesh,FLinearColor Color,float Glow=0.f) const
        {
            auto* Part=NewObject<FBatch>(Owner);
            Part->SetupAttachment(Owner->GetRootComponent());
            Part->SetMobility(EComponentMobility::Movable);
            Part->SetStaticMesh(Mesh);
            Part->SetLightingChannels(false,false,true);
            Part->SetCanEverAffectNavigation(false);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetCastShadow(false);
            Part->SetAffectDistanceFieldLighting(false);
            Part->SetAffectDynamicIndirectLighting(false);
            Part->SetVisibleInRayTracing(false);
            auto* M=UMaterialInstanceDynamic::Create(Paint,Part);
            M->SetVectorParameterValue(TEXT("Color"),Color);
            M->SetScalarParameterValue(TEXT("Roughness"),.82f);
            M->SetScalarParameterValue(TEXT("Emission"),Glow);
            Part->SetMaterial(0,M);
            Part->SetVisibility(false);
            return Part;
        }
    };

    struct FWeather
    {
        FBatch* Streaks[3]{};
        bool FrozenShower=false;
        FBatch *Stars=nullptr, *Moon=nullptr, *Seas=nullptr, *Rain=nullptr, *Snow=nullptr;
        UProceduralMeshComponent* Pools=nullptr;
        UMaterialInstanceDynamic *Water=nullptr,*Asphalt=nullptr;
        float LastDepth=-1.f,LastShower=-1.f;
        int LastTier=-1;
        TArray<FTransform> Drops;
        struct FColumn { FVector Ground; double Speed, Phase, Width; bool Soft; };
        TArray<FColumn> Columns;
        int64 LastRain=-1;
        TArray<FTransform> Flakes;
        int64 LastSnow=-1;
        int32 ActiveFlakes=0;
        static constexpr int32 Segments=10, Hits=12, Falling=1060-Hits*Segments;
        // A few of the rain columns land in depressions in full view of the
        // player. Their last fraction of travel drives the surface response.
        struct FContact { FVector Point; double Depth; };
        TArray<FContact> Contacts;
        float LastGlow=-1.f;

        // Water collects in local depressions on the exposed apron and by
        // the drain. Keep the court lines, gate, soil and grout joints clear.
        // A single shallow mesh rises through the paving as the surface wets.
        void BuildPools(const FPalette& Art)
        {
            KitchenGeometry::FShape Concrete,Lane;
            auto Pool=[&](FVector P,double X,double Y,double Bearing,double Depth)
            {
                auto& Surface=P.Z==-15. ? Lane : Concrete;
                if(Depth>=.145)
                {
                    Contacts.Add({P,Depth});
                    if(X>55. && Depth>.185)
                        Contacts.Add({P+FRotator(0.,Bearing,0.).RotateVector({X*.25,-Y*.18,0.}),Depth*.92});
                }
                constexpr int32 Sides=64;
                const FRotator Turn(0.,Bearing,0.);
                const double Seed=P.X*.17+P.Y*.33;
                const int32 Base=Surface.Points.Num();
                auto Add=[&](FVector Offset,double Rim)
                {
                    Surface.Points.Add(P+Offset);
                    // A small meniscus catches grazing light. The film
                    // retains the substrate's world-aligned texture below.
                    const double Roll=FMath::Sin(.27*Offset.X+.42*Offset.Y+Seed);
                    const double Wave=FMath::Cos(.36*Offset.X-.21*Offset.Y-Seed);
                    const FVector N=(FVector(.016*Roll,.013*Wave,1.)+Offset.GetSafeNormal2D()*Rim).GetSafeNormal();
                    Surface.Normals.Add(N);
                    Surface.UV.Emplace(Offset.X/35.,Offset.Y/35.);
                    Surface.Tangents.Emplace(FVector::VectorPlaneProject(FVector::ForwardVector,N).GetSafeNormal(),false);
                };
                Add({0.,0.,Depth},0.);
                for(int32 Ring=0;Ring<4;++Ring)
                for(int32 J=0;J<Sides;++J)
                {
                    const double A=J*(2.*UE_DOUBLE_PI/Sides);
                    const double Edge=.84+.105*FMath::Sin(3.*A+Seed)+.09*FMath::Cos(5.*A-Seed)
                        +.052*FMath::Sin(7.*A+Seed)+.027*FMath::Cos(11.*A+Seed);
                    const double R=Edge*(Ring==0 ? .40 : Ring==1 ? .78 : Ring==2 ? .935 : 1.);
                    const double Z=Ring==0 ? .93*Depth : Ring==1 ? .68*Depth : Ring==2 ? .32*Depth : -.09;
                    Add(Turn.RotateVector({X*R*FMath::Cos(A),Y*R*FMath::Sin(A),Z}),
                        Ring==3 ? .125 : Ring==2 ? .059 : .005);
                    const int32 I=Base+1+Sides*Ring+J;
                    const int32 Next=J+1==Sides ? I-J : I+1;
                    if(Ring==0) Surface.Indices.Append({Base,Next,I});
                    else Surface.Indices.Append({I-Sides,Next,I, I-Sides,Next-Sides,Next});
                }
            };
            Pool({598.,87.,-14.},67.,27.,84.,.21);
            Pool({627.,166.,-14.},18.,10.,39.,.12);
            Pool({562.,-80.,-14.},61.,26.,-16.,.18);
            Pool({507.,-124.,-14.},17.,8.,-45.,.096);
            Pool({387.,498.,-14.},42.,18.,79.,.2);
            Pool({394.,673.,-14.},25.,12.,-5.,.155);
            Pool({383.,652.,-14.},9.,6.,-25.,.105);
            Pool({704.,79.,-15.},78.,28.,96.,.21);
            Pool({739.,166.,-15.},25.,14.,54.,.14);
            Pool({858.,-27.,-15.},85.,32.,16.,.19);
            Pool({513.,360.,-13.},47.,20.,-17.,.19);
            Pool({474.,401.,-13.},12.,8.,21.,.13);
            Pool({246.,351.,.075},20.,11.,27.,.148);
            Pool({295.,453.,.075},16.,12.,64.,.18);
            Pool({296.,606.,.075},18.,11.,-32.,.21);
            Pool({245.,657.,.075},15.,9.,71.,.133);
            Pools=NewObject<UProceduralMeshComponent>(Art.Owner);
            Pools->SetupAttachment(Art.Owner->GetRootComponent());
            Pools->SetMobility(EComponentMobility::Movable);
            Pools->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Pools->SetCanEverAffectNavigation(false);
            Pools->SetLightingChannels(false,false,true);
            Pools->SetCastShadow(false);
            Pools->SetVisibleInRayTracing(false);
            Pools->SetAffectDistanceFieldLighting(false);
            auto Film=[&](int32 Section,const KitchenGeometry::FShape& Shape,FLinearColor Tone,float Slot)
            {
                auto* M=UMaterialInstanceDynamic::Create(Art.Paint,Pools);
                M->SetVectorParameterValue(TEXT("Color"),Tone);
                M->SetScalarParameterValue(TEXT("World"),1.f);
                M->SetScalarParameterValue(TEXT("SurfaceSlot"),Slot);
                Pools->SetMaterial(Section,M);
                Pools->CreateMeshSection(Section,Shape.Points,Shape.Indices,Shape.Normals,
                    Shape.UV,TArray<FColor>(),Shape.Tangents,false);
                return M;
            };
            Water=Film(0,Concrete,{.101f,.102f,.094f},3.f);
            Asphalt=Film(1,Lane,{.032f,.036f,.039f},5.f);
            Pools->SetVisibility(false);
            Pools->RegisterComponent();
        }

        void WetSpots(float Damp,float ShowerAmount,int Tier)
        {
            if(FMath::Abs(LastDepth-Damp)<.002f && FMath::Abs(LastShower-ShowerAmount)<.005f &&
                LastTier==Tier && (Damp>.24f)==Pools->IsVisible()) return;
            LastDepth=Damp;
            LastShower=ShowerAmount;
            LastTier=Tier;
            const bool Showing=Damp>.24f;
            if(Pools->IsVisible()!=Showing) Pools->SetVisibility(Showing);
            if(!Showing) return;
            Pools->SetRelativeLocation({0.,0.,-.22*(1.-FMath::SmoothStep(.2,1.,double(Damp)))});
            for(auto* Film:{Water,Asphalt})
            {
                Film->SetScalarParameterValue(TEXT("DetailTier"),Tier>0 ? 1.f : 0.f);
                Film->SetScalarParameterValue(TEXT("Roughness"),(Tier>=3 ? .265f : .47f)+.073f*ShowerAmount);
                Film->SetScalarParameterValue(TEXT("MinRoughness"),(Tier>=3 ? .084f : .25f)+.041f*ShowerAmount);
                Film->SetScalarParameterValue(TEXT("Moisture"),Tier>=3 ? .96f : .62f);
            }
        }

        void Build(const FPalette& Art)
        {
            BuildPools(Art);
            FRandomStream Seeds(14091);
            Stars=Art.Create(Art.Cube,{.67f,.81f,1.f},.8f);
            // Equal-area sampling over the upper hemisphere. A few brighter
            // stars and many faint ones sit behind the farthest hills.
            for(int I=0;I<720;++I)
            {
                const double Z=Seeds.FRandRange(.064f,.999f);
                const double Radius=FMath::Sqrt(1.-Z*Z);
                const double A=Seeds.FRand()*2.*UE_DOUBLE_PI;
                const double Size=Seeds.FRandRange(.24f,.53f)+(I%9==0 ? .28 : 0.);
                const FVector P=FVector(Radius*FMath::Cos(A),Radius*FMath::Sin(A),Z)*42000.;
                Stars->AddInstance(FTransform(FQuat::Identity,P,FVector(Size)));
            }
            Stars->RegisterComponent();
            Moon=Art.Create(Art.Cylinder,{.85f,.88f,.94f},1.2f);
            Seas=Art.Create(Art.Cylinder,{.5f,.57f,.64f},.86f);
            // Local -X faces the yard. Keep the maria coplanar with the disk
            // apart from the few centimetres needed to avoid depth fighting.
            const FRotator Disc(90.,0.,0.);
            Moon->AddInstance(FTransform(Disc,FVector::ZeroVector,{13.2,13.2,.15}));
            for(FVector Spot:{FVector(-228,-155,393),FVector(-92,-229,177),FVector(150,-209,247),
                FVector(311,-96,176),FVector(402,-227,73),FVector(-387,77,132),FVector(-173,313,111)})
                Seas->AddInstance(FTransform(Disc,{-11.,Spot.X,Spot.Y},{Spot.Z*.008,Spot.Z*.01,.05}));
            Moon->RegisterComponent();
            Seas->RegisterComponent();

            // A short tapered trail, modelled along local X, follows each head.
            // Move the parent only. The seven instances remain immutable.
            for(auto& Tail:Streaks)
            {
                Tail=Art.Create(Art.Cube,{.65f,.84f,1.f},2.4f);
                for(int I=0;I<6;++I)
                {
                    const double Width=.32-.048*I;
                    Tail->AddInstance(FTransform(FQuat::Identity,{-118.-I*234.,0.,0.},{2.38,Width,Width}));
                }
                Tail->AddInstance(FTransform(FQuat::Identity,FVector::ZeroVector,FVector(.55)));
                Tail->RegisterComponent();
            }

            Rain=Art.Create(Art.Cube,{.42f,.525f,.605f},.33f);
            CastChecked<UMaterialInstanceDynamic>(Rain->GetMaterial(0))->SetScalarParameterValue(TEXT("Roughness"),.29f);
            // Confine the rain to the outdoor volumes. Leave space under the
            // living-room awning and outside both windows, even in a crosswind.
            for(int I=0;I<Falling;++I)
            {
                const bool Garden=I<185;
                const bool Patio=I>=185 && I<385;
                const double X=Garden ? Seeds.FRandRange(-800.f,43.f) :
                    Patio ? Seeds.FRandRange(96.f,310.f) : Seeds.FRandRange(185.f,1320.f);
                const double Y=Garden ? Seeds.FRandRange(765.f,1650.f) :
                    Patio ? Seeds.FRandRange(314.f,723.f) : Seeds.FRandRange(-776.f,765.f);
                const bool Deck=X<322. && Y>275. && Y<735.;
                const bool Court=X>422. && X<1158. && Y>290. && Y<796.;
                // Resolve the principal exposed surfaces in WorkshopYard
                // once. A soil splash used to start below the flower bed and
                // rain passed straight through the garden bench and steps.
                const bool Slab=X<662. || (X>=1058. && (X<1256. ? Y>=-206. : Y>=0.));
                const bool Bed=(X>=335. && X<=410. && Y>=-415. && Y<=400.) ||
                    (X>410. && X<=474. && Y>=-303. && Y<=-167.);
                const bool Stone=Garden && ((X>=-690. && X<=2. && Y>=959.5 && Y<=1050.5) ||
                    (X>=-74.5 && X<=16.5 && Y<=958.5));
                const bool Seat=Garden && X>=-319. && X<=-155. && Y>=1077. && Y<=1120.;
                const bool Step=X>322. && X<352. && Y>556. && Y<676.;
                const double Floor=Seat ? 32.5 : Stone ? -11. : Step ? -7. : Deck ? .075 :
                    Court || Bed ? -13. : Garden || !Slab ? -15. : -14.;
                const bool Pool=I<Hits && Contacts.IsValidIndex(I);
                const FVector Ground=Pool ? Contacts[I].Point : FVector(X,Y,Floor);
                const bool Soft=!Pool && (Bed || (Garden && !Stone && !Seat));
                Columns.Add(FColumn{Ground,Seeds.FRandRange(.96f,1.44f),Seeds.FRand(),Seeds.FRandRange(.19f,.36f),Soft});
                Drops.Emplace(FQuat::Identity,FVector(X,Y,-150.),FVector(.001));
            }
            // Reuse 120 of the original 1060 streaks as short ripple arcs.
            for(int32 I=0;I<Hits*Segments;++I)
                Drops.Emplace(FQuat::Identity,FVector(0.,0.,-150.),FVector(.001));
            Rain->AddInstances(Drops,false,false,false);
            Rain->RegisterComponent();

            // Share the outdoor columns, never the rain transforms or ripple
            // sections. Allocate instances only when the first flurry arrives.
            Snow=Art.Create(Art.Cube,{.84f,.91f,1.f},.27f);
            Snow->ComponentTags.Add(TEXT("YardSnow"));
            Snow->RegisterComponent();
        }

        void ShootingStars(const FInWorldTime& Time,bool Still)
        {
            const bool On=Meteors(Time);
            if(!On || (Still && FrozenShower))
            {
                if(!On && Streaks[0]->IsVisible()) for(auto* Tail:Streaks) Tail->SetVisibility(false);
                if(!On) FrozenShower=false;
                return;
            }
            FrozenShower=Still;
            for(int I=0;I<3;++I)
            {
                auto* Tail=Streaks[I];
                const double Phase=MeteorPhase(Time,I,Still);
                const FVector Start(20300.,-14200.+I*8100.,21300.+I*1100.);
                const FVector Flight(0.,-10100.-900.*I,-15800.);
                const double Scale=Still ? 1. : FMath::SmoothStep(0.,.13,Phase)*(1.-FMath::SmoothStep(.78,1.,Phase));
                Tail->SetRelativeTransform(FTransform(Flight.Rotation(),Start+Flight*Phase,FVector(FMath::Max(.001,Scale))));
                if(!Tail->IsVisible()) Tail->SetVisibility(true);
            }
        }

        void NightSky(double Yaw,double Height,float Amount)
        {
            const bool Visible=Amount>.06f;
            if(Stars->IsVisible()!=Visible)
                for(auto* Part:{Stars,Moon,Seas}) Part->SetVisibility(Visible);
            if(!Visible) return;
            Stars->SetRelativeRotation(FRotator(0,Yaw,0));
            const FRotator Tilt(FMath::Max(4.,Height),Yaw,0);
            for(auto* Disc:{Moon,Seas})
                Disc->SetRelativeLocationAndRotation(Tilt.Vector()*32500.,Tilt);
            if(FMath::Abs(LastGlow-Amount)<.002f) return;
            LastGlow=Amount;
            auto Glow=[](FBatch* Part,float Brightness){
                CastChecked<UMaterialInstanceDynamic>(Part->GetMaterial(0))->SetScalarParameterValue(TEXT("Emission"),Brightness);
            };
            Glow(Stars,.8f*Amount);
            Glow(Moon,1.2f*Amount);
            Glow(Seas,.86f*Amount);
        }

        void Snowfall(const FInWorldTime& Time,bool ReducedMotion,bool FullDetail)
        {
            if(Time.Snow<=.02f || Time.Rain>.02f)
            {
                if(Snow->IsVisible()) Snow->SetVisibility(false);
                LastSnow=-1;
                return;
            }
            const int64 Frame=int64(Time.Seconds*50.);
            if(Frame==LastSnow) return;
            LastSnow=Frame;
            const float Density=FMath::Clamp(Time.Snow,0.f,1.f)*(ReducedMotion ? .52f : 1.f)*(FullDetail ? 1.f : .65f);
            const int32 Count=FMath::RoundToInt(Falling*Density);
            const FTransform BelowGround(FQuat::Identity,FVector(0.,0.,-150.),FVector(.001));
            if(Flakes.IsEmpty()) Flakes.Init(BelowGround,Falling);
            for(int32 I=Count;I<ActiveFlakes;++I) Flakes[I]=BelowGround;
            ActiveFlakes=Count;

            // A common breeze carries the plume across the court. Each flake
            // falls at its own terminal speed and turns slowly in the air.
            const double T=Time.Seconds;
            const double Drift=(.65+.35*BreezeAt(T))*(ReducedMotion ? .45 : 1.);
            const double Gust=ReducedMotion ? 0. : GustAt(T);
            for(int32 I=0;I<Count;++I)
            {
                // Interleave garden, patio and street even during light snow.
                const FColumn& C=Columns[(I*67)%Falling];
                const double H=560.*(1.-FMath::Frac(C.Phase+T*C.Speed*(ReducedMotion ? .086 : .126)));
                double Sine,Cosine;
                FMath::SinCos(&Sine,&Cosine,C.Phase*2.*UE_DOUBLE_PI+T*(.72+C.Width*2.));
                // Keep the near patio clear of the slider (X >= 96 - 7).
                // Behind the apartment, limit the drift toward the back
                // window even at the top of the 560 cm fall (Y >= 730).
                const bool Garden=C.Ground.X<75.;
                const FVector Offset(Drift*(.15*H+7.*Cosine),
                    Drift*((Garden ? -.04 : -.12)*H+8.*Sine+2.*Gust),H);
                const double Edge=FMath::Clamp(FMath::Min(H,560.-H)/18.,.04,1.);
                const double Width=C.Width*3.1*Edge;
                const FQuat Tilt(FVector(Cosine,Sine,0.),ReducedMotion ? .65 : .78+.51*Sine);
                Flakes[I]=FTransform(Tilt,C.Ground+Offset,FVector(Width,.82*Width,.41*Width)*.01);
            }
            if(!Snow->GetInstanceCount()) Snow->AddInstances(Flakes,false,false,false);
            else Snow->BatchUpdateInstancesTransforms(0,Flakes,false,false,true);
            Snow->MarkRenderInstancesDirty();
            if(!Snow->IsVisible()) Snow->SetVisibility(true);
        }

        void Shower(const FInWorldTime& Time,bool ReducedMotion,bool ShowRings)
        {
            const bool Visible=Time.Rain>.02f;
            if(Rain->IsVisible()!=Visible) Rain->SetVisibility(Visible);
            const int64 Frame=int64(Time.Seconds*50.);
            if(!Visible) { LastRain=-1; return; }
            if(Frame==LastRain) return;
            LastRain=Frame;
            const int32 Count=FMath::RoundToInt(Columns.Num()*Time.Rain*(ReducedMotion ? .58f : 1.f));
            // Shared gusts give nearby streaks one consistent direction. Use
            // real seconds so slowing the calendar does not slow the drops.
            const double Gust=GustAt(Time.Seconds);
            const double Drift=.74+.48*BreezeAt(Time.Seconds);
            const FVector Slope((.073+.018*Gust)*Drift,(-.112-.023*Gust)*Drift,1.);
            const FQuat Tilt=FQuat::FindBetweenNormals(FVector::UpVector,Slope.GetSafeNormal());
            for(int32 I=Falling;I<Drops.Num();++I)
                Drops[I].SetTranslation({0.,0.,-150.});
            const double Sink=.22*(1.-FMath::SmoothStep(.2,1.,double(Time.Damp)));
            for(int32 I=0; I<Columns.Num(); ++I)
            {
                // Interleave distant and near drops throughout the shower.
                const FColumn& C=Columns[I];
                if((I*67)%Columns.Num()>=Count)
                {
                    Drops[I].SetTranslation({C.Ground.X,C.Ground.Y,-150.});
                    continue;
                }
                const double U=FMath::Frac(C.Phase+Time.Seconds*C.Speed);
                // Reuse each streak for a short rebound instead of spawning
                // a separate splash system. The drop never crosses the paving.
                constexpr double Impact=.865;
                if(U>=Impact)
                {
                    // Soil catches most of the drop. Shorten both the
                    // ballistic flight and the travel along the surface.
                    const double Bounce=C.Soft ? .42 : 1.;
                    const double Life=(U-Impact)/((1.-Impact)*Bounce);
                    if(Life>=1. || ReducedMotion)
                    {
                        Drops[I].SetTranslation({C.Ground.X,C.Ground.Y,-150.});
                        continue;
                    }
                    if(I<Hits && ShowRings && !ReducedMotion && LastTier>=2 && Contacts.IsValidIndex(I) &&
                        Contacts[I].Depth-Sink>.048)
                    {
                        const double Radius=.44+(3.4+.9*C.Speed)*Life;
                        const double Width=.25*(1.-Life);
                        const double Waterline=Contacts[I].Depth-Sink+.038;
                        for(int32 J=0;J<Segments;++J)
                        {
                            const double A=2.*UE_DOUBLE_PI*J/Segments;
                            const FVector P=C.Ground+FVector(Radius*FMath::Cos(A),Radius*FMath::Sin(A),Waterline);
                            Drops[Falling+I*Segments+J]=FTransform(FQuat(FVector::UpVector,A),P,
                                FVector(Width,Radius*.632,Width*.49)*.01);
                        }
                    }
                    const double Rise=490.5*FMath::Square((1.-Impact)*Bounce/C.Speed)*Life*(1.-Life);
                    const double Side=I%2 ? -1. : 1.;
                    const FVector Offset(2.1*Side*Life*Bounce,-1.5*Life*Bounce,.24+Rise);
                    const double Width=C.Width*2.45*(1.-.76*Life);
                    Drops[I]=FTransform(FQuat::Identity,C.Ground+Offset,FVector(Width,Width,Width*1.15)*.01);
                    continue;
                }
                const double H=(1.-U/Impact)*560.;
                const double Length=FMath::Min(H*1.7,(ReducedMotion ? 7. : 7.+5.*Time.Rain)*C.Speed);
                Drops[I]=FTransform(Tilt,C.Ground+Slope*H,FVector(C.Width,C.Width,FMath::Max(.1,Length))*.01);
            }
            Rain->BatchUpdateInstancesTransforms(0,Drops,false,false,true);
            Rain->MarkRenderInstancesDirty();
        }
    };
}
