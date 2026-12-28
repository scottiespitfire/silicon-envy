#pragma once

#include "StreetClock48.h"
#include "YardWildlife.h"
#include "Components/SpotLightComponent.h"

namespace Vectra::Yard
{
    struct FStreetLife48
    {
        struct FCar
        {
            USceneComponent* Root=nullptr;
            UMaterialInstanceDynamic *Enamel=nullptr,*Head=nullptr,*Tail=nullptr;
            void Build(const FPalette& Art,bool Hatch)
            {
                KitchenGeometry::FBuilder Maker{Art.Owner,Art.Paint,nullptr};
                Root=Maker.Group(FVector::ZeroVector);
                KitchenGeometry::FShape Shell,Glass,Trim,Rubber,Lamps,Rear;
                const double Back=Hatch ? -178. : -213.;
                const double Post=Hatch ? -124. : -86.;
                const double Height=Hatch ? 150. : 139.;
                Shell.Housing({(Back+190.)*.5,0,62},{190.-Back,163.,46},22.);
                Shell.Housing({(Back+190.)*.5,0,36},{190.-Back,143.,39},12.);
                Shell.Housing({(Post+28.)*.5,0,Height},{28.-Post,131.,10},9.);
                Shell.Housing({(Back+190.)*.5,0,85},{178.-Back,154.,9},8.);
                // Taper the dark greenhouse in both directions. Share the
                // base of the windshield with the hood and the painted posts.
                const double Heel=Hatch ? Back+14. : Back+57.;
                for(int R=0;R<2;++R)
                {
                    const double X=R ? 27. : 107.;
                    const double Y=R ? 64. : 76.;
                    const double Z=R ? Height : 86.;
                    const double TailX=R ? Post : Heel;
                    const FVector Ring[]={{X,-Y,Z},{X,Y,Z},{TailX,Y,Z},{TailX,-Y,Z}};
                    for(int J=0;J<4;++J)
                    {
                        const FVector Edge=(Ring[(J+1)%4]-Ring[J]).GetSafeNormal();
                        const FVector N=((Edge^FVector::UpVector)+FVector(0,0,J%2 ? .21 : .74)).GetSafeNormal();
                        Glass.Vertex(Ring[J],N,Edge,1,1,0);
                        Glass.Vertex(Ring[(J+1)%4],N,Edge,1,1,0);
                        if(R)
                        {
                            const int32 K=Glass.Points.Num()-1;
                            Glass.Indices.Append({K-9,K-1,K-8,K-8,K-1,K});
                        }
                    }
                }
                for(double Sign:{-1.,1.})
                {
                    for(auto Pair:{FVector2D(109.,28.),FVector2D(-24.,-24.),FVector2D(Heel,Post)})
                        Shell.Tube({{Pair.X,Sign*76.,86.},{Pair.Y,Sign*64.,Height}},Pair.X< -100. ? 6. : 3.);
                    Trim.Tube({{Heel,Sign*77.,87.},{110.,Sign*77.,87.}},1.5);
                    Shell.Housing({80,Sign*86.,94},{15,19,10},4.);
                    for(double X:{-105.,-7.}) Trim.Housing({X,Sign*81.6,74},{17,2,3},.9);
                    for(double X:{-112.,116.})
                    {
                        const FVector Hub(X,Sign*76.,31.);
                        auto Wheel=[&](KitchenGeometry::FShape& Surface,double R,double W,double Offset)
                        {
                            const int32 Base=Surface.Points.Num();
                            Surface.Revolve({},{{0.,-W},{R-2.,-W},{R,-W+2.},{R,W-2.},{R-2.,W},{0.,W}},20);
                            for(int32 I=Base;I<Surface.Points.Num();++I)
                            {
                                const FRotator Roll(0.,0.,90.);
                                Surface.Points[I]=Hub+FVector(0,Sign*Offset,0)+Roll.RotateVector(Surface.Points[I]);
                                Surface.Normals[I]=Roll.RotateVector(Surface.Normals[I]);
                                Surface.Tangents[I]=FProcMeshTangent(Roll.RotateVector(Surface.Tangents[I].TangentX),false);
                            }
                        };
                        Wheel(Rubber,31.,10.,0.);
                        Wheel(Trim,19.,3.,9.);
                        Wheel(Rubber,10.,2.,11.);
                        Wheel(Trim,6.,2.,12.);
                        TArray<FVector> Arch;
                        for(int I=0;I<=12;++I)
                        {
                            const double A=I*UE_DOUBLE_PI/12.;
                            Arch.Add({X+33.*FMath::Cos(A),Sign*81.,31.+33.*FMath::Sin(A)});
                        }
                        Rubber.Tube(Arch,2.3,FVector::RightVector);
                    }
                    Lamps.Housing({187.,Sign*58.,69.},{10,37,13},4.);
                    Rear.Housing({Back+3.,Sign*58.,71.},{10,34,15},4.);
                }
                Rubber.Housing({190,0,48},{6,88,17},2.);
                Trim.Housing({194,0,49},{3,40,11},1.);
                Trim.Housing({Back-1.,0,55},{3,42,12},1.);
                for(double Z:{59.,64.,69.}) Trim.Housing({191,0,Z},{3,61,1.9},.8);
                Enamel=Maker.Finish({.24f,.13f,.085f},.28f,.43f);
                Head=Maker.Finish({.94f,.82f,.6f},.22f);
                Tail=Maker.Finish({.66f,.027f,.011f},.27f);
                auto CarSurface=[&](const KitchenGeometry::FShape& Shape,UMaterialInterface* Material)
                {
                    auto* Mesh=Maker.Skin(Root,Material,Shape);
                    Mesh->SetLightingChannels(false,false,true);
                    Mesh->SetAffectDistanceFieldLighting(false);
                    Mesh->SetVisibleInRayTracing(false);
                };
                CarSurface(Shell,Enamel);
                CarSurface(Glass,Maker.Finish({.029f,.054f,.071f},.15f,.34f));
                CarSurface(Rubber,Maker.Finish({.015f,.013f,.012f},.87f));
                CarSurface(Trim,Maker.Finish({.31f,.32f,.33f},.33f,.74f));
                CarSurface(Lamps,Head);
                CarSurface(Rear,Tail);
                Root->SetVisibility(false,true);
            }
        };

        FCar Cars[2];
        FCoat Jacket,Jeans,Skin,Hair,Collar,Wire;
        USpotLightComponent *Beam=nullptr,*Sweep=nullptr;
        double Last=-1.;
        bool Still=false;
        int Current=-1;
        void Build(const FPalette& Art)
        {
            Cars[0].Build(Art,true);
            Cars[1].Build(Art,false);
            auto Spot=[&](bool Interior)
            {
                auto* Lamp=NewObject<USpotLightComponent>(Art.Owner);
                Lamp->SetupAttachment(Art.Owner->GetRootComponent());
                Lamp->SetMobility(EComponentMobility::Movable);
                Lamp->SetLightingChannels(false,Interior,!Interior);
                Lamp->SetCastShadows(false);
                Lamp->bUseInverseSquaredFalloff=false;
                Lamp->SetLightFalloffExponent(2.f);
                Lamp->SetInnerConeAngle(11.f);
                Lamp->SetOuterConeAngle(Interior ? 37.f : 31.f);
                Lamp->SetAttenuationRadius(Interior ? 610.f : 790.f);
                Lamp->SetLightColor({1.f,.83f,.55f});
                Lamp->SetIntensity(0.f);
                Lamp->SetIndirectLightingIntensity(0.f);
                Lamp->RegisterComponent();
                return Lamp;
            };
            Beam=Spot(false);
            Sweep=Spot(true);
            Jacket.Mesh=Art.Create(Art.Sphere,{.63f,.22f,.049f});
            Jeans.Mesh=Art.Create(Art.Sphere,{.041f,.066f,.084f});
            Skin.Mesh=Art.Create(Art.Sphere,{.51f,.284f,.147f});
            Hair.Mesh=Art.Create(Art.Sphere,{.034f,.022f,.018f});
            Collar.Mesh=Art.Create(Art.Sphere,{.654f,.527f,.335f});
            Wire.Mesh=Art.Create(Art.Cube,{.034f,.028f,.022f});
            Jacket.Surface(.24f,.81f,.36f);
            Jeans.Surface(.28f,.88f,.26f);
            Skin.Surface(0.f,.64f,.12f);
            Hair.Surface(.18f,.74f,.25f);
        }

        void Traffic(const Street::FPass& Trip,float Lamps,bool Full)
        {
            const int Choice=Trip.Kind==Street::FPass::None ? -1 : Trip.Kind==Street::FPass::Hatchback ? 0 : 1;
            if(Current!=Choice)
            {
                if(Current>=0) Cars[Current].Root->SetVisibility(false,true);
                Current=Choice;
                if(Current<0)
                {
                    Beam->SetIntensity(0.f);
                    Sweep->SetIntensity(0.f);
                    return;
                }
                Cars[Current].Root->SetVisibility(true,true);
            }
            if(Choice<0) return;
            auto& Car=Cars[Choice];
            const FLinearColor Colors[]={{.033f,.147f,.173f},{.397f,.062f,.036f},{.34f,.361f,.333f},
                {.054f,.075f,.11f},{.284f,.162f,.035f}};
            Car.Enamel->SetVectorParameterValue(TEXT("Color"),Colors[Trip.Style]);
            Car.Head->SetScalarParameterValue(TEXT("Emission"),.045f+3.2f*Lamps);
            Car.Tail->SetScalarParameterValue(TEXT("Emission"),.08f+2.f*Lamps);
            const auto Lane=Street::Lane(Trip.X,false);
            const FRotator Facing(0.,FMath::RadiansToDegrees(Lane.Heading)+(Trip.Direction<0. ? 180. : 0.),0.);
            const FVector P(Lane.X,Lane.Y,Lane.Height);
            Car.Root->SetRelativeLocationAndRotation(P,Facing);
            Beam->SetIntensity(Full ? Lamps*4.1f : 0.f);
            if(Full && Lamps>0.f)
                Beam->SetRelativeLocationAndRotation(P+Facing.RotateVector({194.,0.,69.}),FRotator(-8.,Facing.Yaw,0.));
            // Light reflected from the bend travels across the room on the
            // aperture channel. Keep the beam off the product lighting.
            const double U=Trip.Direction<0. ? (1840.-Lane.X)/1520. : (Lane.X-30.)/1230.;
            const double Lit=Street::Ramp(0.,.35,U)*(1.-Street::Ramp(.61,1.,U));
            Sweep->SetIntensity(float(Lit)*Lamps*.86f);
            if(Lit>0. && Lamps>0.f)
                Sweep->SetRelativeLocationAndRotation({54.,(U-.5)*255.,117.},FRotator(-9.,156.+U*58.,0.));
        }

        void Walker(const Street::FPass& Trip,bool Full)
        {
            const bool Bike=Trip.Kind==Street::FPass::Cycle;
            const bool Dog=Trip.Kind==Street::FPass::Dog;
            const auto Way=Street::Lane(Trip.X,true);
            const double Heading=FMath::RadiansToDegrees(Way.Heading)+(Trip.Direction<0. ? 180. : 0.);
            const FTransform Pose(FRotator(0.,Heading,0.),FVector(Way.X,Way.Y,Way.Height));
            const double Phase=Trip.Distance*(2.*UE_DOUBLE_PI/(Bike ? 387. : 141.));
            const double Z=Bike ? 99. : 90.+2.1*FMath::Cos(2.*Phase);
            const FVector Hip(0,0,Z),Shoulder(Bike ? 30. : 3.,0,Z+(Bike ? 40. : 49.));
            const FVector Head=Shoulder+FVector(Bike ? 11. : 2.,0,20.);
            const FLinearColor Colors[]={{.31f,.094f,.035f},{.071f,.144f,.21f},{.18f,.26f,.08f},
                {.44f,.29f,.078f},{.178f,.076f,.112f}};
            CastChecked<UMaterialInstanceDynamic>(Jacket.Mesh->GetMaterial(0))->SetVectorParameterValue(TEXT("Color"),Colors[Trip.Style]);
            Jacket.Taper(Pose,Hip-FVector(0,0,7),Shoulder,41,29);
            Jacket.Piece(Pose,Shoulder,{26,46,21});
            Skin.Piece(Pose,Head,{21,16,25});
            Skin.Piece(Pose,Head+FVector(10.,0,0),{4,6,6});
            Skin.Taper(Pose,Shoulder,Head,13.,13.);
            Hair.Piece(Pose,Head+FVector(-3.,0,6.),{22,19,15});
            Hair.Piece(Pose,Head+FVector(-8.,0,0),{9,17,19});
            if(Bike) Collar.Piece(Pose,Head+FVector(0.,0,10.),{31,23,13},{-8.,0.,0.});
            if(!Bike) Collar.Piece(Pose,Shoulder+FVector(0.,0,6.),{29,29,11});
            auto Line=[&](FVector A,FVector B,double D)
            {
                Wire.Piece(Pose,(A+B)*.5,{(B-A).Size()+.4,D,D},(B-A).Rotation());
            };
            for(double Sign:{-1.,1.})
            {
                const double Beat=Phase+(Sign<0. ? UE_DOUBLE_PI : 0.);
                const double Wave=FMath::Sin(Beat);
                const FVector Joint=Hip+FVector(0,Sign*10.,0);
                const FVector Foot=Bike ? FVector(12.+17.*FMath::Sin(Beat),Sign*13.,37.+17.*FMath::Cos(Beat)) :
                    FVector(35.*Wave,Sign*10.,7.+12.*FMath::Max(0.,FMath::Cos(Beat)));
                const FVector Span=Foot-Joint;
                const double Out=FMath::Sqrt(FMath::Max(0.,45.*45.-.25*Span.SizeSquared()));
                const FVector Knee=Joint+Span*.5+FVector(-Span.Z,0.,Span.X).GetSafeNormal()*Out;
                Jeans.Taper(Pose,Joint,Knee,19.,21.);
                Jeans.Taper(Pose,Knee,Foot,14.,15.);
                Hair.Piece(Pose,Foot+FVector(6,0,-1),{26,12,12});
                const FVector Sleeve=Shoulder+FVector(0,Sign*20.,0);
                const FVector Hand=Bike ? FVector(64,Sign*22.,103.) :
                    Sleeve+FVector(Dog && Sign>0. ? 32. : 9.-25.*Wave,Sign*2.,Dog && Sign>0. ? -40. : -57.+6.*Wave*Wave);
                const FVector Elbow=(Sleeve+Hand)*.5+FVector(-9.,Sign*3.,-4.);
                Jacket.Taper(Pose,Sleeve,Elbow,16,16);
                Jacket.Taper(Pose,Elbow,Hand,13,13);
                Skin.Piece(Pose,Hand,{10,9,13});
                if(!Bike) continue;
                const FVector Hub(8.+Sign*53.,0,34);
                const FVector Neck(61,0,90);
                Line(Hub,{11,0,31},3.);
                Line(Hub,Sign<0. ? Hip : Neck,3.);
                Line({11,0,31},Foot,2.);
                const int Sides=Full ? 24 : 14;
                for(int I=0;I<Sides;++I)
                {
                    const double A=I*2.*UE_DOUBLE_PI/Sides;
                    auto Rim=[&](double Angle){return Hub+FVector(32.*FMath::Cos(Angle),0,32.*FMath::Sin(Angle));};
                    Line(Rim(A),Rim(A+2.*UE_DOUBLE_PI/Sides),4.);
                    if(Full && I%3==0) Line(Hub,Rim(A-Trip.Distance/32.),.64);
                }
            }
            if(Bike)
            {
                for(auto V:{FVector(61,0,90),Hip}) Line({11,0,31},V,4.);
                Line(Hip,{61,0,90},4.);
                Line({61,0,90},{64,0,103},4.);
                Line({64,-22,103},{64,22,103},3.);
                Hair.Piece(Pose,Hip-FVector(0,0,4),{23,21,8});
            }
            if(Dog)
            {
                const double T=Phase*1.56;
                const FVector Back(107.,26.,37.+1.7*FMath::Sin(2.*T));
                const FVector Muzzle=Back+FVector(31.,0,14.);
                Collar.Piece(Pose,Back,{62,23,26});
                Collar.Piece(Pose,Muzzle,{22,19,21});
                Collar.Piece(Pose,Muzzle+FVector(10,0,-3),{17,13,11});
                Hair.Piece(Pose,Muzzle+FVector(18.,0,-1.),{5,6,6});
                Hair.Taper(Pose,Back-FVector(24,0,-2),Back+FVector(-45,9.*FMath::Cos(T),16.),6.,7.);
                for(double Sign:{-1.,1.})
                {
                    Hair.Piece(Pose,Muzzle+FVector(-4,9.*Sign,1),{9,6,18});
                    for(double End:{-1.,1.})
                    {
                        const FVector Paw(107.+End*20.+Sign*End*16.*FMath::Sin(T),Sign*8.+26.,
                            4.+7.*FMath::Max(0.,Sign*End*FMath::Cos(T)));
                        Collar.Taper(Pose,Back+FVector(End*19.,Sign*8.,0.),Paw,9.,9.);
                        Hair.Piece(Pose,Paw,{12,7,7});
                    }
                }
                Line(Shoulder+FVector(32.,22.,-40.),{81,25,50},1.2);
                Line({81,25,50},Back+FVector(24,0,9),1.2);
            }
        }

        void Update(const FInWorldTime& Time,bool Reduced,bool Full)
        {
            const double Dt=Time.Seconds-Last;
            if(Dt==0. && Still==Reduced) return;
            Last=Time.Seconds;
            Still=Reduced;
            const double Dark=1.-Street::Ramp(5.7,7.1,Time.Hour)+Street::Ramp(17.5,19.3,Time.Hour);
            const float Lamps=FMath::Max(float(Dark),.75f*(Time.Rain+Time.Snow));
            Traffic(Reduced ? Street::FPass{} : Street::Pass(Last,true),Lamps,Full);
            const auto OnFoot=Reduced ? Street::FPass{} : Street::Pass(Last,false);
            if(OnFoot.Kind!=Street::FPass::None) Walker(OnFoot,Full);
            for(auto* Piece:{&Jeans,&Hair,&Skin,&Jacket,&Collar,&Wire})
                Piece->Finish(true,Dt>0. && Dt<.25);
        }
    };
}
