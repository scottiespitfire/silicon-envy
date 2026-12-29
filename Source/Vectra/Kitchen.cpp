#include "Kitchen.h"
#include "WorkshopPawn.h"
#include "CarryHands.h"
#include "CompanySimulation.h"
#include "HomeControls.h"
#include "KitchenAudio.h"
#include "KitchenGeometry.h"
#include "KitchenPantry.h"
#include "KitchenWater.h"
#include "StudioRecordings.h"

#include "Components/AudioComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "CookingToast.h"
#include "CoffeeMachine.inl"

namespace KitchenDetail
{
    using namespace KitchenWater;
    using namespace KitchenGeometry;
    using ECue=Vectra::EKitchenCue;
    enum class EDrink { Empty, Pouring, Coffee, Filling, Water, SipCoffee, SipWater };
    enum class EMeal { Empty, Heating, Boiling, Cooking, Ready, Eating, Savor };
    enum class EBowl { Resting, Lifting, Held, Returning };
    constexpr double BowlLift=.44,SingleBite=2.20,MugLift=.45,MugLower=.4;
    enum class ECan { Home, Empty, Filling, Full, Pouring, Return };
    constexpr double SipSpacing=2.52,BiteSpacing=2.64;
    enum class EGrip { None, Beans, Loading, Tank, Filling, Docking, Packet, Tearing, Open, Dropping, Seasoning, AddingEgg };

    const FVector CupHome(5.,168.9,93.75),PanHome(-90.,186.,94.61);
    // The mug and pan are held just below the rim. The tall reservoir
    // needs the full depth of the sink to pass beneath the spout.
    const FVector Tap(-38.,189.,109.55),Basin(-38.,189.,86.75),TankFill(-38.,189.,71.5);
    const FVector Rest(-76.,170.,94.84);
    const FVector ChiliRest(-112.25,170.,91.32);
    constexpr double ChiliPour=.98,EggPlacement=.76;
    constexpr double CupRadius=3.84,PanRadius=8.59;
    // A demitasse keeps the surface visible above the near edge of the rim
    // from the narrow walking aisle. Dimensions and flow volumes scale together.
    constexpr double CupScale=.69;
    const FQuat RackHandle=FRotator(0.,180.,0.).Quaternion();
    constexpr double CupArea=UE_DOUBLE_PI*CupRadius*CupRadius*CupScale*CupScale;
    constexpr double CupDepth=100./CupArea,CoffeeDepth=90./CupArea;
    constexpr double PanDepth=940./(UE_DOUBLE_PI*PanRadius*PanRadius);
    constexpr double CanDepth=260./(UE_DOUBLE_PI*4.28*4.28);
    constexpr int32 Doses=FReservoir::Doses;
    const FJet FaucetCup{Tap,{0.,0.,-94.},.62,1.65,100.};
    const FJet FaucetCan{Tap,{0.,0.,-100.},.62,1.57,260.};
    const FVector WateringCanTip(17.,0.,11.5);
    const FJet FaucetPan{Tap,{0.,0.,-112.},.62,2.,940.};
#include "CookingToast.inl"

    struct FCounter : FPantry
    {
        Vectra::FCoffeeMachine Brewer;
        FJet CoffeeJet{Nozzle,{0.,0.,-42.},1.57,1.65,90.};
        using TToast=Vectra::FCookingToast;
        TToast Toast;
        FToastService Service;
        FVector BreakfastGrip=FVector::ZeroVector;
        TWeakObjectPtr<AActor> Room;
        TWeakObjectPtr<USceneComponent> Drapes[3];
        bool BreezeBound=false,BreezeMoving=false;
        struct FVoice
        {
            TWeakObjectPtr<UAudioComponent> Channel;
            FTimerHandle Cleanup;
            float InitialGain;
        };
        TArray<FVoice> Channels;
        bool Paused=false;
        TWeakObjectPtr<UAudioComponent> Simmer;
        Vectra::FKitchenLoop SimmerLoop;
        TWeakObjectPtr<UAudioComponent> DoorSounds[2];
        double NextSimmer=0.;
        USceneComponent *Cup=nullptr,*Pot=nullptr,*Sticks=nullptr,*Noodles=nullptr,*Garnish=nullptr;
        USceneComponent *Pouch=nullptr,*Spice=nullptr;
        USceneComponent* EggHalves[2]{};
        UProceduralMeshComponent *Drizzle=nullptr,*BiteFlakes=nullptr;
        UProceduralMeshComponent *CupSurface=nullptr,*Soup=nullptr,*Jet=nullptr,*Splash=nullptr,
            *Vapour=nullptr,*Bubbles=nullptr,*Bite=nullptr,*Ring=nullptr,*DryBlock=nullptr;
        UMaterialInstanceDynamic *DrinkFinish=nullptr,*BrothFinish=nullptr;
        EDrink Drink=EDrink::Empty;
        EMeal Meal=EMeal::Empty;
        EBowl BowlState=EBowl::Resting;
        // One bowl. This endpoint is the source of a lift and the destination
        // of a return. Only a settled bowl can reload on the tray.
        bool RestOnTray=false;
        double BowlTime=0.;
        int32 Bites=0;
        EGrip Grip=EGrip::None;
        FWater CupWave,PanWave,TankWave;
        USceneComponent* Can=nullptr;
        UProceduralMeshComponent *CanSurface=nullptr,*CanBody=nullptr;
        UProceduralMeshComponent* DampSoil[2]{};
        int32 DampStep[2]{};
        bool PouringLeft=false,WithBasil=false;
        double HerbAge=2.;
        FVector HerbOrigin=FVector::ZeroVector;
        UProceduralMeshComponent* BasilLeaves=nullptr;
        ECan CanState=ECan::Home;
        FWater CanWave;
        FVector CanStart=FVector::ZeroVector;
        FQuat CanRotation=FQuat::Identity;
        double CanTime=0.;
        FVector StartGrip=FVector::ZeroVector;
        FVector Soil=FVector::ZeroVector;
        bool MugHeld=false,PlacingMug=false,MugRestOnTray=false;
        bool CanStoredFull=false,HasBeans=true,HasNoodles=true;
        double LiftTime=0.;
        bool DoorsOpen[2]{};
        int32 Shots=0;
        double Slide[2]{},HeldFor=0.;
        bool Loaded=false;
        double D=0.,M=0.,Clock=0.,NextSteam=0.;
        int32 SteamSources=0;
        bool LastCoffee=false,LastExtraction=false,Chili=false,WithEgg=false;
        int32 LastSoup=0;

        void Advance(double Delta,FVector Eye,bool Muted);
        void Draw(double Delta,FVector Eye,FVector Aim,bool Reduced);
        void DrawPantry(double Delta,FVector Eye,FVector Aim,bool Reduced);
        bool Use(FVector Eye,FVector Aim,bool Pressed,bool Muted,FString& Prompt,FString& Status,
                 Vectra::FCompanySimulation& Sim,bool TrayAvailable);
        bool Sipping() const { return Drink==EDrink::SipCoffee || Drink==EDrink::SipWater; }
        // While carrying, this anchor is the lift source or set-down destination.
        bool MugOnTray() const { return MugRestOnTray && !MugHeld; }
        FVector MugRest() const { return MugRestOnTray ? Vectra::FKitchen::Tray() : CupHome; }
        bool HoldingBowl() const { return BowlState!=EBowl::Resting; }
        bool BowlOnTray() const { return RestOnTray && !HoldingBowl(); }
        FVector BowlRest() const { return RestOnTray ? Vectra::FKitchen::Tray() : PanHome; }
        bool TakingBite() const { return Meal==EMeal::Savor && M<SingleBite; }
        bool PanFilling() const { return Meal==EMeal::Heating && M<3.48; }
        bool Holding() const { return MugHeld || HoldingBowl() || Drink==EDrink::Filling || CanState!=ECan::Home ||
            Grip!=EGrip::None || Sipping() || Meal==EMeal::Eating; }
        void MoveCan(ECan Next)
        {
            CanStart=Can->GetRelativeLocation();
            CanRotation=Can->GetRelativeRotation().Quaternion();
            CanState=Next;
            CanTime=0.;
        }
        void Hold(EGrip Next) { Grip=Next; HeldFor=0.; }

        void UpdateSoil(const Vectra::FCompanySimulation& Sim)
        {
            // Soil follows its own pot during preview, undo and room changes.
            for(int32 I=0;I<2;++I)
            {
                const bool Desk=I==1;
                if(DampSoil[I]->GetAttachParent()==Room->GetRootComponent())
                {
                    auto* Planter=Room->FindComponentByTag<USceneComponent>(Desk ? TEXT("HomeDeskPlant") : TEXT("HomePlant"));
                    if(!Planter || !DampSoil[I]->AttachToComponent(Planter,FAttachmentTransformRules::KeepRelativeTransform)) continue;
                    DampSoil[I]->SetRelativeLocation({0.,0.,Desk ? 11.035 : 9.69});
                }
                const double Age=Sim.PlantAgeDays(Desk);
                // Initial timestamp zero means untouched. Replacement plants
                // arrive freshly potted. Surface moisture dries in 18 game hours.
                const bool Watered=Sim.ElapsedSeconds()-Age*Vectra::HouseholdDay>1.e-5;
                int32 Level=Watered ? FMath::RoundToInt(24.*(1.-Ease(Age,0.,.75))) : 0;
                if(CanState==ECan::Pouring && Desk==PouringLeft)
                {
                    // The first drops land 0.16 s after the jet starts.
                    Level=FMath::Max(DampStep[I],FMath::RoundToInt(24.*Ease(CanTime,.60,1.34)));
                }
                if(Level==DampStep[I]) continue;
                DampStep[I]=Level;
                if(Level>0)
                {
                    const double Radius=(Desk ? 5.7 : 4.25)*FMath::Sqrt(Level/24.);
                    DampSoil[I]->SetRelativeScale3D({Radius,Radius,1.});
                }
                DampSoil[I]->SetVisibility(Level>0);
            }
        }

        void Build(AActor* Office,UStaticMesh* Cube,UStaticMesh* Cylinder,UStaticMesh* Ball,UMaterialInterface* Surface)
        {
            Room=Office;
            FBuilder B{Office,Surface,LoadObject<UMaterialInterface>(nullptr,
                TEXT("/Engine/EngineDebugMaterials/M_SimpleUnlitTranslucent.M_SimpleUnlitTranslucent"))};
            auto* Root=Office->GetRootComponent();
            auto* Enamel=B.Finish({.77f,.68f,.51f},.23f);
            auto* Ink=B.Finish({.013f,.021f,.025f});
            auto* Copper=B.Finish({.52f,.138f,.027f},.26f,.16f);
            auto* Metal=B.Finish({.57f,.56f,.52f},.23f,.75f);
            auto* Teal=B.Finish({.02f,.17f,.154f},.22f);
            auto* Hot=B.Finish({1.f,.144f,.012f},.39f,.02f,1.7f);
            auto* Bamboo=B.Finish({.58f,.265f,.08f});
            auto* EggNoodle=B.Finish({.79f,.434f,.104f},.29f);
            Cup=B.Group(CupHome);
            Cup->SetRelativeScale3D(FVector(CupScale));
            // Small long-reach indoor can. The open neck and rolled lip fit
            // under the tap with the bottom just inside the basin.
            Can=B.Group(Vectra::FKitchen::CanHome());
            FShape Body,Brass;
            Body.Revolve(FVector::ZeroVector,{{0.,0.},{4.12,0.},{4.43,.28},{4.55,.91},{4.54,8.35},{4.4,8.92},
                {3.42,9.6},{3.06,9.7},{3.04,10.13},{2.82,10.13},{2.8,9.44},{4.24,8.46},
                {4.29,.53},{0.,.53}});
            Body.Tube({{-4.,0.,2.},{-6.8,0.,2.47},{-8.,0.,3.7},{-8.2,0.,7.4},
                {-7.55,0.,8.8},{-6.6,0.,9.26},{-3.68,0.,8.94}},.58,FVector::RightVector,12);
            Brass.Tube({{4.,0.,1.52},{6.,0.,1.94},{9.4,0.,4.83},{14.3,0.,10.4},
                {15.66,0.,11.32},WateringCanTip},.44,FVector::RightVector,12);
            Brass.Tube({{16.28,0.,11.4},WateringCanTip},.56,FVector::RightVector,14);
            Brass.Revolve(FVector::ZeroVector,{{3.05,10.02},{3.15,10.16},{3.04,10.29},{2.81,10.24},{2.8,10.11}},30);
            Brass.Revolve(FVector::ZeroVector,{{4.51,.57},{4.6,.69},{4.6,.94},{4.55,1.02}},36);
            CanBody=B.Skin(Can,Teal,Body);
            CanBody->SetCastShadow(true);
            B.Skin(Can,B.Finish({.57f,.325f,.104f},.23f,.78f),Brass);
            CanSurface=B.Skin(Can,B.Finish({.10f,.23f,.24f},.085f));
            // The irregular edge sinks into the soil. Keep the existing pebbles
            // exposed and the outer radius inside both ceramic rims.
            FShape Damp;
            Damp.Revolve(FVector::ZeroVector,{{1.,-.065},{.9,.034},{.56,.045},{0.,.036}},26);
            for(FVector& P:Damp.Points)
            {
                const double Edge=1.+.046*FMath::Sin(7.*P.X+3.*P.Y)+.032*FMath::Cos(5.*P.Y-4.*P.X);
                P.X*=Edge;
                P.Y*=Edge;
            }
            auto* WetEarth=B.Finish({.019f,.009f,.004f},.28f);
            for(auto& Patch:DampSoil)
            {
                Patch=B.Skin(Root,WetEarth,Damp);
                Patch->SetVisibility(false);
            }
            DampSoil[1]->SetRelativeLocation({39.,-121.,90.535});
            BuildPantry(B,Cube,Cylinder,Ball,Metal,Enamel,Ink);
            Brewer.Mount(B,Cube);
            Service.Build(B);
            if (auto* Liner=Cast<UMaterialInstanceDynamic>(TankWater->GetMaterial(0)))
                Liner->SetVectorParameterValue(TEXT("Color"),FLinearColor(.17f,.34f,.38f,.36f));
            if (auto* Waterline=Cast<UMaterialInstanceDynamic>(TankSurface->GetMaterial(0)))
            {
                Waterline->SetVectorParameterValue(TEXT("Color"),FLinearColor(.079f,.172f,.19f));
                Waterline->SetScalarParameterValue(TEXT("Metallic"),0.f);
                Waterline->SetScalarParameterValue(TEXT("Roughness"),.086f);
            }
            Pot=B.Group(PanHome);
            Sticks=B.Group(Rest);
            Noodles=B.Group(PanHome);
            Garnish=B.Group(PanHome);

            // A hollow glazed mug with an open thumb loop and a turned foot.
            FShape Mug;
            Mug.Revolve(FVector::ZeroVector,{{0.,.02},{3.38,.02},{3.75,.16},{3.96,.7},{4.21,9.61},{4.13,9.77},
                {3.96,9.79},{CupRadius,9.62},{3.66,1.14},{3.44,.9},{0.,.9}});
            TArray<FVector> Loop;
            for (int32 I=0;I<=20;++I)
            {
                const double A=UE_DOUBLE_PI*I/20.;
                Loop.Add({3.78+3.56*FMath::Sin(A),0.,5.4+2.87*FMath::Cos(A)});
            }
            Mug.Tube(Loop,.59,FVector::RightVector,12);
            Mug.Bead({3.88,0.,8.22},.67,.88);
            Mug.Bead({3.83,0.,2.54},.66,.86);
            B.Skin(Cup,Copper,Mug);
            FShape Band;
            Band.Revolve(FVector::ZeroVector,{{4.19,8.2},{4.21,8.38},{4.22,8.69},{4.17,8.74}});
            Band.Revolve({},{{3.72,.13},{3.87,.28},{3.97,.49},{3.91,.68}},36);
            // The pale return inside the rim makes the dark coffee and
            // shrinking water line distinct from the terracotta glaze.
            Band.Revolve({},{{4.13,9.71},{4.04,9.82},{3.91,9.81},{3.78,9.62},
                {3.77,8.93},{3.84,8.74}},40);
            B.Skin(Cup,Enamel,Band);
            FShape Foam;
            // Coffee foam breaks into scallops and little rafts of bubbles
            // near the wall. Build once in cup space, then follow the fill.
            for (int32 Row=0;Row<4;++Row)
            for (int32 J=0;J<=56;++J)
            {
                const double A=2.*UE_DOUBLE_PI*J/56.;
                const FVector N(FMath::Cos(A),FMath::Sin(A),0.);
                const double Edge=3.05+.28*FMath::Sin(3.*A)+.13*FMath::Cos(7.*A)+.09*FMath::Sin(13.*A);
                const double R=Row==0 ? 3.8 : Row==1 ? 3.58 : Row==2 ? Edge+.06 : Edge;
                const double H=Row==0 ? .13 : Row==1 ? .075 : Row==2 ? .022 : -.07;
                Foam.Vertex(N*R+FVector::UpVector*H,(FVector::UpVector-N*.21).GetSafeNormal(),
                    {-N.Y,N.X,0.},J,56,Row);
            }
            for (int32 I=0;I<24;++I)
            {
                const double A=I/6*1.83+(I%6)*.064;
                const double R=3.49+.112*FMath::Cos(5.*I);
                const double Size=.067+.04*FMath::Sin(8.*I);
                Foam.Bead({R*FMath::Cos(A),R*FMath::Sin(A),.066},Size,.61*Size);
            }
            // Broken tongues of crema curl into the dark centre without a
            // separate translucent layer or a per-frame mesh upload.
            for(int32 I=0;I<3;++I)
            {
                for(int32 Row=0;Row<2;++Row)
                for(int32 J=0;J<=24;++J)
                {
                    const double T=J/24.,A=I*2.1+T*(1.36+I*.31);
                    const double W=.19*FMath::Sin(UE_DOUBLE_PI*T)*(.8+.31*FMath::Sin(13.*T+I));
                    const double R=3.13-(1.27+.36*I)*T+(Row?-W:W);
                    Foam.Vertex({R*FMath::Cos(A),R*FMath::Sin(A),.022},
                        FVector::UpVector,{-FMath::Sin(A),FMath::Cos(A),0.},J,24,Row);
                }
            }
            Crema=B.Skin(Cup,B.Finish({.46f,.193f,.056f},.31f),Foam);

            FRamen::Bowl(B,Pot,PanRadius,Teal,Enamel,Ink);
            FShape Radiant;
            for (double R:{10.1,11.36,12.63})
                Radiant.Revolve(FVector(PanHome.X,PanHome.Y,0.),{{R+.23,94.58},{R-.23,94.58}},56);
            Ring=B.Skin(Root,Hot,Radiant);
            B.Part(Root,Cube,Bamboo,{-84.,170.,94.27},{2.45,6.4,.91});
            FShape Pair;
            for (double Side:{-1.,1.})
                Pair.Tube({{0.,Side*.75,0.},{-17.8,Side*1.62,.2}},.235);
            B.Skin(Sticks,Bamboo,Pair);

            Pouch=B.Group(ChiliRest);
            Spice=B.Group(PanHome);
            auto* Oil=B.Finish({.68f,.025f,.004f},.19f);
            FRamen::Sachet(B,Pouch,B.Finish({.72f,.018f,.006f},.26f,.22f),Enamel);
            FRamen::SlicedEgg(B,B.Group(Vectra::FKitchen::EggSpot()-FVector(0.,0.,2.)),EggHalves,Teal,Enamel);
            DryBlock=FRamen::Meal(B,Noodles,Garnish,Spice,EggNoodle,Oil);
            FShape Herbs;
            for(int I=0;I<2;++I)
            {
                const double Side=I ? -1. : 1.;
                for(int J=0;J<8;++J)
                {
                    const double T=J/7.;
                    const double R=.12+.74*FMath::Sin(T*UE_DOUBLE_PI);
                    Herbs.Bead({Side*(.08+2.68*T),1.3*T,.14*FMath::Sin(T*UE_DOUBLE_PI)},R,.092);
                }
            }
            BasilLeaves=B.Skin(Root,B.Finish({.067f,.291f,.048f},.42f),Herbs);
            BasilLeaves->SetVisibility(false);
            FShape Drops,Bundle,Flakes;
            for(int32 I=0;I<7;++I)
                Drops.Bead({.066*FMath::Sin(I*2.4),0.,-(I+.5)/7.},.11+.04*(I%3),.069);
            Drizzle=B.Skin(Root,Oil,Drops);
            for (int32 I=0;I<4;++I)
            {
                TArray<FVector> Strand;
                for (int32 J=0;J<=28;++J)
                {
                    const double A=UE_DOUBLE_PI*J/28.;
                    const FVector Point(-.67*I+.35*FMath::Sin(A*7.),1.1*FMath::Cos(A),.42-(5.+I)*FMath::Sin(A));
                    Strand.Add(Point);
                    if((J+I*3)%9==4) Flakes.Bead(Point,.265,.21);
                }
                Bundle.Tube(Strand,.21,FVector::ForwardVector);
            }
            Bite=B.Skin(Sticks,EggNoodle,Bundle);
            BiteFlakes=B.Skin(Bite,Oil,Flakes);
            DrinkFinish=B.Finish({.098f,.194f,.21f},.085f);
            BrothFinish=B.Finish({.098f,.194f,.21f},.105f);
            CupSurface=B.Skin(Cup,DrinkFinish);
            Soup=B.Skin(Pot,BrothFinish);
            JetFinish=B.Finish({.37f,.57f,.69f,.27f},.14f,.18f);
            SprayFinish=B.Finish({.66f,.8f,.92f,.46f});
            Jet=B.Skin(Root,JetFinish);
            Splash=B.Skin(Root,SprayFinish);
            Bubbles=B.Skin(Pot,B.Finish({.79f,.91f,.98f,.63f}));
            Vapour=B.Skin(Root,B.Finish({.84f,.86f,.86f,.026f}));
        }

        void StopSounds()
        {
            if (Simmer.IsValid()) Simmer->Stop();
            Simmer.Reset();
            SimmerLoop={};
            NextSimmer=0.;
            UWorld* World=Room.IsValid() ? Room->GetWorld() : nullptr;
            for (auto& Voice:Channels)
            {
                if (World) World->GetTimerManager().ClearTimer(Voice.Cleanup);
                if (auto* Channel=Voice.Channel.Get()) Channel->Stop();
            }
            Channels.Reset();
            for (auto& Door:DoorSounds) Door.Reset();
        }

        void Play(ECue Cue,bool Muted,double Distance,int32 Cabinet=0)
        {
            if (Paused || Muted || !Room.IsValid()) return;
            const float Gain=float(Unit((430.-Distance)/290.));
            Channels.RemoveAll([](const FVoice& Voice){ return !Voice.Channel.IsValid(); });
            const bool Door=Cue==ECue::Cupboard || Cue==ECue::CloseCupboard;
            if (Door && DoorSounds[Cabinet].IsValid()) DoorSounds[Cabinet]->FadeOut(.025f,0.f);
            FTimerHandle Cleanup;
            // Keep breakfast separate from the long noodle pull and chopsticks.
            const bool ToastPlate=Toast.Side==TToast::Plated;
            if(ToastPlate && Cue==ECue::StickDown) Cue=ECue::PanDown;
            const int32 Variant=Cue==ECue::Pour ? Brewer.Code() : ToastPlate && Cue==ECue::Eat ? Cabinet+3 : Cabinet;
            // Spawn at the contact before attenuation is evaluated, including
            // the first strike of a short bowl or mug set-down by the sofa.
            const bool OnTray=(RestOnTray && (Cue==ECue::PanDown || Cue==ECue::StickDown)) ||
                              (MugRestOnTray && Cue==ECue::SetDown);
            if (auto* Channel=Vectra::PlayKitchenCue(Room->GetWorld(),Cue,Gain,Room.Get(),Variant,&Cleanup,OnTray))
            {
                Brewer.Tune(Cue,Channel);
                Channels.Add(FVoice{Channel,Cleanup,Vectra::FxGain(Room->GetWorld())});
                if (Door) DoorSounds[Cabinet]=Channel;
            }
        }

        void Clear()
        {
            StopSounds();
            Paused=false;
            Brewer.SetCode(0);
            Brewer.Apply(CoffeeJet);
            Toast={};
            Service.Hide();
            Pot->SetVisibility(true,true);
            Sticks->SetVisibility(true,true);
            Drink=EDrink::Empty;
            Meal=EMeal::Empty;
            BowlState=EBowl::Resting;
            RestOnTray=false;
            Bites=0;
            BowlTime=0.;
            Chili=WithEgg=WithBasil=false;
            D=M=Clock=NextSteam=0.;
            MugHeld=PlacingMug=MugRestOnTray=CanStoredFull=false;
            CanTime=LiftTime=0.;
            CanState=ECan::Home;
            Can->SetRelativeLocationAndRotation(Vectra::FKitchen::CanHome(),FQuat::Identity);
            CanSurface->SetVisibility(false);
            for(int32 I=0;I<2;++I)
            {
                DampStep[I]=0;
                DampSoil[I]->SetVisibility(false);
            }
            CanWave=FWater{};
            CupWave=FWater{};
            PanWave=FWater{};
            Cup->SetRelativeLocationAndRotation(CupHome,RackHandle);
            Hold(EGrip::None);
            DoorsOpen[0]=DoorsOpen[1]=false;
            Slide[0]=Slide[1]=0.;
            Loaded=false;
            Shots=0;
            TankWave=FWater{};
            Doors[0]->SetRelativeLocation(CoffeeDoor);
            Doors[1]->SetRelativeLocation(RamenDoor);
            Tank->SetRelativeLocation(TankSeat);
            Bag->SetRelativeLocationAndRotation(BeanShelf,FQuat::Identity);
            Packet->SetRelativeLocationAndRotation(PacketShelf,FQuat::Identity);
            PacketSeal->SetRelativeLocationAndRotation(PacketShelf,FQuat::Identity);
            PacketSeal->SetVisibility(true,true);
            Pot->SetRelativeLocationAndRotation(PanHome,FQuat::Identity);
            Noodles->SetRelativeRotation(FQuat::Identity);
            Sticks->SetRelativeLocationAndRotation(Rest,FQuat::Identity);
            Noodles->SetVisibility(false,true);
            Garnish->SetVisibility(false,true);
            BasilLeaves->SetVisibility(false);
            for(int32 I=0;I<2;++I)
            {
                EggHalves[I]->SetRelativeTransform(FTransform(FQuat::Identity,
                    Vectra::FKitchen::EggSpot()+FVector(0.,I ? 2.31 : -2.31,0.)));
                EggHalves[I]->SetVisibility(true,true);
            }
            Pouch->SetVisibility(false,true);
            Spice->SetVisibility(false,true);
            BiteFlakes->SetVisibility(false);
            Drizzle->SetVisibility(false);
            for (auto* Mesh:{CupSurface,Soup,Jet,Splash,Bubbles,Vapour,Bite,Ring,DryBlock}) Mesh->SetVisibility(false);
            for (auto* Mesh:{Crema,HopperBeans,FallingBeans,TankSurface}) Mesh->SetVisibility(false);
            Light->SetVisibility(false);
            TankWater->SetVisibility(false);
        }
    };

    void FCounter::Advance(double Delta,FVector Eye,bool Muted)
    {
        Clock+=Delta;
        Toast.Advance(Delta);
        if(WithBasil && HerbAge<1.) HerbAge+=Delta;
        if(BowlState==EBowl::Lifting || BowlState==EBowl::Returning)
        {
            BowlTime+=Delta;
            if(BowlTime>=BowlLift)
            {
                if(BowlState==EBowl::Lifting) BowlState=EBowl::Held;
                else
                {
                    BowlState=EBowl::Resting;
                    if(Bites==3)
                    {
                        Bites=0;
                        Meal=EMeal::Empty;
                        Toast={};
                        Chili=WithEgg=WithBasil=false;
                    }
                    Play(ECue::PanDown,Muted,(BowlRest()-Eye).Size());
                }
            }
        }
        if(MugHeld)
        {
            LiftTime+=Delta;
            if(PlacingMug && LiftTime>=MugLower)
            {
                PlacingMug=MugHeld=false;
                D=0.; // Let the surface settle after contact.
                Play(ECue::SetDown,Muted,(MugRest()-Eye).Size());
            }
        }
        const double PreviousCan=CanTime;
        CanTime+=Delta;
        if(CanState==ECan::Filling)
        {
            if(PreviousCan<FaucetCan.Start && CanTime>=FaucetCan.Start) Play(ECue::FillCan,Muted,(Tap-Eye).Size());
            if(CanTime>=2.99) CanState=ECan::Full;
        }
        else if(CanState==ECan::Pouring && CanTime>=1.76) CanState=ECan::Empty;
        else if(CanState==ECan::Return && CanTime>=.42)
        {
            CanState=ECan::Home;
            Can->SetRelativeLocationAndRotation(Vectra::FKitchen::CanHome(),FQuat::Identity);
            Play(ECue::CanDown,Muted,(Vectra::FKitchen::CanHome()-Eye).Size());
        }
        const double OldD=D,OldM=M;
        D+=Delta;
        M+=Delta;
        const double PreviousGrip=HeldFor;
        HeldFor+=Delta;
        const double CupDistance=(CupHome-Eye).Size(),PanDistance=(PanHome-Eye).Size();
        switch (Grip)
        {
        case EGrip::Beans: case EGrip::Packet:
            break;
        case EGrip::Loading:
            if (PreviousGrip<.41 && HeldFor>=.41) Play(ECue::Beans,Muted,CupDistance);
            if (HeldFor>=1.23) { Loaded=true; Hold(EGrip::None); }
            break;
        case EGrip::Filling:
            if (PreviousGrip<.65 && HeldFor>=.65) Play(ECue::FillTank,Muted,CupDistance);
            if (HeldFor>=3.08) { Shots=Doses; Hold(EGrip::Tank); HeldFor=1.; }
            break;
        case EGrip::Docking:
            if (HeldFor>=.61)
            {
                Hold(EGrip::None);
                Play(ECue::Tank,Muted,CupDistance);
            }
            break;
        case EGrip::Tearing:
            if (HeldFor>=.49) Hold(EGrip::Open);
            break;
        case EGrip::Dropping:
            if (PreviousGrip<.45 && HeldFor>=.45) Play(ECue::Noodles,Muted,PanDistance);
            if (HeldFor>=1.1) Hold(EGrip::None);
            break;
        case EGrip::Seasoning:
            if (HeldFor>=ChiliPour) Hold(EGrip::None);
            break;
        case EGrip::AddingEgg:
            if (PreviousGrip<.56 && HeldFor>=.56) Play(ECue::Egg,Muted,PanDistance);
            if (HeldFor>=EggPlacement) Hold(EGrip::None);
            break;
        default: break;
        }
        const auto FinishDrink=[&](EDrink NewState)
        {
            Drink=NewState;
            D=0.;
            if (NewState!=EDrink::Coffee) { MugHeld=true; LiftTime=1.; }
        };
        switch (Drink)
        {
        case EDrink::Pouring:
            if (OldD<CoffeeJet.Start && D>=CoffeeJet.Start) Play(ECue::Pour,Muted,CupDistance);
            if (D>=Brewer.Finish())
            {
                --Shots;
                Loaded=false;
                FinishDrink(EDrink::Coffee);
            }
            break;
        case EDrink::Filling:
            if (OldD<FaucetCup.Start && D>=FaucetCup.Start) Play(ECue::FillCup,Muted,CupDistance);
            if (D>=3.21) FinishDrink(EDrink::Water);
            break;
        case EDrink::SipCoffee: case EDrink::SipWater:
            if (OldD<.59 && D>=.59) Play(ECue::Sip,Muted,0.,Drink==EDrink::SipWater ? 2 : 0);
            if (Drink==EDrink::SipCoffee && OldD<SipSpacing+.59 && D>=SipSpacing+.59)
                Play(ECue::Sip,Muted,0.,1);
            if (D>=1.82+(Drink==EDrink::SipCoffee ? SipSpacing : 0.)) FinishDrink(EDrink::Empty);
            break;
        default: break;
        }
        if (Meal==EMeal::Heating)
        {
            if (OldM<FaucetPan.Start && M>=FaucetPan.Start) Play(ECue::FillPan,Muted,PanDistance);
            if (OldM<3.48 && M>=3.48) Play(ECue::PanDown,Muted,PanDistance);
            if (OldM<4.07 && M>=4.07) Play(ECue::Boil,Muted,PanDistance);
            if (M>=5.78) { Meal=EMeal::Boiling; M=0.; }
        }
        else if (Meal==EMeal::Cooking && M>=3.58)
        {
            Meal=EMeal::Ready;
            M=0.;
        }
        else if (Meal==EMeal::Savor)
        {
            // One input starts one lift. A long frame may finish that bite,
            // but cannot start the next or spend another packet.
            if(OldM<.40 && M>=.40) Play(ECue::Eat,Muted,0.,FMath::Max(0,Bites-1));
        }
        else if (Meal==EMeal::Eating)
        {
            for(int I=0;I<3;++I)
                if(OldM<I*BiteSpacing+.40 && M>=I*BiteSpacing+.40) Play(ECue::Eat,Muted,PanDistance,I);
            if (OldM<2.*BiteSpacing+2.19 && M>=2.*BiteSpacing+2.19) Play(ECue::StickDown,Muted,PanDistance);
            if (M>=2.*BiteSpacing+2.22) { Meal=EMeal::Empty; Toast={}; M=0.; Chili=WithEgg=WithBasil=false; }
        }
        const bool Hot=Meal==EMeal::Boiling || Meal==EMeal::Cooking;
        const float SimmerGain=Hot && !Muted ? float(Unit((430.-PanDistance)/290.)*
            (Meal==EMeal::Cooking ? .82-.73*Ease(M,2.30,3.53) : 1.)) : 0.f;
        if (SimmerGain<=.02f)
        {
            if (Simmer.IsValid()) Simmer->FadeOut(.09f,0.f);
            Simmer.Reset();
            if (!Hot && (SimmerLoop.Recording.Num() || SimmerLoop.Tail.Num())) SimmerLoop={};
            NextSimmer=0.;
        }
        else if (Clock>=NextSimmer)
        {
            Simmer=Vectra::UpdateSimmer(Room->GetWorld(),Simmer.Get(),SimmerGain,Room.Get(),SimmerLoop);
            NextSimmer=Clock+(Simmer.IsValid() ? .125 : 1.);
        }
    }

    // Lift the bottom over the sink's raised trim before lowering it under
    // the mixer. Only one vessel can use this path at a time.
    FVector ToSink(FVector Home,double T,double ReturnAt)
    {
        const double A=Ease(T,.08,.5)-Ease(T,ReturnAt+.1,ReturnAt+.55);
        const double Lift=Ease(T,0.,.14)-Ease(T,.43,.61)
            +Ease(T,ReturnAt,ReturnAt+.15)-Ease(T,ReturnAt+.48,ReturnAt+.68);
        // Bring the mug out past the tank before sliding it to the tap.
        const double ClearTank=Home.X>0. ? -48.*A*(1.-A) : 0.;
        return FMath::Lerp(Home,Basin,A)+FVector(0.,ClearTank,5.5*Lift);
    }

    void Liquid(UProceduralMeshComponent* Mesh,FWater& Wave,FVector P,double R,double Floor,double Depth,
        double Flow,double Heat,double Delta,double Clock,FVector2D Tilt=FVector2D::ZeroVector,
        UProceduralMeshComponent* Wall=nullptr)
    {
        if (Depth<.01)
        {
            Mesh->SetVisibility(false);
            if (Wall) Wall->SetVisibility(false);
            Wave=FWater{};
            return;
        }
        Wave.Step(Delta,P,R,Depth,Flow,Heat,Clock);
        const FVector2D Grade=Wave.Lean+Tilt;
        FShape Top;
        constexpr int32 Sides=FReservoir::Sides;
        constexpr int32 Count=FWater::Rings;
        const double Limit=Wall ? FReservoir::Rim-Floor-.16 : 8.45;
        // Map the concentric wave rings onto the cartridge section. Their
        // fractional areas remain the same, so the zero-mean wave still fits.
        FReservoir::FRim Profile[Sides+1];
        for (int32 J=0;J<=Sides;++J)
        {
            if (Wall) Profile[J]=FReservoir::Edge(J);
            else
            {
                const double A=2.*UE_DOUBLE_PI*J/Sides;
                const FVector N(FMath::Cos(A),FMath::Sin(A),0.);
                Profile[J]={N*R,N};
            }
        }
        double SurfaceZ[Count+1];
        Wave.Surface(SurfaceZ,R,Depth);
        for (int32 I=Count;I>=0;--I)
        {
            const int32 Next=FMath::Min(Count,I+1);
            const double Rise=I ? (SurfaceZ[Next]-SurfaceZ[I-1])*Count/(Next-I+1) : 0.;
            // Wetting at the wall gives the liquid a narrow curved glint.
            // The inner rings retain the displacement from the wave solver.
            const double Meniscus=I==Count ? .083*FMath::Min(1.,Depth/.31) : 0.;
            for (int32 J=0;J<=Sides;++J)
            {
                const FVector N=Profile[J].Normal,XY=Profile[J].Position*(double(I)/Count);
                const double Slope=(Rise+Meniscus*Count)/(N|Profile[J].Position);
                double Z=Depth+SurfaceZ[I]+Grade.X*XY.X+Grade.Y*XY.Y+Meniscus;
                FVector Normal(-Grade.X-Slope*N.X,-Grade.Y-Slope*N.Y,1.);
                if (Heat>0.)
                {
                    const double X=32.*Clock+XY.X,Y=4.*XY.Y;
                    Z+=Heat*.06*FMath::Sin(X)*FMath::Sin(Y);
                    Normal.X-=Heat*.06*FMath::Cos(X)*FMath::Sin(Y);
                    Normal.Y-=Heat*.24*FMath::Sin(X)*FMath::Cos(Y);
                }
                Top.Vertex({XY.X,XY.Y,Floor+FMath::Clamp(Z,.015,Limit)},Normal.GetSafeNormal(),
                    FVector(-N.Y,N.X,N.Y*Normal.X-N.X*Normal.Y).GetSafeNormal(),J,Sides,Count-I);
            }
        }
        if (Wall)
        {
            // The transparent tank needs only a skirt. Its upper edge shares
            // the exact displaced rim of the liquid, leaving one free surface.
            FShape Skirt;
            for (int32 Row=0;Row<2;++Row)
            for (int32 J=0;J<=Sides;++J)
            {
                FVector Edge=Top.Points[J];
                if (!Row) Edge.Z=Floor;
                const FVector Normal=Profile[J].Normal;
                Skirt.Vertex(Edge,Normal,{-Normal.Y,Normal.X,0.},J,Sides,Row);
                // Glossy edge viewed through the front of the clear cartridge.
                FVector Lip=Top.Points[J];
                if (!Row) Lip.Z=FMath::Max(Floor,Lip.Z-.105);
                Top.Vertex(Lip+Normal*.008,(Normal+FVector::UpVector*.48).GetSafeNormal(),
                    {-Normal.Y,Normal.X,0.},J,Sides,Row);
            }
            Skirt.Write(Wall);
            Wall->SetVisibility(true);
        }
        Top.Write(Mesh);
        Mesh->SetVisibility(true);
    }

    double Stream(UProceduralMeshComponent* Jet,UProceduralMeshComponent* Splash,const FJet& Flow,
        double T,double Level,bool Reduced,bool Espresso=false,double Clearance=2.32)
    {
        const double Fall=Flow.Flight(Level);
        const double First=FMath::Max(0.,T-Flow.Start-Flow.Duration);
        const double Last=FMath::Min(Fall,T-Flow.Start);
        if (Last<=First)
        {
            Jet->SetVisibility(false); Splash->SetVisibility(false);
            return 0.;
        }
        FShape Water,Drops;
        constexpr int32 Sides=10;
        for (int32 I=0;I<=16;++I)
        {
            const double F=FMath::Lerp(First,Last,I/16.);
            const double Phase=Reduced ? 0. : 41.*(T-F);
            const double Width=Flow.Radius(F)*(1.+.061*FMath::Cos(Phase)+.031*FMath::Sin(2.2*Phase));
            const FVector Tangent=(Flow.Velocity-FVector(0.,0.,Gravity*F)).GetSafeNormal();
            const FVector Axis=(Tangent^FVector::ForwardVector).GetSafeNormal();
            const FVector Across=Axis^Tangent;
            const FVector Center=Flow.At(F)+FVector(.12*FMath::Sin(Phase),.075*FMath::Sin(1.7*Phase),0.)*Width*(F/Fall);
            for (int32 J=0;J<=Sides;++J)
            {
                const double A=2.*UE_DOUBLE_PI*J/Sides;
                const FVector N=Across*FMath::Cos(A)+Axis*FMath::Sin(A);
                Water.Vertex(Center+N*Width,N,Tangent,J,Sides,I);
            }
            // A narrow highlight follows the jet's changing cross section.
            for (int32 J=0;J<=1;++J)
            {
                const double A=1.88+.32*J+.18*FMath::Sin(Phase*.72);
                const FVector N=Across*FMath::Cos(A)+Axis*FMath::Sin(A);
                Drops.Vertex(Center+N*Width*1.015,N,Tangent,J,1,I);
            }
        }
        Water.Write(Jet);
        Jet->SetVisibility(true);
        const bool Impact=Last>=Fall;
        if (Impact && !Reduced)
        {
            const double Radius=Flow.Radius(Fall);
            for (int32 I=0;I<7;++I)
            {
                // Each droplet holds its direction throughout a ballistic
                // arc. Shorter arcs keep the espresso drops in the cup.
                const double Life=(Espresso ? .053 : .082)+.005*(I%5);
                const double Age=FMath::Fmod(T-Flow.Start-Fall+I*.014,Life);
                const double A=I*2.4+4.*(T-Age);
                const double R=Radius+Age*FMath::Min(Espresso ? 11. : 12.+I,(Clearance-Radius)/Life);
                const double Size=(Espresso ? .055 : .09)*(.79+.21*FMath::Cos(4.3*I))*
                    FMath::Max(.015,FMath::Sin(UE_DOUBLE_PI*Age/Life));
                const double Z=.5*Gravity*Age*(Life-Age);
                Drops.Bead(Flow.At(Fall)+FVector(R*FMath::Cos(A),R*FMath::Sin(A),Z),
                    Size,Size*(1.+FMath::Abs(.5*Life-Age)*14.));
            }
        }
        Drops.Write(Splash);
        Splash->SetVisibility(true);
        return Impact ? 1. : 0.;
    }

    void Steam(FShape& Fog,FVector Start,double Time,double Width,int32 Count)
    {
        for (int32 I=0;I<Count;++I)
        {
            const double A=I*2.4+Time*.18;
            const FVector Origin=Start+FVector(Width*FMath::Cos(A),Width*FMath::Sin(A),0.);
            // A shared draft carries the upper plume away from the cup.
            // Local eddies rise at different rates and break up its outline.
            const double Draft=1.49+.71*FMath::Sin(.83*Time);
            const double Height=8.9+1.37*I+1.42*FMath::Sin(A+Time*1.35);
            for (int32 J=0;J<=22;++J)
            {
                const double U=J/22.,Z=U*Height;
                const double Phase=Z*.51-Time*(3.42+.14*I)+A;
                const double Curl=FMath::Sin(Phase);
                const FVector Center=Origin+FVector(.09*Z*Curl+U*U*Draft,.081*Z*FMath::Cos(Phase),Z);
                // Several fine, fading filaments in place of a broad ribbon.
                const double Radius=.003+FMath::Square(FMath::Sin(UE_DOUBLE_PI*U))*
                    (.21+.084*FMath::Cos(Phase*1.7)+.17*U);
                for (int32 K=0;K<=6;++K)
                {
                    const double Angle=K*UE_DOUBLE_PI/3.;
                    const FVector N(FMath::Cos(Angle),FMath::Sin(Angle),0.);
                    Fog.Vertex(Center+FVector(N.X*(1.+.27*Curl),N.Y*(1.-.27*Curl),0.)*Radius,
                        N,{-N.Y,N.X,0.},K,6,J);
                }
            }
        }
    }

    void FCounter::DrawPantry(double Delta,FVector Eye,FVector Aim,bool Reduced)
    {
        for (int32 I=0;I<2;++I)
        {
            const double Goal=DoorsOpen[I] ? 1. : 0.;
            if (Slide[I]==Goal) continue;
            Slide[I]=Reduced ? Goal : FMath::FInterpConstantTo(Slide[I],Goal,Delta,2.63);
            Doors[I]->SetRelativeLocation((I==0 ? CoffeeDoor : RamenDoor)+FVector(0.,0.,35.7*Ease(Slide[I],0.,1.)));
        }
        const FQuat View=Aim.Rotation().Quaternion();
        const FQuat Facing=View*FRotator(0.,-90.,0.).Quaternion();
        const double Settle=Reduced ? 0. : .21*FMath::Sin(Clock*2.41);
        const FVector Hand=Eye+View.RotateVector({43.,14.,-9.3+Settle});
        const bool Loading=Grip==EGrip::Loading;
        const bool Opening=Grip==EGrip::Tearing;
        const bool Tipping=Grip==EGrip::Dropping;
        // Keep the tail toward the aisle, away from the cupboard lip. The
        // pouch seam and falling beans use the same point above the hopper.
        const FQuat BeanTilt(FVector::ForwardVector,-2.11);
        const auto PlaceBag=[&](USceneComponent* Piece,FVector Shelf,bool Taken,bool Tilt,FVector Over)
        {
            FVector P=Shelf;
            FQuat Q=FQuat::Identity;
            if (Taken)
            {
                const double Lift=(Grip==EGrip::Packet || Grip==EGrip::Beans) ? Ease(HeldFor,0.,.44) : 1.;
                P=FMath::Lerp(Shelf,Hand,Lift);
                Q=FQuat::Slerp(Q,Facing,Lift);
                if (Tilt)
                {
                    const double Above=Ease(HeldFor,0.,.42);
                    P=FMath::Lerp(StartGrip,Over,Above);
                    if(!Reduced && !Loading) P.Z+=16.*Above*(1.-Above);
                    Q=FQuat::Slerp(Facing,Loading ? BeanTilt : FQuat(FVector::ForwardVector,2.72),Above);
                }
            }
            Piece->SetRelativeLocationAndRotation(P,Q);
        };
        const FVector Spout=Hopper+FVector(0.,0.,5.1);
        PlaceBag(Bag,BeanShelf,Loading || Grip==EGrip::Beans,Loading,
            Spout-BeanTilt.RotateVector({0.,0.,11.}));
        PlaceBag(Packet,PacketShelf,Tipping || Opening || Grip==EGrip::Open || Grip==EGrip::Packet,
            Tipping,PanHome+FVector(0.,4.1,27.2));
        const double Tear=Opening ? Ease(HeldFor,.04,.46) : 0.;
        const bool ShowPacket=HasNoodles || Tipping || Opening || Grip==EGrip::Open || Grip==EGrip::Packet;
        const bool ShowBeans=HasBeans || Loading || Grip==EGrip::Beans;
        if(Bag->IsVisible()!=ShowBeans) Bag->SetVisibility(ShowBeans,true);
        if(Packet->IsVisible()!=ShowPacket) Packet->SetVisibility(ShowPacket,true);
        PacketSeal->SetVisibility(ShowPacket && Grip!=EGrip::Open && !Tipping,true);
        PacketSeal->SetRelativeLocationAndRotation(Packet->GetRelativeLocation()+
            Packet->GetRelativeRotation().RotateVector({-7.*Tear,0.,4.38*Tear}),
            Packet->GetRelativeRotation().Quaternion()*FQuat(FVector::RightVector,Tear*.57));
        const double Grind=Drink==EDrink::Pouring ? Ease(D,.1,Brewer.GrindEnd()) : 0.;
        const double Seed=Loaded ? 1.-Grind : Loading ? Ease(HeldFor,.52,1.) : 0.;
        HopperBeans->SetVisibility(Seed>.01);
        HopperBeans->SetRelativeLocation(Hopper-FVector(0.,0.,2.35));
        const double Spread=.55+.45*FMath::Sqrt(Seed);
        HopperBeans->SetRelativeScale3D({Spread,Spread,.24+.76*Seed});
        FallingBeans->SetVisibility(Loading && HeldFor>.42 && HeldFor<1.01);
        if (FallingBeans->IsVisible())
        {
            FShape Falling;
            // Launch from the actual pouch seam. Stop each short trajectory
            // where it reaches the current bed, including the last few beans.
            for (int32 I=0;I<64;++I)
            {
                const double T=HeldFor-.42-.476*(I/63.)-.002*FMath::Sin(7.1*I);
                const double Z=5.1-.5*Gravity*T*T;
                if (T<0. || Z< -1.89+1.52*Seed) continue;
                Falling.Bead(Spout+FVector(1.37*FMath::Cos(I*5.)+9.*T*FMath::Sin(double(I)),
                    .26*FMath::Sin(I*2.)+7.*T*FMath::Cos(double(I)),Z-5.1),.35,.44);
            }
            if (Falling.Points.Num()) Falling.Write(FallingBeans);
            else FallingBeans->SetVisibility(false);
        }
        const bool Filling=Grip==EGrip::Filling;
        const bool Docking=Grip==EGrip::Docking;
        const FVector TankHand=Hand-FVector(0.,0.,FReservoir::Rim*.5);
        FVector TankP=TankSeat;
        if (Grip==EGrip::Tank || Docking)
        {
            const double Out=Docking ? 1.-Ease(HeldFor,0.,.61) : Ease(HeldFor,0.,.43);
            // Clear the check valve and front edge of the guide rails
            // before slewing toward the hand. Reverse this path to seat.
            const FVector Clear=TankSeat+FVector(0.,-23.,2.35);
            const double SlideOut=Ease(Out,.10,.48);
            const double Reach=Ease(Out,.42,1.);
            const FVector Lift=TankSeat+FVector(0.,0.,1.28*Ease(Out,0.,.10));
            TankP=FMath::Lerp(FMath::Lerp(Lift,Clear,SlideOut),Docking ? StartGrip : TankHand,Reach);
        }
        else if (Filling)
        {
            // Lower inside the front half of the cutout, then move under
            // the nozzle. Reverse only after the trailing jet arrives.
            const FVector Lip(-38.,178.,95.);
            const double Over=Ease(HeldFor,0.,.23)-Ease(HeldFor,2.87,3.07);
            const double Lower=Ease(HeldFor,.22,.44)-Ease(HeldFor,2.66,2.88);
            const double In=Ease(HeldFor,.43,.61)-Ease(HeldFor,2.49,2.67);
            TankP=FMath::Lerp(HeldFor<1.5 ? StartGrip : TankHand,Lip,Over);
            TankP.Z=FMath::Lerp(TankP.Z,TankFill.Z,Lower);
            TankP.Y=FMath::Lerp(TankP.Y,TankFill.Y,In);
        }
        Tank->SetRelativeLocation(TankP);
        const double Extract=Drink==EDrink::Pouring ? Ease(D,CoffeeJet.Start-.11,CoffeeJet.Start+CoffeeJet.Duration+.02) : 0.;
        double Depth=(Shots-Extract)*FReservoir::Full/Doses,Force=0.;
        if (Filling)
        {
            const FJet Flow{Tap,{0.,0.,-103.},.65,1.65,(Doses-Shots)*FReservoir::Dose};
            Depth+=Flow.Fill(HeldFor,TankFill.Z+FReservoir::Floor+Depth,FReservoir::Full-Depth);
            Force=Stream(Jet,Splash,Flow,HeldFor,TankP.Z+FReservoir::Floor+Depth,Reduced,false,FReservoir::X-.12);
        }
        if (Filling || Docking || Grip==EGrip::Tank || Drink==EDrink::Pouring ||
            (Depth>.01 && (HeldFor<1.5 || !TankSurface->IsVisible())))
            Liquid(TankSurface,TankWave,TankP,FMath::Sqrt(FReservoir::Area/UE_DOUBLE_PI),FReservoir::Floor,
                Depth,Force,0.,Delta,Clock,FVector2D::ZeroVector,TankWater);
        else if (Depth<=.01) { TankSurface->SetVisibility(false); TankWater->SetVisibility(false); }
        Light->SetVisibility(Loaded && Shots>0 && !Docking && !Filling && Grip!=EGrip::Tank);
    }

    void FCounter::Draw(double Delta,FVector Eye,FVector Aim,bool Reduced)
    {
        const bool Brewing=Drink==EDrink::Pouring;
        const bool Fresh=Drink==EDrink::Filling;
        const bool Coffee=Brewing || Drink==EDrink::Coffee || Drink==EDrink::SipCoffee;
        const bool HasCup=Coffee || Fresh || Drink==EDrink::Water || Drink==EDrink::SipWater;
        const bool Individual=Meal==EMeal::Savor;
        const bool Cooking=Meal==EMeal::Cooking, Eating=Meal==EMeal::Eating || Individual;
        const bool Toasting=Toast.Side!=TToast::Off;
        if(Pot->IsVisible()==Toasting)
        {
            Pot->SetVisibility(!Toasting,true);
            Sticks->SetVisibility(!Toasting,true);
            if(!Toasting) Service.Hide();
        }
        const bool Bowl=!Toasting && (Cooking || Meal==EMeal::Ready || Eating);
        const FQuat View=Aim.Rotation().Quaternion();
        const bool Espresso=Drink==EDrink::SipCoffee;
        const double SipTime=Espresso && D>=SipSpacing ? D-SipSpacing : D;
        const double Sip=Sipping() ? Ease(SipTime,.02,.61)-Ease(SipTime,1.19,1.8) : 0.;
        const double Tip=Sipping() ? Ease(SipTime,.44,1.09)-Ease(SipTime,1.2,1.57) : 0.;
        const FVector NearCup=Eye+View.RotateVector(Reduced ? FVector(44.,5.,-12.) : FVector(23.,3.,-9.));
        const double Weight=Reduced || !HasCup ? 0. : .32*(Sipping() ? 1.-Ease(D,.65,Espresso ? SipSpacing+1.4 : 1.4) : 1.);
        const double Resting=Reduced ? 0. : .16*FMath::Sin(Clock*2.41);
        const FVector Hand=Eye+View.RotateVector({32.,12.,-13.-Weight+Resting});
        FVector CupP=MugRest();
        double CupReach=0.;
        if(Fresh)
        {
            CupReach=Ease(D,0.,.45);
            CupP=ToSink(CupHome,FMath::Min(D,2.49),2.49);
            const double Away=Ease(D,2.49,3.19);
            CupP=FMath::Lerp(CupP,Hand,Away);
            CupP.Z+=24.*Away*(1.-Away);
        }
        else if(MugHeld)
        {
            const double Held=PlacingMug ? 1.-Ease(LiftTime,0.,MugLower) : Ease(LiftTime,0.,MugLift);
            CupReach=Held;
            CupP=FMath::Lerp(CupP,Hand,Held);
            if(MugRestOnTray && !Reduced) CupP.Z+=20.*Held*(1.-Held);
            CupP=FMath::Lerp(CupP,NearCup,Sip);
        }
        FVector PotP=PanFilling() ? ToSink(PanHome,M,2.8) : BowlRest();
        FQuat PotAngle=FQuat::Identity;
        double Carried=0.;
        if(HoldingBowl())
        {
            const double Travel=Ease(BowlTime,0.,BowlLift);
            Carried=BowlState==EBowl::Returning ? 1.-Travel : Travel;
            // Keep both handles level during a turn or a seat transition.
            // Looking at the ceiling lowers the bowl out of view.
            FRotator Facing=Aim.Rotation();
            Facing.Pitch=FMath::Clamp(Facing.Pitch,-67.,12.);
            const FVector Cradle=Eye+Facing.RotateVector({41.,-8.,-18.});
            PotP=FMath::Lerp(BowlRest(),Cradle,Carried);
            PotP.Z+=(Reduced ? 0. : 22.)*Carried*(1.-Carried);
            const FQuat HeldAngle=FRotator(0.,Facing.Yaw-90.,0.).Quaternion();
            PotAngle=FQuat::Slerp(FQuat::Identity,HeldAngle,Carried);
        }
        const FVector TiltAxis=FRotator(0.,Aim.Rotation().Yaw,0.).RotateVector(FVector::RightVector);
        const FQuat SipAngle(TiltAxis,-Tip*(Reduced?.38:.93));
        // The loop stays on the drinker's right through a turn or a sip.
        const FQuat Handle=FRotator(0.,Aim.Rotation().Yaw+90.,0.).Quaternion();
        const FQuat CupAngle=SipAngle*FQuat::Slerp(RackHandle,Handle,CupReach);
        Cup->SetRelativeLocationAndRotation(CupP,CupAngle);
        Pot->SetRelativeLocationAndRotation(PotP,PotAngle);
        // Liquid acceleration is measured on the room axes.
        Soup->SetRelativeRotation(PotAngle.Inverse());
        Ring->SetVisibility(Toast.Hot() || (Meal==EMeal::Heating && M>=3.48) || Meal==EMeal::Boiling || Cooking);
        const double Boil=Meal==EMeal::Heating ? Ease(M,4.06,5.73) :
            Meal==EMeal::Boiling ? 1. : Cooking ? .85-.64*Ease(M,2.3,3.56) : 0.;
        // Clamp the shared three-bite animation to this one portion. Time
        // spent watching TV never starts the next lift or drains more broth.
        const double EatingFor=Individual ? (Bites-1)*BiteSpacing+FMath::Min(M,SingleBite) :
            Eating ? M : 0.;
        const double BiteTime=FMath::Fmod(EatingFor,BiteSpacing);
        const double Eat=(Ease(EatingFor,.72,1.69)+Ease(EatingFor,BiteSpacing+.72,BiteSpacing+1.69)
            +Ease(EatingFor,2.*BiteSpacing+.72,2.*BiteSpacing+1.69))/3.;
        const double NoodleRise=Cooking ? Ease(M,.66,1.3) : Bowl ? 1. : 0.;
        double CupLevel=HasCup ? Coffee ? CoffeeDepth : CupDepth : 0.;
        double PanLevel=Meal==EMeal::Empty ? 0. : (PanDepth+2.49*NoodleRise)*(1.-Eat);
        double TapForce=0.,PanForce=0.;
        if (Brewing || Fresh)
        {
            const auto& Flow=Brewing ? CoffeeJet : FaucetCup;
            CupLevel=Flow.Fill(D,(Brewing?CupHome.Z:Basin.Z)+.9*CupScale,CupLevel);
            TapForce=Stream(Jet,Splash,Flow,D,CupP.Z+.9*CupScale+CupLevel,Reduced,Brewing);
        }
        else if(CanState==ECan::Filling || CanState==ECan::Pouring)
        {
            // The can owns the shared stream while in use.
        }
        else if (PanFilling())
        {
            PanLevel=FaucetPan.Fill(M,Basin.Z+.88,PanDepth);
            PanForce=Stream(Jet,Splash,FaucetPan,M,PotP.Z+.88+PanLevel,Reduced,false,PanRadius-.3);
        }
        else if (Grip!=EGrip::Filling) { Jet->SetVisibility(false); Splash->SetVisibility(false); }
        if (Coffee!=LastCoffee)
        {
            DrinkFinish->SetVectorParameterValue(TEXT("Color"),Coffee
                ? Brewer.CupColor() : FLinearColor(.098f,.194f,.21f));
            LastCoffee=Coffee;
        }
        if (Brewing!=LastExtraction)
        {
            JetFinish->SetVectorParameterValue(TEXT("Color"),Brewing
                ? Brewer.JetColor() : FLinearColor(.37f,.57f,.69f,.27f));
            SprayFinish->SetVectorParameterValue(TEXT("Color"),Brewing
                ? FLinearColor(.186f,.056f,.011f,.93f) : FLinearColor(.66f,.8f,.92f,.46f));
            LastExtraction=Brewing;
        }
        DrawPantry(Delta,Eye,Aim,Reduced);
        // Keep the resting body grounded without invalidating shadow pages
        // each frame from the carried can, moving water and narrow spout.
        if(CanBody->CastShadow!=(CanState==ECan::Home))
            CanBody->SetCastShadow(CanState==ECan::Home);
        if(CanState==ECan::Home && CanStoredFull && !CanSurface->IsVisible())
        {
            Liquid(CanSurface,CanWave,Vectra::FKitchen::CanHome(),4.28,.53,CanDepth,0.,0.,Delta,Clock);
        }
        else if(CanState!=ECan::Home)
        {
            const FVector GripPoint=Eye+View.RotateVector({41.,16.,-18.});
            const FQuat GripAngle=FRotator(0.,Aim.Rotation().Yaw-27.,0.).Quaternion();
            const double T=CanTime;
            const double Lift=Ease(T,0.,.38);
            FVector Center=FMath::Lerp(CanStart,GripPoint,Lift);
            FQuat Angle=FQuat::Slerp(CanRotation,GripAngle,Lift);
            double Level=CanState==ECan::Full || (CanState==ECan::Return && CanStoredFull) ? CanDepth : 0., Force=0.;
            if(CanState==ECan::Filling)
            {
                const double In=Ease(T,0.,.55)-Ease(T,2.42,2.97);
                Center=FMath::Lerp(T<1. ? CanStart : GripPoint,Basin,In);
                Angle=FQuat::Slerp(T<1. ? CanRotation : GripAngle,FQuat::Identity,In);
                Level=FaucetCan.Fill(T,Basin.Z+.53,CanDepth);
                Force=Stream(Jet,Splash,FaucetCan,T,Center.Z+.53+Level,Reduced,false,3.7);
            }
            else if(CanState==ECan::Pouring)
            {
                // Rotate around the spout while the stream is flowing. The
                // soil target follows the actual pot, including the high shelf.
                const double Reach=Ease(T,0.,.42)-Ease(T,1.38,1.75);
                const double Pour=Ease(T,.18,.48)-Ease(T,1.24,1.47);
                const FVector Edge=Soil+FVector(0.,0.,21.);
                const FQuat PourAngle=FRotator((Reduced ? -19. : -33.)*Pour,(Soil-Eye).Rotation().Yaw,0.).Quaternion();
                Angle=FQuat::Slerp(T<1. ? CanRotation : GripAngle,PourAngle,Reach);
                Center=FMath::Lerp(T<1. ? CanStart : GripPoint,Edge-Angle.RotateVector(WateringCanTip),Reach);
                const FJet WaterJet{Edge,{0.,0.,-55.},.44,.74,260.};
                Level=CanDepth*(1.-Unit((T-WaterJet.Start)/WaterJet.Duration));
                Stream(Jet,Splash,WaterJet,T,Soil.Z+.12,Reduced);
            }
            else if(CanState==ECan::Return)
            {
                Center=FMath::Lerp(CanStart,Vectra::FKitchen::CanHome(),Lift);
                Angle=FQuat::Slerp(CanRotation,FQuat::Identity,Lift);
            }
            Can->SetRelativeLocationAndRotation(Center,Angle);
            const FVector LocalUp=Angle.UnrotateVector(FVector::UpVector);
            Liquid(CanSurface,CanWave,Center,4.28,.53,Level,Force,0.,Delta,Clock,
                {-LocalUp.X/LocalUp.Z,-LocalUp.Y/LocalUp.Z});
        }
        // The grip owns the pour. Starting a bite resets the meal timer,
        // so using that clock would replay the sachet on every lift.
        const bool PourOil=Grip==EGrip::Seasoning && !Reduced;
        const bool ShowOil=Chili && (!PourOil || HeldFor>=.55);
        const bool ShowPouch=(!Toasting && !Chili && Meal==EMeal::Ready && !HoldingBowl() && !RestOnTray) || PourOil;
        Pouch->SetVisibility(ShowPouch,true);
        if(ShowPouch)
        {
            const double Over=PourOil ? Ease(HeldFor,.04,.4) : 0.;
            const double Roll=PourOil ? Ease(HeldFor,.19,.41) : 0.;
            const FVector Center=FMath::Lerp(ChiliRest,PanHome+FVector(-2.,-1.,20.),Over)
                +FVector(0.,0.,34.*Over*(1.-Over));
            const FQuat Angle(FVector::ForwardVector,-1.29*Roll);
            Pouch->SetRelativeLocationAndRotation(Center,Angle);
            Pouch->SetRelativeScale3D(FVector(PourOil ? 1.-.99*Ease(HeldFor,.79,ChiliPour) : 1.));
        }
        const bool Flowing=PourOil && HeldFor>.42 && HeldFor<.79;
        Drizzle->SetVisibility(Flowing);
        if(Flowing)
        {
            const FVector Lip=Pouch->GetRelativeTransform().TransformPosition({0.,4.49,0.});
            const double Fall=Lip.Z-(PotP.Z+PanLevel+1.01);
            const auto Drop=[&](double At){ return FMath::Min(Fall,.5*Gravity*FMath::Square(FMath::Max(0.,HeldFor-At))); };
            const double Top=Drop(.65),Bottom=Drop(.42);
            Drizzle->SetRelativeLocation(Lip-FVector(0.,0.,Top));
            Drizzle->SetRelativeScale3D({1.,1.,FMath::Max(.001,Bottom-Top)});
        }
        const int32 Flavor=ShowOil ? 2 : Bowl && (!Cooking || M>.69) ? 1 : 0;
        if (Flavor!=LastSoup)
        {
            BrothFinish->SetVectorParameterValue(TEXT("Color"),ShowOil ? FLinearColor(.61f,.036f,.005f) :
                Flavor==1 ? FLinearColor(.68f,.16f,.017f) : FLinearColor(.098f,.194f,.21f));
            LastSoup=Flavor;
        }
        // A tilted vessel keeps the free surface level with the room. Drain
        // the mug during the sip, then return it to the same footprint.
        const FVector Up=CupAngle.UnrotateVector(FVector::UpVector);
        const FVector2D Tilt(-Up.X/Up.Z,-Up.Y/Up.Z);
        if (Sipping()) CupLevel*=1.-(Espresso ? .47*Ease(D,.62,1.17)+.53*Ease(D,SipSpacing+.62,SipSpacing+1.17) :
                                        Ease(D,.62,1.17));
        CupLevel/=CupScale;
        Crema->SetVisibility(Coffee && CupLevel>.35 && !Sipping());
        Crema->SetRelativeLocation({0.,0.,.92+CupLevel});
        Crema->SetRelativeRotation(FRotator(FMath::RadiansToDegrees(CupWave.Lean.X),0.,
            -FMath::RadiansToDegrees(CupWave.Lean.Y)));
        if (HasCup && (MugHeld || Brewing || Fresh || Sipping() || D<1.5 || !CupSurface->IsVisible()))
            Liquid(CupSurface,CupWave,CupP,CupRadius,.9,CupLevel,TapForce,0.,Delta,Clock,Tilt);
        else if (!HasCup) CupSurface->SetVisibility(false);
        if (!Toasting && Meal!=EMeal::Empty && (HoldingBowl() || Cooking || Meal==EMeal::Heating || Meal==EMeal::Boiling ||
            Meal==EMeal::Eating || M<1.5 || !Soup->IsVisible()))
            Liquid(Soup,PanWave,PotP,PanRadius,.88,PanLevel,PanForce,Boil,Delta,Clock);
        else if (Meal==EMeal::Empty) Soup->SetVisibility(false);

        const bool Falling=Cooking && M>.42 && M<.77;
        DryBlock->SetVisibility(Falling);
        if (Falling)
        {
            const double Air=M-.42;
            const double Drop=FMath::Max(0.,14.39-.5*Gravity*Air*Air);
            const double TipOver=1.-Ease(Air,.015,.17);
            const double Sink=Ease(Air,.19,.35);
            DryBlock->SetRelativeLocationAndRotation(PotP+FVector(0.,.59*TipOver,1.02+PanLevel+Drop-1.45*Sink),
                FQuat(FVector::ForwardVector,1.15*TipOver));
        }
        if (Bowl)
        {
            const double Submerged=Cooking ? 1.19*(1.-Ease(M,.68,1.04)) : 0.;
            Noodles->SetRelativeLocationAndRotation(PotP+FVector(0.,0.,1.01+PanLevel-Submerged+.11*Boil*FMath::Sin(M*11.)),PotAngle);
            const double Size=(1.-Eat)*(.8+.2*NoodleRise);
            Noodles->SetRelativeScale3D(FVector(FMath::Max(.013,Size)));
        }
        Noodles->SetVisibility(Bowl && (!Cooking || M>.68) && Eat<.975,true);
        const bool Served=!Toasting && (Meal==EMeal::Ready || Eating) && Eat<.975;
        BasilLeaves->SetVisibility(Served && WithBasil && Eat<.73);
        if(Served && WithBasil && Eat<.73)
        {
            const double Blend=Reduced ? 1. : Ease(HerbAge,0.,.44);
            const FVector Landing=PotP+PotAngle.RotateVector({.15,1.6,1.82+PanLevel});
            FVector Centre=FMath::Lerp(HerbOrigin,Landing,Blend);
            Centre.Z+=36.*Blend*(1.-Blend);
            BasilLeaves->SetRelativeTransform(FTransform(PotAngle,Centre,FVector(1.-Ease(Eat,.45,.73))));
        }
        if (Served) Garnish->SetRelativeTransform(Noodles->GetRelativeTransform());
        Garnish->SetVisibility(Served,true);
        if (Served && ShowOil) Spice->SetRelativeTransform(Noodles->GetRelativeTransform());
        Spice->SetVisibility(Served && ShowOil,true);
        // The halves land in sequence. One goes with the first bite, one
        // with the last. A paused bowl derives both poses from its portion.
        for(int32 I=0;I<2;++I)
        {
            auto* Half=EggHalves[I];
            const double Size=I ? 1.-Ease(Eat,.77,.97) : 1.-Ease(Eat,.15,.32);
            const bool Visible=WithEgg ? Served && Size>.01 :
                !Toasting && (Meal==EMeal::Empty || Meal==EMeal::Ready) && !HoldingBowl() && !RestOnTray;
            Half->SetVisibility(Visible,true);
            if(!Visible) continue;
            const double Side=I ? 1. : -1.;
            const double Place=!WithEgg ? 0. : Grip==EGrip::AddingEgg && !Reduced ?
                Ease(HeldFor,.14*I,.59+.14*I) : 1.;
            const FVector Plate=Vectra::FKitchen::EggSpot()+FVector(0.,2.31*Side,0.);
            const FVector Landing=PotP+PotAngle.RotateVector({Side*2.76*(1.-Eat),-1.52*(1.-Eat),1.84+PanLevel});
            FVector Centre=FMath::Lerp(Plate,Landing,Place);
            Centre.Z+=49.*Place*(1.-Place);
            const FQuat Angle=FQuat::Slerp(FQuat(FVector::UpVector,Side*.09),
                PotAngle*FQuat(FVector::UpVector,Side*.39),Place);
            Half->SetRelativeTransform(FTransform(Angle,Centre,FVector(Size)));
        }
        const double Grab=Individual ? Ease(BiteTime,0.,.4)-Ease(BiteTime,1.69,2.19) :
            Ease(EatingFor,0.,.4)-Ease(EatingFor,2.*BiteSpacing+1.69,2.*BiteSpacing+2.19);
        const double Lift=Eating ? Ease(BiteTime,.41,1.04)-Ease(BiteTime,1.52,1.85) : 0.;
        const double BiteReach=Individual ? 1. : Unit((183.-(Eye-PanHome).Size())/31.)*Unit((Aim|((PanHome-Eye).GetSafeNormal()))*3.);
        const FVector NearFood=Eye+View.RotateVector(Reduced ? FVector(42.,1.,-4.) : FVector(22.,0.,-2.));
        const FVector AcrossRim=PotP+PotAngle.RotateVector({8.6,-3.3,9.41});
        const FVector StickRest=RestOnTray ? AcrossRim : FMath::Lerp(Rest,AcrossRim,Carried);
        const FVector PickUp=FMath::Lerp(StickRest,PotP+FVector(0.,0.,8.4),Grab);
        const FVector TipP=FMath::Lerp(PickUp,NearFood,Lift*BiteReach);
        const double Arc=Individual ? (Reduced ? 0. : 10.*Grab*(1.-Grab)+7.*Lift*(1.-Lift)) :
            4.*Grab*(1.-Grab)*8.+4.*Lift*(1.-Lift)*11.;
        const FQuat StickAngle=HoldingBowl() ? FQuat::Slerp(PotAngle,View*FRotator(10.,-58.,0.).Quaternion(),Grab) :
            FRotator(-Grab*19.,Grab*29.,0.).Quaternion();
        Sticks->SetRelativeLocationAndRotation(TipP+FVector(0.,0.,Arc),StickAngle);
        if(Toasting)
        {
            Service.Draw(Toast,PotP,PotAngle,Reduced,Eat,BiteTime<1.5 ? Lift*BiteReach : 0.,NearFood);
            if(Eating)
            {
                // The morsel vanishes at the mouth. Return the empty hand
                // along that same path instead of snapping back to the plate.
                const auto* Piece=Service.Selected>0 ? Service.Dishes[Service.Selected-1].Bite : Service.Portion;
                const FVector Palm=FMath::Lerp(PotP+FVector(0.,0.,2.6),NearFood,Lift*BiteReach);
                BreakfastGrip=Piece && Piece->IsVisible() ? Piece->GetComponentLocation() :
                    Room->GetActorTransform().TransformPosition(Palm);
            }
        }
        const bool LiftingBite=!Toasting && Eating && BiteTime>.44 && BiteTime<1.49;
        Bite->SetVisibility(LiftingBite);
        BiteFlakes->SetVisibility(LiftingBite && Chili);
        if (Eating) Bite->SetRelativeScale3D({1.,1.,1.-.98*Ease(BiteTime,1.03,1.49)});

        // Wisps and individual surface bubbles need less frequent updates.
        const bool MugSteam=Drink==EDrink::Coffee || (Brewing && D>2.6);
        const bool MealSteam=Boil>.21 || (!Toasting && (Meal==EMeal::Ready || (Eating && PanLevel>.72)));
        const int32 Sources=(MugSteam ? 1 : 0)+(MealSteam ? 2 : 0);
        if (Boil<.21) Bubbles->SetVisibility(false);
        if (!Sources)
        {
            Vapour->SetVisibility(false);
            SteamSources=0;
            return;
        }
        // Follow the carried vessel every frame while keeping the slower
        // mesh cadence. When both are hot, keep the shared room coordinates.
        const FVector Origin=Sources==1 ? CupP : Sources==2 ? PotP : FVector::ZeroVector;
        if (!Vapour->GetRelativeLocation().Equals(Origin,.001)) Vapour->SetRelativeLocation(Origin);
        if (Clock<NextSteam && SteamSources==Sources) return;
        SteamSources=Sources;
        NextSteam=Clock+(Reduced ? .1 : .043);
        const double Animation=Clock*(Reduced?.32:1.);
        FShape Fog;
        if (MugSteam) Steam(Fog,CupP-Origin+FVector(0.,0.,(.9+CupLevel)*CupScale),Animation,.78,2);
        if (MealSteam) Steam(Fog,PotP-Origin+FVector(0.,0.,.88+PanLevel),Animation,4.7,4);
        if (Fog.Points.Num()) { Fog.Write(Vapour); Vapour->SetVisibility(true); }
        if (Boil>.21)
        {
            FShape Foam;
            for (int32 I=0;I<27;++I)
            {
                const double Age=FMath::Fmod(Animation*(1.81+.29*(I%4))+I*.71,1.);
                const double R=FMath::Sqrt((I+.34)/27.)*7.83;
                const double A=2.398*I+.17*Animation;
                const double Size=(.31+.083*(I%4))*Boil*FMath::Sin(UE_DOUBLE_PI*Age);
                Foam.Bead({R*FMath::Cos(A),R*FMath::Sin(A),.88+PanLevel},Size,Size*.78);
            }
            Foam.Write(Bubbles);
            Bubbles->SetVisibility(true);
        }
    }

    bool FCounter::Use(FVector Eye,FVector Aim,bool Pressed,bool Muted,FString& Prompt,FString& Status,
                       Vectra::FCompanySimulation& Sim,bool TrayAvailable)
    {
        const bool Toasting=Toast.Side!=TToast::Off;
        const bool Breakfast=Toast.Side==TToast::Plated;
        static constexpr const TCHAR* Dishes[]={TEXT("egg toast"),TEXT("grilled cheese"),TEXT("butter pancakes"),TEXT("bacon and eggs")};
        static_assert(UE_ARRAY_COUNT(Dishes)==TToast::Count);
        const auto DishName=[&ToastState=Toast](){ return Dishes[ToastState.Recipe]; };
        enum class ETarget { None, Pot, Chopsticks, SideTray, OilPacket, EggDish, Tap, Can, Machine, Cup, Tank, CoffeeShelf, NoodleShelf, CoffeePanel, RamenPanel };
        ETarget Target=ETarget::None;
        double Best=1.;
        const auto Test=[&](ETarget Item,FVector Point,double Width)
        {
            if (Eye.Y<15. || Eye.Y>170. || Eye.X>20. || Aim.Y<-.12) return;
            const FVector Delta=Point-Eye;
            const double Along=Delta|Aim;
            if (Along<0. || Delta.SizeSquared()>180.*180.) return;
            const double Error=(Delta-Aim*Along).SizeSquared()/(Width*Width);
            if (Error<Best) { Best=Error; Target=Item; }
        };
        // Once the bowl is lifted, only the bare ring accepts it back.
        // Keeping aim on the chopstick rest should offer the first bite.
        if(HoldingBowl()) Test(ETarget::Pot,PanHome+FVector(0.,0.,1.),11.);
        else Test(ETarget::Pot,PanHome+FVector(0.,0.,7.),23.);
        if ((Meal==EMeal::Ready || Meal==EMeal::Savor) && !Holding() && !BowlOnTray())
        {
            if(Breakfast)
            {
                Test(ETarget::Chopsticks,Vectra::FKitchen::EggSpot(),10.);
                Test(ETarget::Chopsticks,PanHome+FVector(0.,-9.,2.),5.);
            }
            else Test(ETarget::Chopsticks,Rest-FVector(8.,0.,0.),10.);
        }
        // Keep the spent sachet's aim area distinct from the wide pot target.
        // A second press there should never start eating the prepared meal.
        if (!Toasting && Meal==EMeal::Ready && !Holding() && !BowlOnTray())
        {
            Test(ETarget::OilPacket,ChiliRest,10.);
            Test(ETarget::EggDish,Vectra::FKitchen::EggSpot(),8.);
        }
        else if(!Toasting && Meal==EMeal::Empty && !Holding())
            Test(ETarget::EggDish,Vectra::FKitchen::EggSpot(),9.);
        // This target is outside the pantry aisle. Keep the player on the
        // living-room side of the divider, clear of the adjacent lamp.
        if (TrayAvailable && Eye.Y<215. && (HoldingBowl() || MugHeld || ((BowlOnTray() || MugOnTray()) && !Holding())))
        {
            const FVector ToTray=Vectra::FKitchen::Tray()+FVector(0.,0.,5.)-Eye;
            const double Along=ToTray|Aim;
            if (Along>0. && ToTray.SizeSquared()<180.*180. && (ToTray-Aim*Along).SizeSquared()<14.*14.)
                Target=ETarget::SideTray;
        }
        Test(ETarget::Tap,Tap-FVector(0.,0.,7.),18.);
        Test(ETarget::Can,Vectra::FKitchen::CanHome()+FVector(0.,0.,5.),10.);
        Test(ETarget::Machine,Machine,14.);
        Test(ETarget::Machine,Hopper,13.);
        Test(ETarget::Tank,TankSeat+FVector(0.,-3.,7.),10.);
        Test(ETarget::Tank,TankSeat+FVector(0.,-6.,20.),9.);
        Test(ETarget::Cup,CupHome+FVector(0.,0.,5.),9.);
        // The front follows the sliding panel. Only the package inside the
        // open shelf should pick up food. Aim at the handle to close it.
        for (int32 I=0; I<2; ++I)
        {
            const FVector Center=I==0 ? CoffeeDoor : RamenDoor;
            const ETarget Panel=I==0 ? ETarget::CoffeePanel : ETarget::RamenPanel;
            if (Eye.Y<15. || Eye.Y>170. || Eye.X>20. || Aim.Y<.01) continue;
            const double Along=(Center.Y-1.3-Eye.Y)/Aim.Y;
            const FVector Hit=Eye+Aim*Along-Center;
            if (Along<0. || Along>180. || FMath::Abs(Hit.X)>22.2) continue;
            const double Lift=35.7*Ease(Slide[I],0.,1.);
            if (FMath::Abs(Hit.Z-Lift)<18.)
            {
                Target=Panel;
                break;
            }
            if (!DoorsOpen[I] || Slide[I]<.98 || FMath::Abs(Hit.Z)>18.) continue;
            const FVector Pack=(I==0 ? BeanShelf : PacketShelf)-FVector(0.,3.5,0.);
            const FVector Offset=Eye+Aim*((Pack.Y-Eye.Y)/Aim.Y)-Pack;
            const bool OnBag=FMath::Abs(Offset.X)<9. && FMath::Abs(Offset.Z)<12.;
            Target=OnBag ? (I==0 ? ETarget::CoffeeShelf : ETarget::NoodleShelf) : Panel;
            break;
        }
        if (Target==ETarget::None && !Holding()) return false;
        Prompt.Reset();
        Status.Reset();
        const auto Wait=[&](const TCHAR* Action,double Seconds)
        {
            Status=FString::Printf(TEXT("%s    /    %d s"),Action,FMath::Max(1,int32(FMath::CeilToInt(Seconds))));
        };
        // A paid portion can leave the stove again even when it was the
        // last packet. Merely picking up or returning a bowl never spends it.
        const auto CommitServing=[&]()
        {
            return Breakfast || Meal==EMeal::Savor ||
                (Meal==EMeal::Ready && Sim.Consume(Vectra::GoodRamen,Sim.Revision()));
        };
        if(HoldingBowl())
        {
            if(BowlState==EBowl::Lifting) Status=Breakfast ? FString::Printf(TEXT("Picking up %s"),DishName()) : TEXT("Picking up ramen");
            else if(BowlState==EBowl::Returning) Status=Breakfast ? TEXT("Setting down the plate") : TEXT("Setting down the bowl");
            else if(TakingBite()) Status=FString::Printf(TEXT("%s    /    Bite %d of 3"),
                Breakfast ? DishName() : Chili ? TEXT("Chili ramen") : TEXT("Eating ramen"),Bites);
            else if(Target==ETarget::SideTray && MugOnTray())
                Status=TEXT("Mug on side tray    /    Return to stove");
            else if(Target==ETarget::Pot || (Target==ETarget::SideTray && Bites<3))
            {
                const bool ToTray=Target==ETarget::SideTray;
                Prompt=Breakfast ? (ToTray ? TEXT("Set plate on side tray") : TEXT("Set plate on stove")) :
                    ToTray ? TEXT("Set bowl on side tray") : TEXT("Set bowl on stove");
                if(Bites==1 || Bites==2) Status=TEXT("Pick it up again to keep eating");
                if(Pressed)
                {
                    RestOnTray=ToTray;
                    BowlState=EBowl::Returning;
                    BowlTime=0.;
                }
            }
            else if(Bites==3) Status=TEXT("All done    /    Return dish to stove");
            else
            {
                Prompt=FString::Printf(TEXT("Take a bite    /    %d of 3"),Bites+1);
                if(!Breakfast && !WithBasil && !Bites)
                    Status=TEXT("Optional    /    Bring the bowl to your basil plant");
                else if(!TrayAvailable)
                    Status=WithBasil ? TEXT("Fresh basil    /    Set down on the stove") : TEXT("Set down on the stove");
                else Status=Breakfast ? FString::Printf(TEXT("Enjoy your %s    /    Stove or side tray"),DishName()) :
                    WithBasil ? TEXT("Fresh basil    /    Stove or tray by the lamp") : TEXT("Set down on the stove or tray by the lamp");
                if(Pressed && CommitServing())
                {
                    ++Bites;
                    Meal=EMeal::Savor;
                    M=0.;
                }
            }
            return true;
        }
        if(BowlOnTray() && (Target==ETarget::Pot || Target==ETarget::NoodleShelf))
        {
            Status=Breakfast ? FString::Printf(TEXT("Your %s is on the side tray"),DishName()) : TEXT("Your ramen is on the tray by the lamp");
            return true;
        }
        if (Grip==EGrip::Seasoning || Grip==EGrip::AddingEgg)
        {
            Status=Grip==EGrip::AddingEgg ? TEXT("Adding soft-boiled egg") : TEXT("Adding chili oil");
            return true;
        }
        if (Sipping() || Meal==EMeal::Eating)
        {
            Status=Meal==EMeal::Eating ? (Breakfast ? FString::Printf(TEXT("Eating %s"),DishName()) : Chili ? TEXT("Eating chili ramen") : TEXT("Eating ramen")) :
                Drink==EDrink::SipCoffee ? TEXT("Drinking coffee") : TEXT("Drinking water");
            return true;
        }
        const double CupDistance=(Machine-Eye).Size(),FoodDistance=(PanHome-Eye).Size();
        const bool ByMachine=Target==ETarget::Machine || Target==ETarget::Tank || Target==ETarget::Cup;
        const bool Busy=Drink==EDrink::Filling || Drink==EDrink::Pouring;
        const auto StartPan=[&]()
        {
            if (Busy) Status=TEXT("Wait for the mug");
            else
            {
                Prompt=TEXT("Boil water for ramen");
                if(Grip==EGrip::None) Status=TEXT("For breakfast, look at the egg dish on the left");
                if (Pressed) { Toast={}; Meal=EMeal::Heating; M=0.; PanWave=FWater{}; }
            }
        };
        if(Drink==EDrink::Filling || PlacingMug)
        {
            Status=PlacingMug ? TEXT("Setting down mug") : TEXT("Filling mug");
            return true;
        }
        if(CanState!=ECan::Home)
        {
            if(CanState==ECan::Filling) Status=TEXT("Filling watering can");
            else if(CanState==ECan::Pouring) Status=TEXT("Watering plant");
            else if(CanState==ECan::Return) Status=TEXT("Setting down watering can");
            else if(CanState==ECan::Empty && Target==ETarget::Tap)
            {
                Prompt=TEXT("Fill watering can");
                if(Pressed) MoveCan(ECan::Filling);
            }
            else if(Target==ETarget::Can || Target==ETarget::Tap || ByMachine || Target==ETarget::Pot)
            {
                Prompt=TEXT("Set can beside sink");
                if(Pressed)
                {
                    CanStoredFull=CanState==ECan::Full;
                    MoveCan(ECan::Return);
                }
            }
            else Status=CanState==ECan::Empty ? TEXT("Empty can    /    Aim at the tap or set beside sink") :
                TEXT("Full can    /    Aim at one plant or set beside sink");
            return true;
        }
        if(Target==ETarget::Can && !MugHeld && Grip==EGrip::None)
        {
            if(Busy || PanFilling()) Status=TEXT("Wait for the water to finish");
            else
            {
                Prompt=CanStoredFull ? TEXT("Take full watering can (plants)") : TEXT("Take watering can (for plants)");
                if(Pressed) MoveCan(CanStoredFull ? ECan::Full : ECan::Empty);
            }
            return true;
        }
        // Aimed cupboard handles use the free hand before the mug's
        // untargeted drink action. Taking a packet still needs empty hands.
        if (Target==ETarget::CoffeePanel || Target==ETarget::RamenPanel)
        {
            const int32 I=Target==ETarget::CoffeePanel ? 0 : 1;
            Prompt=DoorsOpen[I] ? (I ? TEXT("Close ramen cupboard") : TEXT("Close coffee cupboard")) :
                                  (I ? TEXT("Open ramen cupboard") : TEXT("Open coffee cupboard"));
            if (Pressed)
            {
                DoorsOpen[I]=!DoorsOpen[I];
                Play(DoorsOpen[I] ? ECue::Cupboard : ECue::CloseCupboard,Muted,I ? FoodDistance : CupDistance,I);
            }
            return true;
        }
        if(MugHeld)
        {
            const bool ToTray=Target==ETarget::SideTray;
            if(LiftTime<MugLift) Status=TEXT("Picking up mug");
            else if(ToTray && BowlOnTray()) Status=TEXT("Bowl on side tray    /    Return mug to machine");
            else if(ByMachine || ToTray)
            {
                Prompt=ToTray ? TEXT("Set mug on side tray") : TEXT("Set mug on espresso tray");
                if(Pressed)
                {
                    MugRestOnTray=ToTray;
                    PlacingMug=true;
                    LiftTime=0.;
                }
            }
            else if(Drink==EDrink::Water || Drink==EDrink::Coffee)
            {
                const bool IsCoffee=Drink==EDrink::Coffee;
                Prompt=IsCoffee ? TEXT("Drink espresso") : TEXT("Drink water");
                Status=(!TrayAvailable || BowlOnTray()) ? TEXT("Set down on the espresso tray") :
                    TEXT("Set down at the machine or by the lamp");
                if(Pressed && (!IsCoffee || Sim.Consume(Vectra::GoodCoffee,Sim.Revision())))
                {
                    Drink=IsCoffee ? EDrink::SipCoffee : EDrink::SipWater;
                    D=0.;
                }
            }
            else Status=(!TrayAvailable || BowlOnTray()) ? TEXT("Empty mug    /    Return to machine") :
                TEXT("Empty mug    /    Set down at machine or by lamp");
            return true;
        }
        if (Grip!=EGrip::None)
        {
            if (Grip==EGrip::Filling) Wait(TEXT("Filling water tank"),3.08-HeldFor);
            else if (Grip==EGrip::Docking) Status=TEXT("Fitting water tank");
            else if (Grip==EGrip::Loading) Status=TEXT("Loading coffee beans");
            else if (Grip==EGrip::Tearing) Status=TEXT("Opening ramen packet");
            else if (Grip==EGrip::Dropping) Status=TEXT("Adding noodles");
            else if (HeldFor<.43 && Grip!=EGrip::Open) Status=TEXT("Picking up");
            else if (Grip==EGrip::Beans)
            {
                if (ByMachine)
                {
                    Prompt=TEXT("Load coffee beans");
                    if (Pressed)
                    {
                        if(!Sim.Stock(Vectra::GoodCoffee)) return true;
                        StartGrip=Bag->GetRelativeLocation();
                        Hold(EGrip::Loading);
                    }
                }
                else if (Target==ETarget::CoffeeShelf)
                {
                    Prompt=TEXT("Put beans back");
                    if (Pressed) { Hold(EGrip::None); }
                }
                else Status=TEXT("Beans in hand    /    Look at the espresso machine");
            }
            else if (Grip==EGrip::Tank)
            {
                if (Target==ETarget::Tap && Shots<Doses)
                {
                    if (PanFilling()) Wait(TEXT("Filling the pot"),3.48-M);
                    else
                    {
                        Prompt=TEXT("Fill water tank");
                        if (Pressed)
                        {
                            StartGrip=Tank->GetRelativeLocation();
                            Hold(EGrip::Filling);
                        }
                    }
                }
                else if (ByMachine)
                {
                    Prompt=Shots ? TEXT("Refit water tank") : TEXT("Refit empty tank");
                    if (!Shots) Status=TEXT("Fill the tank at the tap first");
                    if (Pressed) { StartGrip=Tank->GetRelativeLocation(); Hold(EGrip::Docking); }
                }
                else Status=Shots==Doses ? TEXT("Full tank    /    Return to the espresso machine") :
                    TEXT("Tank in hand    /    Fill at the tap");
            }
            else if (Target==ETarget::NoodleShelf && Grip==EGrip::Packet)
            {
                Prompt=TEXT("Put ramen back");
                if (Pressed) { Hold(EGrip::None); }
            }
            else if (Target!=ETarget::Pot) Status=TEXT("Ramen in hand    /    Look at the pot");
            else if (Meal==EMeal::Empty) StartPan();
            else if (Meal==EMeal::Heating) Wait(TEXT("Heating water"),5.78-M);
            else if (Grip==EGrip::Packet)
            {
                Prompt=TEXT("Open ramen packet");
                if (Pressed && Sim.Stock(Vectra::GoodRamen)) { Hold(EGrip::Tearing); Play(ECue::Tear,Muted,FoodDistance); }
            }
            else
            {
                Prompt=TEXT("Drop noodles into pot");
                if (Pressed)
                {
                    StartGrip=Packet->GetRelativeLocation();
                    Hold(EGrip::Dropping);
                    Meal=EMeal::Cooking; M=0.;
                }
            }
            return true;
        }
        // A single physical mug serves both stations. Never fall through to
        // a machine action (or bowl pickup) when the mug is beside the sofa.
        if(MugOnTray())
        {
            if(Target==ETarget::SideTray)
            {
                Prompt=Drink==EDrink::Coffee ? TEXT("Pick up espresso") :
                    Drink==EDrink::Water ? TEXT("Pick up water") : TEXT("Pick up empty mug");
                if(Pressed) { MugHeld=true; LiftTime=0.; }
                return true;
            }
            if(ByMachine || Target==ETarget::Tap || Target==ETarget::CoffeeShelf)
            {
                Status=TEXT("Your mug is on the tray by the lamp");
                return true;
            }
        }
        if (Target==ETarget::CoffeeShelf || Target==ETarget::NoodleShelf)
        {
            const bool Beans=Target==ETarget::CoffeeShelf;
            const double Distance=Beans ? CupDistance : FoodDistance;
            if(!Beans && Toasting) Status=TEXT("Finish breakfast to free the stove");
            else if(!Sim.Stock(Beans ? Vectra::GoodCoffee : Vectra::GoodRamen))
                Status=Beans ? TEXT("Out of coffee    /    Browser   Groceries & plants") : TEXT("Out of ramen    /    Browser   Groceries & plants");
            // A prepared serving still belongs to inventory until the first
            // sip or bite, including when restored on the counter.
            else if (Beans && Loaded) Status=TEXT("Coffee beans loaded");
            else if (Beans && (Drink==EDrink::Coffee || Drink==EDrink::Pouring))
                Status=TEXT("Finish the espresso before making another");
            else if (!Beans && (Meal==EMeal::Cooking || Meal==EMeal::Ready || Meal==EMeal::Savor))
                Status=TEXT("Ramen already in the pot");
            else
            {
                Prompt=Beans ? TEXT("Take coffee beans") : TEXT("Take ramen packet");
                Status=FString::Printf(TEXT("%d left    /    Aim at the handle to close"),Sim.Stock(Beans ? Vectra::GoodCoffee : Vectra::GoodRamen));
                if (Pressed)
                {
                    Hold(Beans ? EGrip::Beans : EGrip::Packet);
                    Play(ECue::Bag,Muted,Distance);
                }
            }
            return true;
        }
        if (Target==ETarget::Chopsticks || (Target==ETarget::SideTray && BowlOnTray()))
        {
            Prompt=Breakfast ? FString::Printf(TEXT("Pick up %s"),DishName()) : WithBasil ? TEXT("Take basil ramen and chopsticks") :
                Chili ? TEXT("Take chili ramen and chopsticks") : TEXT("Take bowl and chopsticks");
            Status=Meal==EMeal::Savor ? TEXT("Continue where you left off") : TEXT("Take a bite here or on the sofa");
            if(Pressed)
            {
                BowlState=EBowl::Lifting;
                BowlTime=0.;
                Play(ECue::StickDown,Muted,(BowlRest()-Eye).Size());
            }
            return true;
        }
        if (Target==ETarget::EggDish)
        {
            if(Meal==EMeal::Empty)
            {
                const auto* Player=Room->GetWorld()->GetFirstPlayerController();
                if(Player)
                {
                    const auto TapKey=[Player](const FKey& Key){ const auto* Owner54=Cast<AWorkshopPawn>(Player->GetPawn()); return Player->WasInputKeyJustPressed(Owner54 ? Owner54->Bindings.Pointer(Key) : Key); };
                    const bool Next=TapKey(EKeys::MouseScrollUp) || TapKey(EKeys::Equals) || TapKey(EKeys::Add);
                    const bool Prev=TapKey(EKeys::MouseScrollDown) || TapKey(EKeys::Hyphen) || TapKey(EKeys::Subtract);
                    Toast.Cycle(int(Next)-int(Prev));
                }
                Prompt=FString::Printf(TEXT("Start %s"),DishName());
                const auto* Cook54=Player ? Cast<AWorkshopPawn>(Player->GetPawn()) : nullptr;
                Status=(Cook54 ? Cook54->Bindings.PointerLabel() : FString(TEXT("Wheel")))+TEXT(" or - / + to choose    /    House staples");
                if(Pressed && Toast.Act()) Play(ECue::PanDown,Muted,FoodDistance);
            }
            else if(WithEgg) Status=TEXT("Egg added    /    Pot to eat or chopsticks to carry");
            else
            {
                Prompt=TEXT("Add soft-boiled egg");
                Status=Chili ? TEXT("Keep the chili oil too") : TEXT("Red sachet for chili oil");
                if(Pressed)
                {
                    WithEgg=true;
                    Hold(EGrip::AddingEgg);
                }
            }
            return true;
        }
        if (Target==ETarget::OilPacket)
        {
            if(Chili) Status=TEXT("Chili added    /    Pot to eat or chopsticks to carry");
            else
            {
                Prompt=TEXT("Add chili oil");
                Status=TEXT("Aim at the pot to keep it mild");
                if(Pressed)
                {
                    Chili=true;
                    Hold(EGrip::Seasoning);
                    Play(ECue::Tear,Muted,FoodDistance);
                }
            }
            return true;
        }
        if (Target==ETarget::Pot)
        {
            if(Toast.Hot() || Toast.Side==TToast::Burnt)
            {
                if(Toast.Side==TToast::Burnt)
                {
                    Prompt=FString::Printf(TEXT("Clear burnt %s"),DishName());
                    Status=TEXT("Heat off    /    Try again at the egg dish");
                }
                else if(!Toast.Ready())
                {
                    static constexpr const TCHAR* FirstSide[]={TEXT("Toasting bread"),TEXT("Melting the cheese"),
                        TEXT("Waiting for bubbles"),TEXT("Rendering the bacon")};
                    Status=Toast.Side==TToast::First ? FirstSide[Toast.Recipe] :
                        Toast.Recipe==3 ? TEXT("Letting the whites set") : TEXT("Browning the second side");
                }
                else
                {
                    if(Toast.Side==TToast::First)
                        Prompt=Toast.Recipe==3 ? TEXT("Turn bacon and add egg") :
                            Toast.Recipe==2 ? TEXT("Flip pancakes") : Toast.Recipe==1 ? TEXT("Flip grilled cheese") : TEXT("Flip toast");
                    else Prompt=Toast.Recipe ? FString::Printf(TEXT("Plate %s"),DishName()) : TEXT("Add egg and plate toast");
                    Status=Toast.BurnAt()-Toast.Time<=1.25 ? TEXT("Starting to burn") :
                        Toast.Recipe==3 ? TEXT("Ready") : TEXT("Golden brown");
                }
                if(Pressed && Toast.Act())
                {
                    if(Toast.Side==TToast::Plated) { Meal=EMeal::Ready; M=0.; }
                    Play(ECue::PanDown,Muted,FoodDistance);
                    // A cleared stove may be idle before the next animation tick.
                    if(Toast.Side==TToast::Off) Draw(0.,Eye,Aim,true);
                }
            }
            else if (Meal==EMeal::Empty) StartPan();
            else if (Meal==EMeal::Heating)
                Wait(PanFilling() ? TEXT("Filling the pot") : TEXT("Heating water"),5.78-M);
            else if (Meal==EMeal::Boiling) Status=TEXT("Water boiling    /    Take ramen from the cupboard above");
            else if (Meal==EMeal::Cooking) Wait(TEXT("Cooking ramen"),3.58-M);
            else if (Meal==EMeal::Ready || Meal==EMeal::Savor)
            {
                Prompt=Breakfast ? FString::Printf(TEXT("%s %s"),Bites ? TEXT("Finish") : TEXT("Eat"),DishName()) :
                    Chili ? (Bites ? TEXT("Finish chili ramen") : TEXT("Eat chili ramen")) :
                    Bites ? TEXT("Finish ramen") : TEXT("Eat ramen");
                Status=Breakfast ? TEXT("Aim at the front rim to carry the plate") :
                    Bites || (Chili && WithEgg) ? TEXT("Aim at the chopsticks to carry the bowl") :
                    WithEgg ? TEXT("Red sachet for chili    /    Chopsticks to carry") :
                    Chili ? TEXT("Side dish for egg    /    Chopsticks to carry") :
                    TEXT("Egg or chili on the left    /    Chopsticks to carry");
                if (Pressed && CommitServing())
                {
                    Meal=EMeal::Eating;
                    M=Bites*BiteSpacing;
                    Bites=0;
                }
            }
            return true;
        }
        if (Target==ETarget::Tap && PanFilling())
        {
            Wait(TEXT("Filling the pot"),3.48-M);
            return true;
        }
        switch (Drink)
        {
        case EDrink::Empty:
            if (Target==ETarget::Tap)
            {
                Prompt=TEXT("Fill mug with water");
                if (Pressed) { Drink=EDrink::Filling; D=0.; CupWave=FWater{}; }
            }
            else if (!Loaded) Status=TEXT("Espresso    /    Take beans from the cupboard above");
            else if (Shots==0 || (Target==ETarget::Tank && Shots<Doses))
            {
                Prompt=TEXT("Remove water tank");
                if (Pressed) { Hold(EGrip::Tank); Play(ECue::Tank,Muted,CupDistance); }
            }
            else if (PanFilling()) Wait(TEXT("Filling the pot"),3.48-M);
            else
            {
                Brewer.Dial(Room->GetWorld(),Pressed,CoffeeJet,Prompt,Status);
                if (Pressed)
                {
                    Drink=EDrink::Pouring; D=0.; CupWave=FWater{};
                    Play(ECue::Grinder,Muted,CupDistance);
                }
            }
            break;
        case EDrink::Filling: Status=TEXT("Filling mug"); break;
        case EDrink::Pouring: Status=D<CoffeeJet.Start ? TEXT("Grinding beans") : TEXT("Brewing espresso"); break;
        case EDrink::Coffee:
            Prompt=TEXT("Pick up espresso");
            Status=Brewer.Description();
            if (Pressed) { MugHeld=true; LiftTime=0.; }
            break;
        case EDrink::Water:
            Prompt=TEXT("Drink water");
            if (Pressed) { MugHeld=true; LiftTime=0.; Drink=EDrink::SipWater; D=0.; }
            break;
        default: break;
        }
        return true;
    }
}

namespace Vectra
{
    struct FKitchen::FKitchenScene : KitchenDetail::FCounter {};

    void FKitchen::Setup(AActor* Office,UStaticMesh* Cube,UStaticMesh* Cylinder,UStaticMesh* Ball,UMaterialInterface* Surface)
    {
        if (!Office || !Office->GetRootComponent() || !Cube || !Cylinder || !Ball || !Surface) return;
        if (!Scene || Scene->Room.Get()!=Office)
        {
            if (Scene) Scene->StopSounds();
            Scene=MakeShared<FKitchenScene>();
            Scene->Build(Office,Cube,Cylinder,Ball,Surface);
        }
        Reset();
    }

    void FKitchen::Reset()
    {
        if (Scene && Scene->Room.IsValid()) Scene->Clear();
    }

    // Explicit persisted fields, independent of the animation enum values.
    namespace KitchenSave
    {
        constexpr uint16 ShotsMask=0x007, HopperLoaded=0x008, EspressoReady=0x010, WaterInMug=0x020,
            BoilingPot=0x040, Cooked=0x080, FullCan=0x100, CoffeeCupboard=0x200, RamenCupboard=0x400,
            MugBesideSofa=0x800, BowlBesideSofa=0x1000, PaidBites=0x6000, Seasoned=0x8000;
        static_assert(KitchenDetail::Doses<=ShotsMask);
    }

    uint16 FKitchen::Snapshot() const
    {
        using namespace KitchenSave;
        using KitchenDetail::EDrink;
        using KitchenDetail::EMeal;
        using KitchenDetail::ECan;
        if(!Scene || !Scene->Room.IsValid()) return 0;
        const auto& S=*Scene;
        // Save settled dishes on the side tray. Held objects return to the
        // kitchen on load. A started serving has already spent its packet.
        uint16 Bits=uint16(S.Shots);
        if(S.Loaded) Bits|=HopperLoaded;
        if(S.Drink==EDrink::Coffee) Bits|=EspressoReady;
        if(S.Drink==EDrink::Water) Bits|=WaterInMug;
        if(S.MugOnTray()) Bits|=MugBesideSofa;
        if(S.BowlOnTray()) Bits|=BowlBesideSofa;
        if(S.Meal==EMeal::Savor && S.Bites>0 && S.Bites<3) Bits|=uint16(S.Bites<<13);
        if(S.Meal==EMeal::Boiling || (S.Meal==EMeal::Heating && !S.PanFilling())) Bits|=BoilingPot;
        if(S.Meal==EMeal::Cooking || S.Meal==EMeal::Ready) Bits|=Cooked;
        // Persist the finished flavor only while a serving remains. A load
        // during the pour settles it without replaying the tear or the stream.
        if(S.Chili && (Bits&(Cooked|PaidBites))) Bits|=Seasoned;
        if(S.CanState==ECan::Full ||
            ((S.CanState==ECan::Home || S.CanState==ECan::Return) && S.CanStoredFull)) Bits|=FullCan;
        if(S.DoorsOpen[0]) Bits|=CoffeeCupboard;
        if(S.DoorsOpen[1]) Bits|=RamenCupboard;
        return Bits;
    }

    bool FKitchen::Valid(uint16 Bits)
    {
        using namespace KitchenSave;
        const int32 Shots=Bits&ShotsMask;
        const int32 Bites=(Bits&PaidBites)>>13;
        if(Shots>KitchenDetail::Doses || Bites==3) return false;
        if((Bits&Seasoned) && !(Bits&Cooked) && !Bites) return false;
        if(Bites && (Bits&(Cooked|BoilingPot))) return false;
        if((Bits&BowlBesideSofa) && ((Bits&MugBesideSofa) || (!(Bits&Cooked) && !Bites))) return false;
        if((Bits&EspressoReady) && ((Bits&(WaterInMug|HopperLoaded)) || Shots==KitchenDetail::Doses)) return false;
        return !(Bits&Cooked) || !(Bits&BoilingPot);
    }

    uint8 FKitchen::CoffeeProfile() const { return Scene ? Scene->Brewer.Code() : 0; }
    uint8 FKitchen::BreakfastSnapshot() const
    {
        if(!Scene || !Scene->Room.IsValid()) return 0;
        const auto& S=*Scene;
        // As with ramen, an auto-finished plate or a third bite has been spent.
        if(S.Toast.Side==FCookingToast::Plated && (S.Meal==KitchenDetail::EMeal::Eating || S.Bites==3)) return 0;
        return S.Toast.Snapshot();
    }
    uint8 FKitchen::Recipe() const { return Scene ? Scene->Toast.Recipe : 0; }
    bool FKitchen::ValidBreakfast(uint16 Bits,uint8 Breakfast,uint8 Dish)
    {
        return Valid(Bits) && FCookingToast::Valid(Bits,Breakfast,Dish);
    }
    void FKitchen::Restore(uint16 Bits,bool Egg,bool Basil,uint8 Breakfast,uint8 CoffeeProfileCode,uint8 Dish,
                           bool TrayAvailable)
    {
        using namespace KitchenSave;
        using KitchenDetail::EDrink;
        using KitchenDetail::EMeal;
        if(!ValidBreakfast(Bits,Breakfast,Dish) || (Breakfast && (Egg || Basil)) || CoffeeProfileCode>8 ||
           !Scene || !Scene->Room.IsValid()) return;
        auto& S=*Scene;
        S.Clear();
        S.Brewer.SetCode(CoffeeProfileCode);
        S.Brewer.Apply(S.CoffeeJet);
        S.Toast.Restore(Breakfast,Dish);
        S.Shots=Bits&ShotsMask;
        S.Loaded=(Bits&HopperLoaded)!=0;
        S.Drink=(Bits&EspressoReady) ? EDrink::Coffee : (Bits&WaterInMug) ? EDrink::Water : EDrink::Empty;
        if(S.Drink==EDrink::Coffee) S.LastCoffee=false;
        S.Meal=(Bits&Cooked) ? EMeal::Ready : (Bits&BoilingPot) ? EMeal::Boiling : EMeal::Empty;
        S.Chili=(Bits&Seasoned)!=0;
        S.WithEgg=Egg && (Bits&(Cooked|PaidBites))!=0;
        S.WithBasil=Basil && (Bits&(Cooked|PaidBites))!=0;
        S.HerbAge=2.;
        // Older move-ins allowed setting dishes on a still-boxed table. In
        // that case use the stove or machine and keep all serving state.
        S.MugRestOnTray=TrayAvailable && (Bits&MugBesideSofa)!=0;
        S.RestOnTray=TrayAvailable && (Bits&BowlBesideSofa)!=0;
        S.Bites=(Bits&PaidBites)>>13;
        if(S.Bites)
        {
            S.Meal=EMeal::Savor;
            S.M=KitchenDetail::SingleBite; // No repeated eating cue on restore.
        }
        S.CanStoredFull=(Bits&FullCan)!=0;
        S.DoorsOpen[0]=(Bits&CoffeeCupboard)!=0;
        S.DoorsOpen[1]=(Bits&RamenCupboard)!=0;
        // Reconstruct liquids and snap the doors now, even for an idle
        // kitchen with only a full tank or can. Never advance or play cues.
        S.Draw(0.,FVector::ZeroVector,FVector::ForwardVector,true);
    }

    void FKitchen::SkipTime()
    {
        using KitchenDetail::EMeal;
        using KitchenDetail::EGrip;
        if(!Scene || !Scene->Room.IsValid()) return;
        auto& S=*Scene;
        if(S.Toast.Hot())
        {
            S.Toast.Advance(S.Toast.BurnAt());
            if(!S.Holding()) S.Draw(0.,FVector::ZeroVector,FVector::ForwardVector,true);
            return;
        }
        const bool Cooking=S.Meal==EMeal::Cooking;
        if(!Cooking && S.Meal!=EMeal::Heating && S.Meal!=EMeal::Boiling) return;

        // Water alone cools off. Only noodles already committed to the pot
        // become ready. No simulated bite, pantry debit or replayed cue.
        S.StopSounds();
        if(S.Grip==EGrip::Dropping) S.Hold(EGrip::None);
        S.Meal=Cooking ? EMeal::Ready : EMeal::Empty;
        S.M=S.NextSteam=0.;
        S.PanWave=KitchenWater::FWater{};
        // A cooled empty kitchen may stop ticking immediately. Refresh its
        // burner, steam and tap now. Held objects need the next camera pose.
        if(!S.Holding()) S.Draw(0.,FVector::ZeroVector,FVector::ForwardVector,true);
    }

    void FKitchen::SetPaused(bool Paused,bool Muted)
    {
        if (!Scene) return;
        auto& S=*Scene;
        UWorld* World=S.Room.IsValid() ? S.Room->GetWorld() : nullptr;
        const float Effects=World && !Muted ? FxGain(World) : 0.f;
        if (Effects<=.001f)
        {
            S.StopSounds();
            S.Paused=Paused;
            return;
        }
        if (S.Paused==Paused) return;
        S.Paused=Paused;
        // Settings stops the action clock, but the world's one-shot cleanup
        // timers keep running. Suspend both halves without replaying a cue.
        auto& Timers=World->GetTimerManager();
        for (auto& Voice:S.Channels)
        {
            auto* Channel=Voice.Channel.Get();
            if (!Channel || !Channel->IsPlaying())
            {
                Timers.ClearTimer(Voice.Cleanup);
                continue;
            }
            if (Paused) Timers.PauseTimer(Voice.Cleanup);
            else
            {
                Timers.UnPauseTimer(Voice.Cleanup);
                // PlayKitchenCue bakes the effects level into the queued PCM.
                Channel->SetVolumeMultiplier(Effects/Voice.InitialGain);
            }
            Channel->SetPaused(Paused);
        }
        if (auto* Voice=S.Simmer.Get())
        {
            Voice->SetPaused(Paused);
            if (!Paused) S.NextSimmer=S.Clock;
        }
    }

#if !UE_BUILD_SHIPPING
    int32 FKitchen::VoiceCount(bool Paused) const
    {
        if (!Scene || !Scene->Room.IsValid() || !Scene->Room->GetWorld()) return 0;
        auto& Timers=Scene->Room->GetWorld()->GetTimerManager();
        const auto Matches=[Paused](UAudioComponent* Voice)
        {
            return Voice && Voice->IsPlaying() && (Voice->GetPlayState()==EAudioComponentPlayState::Paused)==Paused;
        };
        int32 Count=Matches(Scene->Simmer.Get()) ? 1 : 0;
        for (const auto& Voice:Scene->Channels)
            if (Matches(Voice.Channel.Get()) && Timers.TimerExists(Voice.Cleanup) &&
                Timers.IsTimerPaused(Voice.Cleanup)==Paused) ++Count;
        return Count;
    }

    UAudioComponent* FKitchen::TestVoice() const
    {
        if (!Scene) return nullptr;
        for (const auto& Voice:Scene->Channels)
            if (auto* Channel=Voice.Channel.Get(); Channel && Channel->IsPlaying()) return Channel;
        return Scene->Simmer.Get();
    }
#endif

    void FKitchen::Tick(float Delta,FVector Eye,FVector Aim,bool Muted,bool ReducedMotion)
    {
        if (!Scene) return;
        if (Muted && (Scene->Channels.Num() || Scene->Simmer.IsValid())) Scene->StopSounds();
        if (Scene->Paused || !Scene->Room.IsValid() || Delta<=0.f || Idle()) return;
        Scene->Advance(Delta,Eye,Muted);
        Scene->Draw(Delta,Eye,Aim,ReducedMotion);
    }

    void FKitchen::Breeze(float WindowOpen,float DoorOpen,double Seconds,bool ReducedMotion)
    {
        if (!Scene || !Scene->Room.IsValid() || Scene->Paused) return;
        auto& S=*Scene;
        const double Window=ReducedMotion ? 0. : FMath::Clamp(double(WindowOpen),0.,1.);
        const double Door=ReducedMotion ? 0. : FMath::Clamp(double(DoorOpen),0.,1.);
        const bool Active=Window>0. || Door>0.;
        if (!Active && !S.BreezeMoving) return;
        S.BreezeMoving=Active;
        if (!S.BreezeBound)
        {
            const FName Tags[]={TEXT("HomeSashLinen"),TEXT("HomeCurtainSouth"),TEXT("HomeCurtainNorth")};
            for (int32 I=0;I<3;++I) S.Drapes[I]=S.Room->FindComponentByTag<USceneComponent>(Tags[I]);
            S.BreezeBound=true;
        }
        // Swing the sewn panels around their actual ties. No cloth vertices
        // change at runtime. Closing both openings restores the exact rest pose.
        for (int32 I=0;I<3;++I)
        {
            auto* Cloth=S.Drapes[I].Get();
            if (!Cloth) continue;
            const double Side=I==1 ? -1. : 1.;
            const FVector Pin=I==0 ? FVector(-193.,689.,216.) :
                FVector(36.,Side*176.,235.-230.*(.527+Side*.024));
            const double Flow=I==0 ? Window*3.1 : Window*.42+Door*.73+Window*Door*.62;
            const double T=Seconds*1.67-I*.87;
            const double Swing=Flow*(.56+.39*FMath::Sin(T)+.23*FMath::Sin(T*1.78+.51));
            const FQuat Q=I==0 ? FRotator(0.,0.,Swing).Quaternion() :
                FRotator(-Swing,0.,.36*Flow*FMath::Sin(T-.34)).Quaternion();
            Cloth->SetRelativeLocationAndRotation(Pin-Q.RotateVector(Pin),Q);
        }
    }

    bool FKitchen::PoseHands(FCarryHandsInput& Hands,const APlayerCameraManager* CameraPOV) const
    {
        using namespace KitchenDetail;
        if (!CameraPOV || !Scene || !Scene->Room.IsValid()) return false;
        const auto& S=*Scene;
        const int32 Door=S.Slide[0]>0. && S.Slide[0]<1. ? 0 :
            S.Slide[1]>0. && S.Slide[1]<1. ? 1 : INDEX_NONE;
        const bool Garnishing=S.WithBasil && S.HerbAge<.44 && !Hands.bReducedMotion;
        if (!S.Holding() && !S.PanFilling() && Door==INDEX_NONE && !Garnishing) return false;
        Hands.View=FTransform(CameraPOV->GetCameraRotation(),CameraPOV->GetCameraLocation());
        Hands.ViewSlope=FMath::Tan(FMath::DegreesToRadians(CameraPOV->GetFOVAngle()*.5f));
        auto& Left=Hands.LeftContact;
        auto& Right=Hands.RightContact;
        const auto Hold=[](FHandContact& Contact,const USceneComponent* Part,FVector Point,
                           float Roll=0.f,float Open=.18f)
        {
            Contact={Part->GetComponentTransform().TransformPosition(Point),Roll,Open,true};
        };
        if (S.MugHeld || S.Sipping() || S.Drink==EDrink::Filling)
        {
            Hold(Right,S.Cup,{7.28,0.,5.4},-5.f,.07f);
            Right.Pose=EKitchenHold::Mug;
            Right.Axis=S.Cup->GetForwardVector();
            if (S.Drink==EDrink::Filling)
                Right.SinkReach=float(Ease(S.D,0.,.38)-Ease(S.D,2.49,3.11));
        }
        else if (S.CanState!=ECan::Home)
        {
            Hold(Right,S.Can,{-8.18,0.,7.03},-8.f,.13f);
            Right.Pose=EKitchenHold::Mug;
            Right.Axis=-S.Can->GetForwardVector();
            if (S.CanState==ECan::Filling)
                Right.SinkReach=float(Ease(S.CanTime,0.,.44)-Ease(S.CanTime,2.42,2.97));
        }
        else if (S.Grip!=EGrip::None)
        {
            switch (S.Grip)
            {
            case EGrip::Tank: case EGrip::Filling: case EGrip::Docking:
                // Wrap the outer jacket, clear of the central metering column.
                Hold(Right,S.Tank,{-3.65,-4.86,22.48},-11.f,.24f);
                Right.Pose=EKitchenHold::Tank;
                Right.Axis=-S.Tank->GetForwardVector();
                if (S.Grip==EGrip::Filling)
                    Right.SinkReach=float(Ease(S.HeldFor,0.,.31)-Ease(S.HeldFor,2.78,3.07));
                break;
            case EGrip::Beans: case EGrip::Loading:
                Hold(Right,S.Bag,{-6.48,-.28,-1.5},-12.f,.26f);
                Right.Pose=EKitchenHold::Pouch;
                Right.Axis=-S.Bag->GetForwardVector();
                break;
            case EGrip::Packet: case EGrip::Open: case EGrip::Dropping: case EGrip::Tearing:
                Hold(Right,S.Packet,{-7.68,.39,-1.12},-9.f,.29f);
                Right.Pose=EKitchenHold::Pouch;
                Right.Axis=-S.Packet->GetForwardVector();
                if (S.Grip==EGrip::Tearing)
                {
                    Hold(Left,S.PacketSeal,{6.,0.,9.23},-43.f,.28f);
                    Left.Pinch=1.f;
                }
                break;
            case EGrip::Seasoning:
                if (!Hands.bReducedMotion) Hold(Right,S.Pouch,{-2.,-2.6,0.},-47.f,.3f);
                break;
            case EGrip::AddingEgg:
                if (!Hands.bReducedMotion)
                {
                    Hold(Right,S.EggHalves[0],{-1.15,0.,.55},-46.f,.24f);
                    Hold(Left,S.EggHalves[1],{1.15,0.,.55},-46.f,.24f);
                }
                break;
            default: break;
            }
        }
        else
        {
            const bool Toasting=S.Toast.Side!=FCounter::TToast::Off;
            if (S.HoldingBowl() || S.PanFilling())
            {
                const auto* Dish=Toasting ? S.Service.Plate : S.Pot;
                const double Outer=Toasting ? 9.44 : 12.74;
                const double Height=Toasting ? 1.79 : 8.14;
                const float Roll=Toasting ? 63.f : 18.f;
                Hold(Left,Dish,{Outer,0.,Height},Roll,.34f);
                Hold(Right,Dish,{-Outer,0.,Height},Roll,.34f);
                if(!Toasting)
                {
                    Left.Pose=Right.Pose=EKitchenHold::Pan;
                    Left.Axis=Dish->GetForwardVector();
                    Right.Axis=-Left.Axis;
                }
                if (S.PanFilling())
                    Right.SinkReach=float(Ease(S.M,.04,.46)-Ease(S.M,2.82,3.37));
            }
            if (S.TakingBite() || S.Meal==EMeal::Eating)
            {
                const auto Handle=Right;
                if (Toasting) Right={S.BreakfastGrip,-34.f,.23f,true};
                else Hold(Right,S.Sticks,{-12.5,0.,.14},-32.f,.2f);
                Right.Pinch=Toasting ? .81f : .49f;
                if (Handle.bActive && S.TakingBite())
                {
                    const double Grip=Ease(S.M,0.,.17)-Ease(S.M,2.01,SingleBite);
                    Right.Point=FMath::Lerp(Handle.Point,Right.Point,Grip);
                    if (!Hands.bReducedMotion) Right.Point.Z+=11.*Grip*(1.-Grip);
                    Right.Roll=FMath::Lerp(Handle.Roll,Right.Roll,float(Grip));
                    Right.Pinch*=float(Grip);
                    Right.Openness=FMath::Lerp(Handle.Openness,Right.Openness,float(Grip));
                }
            }
            else if (Garnishing && S.BasilLeaves->IsVisible())
                Hold(Right,S.BasilLeaves,{0.,0.,.26},-41.f,.21f);
        }
        if (Door!=INDEX_NONE && !Left.bActive && !Hands.bReducedMotion)
        {
            // The other hand can still hold the mug or a bag.
            auto& Free=Door==1 && !Right.bActive ? Right : Left;
            Hold(Free,S.Doors[Door],{0.,-3.62,-10.8},-60.f,.13f);
        }
        return Left.bActive || Right.bActive;
    }

    bool FKitchen::Interact(FVector Eye,FVector Aim,bool Pressed,bool Muted,FString& Prompt,FString& Status,
                            FCompanySimulation& Sim,bool TrayAvailable)
    {
        return Scene && !Scene->Paused && Scene->Room.IsValid() &&
            Scene->Use(Eye,Aim,Pressed,Muted,Prompt,Status,Sim,TrayAvailable);
    }

    bool FKitchen::HoldingMug() const { return Scene && Scene->MugHeld; }
    bool FKitchen::MugOnTray() const { return Scene && Scene->MugOnTray(); }
    bool FKitchen::HoldingBowl() const { return Scene && Scene->HoldingBowl(); }
    bool FKitchen::BowlOnTray() const { return Scene && Scene->BowlOnTray(); }
    int32 FKitchen::BitesTaken() const { return Scene ? Scene->Bites : 0; }
    bool FKitchen::TakingBite() const { return Scene && Scene->TakingBite(); }
    bool FKitchen::CarryingCan() const
    {
        using KitchenDetail::ECan;
        return Scene && (Scene->CanState==ECan::Empty || Scene->CanState==ECan::Full || Scene->CanState==ECan::Pouring);
    }
    bool FKitchen::CarryingWater() const { return Scene && Scene->CanState==KitchenDetail::ECan::Full; }
    bool FKitchen::Watering() const { return Scene && Scene->CanState==KitchenDetail::ECan::Pouring; }
    bool FKitchen::CanGarnish() const
    {
        return Scene && Scene->BowlState==KitchenDetail::EBowl::Held && !Scene->Bites &&
            Scene->Meal==KitchenDetail::EMeal::Ready && Scene->Toast.Side==FCookingToast::Off && !Scene->WithBasil;
    }
    bool FKitchen::BasilRamen() const { return Scene && Scene->WithBasil; }
    bool FKitchen::AddBasil(FVector From)
    {
        if(!CanGarnish()) return false;
        Scene->WithBasil=true;
        Scene->HerbOrigin=From;
        Scene->HerbAge=0.;
        return true;
    }
    void FKitchen::PourWater(FVector Soil,bool Desk)
    {
        if(!CarryingWater()) return;
        Scene->MoveCan(KitchenDetail::ECan::Pouring);
        Scene->Soil=Soil;
        Scene->PouringLeft=Desk;
    }
    void FKitchen::UpdateStock(const FCompanySimulation& Sim)
    {
        if(!Scene || !Scene->Room.IsValid()) return;
        Scene->UpdateSoil(Sim);
        const bool BeanInUse=Scene->Loaded || Scene->Drink==KitchenDetail::EDrink::Coffee ||
            Scene->Drink==KitchenDetail::EDrink::Pouring;
        Scene->HasBeans=Sim.Stock(GoodCoffee)>int(BeanInUse);
        const bool PacketInUse=Scene->Meal==KitchenDetail::EMeal::Cooking ||
            (Scene->Meal==KitchenDetail::EMeal::Ready && Scene->Toast.Side==FCookingToast::Off);
        Scene->HasNoodles=Sim.Stock(GoodRamen)>int(PacketInUse);
    }

    bool FKitchen::Idle() const
    {
        return !Scene || (!Scene->Holding() && !Scene->Loaded && !Scene->DoorsOpen[0] && !Scene->DoorsOpen[1] &&
            Scene->Slide[0]==0. && Scene->Slide[1]==0. &&
            Scene->Drink==KitchenDetail::EDrink::Empty && Scene->Meal==KitchenDetail::EMeal::Empty && !Scene->Toast.Hot());
    }
    bool FKitchen::CupboardOpen(int32 I) const
    {
        return Scene && I>=0 && I<2 && Scene->DoorsOpen[I] && Scene->Slide[I]>=.98;
    }
    bool FKitchen::Carrying() const { return Scene && Scene->Holding(); }
    bool FKitchen::BeansLoaded() const { return Scene && Scene->Loaded; }
    bool FKitchen::TankFull() const { return Scene && Scene->Shots==KitchenDetail::Doses; }
    bool FKitchen::PacketOpen() const { return Scene && Scene->Grip==KitchenDetail::EGrip::Open; }
    bool FKitchen::CoffeeReady() const { return Scene && Scene->Drink==KitchenDetail::EDrink::Coffee; }
    bool FKitchen::WaterReady() const { return Scene && Scene->Drink==KitchenDetail::EDrink::Water; }
    bool FKitchen::PotBoiling() const { return Scene && Scene->Meal==KitchenDetail::EMeal::Boiling; }
    bool FKitchen::RamenReady() const
    {
        return Scene && Scene->Meal==KitchenDetail::EMeal::Ready && Scene->Toast.Side==FCookingToast::Off;
    }
    bool FKitchen::AddingChili() const { return Scene && Scene->Grip==KitchenDetail::EGrip::Seasoning; }
    bool FKitchen::ChiliRamen() const { return Scene && Scene->Chili; }
    bool FKitchen::AddingEgg() const { return Scene && Scene->Grip==KitchenDetail::EGrip::AddingEgg; }
    bool FKitchen::EggRamen() const { return Scene && Scene->WithEgg; }
}
