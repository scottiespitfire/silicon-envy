#pragma once

#include "StreetClock48.h"
#include "YardWildlife.h"

namespace Vectra::Yard
{
    struct FStreetWeather48
    {
        // The bottom sash and sliding door use the same local coordinate
        // system as their frames. Drops travel with them when they open.
        FCoat Glass[3],Spout,Crust,Drifts,Leaves;
        FBatch* Decor[4]{};
        FBatch* Cord=nullptr;
        TArray<UProceduralMeshComponent*> Litter;
        struct FPrint
        {
            UProceduralMeshComponent* Mesh=nullptr;
            UMaterialInstanceDynamic* Ink=nullptr;
            double Born=-100.;
            float Strength=0.f;
        };
        FPrint Prints[8];
        int Next=0;
        double LastWet=-100.,Last=-1.;
        int LastDepth=-1,Season=-1;
        int64 RainFrame=-1;
        float WetSole=0.f;
        bool WasReduced=false,WasFull=false;

        void Build(const FPalette& Art)
        {
            for(auto& Batch:Glass)
            {
                Batch.Mesh=Art.Create(Art.Sphere,{.32f,.44f,.52f},.19f);
                Batch.Surface(0.f,.13f,.04f);
            }
            if(auto* Slider=Art.Owner->FindComponentByTag<USceneComponent>(TEXT("ApartmentPatioLeaf")))
                Glass[1].Mesh->SetupAttachment(Slider);
            if(auto* Sash=Art.Owner->FindComponentByTag<USceneComponent>(TEXT("ApartmentWindowSash")))
                Glass[2].Mesh->SetupAttachment(Sash);
            Spout.Mesh=Art.Create(Art.Sphere,{.17f,.235f,.28f},.17f);
            Spout.Surface(0.f,.14f,.09f);
            Crust.Mesh=Art.Create(Art.Cube,{.732f,.803f,.856f},.033f);
            Drifts.Mesh=Art.Create(Art.Sphere,{.702f,.76f,.789f},.037f);
            Leaves.Mesh=Art.Create(Art.Sphere,{.46f,.143f,.013f});
            Leaves.Surface(.06f,.72f,.49f,8.f);
            Art.Owner->GetComponents(Litter);
            Litter.RemoveAll([](const UProceduralMeshComponent* M){return !M->ComponentHasTag(TEXT("LeafFall48"));});
            for(auto* Mesh:Litter) Mesh->SetVisibility(false);

            // Four balcony treatments. Winter bulbs hang from the same
            // sagging cord as summer pennants. The sills take spring boxes
            // and the two outside ends of the deck hold harvest gourds.
            Decor[0]=Art.Create(Art.Sphere,{.68f,.26f,.229f});
            Decor[1]=Art.Create(Art.Cube,{.065f,.313f,.365f});
            Decor[2]=Art.Create(Art.Sphere,{.662f,.165f,.025f});
            Decor[3]=Art.Create(Art.Sphere,{.94f,.478f,.143f});
            Cord=Art.Create(Art.Cube,{.043f,.051f,.038f});
            for(FVector Balcony:{FVector(1800,1364,255),FVector(338,2184,258)})
            {
                auto Put=[&](FBatch* B,FVector P,FVector Size,FRotator Angle=FRotator::ZeroRotator)
                {
                    B->AddInstance(FTransform(Angle,Balcony+P,Size*.01));
                };
                auto Span=[](int I){return FVector(-120.+I*15.,0,100.-21.*FMath::Abs(FMath::Sin(I*UE_DOUBLE_PI/8.)));};
                for(int I=0;I<17;++I)
                {
                    const FVector P=Span(I);
                    Put(Decor[3],P-FVector(0,0,3),{5.5,5.5,7});
                    if(I%2) Put(Decor[1],P-FVector(0,0,9),{14,2,14},{45.,0.,0.});
                    if(I)
                    {
                        const auto A=Span(I-1);
                        Put(Cord,(A+P)*.5,{(P-A).Size()+.5,1.6,1.6},(P-A).Rotation());
                    }
                }
                for(double Side:{-1.,1.})
                {
                    for(int J=-2;J<=2;++J)
                        Put(Decor[0],{Side*91.+J*7.,5,106.+4.*(J%2)},{12,14,12});
                    for(int K=0;K<7;++K)
                    {
                        const double A=K*2.*UE_DOUBLE_PI/7.;
                        Put(Decor[2],{Side*88.+9.*FMath::Cos(A),38.+9.*FMath::Sin(A),19},{16,16,26});
                    }
                }
            }
            for(auto* Layer:Decor) Layer->RegisterComponent();
            Cord->RegisterComponent();

            // One alpha per contact makes the wet sole fade without changing
            // the wood or the player's movable furnishings. Preserve the gap
            // under the arch and leave fine transverse channels in the tread.
            auto* Film=LoadObject<UMaterialInterface>(nullptr,
                TEXT("/Engine/EngineDebugMaterials/M_SimpleUnlitTranslucent.M_SimpleUnlitTranslucent"));
            if(!Film) return;
            KitchenGeometry::FBuilder Maker{Art.Owner,Art.Paint,Film};
            for(int I=0;I<8;++I)
            {
                KitchenGeometry::FShape Shape;
                const double Sign=I%2 ? -1. : 1.;
                for(int K=0;K<10;++K)
                {
                    if(K==3) continue;
                    const double W=K<3 ? 7.6 : 10.-.62*FMath::Square(double(K-7));
                    Shape.Housing({K*2.56-11.,K==4 ? Sign*1.6 : 0.,0.},{2.32,W,.035},.8);
                }
                FPrint& P=Prints[I];
                P.Ink=Maker.Finish({.014f,.019f,.025f,.32f});
                P.Mesh=Maker.Skin(Art.Owner->GetRootComponent(),P.Ink,Shape);
                P.Mesh->SetVisibility(false);
            }
        }

        void Footfall(FVector Foot,FVector Forward,int32 Step,const FInWorldTime& Time)
        {
            if(!Prints[0].Mesh) return;
            const bool Outside=Foot.X>72.;
            if(Outside)
            {
                WetSole=FMath::Max(Time.Damp,.69f*Time.Snow);
                LastWet=Time.Seconds;
            }
            if(Time.Seconds<LastWet || Time.Seconds-LastWet>12.) WetSole=0.f;
            if(WetSole<.09f) return;
            // Keep the threshold, raised metal gate and playable court clear.
            if(Foot.X>=43. && Foot.X<86.) return;
            if(Foot.X>=304. || (Outside && (Foot.Y<291. || Foot.Y>719.))) return;
            FPrint& P=Prints[Next];
            Next=(Next+1)%8;
            P.Born=Time.Seconds;
            P.Strength=WetSole*(Outside ? .24f : .39f);
            Foot.Z=Outside ? .133 : .182;
            P.Mesh->SetRelativeLocationAndRotation(Foot,FRotator(0.,Forward.Rotation().Yaw+(Step%2 ? 6. : -6.),0.));
            P.Ink->SetVectorParameterValue(TEXT("Color"),FLinearColor(.014f,.019f,.025f,P.Strength));
            P.Mesh->SetVisibility(true);
            if(!Outside) WetSole*=.56f;
        }

        void Dry(double Seconds)
        {
            const bool Reset=Seconds<Last || (Last>=0. && Seconds-Last>20.);
            if(Reset) WetSole=0.f;
            for(auto& P:Prints)
            {
                if(!P.Mesh || !P.Mesh->IsVisible()) continue;
                const double Age=Seconds-P.Born;
                if(Reset || Age<0. || Age>=17.) { P.Mesh->SetVisibility(false); continue; }
                const float Alpha=P.Strength*float(1.-Street::Ramp(1.,17.,Age));
                P.Ink->SetVectorParameterValue(TEXT("Color"),FLinearColor(.014f,.019f,.025f,Alpha));
            }
        }

        void Snow(float Depth,bool Full)
        {
            const int Level=FMath::RoundToInt(Depth*36.f);
            if(Level==LastDepth && Full==WasFull) return;
            LastDepth=Level;
            if(Level)
            {
                const double D=Level/36.;
                auto Cap=[&](FVector P,double W,double L,double H,FRotator Pose=FRotator::ZeroRotator)
                {
                    Crust.Piece(FTransform::Identity,P+FVector(0,0,D*H*.5-.025),{W,L,D*H},Pose);
                };
                Cap({1234,820,182.5},2340,17,6);
                Cap({1234,-820,65.5},2340,17,4);
                Cap({-635,1705,181},1400,13,6);
                Cap({59,1212,181},18,1004,5);
                Cap({-237,1098.5,32.5},163,43,3.);
                Cap({372.5,-7.5,-13.},74,815,5.);
                Cap({442,-235,-13.},63,136,5.);
                for(double Y:{275.,735.}) Cap({196,Y,98.},261,9.,2.8);
                Cap({322,414.5,98.},9,277,2.8);
                Cap({322,706.5,98.},9,56,2.8);
                Cap({113.5,0,255.56},85.,456.,4.,{-8.,0.,0.});
                for(double Sign:{-1.,1.})
                    for(int K=0;K<2;++K)
                    {
                        const double Y=K ? 495. : 45., H=K ? 29. : 65.;
                        const double Run=K ? 225. : 155., Offset=225.-Run*.5;
                        Cap({1598.,Y+Sign*Offset,243.1+H*Run/450.},474.,Run*FMath::Sqrt(1.+H*H/50625.),7.,
                            {0.,0.,Sign*FMath::RadiansToDegrees(FMath::Atan2(H,225.))});
                    }
                FRandomStream Wind(9878);
                for(int I=0;I<(Full ? 94 : 27);++I)
                {
                    const double R=Wind.FRandRange(16.f,68.f);
                    const FVector P=I%3==0 ? FVector(372.,Wind.FRandRange(-387.f,379.f),-12.8) :
                        I%3==1 ? FVector(Wind.FRandRange(112.f,2130.f),-794.,-14.8) :
                        FVector(Wind.FRandRange(-1200.f,12.f),Wind.FRandRange(1095.f,1647.f),-15.);
                    Drifts.Piece(FTransform::Identity,P,{R*1.5,R,R*D*.34});
                }
            }
            Crust.Finish();
            Drifts.Finish();
        }

        // WorkshopYard's fixed cap is 10 cm wide, with its underside at 94
        // and the patio tile surface at .075. Keep the sliding gate clear.
        // Reuse the downpipe finish and its 30 Hz upload, including while
        // the last water drains away after the rain stops.
        void RailWater(const FInWorldTime& Time,bool Reduced)
        {
            const double Wet=Street::Ramp(.08,.91,Time.Damp);
            if(Wet<=0.) return;
            const double Radius=FMath::Sqrt(Wet);
            FRandomStream Beads(51957);
            for(int I=0;I<30;++I)
            {
                const bool Front=I<18;
                const double Along=(Front ? 286.+I*15. : 107.+(I-18)*18.)+Beads.FRandRange(-6.f,6.f);
                const double Offset=Beads.FRandRange(-4.f,4.f);
                const double Wide=Beads.FRandRange(.28f,.87f)*Radius;
                const FVector P=Front ? FVector(322.+Offset,Along,98.+.05*Wide) :
                    FVector(Along,275.+Offset,98.+.05*Wide);
                Spout.Piece(FTransform::Identity,P,Front ? FVector(Wide,1.45*Wide,.52*Wide) :
                    FVector(1.45*Wide,Wide,.52*Wide));
            }
            if(Reduced || Wet<.04) return;
            constexpr double Floor=.075, Lip=94., Rebound=.108;
            const double Fall=FMath::Sqrt((Lip-Floor-.38*Radius)/490.5);
            for(int I=0;I<6;++I)
            {
                const double Period=1.78+.329*I;
                const double Age=FMath::Fmod(Time.Seconds+I*1.157,Period);
                // A drop gathers under the timber, pinches off and falls
                // under gravity. On impact it skips inward across the tile.
                double W=.68*Radius;
                FVector P(317.43,298.+46.*I,Lip-.41*W);
                double H=1.24;
                if(Age<Fall)
                {
                    P.Z-=490.5*Age*Age;
                    P.X-=Age*2.7;
                    H+=Age*2.;
                }
                else if(Age<Fall+Rebound)
                {
                    const double T=Age-Fall;
                    P.Z=Floor+.21+490.5*T*(Rebound-T);
                    P.X-=Fall*2.7+19.*T;
                    P.Y+=(I%2 ? 12. : -12.)*T;
                    W*=.68-.64*T/Rebound;
                    H=.88;
                }
                else
                {
                    const double Load=Street::Ramp(Fall+Rebound,Period,Age);
                    W*=.035+.965*Load;
                    P.Z=Lip-.41*W;
                }
                Spout.Piece(FTransform::Identity,P,{W,W,H*W});
            }
        }

        void Rain(const FInWorldTime& Time,bool Reduced,bool Full)
        {
            const bool Shower=Time.Rain>.016f;
            const double Beading=Full ? Street::Ramp(.04,.67,Time.Damp) : 0.;
            if(Shower || Beading>0.)
            {
                const double T=Reduced ? 0. : Time.Seconds;
                const double R=Time.Rain;
                FRandomStream Seed(916);
                for(int Index=0;Index<3;++Index)
                for(int J=0;J<(Full ? 25 : 9);++J)
                {
                    const double Phase=Seed.FRand();
                    const double U=FMath::Fmod(Phase+T*Seed.FRandRange(.07f,.23f),1.);
                    const double W=.29*FMath::Sqrt(R)*Seed.FRandRange(.61f,1.4f);
                    const double Slide=U*U;
                    const double Meander=FMath::Sin(Slide*14.+J)*.45;
                    const double H=(Index==2 ? 26. : 64.);
                    // A pinned bead stretches into a downhill runnel, then
                    // tapers off. Never flip the mesh or lead the head.
                    const double Len=H*.13*FMath::Sin(U*UE_DOUBLE_PI*.5)*R+.42;
                    const double Along=Seed.FRandRange(-1.f,1.f);
                    const double Top=Index==0 ? (J%2 ? 210. : 179.) : Index==1 ? 163. : 158.;
                    // Fine beads cling in pairs on the glass while larger
                    // drops run past. Their positions survive the shower and
                    // follow the actual sash even with reduced motion on.
                    if(Full && J%4==0)
                    {
                        if(Beading<=0.) continue;
                        const double L=Top-H*Phase;
                        const double D=(.19+.26*Phase)*FMath::Sqrt(Beading);
                        const FVector At=Index==0 ? FVector(68.3,184.*Along,L) :
                            Index==1 ? FVector(65.3,623.+48.*Along,L) : FVector(-193.+101.*Along,699.3,L);
                        const FVector Edge=Index==2 ? FVector(.53,0.,.91) : FVector(0.,.53,.91);
                        Glass[Index].Piece(FTransform::Identity,At,{D,D,D*1.22});
                        Glass[Index].Piece(FTransform::Identity,At+Edge,FVector(.54*D));
                        continue;
                    }
                    if(!Shower) continue;
                    const double Z=Top-H*Slide;
                    const FVector P=Index==0 ? FVector(68.3,Along*184.+Meander,Z) :
                        Index==1 ? FVector(65.3,623.+Along*48.+Meander,Z) :
                                   FVector(-193.+Along*101.+Meander,699.3,Z);
                    Glass[Index].Piece(FTransform::Identity,P,{W,W,W*1.8});
                    Glass[Index].Piece(FTransform::Identity,P+FVector(0,0,Len*.5),{W*.34,W*.34,Len});
                }
            }
            if(Shower)
            {
                const double T=Reduced ? 0. : Time.Seconds;
                const double R=Time.Rain;
                Spout.Piece(FTransform::Identity,{80.,231.,-4.5},{3.2*R,3.2*R,21.});
                for(int I=0;I<12;++I)
                {
                    const double U=FMath::Fmod(.312*I+T*3.9,1.);
                    const double A=I*2.39996;
                    const FVector P(80.+6.*U*FMath::Cos(A),231.+6.*U*FMath::Sin(A),-13.85+17.*R*U*(1.-U));
                    Spout.Piece(FTransform::Identity,P,{.57*R,.57*R,1.14*R});
                }
                Spout.Piece(FTransform::Identity,{80.,231.,-13.94},{18*R,16*R,.15});
            }
            if(Full) RailWater(Time,Reduced);
            for(auto& Batch:Glass) Batch.Finish();
            Spout.Finish();
        }

        void Update(const FInWorldTime& Time,bool Reduced,bool Full)
        {
            if(Time.Seconds==Last && WasReduced==Reduced && WasFull==Full) return;
            const int64 Frame=FMath::FloorToInt64(Time.Seconds*(Full ? 30. : 15.));
            if(Frame!=RainFrame || Reduced!=WasReduced || Full!=WasFull)
            {
                Dry(Time.Seconds);
                Rain(Time,Reduced,Full);
                if(Time.Season==2 && !Reduced && Full)
                {
                    for(int I=0;I<7;++I)
                    {
                        const double U=FMath::Fmod(Time.Seconds/(7.+I*.67)+I*.314,1.);
                        const double A=I*54.+U*35.;
                        const double Size=10.*Street::Ramp(0.,.09,U)*(1.-Street::Ramp(.9,1.,U));
                        const FVector P(406.+I*14.+29.*FMath::Sin(A),-205.+U*242.+19.*FMath::Cos(A),249.-258.*U);
                        Leaves.Piece(FTransform::Identity,P,{Size,Size*.61,.21},{A*9.,A*22.,A*8.});
                    }
                }
                Leaves.Finish();
                RainFrame=Frame;
            }
            if(Season!=Time.Season)
            {
                Season=Time.Season;
                for(int I=0;I<4;++I) Decor[I]->SetVisibility(Season==I);
                Cord->SetVisibility(Season==1 || Season==3);
                for(auto* M:Litter) M->SetVisibility(Season==2);
            }
            if(Season==3)
            {
                const double Dark=1.-Street::Ramp(6.,8.,Time.Hour)+Street::Ramp(16.,18.,Time.Hour);
                CastChecked<UMaterialInstanceDynamic>(Decor[3]->GetMaterial(0))->SetScalarParameterValue(TEXT("Emission"),float(4.*Dark));
            }
            Snow(SettledSnow(Time),Full);
            Last=Time.Seconds;
            WasReduced=Reduced;
            WasFull=Full;
        }
    };
}
