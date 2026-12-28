#pragma once

#include "YardWeather.h"

namespace Vectra::Yard
{
    // A set of joint-local ellipsoids. Group by coat color, not by bone, and
    // upload a single transform array for each visible finish per animation step.
    struct FCoat
    {
        FBatch* Mesh=nullptr;
        TArray<FTransform> Pose,Previous;
        bool bShowing=false;

        // Surface response is constant for a coat. Keep the tiny features
        // attached to the joint rather than sampling a world-space pattern.
        void Surface(float Fibre,float Rough,float Texture,float Slot=9.f)
        {
            if(auto* Mat=Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(0)))
            {
                Mat->SetScalarParameterValue(TEXT("Fabric"),Fibre);
                if (Fibre>0.f) Mat->SetScalarParameterValue(TEXT("SurfaceSlot"),Slot);
                Mat->SetScalarParameterValue(TEXT("Roughness"),Rough);
                Mat->SetScalarParameterValue(TEXT("Detail"),Texture);
            }
        }

        void Piece(const FTransform& Joint,FVector P,FVector Size,FRotator R=FRotator::ZeroRotator)
        {
            Pose.Add(FTransform(R,P,Size*.01)*Joint);
        }

        void Taper(const FTransform& Joint,FVector A,FVector B,double Width,double Height,double Roll=0.)
        {
            const FVector Along=B-A;
            FRotator Turn=Along.Rotation();
            Turn.Roll=Roll;
            Piece(Joint,(A+B)*.5,{Along.Size()+Width*.4,Width,Height},Turn);
        }

        void Finish(bool Velocity=false,bool Continuous=false)
        {
            if(Pose.IsEmpty())
            {
                if(bShowing) Mesh->SetVisibility(false);
                bShowing=false;
                return;
            }
            if(!Mesh->IsRegistered())
            {
                if(Velocity) Mesh->SetHasPerInstancePrevTransforms(true);
                Mesh->AddInstances(Pose,false,false,false);
                Mesh->RegisterComponent();
            }
            else if(Mesh->GetInstanceCount()!=Pose.Num() || Previous.Num()!=Pose.Num())
            {
                // Keep the entire finish in sync if a future pose changes its topology.
                if(Velocity) Mesh->SetHasPerInstancePrevTransforms(false);
                Mesh->ClearInstances();
                if(Velocity) Mesh->SetHasPerInstancePrevTransforms(true);
                Mesh->AddInstances(Pose,false,false,false);
            }
            else if(Velocity)
            {
                // The squirrel's limbs move independently of the stationary
                // component. Reset their velocities after sleep or a hidden visit.
                const auto& History=bShowing && Continuous ? Previous : Pose;
                Mesh->BatchUpdateInstancesTransforms(0,Pose,History,false,false,true);
                Mesh->MarkRenderInstancesDirty();
            }
            else
            {
                // A perched bird can move just its head for several seconds.
                // Upload at most one contiguous range per finish.
                int32 Begin=0, End=Pose.Num();
                while(Begin<End && Previous[Begin].Equals(Pose[Begin],1.e-7)) ++Begin;
                while(End>Begin && Previous[End-1].Equals(Pose[End-1],1.e-7)) --End;
                if(Begin<End)
                {
                    Mesh->BatchUpdateInstancesTransforms(Begin,
                        TArrayView<const FTransform>(Pose.GetData()+Begin,End-Begin),false,false,true);
                    Mesh->MarkRenderInstancesDirty();
                }
            }
            if(!bShowing) Mesh->SetVisibility(true);
            bShowing=true;
            Swap(Previous,Pose);
            Pose.Reset();
        }
    };

    struct FVisitor
    {
        FCoat Coat, Light, Dark, Mark;
        void Build(const FPalette& Art,FLinearColor Fur,FLinearColor Accent,float Slot)
        {
            Coat.Mesh=Art.Create(Art.Sphere,Fur);
            Light.Mesh=Art.Create(Art.Sphere,{.76f,.61f,.406f});
            Dark.Mesh=Art.Create(Art.Sphere,{.019f,.021f,.028f});
            Mark.Mesh=Art.Create(Art.Sphere,Accent);
            Coat.Surface(.23f,.78f,.32f,Slot);
            Light.Surface(.18f,.81f,.24f,Slot);
            Mark.Surface(.21f,.76f,.31f,Slot);
            Dark.Surface(0.f,.44f,.07f);
        }
        void Finish(bool Velocity=false,bool Continuous=false)
        {
            for(auto* Layer:{&Coat,&Light,&Dark,&Mark}) Layer->Finish(Velocity,Continuous);
        }

        void Robin(double T,bool Reduced,int Route,float Snow,float Damp)
        {
            // The lower fork is at the end of a branch on the courtyard tree.
            // Two short hops along the rail separate the two flights.
            const FVector Bough(432,-120,146);
            // All three arrivals clear the rail instruments and rolling gate.
            const FVector Rail(322,Route==0 ? 306. : Route==1 ? 344. : 290.,98.+Snow*2.8);
            const FVector Bow=Route==0 ? FVector(44.,0,104.) :
                Route==1 ? FVector(83.,0,82.) : FVector(25.,0,136.);
            const double U=FMath::SmoothStep(4.8,6.8,T)-FMath::SmoothStep(18.3,20.3,T);
            constexpr double HopTime=.27;
            const double First=FMath::Clamp((T-9.)/HopTime,0.,1.);
            const double Second=FMath::Clamp((T-14.7)/HopTime,0.,1.);
            const double Hop=First-Second;
            // The toes clear the rail for 270 ms. Bend the legs just before
            // launch and absorb the landing without shifting the contact point.
            const double Spring=4.*Hop*(1.-Hop);
            const auto Crouch=[](double Age)
            {
                return FMath::SmoothStep(-.16,-.055,Age)-FMath::SmoothStep(-.055,.02,Age)
                     + FMath::SmoothStep(.25,.31,Age)-FMath::SmoothStep(.31,.46,Age);
            };
            const double Arrival=FMath::SmoothStep(6.67,6.81,T)-FMath::SmoothStep(6.81,7.08,T)
                +FMath::SmoothStep(20.17,20.31,T)-FMath::SmoothStep(20.31,20.58,T);
            const double Bend=.74*(Crouch(T-9.)+Crouch(T-14.7))+.56*Arrival;
            const double Flight=4.*U*(1.-U);
            const double Open=FMath::SmoothStep(.003,.23,Flight);
            FVector Foot=FMath::Lerp(Bough,Rail,U);
            Foot+=Bow*Flight+FVector(0.,12.*Hop,490.5*HopTime*HopTime*Hop*(1.-Hop));
            // The rail runs along Y. Face each hop and walk the feet around
            // between them, finishing before the second launch crouch.
            const double Steps=FMath::Clamp((T-13.35)/.14,0.,8.);
            const double PerchedYaw=53.+37.*FMath::SmoothStep(4.46,4.81,T)+22.5*Steps
                +143.*FMath::SmoothStep(20.34,20.72,T);
            // Follow the tangent of the flight arc in both directions. Blend
            // into a level landing as the feet unfold over the perch.
            const double Direction=T<18.3 ? 1. : -1.;
            const FVector Tangent=Rail-Bough+Bow*(4.-8.*U);
            const double Heading=FMath::RadiansToDegrees(FMath::Atan2(Tangent.Y,Tangent.X));
            const double Yaw=FMath::Lerp(PerchedYaw,Heading+(Direction<0. ? 180. : 0.),Open);
            const double Pitch=Open*Direction*Tangent.Z*.039;
            const double Phase=T*42.;
            const double Stroke=FMath::Sin(Phase)*(Reduced ? .38 : 1.);
            // After a shower the perched robin ruffles, shakes out its
            // feathers, then smooths the wing again. Keep both feet planted
            // throughout the interval between the two rail hops.
            const double DryOff=Reduced ? 0. : Damp*(FMath::SmoothStep(10.31,10.72,T)
                -FMath::SmoothStep(11.19,11.86,T));
            const double Shake=DryOff*FMath::Sin((T-10.31)*29.);
            const double Beat=Open*Stroke*55.+DryOff*11.+Shake*8.;
            const double Bank=-Direction*Flight*11.;
            const FTransform Body(FRotator(Pitch,Yaw,Bank),Foot+FVector(0.,0.,.36*Open*Stroke-Bend));
            Coat.Piece(Body,{-.76,0,6.26},{14.48,7.18,7.64},{16.,0.,0.});
            Light.Piece(Body,{.46,0,4.19},{9.84,6.86,4.69},{8.,0.,0.});
            const double Breath=(1.-Open)*(1.-FMath::SmoothStep(21.8,23.4,T))*
                (Reduced ? 0. : .105*FMath::Sin(T*5.37));
            Mark.Piece(Body,{2.89+Breath,0,6.87},{8.63,6.94+.37*DryOff+Breath,6.41+Breath},{53.,0.,0.});
            // Ease the head to its resting pose before the loop wraps. The
            // two flights meet the very same fork instead of vanishing there.
            const double Alert=(1.-Open)*(1.-FMath::SmoothStep(21.8,23.4,T))*(Reduced ? .43 : 1.);
            const double Nod=Alert*FMath::Pow(FMath::Max(0.,FMath::Sin(T*2.82)),14.);
            const double Scan=Alert*(17.*FMath::Sin(2.9*T)+7.*FMath::Sin(1.72*T));
            const FTransform Head=FTransform(FRotator(-33.*Nod-.65*Pitch-9.*DryOff,Scan-9.*Shake,-.8*Bank+6.*Shake),
                {3.96,0,9.57-1.07*Nod-.39*DryOff})*Body;
            // Fold slightly on recovery and let the outer feathers trail the wrist.
            const double Recovery=FMath::Cos(Phase);
            const double Extension=Open*(1.-.22*FMath::Max(0.,-Recovery))+.13*DryOff+.047*Shake;
            const double Lag=Open*8.*Recovery;
            // Spread the tail to brake on approach, then fold it as weight
            // settles on the feet. The roots stay under the rump.
            const double Brake=FMath::SmoothStep(.48,.9,Direction>0. ? U : 1.-U);
            const double Fan=Open*(.36+.64*Brake)+.29*Bend+.21*Spring+.18*DryOff;
            const double Flick=Alert*(.7*FMath::Sin(3.8*T)+3.6*Nod);
            const double EyeOpen=.11+.89*FMath::SmoothStep(.012,.093,
                FMath::Min(FMath::Abs(T-8.32),FMath::Abs(T-16.38)));
            for(double Side:{-1.,1.})
            {
                // Three splayed toes and a rear hallux. With the ankle at .14 cm
                // each toe meets the flat rail at Z=98. Fold the whole foot in flight.
                FVector Ankle(.65+.16*Side-Open*2.67,Side*1.48,.14+Open*2.52+Bend+.8*Spring);
                double ToeYaw=Side*7.;
                if(Steps>0. && Steps<8.)
                {
                    // Each foot advances 45 degrees on its own beat. Counter
                    // the body's yaw so the other foot grips a fixed spot.
                    const double BeatIndex=(Steps-(Side<0. ? 1. : 0.))*.5;
                    const double Planted=FMath::FloorToDouble(BeatIndex);
                    const double Transfer=FMath::SmoothStep(0.,.5,BeatIndex-Planted);
                    const double Offset=45.*(Planted+Transfer)-22.5*Steps;
                    Ankle=FRotator(0.,Offset,0.).RotateVector(Ankle);
                    Ankle.Z+=.84*4.*Transfer*(1.-Transfer);
                    ToeYaw+=Offset;
                }
                const FVector Knee(-.41,Side*1.69,3.31);
                Dark.Piece(Body,(Knee+Ankle)*.5,{(Knee-Ankle).Size()+.23,.36,.36},(Knee-Ankle).Rotation());
                const FTransform Toes=FTransform(FRotator(-14.*Open,ToeYaw,0.),Ankle)*Body;
                Dark.Piece(Toes,{1.07,0.,0.},{2.54,.32,.30});
                Dark.Piece(Toes,{.78,Side*.42,-.012},{2.08,.28,.28},{0.,Side*28.,0.});
                Dark.Piece(Toes,{.69,-Side*.35,-.012},{1.88,.28,.28},{0.,-Side*27.,0.});
                Dark.Piece(Toes,{-.73,-Side*.09,0.},{1.81,.32,.30},{0.,Side*7.,0.});
                for(int I=0;I<3;++I)
                {
                    const double D=I*.5;
                    const FVector Root(-3.19,Side*(.22+.73*D),4.93-.22*D);
                    const FVector Tip(-13.67+D*(.87+1.15*Fan),Side*(.53+D*(1.25+4.43*Fan)),
                        7.16-.73*D+Flick*.17+1.6*Bend-1.19*Fan);
                    (I==1 ? Coat : Dark).Taper(Body,Root,Tip,1.35+1.45*Fan,.26,
                        Side*(3.+D*(9.-7.*Fan)));
                }
                const FTransform Wing=FTransform(FRotator(0.,0.,Side*Beat),{0,Side*2.69,6.98})*Body;
                const double Spread=Side*(.23+Extension*4.42);
                Dark.Piece(Wing,{-2.27,Spread,0},{10.32,2.18+Extension*9.7,3.69-Open*2.41},{7.,0.,0.});
                Coat.Piece(Wing,{-1.34,Spread*1.11,.46},{8.15,2.56+Extension*8.4,3.24-Open*1.8},{11.,0.,0.});
                // Closed primaries stack down the flank. Fan the tips off a
                // shared wrist, with greater flex at the outermost feather.
                for(int I=0;I<6;++I)
                {
                    const double F=I*.2;
                    const FVector Wrist(-3.8+F*3.6,Side*(.49+Extension*5.8),.23-F*.42);
                    const double Camber=4.*F*(1.-F);
                    const FVector Tip(-9.38-F*.75+Extension*(2.4+F*6.65),
                        Side*(.22+F*.64+Extension*(9.65+5.13*F)),
                        (-.16-F*1.29)*(1.-Open)-Lag*(.07+F*.11)+Camber*.23);
                    // Overlap like shingles when folded and roll away from
                    // the airflow on recovery. Two exposed shafts pick up light.
                    const double Twist=Side*((1.-Open)*(58.-18.*F)+Open*(Lag*.48+12.*F));
                    (I==1 || I==4 ? Coat : Dark).Taper(Wing,Wrist,Tip,.96+Open*1.12,.24,Twist);
                    if(I==2 || I==5)
                    {
                        const FVector Ridge(0.,Side*.09*(1.-Open),.071+.049*Open);
                        Coat.Taper(Wing,FMath::Lerp(Wrist,Tip,.21)+Ridge,
                            FMath::Lerp(Wrist,Tip,.91)+Ridge,.108,.086,Twist);
                    }
                }
                // Shorter coverts overlap the flight-feather roots. The pale
                // edge becomes a narrow wing bar in the folded pose.
                for(int I=0;I<3;++I)
                {
                    const double D=I*.5;
                    Coat.Taper(Wing,{-1.4+2.2*D,Spread,1.04-.48*Open},
                        {-6.79+2.55*D+2.6*Extension,Spread+Side*(1.02+Extension*4.6),
                         .37-1.42*D+Open*(1.42*D+.32)},1.23+Open,.65,Side*(34.-28.*Open));
                }
                Light.Taper(Wing,{-3.93,Spread+Side*1.16,.99},
                    {-1.61,Spread+Side*(1.29+Open*3.14),-.42+Open*1.3},.34,.38);
            }
            Coat.Piece(Head,{-.41,0,.09},{7.68,6.02,5.64},{7.,0.,0.});
            Mark.Piece(Head,{1.82,0,-.61},{3.79,5.43,4.77},{-13.,0.,0.});
            Dark.Piece(Head,{3.93,0,-.34},{2.91,.96,.67},{-3.,0.,0.});
            Dark.Piece(Head,{5.12,0,-.44},{1.77,.41,.32},{-8.,0.,0.});
            for(double Side:{-1.,1.})
            {
                Light.Taper(Head,{1.86,Side*2.22,1.16},{-.35,Side*2.86,.93},.33,.24);
                Mark.Taper(Head,{2.25,Side*2.06,-.89},{-.63,Side*2.42,-2.13},1.14,.86);
                // Lay the nape and bib feathers over the head/chest seam.
                Coat.Taper(Head,{-1.05,Side*1.58,1.91},{-4.71,Side*1.46,-.67},1.24,.91);
                Coat.Taper(Head,{-.57,Side*2.43,1.04},{-3.27,Side*2.21,-1.32},.96,.62,Side*23.);
                Mark.Taper(Body,{5.22,Side*1.77,6.43},{2.74,Side*2.42,3.43},1.21,.88);
                const FTransform Eye=FTransform(FRotator(10.,Side*57.,0.),{1.72,Side*2.52,.53})*Head;
                Light.Piece(Eye,{-.04,0,-.06*EyeOpen},{.33,1.16,1.07*EyeOpen});
                Dark.Piece(Eye,{.073,0,0},{.53,1.08,1.05*EyeOpen});
                Light.Piece(Eye,{.32,-Side*.12,.14*EyeOpen},{.09,.18*EyeOpen,.17*EyeOpen});
            }
        }

        void Squirrel(double T,FVector Root,bool Reduced,int Route,float Snow)
        {
            // Descend headfirst, bound past the right end of the bench, hop
            // onto the front slat, pause to eat, then retrace the route.
            const bool Returning=T>21.;
            const double Path=Returning ? 27.-T : FMath::Min(T,6.);
            const double Climb=1.-FMath::SmoothStep(0.,1.58,Path);
            const double Run=FMath::SmoothStep(1.58,5.15,Path);
            constexpr double LeapTime=.71;
            const double Jump=FMath::Clamp((Path-5.21)/LeapTime,0.,1.);
            const double Midair=4.*Jump*(1.-Jump);
            const double Stride=FMath::Square(FMath::Sin(Run*UE_DOUBLE_PI*8.));
            const double Sit=FMath::SmoothStep(6.,6.5,T)-FMath::SmoothStep(20.4,21.,T);
            const FVector Base=Root+FVector(0,-9.,0);
            const FVector Edge(-121,1084,-15);
            const FVector Seat(Route==0 ? -251. : Route==1 ? -213. : -277.,1086,32.5+Snow*3.);
            // Leave enough height to clear the near end of the slat on both
            // journeys. Ease the horizontal reach separately from gravity.
            FVector Ground=FMath::Lerp(FMath::Lerp(Base,Edge,Run),Seat,FMath::SmoothStep(0.,1.,Jump));
            // A different detour between the roots each visit. The squared
            // sine leaves both tangents unchanged at takeoff and at the trunk.
            const double Offset=Route==0 ? 0. : Route==1 ? 28. : 13.;
            Ground.X+=Offset*FMath::Square(FMath::Sin(Run*UE_DOUBLE_PI));
            Ground.Z=FMath::Lerp(Base.Z,Seat.Z,Jump)+490.5*LeapTime*LeapTime*Jump*(1.-Jump);
            Ground+=FVector(4.*Climb,3.*Climb,156.*Climb+8.*Stride);
            const double OnWall=FMath::SmoothStep(.0,.15,Climb);
            const double Towards=FMath::SmoothStep(4.7,5.25,Path);
            const double Turn=Offset*.62*FMath::Sin(2.*Run*UE_DOUBLE_PI);
            const double Yaw=-90.+Turn-90.*Towards+61.*Sit+180.*FMath::SmoothStep(20.55,21.1,T);
            const double Pitch=(Returning ? 1. : -1.)*(90.*OnWall-15.*Midair);
            // Stay on the bark between visits. Follow the lean from the lower
            // fork to the crown of sapling 2, then turn in the tangent plane
            // so the paws remain against the south face on the way down.
            const double High=FMath::SmoothStep(27.,28.4,T)-FMath::SmoothStep(39.6,41.,T);
            Ground+=FVector(-16.,16.,67.)*High;
            const double Pivot=180.*FMath::SmoothStep(38.6,39.5,T);
            const FTransform Feet(FRotator(Pitch,Yaw,0.).Quaternion()*FRotator(0.,Pivot,0.).Quaternion(),Ground);
            // Quiet at the fork and phase-matched across the 41-second seam.
            const double Twitch=T>34. ? T-41. : T;
            const double Still=Reduced ? .34 : 1.;
            const double Chew=FMath::SmoothStep(6.5,6.9,T)-FMath::SmoothStep(10.1,10.8,T)
                +FMath::SmoothStep(12.4,12.9,T)-FMath::SmoothStep(16.3,16.9,T)
                +FMath::SmoothStep(18.9,19.3,T)-FMath::SmoothStep(20.,20.4,T);
            const double Nibble=Still*Chew*FMath::Sin(T*12.);
            const double Lift=58.*Sit;
            const FTransform Torso(FRotator(Lift,0,0),{0,0,6.6});
            const FTransform Body=Torso*Feet;
            Coat.Piece(Body,{3.72,0,0},{20.7,10.4,10.7});
            Light.Piece(Body,{6.,0,-3.76},{13.7,7.01,4.9});
            const double Inspect=Still*Sit*(1.-Chew);
            const double Glance=Still*(1.-High)*(1.-.8*Chew)*FMath::Sin(Twitch*2.43);
            const FTransform HeadLocal=FTransform(FRotator(-Lift+Nibble*9.+Inspect*12.,27.*Glance,0),{13.7,0,1.7})*Torso;
            const FTransform Head=HeadLocal*Feet;
            // Carry in the mouth on the way to the slat. Both forepaws
            // close before the snack lowers for a look around. Keep the
            // bite point in head space even during a sideways glance.
            const FVector Bite=HeadLocal.TransformPosition({5.05,0.,-2.55})-FVector(0.,0.,1.59);
            const double Grip=FMath::SmoothStep(.29,.82,Sit);
            const double Lower=FMath::SmoothStep(.82,1.,Sit)*(1.-Chew);
            const FVector Hold(10.16,0.,13.28);
            const FVector Nut=FMath::Lerp(Bite,Hold,Lower);
            const FVector Follow=(Nut-Hold)*Grip;
            const double EyeOpen=.09+.91*FMath::SmoothStep(.012,.11,
                FMath::Min(FMath::Abs(T-11.24),FMath::Abs(T-17.38)));
            Coat.Piece(Head,{0,0,0},{10.44,8.2,8.34});
            Light.Piece(Head,{3.64,0,-1.48},{5.36,5.62,3.72});
            Coat.Piece(Head,{3.92,0,.02},{5.16,4.43,3.14},{-13.,0.,0.});
            Dark.Piece(Head,{6.24,0,-.76},{1.29,1.61,1.07});
            for(double S:{-1.,1.})
            {
                // One ear turns towards the yard while chewing pauses.
                // Rotate its lining and both tufts about the same cartilage.
                const double Listen=Reduced ? 0. : Inspect*FMath::Square(FMath::Max(0.,FMath::Sin(T*3.6+S*1.2)));
                const FVector Hinge(-1.42,S*2.36,2.22);
                const FQuat Swivel=FRotator(8.*Listen,17.*S*Listen,6.*S*Listen).Quaternion();
                const FTransform Ear=FTransform(Swivel,Hinge-Swivel.RotateVector(Hinge))*Head;
                Coat.Piece(Ear,{-1.73,2.47*S,4.11},{2.41,2.86,5.68},{17.,0.,S*9.});
                Mark.Piece(Ear,{-.78,2.59*S,4.52},{1.14,1.97,3.59},{17.,0.,S*9.});
                Coat.Piece(Ear,{-2.61,2.92*S,6.54},{1.19,1.28,3.61},{24.,0.,S*9.});
                Mark.Taper(Ear,{-2.12,2.6*S,5.62},{-3.9,3.52*S,8.83},.77,.57);
                Coat.Taper(Ear,{-1.71,2.82*S,5.39},{-2.45,3.93*S,8.09},.63,.51);
                Light.Taper(Head,{3.61,S*2.31,-1.36},{-.64,S*3.78,-2.17},1.27,1.16);
                Mark.Taper(Head,{3.06,S*3.07,.17},{-.65,S*4.23,-.86},.86,.78);
                for(double H:{-1.,1.})
                    Dark.Taper(Head,{5.04,S*2.,-1.21+H*.24},{3.99+H*.54,S*7.23,-1.42+H*.89},.089,.084);
                Light.Piece(Head,{2.22,S*3.49,.78},{2.34,1.14,2.16*EyeOpen});
                Dark.Piece(Head,{2.28,S*3.62,.78},{1.87,1.27,1.89*EyeOpen});
                Light.Piece(Head,{2.7,S*4.18,.78+.38*EyeOpen},{.39*EyeOpen,.24,.38*EyeOpen});
                // Down-swept cheek and shoulder locks continue into the ruff.
                Coat.Taper(Head,{.77,S*3.52,-.97},{-3.54,S*3.68,-2.55},1.41,1.73);
                Light.Taper(Body,{10.63,S*1.77,-2.74},{4.57,S*2.59,-5.39},1.68,1.55);
                Mark.Piece(Feet,{0,S*3.66,5.4},{10.31,5.87,9.62},{28.,0.,0.});
                const FVector Heel(2.51+Stride*3.,S*4.,1.075);
                Coat.Piece(Feet,Heel,{8.7,2.79,2.15});
                const FVector Reach(10.+Stride*2.-2.*Midair,S*2.85,1.335+Sit*11.4+2.6*Midair);
                const FVector Paw=FMath::Lerp(Reach,Nut+FVector(-1.02,S*1.84,-.47),Grip);
                // Tuck at the leap apex and let each elbow follow part of
                // the reach so a bite doesn't stretch the entire forearm.
                const FVector Elbow(7.66-2.48*Sit-1.85*Midair+.51*Follow.X,
                    S*3.17+.36*Follow.Y,4.21+Sit*7.14+1.42*Midair+.42*Follow.Z);
                Coat.Piece(Feet,(Paw+Elbow)*.5,{(Paw-Elbow).Size()+2.93,3.09,3.18},(Paw-Elbow).Rotation());
                Mark.Piece(Feet,Paw,{4.31,2.03,2.67},{12.*Grip,-S*12.*Grip,0.});
                for(double H:{-1.,1.})
                {
                    Mark.Piece(Feet,Heel+FVector(3.49-.19*H,S*H*.52,-.695),
                        {3.03,.99,.76},{0.,S*H*8.,0.});
                    const FVector Tip=FMath::Lerp(FVector(2.66-.19*H,S*H*.54,-.99),
                        FVector(2.23,-.92*S,.42+H*.57),Grip);
                    Coat.Taper(Feet,Paw+FVector(.72,S*H*.37,-.38),Paw+Tip,.53,.59);
                }
            }
            Coat.Piece(Feet,Nut,{3.34,3.46,4.04});
            Mark.Piece(Feet,Nut-FVector(0.,0.,1.03),{3.56,3.65,1.84});
            // Silky continuous layered tail plume (15 tight overlapping segments, zero bead gaps).
            FVector P(-2.8,0.,6.7);
            for(int I=0; I<15; ++I)
            {
                const double U=I/14.;
                const double Curl=Sit*(21.+146.*U);
                const double Wave=Still*(1.-High)*(1.-.73*Chew)*FMath::Sin(Twitch*6.-U*3.);
                const FRotator R(-Curl-13.-8.*Wave,9.*Wave*U,0);
                const double Width=4.1+8.1*FMath::Sin(FMath::Pow(U,.82)*UE_DOUBLE_PI);
                (I>11 ? Light : Mark).Piece(Feet,P,{8.6,Width*.76,Width*.96},R);
                Coat.Piece(Feet,P+R.RotateVector({-.85,0.,Width*.24}),
                    {9.2,Width*.72,Width*.62},R);
                if(I>1 && I%2==0)
                {
                    const FTransform Brush=FTransform(R,P)*Feet;
                    for(double S:{-1.,1.})
                        (I>=12 ? Light : Coat).Taper(Brush,{1.8,S*Width*.22,Width*.04},
                            {-5.4+.4*S,S*Width*.44,Width*(.28+S*.08)},Width*.26,Width*.22);
                    (I>=12 ? Light : Mark).Taper(Brush,{1.3,0.,-Width*.26},
                        {-5.1,Width*.04,-Width*.52},Width*.34,Width*.16);
                }
                P-=R.Vector()*2.08;
            }
        }
    };

    struct FWildlife
    {
        FVisitor Bird, Red;
        double LastPose=-1.;
        void Build(const FPalette& Art)
        {
            Bird.Build(Art,{.092f,.076f,.049f},{.498f,.099f,.028f},10.f);
            Red.Build(Art,{.33f,.105f,.034f},{.166f,.048f,.017f},9.f);
        }
        void Animate(const FInWorldTime& Time,FVector Tree,bool Reduced,float Snow=0.f)
        {
            // Sample the simulation clock once per distinct frame. A time gate
            // dropped every other pose at 60 Hz and three in four at 120 Hz.
            if(Time.Seconds==LastPose) return;
            const double Step=Time.Seconds-LastPose;
            const bool Continuous=Step>0. && Step<.25;
            LastPose=Time.Seconds;
            // Start or end a visit in the canopy. A passing shower must
            // never erase the robin mid-flight or a squirrel on the bench.
            const bool Fair=Time.Hour>6.65 && Time.Hour<18. && Time.Rain<.5f;
            const double T=FMath::Fmod(Time.Seconds,34.);
            const double S=FMath::Fmod(Time.Seconds,41.);
            const bool BirdAtRest=T>=23.8;
            const bool RedAtRest=S>=28.9 && S<=38.6;
            const bool ShowBird=!Continuous || BirdAtRest ? Fair : Bird.Coat.bShowing;
            const bool ShowRed=!Continuous || RedAtRest ? Fair : Red.Coat.bShowing;
            // One stationary sample clears the final velocities. Reuse both
            // cached poses during the long pauses without uploading joints.
            if(!ShowBird || !Continuous || !Bird.Coat.bShowing || !BirdAtRest)
            {
                if(ShowBird) Bird.Robin(T,Reduced,int(FMath::Fmod(Time.Seconds,102.)/34.),Snow,Time.Damp);
                Bird.Finish(true,Continuous);
            }
            if(!ShowRed || !Continuous || !Red.Coat.bShowing || !RedAtRest)
            {
                if(ShowRed) Red.Squirrel(S,Tree,Reduced,int(FMath::Fmod(Time.Seconds,123.)/41.),Snow);
                Red.Finish(true,Continuous);
            }
        }
    };
}
