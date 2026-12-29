#include "HomeControls.h"
#include "WorkshopBindings.h"
#include "BotanicalLeaves.h"
#include "ModularBay.h"
#include "Worktop.h"
#include "PlantPlacement.h"
#include "LayoutPresets.h"
#include "HouseplantShape.h"
#include "AfterHoursPanel.inl"
#include "WorldClock.h"
#include "LocalNews.h"
#include "StudioRecordings.h"
#include "NewsVoices54.h"
#include "LateShift47.h"
#include "LivingWorld48.h"
#include "CherryQuizState.h"
#include "CompanySimulation.h"
#include "Kitchen.h"
#include "WorkshopAudio.h"
#include "WorkshopShipping.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "ProceduralMeshComponent.h"
#include "Components/MeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace Vectra
{
    static LocalNews::FBulletin NewsItem(const FInWorldTime& Time,const LocalNews::FNewsFacts47& Facts={})
    {
        static const bool HasSpots=StudioMaster(TEXT("Report75"))!=nullptr;
        static const unsigned DeskMask=[](){
            unsigned Mask=0;
            for(int I=0;I<8;++I)
                if(StudioMaster(*FString::Printf(TEXT("Report%d"),83+I))) Mask|=1u<<I;
            return Mask;
        }();
        return LocalNews::Current(Time,HasSpots,Facts,DeskMask);
    }

    namespace Interior
    {
        using FBatch = UInstancedStaticMeshComponent;
        using FDye = UMaterialInstanceDynamic;
        constexpr int32 PaintShift=5, PaperShift=7, RugShift=9;
        constexpr uint32 RugMask=63u<<20;
        // 0 is the original position, 1..2 move toward the window or kitchen,
        // and 3..7 move one to five steps in the opposite direction.
        constexpr int32 RugSteps(uint32 Code) { return Code<=2 ? int32(Code) : 2-int32(Code); }
        constexpr uint32 RugCode(int32 Steps) { return uint32(Steps<0 ? 2-Steps : Steps); }
        FVector RugPosition(uint32 Bits)
        {
            constexpr double Step=FHomeControls::RugStepCm;
            return {Step*RugSteps((Bits>>20)&7u),Step*RugSteps((Bits>>23)&7u),0.};
        }
        uint32 ShiftRug(uint32 Bits,int32 Forward,int32 Right)
        {
            // The 202 cm base ends at X=21. Keep it inside the window trim
            // at X=55 and the fringe clear of the kitchen and entrance.
            const int32 X=FMath::Clamp(RugSteps((Bits>>20)&7u)+Forward,-4,2);
            const int32 Y=FMath::Clamp(RugSteps((Bits>>23)&7u)+Right,-5,2);
            return (Bits&~RugMask)|(RugCode(X)<<20)|(RugCode(Y)<<23);
        }
        constexpr int32 DecorShift[]={PaintShift,PaperShift,12,14,RugShift,11,16,18};
        constexpr uint32 DecorMask(int32 Row) { return Row==5 ? 1u : 3u; }
        static_assert(UE_ARRAY_COUNT(DecorShift)==FHomeControls::DeskRow);
        constexpr const TCHAR* Options[][3]={
            {TEXT("Limestone"),TEXT("Eucalyptus"),TEXT("Terracotta")},
            {TEXT("Bare walls"),TEXT("Linen stripe"),TEXT("Sage diamonds")},
            {TEXT("Warm plaster"),TEXT("Chalk white"),TEXT("Blue mist")},
            {TEXT("Oak & cream"),TEXT("Walnut"),TEXT("Juniper")},
            {TEXT("Slate"),TEXT("Brick"),TEXT("Forest")},
            {TEXT("Low hang"),TEXT("High hang"),nullptr},
            {TEXT("Bedroom shelf"),TEXT("Living room sill"),TEXT("Bedside table")},
            {TEXT("Reading table"),TEXT("Bedroom shelf"),TEXT("Lower shelf")},
            {TEXT("Window side"),TEXT("15 cm forward"),TEXT("30 cm forward")},
            {TEXT("Honey oak"),TEXT("White ash"),TEXT("Black walnut")},
            {TEXT("By the window"),TEXT("At the keyboard"),nullptr},
            {TEXT("Against the wall"),TEXT("Pulled forward"),nullptr}
        };
        static_assert(UE_ARRAY_COUNT(Options)==FHomeControls::DecorRows);
        const FLinearColor Floors[][3]={
            {{.211f,.119f,.066f},{.184f,.105f,.06f},{.229f,.138f,.077f}},
            {{.475f,.397f,.293f},{.412f,.347f,.262f},{.524f,.449f,.351f}},
            {{.081f,.042f,.025f},{.057f,.029f,.018f},{.093f,.048f,.031f}}
        };
        const FVector Planters[]={{-417.,493.,152.},{50.,119.,79.5},{-407.,558.,49.5}};
        const FVector BookStacks[]={{-390.5,90.65,55.7},{-420.,419.,152.},{-400.,102.,20.}};
        // The two living room surfaces ship with the lamps. Temporarily put
        // the paperbacks on the permanent rail if art is unpacked first.
        int BookSupport(uint32 Bits,uint8 Mask)
        {
            return (Mask&16) ? int((Bits>>DecorShift[7])&3u) : 1;
        }
        const FLinearColor Ceilings[]={{.35f,.327f,.29f},{.61f,.60f,.56f},{.26f,.354f,.409f}};
        const FLinearColor Fronts[]={{.328f,.163f,.083f},{.169f,.074f,.036f},{.068f,.177f,.152f}};
        const FVector Clock(-426.,102.,165.), Calendar(-429.,159.,155.);
        const FVector Television(-74.,-179.,183.);
        const FRotator TVAngle(0.,35.,0.);
        const FVector ConsoleScreen(-65.,-192.,137.);
        const FRotator ConsoleAngle(0.,20.,0.);
        const FVector Switches[]={{-135.,-217.,117.},{-100.,229.,118.}};
        const FVector Lamps[]={{-414.,91.,94.},{-390.,558.,82.},{8.,520.,125.}};
        const FLinearColor Living[]={{.35f,.327f,.29f},{.185f,.32f,.285f},{.47f,.24f,.155f}};
        const FLinearColor Bedroom[]={{.394f,.397f,.355f},{.222f,.367f,.331f},{.51f,.303f,.207f}};
        const FLinearColor Rugs[]={{.062f,.091f,.097f},{.282f,.057f,.036f},{.071f,.156f,.116f}};
        const FLinearColor Trim[]={{.345f,.211f,.129f},{.73f,.47f,.217f},{.64f,.605f,.421f}};
        const FLinearColor Ink(.021f,.033f,.043f), Ivory(.83f,.767f,.613f), Coral(.695f,.109f,.044f);
        const FLinearColor Oak(.235f,.101f,.048f), BayInk(.032f,.173f,.188f);

        FDye* Dye(FBatch* Batch) { return CastChecked<FDye>(Batch->GetMaterial(0)); }

        // Small room details share the workshop finish and receive light on
        // both indoor channels. None add jobs to the virtual shadow maps.
        struct FBuilder
        {
            AActor* Owner;
            UStaticMesh *Cube,*Cylinder;
            UMaterialInterface* Surface;
            TArray<FBatch*> Parts;

            FBatch* Finish(FLinearColor Tint,bool Round=false,USceneComponent* Parent=nullptr)
            {
                auto* Batch=NewObject<FBatch>(Owner);
                Batch->SetMobility(EComponentMobility::Movable);
                Batch->SetupAttachment(Parent ? Parent : Owner->GetRootComponent());
                Batch->SetStaticMesh(Round ? Cylinder : Cube);
                Batch->SetCastShadow(false);
                Batch->SetCanEverAffectNavigation(false);
                Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Batch->SetLightingChannels(true,true,false);
                auto* M=FDye::Create(Surface,Batch);
                M->SetVectorParameterValue(TEXT("Color"),Tint);
                M->SetScalarParameterValue(TEXT("Detail"),.27f);
                M->SetScalarParameterValue(TEXT("Roughness"),.78f);
                Batch->SetMaterial(0,M);
                Parts.Add(Batch);
                return Batch;
            }

            UTextRenderComponent* Type(FVector P,float Size,const TCHAR* Words,USceneComponent* Divider=nullptr,FColor Color=FColor(38,46,47))
            {
                auto* Text=NewObject<UTextRenderComponent>(Owner);
                Text->SetMobility(EComponentMobility::Movable);
                Text->SetupAttachment(Divider ? Divider : Owner->GetRootComponent());
                Text->SetRelativeLocationAndRotation(P,FRotator(0.,Divider ? 90. : 0.,0.));
                Text->SetCastShadow(false);
                Text->SetCanEverAffectNavigation(false);
                Text->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Text->SetHorizontalAlignment(EHTA_Center);
                Text->SetVerticalAlignment(EVRTA_TextCenter);
                Text->SetTextRenderColor(Color);
                Text->SetWorldSize(Size);
                Text->SetText(FText::FromString(Words));
                Text->RegisterComponent();
                return Text;
            }
        };

        void Put(FBatch* Batch,FVector P,FVector Size,FRotator R=FRotator::ZeroRotator)
        {
            Batch->AddInstance(FTransform(R,P,Size/100.));
        }

        struct FCircuit
        {
            TArray<UPointLightComponent*> Lights;
            TArray<float> Full;
            FDye* Lens=nullptr;
            // Share the side light across the four inspection heads. Preserve
            // the separate overhead fill for the die reflection and keep the
            // shadow key, sun and transient electrical flash independent.
            TArray<TWeakObjectPtr<UPointLightComponent>> Heads;
            void IlluminateBench(bool On) const
            {
                struct FEmitter { FVector Offset; float Radius,Power; FLinearColor Tint; };
                // Local cm, fitted to the four heads and side light over the mat,
                // raised board and vertical edges. Off retains the original
                // four inspection heads with no contribution from mains.
                static const FEmitter Lit[]={
                    {FVector::ZeroVector,109,3.21f,{1,.916f,.843f}},
                    {{8.5,8.5,5.75},133.5f,3.93f,{.585f,.739f,1}},
                    {FVector::ZeroVector,119,1.787f,{.808f,.914f,1}},
                    {FVector::ZeroVector,107,5.08f,{1,.95f,.864f}}
                };
                static const FEmitter Unlit[]={
                    {FVector::ZeroVector,110,3.2f,{1,.92f,.84f}}, {FVector::ZeroVector,110,2.7f,{.48f,.66f,1}},
                    {FVector::ZeroVector,110,1.85f,{.8f,.91f,1}}, {FVector::ZeroVector,110,4.6f,{1,.96f,.9f}}
                };
                for(int32 I=0;I<Heads.Num();++I)
                    if(auto* Lamp=Heads[I].Get())
                    {
                        const auto& E=On ? Lit[I] : Unlit[I];
                        Lamp->SetRelativeLocation(E.Offset);
                        Lamp->SetAttenuationRadius(E.Radius);
                        Lamp->SetLightColor(E.Tint);
                        Lamp->SetIntensity(E.Power);
                    }
            }
            void Capture()
            {
                Full.Reset(Lights.Num());
                for(auto* L:Lights) Full.Add(L ? L->Intensity : 0.f);
            }
            void Set(bool On) const
            {
                const bool Shared=Heads.Num()==4;
                if(Shared) IlluminateBench(On);
                for(int32 I=0;I<Lights.Num();++I)
                {
                    auto* L=Lights[I];
                    if(!L) continue;
                    const float Base=Full.IsValidIndex(I) ? Full[I] : L->Intensity;
                    L->SetIntensity(Base);
                    L->SetVisibility(On && (!Shared || L->ComponentHasTag(TEXT("WorkshopTaskFill"))));
                }
                if(Lens) Lens->SetScalarParameterValue(TEXT("Emission"),On ? .96f : 0.f);
            }
        };
    }

    // Registered components and their dynamic materials live on the Office
    // actor. Bind once, never search the apartment on a clock tick.
    struct FHomeControls::FHomeScene
    {
        using FBatch=Interior::FBatch;
        using FDye=Interior::FDye;
        Interior::FCircuit Circuits[5];
        bool Outage48=false;
        UPointLightComponent* Skylight51[2]{};
        double LastSky51=-100.;
        bool bBedroomWash53=true;

        void SetBedroomWash53(bool On)
        {
            if(bBedroomWash53==On) return;
            bBedroomWash53=On;
            if(auto* Fill=Skylight51[1])
            {
                Fill->SetAttenuationRadius(On ? 412.f : 400.f);
                Fill->SetSourceRadius(On ? 22.f : 58.f);
            }
            // Switches and power loss take effect even while the clock is paused.
            LastSky51=-100.;
            ReflectedSky(Now);
        }

        // Reuse the two existing room washes, never the task or product
        // channels. The sun arc matches the yard including seasonal tilt.
        void ReflectedSky(const FInWorldTime& Time)
        {
            if(FMath::Abs(Time.Seconds-LastSky51)<.25) return;
            LastSky51=Time.Seconds;
            const double Altitude=45.*FMath::Cos((Time.Hour-12.5)*UE_DOUBLE_PI/12.)
                +10.*FMath::Sin(Time.Season*UE_DOUBLE_PI*.5);
            const float Day=float(FMath::SmoothStep(-5.,15.,Altitude));
            const float LowSun=Day*(1.f-float(FMath::SmoothStep(7.,30.,Altitude)));
            const float Cloud=FMath::Clamp(float(Time.Overcast),0.f,1.f);
            const float BlueHour=float(FMath::SmoothStep(-12.,-2.,Altitude))*(1.f-Day);
            const FLinearColor Overhead=FMath::Lerp(FLinearColor(.53f,.69f,1.f),
                FLinearColor(.70f,.84f,1.f),Day);
            const FLinearColor Storm=FMath::Lerp(Overhead,FLinearColor(.47f,.65f,.84f),Cloud*Day);
            for(int32 I=0; I<2; ++I)
            {
                auto* Fill=Skylight51[I];
                if(!Fill) continue;
                // Warm floor reflection at the patio, cooler shaded garden.
                const float Warm=LowSun*(1.f-Cloud)*(I ? .39f : .85f);
                const FLinearColor SkyColor=FMath::Lerp(Storm,FLinearColor(1.f,.54f,.27f),Warm);
                const float Strength=.25f+.10f*BlueHour+Day*(.46f-.20f*Cloud);
                const float SkyPower=Strength*(I ? .92f : 1.f);
                const float LampPower=(I==1 && bBedroomWash53) ? 1.96f : 0.f;
                const float Power=SkyPower+LampPower;
                const FLinearColor Mixed=(SkyColor*SkyPower + FLinearColor(1.f,.91f,.79f)*LampPower)/Power;
                Fill->SetLightColor(Mixed);
                Fill->SetIntensity(Power);
            }
        }
        bool BenchPresent=true;
        TArray<FDye*> LivingShades;
        FDye *Walls=nullptr,*Spare=nullptr,*Pile=nullptr,*Binding=nullptr;
        FBatch* RugLayers[3]{};
        TOptional<FVector> RugPose;
        FDye* Boards[3]{};
        uint8 Layout=0;
        TArray<TPair<USceneComponent*,FTransform>> DeskPieces;
        FTransform DeskFrame=FTransform::Identity;
        UPrimitiveComponent* Leads[3]{};
        FBatch *Accent=nullptr,*Wet=nullptr,*Sleeve=nullptr;
        USceneComponent* Roller=nullptr;
        // Inside the sill return (-75.5), patio trim (56) and crown.
        // Aim, projection, wet strokes and dry paint use one rectangle.
        static constexpr double LeftEdge=-74., RightEdge=55., BaseZ=10., TopZ=272., WallY=699.67;
        static constexpr double StripWidth=(RightEdge-LeftEdge)/Lanes;
        UProceduralMeshComponent* FoliageMesh[2]{};
        UProceduralMeshComponent* DeskFoliageMesh[2]{};
        int DryStage[2]={INDEX_NONE,INDEX_NONE};
        USceneComponent* GroceryBag=nullptr;
        // This is a print on the wall, never an extra card or a second transaction.
        USceneComponent* Print001=nullptr;
        UTextRenderComponent *Edition=nullptr,*SoldBy=nullptr,*Receipt=nullptr;
        FBatch* EditionBand=nullptr;
        int LastFinish=INDEX_NONE,LastMemory=0;
        int LastScore46=INDEX_NONE,LastBuyer46=INDEX_NONE;
        FString LastModel,LastSeller;

        static FLinearColor BandColor(int Finish)
        {
            static const FColor Colors[]={{118,185,0},{57,197,220},{244,156,69},{162,139,245},{230,85,89},{221,227,234}};
            return FLinearColor::FromSRGBColor(Colors[Finish]);
        }
        void MakeFirstSale(Interior::FBuilder& B)
        {
            using namespace Interior;
            Print001=NewObject<USceneComponent>(B.Owner);
            Print001->SetupAttachment(B.Owner->GetRootComponent());
            Print001->SetMobility(EComponentMobility::Movable);
            Print001->SetRelativeLocationAndRotation({59.7,504.,169.},FRotator(0.,90.,0.));
            Print001->RegisterComponent();
            auto* Rail=B.Finish(Oak,false,Print001);
            auto* CardStock=B.Finish(Ivory,false,Print001);
            auto* Dark=B.Finish(Ink,false,Print001);
            auto* Blades=B.Finish({.17f,.20f,.2f},false,Print001);
            auto* Fan=B.Finish({.046f,.054f,.052f},true,Print001);
            EditionBand=B.Finish(BayInk,false,Print001);
            auto* HubInk=B.Finish({.54f,.92f,.12f},false,Print001);
            Put(Rail,{0,1.,0},{48.,2.,39.});
            Put(CardStock,{0,2.,0},{45.,.15,36.});
            Put(Dark,{0,2.15,2.},{31.,.12,13.});
            Put(EditionBand,{0,2.3,8.},{31.,.14,.86});
            Put(Rail,{-2.,2.16,-4.92},{14.,.10,.85});
            Put(Dark,{-16.,2.13,1.},{.75,.09,17.});
            for(double X : {-7.55,7.55})
            {
                Put(Fan,{X,2.28,1.8},{11.,11.,.12},{0,0,90});
                for(int I=0;I<11;++I)
                {
                    const double Angle=360.*I/11., R=FMath::DegreesToRadians(Angle);
                    Put(Blades,{X+3.26*FMath::Cos(R),2.4,1.8+3.26*FMath::Sin(R)},
                        {3.75,.09,.77},{Angle+23.,0.,0.});
                }
                Put(Fan,{X,2.53,1.8},{3.52,3.52,.11},{0,0,90});
                // Small-format processor mark. The fan ink stays constant
                // independently of the founder's selected shroud finish.
                Put(HubInk,{X,2.66,1.8},{1.44,.055,1.44});
                for (double S : {-1.,1.})
                {
                    for(double I : {-.44,0.,.44})
                    {
                        Put(CardStock,{X+I,2.65,1.8+S*.98},{.21,.05,.29});
                        Put(CardStock,{X+S*.98,2.65,1.8+I},{.29,.05,.21});
                    }
                    for(double T : {-1.,1.})
                        Put(HubInk,{X+S*.98,2.66,1.8+T*.98},{.6,.05,.16},{-45.*S*T,0.,0.});
                }
                Put(Dark,{X-.23,2.72,1.76},{.68,.04,.17});
                Put(Dark,{X+.26,2.72,1.94},{.58,.04,.17},{42.,0,0});
            }
            B.Type({0,2.26,14.},2.58f,TEXT("001   /   FIRST SALE"),Print001);
            SoldBy=B.Type({0,2.26,10.8},2.38f,TEXT(""),Print001);
            Edition=B.Type({0,2.26,-8.6},3.45f,TEXT(""),Print001);
            Receipt=B.Type({0,2.26,-13.5},2.5f,TEXT(""),Print001);
        }
        void ShowFirstSale(const FCompanySimulation& Sim,bool InCompany)
        {
            const bool Show=InCompany && Sim.FirstApproved();
            if (Print001->IsVisible()!=Show) Print001->SetVisibility(Show,true);
            if (!Show) return;
            const int Score46=Sim.CustomerScore(0);
            const int Buyer46=Sim.Foundry().Cards[0].Buyer;
            const int Memory46=Sim.Capacity(0);
            const auto& Brand=Sim.FirstEdition();
            const int Finish=Brand.Stripe[0];
            if (LastFinish==Finish && LastMemory==Memory46 && LastScore46==Score46 && LastBuyer46==Buyer46 &&
                LastModel.Equals(ANSI_TO_TCHAR(Brand.Models[0]),ESearchCase::CaseSensitive) &&
                LastSeller.Equals(ANSI_TO_TCHAR(Sim.OriginalSeller()),ESearchCase::CaseSensitive)) return;
            LastModel=ANSI_TO_TCHAR(Brand.Models[0]);
            LastSeller=ANSI_TO_TCHAR(Sim.OriginalSeller());
            LastFinish=Finish;
            LastMemory=Memory46;
            LastBuyer46=Buyer46;
            LastScore46=Score46;
            Interior::Dye(EditionBand)->SetVectorParameterValue(TEXT("Color"),BandColor(Finish));
            SoldBy->SetText(FText::FromString(LastSeller.IsEmpty() ? FString(TEXT("WORKSHOP ARCHIVE")) : LastSeller));
            SoldBy->SetWorldSize(LastSeller.Len()>16 ? 1.95f : 2.38f);
            Edition->SetWorldSize(FMath::Min(3.45f,39.f/FMath::Max(1,LastModel.Len())));
            Edition->SetText(FText::FromString(LastModel));
            FString Caption46=FString::Printf(TEXT("%s  /  %d GB"),UTF8_TO_TCHAR(Sim.BuyerName(0,Buyer46)),Memory46);
            if(Score46>0) Caption46+=FString::Printf(TEXT("  /  %d pts"),Score46);
            Receipt->SetWorldSize(FMath::Min(2.50f,70.f/FMath::Max(1,Caption46.Len())));
            Receipt->SetText(FText::FromString(Caption46));
        }
        void MakeBag(Interior::FBuilder& B)
        {
            using namespace Interior;
            GroceryBag=NewObject<USceneComponent>(B.Owner);
            GroceryBag->SetupAttachment(B.Owner->GetRootComponent());
            GroceryBag->SetMobility(EComponentMobility::Movable);
            GroceryBag->SetRelativeLocation(FHomeControls::BagCenter()-FVector(0.,0.,21.));
            GroceryBag->RegisterComponent();
            auto* Kraft=B.Finish({.47f,.27f,.112f},false,GroceryBag);
            auto* Fold=B.Finish({.635f,.39f,.181f},false,GroceryBag);
            auto* Logo=B.Finish(BayInk,false,GroceryBag);
            auto* Crust=B.Finish({.72f,.47f,.22f},false,GroceryBag);
            auto* Greens=B.Finish({.18f,.44f,.17f},false,GroceryBag);
            auto* AppleCol=B.Finish({.66f,.14f,.11f},false,GroceryBag);
            // Tapered gusseted kraft paper bag body + folded sawtooth cuff lip.
            Put(Kraft,{0,0,17.},{35.5,22.2,34.});
            for(double Side : {-1.,1.})
            {
                Put(Fold,{0.,Side*11.15,33.6},{36.4,1.1,2.6});
                Put(Fold,{Side*18.0,0.,17.},{.4,1.2,33.});
                Put(Fold,{Side*17.7,0.,33.6},{1.2,22.6,2.6});
                // Subtle pleated vertical corner creases.
                Put(Fold,{Side*15.2,11.12,17.},{.4,.28,33.});
                Put(Fold,{Side*15.2,-11.12,17.},{.4,.28,33.});
            }
            Put(B.Finish(Oak,false,GroceryBag),{0,0,34.4},{34.0,21.0,.35});
            // Smooth arched twisted paper rope handles (7-segment arc per side).
            for(double Side : {-1.,1.})
            {
                for(int32 S=0;S<6;++S)
                {
                    const double T0=S/6., T1=(S+1)/6.;
                    const double A0=T0*UE_DOUBLE_PI, A1=T1*UE_DOUBLE_PI;
                    const FVector P0(FMath::Cos(A0)*7.6,Side*(8.2+FMath::Sin(A0)*1.3),34.2+FMath::Sin(A0)*9.8);
                    const FVector P1(FMath::Cos(A1)*7.6,Side*(8.2+FMath::Sin(A1)*1.3),34.2+FMath::Sin(A1)*9.8);
                    const FVector Mid=(P0+P1)*.5;
                    Put(Kraft,Mid,{(P1-P0).Size()+.9,.9,.9},(P1-P0).Rotation());
                }
            }
            Put(Logo,{0.,11.35,19.},{26.5,.45,9.8});
            B.Type({0,11.75,19.},4.1f,TEXT("PANTRY"),GroceryBag)->SetTextRenderColor(FColor(252,231,190));
            Put(Fold,{0.,11.3,7.},{35.8,.35,1.0});
            // Real rounded French baguette peeking out + leafy celery/greens + apple top!
            for(int32 BSeg=0;BSeg<5;++BSeg)
            {
                const double T=BSeg/4.;
                const double W=BSeg==0 || BSeg==4 ? 5.2 : 6.6;
                const FVector P(9.2-T*2.2,-1.5+T*.6,33.5+T*15.5);
                Put(Crust,P,{W,W*.85,4.8},{8.,-12.,0.});
            }
            for(int32 G=0;G<4;++G)
            {
                const FVector P(-8.8+G*1.3,1.2+(G%2)*1.1,36.5+G*.8);
                Put(Greens,P,{2.1,1.6,12.5},{-10.+G*5.,14.-G*6.,0.});
            }
            Put(AppleCol,{-1.5,2.5,35.6},{5.6,5.6,4.9},{0.,0.,0.});
        }
        void MakeRoller(Interior::FBuilder& B)
        {
            using namespace Interior;
            Accent=B.Finish(Bedroom[0]);
            Put(Accent,{(LeftEdge+RightEdge)*.5,699.88,(BaseZ+TopZ)*.5},{RightEdge-LeftEdge,.20,TopZ-BaseZ});
            Wet=B.Finish(Bedroom[1]);
            for(int I=0;I<Lanes;++I) Put(Wet,{0,0,0},{.01,.01,.01});
            Roller=NewObject<USceneComponent>(B.Owner);
            Roller->SetupAttachment(B.Owner->GetRootComponent());
            Roller->SetMobility(EComponentMobility::Movable);
            Roller->RegisterComponent();
            Sleeve=B.Finish(Bedroom[1],true,Roller);
            Put(Sleeve,{0,0,0},{7.,7.,StripWidth},{90.,0.,0.});
            auto* Metal=B.Finish({.42f,.44f,.45f},false,Roller);
            Put(Metal,{14.,0,0},{3.9,1.,1.});
            Put(Metal,{15.45,-4.,-5.},{1.,1.,13.3},{0.,0.,-38.66});
            Put(Metal,{7.7,-8.,-10.},{16.5,1.,1.});
            Put(Metal,{0,-8.,-14.},{1.,1.,9.});
            Put(B.Finish(Coral,true,Roller),{0,-8.,-25.},{3.9,3.9,15.});
            Put(B.Finish(Ink,true,Roller),{0,-8.,-18.},{4.2,4.2,1.9});
        }
        void EndRoller()
        {
            Wet->SetVisibility(false);
            Roller->SetVisibility(false,true);
        }
        FDye *Ceiling=nullptr,*BedroomCeiling=nullptr,*Cupboards=nullptr,*Cabinets=nullptr;
        FBatch *Hour=nullptr,*Minute=nullptr,*Marker=nullptr,*Rocker[2]{};
        FBatch *Stripes=nullptr,*Checks=nullptr,*Centers=nullptr,*Paper=nullptr;
        USceneComponent* Broadcast=nullptr;
        FBatch *TVShell[3]{},*WallArm=nullptr,*Pedestal=nullptr,*FootTrim=nullptr;
        FTransform MediaPose=FTransform::Identity;
        TArray<USceneComponent*> CabinetParts;
        TArray<USceneComponent*> ArtParts, LampParts;
        uint8 MoveInMask=0x7F;
        bool TVUnpacked=true;
        TWeakObjectPtr<AActor> Receiver;
        void SetTVSupport(bool Stand)
        {
            using namespace Interior;
            const bool ShowTV=(MoveInMask & 2) != 0;
            const FVector At=Stand ? MediaPose.TransformPosition(ConsoleScreen) : Television;
            const FQuat Angle=Stand ? MediaPose.TransformRotation(ConsoleAngle.Quaternion()) : TVAngle.Quaternion();
            for(auto* Part:TVShell)
            {
                Part->SetRelativeLocationAndRotation(At-Angle.RotateVector(Television),Angle);
                Part->SetVisibility(ShowTV);
            }
            for(auto* Layer:{Broadcast,Feature,QuizLayer})
            {
                Layer->SetRelativeLocationAndRotation(At,Angle);
                if(!ShowTV) Layer->SetVisibility(false,true);
            }
            // Changing a bulb, moving the stand or applying a finish must not
            // restart the episode, reset a forecast or capture a new bulletin.
            if(ShowTV && !TVUnpacked) Tune(Channel);
            TVUnpacked=ShowTV;
            WallArm->SetVisibility(ShowTV && !Stand);
            Pedestal->SetVisibility(ShowTV && Stand);
            FootTrim->SetVisibility(ShowTV && Stand);
        }
        FDye* Standby=nullptr;
        USceneCaptureComponent2D* NewsCamera=nullptr;
        UProceduralMeshComponent* NewsImage=nullptr;
        USceneComponent* LocalShop=nullptr;
        UTextRenderComponent *ShopName=nullptr,*ShopProduct=nullptr,*ShopSpec=nullptr;
        FBatch* ShopBand=nullptr;
        double ReportTime=-1.;
        LocalNews::FNewsFacts47 NewsFacts47{};
        int LastBeat47=INDEX_NONE,LastVoice47=0;
        FString ReportLines[3][2];
        FString MilestoneLine1,MilestoneLine2;
        int32 ReportJob=INDEX_NONE, ReportPairs=0;
        Newsroom54::FHistory Desk54;
        FString First54, Review54, Studio54, Lot54;
        int32 Penalty54=0;
        LocalNews::FBulletin Segment54(const FInWorldTime& Time) const
        {
            auto Item=NewsItem(Time,NewsFacts47);
            const double Start=Time.Seconds-FMath::Fmod(Time.Seconds,LocalNews::StorySeconds);
            const int Spot=Newsroom54::Story(Start,LocalNews::StorySeconds*LocalNews::StoriesPerEdition,
                Item.Slot%LocalNews::StoriesPerEdition,Item.Voice,FLiving48::Shortage(WorldTime(Start).Day)==1,Desk54);
            if(!Newsroom54::Installed(Spot)) return Item;
            // The fourth beat is the real signed card / production receipt.
            // No user-chosen name or financial detail is sent to an actor.
            static constexpr LocalNews::FBulletin Segments[]={
                {TEXT("FIRST SALE"), {TEXT("A local card maker"),TEXT("just passed its first customer test."),TEXT("Here's the board."),TEXT("First sale")},2,Newsroom54::First},
                {TEXT("BENCH PICK"), {TEXT("Our bench pick"),TEXT("comes from Cherry Hill."),TEXT("A five-star card, built by hand."),TEXT("Five stars")},2,Newsroom54::Review},
                {TEXT("LOCAL TECH"), {TEXT("From one desk"),TEXT("to a production run."),TEXT("This garage is shipping graphics cards."),TEXT("Garage production")},2,Newsroom54::Garage},
                {TEXT("PRODUCT WATCH"), {TEXT("Kestrel is recalling"),TEXT("its demo boards."),TEXT("Inspectors found a cooling fault."),TEXT("Kestrel demo boards only")},2,Newsroom54::Recall},
                {TEXT("LOCAL MARKET"), {TEXT("Memory is tight this week."),TEXT("Check parts prices"),TEXT("before you promise a quote."),TEXT("Local listings   /   Memory bank B")},2,Newsroom54::Memory},
                {TEXT("SAM RIVERA"), {TEXT("A video editor turned card builder."),TEXT("Sam, what made you switch sides?"),TEXT("I bought a card for my edits."),TEXT("Now I'm the one testing them before they ship.")},2,Newsroom54::Interview},
                {TEXT("NIGHT DRIVE"), {TEXT("You can still hear"),TEXT("that little clock."),TEXT("Here's the card that got us there."),TEXT("Night Drive")},2,Newsroom54::Jules},
                {TEXT("SPONSOR"), {TEXT("Stay with your build."),TEXT("Cherry Hill Slice brings dinner"),TEXT("to your door."),TEXT("Cherry Hill Slice   /   Delivery")},2,Newsroom54::Pizza},
                {TEXT("SPONSOR"), {TEXT("One bad fan?"),TEXT("Check the local repair board."),TEXT("Good parts deserve another lap."),TEXT("Local listings   /   Repairs")},2,Newsroom54::Parts}
            };
            static_assert(UE_ARRAY_COUNT(Segments)==Newsroom54::End-Newsroom54::First);
            const int Slot=Item.Slot;
            Item=Segments[Spot-Newsroom54::First];
            Item.Slot=Slot;
            return Item;
        }
        static int Beat54(double Seconds,int Voice)
        {
            return Newsroom54::IsCast(Voice) ?
                Newsroom54::Beat(FMath::Fmod(Seconds,LocalNews::StorySeconds),Voice) :
                LocalNews::CaptionBeat47(Seconds,Voice);
        }
        FString CaptionAt(const FInWorldTime& Time) const
        {
            const int32 Story=LocalNews::Airing(Time.Seconds,ReportTime);
            if(Story==INDEX_NONE)
            {
                const auto Item=Segment54(Time);
                if(!Newsroom54::IsCast(Item.Voice)) return LocalNews::Caption(Time,Item);
                const int Beat=Beat54(Time.Seconds,Item.Voice);
                if(Beat==3)
                {
                    if(Item.Voice==Newsroom54::First) return First54;
                    if(Item.Voice==Newsroom54::Review) return Review54;
                    if(Item.Voice==Newsroom54::Jules) return Studio54;
                    if(Item.Voice==Newsroom54::Garage) return Lot54;
                }
                return FString(Item.Lines[Beat]);
            }
            return ReportLines[Story][FMath::Fmod(Time.Seconds,LocalNews::StorySeconds)>=LocalNews::StorySeconds*.5 ? 1 : 0];
        }
        void UpdateShop(const FCompanySimulation& Sim,bool InCompany)
        {
            const int32 Job=InCompany && Sim.FirstApproved() ? Sim.JobIndex()-(Sim.AtDestination() ? 0 : 1) : INDEX_NONE;
            const int32 Pairs=Job<0 ? 0 : Sim.Pairs().Completed();
            const auto& Line54=Sim.Line45();
            const double Paid54=Job>=0 ? Line54.PaidAt : -1.;
            const int32 Penalty=Job>=0 ? Sim.ServicePenalty41(Job) : 0;
            if(Job==ReportJob && Pairs==ReportPairs && Desk54.LotPaid==Paid54 && Penalty==Penalty54) return;
            Desk54={};
            Penalty54=Penalty;
            First54.Reset(); Review54.Reset(); Studio54.Reset(); Lot54.Reset();
            ReportJob=Job;
            ReportPairs=Pairs;
            ReportTime=-1.;
            NewsFacts47={};
            LastMinute=INDEX_NONE;
            if(Job<0) return;
            const auto Card=Sim.LatestApproval();
            NewsFacts47.Jules=Sim.JulesApprovedAt47();
            if(Job>0) NewsFacts47.Shop=Card.ApprovedAt;
            if(Card.ApprovedAt<0.) return;
            const auto Label54=[](const auto& Signed){
                const FString Name(Signed.Seller[0] ? ANSI_TO_TCHAR(Signed.Seller) : TEXT("Local workshop"));
                return FString::Printf(TEXT("%s  /  %s  /  %d GB"),*Name,ANSI_TO_TCHAR(Signed.Model),Signed.GB);
            };
            const auto FirstCard=Sim.ApprovalFor47(0);
            Desk54.FirstApproval=FirstCard.ApprovedAt;
            First54=Label54(FirstCard);
            if(Sim.RatingFor(Job)==5)
            {
                Desk54.ReviewApproval=Card.ApprovedAt;
                Review54=FString::Printf(TEXT("%s  /  %d pts  /  5 stars"),ANSI_TO_TCHAR(Card.Model),Card.Score);
            }
            if(NewsFacts47.Jules>=0.)
            {
                Desk54.TributeEnd=LateShift47::FirstAir(NewsFacts47.Jules,StartMinute,SecondsPerMinute)+9.35;
                Studio54=Label54(Sim.ApprovalFor47(Sim.JulesJob47()));
            }
            if(Paid54>=0.)
            {
                Desk54.LotPaid=Paid54;
                Desk54.Hired=Sim.Team44().Hired!=0;
                for(int I=0;I<Sim.ApprovedCount();++I)
                    if(Sim.Foundry().Cards[I].Buyer==2) Desk54.Customer=true;
                for(const auto Qty:Line54.Assisted) if(Qty) Desk54.Tested=true;
                Lot54=FString::Printf(TEXT("Garage deliveries  /  %d cards"),Line54.Units());
            }
            ReportTime=Pairs ? Sim.Pairs().LastPaidAt : Card.ApprovedAt;
            auto SetLine=[](UTextRenderComponent* Line,const FString& Words)
            {
                Line->SetWorldSize(FMath::Min(4.4f,46.f/FMath::Max(1,Words.Len())));
                Line->SetText(FText::FromString(Words));
            };
            if(Pairs)
            {
                // Pair receipts do not store the original seller.
                const bool Film=Sim.Pairs().Last==PairDrift;
                const FString Buyer=Film ? TEXT("Drift Animation") : TEXT("Cedar College");
                SetLine(ShopName,Buyer);
                SetLine(ShopProduct,Film ? TEXT("Animation studio") : TEXT("Campus lab"));
                SetLine(ShopSpec,TEXT("Two cards"));
                ReportLines[0][0]=Buyer+TEXT(" buys two GPUs");
                ReportLines[0][1]=TEXT("Local workshop fills the order");
                ReportLines[1][0]=TEXT("Local maker delivers a pair");
                ReportLines[1][1]=FString::Printf(TEXT("%d cards in partner orders"),2*Pairs);
                ReportLines[2][0]=Buyer+TEXT(" takes delivery");
                ReportLines[2][1]=Film ? TEXT("Two GPUs for the studio") : TEXT("Two GPUs for the campus lab");
            }
            else
            {
                const FString Seller=Card.Seller[0] ? FString(ANSI_TO_TCHAR(Card.Seller)) : FString(TEXT("Local workshop"));
                const FString Model(ANSI_TO_TCHAR(Card.Model));
                SetLine(ShopName,Seller);
                SetLine(ShopProduct,Model);
                SetLine(ShopSpec,FString::Printf(TEXT("%d GB   /   %d pts"),Card.GB,Card.Score));
                ReportLines[0][0]=Job ? TEXT("Local GPU passes buyer testing") : TEXT("First sale for a local GPU maker");
                ReportLines[0][1]=Seller.Contains(TEXT("Cherry Hill")) ? Seller+TEXT(", MD") : Seller+TEXT(" in Cherry Hill");
                ReportLines[1][0]=Model+TEXT(" passes testing");
                ReportLines[1][1]=FString::Printf(TEXT("%d points on the city test"),Card.Score);
                ReportLines[2][0]=Seller+TEXT(" ships a GPU");
                ReportLines[2][1]=FString::Printf(TEXT("Buyer approved the %d GB model"),Card.GB);
            }
            if(!MilestoneLine1.IsEmpty())
            {
                ReportLines[2][0]=MilestoneLine1;
                ReportLines[2][1]=MilestoneLine2;
            }
            Interior::Dye(ShopBand)->SetVectorParameterValue(TEXT("Color"),Pairs ?
                FLinearColor(.05f,.41f,.46f) : BandColor(Card.Stripe));
        }
        FBatch* SegmentBar=nullptr;
        int32 LastSegment=INDEX_NONE,LastWeatherDay=0,LastWeatherHour=INDEX_NONE;
        UTextRenderComponent* District=nullptr;
        UTextRenderComponent *Headline=nullptr,*Station=nullptr,*OnAirTime=nullptr;
        AfterHours::FPanel Panel;
        int32 Channel=0;
        USceneComponent *Feature=nullptr,*Cutaway[3]{};
        FBatch *Rotors[2]{},*Pulse[2]{},*ChapterMark=nullptr;
        UTextRenderComponent* Chapter=nullptr;
        double FeatureStart=0.;
        int32 LastFrame=INDEX_NONE,LastChapter=INDEX_NONE;
        USceneComponent *Print=nullptr,*Plant=nullptr,*LeftPlant=nullptr,*Books=nullptr;
        USceneComponent* Chair=nullptr;
        USceneComponent* ChairSwivel=nullptr;
        // A temporary gesture on the child node. Never part of the saved
        // chair pose, the desk's sliding rail or the player's blocker.
        double SpinTime=-1.;
        bool ShortSpin=false;
        double ReturnYaw=0.;
        void RestChair()
        {
            if(SpinTime>=0.f && ChairSwivel) ChairSwivel->SetRelativeRotation(FQuat::Identity);
            SpinTime=-1.;
            ReturnYaw=0.;
        }
        void TurnChair(float Delta,bool ReducedMotion)
        {
            if(SpinTime<0.f || Delta<=0.f || !ChairSwivel) return;
            if(ReducedMotion && !ShortSpin)
            {
                // If preferences changed in flight, settle along the nearest
                // arc from the existing angle without a jump or another turn.
                ReturnYaw=ChairSwivel->GetRelativeRotation().Yaw;
                if(FMath::IsNearlyZero(ReturnYaw)) {RestChair(); return;}
                ShortSpin=true;
                SpinTime=0.f;
            }
            SpinTime+=Delta;
            const double Duration=ShortSpin ? .65+FMath::Abs(ReturnYaw)/180. : 1.55;
            if(SpinTime+1.e-6>=Duration) {RestChair(); return;}
            const double T=SpinTime/Duration;
            const double Angle=!ShortSpin ? 360.*T*T*(6.-8.*T+3.*T*T) :
                ReturnYaw!=0. ? ReturnYaw*(1.-T*T*(3.-2.*T)) : 128.*T*T*(1.-T)*(1.-T);
            // Set identity before the final subpixel step falls under the
            // component's quaternion comparison tolerance on fast displays.
            if(T>.5 && FMath::Abs(FRotator::NormalizeAxis(Angle))<.025)
                ChairSwivel->SetRelativeRotation(FQuat::Identity);
            else ChairSwivel->SetRelativeRotation(FRotator(0.,Angle,0.));
        }
        FVector ChairBackTarget() const
        {
            const FVector Rest(-98.,-144.,81.);
            if(SpinTime<0.f || !ChairSwivel) return Rest;
            const auto Pose=ChairSwivel->GetRelativeTransform();
            return Pose.TransformPosition(Rest-Pose.GetLocation());
        }
        TArray<USceneComponent*> SofaParts;
        bool ChairAside=false;
        float ChairFraction=0.f;
        UTextRenderComponent* Date=nullptr;
        UTextRenderComponent* WeekLabel=nullptr;
        UTextRenderComponent* WeekDates[DaysPerWeek]={};
        int32 LastMinute=-1, LastDay=-1;
        FInWorldTime Now;

        void Bind(AActor* Office)
        {
            using namespace Interior;
            TArray<FBatch*> Batches;
            Office->GetComponents(Batches);
            for(auto* Part:Office->GetComponentsByTag(USceneComponent::StaticClass(),TEXT("HomeOfficeGroup")))
            {
                auto* Piece=CastChecked<USceneComponent>(Part);
                DeskPieces.Emplace(Piece,Piece->GetRelativeTransform());
            }
            for(int32 I=0;I<3;++I)
            {
                if(auto* Layer=Office->FindComponentByTag<FBatch>(FName(*FString::Printf(TEXT("HomeFloor%d"),I))))
                    Boards[I]=Dye(Layer);
                Leads[I]=Office->FindComponentByTag<UPrimitiveComponent>(FName(*FString::Printf(TEXT("OfficeLead%d"),I)));
                if(Leads[I]) Leads[I]->SetHiddenInGame(I!=0);
            }
            TArray<UProceduralMeshComponent*> ProcMeshes;
            Office->GetComponents(ProcMeshes);
            for(auto* M:ProcMeshes)
            {
                if(M->ComponentHasTag(TEXT("HomeLeaf"))) FoliageMesh[0]=M;
                if(M->ComponentHasTag(TEXT("HomeShoot"))) FoliageMesh[1]=M;
                if(M->ComponentHasTag(TEXT("DeskLeaf"))) DeskFoliageMesh[0]=M;
                if(M->ComponentHasTag(TEXT("DeskShoot"))) DeskFoliageMesh[1]=M;
            }
            for(auto* B:Batches)
            {
                if(B->ComponentHasTag(TEXT("LivingWalls"))) Walls=Dye(B);
                if(B->ComponentHasTag(TEXT("BedroomWalls"))) Spare=Dye(B);
                if(B->ComponentHasTag(TEXT("LivingCeiling"))) Ceiling=Dye(B);
                if(B->ComponentHasTag(TEXT("BedroomCeiling"))) BedroomCeiling=Dye(B);
                if(B->ComponentHasTag(TEXT("HomeCabinets"))) Cabinets=Dye(B);
                if(B->ComponentHasTag(TEXT("HomeRugBase"))) RugLayers[0]=B;
                if(B->ComponentHasTag(TEXT("HomeRug"))) { RugLayers[1]=B; Pile=Dye(B); }
                if(B->ComponentHasTag(TEXT("HomeBinding"))) { RugLayers[2]=B; Binding=Dye(B); }
                if(B->ComponentHasTag(TEXT("LivingShade"))) LivingShades.AddUnique(Dye(B));
                constexpr const TCHAR* LensTags[]={TEXT("LivingLens"),TEXT("BedroomLens"),
                    TEXT("ReadingShade"),TEXT("BedShade"),TEXT("WorkLens")};
                for(int32 I=0;I<5;++I)
                    if(B->ComponentHasTag(LensTags[I])) Circuits[I].Lens=Dye(B);
            }
            // The two sliding fronts share their finish with the cupboard frame.
            if(auto* Frame=Office->FindComponentByTag<UMeshComponent>(TEXT("HomeCupboards")))
                Cupboards=Cast<FDye>(Frame->GetMaterial(0));
            Plant=Office->FindComponentByTag<USceneComponent>(TEXT("HomePlant"));
            LeftPlant=Office->FindComponentByTag<USceneComponent>(TEXT("HomeDeskPlant"));
            for(auto* Part:Office->GetComponentsByTag(USceneComponent::StaticClass(),TEXT("HomeSofa")))
                SofaParts.Add(CastChecked<USceneComponent>(Part));
            for(auto* Piece:Office->GetComponentsByTag(USceneComponent::StaticClass(),TEXT("HomeConsole")))
                CabinetParts.Add(CastChecked<USceneComponent>(Piece));
            for(auto* Piece:Office->GetComponentsByTag(USceneComponent::StaticClass(),TEXT("HomeTriptych")))
                ArtParts.Add(CastChecked<USceneComponent>(Piece));
            for(const TCHAR* LampTag:{TEXT("MoveInLamps"),TEXT("ReadingShade"),TEXT("BedShade")})
                for(auto* Piece:Office->GetComponentsByTag(USceneComponent::StaticClass(),LampTag))
                    LampParts.AddUnique(CastChecked<USceneComponent>(Piece));
            Chair=Office->FindComponentByTag<USceneComponent>(TEXT("HomeDeskChair"));
            ChairSwivel=Office->FindComponentByTag<USceneComponent>(TEXT("HomeChairSwivel"));
            Books=Office->FindComponentByTag<USceneComponent>(TEXT("HomePaperbacks"));
            // The original bedside shade emitted but had no local light.
            auto* Bed=NewObject<UPointLightComponent>(Office);
            Bed->SetupAttachment(Office->GetRootComponent());
            Bed->SetMobility(EComponentMobility::Movable);
            Bed->SetRelativeLocation({-373.,558.,80.});
            Bed->SetCastShadows(false);
            Bed->SetLightColor({1.f,.55f,.26f});
            Bed->SetSourceRadius(10.f);
            Bed->SetAttenuationRadius(148.f);
            Bed->SetIntensity(42.f);
            Bed->RegisterComponent();
            Circuits[3].Lights.Add(Bed);
            TArray<UPointLightComponent*> Lights;
            Office->GetComponents(Lights);
            for(auto* L:Lights)
            {
                if(L->ComponentHasTag(TEXT("LoungeSkylight51"))) Skylight51[0]=L;
                if(L->ComponentHasTag(TEXT("BedroomSkylight51"))) Skylight51[1]=L;
                // Reflected desk and cabinet light must die with the practicals.
                if(L->ComponentHasTag(TEXT("ApartmentBounceLight")))
                {
                    Circuits[0].Lights.Add(L);
                    continue;
                }
                // Leave daylight, the PC, packing and inspection fills alone.
                const FVector P=L->GetRelativeLocation();
                if(P.Equals({-196,-18,203}) || P.Equals({-146,-162,161}) ||
                   P.Equals({-47,180,130}) || P.Equals({58,-74,151})) Circuits[0].Lights.Add(L);
                if(P.Equals({-81,424,152})) Circuits[1].Lights.Add(L);
                if(P.Equals({-394,91,89}) || P.Equals({-366,0,178})) Circuits[2].Lights.Add(L);
                if(P.Equals({4,515,116}) || P.Equals({30,462,155})) Circuits[4].Lights.Add(L);
            }
            for(auto& C:Circuits) C.Capture();
        }

        void Almanac(Interior::FBuilder& B,FBatch* Dark,FBatch* Cream,FBatch* Red)
        {
            using namespace Interior;
            const FRotator Disc(90.,0.,0.);
            Put(B.Finish(Oak,true),Clock-FVector(2,0,0),{39.,39.,4.},Disc);
            Put(B.Finish(Ivory,true),Clock,{36.6,36.6,.35},Disc);
            auto* Brass=B.Finish({.73f,.408f,.116f},true);
            Dye(Brass)->SetScalarParameterValue(TEXT("Metallic"),.88f);
            Dye(Brass)->SetScalarParameterValue(TEXT("Roughness"),.38f);
            // Stepped bezel catches window light beyond the dial.
            Put(Brass,Clock-FVector(.021,0.,0.),{37.7,37.7,.13},Disc);
            for(int32 I=0;I<60;++I)
            {
                const bool Major=I%5==0;
                const FRotator R(0.,0.,-6.*I);
                Put(Dark,Clock+R.RotateVector({.26,0,Major ? 15.6 : 16.5}),
                    {.1,Major ? .68 : .2,Major ? 2.6 : .8},R);
            }
            Hour=B.Finish(Ink);
            Minute=B.Finish(Coral);
            Put(Hour,{.45,0,4.},{.23,1.35,12.});
            Put(Minute,{.77,0,6.},{.2,.68,16.});
            Put(Hour,{.46,0,-2.4},{.21,1.72,.94});
            Put(Minute,{.78,0,-2.86},{.17,1.44,1.35});
            Put(Brass,Clock+FVector(1.,0,0),{2.2,2.2,.36},Disc);

            // The weekly tear-off sheet keeps the Cecil County farm print.
            const auto Page=[&](FBatch* M,double X,double Y,double Z,double W,double H)
            {
                Put(M,Calendar+FVector(X,Y,Z),{.09,W,H});
            };
            Put(B.Finish(Oak),Calendar-FVector(.56,0,0),{.86,39.,49.});
            Page(Cream,0,0,0,38.,48.);
            for(int I=-6;I<=6;++I) Page(Dark,.12,I*2.6,23.4,.36,2.45);
            auto* Sky=B.Finish({.215f,.44f,.502f});
            auto* Ridge=B.Finish(BayInk);
            auto* Sun=B.Finish({.997f,.602f,.155f},true);
            Page(Sky,.12,0,12.,35.,18.);
            Put(Sun,Calendar+FVector(.24,8.,14.),{8.,8.,.1},Disc);
            // Two low hills, the end wall of a barn and a split-rail fence.
            const auto Stroke=[&](FBatch* M,double X,double Y,double Z,double W,double H,double Angle)
            {
                Put(M,Calendar+FVector(X,Y,Z),{.09,W,H},FRotator(0.,0.,Angle));
            };
            Stroke(Ridge,.35,4.,8.,26.,4.9,-6.);
            Stroke(Ridge,.46,-6.,8.4,22.,5.4,8.);
            Page(Ridge,.57,0,6.,35.,4.);
            Page(Red,.69,-6.,11.4,8.8,5.);
            Page(Red,.69,-6.,14.56,5.,1.36);
            Page(Cream,.81,-6.,11.15,3.65,4.15);
            Page(Dark,.93,-6.,11.,2.92,3.72);
            Page(Cream,1.05,-6.,11.,.25,3.72);
            Page(Cream,.82,-6.,14.22,1.3,1.25);
            for(int Side : {-1,1})
            {
                Stroke(Dark,.93,-6.+Side*2.64,14.66,6.36,.81,Side*27.);
            }
            Page(Dark,1.06,0,5.95,35.,5.9);
            for(int I=0;I<4;++I) Page(Cream,1.17,3.+I*4.,7.4,.42,3.55);
            for(double Z : {6.95,8.27}) Page(Cream,1.28,9.,Z,13.,.25);
            Page(Red,.15,0,-2.8,34.,.28);
            B.Type(Calendar+FVector(.31,0,.05),3.5f,TEXT("CHERRY HILL"));
            Date=B.Type(Calendar+FVector(.31,0,-6.9),5.4f,TEXT(""));
            WeekLabel=B.Type(Calendar+FVector(.31,0,-12.2),2.9f,TEXT(""));
            for(int I=0;I<DaysPerWeek;++I)
            {
                const double Y=14.4-4.8*I;
                WeekDates[I]=B.Type(Calendar+FVector(.31,Y,-17.6),3.25f,TEXT(""));
            }
            Marker=B.Finish(Coral);
            Put(Marker,{.19,0,-20.7},{.11,3.75,.72});
        }

        void Divider(Interior::FBuilder& B,FBatch* Dark,FBatch* Cream)
        {
            using namespace Interior;
            for(int I=0;I<2;++I)
            {
                Put(Cream,Switches[I]-FVector(0.,2.,0.),{10.,2.,14.});
                Put(Dark,Switches[I]-FVector(0.,.87,0.),{6.7,.5,9.7});
                for(double S:{-1.,1.})
                    Put(Dark,Switches[I]+FVector(0.,-.92,5.84*S),{.89,.19,.19},{0.,0.,0.});
                // Subtle glowing locator dot so players can always spot the light switch in the dark.
                auto* GlowDot=B.Finish({.74f,.95f,.42f},false);
                Dye(GlowDot)->SetScalarParameterValue(TEXT("Emission"),1.85f);
                Dye(GlowDot)->SetScalarParameterValue(TEXT("Detail"),0.f);
                Put(GlowDot,Switches[I]+FVector(0.,-.96,6.85),{1.6,.18,.65});
                Rocker[I]=B.Finish({.694f,.64f,.49f});
                Put(Rocker[I],{0,0,0},{6.,1.6,9.});
                // The tactile ridges rotate with the existing rocker.
                for(double Z:{-3.3,-2.72,-2.14})
                    Put(Rocker[I],{0.,.864,Z},{4.66,.23,.16});
            }

            // The TV rotates on a short swivel. Both mounts share one screen,
            // one standby LED and the same capture target, even during edits.
            WallArm=B.Finish(Ink);
            Put(WallArm,{-60.,-218.,183.},{22.,3.,25.});
            Put(WallArm,{-66.,-200.,183.},{5.,37.,5.},{0.,17.,0.});
            Put(WallArm,{-49.,-217.,124.},{1.5,1.2,94.});
            Pedestal=B.Finish({.014f,.017f,.018f});
            FootTrim=B.Finish({.155f,.142f,.119f});
            Pedestal->SetCastShadow(true);
            Put(Pedestal,{-63.,-199.,78.65},{37.,19.,1.30});
            Put(FootTrim,{-63.,-199.,79.42},{36.6,18.6,.24});
            Put(Pedestal,{-63.,-199.,79.77},{35.9,17.9,.48});
            // Adjustable VESA post. The lower bezel clears the desk chair
            // when viewed from either of the two starting sofa positions.
            Put(Pedestal,{-62.,-200.,92.},{7.,4.,25.},ConsoleAngle);
            Put(FootTrim,{-62.,-200.,104.5},{7.35,4.25,1.},ConsoleAngle);
            const double Bracket=ConsoleScreen.Z-8.;
            Put(Pedestal,{-62.,-200.,(Bracket+104.)*.5},{6.,3.4,Bracket-104.},ConsoleAngle);
            Put(FootTrim,{-62.,-200.,81.},{7.55,4.5,1.2},ConsoleAngle);
            Put(Pedestal,{-62.,-199.45,Bracket},{19.,4.8,8.},ConsoleAngle);
            Put(Pedestal,{-58.,-210.,78.48},{.6,14.,.62});
            Put(Pedestal,{-58.,-217.,70.},{.6,.6,17.5});
            Put(Pedestal,{-58.,-215.75,61.45},{.6,3.1,.6});
            Put(FootTrim,{-58.,-215.2,61.45},{2.5,.65,2.5});
            auto* Cabinet=B.Finish(Ink);
            Put(Cabinet,Television-FVector(0,5,0),{44.,2.,24.});
            Put(Cabinet,Television-FVector(0,2.3,0),{98.,4.,56.5});
            auto* Glass=B.Finish({.008f,.013f,.021f});
            Dye(Glass)->SetScalarParameterValue(TEXT("Roughness"),.19f);
            Put(Glass,Television-FVector(0,.18,0),{96.,.26,54.});
            // Recessed lower speaker slots, a true side seam and a short
            // covered service run into the wall behind the mount.
            for(double S:{-1.,1.})
            {
                Put(Glass,Television+FVector(S*49.,-1.56,0.),{.13,.24,54.8});
                for(int I=0;I<12;++I)
                    Put(Glass,Television+FVector(S*(18.+I*1.11),-.25,-27.64),{.71,.15,.34});
            }
            Put(Cabinet,Television+FVector(-31.,-5.,-9.),{4.,2.,13.});
            auto* Led=B.Finish(Coral);
            Standby=Dye(Led);
            Put(Led,Television+FVector(43.,-.24,-27.64),{1.,.18,.28});

            TVShell[0]=Cabinet;
            TVShell[1]=Glass;
            TVShell[2]=Led;
            Cabinet->SetCastShadow(true);

            // Cecil County local programming shares the same panel.
            Broadcast=NewObject<USceneComponent>(B.Owner);
            Broadcast->SetMobility(EComponentMobility::Movable);
            Broadcast->SetupAttachment(B.Owner->GetRootComponent());
            Broadcast->ComponentTags.Add(TEXT("HomeTVPanel"));
            Broadcast->SetRelativeLocationAndRotation(Television,TVAngle);
            Broadcast->RegisterComponent();
            const auto Pixel=[&](FLinearColor Tint,bool Disc=false)
            {
                auto* M=B.Finish(Tint,Disc,Broadcast);
                Dye(M)->SetScalarParameterValue(TEXT("Emission"),.72f);
                Dye(M)->SetScalarParameterValue(TEXT("Detail"),0.f);
                return M;
            };
            // Pick up a single shot per editorial cut. Allocate the small target
            // on first use only. No continuous capture while watching or away.
            auto* Night=Pixel({.008f,.020f,.032f});
            auto* Jade=Pixel({.47f,.84f,.21f});
            auto* SlateBand=Pixel({.010f,.020f,.028f});
            Dye(SlateBand)->SetScalarParameterValue(TEXT("Emission"),.35f);
            auto* SlateEdge=Pixel({.09f,.15f,.18f});
            Put(Night,{0.,.0,0.},{96.,.025,54.});
            Put(SlateBand,{0.,.17,-21.5},{96.,.04,11.});
            Put(SlateEdge,{0.,.19,-15.9},{96.,.03,.32});
            Put(SlateBand,{-30.,.20,21.},{31.,.04,7.});
            Put(SlateBand,{36.,.20,21.},{19.,.04,7.});
            Put(Jade,{-45.1,.25,21.},{.95,.03,7.});
            Put(Jade,{-46.8,.25,-21.5},{1.1,.03,11.});
            Put(SlateBand,{-28.,.18,-13.},{35.,.04,6.});
            SegmentBar=Pixel({.47f,.84f,.21f});
            Put(SegmentBar,{0.,.29,-26.5},{96.,.03,.91});
            const FColor TVWhite(244,248,246);
            const FColor TVLime(192,246,91);
            const FColor TVMuted(196,214,220);
            Station=B.Type({-29.6,.32,21.},3.14f,TEXT(""),Broadcast,TVWhite);
            District=B.Type({-28.,.32,-13.},2.77f,TEXT(""),Broadcast,TVLime);
            OnAirTime=B.Type({36.,.32,21.},3.62f,TEXT(""),Broadcast,TVWhite);
            Headline=B.Type({0,.32,-21.1},3.83f,TEXT(""),Broadcast,TVWhite);
            // Force crisp translucent-unlit fallback so room shadows never darken TV text.
            if (auto* UnlitText=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineMaterials/DefaultTextMaterialTranslucent.DefaultTextMaterialTranslucent")))
                for (auto* T : {Station,District,OnAirTime,Headline}) T->SetTextMaterial(UnlitText);

            LocalShop=NewObject<USceneComponent>(B.Owner);
            LocalShop->SetupAttachment(Broadcast);
            LocalShop->SetMobility(EComponentMobility::Movable);
            LocalShop->RegisterComponent();
            auto* Ticket=B.Finish({.014f,.026f,.034f},false,LocalShop);
            Dye(Ticket)->SetScalarParameterValue(TEXT("Emission"),.35f);
            Dye(Ticket)->SetScalarParameterValue(TEXT("Detail"),0.f);
            ShopBand=B.Finish(BayInk,false,LocalShop);
            Put(Ticket,{-19.5,.24,3.8},{52.,.03,21.7});
            Put(ShopBand,{-44.5,.29,3.8},{1.9,.03,21.7});
            Put(ShopBand,{-19.,.29,.25},{42.,.03,.34});
            ShopName=B.Type({-19.,.32,10.},4.1f,TEXT(""),LocalShop,TVLime);
            ShopProduct=B.Type({-19.,.32,4.},4.1f,TEXT(""),LocalShop,TVWhite);
            ShopSpec=B.Type({-19.,.32,-3.3},3.3f,TEXT(""),LocalShop,TVMuted);
            if (auto* UnlitText=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineMaterials/DefaultTextMaterialTranslucent.DefaultTextMaterialTranslucent")))
                for (auto* T : {ShopName,ShopProduct,ShopSpec}) T->SetTextMaterial(UnlitText);
            LocalShop->SetVisibility(false,true);

            // Eight safe hanging points on this wall. Moving the entire frame
            // keeps the glass, mount and original coastal print together.
            Print=NewObject<USceneComponent>(B.Owner);
            Print->SetMobility(EComponentMobility::Movable);
            Print->SetupAttachment(B.Owner->GetRootComponent());
            Print->RegisterComponent();
            Put(B.Finish(Ink,false,Print),{0,1.2,0},{42.,2.4,49.});
            auto* Mount=B.Finish(Ivory,false,Print);
            Put(Mount,{0,2.5,0},{39.4,.4,46.4});
            Put(B.Finish({.89f,.422f,.195f},false,Print),{0,2.85,2.},{33.,.22,35.});
            Put(B.Finish({1.f,.79f,.368f},true,Print),{-6.,3.1,9.},{13.,13.,.18},{0.,0.,90.});
            auto* Horizon=B.Finish(BayInk,false,Print);
            for(int I=0;I<55;++I)
            {
                const double Height=10.+2.2*FMath::Cos(I*.21)+I*.13;
                Put(Horizon,{-16.2+.6*I,3.28,-15.5+Height*.5},{.604,.14,Height});
            }
            for(int I=0;I<6;++I)
                Put(Mount,{-6.+(I%2)*2,3.52,-5.-I*1.7},{10.-I,.13,.39});
            Put(Horizon,{0,3.,-19.},{12.,.14,.42});
        }

#include "ChipLabTV.inl"
#include "CherryQuizTV.inl"

        void Photograph(int32 Shot)
        {
            if(!NewsCamera)
            {
                auto* Owner=Broadcast->GetOwner();
                auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Opaque.Widget3DPassThrough_Opaque"));
                if(!Material) return;
                NewsCamera=NewObject<USceneCaptureComponent2D>(Owner);
                NewsCamera->SetupAttachment(Owner->GetRootComponent());
                NewsCamera->bCaptureEveryFrame=false;
                NewsCamera->bCaptureOnMovement=false;
                NewsCamera->bUseRayTracingIfEnabled=false;
                NewsCamera->ShowFlags.SetMotionBlur(false);
                NewsCamera->ShowFlags.SetDynamicShadows(false);
                NewsCamera->ShowFlags.SetScreenSpaceReflections(false);
                NewsCamera->ShowFlags.SetTemporalAA(false);
                NewsCamera->CaptureSource=SCS_FinalColorLDR;
                auto* Target=NewObject<UTextureRenderTarget2D>(NewsCamera);
                Target->ClearColor=FLinearColor::Black;
                Target->InitCustomFormat(768,432,PF_B8G8R8A8,false);
                NewsCamera->TextureTarget=Target;
                NewsCamera->RegisterComponent();

                NewsImage=NewObject<UProceduralMeshComponent>(Owner);
                NewsImage->SetupAttachment(Broadcast);
                NewsImage->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                NewsImage->SetCanEverAffectNavigation(false);
                NewsImage->SetCastShadow(false);
                const TArray<FVector> P={{-47.95,.085,26.95},{47.95,.085,26.95},
                                        {47.95,.085,-26.95},{-47.95,.085,-26.95}};
                const TArray<FVector2D> UV={{0.,0.},{1.,0.},{1.,1.},{0.,1.}};
                const TArray<int32> Tri={0,2,1,0,3,2};
                TArray<FVector> N;
                N.Init(FVector::RightVector,4);
                NewsImage->CreateMeshSection(0,P,Tri,N,UV,TArray<FColor>(),TArray<FProcMeshTangent>(),false);
                auto* Display=FDye::Create(Material,NewsImage);
                Display->SetTextureParameterValue(TEXT("SlateUI"),Target);
                Display->SetVectorParameterValue(TEXT("TintColorAndOpacity"),FLinearColor::White);
                Display->SetVectorParameterValue(TEXT("BackColor"),FLinearColor::Black);
                NewsImage->SetMaterial(0,Display);
                NewsImage->RegisterComponent();
            }
            const FVector From[]={{540,350,152},{542,115,111},{1240,405,375},{562,112,182}};
            const FVector Toward[]={{1030,580,222},{360,-180,131},{1120,1920,337},{1530,1270,420}};
            NewsCamera->FOVAngle=Shot==3 ? 81.f : Shot==2 ? 57.f : 67.f;
            NewsCamera->SetRelativeLocationAndRotation(From[Shot],(Toward[Shot]-From[Shot]).Rotation());
            NewsCamera->CaptureSceneDeferred();
        }

        void Bulletin()
        {
            const auto Item=Segment54(Now);
            LastVoice47=Item.Voice;
            LastBeat47=Beat54(Now.Seconds,LastVoice47);
            const int32 Segment=Item.Slot;
            const int32 Story=Channel==2 ? 3 : Item.Shot;
            // If the player is elsewhere, the next look picks up the
            // current bulletin without a background render every 12 s.
            const int32 HourNow=FMath::FloorToInt(Now.Hour);
            if((LastSegment!=Segment || Now.Day!=LastWeatherDay || HourNow!=LastWeatherHour) &&
                (LastSegment==INDEX_NONE || (NewsImage && NewsImage->WasRecentlyRendered(.3f))))
            {
                LastSegment=Segment;
                LastWeatherHour=HourNow;
                LastWeatherDay=Now.Day;
                Photograph(Story);
            }
            OnAirTime->SetText(FText::FromString(Now.ClockText()));
            const bool Shop=Channel==1 && LocalNews::Airing(Now.Seconds,ReportTime)!=INDEX_NONE;
            if(LocalShop->IsVisible()!=Shop) LocalShop->SetVisibility(Shop,true);
            District->SetText(FText::FromString(Channel==2 ? TEXT("ELKTON, MD") : Shop ? TEXT("LOCAL TECH") : Item.Place));
            const FString Words=Channel==2 ? LocalNews::Forecast(Now) : CaptionAt(Now);
            Headline->SetWorldSize(FMath::Min(3.83f,104.f/FMath::Max(1,Words.Len())));
            Headline->SetText(FText::FromString(Words));
        }

        void Tune(int32 Next)
        {
            Channel=Next;
            Broadcast->SetVisibility(Channel==1,true);
            Feature->SetVisibility(Channel==3,true);
            QuizLayer->SetVisibility(Channel==4,true);
            Standby->SetScalarParameterValue(TEXT("Emission"),Channel ? 0.f : .8f);
            Panel.Tune(Broadcast,Channel,StillTV,Now);
            if(Channel==2)
            {
                if(Panel.ShowingRadar()) return;
                // The normal weather still remains available without a canvas.
                Broadcast->SetVisibility(true,true);
                Panel.Tune(Broadcast,0,StillTV,Now);
            }
            if(AfterHours::FPanel::Has(Channel) || !Channel) return;
            if(Channel==4) {ShowQuiz(); return;}
            if(Channel==3)
            {
                FeatureStart=Now.Seconds;
                LastFrame=LastChapter=INDEX_NONE;
                AnimateFeature();
                return;
            }
            Station->SetText(FText::FromString(Channel==1 ? TEXT("CH  /  LOCAL") : TEXT("CH  /  SKY")));
            LastSegment=INDEX_NONE;
            Bulletin();
        }

        void Wallpaper(Interior::FBuilder& B)
        {
            using namespace Interior;
            // Confine the paper to the two solid walls behind the couch and
            // bed. Keep a paper-thin relief clear of the baseboards and trim.
            Paper=B.Finish(Ivory);
            Stripes=B.Finish({.468f,.321f,.187f});
            Checks=B.Finish({.145f,.285f,.245f});
            Centers=B.Finish({.321f,.449f,.388f});
            for(int Room=0;Room<2;++Room)
            {
                const double Left=Room ? 226. : -220., Right=Room ? 700. : 214.;
                Put(Paper,{-429.9,(Left+Right)*.5,143.5},{.17,Right-Left,267.});
                for(double Y=Left+9.;Y<Right-4.;Y+=17.)
                {
                    Put(Stripes,{-429.73,Y,143.5},{.12,2.75,267.});
                    Put(Stripes,{-429.73,Y+3.6,143.5},{.12,.57,267.});
                }
                for(int Row=0;Row<10;++Row)
                    for(double Y=Left+11.+(Row%2)*14.;Y<Right-9.;Y+=28.)
                    {
                        const double Z=24.+Row*26.4;
                        Put(Checks,{-429.73,Y,Z},{.12,9.,9.},{0,0,45});
                        Put(Centers,{-429.6,Y,Z},{.1,5.7,5.7},{0,0,45});
                    }
            }
        }

        void MoveRug(uint32 Bits)
        {
            const FVector Offset=RugPose.IsSet() ? FVector(RugPose->X+80.,RugPose->Y,0.) : Interior::RugPosition(Bits);
            const FRotator Spin(0.,RugPose.IsSet() ? RugPose->Z : ((Layout&RotateRug) ? 90. : 0.),0.);
            const FVector Center(-80.,0.,0.);
            for(auto* Layer:RugLayers) if(Layer)
                Layer->SetRelativeLocationAndRotation(Center+Offset-Spin.RotateVector(Center),Spin);
        }

        void SetLayout(uint8 NewLayout)
        {
            RestChair();
            const int Step=NewLayout&DeskMask;
            const FVector Shift(WorkshopMovement::HomeOffset(Step),0.,0.);
            ChairAside=(NewLayout&ChairOut)!=0;
            ChairFraction=ChairAside ? 1.f : 0.f;
            if(Chair) Chair->SetRelativeLocation(Shift+FVector(0.,ChairFraction*WorkshopMovement::ChairTravel,0.));
            if((Layout&WoodMask)!=(NewLayout&WoodMask))
                for(int I=0;I<3;++I) if(Boards[I])
                    Boards[I]->SetVectorParameterValue(TEXT("Color"),Interior::Floors[(NewLayout&WoodMask)>>2][I]);
            Layout=NewLayout;
        }

        void PlaceBooks(uint32 Bits)
        {
            if(!Books) return;
            const int Stack=Interior::BookSupport(Bits,MoveInMask);
            const double Yaw=(Stack==1 ? 90. : 0.)+((Layout&RotateBooks) ? 180. : 0.);
            Books->SetRelativeLocationAndRotation(Interior::BookStacks[Stack],FRotator(0.,Yaw,0.));
        }

        void Apply(uint32 Bits)
        {
            using namespace Interior;
            SetTVSupport((Bits&FHomeControls::WallTV)==0);
            for(int32 I=0;I<5;++I)
            {
                const bool LampOK=(I!=2 && I!=3) || (MoveInMask & 16)!=0;
                const bool On=LampOK && (I!=4 || BenchPresent) && (Bits&(1<<I))==0;
                Circuits[I].Set(On && !Outage48);
                if(I==1) SetBedroomWash53(On && !Outage48);
                if(I<2) Rocker[I]->SetRelativeLocationAndRotation(Switches[I],FRotator(0,0,On ? 8. : -8.));
            }
            for(auto* Shade:LivingShades)
                if(Shade) Shade->SetScalarParameterValue(TEXT("Emission"),(Outage48 || (Bits&1)) ? 0.f : .30f);
            const int Paint=(Bits>>PaintShift)&3, Pattern=(Bits>>PaperShift)&3, Rug=(Bits>>RugShift)&3;
            const auto Tint=[](FDye* M,FLinearColor C){ if(M) M->SetVectorParameterValue(TEXT("Color"),C); };
            Tint(Walls,Living[Paint]);
            Tint(Spare,Bedroom[Paint]);
            const int LocalPaint=(Bits>>26)&3u;
            Accent->SetVisibility(LocalPaint!=0);
            if(LocalPaint) Tint(Dye(Accent),Bedroom[LocalPaint-1]);
            const FLinearColor Background=Pattern==1 ? FLinearColor(.637f,.529f,.395f) :
                Pattern==2 ? FLinearColor(.321f,.449f,.388f) : Ivory;
            Tint(Dye(Paper),Background);
            Paper->SetVisibility(Pattern!=0);
            Stripes->SetVisibility(Pattern==1);
            Checks->SetVisibility(Pattern==2);
            Centers->SetVisibility(Pattern==2);
            Tint(Pile,Rugs[Rug]);
            Tint(Binding,Trim[Rug]);
            MoveRug(Bits);
            const auto& Hook=WallPrint::Hooks[WallPrint::Index(Bits)];
            Print->SetRelativeLocation({Hook.X,226.,Hook.Z});
            const int Top=(Bits>>DecorShift[2])&3, Finish=(Bits>>DecorShift[3])&3;
            Tint(Ceiling,Ceilings[Top]);
            Tint(BedroomCeiling,Top==0 ? Bedroom[0] : Ceilings[Top]);
            Tint(Cupboards,Fronts[Finish]);
            Tint(Cabinets,Finish==0 ? FLinearColor(.53f,.48f,.39f) : Fronts[Finish]);
            if(Cupboards) Cupboards->SetScalarParameterValue(TEXT("Grain"),Finish==2 ? .04f : .23f);
            if(Cabinets) Cabinets->SetScalarParameterValue(TEXT("Grain"),Finish==1 ? .23f : 0.f);

            PlaceBooks(Bits);
        }
    };

    void FHomeControls::Setup(AActor* Office,UStaticMesh* Cube,UStaticMesh* Cylinder,UMaterialInterface* Surface,AActor* Radio)
    {
        using namespace Interior;
        if(Scene || !Office || !Office->GetRootComponent() || !Cube || !Cylinder || !Surface) return;
        Scene=MakeShared<FHomeScene>();
        Scene->Bind(Office);
        Scene->Receiver=Radio;
        FBuilder Builder{Office,Cube,Cylinder,Surface,{}};
        auto* Dark=Builder.Finish(Ink);
        // Continuous end panels bridge the open pantry and the upper carcass.
        // Leave a 2 mm reveal beside each sliding front throughout its travel.
        if(Scene->Cupboards)
        {
            auto* Ends46=Builder.Finish(Oak);
            Ends46->SetMaterial(0,Scene->Cupboards);
            for(double X46 : {-115.10,21.10})
                Put(Ends46,{X46,196.35,185.58},{1.50,34.80,72.90});
        }
        auto* Cream=Builder.Finish(Ivory);
        auto* Red=Builder.Finish(Coral);
        Scene->Almanac(Builder,Dark,Cream,Red);
        Scene->Divider(Builder,Dark,Cream);
        Scene->BuildFeature(Builder);
        Scene->BuildQuiz(Builder);
        Scene->Feature->SetRelativeRotation(TVAngle);
        Scene->Wallpaper(Builder);
        Scene->MakeRoller(Builder);
        Scene->MakeBag(Builder);
        Scene->MakeFirstSale(Builder);
        for(auto* Batch:Builder.Parts) Batch->RegisterComponent();
        Scene->GroceryBag->SetVisibility(false,true);
        Scene->Print001->SetVisibility(false,true);
        Scene->Tune(0);
        Scene->EndRoller();
        // A fresh apartment has no loaded layout to trigger this pass.
        // Bind both pots before the first frame and before the tap can target one.
        ShowSeats(Seats);
        Scene->Apply(Choices);
        Update(WorldTime(0.));
    }

    bool FHomeControls::BagVisible() const { return Scene && Scene->GroceryBag->IsVisible(); }

    FVector FHomeControls::DeskSoil() const
    {
        return (Scene && Scene->LeftPlant ? Scene->LeftPlant->GetRelativeLocation() : FVector(39.,-121.,79.5))+FVector(0.,0.,10.95);
    }

    const TCHAR* FHomeControls::PlantName(bool Desk) const
    {
        if(Seating().OnDesk[Desk ? 1 : 0]) return TEXT("Work desk");
        if(Desk) return TEXT("Left sill");
        return DecorIndex(6)==1 ? TEXT("Right sill") : DecorIndex(6)==2 ? TEXT("Plant stand") : TEXT("Bookshelf");
    }

    bool FHomeControls::Harvested(double Now) const
    {
        return PickedAt>0. && Now-PickedAt<HouseholdDay;
    }

    void FHomeControls::SetMoveIn(uint8 Bits)
    {
        if(MoveInBits!=(Bits & 0x7F)) LastPlacement54.Reset();
        MoveInBits = Bits & 0x7F;
        if(!Scene) return;
        Scene->MoveInMask = MoveInBits;
        const bool HasSofa=(MoveInBits & 1)!=0;
        const bool HasMedia=(MoveInBits & 2)!=0;
        const bool HasRug=(MoveInBits & 4)!=0;
        const bool HasChair=(MoveInBits & 8)!=0;
        const bool HasLamps=(MoveInBits & 16)!=0;
        const bool HasArt=(MoveInBits & 32)!=0;
        const bool HasPlants=(MoveInBits & 64)!=0;
        for(auto* Part:Scene->SofaParts) Part->SetVisibility(HasSofa,true);
        for(auto* Part:Scene->CabinetParts) Part->SetVisibility(HasMedia,true);
        if(auto* Radio=Scene->Receiver.Get()) Radio->SetActorHiddenInGame(!HasMedia);
        Scene->SetTVSupport(OnStand());
        for(auto* R:Scene->RugLayers) if(R) R->SetVisibility(HasRug,true);
        if(Scene->Chair) Scene->Chair->SetVisibility(HasChair,true);
        for(auto* Part:Scene->LampParts) Part->SetVisibility(HasLamps,true);
        if(!HasLamps) { Scene->Circuits[2].Set(false); Scene->Circuits[3].Set(false); }
        else
        {
            const uint32 Active=DecorPreview();
            Scene->Circuits[2].Set((Active & (1u<<2))==0);
            Scene->Circuits[3].Set((Active & (1u<<3))==0);
        }
        for(auto* Part:Scene->ArtParts) Part->SetVisibility(HasArt,true);
        if(Scene->Print) Scene->Print->SetVisibility(HasArt,true);
        Scene->PlaceBooks(DecorPreview());
        if(Scene->Books) Scene->Books->SetVisibility(HasArt,true);
        if(Scene->Plant) Scene->Plant->SetVisibility(HasPlants,true);
        if(Scene->LeftPlant) Scene->LeftPlant->SetVisibility(HasPlants,true);
    }

    int32 FHomeControls::AimPlant(FVector Eye,FVector Direction) const
    {
        if(!MoveInReady(6)) return INDEX_NONE;
        int32 Hit=INDEX_NONE;
        double Best=185.;
        for(int I=0;I<2;++I)
        {
            const FVector Target=(I ? DeskSoil() : PlantSoil())+FVector(0.,0.,4.);
            if((Target.Y>230.)!=(Eye.Y>230.)) continue;
            const FVector To=Target-Eye;
            const double Range=To.Dot(Direction);
            const double Radius=Seating().OnDesk[I] ? 11. : 15.;
            if(Range>0. && Range<Best && (To-Direction*Range).SizeSquared()<Radius*Radius)
            {
                Hit=I;
                Best=Range;
            }
        }
        return Hit;
    }

    FVector FHomeControls::PlantSoil() const
    {
        return (Scene && Scene->Plant ? Scene->Plant->GetRelativeLocation() : Interior::Planters[0])+FVector(0.,0.,9.6);
    }

    bool FHomeControls::SpinChair(bool bReducedMotion)
    {
        if(!Scene || !Scene->Chair || !Scene->ChairSwivel || Decorating() || ChairSpinning() || ChairTucked()) return false;
        if(!Seats.CustomChair && Scene->ChairFraction!=(Scene->ChairAside ? 1.f : 0.f)) return false;
        Scene->SpinTime=0.f;
        Scene->ShortSpin=bReducedMotion;
        return true;
    }

    bool FHomeControls::ChairSpinning() const
    {
        return Scene && Scene->SpinTime>=0.f;
    }

    WorkshopMovement::EChair FHomeControls::UpdateChair(float Delta,bool ReducedMotion)
    {
        using namespace WorkshopMovement;
        if (!Scene || !Scene->Chair) return EChair::Home;
        Scene->TurnChair(Delta,ReducedMotion);
        if (Seating().CustomChair)
        {
            const auto& Seat=Seating();
            return Seat.Swivel().Hits(DeskOffset().X-80.,-131.,18.,22.) ? EChair::Home : EChair::Aside;
        }
        const float End=Scene->ChairAside ? 1.f : 0.f;
        float& T=Scene->ChairFraction;
        if (T!=End)
        {
            T=ReducedMotion ? End : FMath::FInterpConstantTo(T,End,Delta,1.f/.55f);
            Scene->Chair->SetRelativeLocation({DeskOffset().X,ChairTravel*T*T*(3.-2.*T),0.});
        }
        return T!=End ? EChair::Rolling : Scene->ChairAside ? EChair::Aside : EChair::Home;
    }

    bool FHomeControls::ChairInteract(FVector Eye,FVector Aim,bool Pressed,FString& Prompt,FString& Status)
    {
        if (!MoveInReady(3) || !Scene || !Scene->Chair || Aim.Z>-.36 || (Eye.Y>220.)!=(Seats.CustomChair && Seats.ChairY>220.)) return false;
        if (Seats.CustomChair)
        {
            if (!AimChair(Eye,Aim)) return false;
            Prompt.Reset();
            Status=TEXT("B   Move chair");
            return true;
        }
        const FVector Offset=Scene->Chair->GetRelativeLocation();
        const auto Hit=[&](FVector Point,double Radius)
        {
            const FVector To=Point+Offset-Eye;
            const double Along=To.Dot(Aim);
            return Along>0. && To.SizeSquared()<=185.*185. && (To-Aim*Along).SizeSquared()<Radius*Radius;
        };
        if (!Hit(Scene->ChairBackTarget(),24.) && !Hit({-78.,-130.,50.},29.)) return false;
        if(ChairSpinning())
        {
            Prompt.Reset();
            Status=TEXT("Chair spinning");
        }
        else if (Scene->ChairFraction!=(Scene->ChairAside ? 1.f : 0.f))
            Status=TEXT("Moving chair");
        else if (!WorkshopMovement::CanRollChair(Eye.X-Offset.X,Eye.Y))
            Status=TEXT("Step back into the aisle to move the chair");
        else if(Seats.CustomDesk && Seats.Desk().Hits(Offset.X-80.5,-66.,33.5,98.))
            Status=TEXT("The desk blocks the rail    /    B   Move chair");
        else if(bHasBench && WorkshopMovement::FTurned(BayPose().X,BayPose().Y,BayYaw()).Hits(Offset.X-80.5,-66.,33.5,98.))
            Status=TEXT("The workbench blocks the rail    /    B   Move chair");
        else
        {
            Prompt=Scene->ChairAside ? TEXT("Return chair") : TEXT("Move chair aside");
            if (Pressed)
            {
                if(const TCHAR* Conflict=LiveRoomIssue(Seats,CommittedLayout^ChairOut,BayPose(),bHasBench,&Eye))
                {
                    Prompt.Reset();
                    Status=Conflict;
                    return true;
                }
                Scene->ChairAside=!Scene->ChairAside;
                CommittedLayout^=ChairOut;
            }
        }
        return true;
    }

    void FHomeControls::TendPlant(FKitchen& Kitchen,FCompanySimulation& Sim,bool Desk,
        WorkshopMovement::EChair Chair,bool Pressed,bool Muted,UWorld* World,FString& Prompt,FString& Status)
    {
        const FVector Soil=Desk ? DeskSoil() : PlantSoil();
        const TCHAR* Name=PlantName(Desk);
        auto* Office=Scene && Scene->Plant ? Scene->Plant->GetOwner() : nullptr;
        Prompt.Reset();
        if(Desk && Sim.PlantState(Desk)!=EPlant::Dead && !Seats.OnDesk[1] && !Seats.CustomDesk && !Seats.CustomChair && Chair!=WorkshopMovement::EChair::Aside)
        {
            Status=TEXT("Left sill    /    Move the desk chair aside");
            return;
        }
        if(Sim.PlantState(Desk)==EPlant::Dead)
        {
            Status=FString::Printf(TEXT("%s    /    Plant died"),Name);
            if(Kitchen.CarryingCan()) Status+=TEXT("    /    Set down the watering can");
            else if(!Sim.Stock(GoodHouseplant)) Status+=TEXT("    /    Order a plant from Cecil Pantry");
            else
            {
                Prompt=FString::Printf(TEXT("Replace plant on %s"),Name);
                if(Pressed && Sim.ReplacePlant(Sim.Revision(),Desk))
                {
                    UpdateSupplies(Sim);
                    if(!Muted) PlayPlanter(World,Office,Soil,false);
                }
            }
            return;
        }
        const double PlantDays=Sim.PlantAgeDays(Desk);
        const bool DampSoil=PlantDays<.75 && Sim.ElapsedSeconds()-PlantDays*HouseholdDay>1.e-5;
        const TCHAR* PlantHealth=Sim.PlantState(Desk)==EPlant::Wilting ? TEXT("Wilting, needs water") :
            PlantDays>=2. ? TEXT("Healthy, water soon") : DampSoil ? TEXT("Healthy, soil damp") : TEXT("Healthy");
        Status=FString::Printf(TEXT("%s    /    %s"),Desk ? TEXT("Succulent") : TEXT("Basil"),PlantHealth);
        if(!Desk && !Kitchen.CarryingCan() && Sim.PlantState()==EPlant::Healthy)
        {
            Status+=Harvested(Sim.ElapsedSeconds()) ? TEXT("    /    Leaves growing back") : TEXT("    /    Bring a bowl of ramen");
            return;
        }
        if(!Kitchen.CarryingWater())
        {
            if(DampSoil && !Kitchen.CarryingCan()) return;
            Status+=Kitchen.CarryingCan() ? TEXT("    /    Fill the watering can at the tap") : TEXT("    /    Get the watering can next to the sink");
            return;
        }
        Prompt=FString::Printf(TEXT("Water plant on %s"),Name);
        if(Pressed && Sim.WaterPlant(Sim.Revision(),Desk))
        {
            Kitchen.PourWater(Soil,Desk);
            if(!Muted) PlayWaterPlant(World,&Contacts,Office,Soil);
            Prompt.Reset();
            Status=FString::Printf(TEXT("Watering    /    %s"),Name);
        }
    }

    FString FHomeControls::NewsGuide(double Seconds) const
    {
        if(!Scene) return {};
        const FString Sales=LocalNews::Guide(Seconds,Scene->ReportTime);
        const double Air=Newsroom54::NextInterview(Scene->Desk54,Seconds,LocalNews::StorySeconds);
        if(Air<0. || !Newsroom54::Installed(Newsroom54::Interview)) return Sales;
        if(Seconds>=Air) return TEXT("Sam on Cecil News   /   Now");
        if(!Sales.IsEmpty()) return Sales;
        const auto Next=WorldTime(Air);
        return FString(Next.Day>WorldTime(Seconds).Day ? TEXT("Sam tomorrow   /   ") :
            TEXT("Sam on Cecil News   /   "))+Next.ClockText();
    }
    int32 FHomeControls::NewsVoice(const FInWorldTime& Time) const
    {
        const int32 Story=Scene ? LocalNews::Airing(Time.Seconds,Scene->ReportTime) : INDEX_NONE;
        if(Story==INDEX_NONE) return Scene ? Scene->Segment54(Time).Voice : NewsItem(Time).Voice;
        // The screen carries the player's own company, score and buyer. No
        // saved name or other player data ever leaves the game for narration.
        if(Story==2 && !Scene->MilestoneLine1.IsEmpty())
        {
            const FString& Head=Scene->MilestoneLine1;
            if(Head.StartsWith(TEXT("Tabby"))) return 47;
            if(Head.Contains(TEXT("tuning bonus"))) return 48;
            if(Head.StartsWith(TEXT("Whisper-quiet"))) return 49;
            return 50;
        }
        if(Scene->ReportPairs) return 44+Story;
        if(!Story) return Scene->ReportJob ? 41 : 40;
        return 41+Story;
    }
    FString FHomeControls::NewsCaption(const FInWorldTime& Time) const
    {
        return Scene ? Scene->CaptionAt(Time) : LocalNews::Caption(Time,NewsItem(Time));
    }
#if !UE_BUILD_SHIPPING
    bool FHomeControls::BroadcastingSale() const
    {
        return TVChannel()==1 && Scene->LocalShop->IsVisible() &&
            Scene->Headline->Text.ToString()==Scene->CaptionAt(Scene->Now);
    }
#endif
    bool FHomeControls::FirstSaleVisible() const { return Scene && Scene->Print001->IsVisible(); }

    void FHomeControls::SetNewsMilestone(const FString& Line1,const FString& Line2)
    {
        if(!Scene) return;
        if(Scene->MilestoneLine1==Line1 && Scene->MilestoneLine2==Line2) return;
        Scene->MilestoneLine1=Line1;
        Scene->MilestoneLine2=Line2;
        if(!Line1.IsEmpty())
        {
            Scene->ReportLines[2][0]=Line1;
            Scene->ReportLines[2][1]=Line2;
        }
        else
        {
            // Force UpdateShop to restore the authentic original story line.
            Scene->ReportJob=INDEX_NONE;
        }
    }
    void FHomeControls::ResetNewsMilestone()
    {
        if(!Scene) return;
        Scene->MilestoneLine1.Reset();
        Scene->MilestoneLine2.Reset();
        Scene->ReportJob=INDEX_NONE;
        Scene->ReportPairs=0;
        Scene->ReportTime=-1.;
        Scene->NewsFacts47={};
        Scene->Desk54={};
        Scene->LastMinute=INDEX_NONE;
    }
    void FHomeControls::UpdateSupplies(const FCompanySimulation& Sim,bool InCompany)
    {
        if (!Scene) return;
        Scene->ShowFirstSale(Sim,InCompany);
        Scene->UpdateShop(Sim,InCompany);
        if (BagVisible()!=Sim.GroceriesAtDoor()) Scene->GroceryBag->SetVisibility(Sim.GroceriesAtDoor(),true);
        // Keep the root transform independent of leaf health so decor can move the pot.
        for(int Index=0;Index<2;++Index)
        {
        const bool Fixed=Index==1;
        const int Stage=Sim.PlantState(Fixed)==EPlant::Healthy ? 0 :
            Sim.PlantState(Fixed)==EPlant::Dead ? 7 : 1+FMath::Clamp(int((Sim.PlantAgeDays(Fixed)-3.)*2.),0,5);
        const bool Trimmed=!Fixed && Harvested(Sim.ElapsedSeconds());
        const int VisualStage=Stage+(Trimmed ? 8 : 0);
        if (VisualStage==Scene->DryStage[Index]) continue;
        Scene->DryStage[Index]=VisualStage;
        const float Droop=Stage ? .38f+.62f*Stage/7.f : 0.f;
        for(int Layer=0; Layer<2; ++Layer)
        {
            const FLinearColor Dry=Stage==7 ? FLinearColor(.184f,.078f,.021f) : FLinearColor(.52f,.31f,.038f);
            // The succulent uses every third leaf for its lighter tips.
            if (Fixed)
            {
                auto* Desk=Scene->DeskFoliageMesh[Layer];
                if(!Desk) continue;
                const FLinearColor Green=Layer ? FLinearColor(.126f,.226f,.079f) : FLinearColor(.041f,.109f,.058f);
                if(auto* Mat=Cast<UMaterialInstanceDynamic>(Desk->GetMaterial(0)))
                    Mat->SetVectorParameterValue(TEXT("Color"),Green+(Dry-Green)*Droop);
                Vectra::BotanicalLeaves::RebuildLayer(Desk,true,Layer,Droop,false);
                continue;
            }
            auto* Batch=Scene->FoliageMesh[Layer];
            if (!Batch) continue;
            const FLinearColor Fresh=Layer ? FLinearColor(.142f,.328f,.118f) : FLinearColor(.075f,.216f,.092f);
            if(auto* Mat=Cast<UMaterialInstanceDynamic>(Batch->GetMaterial(0)))
                Mat->SetVectorParameterValue(TEXT("Color"),Fresh+(Dry-Fresh)*Droop);
            Vectra::BotanicalLeaves::RebuildLayer(Batch,false,Layer,Droop,Trimmed);
        }
        }
    }

    FTransform FHomeControls::ConsoleDelta(const FSeats& P)
    {
        const FQuat Q=FRotator(0.,P.ConsoleYaw,0.).Quaternion();
        return FTransform(Q,FVector(P.ConsoleX,P.ConsoleY,0.)-Q.RotateVector({-43.,-200.,0.}));
    }

    FTransform FHomeControls::DeskTransform(const FSeats& P,uint8 Layout)
    {
        if(P.CustomDesk)
            return FTransform(FRotator(0.,P.DeskYaw,0.),FVector(P.DeskX,P.DeskY,0.));
        return FTransform(FVector(WorkshopMovement::HomeOffset(Layout&DeskMask),0.,0.));
    }

    FTransform FHomeControls::DeskPose() const
    {
        // During a drag the visible candidate can differ from the last
        // valid draft. Keep leads, screen and shipping fixtures on that pose.
        return Scene && Decorating() ? Scene->DeskFrame : DeskTransform(Seats,CommittedLayout);
    }

    bool FHomeControls::AimDesk(FVector Eye,FVector Aim) const
    {
        const auto Pose=DeskPose();
        if(Eye.X>7. || Aim.Z>=0. || (Pose.GetLocation().Y>220. ? Eye.Y<=226. : Eye.Y>=214.)) return false;
        const FVector Start=Pose.InverseTransformPosition(Eye);
        const FVector Ray=Pose.InverseTransformVectorNoScale(Aim)*233.;
        return FMath::LineBoxIntersection(FBox(FVector(-40.,-90.,72.),FVector(40.,90.,75.)),Start,Start+Ray,Ray) ||
            FMath::LineBoxIntersection(FBox(FVector(-33.,-82.,66.),FVector(33.,82.,72.)),Start,Start+Ray,Ray);
    }
    FVector FHomeControls::TVLocation() const
    {
        return OnStand() ? ConsoleDelta(Seating()).TransformPosition(Interior::ConsoleScreen) : Interior::Television;
    }

    bool FHomeControls::AimConsole(FVector Eye,FVector Direction) const
    {
        if(!MoveInReady(1)) return false;
        if(Eye.Y>=214. || Direction.Z>=0.) return false;
        const FTransform Pose=ConsoleDelta(Seats);
        const FVector Start=Pose.InverseTransformPosition(Eye);
        const FVector End=Start+Pose.InverseTransformVectorNoScale(Direction)*233.;
        static constexpr auto Bounds=WorkshopMovement::TVConsole;
        return FMath::LineBoxIntersection(FBox(FVector(Bounds.MinX,Bounds.MinY,6.),
            FVector(Bounds.MaxX,Bounds.MaxY,78.)),Start,End,End-Start);
    }
    void FHomeControls::PreviewTV()
    {
        if(!Scene || !Decorating() || Painting() || Installing()) return;
        Remember();
        Preview^=WallTV;
        Scene->SetTVSupport(OnStand());
    }
    bool FHomeControls::AimTV(FVector Eye,FVector Direction) const
    {
        if(!MoveInReady(1)) return false;
        const FQuat Angle=OnStand() ? ConsoleDelta(Seating()).TransformRotation(Interior::ConsoleAngle.Quaternion()) :
            Interior::TVAngle.Quaternion();
        const FVector From=Angle.UnrotateVector(Eye-TVLocation());
        const FVector Sight=Angle.UnrotateVector(Direction);
        if(Eye.Y>=214. || From.Y<=0. || Sight.Y>=-.1) return false;
        const double Depth=-From.Y/Sight.Y;
        const FVector Pixel=From+Depth*Sight;
        return Depth<225. && FMath::Abs(Pixel.X)<49. && FMath::Abs(Pixel.Z)<28.25;
    }
    const TCHAR* FHomeControls::TVTitle() const
    {
        if(AfterHours::FPanel::Has(TVChannel())) return AfterHours::FPanel::Title(TVChannel());
        switch(TVChannel())
        {
            case 1: return TEXT("Cherry Hill News");
            case 2: return TEXT("Cecil County Weather");
            case 3: return Scene->FeatureTitle();
            case 4: return TEXT("18   /   Quick Five");
            default: return TEXT("TV off");
        }
    }
#if !UE_BUILD_SHIPPING
    // Apply only the host's committed controls. Restore() would reset the
    // television, chair and quiz on every change to a single switch.
    void FHomeControls::FollowRoom(uint32 Bits,int32 Channel)
    {
        if(!Scene || !Valid(Bits) || Channel<0 || Channel>8) return;
        if(Choices!=Bits) {Choices=Bits; Scene->Apply(Choices);}
        if(Scene->Channel!=Channel) Scene->Tune(Channel);
    }
    void FHomeControls::ToggleWorkLamp() {FollowRoom(Choices^(1u<<4),TVChannel());}
    FVector FHomeControls::WorkLamp() const {return BayPoint(Interior::Lamps[2]);}
#endif
    void FHomeControls::NextChannel(bool Extra)
    {
        if(Scene && MoveInReady(1)) Scene->Tune(AfterHours::FPanel::Next(Scene->Channel,Extra));
    }
    int32 FHomeControls::RadarHour() const
    {
        return Scene ? Scene->Panel.RadarHour() : INDEX_NONE;
    }
    void FHomeControls::StepProgram(int32 Step)
    {
        if(!Step) return;
        if(TVChannel()==3) Scene->SelectEpisode(Step);
        else if(RadarHour()!=INDEX_NONE)
        {
            auto& P=Scene->Panel;
            P.StepRadar(Step);
            P.Update(Scene->StillTV,Scene->Now);
        }
    }
    bool FHomeControls::QuizAnswer(int32 Slot)
    {
        if(TVChannel()!=4 || !Scene->Quiz.Answer(Slot)) return false;
        Scene->ShowQuiz();
        return true;
    }
    bool FHomeControls::QuizAdvance()
    {
        if(TVChannel()!=4 || !Scene->Quiz.Advance()) return false;
        Scene->ShowQuiz();
        return true;
    }
    bool FHomeControls::QuizRevealed() const {return TVChannel()==4 && Scene->Quiz.Revealed();}
    bool FHomeControls::QuizFinished() const {return TVChannel()==4 && Scene->Quiz.Finished();}
    int32 FHomeControls::QuizRound() const {return Scene ? Scene->Quiz.Round() : 0;}
    int32 FHomeControls::QuizScore() const {return Scene ? Scene->Quiz.Score() : 0;}
    int32 FHomeControls::TVChannel() const { return Scene ? Scene->Channel : 0; }

    int32 FHomeControls::FeatureVoice(double& ShotAge) const
    {
        ShotAge=0.;
        if(TVChannel()!=3 || Scene->LastChapter<0) return 0;
        // Match the on-screen chapter, including manual skips and reduced motion.
        const int32 Chapter=Scene->LastChapter;
        ShotAge=FMath::Fmod(FMath::Max(0.,Scene->Now.Seconds-Scene->FeatureStart),Scene->FramesPerShot/24.);
        if(Chapter>=9 && Chapter<12 && Scene->Print001 && Scene->Print001->IsVisible() &&
           !Scene->LastModel.IsEmpty()) return 72+(Chapter-9);
        return 54+Chapter;
    }

    bool FHomeControls::Restore(uint32 Bits)
    {
        if(!Valid(Bits)) return false;
        // Restore also runs on a company switch, including identical layouts.
        LastPlacement54.Reset();
        bDirectDrop54=false;
        // An external company reset can interrupt an unboxing preview.
        if(Installing())
        {
            bHasBench=bBenchBeforeInstall;
            Install=EInstall::None;
            bFloatingBay=false;
            Edits.Reset();
            BayIssue.Reset();
        }
        if(Scene) Scene->RestChair();
        if(Scene && !Decorating())
        {
            if(Scene->Channel) Scene->Tune(0);
            Scene->NextShow=0;
            Scene->ReportJob=INDEX_NONE;
            Scene->ReportPairs=0;
            Scene->ReportTime=-1.;
            Scene->NewsFacts47={};
            Scene->Desk54={};
            Scene->Quiz=CherryQuiz::FGame{};
            Scene->QuizBest=0;
        }
        if(Bits!=DecorPreview() && Scene) Scene->Apply(Bits);
        ActiveRow=INDEX_NONE;
        Choices=Bits;
        return true;
    }

    bool FHomeControls::AtAccentWall(FVector Eye,FVector Direction)
    {
        if(Eye.Y<558. || Eye.Y>696. || Eye.X>7. || Direction.Y<.35) return false;
        const auto Hit=Eye+Direction*((FHomeScene::WallY-Eye.Y)/Direction.Y);
        return Hit.X>=FHomeScene::LeftEdge && Hit.X<FHomeScene::RightEdge &&
            Hit.Z>=FHomeScene::BaseZ && Hit.Z<=FHomeScene::TopZ;
    }

    FVector FHomeControls::PaintEdge(bool UpperRight)
    {
        // Facing +Y, so screen right is -X.
        return UpperRight ? FVector(FHomeScene::LeftEdge,FHomeScene::WallY,FHomeScene::TopZ) :
            FVector(FHomeScene::RightEdge,FHomeScene::WallY,FHomeScene::BaseZ);
    }

    int FHomeControls::FirstUnpainted() const
    {
        for(int I=0;I<Lanes;++I) if(Coverage[I]<1.f) return I;
        return INDEX_NONE;
    }

    int FHomeControls::PaintPercent() const
    {
        float Total=0.f;
        for(float P:Coverage) Total+=P;
        return FirstUnpainted()==INDEX_NONE ? 100 : FMath::Min(99,FMath::FloorToInt(Total*100.f/Lanes));
    }

    void FHomeControls::PickPaint(int Color)
    {
        if(!Painting() || Color<0 || Color>=3) return;
        PaintChoice=Color;
        for(float& P:Coverage) P=0.f;
        Scene->EndRoller();
        Preview=Choices;
        Interior::Dye(Scene->Wet)->SetVectorParameterValue(TEXT("Color"),Interior::Bedroom[Color]);
        Interior::Dye(Scene->Sleeve)->SetVectorParameterValue(TEXT("Color"),Interior::Bedroom[Color]*.78f);
        for(int I=0;I<Lanes;++I)
            Scene->Wet->UpdateInstanceTransform(I,FTransform(FQuat::Identity,FVector(0,0,-150),FVector(.0001)),false,I==Lanes-1,true);
        Roll(0,0.f);
    }

    void FHomeControls::Roll(int Strip,float Seconds)
    {
        if(!Painting() || Strip<0 || Strip>=Lanes) return;
        const double X=FHomeScene::RightEdge-FHomeScene::StripWidth*(Strip+.5);
        float& Level=Coverage[Strip];
        Level=FMath::Min(1.f,Level+FMath::Clamp(Seconds,0.f,.1f)/.94f);
        const double Height=(FHomeScene::TopZ-FHomeScene::BaseZ)*Level;
        const double RollerZ=FMath::Lerp(FHomeScene::TopZ-3.5,FHomeScene::BaseZ+3.5,double(Level));
        Scene->Roller->SetRelativeLocation(FVector(X,FHomeScene::WallY-3.5,RollerZ));
        // Tilt the handle toward the painter near the skirting board.
        Scene->Roller->SetRelativeRotation(FRotator(0.,0.,-78.*FMath::Clamp((Level-.76f)/.2f,0.f,1.f)));
        Scene->Roller->SetVisibility(true,true);
        if(Height>0.)
        {
            const FVector Size(FHomeScene::StripWidth,.13,Height);
            Scene->Wet->UpdateInstanceTransform(Strip,FTransform(FQuat::Identity,
                FVector(X,FHomeScene::WallY,FHomeScene::TopZ-Height*.5),Size/100.),false,true,true);
            Scene->Wet->SetVisibility(true);
        }
        if(FirstUnpainted()==INDEX_NONE)
        {
            Preview=(Choices&~(3u<<26))|(uint32(PaintChoice+1)<<26);
            Scene->Roller->SetVisibility(false,true);
        }
    }

    bool FHomeControls::ValidLayout(uint8 Layout,uint32 Bits)
    {
        // The turned rug is wider. Reserve the skirting along the window.
        return (Layout&DeskMask)<3 && (Layout&WoodMask)!=WoodMask &&
            (!(Layout&RotateRug) || Interior::RugPosition(Bits).X<=15.);
    }

    void FHomeControls::ShowSeats(const FSeats& P)
    {
        if(!Scene) return;
        const auto Frame=DeskTransform(P,LayoutPreview());
        for(int I=0;I<2;++I)
        {
            auto* Root=I ? Scene->LeftPlant : Scene->Plant;
            if(!Root) continue;
            const FVector Rest=I ? FVector(39.,-121.,79.5) : Interior::Planters[DecorIndex(6)];
            const double Spin=!I && (LayoutPreview()&RotatePot) ? 90. : 0.;
            Root->SetRelativeLocationAndRotation(P.OnDesk[I] ?
                Frame.TransformPosition({P.PotX[I],P.PotY[I],WorkshopMovement::PotDeskHeight}) : Rest,
                FRotator(0.,Spin+(P.OnDesk[I] ? Frame.Rotator().Yaw : 0.),0.));
        }
        if(!Scene->DeskFrame.Equals(Frame,1.e-7))
        {
            Scene->DeskFrame=Frame;
            // Transform the original parent-relative pose once, preserving
            // the individual angles of the fan, worktop and monitor parts.
            for(const auto& Part:Scene->DeskPieces)
                Part.Key->SetRelativeTransform(Part.Value*Frame);
        }
        for(int I=0;I<3;++I)
            if(auto* Lead=Scene->Leads[I]) Lead->SetHiddenInGame(P.CustomDesk || I!=(LayoutPreview()&DeskMask));
        const auto Pose=ConsoleDelta(P);
        if(!Pose.Equals(Scene->MediaPose,1.e-7))
        {
            Scene->MediaPose=Pose;
            for(auto* Part:Scene->CabinetParts) Part->SetRelativeTransform(Pose);
            Scene->Pedestal->SetRelativeTransform(Pose);
            Scene->FootTrim->SetRelativeTransform(Pose);
            if(auto* Radio=Scene->Receiver.Get())
                Radio->SetActorTransform(Pose*Scene->Broadcast->GetOwner()->GetActorTransform());
            Scene->SetTVSupport(OnStand());
        }
        const FQuat Q=FRotator(0.,P.Yaw,0.).Quaternion();
        const FVector Origin=FVector(P.X,P.Y,0.)-Q.RotateVector(FVector(-391.,0.,0.));
        for(auto* Part:Scene->SofaParts) Part->SetRelativeLocationAndRotation(Origin,Q);
        if(Scene->Chair)
        {
            const FQuat Turn=FRotator(0.,P.ChairYaw,0.).Quaternion();
            const FVector Offset=P.CustomChair ? FVector(P.ChairX,P.ChairY,0.)-Turn.RotateVector({-80.5,-131.,0.}) :
                DeskOffset()+FVector(0.,Scene->ChairFraction*WorkshopMovement::ChairTravel,0.);
            Scene->Chair->SetRelativeLocationAndRotation(Offset,Turn);
        }
    }

    FVector FHomeControls::SeatLocation(double Y,double Z) const
    {
        return FVector(Seats.X,Seats.Y,Z)+FRotator(0.,Seats.Yaw,0.).RotateVector({7.,Y,0.});
    }

    bool FHomeControls::AimSofa(FVector Eye,FVector Aim,double& SeatY) const
    {
        if(!MoveInReady(0)) return false;
        const FRotator Turn(0.,Seats.Yaw,0.);
        const FVector From=Turn.UnrotateVector(Eye-FVector(Seats.X,Seats.Y,0.));
        const FVector D=Turn.UnrotateVector(Aim);
        if(From.X<60. || From.X>169. || FMath::Abs(From.Y)>91. || D.X>=-.1) return false;
        const double T=D.Z<-.24 ? (44.-From.Z)/D.Z : -1.;
        FVector Hit=From+D*T;
        if(T<=0. || T>206. || Hit.X< -16. || Hit.X>39. || FMath::Abs(Hit.Y)>62.)
        {
            const double Back=(-14.-From.X)/D.X;
            Hit=From+D*Back;
            if(Back<=0. || Back>206. || FMath::Abs(Hit.Y)>60. || FMath::Abs(Hit.Z-61.)>25.) return false;
        }
        SeatY=Hit.Y<0. ? -29.8 : 29.8;
        return true;
    }

    bool FHomeControls::AimChair(FVector Eye,FVector Aim) const
    {
        if(!MoveInReady(3)) return false;
        if(!Scene || !Scene->Chair || Aim.Z>-.27) return false;
        if((Eye.Y>220.)!=(Seating().CustomChair && Seating().ChairY>220.)) return false;
        const auto T=Scene->Chair->GetRelativeTransform();
        for(const FVector P : {Scene->ChairBackTarget(),FVector(-78.,-130.,50.)})
        {
            const FVector To=T.TransformPosition(P)-Eye;
            const double Along=To.Dot(Aim);
            if(Along>0. && Along<198. && (To-Aim*Along).SizeSquared()<28.*28.) return true;
        }
        return false;
    }

    void FHomeControls::PlaceSeat(const FSeats& Positions)
    {
        if(!Decorating() || Painting() || Install==EInstall::Bench) return;
        if(InstallingTool())
        {
            FSeats Single=DraftSeats;
            Single.ToolX[BoxTool]=Positions.ToolX[BoxTool];
            Single.ToolY[BoxTool]=Positions.ToolY[BoxTool];
            if(Single!=Positions) {BayIssue=TEXT("Place the item in hand first"); return;}
        }
        if(InstallingPrinter())
        {
            FSeats OnlyPrinter=DraftSeats;
            OnlyPrinter.PrinterX=Positions.PrinterX;
            OnlyPrinter.PrinterY=Positions.PrinterY;
            if(OnlyPrinter!=Positions) {BayIssue=TEXT("Place the printer first"); return;}
        }
        if(const TCHAR* Reason=LiveRoomIssue(Positions,DraftLayout,PlacedBay(),bHasBench,&BayOccupant)) {BayIssue=Reason; return;}
        BayIssue.Reset();
        if(Positions==DraftSeats) return;
        Remember();
        DraftSeats=Positions;
        ShowDraft();
    }

    FVector FHomeControls::PlacedBay() const
    {
        // A cursor ghost is never a placement, even if it overlaps a station.
        if(CustomBay()) return Decorating() ? DraftBay : SavedBay;
        return BayInset() ? FVector(-30.,445.,0.) : FVector(0.,460.,0.);
    }

    void FHomeControls::MoveBay(FVector Pose)
    {
        if(!Decorating() || Painting() || !bHasBench || InstallingPrinter() || InstallingTool()) return;
        if(const TCHAR* Why=LiveRoomIssue(DraftSeats,DraftLayout,Pose,true,&BayOccupant)) {BayIssue=Why; return;}
        bFloatingBay=false;
        BayIssue.Reset();
        if(PlacedBay().Equals(Pose,.00001)) return;
        Remember();
        bDraftFree=true;
        bPreviewInset=false;
        DraftBay=Pose;
    }

    bool FHomeControls::SwapStations()
    {
        if(!Decorating() || Painting() || Installing()) return false;
        if(!bHasBench) {BayIssue=TEXT("Unpack the bench first to swap rooms"); return false;}
        const FVector Prior=PlacedBay();
        const double Rail=WorkshopMovement::HomeOffset(DraftLayout&DeskMask);
        FSeats Candidate=DraftSeats;
        const FVector ToBay=Candidate.CustomDesk ? FVector(Candidate.DeskX,Candidate.DeskY,Candidate.DeskYaw) :
            FVector(Rail,0.,0.);
        Candidate.CustomDesk=Prior!=FVector(Rail,0.,0.);
        Candidate.DeskX=Candidate.CustomDesk ? Prior.X : 0.;
        Candidate.DeskY=Prior.Y;
        Candidate.DeskYaw=Prior.Z;
        if(const TCHAR* Why=LiveRoomIssue(Candidate,DraftLayout,ToBay,true,&BayOccupant))
        {
            BayIssue=Why;
            return false;
        }
        Remember();
        DraftSeats=Candidate;
        bFloatingBay=false;
        bPreviewInset=ToBay==FVector(-30.,445.,0.);
        bDraftFree=!bPreviewInset && ToBay!=FVector(0.,460.,0.);
        DraftBay=bDraftFree ? ToBay : FVector(0.,460.,0.);
        BayIssue.Reset();
        ShowDraft();
        return true;
    }

    // The cat stays put while Build is open. Keep transient occupancy out
    // of the file validator so an animal cannot invalidate a saved layout.
    const TCHAR* FHomeControls::LiveRoomIssue(const FSeats& P,uint8 Layout,FVector Pose,bool HasBench,const FVector* Person) const
    {
        if (const TCHAR* Issue=RoomIssue(P,Layout,Pose,HasBench,Person)) return Issue;
        using namespace WorkshopMovement;
        if(MoveInBits!=MovingCartons::All)
        {
            const double Rail=HomeOffset(Layout&DeskMask);
            if(CartonsHit(P.Desk(Rail),MoveInBits) ||
               ((MoveInBits&1) && CartonsHit(P.Couch(),MoveInBits)) ||
               ((MoveInBits&2) && CartonsHit(P.Console(),MoveInBits)) ||
               ((MoveInBits&8) && CartonsHit(ChairPose(P,Rail,(Layout&ChairOut)!=0),MoveInBits)) ||
               (HasBench && CartonsHit(FTurned(Pose.X,Pose.Y,Pose.Z),MoveInBits)))
                return TEXT("A moving box is in the way");
        }
        // The 44 cm fridge front swings 101 degrees from (-114,159).
        // Keep the same sweep as the worktops for newly positioned furniture.
        // Old layouts may load and unrelated edits remain possible.
        const auto Proposed=ChairPose(P,HomeOffset(Layout&DeskMask),(Layout&ChairOut)!=0);
        const auto Existing=ChairPose(Seats,HomeOffset(CommittedLayout&DeskMask),(CommittedLayout&ChairOut)!=0);
        const auto MovedPiece=[](const FTurned& A,const FTurned& B){
            return A.X!=B.X || A.Y!=B.Y || A.C!=B.C || A.S!=B.S;
        };
        const auto BlocksFridge=[&MovedPiece](const FTurned& A,const FTurned& B){
            return MovedPiece(A,B) && A.Hits(-94.,137.,30.,23.);
        };
        if(BlocksFridge(Proposed,Existing) || BlocksFridge(P.Couch(),Seats.Couch()) ||
           BlocksFridge(P.Console(),Seats.Console())) return TEXT("Leave room for the fridge door to open");
        if (!bIndoorCat) return nullptr;
        const auto Desk=P.Desk(HomeOffset(Layout&DeskMask));
        const auto Current=Seats.Desk(HomeOffset(CommittedLayout&DeskMask));
        const bool DeskMoved=Desk.X!=Current.X || Desk.Y!=Current.Y || Desk.C!=Current.C || Desk.S!=Current.S;
        const bool BenchMoved=!bHasBench || (Installing() && Install==EInstall::Bench) ||
            !Pose.Equals(bFreeBay ? SavedBay : bBayInset ? FVector(-30.,445.,0.) : FVector(0.,460.,0.),.001);
        if(MovedPiece(Proposed,Existing) && Proposed.Hits(CatFoot.X,CatFoot.Y,36.,36.)) return TEXT("Leave room for the cat");
        if ((DeskMoved && Desk.Hits(CatFoot.X,CatFoot.Y,36.,36.)) ||
            (HasBench && BenchMoved && FTurned(Pose.X,Pose.Y,Pose.Z).Hits(CatFoot.X,CatFoot.Y,36.,36.)))
            return TEXT("Leave room for the cat");
        return nullptr;
    }

    const TCHAR* FHomeControls::RoomIssue(const FSeats& P,uint8 Layout,FVector Pose,bool HasBench,const FVector* Person)
    {
        using namespace WorkshopMovement;
        if((Layout&DeskMask)==DeskMask) return TEXT("Invalid desk rail");
        if(!HasBench) Pose=FVector(0.,460.,0.);
        if(!FMath::IsFinite(Pose.X) || !FMath::IsFinite(Pose.Y) || !FMath::IsFinite(Pose.Z) ||
           FMath::Abs(Pose.Z)>180.) return TEXT("Invalid workbench position");
        const FTurned Bench(Pose.X,Pose.Y,Pose.Z);
        if(const TCHAR* Why=LivingIssue(P,Layout,Person,Pose.Y<=220. ? &Bench : nullptr)) return Why;
        const auto Desk=P.Desk(HomeOffset(Layout&DeskMask));
        const FTurned* BackDesk=Desk.Y>220. ? &Desk : nullptr;
        const FTurned* BackBench=HasBench && Pose.Y>220. ? &Bench : nullptr;
        if(const TCHAR* Why=BedroomIssue(BackDesk,BackBench,Person,P.PrinterY,&P)) return Why;
        // A boxed bench has no collision. Reserve its installation and
        // working aisle without rejecting a player standing on that spot.
        if((BackDesk || (P.CustomChair && P.ChairY>220.)) && !HasBench && BedroomIssue(BackDesk,&Bench,nullptr,P.PrinterY,&P))
            return TEXT("Unpack the bench first to swap rooms");
        return nullptr;
    }

    const TCHAR* FHomeControls::SeatIssue(const FSeats& P,uint8 Layout,const FVector* Person)
    {
        if(P.CustomDesk && P.DeskY>220.) return TEXT("Keep the desk inside the living room");
        return LivingIssue(P,Layout,Person,nullptr);
    }

    namespace Interior
    {
        // Use one station-local approach test on both sides of the divider.
        // The screen, carton and relocated printer may each need a different stance.
        // The seat fits below the 66 cm apron. Keep the backrest and arm
        // tops in front of it and casters clear of the legs at local Y +/-77.
        static bool Tucks(const WorkshopMovement::FTurned& Desk,const WorkshopMovement::FTurned& Seat)
        {
            const double DX=Seat.X-Desk.X,DY=Seat.Y-Desk.Y;
            const double U=DX*Desk.C+DY*Desk.S,V=DY*Desk.C-DX*Desk.S;
            const double Face=Seat.C*Desk.C+Seat.S*Desk.S;
            const double Side=Seat.S*Desk.C-Seat.C*Desk.S;
            const double Facing=Face*.819152044-Side*.573576436;
            return U<=-58. && Facing>=.99 && FMath::Abs(V)+33.5*FMath::Abs(Side)+33.*FMath::Abs(Face)<=73.;
        }
        static void CheckBenchApproach(const WorkshopMovement::FTurned& Station,double X,double Y,
                                       bool& Mat,bool& Screen,const WorkshopMovement::FSeats* Gear)
        {
            if(Mat && Screen) return;
            const double DX=X-Station.X,DY=Y-Station.Y;
            const double U=DX*Station.C+DY*Station.S,V=DY*Station.C-DX*Station.S;
            if(U> -68. || U< -156.) return;
            Mat|=FMath::Abs(V-(Gear ? Gear->ToolY[2] : 0.))<42.;
            Screen|=FMath::Abs(V+69.-(Gear ? Gear->ToolY[1] : 0.))<42.;
        }

        static void CheckDeskApproach(const WorkshopMovement::FTurned& Station,double X,double Y,
                                      double PrinterY,bool& PC,bool& Carton,bool& Printer)
        {
            if(PC && Carton && Printer) return;
            const double DX=X-Station.X,DY=Y-Station.Y;
            const double U=DX*Station.C+DY*Station.S,V=DY*Station.C-DX*Station.S;
            if(U> -68. || U< -160.) return;
            PC|=FMath::Abs(V+14.)<38.;
            Carton|=FMath::Abs(V-53.)<40.;
            Printer|=FMath::Abs(V-PrinterY)<40.;
        }

        static bool CordFits(const WorkshopMovement::FTurned& T,bool Workbench,const WorkshopMovement::FSeats* Gear)
        {
            const double X=38.+(Gear ? Gear->ToolX[1] : 0.), Y=-69.+(Gear ? Gear->ToolY[1] : 0.);
            return Workbench ? Bay::BenchReach(T.Y,T.X+X*T.C-Y*T.S,T.Y+X*T.S+Y*T.C) :
                Bay::DeskReach(T.Y,T.X+37.*T.C-79.*T.S,T.Y+37.*T.S+79.*T.C);
        }
    }

    const TCHAR* FHomeControls::LivingIssue(const FSeats& P,uint8 Layout,const FVector* Person,
                                          const WorkshopMovement::FTurned* Bench)
    {
        using namespace WorkshopMovement;
        for(double V:{P.X,P.Y,P.Yaw,P.ChairX,P.ChairY,P.ChairYaw,P.ConsoleX,P.ConsoleY,P.ConsoleYaw,
                      P.DeskX,P.DeskY,P.DeskYaw,P.PrinterX,P.PrinterY})
            if(!FMath::IsFinite(V)) return TEXT("Invalid furniture position");
        if(!ValidPots(P)) return TEXT("Leave room for plants, gear and the label path");
        if(WorktopIssue(P)) return TEXT("Leave space for each workbench item");
        if(const TCHAR* Why=PrinterSpotIssue(P.PrinterX,P.PrinterY)) return Why;
        if(FMath::Abs(P.ConsoleYaw)>180. || FMath::Abs(P.Yaw)>180. || FMath::Abs(P.ChairYaw)>180. ||
            FMath::Abs(P.DeskYaw)>180. || (!P.CustomDesk && (P.DeskX!=0. || P.DeskY!=0. || P.DeskYaw!=0.)) ||
            (!P.CustomChair && (P.ChairX!=-80.5 || P.ChairY!=-131. || P.ChairYaw!=0.)))
            return TEXT("Invalid furniture angle");
        const double Rail=HomeOffset(Layout&DeskMask);
        const auto Desk=P.Desk(Rail);
        const auto Couch=P.Couch();
        const auto Seat=ChairPose(P,Rail,(Layout&ChairOut)!=0);
        // Live previews and chair rolls supply the occupant. Existing V14
        // records were allowed under the wall-mounted TV. Keep the original
        // geometry for the no-occupant save check so those files still load.
        const bool Moved=P.ConsoleX!=-43. || P.ConsoleY!=-200. || P.ConsoleYaw!=0.;
        const bool CheckConsole=Person!=nullptr || Moved || P.CustomDesk || Bench;
        const bool FrontDesk=Desk.Y<=220.;
        const auto Cabinet=P.Console();
        const auto StationIssue=[&](const FTurned& Item,bool Work)->const TCHAR*
        {
            const double Width=Item.HX*FMath::Abs(Item.C)+Item.HY*FMath::Abs(Item.S);
            const double Depth=Item.HY*FMath::Abs(Item.C)+Item.HX*FMath::Abs(Item.S);
            if(Item.X-Width< -425. || Item.X+Width>49. || Item.Y-Depth< -215. || Item.Y+Depth>205.)
                return TEXT("Keep the worktop inside one room");
            if(Item.Hits(38.,-121.,16.,17.) || Item.Hits(38.,-177.,5.,22.) || Item.Hits(38.,177.,5.,22.))
                return TEXT("Leave the windowsill and planter clear");
            if(Item.Hits(-400.,102.,24.,22.)) return TEXT("Leave the reading table clear");
            if(Item.Hits(-233.,-188.,75.,25.) || Item.Hits(-350.,-185.,77.,15.))
                return TEXT("Keep the delivery area clear");
            if(Item.Hits(-46.,186.,70.,28.) || Item.Hits(-94.,137.,30.,23.))
                return TEXT("Leave room for the kitchen and fridge door");
            if(Item.Hits(-228.,201.,57.,20.)) return TEXT("Keep the bedroom doorway clear");
            if(Item.Hits(-295.,-32.)) return TEXT("Keep your starting spot clear");
            if(Person && Item.Hits(Person->X,Person->Y)) return TEXT("Step away from the worktop first");
            return Interior::CordFits(Item,Work,&P) ? nullptr : TEXT("The power cord cannot reach the outlet");
        };
        if(FrontDesk && (P.CustomDesk || Person))
            if(const TCHAR* Why=StationIssue(Desk,false)) return Why;
        if(Bench)
        {
            if(const TCHAR* Why=StationIssue(*Bench,true)) return Why;
            if(FrontDesk && Desk.Overlaps(*Bench)) return TEXT("Separate the desk and workbench");
            if(Cabinet.Overlaps(*Bench)) return TEXT("The cabinet overlaps the workbench");
        }
        if(CheckConsole && FrontDesk && Desk.Overlaps(Cabinet)) return TEXT("The cabinet overlaps the desk");
        if(Moved)
        {
            const double Width=Cabinet.HX*FMath::Abs(Cabinet.C)+Cabinet.HY*FMath::Abs(Cabinet.S);
            const double Depth=Cabinet.HY*FMath::Abs(Cabinet.C)+Cabinet.HX*FMath::Abs(Cabinet.S);
            if(Cabinet.X-Width< -425. || Cabinet.X+Width>40. || Cabinet.Y-Depth< -215. || Cabinet.Y+Depth>205.)
                return TEXT("Keep the cabinet inside the living room");
            if(Cabinet.Hits(38.,-177.,5.,22.) || Cabinet.Hits(38.,177.,5.,22.))
                return TEXT("Leave the window trim clear");
            if(Cabinet.Hits(-400.,102.,24.,22.)) return TEXT("Leave the reading table clear");
            if(Cabinet.Hits(-233.,-188.,75.,25.) || Cabinet.Hits(-350.,-185.,77.,15.))
                return TEXT("Keep the delivery area clear");
            if(Cabinet.Hits(-46.,186.,70.,28.)) return TEXT("Leave room at the kitchen counter");
            if(Cabinet.Hits(-295.,-32.)) return TEXT("Keep your starting spot clear");
            if(Person && Cabinet.Hits(Person->X,Person->Y)) return TEXT("Step away from the cabinet first");
            if(!P.CustomChair && Cabinet.Hits(Rail-80.5,-66.,33.5,98.)) return TEXT("Leave room for the desk chair");
        }
        for(const auto* Piece : {&Couch,&Seat})
        {
            const bool OfficeChair=Piece==&Seat;
            if(OfficeChair && P.CustomChair && Seat.Y>220.) continue;
            const auto& Item=*Piece;
            const double DX=Item.HX*FMath::Abs(Item.C)+Item.HY*FMath::Abs(Item.S);
            const double DY=Item.HY*FMath::Abs(Item.C)+Item.HX*FMath::Abs(Item.S);
            if(Item.X-DX< -428. || Item.X+DX>44. || Item.Y-DY< -195. || Item.Y+DY>205.)
                return TEXT("Keep the seat inside the living room");
            if(Item.Hits(-400.,102.,24.,22.)) return TEXT("Leave the reading table clear");
            if(CheckConsole && Cabinet.Overlaps(Item)) return TEXT("Separate the cabinet and seating");
            if(Item.Hits(-233.,-188.,75.,25.) || Item.Hits(-350.,-185.,77.,15.))
                return TEXT("Keep the delivery area clear");
            if(Item.Hits(-46.,186.,70.,28.)) return TEXT("Leave room at the kitchen counter");
            if(FrontDesk && Desk.Overlaps(Item) && !(OfficeChair && P.CustomChair && Interior::Tucks(Desk,Item)))
                return OfficeChair ? TEXT("Face the chair into the open knee space") : TEXT("The sofa overlaps the desk");
            if(Bench && Bench->Overlaps(Item)) return TEXT("The seat overlaps the workbench");
            if(Item.Hits(-295.,-32.)) return TEXT("Keep your starting spot clear");
            if(Person && Item.Hits(Person->X,Person->Y)) return TEXT("Move clear of where you're standing");
        }
        if(Seat.Overlaps(Couch) ||
            (!P.CustomChair && Couch.Hits(Rail-80.5,-66.,33.5,98.))) return TEXT("Leave room for the desk chair");

        // Flood from the divider with the same 56 cm body and exact axis sweeps
        // as the pawn. Avoid a legal-looking move that cuts off the parcel route.
        const FTurned ReadingTable(-400.,102.,0.,24.,22.);
        auto Clear=[&](double X0,double Y0,double X1,double Y1){
            const double CX=(X0+X1)*.5,CY=(Y0+Y1)*.5;
            const double W=FMath::Abs(X1-X0)*.5,H=FMath::Abs(Y1-Y0)*.5;
            if(CheckConsole && Cabinet.Hits(CX,CY,W+Radius,H+Radius)) return false;
            if(Couch.Hits(CX,CY,W+Radius,H+Radius) || Seat.Hits(CX,CY,W+Radius,H+Radius) ||
                ReadingTable.Hits(CX,CY,W+Radius,H+Radius) || (FrontDesk && Desk.Hits(CX,CY,W+Radius,H+Radius)) ||
                (Bench && Bench->Hits(CX,CY,W+Radius,H+Radius))) return false;
            for(int I=2;I<DeskIndex;++I)
            {
                const auto& R=Blockers[I];
                if(CX+W>R.MinX && CX-W<R.MaxX && CY+H>R.MinY && CY-H<R.MaxY) return false;
            }
            return true;
        };
        const auto Route=[&](int Step)->const TCHAR*{
            const int W=380/Step+1,H=380/Step+1;
            // Keep the common 10 cm preview off the heap. Only spill on
            // the 5 cm retry when the first search misses a narrow route.
            constexpr int InlineCells=39*39;
            TArray<uint8,TInlineAllocator<InlineCells>> Seen;
            TArray<int32,TInlineAllocator<InlineCells>> Next;
            Seen.SetNumZeroed(W*H);
            Next.Reserve(W*H);
            const int Seed=140/Step;
            if(!Clear(-230.,220.,-230.,200.)) return TEXT("Keep the bedroom doorway clear");
            Seen[Seed]=1;
            Next.Add(Seed);
            bool Door=false,PC=!FrontDesk,Stove=false,Sit=false,Start=false,Media=!Moved && !P.CustomDesk && !Bench;
            const bool LegacyDesk=!P.OnDesk[0] && !P.OnDesk[1] && !P.CustomDesk && !Bench && P.PrinterX==-20. && P.PrinterY==53.;
            bool Printer=!FrontDesk || LegacyDesk,Carton=Printer,Mat=!Bench,Screen=!Bench;
            bool Reach=!Person || Person->Y>200. || Person->X>7.;
            bool ChairReach=!Person || !P.CustomChair || Seat.Y>220.;
            for(int N=0;N<Next.Num();++N)
            {
                const int I=Next[N]%W,J=Next[N]/W;
                const double PX=-370.+Step*I,PY=200.-Step*J;
                const double U=(PX-P.X)*Couch.C+(PY-P.Y)*Couch.S;
                const double V=(PY-P.Y)*Couch.C-(PX-P.X)*Couch.S;
                Sit|=U>=66. && U<=145. && FMath::Abs(V)<56.;
                Door|=PX>=-268. && PX<=-165. && PY<=-104.;
                if(Bench) Interior::CheckBenchApproach(*Bench,PX,PY,Mat,Screen,&P);
                if(FrontDesk && !LegacyDesk)
                    Interior::CheckDeskApproach(Desk,PX,PY,P.PrinterY,PC,Carton,Printer);
                else if(FrontDesk) PC|=PX>Rail-185. && PX<=Rail-68. && FMath::Abs(PY)<54.;
                Stove|=PX>=-133. && PX<=-50. && PY>=90. && PY<=130.;
                const auto Connect=[&](double X2,double Y2){
                    if(FMath::Abs(X2-PX)>Step+5. || FMath::Abs(Y2-PY)>Step+8.) return false;
                    return (Clear(PX,PY,X2,PY) && Clear(X2,PY,X2,Y2)) ||
                        (Clear(PX,PY,PX,Y2) && Clear(PX,Y2,X2,Y2));
                };
                if(!Start) Start=Connect(-295.,-32.);
                if(!Reach) Reach=Connect(Person->X,Person->Y);
                if(!ChairReach) ChairReach=ChairInReach(Seat,PX,PY);
                if(!Media)
                {
                    // Keep the receiver and swivel screen within reach of a
                    // standing player in front of the doors.
                    const double Side=(PX-Cabinet.X)*Cabinet.C+(PY-Cabinet.Y)*Cabinet.S;
                    const double Front=(PY-Cabinet.Y)*Cabinet.C-(PX-Cabinet.X)*Cabinet.S;
                    Media=Front>=45. && Front<=155. && Side>=-145. && Side<=60.;
                }
                if(Sit && Door && PC && Carton && Printer && Stove && Start && Reach && Media && Mat && Screen && ChairReach) return nullptr;
                const auto Push=[&](int Col,int Row){
                    if(Col<0 || Col>=W || Row<0 || Row>=H) return;
                    const int K=Col+Row*W;
                    const double X2=-370.+Step*Col,Y2=200.-Step*Row;
                    if(X2>7. || Y2< -167. || Seen[K] || !Clear(PX,PY,X2,Y2)) return;
                    Seen[K]=1;
                    Next.Add(K);
                };
                Push(I+1,J); Push(I-1,J); Push(I,J+1); Push(I,J-1);
            }
            if(!Door) return TEXT("Keep a path to deliveries");
            if(!PC) return TEXT("Keep access to the home computer");
            if(!Carton || !Printer) return TEXT("Leave room at the label printer and carton");
            if(!Mat || !Screen) return TEXT("Leave standing room in front of the mat and screen");
            if(!Stove) return TEXT("Leave an aisle to the stove");
            if(!Sit) return TEXT("Leave room to sit and stand");
            if(!ChairReach) return TEXT("Keep a path to the desk chair");
            if(!Media) return TEXT("Face the cabinet toward an open aisle");
            return TEXT("Keep a way back to the door");
        };
        return Route(10) ? Route(5) : nullptr;
    }

    void FHomeControls::RestoreLayout(uint8 Layout)
    {
        if(!Scene || !ValidLayout(Layout,Choices)) return;
        DraftLayout=CommittedLayout=Layout;
        Scene->SetLayout(Layout);
        DraftSeats=Seats;
        ShowSeats(Seats);
        Scene->Apply(Choices);
    }

    void FHomeControls::BeginRug(FVector Pose)
    {
        InitialRug=DraftRug=Pose;
        InitialOrigin=DraftOrigin=RugBasis();
    }

    FVector FHomeControls::CurrentRug() const
    {
        const FVector Next=DraftRug+RugBasis()-DraftOrigin;
        return FitsRug(Next.X,Next.Y,Next.Z) ? Next : DraftRug;
    }

    void FHomeControls::StageRug(FVector Pose)
    {
        if(!Decorating() || Installing() || Painting() || !FitsRug(Pose.X,Pose.Y,Pose.Z) ||
            CurrentRug().Equals(Pose,.001)) return;
        Remember();
        DraftOrigin=RugBasis();
        DraftRug=Pose;
    }

    bool FHomeControls::StageLayout(const FLayoutPreset& Plan)
    {
        if(!Decorating() || Installing() || Painting() || !Plan.Used || !Valid(Plan.Bits) ||
           !ValidLayout(Plan.Layout,Plan.Bits) || !FitsRug(Plan.RugX,Plan.RugY,Plan.RugYaw)) return false;
        const FVector Pose=Plan.HasBayPose ? FVector(Plan.BayX,Plan.BayY,Plan.BayAngle) :
            Plan.Bay ? FVector(-30.,445.,0.) : FVector(0.,460.,0.);
        if(const TCHAR* Issue=PrinterSpotIssue(Plan.Seats.PrinterX,Plan.Seats.PrinterY))
            { BayIssue=Issue; return false; }
        if(const TCHAR* Issue=LiveRoomIssue(Plan.Seats,Plan.Layout,Pose,bHasBench,&BayOccupant))
            { BayIssue=Issue; return false; }
        BayIssue.Reset();
        // Re-previewing a layout must leave the previous real edit on top of Undo.
        const FVector Rug(Plan.RugX,Plan.RugY,Plan.RugYaw);
        FVector RugDelta=CurrentRug()-Rug;
        RugDelta.Z=FRotator::NormalizeAxis(RugDelta.Z);
        if(Preview==Plan.Bits && DraftLayout==Plan.Layout && DraftSeats==Plan.Seats &&
           bDraftFree==(Plan.HasBayPose!=0) && bPreviewInset==(Plan.Bay!=0) &&
           PlacedBay().Equals(Pose,.00001) && RugDelta.IsNearlyZero(.001)) return true;
        Remember();
        Preview=Plan.Bits;
        DraftLayout=Plan.Layout;
        bPreviewInset=Plan.Bay!=0;
        bDraftFree=Plan.HasBayPose!=0;
        DraftBay=Pose;
        DraftSeats=Plan.Seats;
        bFloatingBay=false;
        DraftOrigin=RugBasis();
        DraftRug=Rug;
        ShowDraft();
        return true;
    }

    void FHomeControls::Remember()
    {
        if(Edits.Num()>=64) Edits.RemoveAt(0,1,EAllowShrinking::No);
        Edits.Add(FEdit{Preview,DraftLayout,bPreviewInset,ActiveRow,bDraftFree,DraftBay,DraftSeats,DraftRug,DraftOrigin});
    }

    void FHomeControls::ShowDraft()
    {
        Scene->SetLayout(DraftLayout);
        ShowSeats(DraftSeats);
        Scene->Apply(Preview);
    }

    void FHomeControls::UndoDecor()
    {
        if(!Decorating() || Painting() || Edits.IsEmpty()) return;
        bFloatingBay=false;
        const auto Prior=Edits.Pop(EAllowShrinking::No);
        Preview=Prior.Bits; DraftLayout=Prior.Layout; bPreviewInset=Prior.Inset; ActiveRow=Prior.Row; bDraftFree=Prior.Free; DraftBay=Prior.Pose; DraftSeats=Prior.Seating;
        DraftRug=Prior.Rug; DraftOrigin=Prior.Origin;
        BayIssue.Reset();
        ShowDraft();
    }

    FString PlacementDirections54(const FWorkshopBindings& Keys)
    {
        if(Keys.Build(EKeys::Up)==EKeys::Up && Keys.Build(EKeys::Left)==EKeys::Left &&
           Keys.Build(EKeys::Down)==EKeys::Down && Keys.Build(EKeys::Right)==EKeys::Right)
            return TEXT("Arrows");
        return Keys.BuildLabel(EKeys::Up)+TEXT("/")+Keys.BuildLabel(EKeys::Left)+TEXT("/")+
            Keys.BuildLabel(EKeys::Down)+TEXT("/")+Keys.BuildLabel(EKeys::Right);
    }

    FString PlacementDropHint54(const FWorkshopBindings& Keys)
    {
        const FString Stage=Keys.BuildLabel(EKeys::Enter);
        return Keys.BuildLabel(EKeys::LeftMouseButton)+TEXT(" or Ctrl+")+Stage+TEXT(" places   /   ")+Stage+TEXT(" stages");
    }

    bool FHomeControls::BeginPlacementUndo54(FVector Person,FVector Rug)
    {
        if(Decorating() || !Scene) return false;
        if(!LastPlacement54.IsSet())
        {
            BayIssue=TEXT("No recent placement to undo");
            return false;
        }
        const FEdit& Prior=LastPlacement54.GetValue();
        const FVector Pose=Prior.Free ? Prior.Pose : Prior.Inset ? FVector(-30.,445.,0.) : FVector(0.,460.,0.);
        // The old footprint can now contain the player or cat. Recheck before
        // changing any visible transform and leave the undo available on refusal.
        if(const TCHAR* Why=LiveRoomIssue(Prior.Seating,Prior.Layout,Pose,bHasBench,&Person))
        {
            BayIssue=Why;
            return false;
        }
        if(!BeginDecor()) return false;
        SetBayOccupant(Person);
        BeginRug(Rug);
        Edits.Add(Prior);
        UndoDecor();
        // The HUD owns the usual pizza clearance, save, audio and collision
        // transaction. It must now call CloseDecor(true) or cancel this draft.
        return true;
    }

    void FHomeControls::RotateDecor()
    {
        const uint8 Bit=ActiveRow==RugRow ? RotateRug : ActiveRow==6 ? RotatePot : ActiveRow==7 ? RotateBooks : 0;
        if(!Bit) return;
        Remember();
        DraftLayout^=Bit;
        if(!ValidLayout(DraftLayout,Preview)) Preview=Interior::ShiftRug(Preview,-1,0);
        ShowDraft();
    }

    // All target points must be reachable from the entry. Preview and
    // save validation use the same turned footprint as walking.
    const TCHAR* FHomeControls::BlockedBay(FVector Pose,const FVector* Occupant)
    {
        using namespace WorkshopMovement;
        if(Pose.ContainsNaN() || FMath::Abs(Pose.Z)>180.) return TEXT("Invalid workbench position");
        const FTurned B(Pose.X,Pose.Y,Pose.Z);
        return BedroomIssue(nullptr,&B,Occupant);
    }

    const TCHAR* FHomeControls::BedroomIssue(const WorkshopMovement::FTurned* Desk,
                                             const WorkshopMovement::FTurned* Bench,const FVector* Occupant,double PrinterY,const FSeats* Gear)
    {
        using namespace WorkshopMovement;
        const bool HasChair=Gear && Gear->CustomChair && Gear->ChairY>220.;
        const auto Seat=HasChair ? Gear->Swivel() : FTurned(0.,0.,0.);
        if(HasChair)
        {
            const double W=Seat.HX*FMath::Abs(Seat.C)+Seat.HY*FMath::Abs(Seat.S);
            const double D=Seat.HY*FMath::Abs(Seat.C)+Seat.HX*FMath::Abs(Seat.S);
            if(Seat.X-W< -416. || Seat.X+W>52. || Seat.Y-D<240. || Seat.Y+D>682.)
                return TEXT("Keep the chair inside one room");
            if(Seat.Hits(-388.,445.,43.,125.)) return TEXT("Leave room beside the bed");
            if(Seat.Hits(-228.,255.,55.,16.)) return TEXT("Keep the bedroom entrance clear");
            if(Seat.Hits(20.,624.,41.,59.)) return TEXT("Leave the patio door clear");
            if(Bench && Seat.Overlaps(*Bench)) return TEXT("Keep the chair clear of the test rig");
            if(Desk && Seat.Overlaps(*Desk) && !Interior::Tucks(*Desk,Seat))
                return TEXT("Face the chair into the open knee space");
            if(Occupant && Seat.Hits(Occupant->X,Occupant->Y)) return TEXT("Step away from the chair first");
        }
        if(Bench && Desk && Desk->Overlaps(*Bench)) return TEXT("Separate the desk and workbench");
        for(const FTurned* Station:{Bench,Desk})
        {
            if(!Station) continue;
            const auto& B=*Station;
            const double W=B.HX*FMath::Abs(B.C)+B.HY*FMath::Abs(B.S);
            const double H=B.HY*FMath::Abs(B.C)+B.HX*FMath::Abs(B.S);
            if(B.Y-H<240. || B.Y+H>682.) return TEXT("Keep the worktop inside the bedroom");
            if(B.X-W< -416. || B.X+W>52.) return TEXT("The worktop would cross a wall");
            if(B.Hits(-388.,445.,43.,125.)) return TEXT("Leave room for the bed and nightstand");
            if(B.Hits(-228.,255.,55.,16.)) return TEXT("Keep the entrance clear");
            if(B.Hits(20.,624.,41.,59.)) return TEXT("Leave the patio door clear");
            if(Occupant && B.Hits(Occupant->X,Occupant->Y)) return TEXT("Step away from the worktop first");
            if(!Interior::CordFits(B,Station==Bench,Gear)) return TEXT("The power cord cannot reach the outlet");
        }
        // The pawn advances one axis at a time. For each such segment its
        // exact swept footprint is a box lengthened only along that axis.
        const auto Clear=[&](double X0,double Y0,double X1,double Y1)
        {
            const double X=(X0+X1)*.5,Y=(Y0+Y1)*.5;
            const double HX=FMath::Abs(X1-X0)*.5,HY=FMath::Abs(Y1-Y0)*.5;
            for(int I:{1,5,6})
            {
                const auto& R=Blockers[I];
                if(X+HX>R.MinX && X-HX<R.MaxX && Y+HY>R.MinY && Y-HY<R.MaxY) return false;
            }
            return !(HasChair && Seat.Hits(X,Y,Radius+HX,Radius+HY)) &&
                   !(Bench && Bench->Hits(X,Y,Radius+HX,Radius+HY)) &&
                   !(Desk && Desk->Hits(X,Y,Radius+HX,Radius+HY));
        };
        if(!Clear(-230.,220.,-230.,245.)) return TEXT("Leave a walking path through the doorway");

        // Keep the original preview grid inline. Only retry failed routes at
        // 2 cm, out to the walkable limits (-377..7, 245..647). Both grids
        // start at the same doorway and share the same collision tests.
        const auto Search=[&](int Pitch)->const TCHAR*
        {
            const int MinX=Pitch==10 ? -370 : -376;
            const int NX=(7-MinX)/Pitch+1,NY=Pitch==10 ? 40 : (647-245)/Pitch+1;
            constexpr int InlineCells=38*40;
            TArray<uint8,TInlineAllocator<InlineCells>> Seen;
            TArray<int32,TInlineAllocator<InlineCells>> Queue;
            Seen.SetNumZeroed(NX*NY);
            Queue.Reserve(NX*NY);
            const int Start=(-230-MinX)/Pitch;
            Queue.Add(Start);
            Seen[Start]=1;
            bool Exit=false,Mat=!Bench,Screen=!Bench,Window=false,Bed=false,PC=!Desk,Carton=!Desk,Printer=!Desk;
            bool Player=!Occupant || Occupant->Y<228. || Occupant->X>7.;
            bool ChairReach=!Occupant || !HasChair;
            for(int Read=0;Read<Queue.Num();++Read)
            {
                const int N=Queue[Read],I=N%NX,J=N/NX;
                const double X=MinX+Pitch*I,Y=245+Pitch*J;
                if(!ChairReach) ChairReach=ChairInReach(Seat,X,Y);
                if(Bench) Interior::CheckBenchApproach(*Bench,X,Y,Mat,Screen,Gear);
                if(Desk) Interior::CheckDeskApproach(*Desk,X,Y,PrinterY,PC,Carton,Printer);
                Exit|=X==0. && Y>=605.;
                Window|=Y>=600. && X>=-270. && X<=-110.;
                Bed|=X<=-250. && Y>=335. && Y<=535.;
                if(!Player && FMath::Abs(X-Occupant->X)<15. && FMath::Abs(Y-Occupant->Y)<21.)
                {
                    // A rotated corner can cross the enclosing rectangle
                    // while one of the two axis-ordered walks stays clear.
                    const double PX=Occupant->X,PY=Occupant->Y;
                    Player=(Clear(X,Y,PX,Y) && Clear(PX,Y,PX,PY)) ||
                           (Clear(X,Y,X,PY) && Clear(X,PY,PX,PY));
                }
                if(Exit && Mat && Screen && Window && Bed && Player && PC && Carton && Printer && ChairReach) return nullptr;
                const auto Step=[&](int Col,int Row)
                {
                    if(Col<0 || Col>=NX || Row<0 || Row>=NY) return;
                    const int Next=Col+NX*Row;
                    if(Seen[Next] || !Clear(X,Y,MinX+Pitch*Col,245+Pitch*Row)) return;
                    Queue.Add(Next);
                    Seen[Next]=1;
                };
                Step(I+1,J); Step(I-1,J); Step(I,J-1); Step(I,J+1);
            }
            if(!Player) return TEXT("You need a path back to the door");
            if(!ChairReach) return TEXT("Keep a path to the desk chair");
            if(!Mat || !Screen) return TEXT("Leave standing room in front of the mat and screen");
            if(!PC) return TEXT("Keep access to the home computer");
            if(!Carton || !Printer) return TEXT("Leave room at the label printer and carton");
            if(!Bed) return TEXT("Keep a path to the bed");
            return !Exit ? TEXT("Keep a path to the patio") : TEXT("Keep the window accessible");
        };
        return Search(10) ? Search(2) : nullptr;
    }

    FVector FHomeControls::BayOffset() const
    {
        const FVector Pose=BayPose();
        return {Pose.X,Pose.Y-460.,0.};
    }

    bool FHomeControls::BeginDecor(bool WithRoller)
    {
        if(!Scene || Decorating()) return false;
        Scene->RestChair();
        bDirectDrop54=false;
        bFloatingBay=false;
        Preview=Choices;
        Edits.Reset();
        DraftSeats=Seats;
        DraftLayout=CommittedLayout;
        bPreviewInset=bBayInset; bDraftFree=bFreeBay; DraftBay=SavedBay;
        BayIssue.Reset();
        ActiveRow=WithRoller ? DecorRows : 0;
        if(WithRoller)
        {
            const int Painted=(Choices>>26)&3u;
            PickPaint(((Painted ? Painted-1 : DecorIndex(0))+1)%3);
        }
        return true;
    }

    bool FHomeControls::BeginInstall(FVector Person,bool Printer,int32 Tool)
    {
        if(Tool<0 || Tool>6 || (Tool && (!bHasBench || Printer))) return false;

        if((!Printer && !Tool && bHasBench) || !FMath::IsFinite(Person.X) || !FMath::IsFinite(Person.Y) ||
            !BeginDecor()) return false;
        bBenchBeforeInstall=bHasBench;
        BoxTool=Tool;
        Install=Tool ? EInstall::Tool : Printer ? EInstall::Printer : EInstall::Bench;
        ActiveRow=Printer ? DeskRow : BenchRow;
        if(!Printer) bHasBench=true;
        SetBayOccupant(Person);
        // Enter the editor even if the initial stop is blocked by the player.
        if(const TCHAR* Why=LiveRoomIssue(DraftSeats,DraftLayout,PlacedBay(),bHasBench,&BayOccupant)) BayIssue=Why;
        return true;
    }

    void FHomeControls::EndDecor(bool Apply)
    {
        if(Installing())
        {
            if(Apply)
            {
                if(Install==EInstall::Bench && bFloatingBay) MoveBay(FloatingBay);
                // A rejected drop must never install at the last valid stop.
                if(!BayIssue.IsEmpty()) return;
                if(const TCHAR* Why=LiveRoomIssue(DraftSeats,DraftLayout,PlacedBay(),bHasBench,&BayOccupant))
                {
                    BayIssue=Why;
                    return;
                }
            }
            bHasBench=bBenchBeforeInstall || (Apply && Install==EInstall::Bench);
            Install=EInstall::None;
        }
        bFloatingBay=false;
        if(Painting())
        {
            Scene->EndRoller();
            if(Apply && FirstUnpainted()==INDEX_NONE) Scene->Apply(Preview);
            else Apply=false;
        }
        if(Decorating())
        {
            // Never replay an unboxing, purchase or batch as a furniture move.
            TOptional<FEdit> KeepUndo;
            if(!Apply) KeepUndo=LastPlacement54;
            else if(bDirectDrop54 && Edits.Num()==1) KeepUndo=Edits[0];
            if(Apply) { Seats=DraftSeats; bBayInset=bPreviewInset; bFreeBay=bDraftFree; SavedBay=DraftBay; CommittedLayout=DraftLayout; }
            Restore(Apply ? Preview : Choices);
            RestoreLayout(CommittedLayout);
            LastPlacement54=MoveTemp(KeepUndo);
            Edits.Reset();
            BayIssue.Reset();
        }
    }

    void FHomeControls::ResetDecor()
    {
        if(!Decorating() || Painting()) return;
        bFloatingBay=false;
        if(Preview!=Choices || DraftLayout!=CommittedLayout || BayChanged() || SeatsChanged() ||
           !CurrentRug().Equals(InitialRug,.001)) Remember();
        DraftRug=InitialRug;
        DraftOrigin=InitialOrigin;
        bPreviewInset=bBayInset; bDraftFree=bFreeBay; DraftBay=SavedBay;
        DraftSeats=Seats;
        DraftLayout=CommittedLayout;
        BayIssue.Reset();
        Preview=Choices;
        ShowDraft();
    }

    bool FHomeControls::DecorChanged(int32 Row) const
    {
        using namespace Interior;
        if(Row==BenchRow)
        {
            for(int I=1;I<=6;++I)
                if(Seating().ToolX[I]!=Seats.ToolX[I] || Seating().ToolY[I]!=Seats.ToolY[I]) return true;
            return BayChanged();
        }
        const auto Diff=LayoutPreview()^CommittedLayout;
        if(Row==DeskRow)
        {
            const auto& P=Seating();
            return (Diff&DeskMask)!=0 || P.CustomDesk!=Seats.CustomDesk || P.DeskX!=Seats.DeskX ||
                P.DeskY!=Seats.DeskY || P.DeskYaw!=Seats.DeskYaw ||
                P.PrinterX!=Seats.PrinterX || P.PrinterY!=Seats.PrinterY;
        }
        if(Row==FloorRow) return (Diff&WoodMask)!=0;
        if(Row==ChairRow)
        {
            const auto& P=Seating();
            return (Diff&ChairOut)!=0 || P.CustomChair!=Seats.CustomChair || P.ChairX!=Seats.ChairX ||
                P.ChairY!=Seats.ChairY || P.ChairYaw!=Seats.ChairYaw || P.X!=Seats.X || P.Y!=Seats.Y ||
                P.Yaw!=Seats.Yaw || P.ConsoleX!=Seats.ConsoleX || P.ConsoleY!=Seats.ConsoleY ||
                P.ConsoleYaw!=Seats.ConsoleYaw;
        }
        if(Row==6)
            for(int I=0;I<2;++I)
                if(Seating().OnDesk[I]!=Seats.OnDesk[I] || Seating().PotX[I]!=Seats.PotX[I] || Seating().PotY[I]!=Seats.PotY[I]) return true;
        if(Row==5) return ((DecorPreview()^Choices)&WallPrint::Mask)!=0;
        if((Row==6 && (Diff&RotatePot)) || (Row==7 && (Diff&RotateBooks))) return true;
        if(Row==RugRow && (((DecorPreview()^Choices)&RugMask) || (Diff&RotateRug) ||
           (Decorating() && !CurrentRug().Equals(InitialRug,.001)))) return true;
        return Row>=0 && Row<DecorRows && (((DecorPreview()^Choices)>>DecorShift[Row])&DecorMask(Row))!=0;
    }

    void FHomeControls::SetRugPose(FVector Pose)
    {
        if (!Scene || (Scene->RugPose.IsSet() && Scene->RugPose->Equals(Pose))) return;
        Scene->RugPose=Pose;
        Scene->MoveRug(DecorPreview());
    }

    FVector FHomeControls::RugOffset() const
    {
        return Interior::RugPosition(DecorPreview());
    }

    bool FHomeControls::CanNudgeRug(int32 Forward,int32 Right) const
    {
        const uint32 Next=Interior::ShiftRug(Preview,Forward,Right);
        return ActiveRow==RugRow && Next!=Preview && ValidLayout(DraftLayout,Next);
    }

    void FHomeControls::NudgeRug(int32 Forward,int32 Right)
    {
        if(!CanNudgeRug(Forward,Right)) return;
        Remember();
        Preview=Interior::ShiftRug(Preview,Forward,Right);
        Scene->MoveRug(Preview);
    }

    int32 FHomeControls::DecorIndex(int32 Row) const
    {
        using namespace Interior;
        if(Row==DeskRow) return LayoutPreview()&DeskMask;
        if(Row==FloorRow) return (LayoutPreview()&WoodMask)>>2;
        if(Row==5) return WallPrint::Index(DecorPreview());
        if(Row==ChairRow) return (LayoutPreview()&ChairOut) ? 1 : 0;
        if(Row==BenchRow) return BayInset() ? 1 : 0;
        if(Row<0 || Row>=DecorRows) return 0;
        return (DecorPreview()>>DecorShift[Row])&DecorMask(Row);
    }

    const TCHAR* FHomeControls::DecorName(int32 Row,int32 Option)
    {
        if(Row==5 && Option>=0 && Option<WallPrint::Count)
        {
            constexpr const TCHAR* Hooks[]={TEXT("Low right"),TEXT("High mid-left"),TEXT("Low left"),TEXT("High left"),
                TEXT("Low mid-left"),TEXT("High mid-right"),TEXT("Low mid-right"),TEXT("High right")};
            return Hooks[Option];
        }
        if(Row<0 || Row>=DecorRows || Option<0 || Option>=((Row==5 || Row==BenchRow || Row==ChairRow) ? 2 : 3)) return TEXT("");
        return Interior::Options[Row][Option];
    }

    FLinearColor FHomeControls::DecorTint(int32 Row,int32 Option)
    {
        using namespace Interior;
        if(Option<0 || Option>=3) return Ivory;
        switch(Row)
        {
            case 0: return Living[Option];
            case 1: return Option==1 ? FLinearColor(.637f,.529f,.395f) :
                Option==2 ? FLinearColor(.321f,.449f,.388f) : Ivory;
            case 2: return Ceilings[Option];
            case 3: return Fronts[Option];
            case 4: return Rugs[Option];
            case FloorRow: return Floors[Option][0];
            default: return Ivory;
        }
    }

    void FHomeControls::PreviewDecor(int32 Row,int32 Delta)
    {
        using namespace Interior;
        if(!Decorating() || Installing() || Row<0 || Row>=DecorRows) return;
        ActiveRow=Row;
        BayIssue.Reset();
        if(Row==BenchRow)
        {
            if(!bHasBench || Delta%2==0) return;
            const auto NextPose=bPreviewInset ? Bay::Original : Bay::Inset;
            if(const TCHAR* Why=LiveRoomIssue(DraftSeats,DraftLayout,FVector(NextPose.X,NextPose.Y,0.),true,&BayOccupant))
                BayIssue=Why;
            else { Remember(); bFloatingBay=false; bPreviewInset=!bPreviewInset; bDraftFree=false; }
            return;
        }
        const int32 Count=Row==5 ? WallPrint::Count : Row==ChairRow ? 2 : 3;
        const int32 Next=(DecorIndex(Row)+Count+Delta%Count)%Count;
        if(Row==7 && !MoveInReady(4) && Next!=1) return;
        if(Next==DecorIndex(Row)) return;
        if(Row==DeskRow || Row==ChairRow || Row==FloorRow)
        {
            uint8 New=DraftLayout;
            if(Row==DeskRow) New=(New&~DeskMask)|Next;
            if(Row==ChairRow) New^=ChairOut;
            if(Row==FloorRow) New=(New&~WoodMask)|(Next<<2);
            if((Row==DeskRow && !DraftSeats.CustomChair &&
                !WorkshopMovement::RoomForDesk(New&DeskMask,BayOccupant.X,BayOccupant.Y)) ||
               (Row==ChairRow && !WorkshopMovement::CanRollChair(BayOccupant.X-WorkshopMovement::HomeOffset(New&DeskMask),BayOccupant.Y)))
            {
                BayIssue=TEXT("Step away from the desk and chair first");
                return;
            }
            FSeats NextSeats=DraftSeats;
            if(Row==DeskRow)
            {
                NextSeats.CustomDesk=false;
                NextSeats.DeskX=NextSeats.DeskY=NextSeats.DeskYaw=0.;
            }
            if(Row==ChairRow)
            {
                NextSeats.CustomChair=false;
                NextSeats.ChairX=-80.5; NextSeats.ChairY=-131.; NextSeats.ChairYaw=0.;
            }
            if(Row!=FloorRow)
            {
                const FVector Bench=PlacedBay();
                if(Row==ChairRow && !DraftSeats.CustomChair)
                {
                    const double Rail=WorkshopMovement::HomeOffset(New&DeskMask)-80.5;
                    if((NextSeats.CustomDesk && NextSeats.Desk().Hits(Rail,-66.,33.5,98.)) ||
                       (bHasBench && WorkshopMovement::FTurned(Bench.X,Bench.Y,Bench.Z).Hits(Rail,-66.,33.5,98.)))
                    {
                        BayIssue=TEXT("Keep the chair rail clear");
                        return;
                    }
                }
                if(const TCHAR* Reason=LiveRoomIssue(NextSeats,New,Bench,bHasBench,&BayOccupant)) { BayIssue=Reason; return; }
            }
            Remember();
            DraftSeats=NextSeats;
            DraftLayout=New;
            ShowDraft();
            return;
        }
        Remember();
        if(Row==6)
        {
            DraftSeats.OnDesk[0]=false;
            DraftSeats.PotX[0]=DraftSeats.PotY[0]=0.;
        }
        const int32 Shift=DecorShift[Row];
        if(Row==0) Preview=(Preview&~(3u<<26))|(Next==int32((Choices>>PaintShift)&3u) ? Choices&(3u<<26) : 0u);
        Preview=Row==5 ? WallPrint::Set(Preview,Next) :
            (Preview&~(DecorMask(Row)<<Shift))|(uint32(Next)<<Shift);
        if(Row==6) ShowSeats(DraftSeats);
        Scene->Apply(Preview);
    }

    void FHomeControls::DecorCamera(FVector& Position,FRotator& Facing) const
    {
        using namespace Interior;
        // Compose the selected surface or object in the center of the clear
        // area to the right of the palette, without moving the walking pawn.
        FVector Aim;
        if(Painting()) { Position={-11.,505.,143.5}; Facing={0.,90.,0.}; return; }
        if((ActiveRow==DeskRow && DeskPose().GetLocation().Y>220.) ||
           (ActiveRow==ChairRow && Seating().CustomChair && Seating().ChairY>220.))
        {
            Position={-242.,396.,246.};
            Facing=FRotator(-80.,0.,0.);
            return;
        }
        if(SeatsChanged() && (ActiveRow==ChairRow || ActiveRow==DeskRow))
        {
            Position={-242.,-64.,246.};
            Facing=FRotator(-80.,0.,0.);
            return;
        }
        switch(ActiveRow)
        {
            case 1: Position={-119.,-33.,150.}; Aim={-408.,17.,126.}; break;
            case 2: Position={-322.,146.,140.}; Aim={-186.,-16.,264.}; break;
            case 3: Position={-140.,-62.,138.}; Aim={-47.,180.,118.}; break;
            // Look straight along +X so W moves away and D moves right.
            // Keep the camera fixed while nudging to show the actual travel.
            case DeskRow: case ChairRow: Position={-288.,-160.,211.}; Aim={-40.,-38.,72.}; break;
            case FloorRow: Position={-301.,177.,215.}; Aim={-202.,-39.,1.}; break;
            case RugRow: Position={-406.,-81.,264.}; Facing={-43.,0.,0.}; return;
            case BenchRow: Position={-256.,BayPose().Y>220. ? 335. : -125.,188.}; Aim=BayPoint({-12.,451.,83.}); break;
            case 5: Position={-28.,423.,200.}; Aim={-28.,226.,191.}; break;
            case 6:
            {
                if(Seating().OnDesk[0])
                {
                    Aim=PlantSoil()+FVector(0.,0.,6.);
                    Position=Aim+DeskPose().TransformVectorNoScale({-92.,-8.,50.});
                    break;
                }
                const int Index=DecorIndex(6);
                const FVector Views[]={{-303.,471.,179.},{-39.,82.,126.},{-372.,646.,112.}};
                Position=Views[Index];
                Aim=Planters[Index]+FVector(0.,0.,12.);
                break;
            }
            case 7:
            {
                const int Index=BookSupport(DecorPreview(),MoveInBits);
                const FVector Views[]={{-304.,61.,109.},{-321.,377.,172.},{-298.,98.,40.}};
                Position=Views[Index];
                Aim=BookStacks[Index]+FVector(0.,0.,6.);
                break;
            }
            default: Position={-98.,89.,155.}; Aim={-328.,-164.,141.}; break;
        }
        const FVector Sight=Aim-Position;
        Facing=Sight.Rotation();
        const double Shift=FMath::Min(Sight.Size()*.23,Sight.Size2D()*.85); // 76 degree horizontal FOV
        const double Horizontal=FMath::Sqrt(Sight.SizeSquared2D()-Shift*Shift);
        Facing.Yaw-=FMath::RadiansToDegrees(FMath::Atan2(Shift,Horizontal));
        Facing.Pitch=FMath::RadiansToDegrees(FMath::Atan2(Sight.Z,Horizontal));
    }

    void FHomeControls::BindInspectionLights(const TArray<TObjectPtr<AActor>>& Stands)
    {
        if(!Scene || Stands.Num()!=4) return;
        auto& Circuit=Scene->Circuits[4];
        if(Circuit.Lights.Num()!=2 || !Circuit.Heads.IsEmpty()) return;
        for(auto& Stand:Stands)
        {
            auto* Lamp=Stand ? Stand->FindComponentByClass<UPointLightComponent>() : nullptr;
            if(!Lamp || Lamp==Stand->GetRootComponent()) { Circuit.Heads.Reset(); return; }
            Circuit.Heads.Add(Lamp);
        }
        Circuit.Set(!Scene->Outage48 && Scene->BenchPresent && (Choices&(1u<<4))==0);
        UE_LOG(LogTemp,Display,TEXT("BENCH54 inspection=4 shared=1 specular=1"));
    }

    void FHomeControls::SetBounce51(float Multiplier)
    {
        if(!Scene) return;
        auto& Circuit=Scene->Circuits[0];
        for(int32 I=0;I<Circuit.Lights.Num();++I)
        {
            auto* Lamp=Circuit.Lights[I];
            if(!Lamp || !Lamp->ComponentHasTag(TEXT("ApartmentBounceLight"))) continue;
            Circuit.Full[I]=(Lamp->GetRelativeLocation().Y>0. ? .62f : .55f)*Multiplier;
            Lamp->SetIntensity(Circuit.Full[I]);
        }
    }

    void FHomeControls::Power48(bool Lost)
    {
        if(!Scene || (!Lost && !Scene->Outage48)) return;
        Scene->Outage48=Lost;
        if(Lost)
        {
            for(auto& Circuit:Scene->Circuits) Circuit.Set(false);
            Scene->SetBedroomWash53(false);
            for(auto* Shade:Scene->LivingShades)
                if(Shade) Shade->SetScalarParameterValue(TEXT("Emission"),0.f);
        }
        else Scene->Apply(Choices);
    }

    void FHomeControls::Update(const FInWorldTime& Time,bool ReducedMotion)
    {
        if(!Scene) return;
        if(Scene->BenchPresent!=bHasBench)
        {
            Scene->BenchPresent=bHasBench;
            Scene->Circuits[4].Set(!Scene->Outage48 && bHasBench && (Choices&(1u<<4))==0);
        }
        Scene->Now=Time;
        Scene->ReflectedSky(Time);
        Scene->StillTV=ReducedMotion;
        Scene->Panel.Update(ReducedMotion,Time);
        if(Scene->Channel==3) Scene->AnimateFeature();
        else if(Scene->Channel==1 || (Scene->Channel==2 && !Scene->Panel.ShowingRadar()))
        {
            const double Progress=FMath::Fmod(Time.Seconds,LocalNews::StorySeconds)/LocalNews::StorySeconds;
            Scene->SegmentBar->SetRelativeLocationAndRotation({48.*(Progress-1.),0.,0.},FRotator::ZeroRotator);
            Scene->SegmentBar->SetRelativeScale3D(FVector(FMath::Max(.001,Progress),1.,1.));
            if(Scene->NewsImage && Scene->NewsImage->WasRecentlyRendered(.3f) &&
               (Scene->LastSegment!=LocalNews::Slot(Time.Seconds) ||
                Scene->LastWeatherDay!=Time.Day || Scene->LastWeatherHour!=FMath::FloorToInt(Time.Hour))) Scene->Bulletin();
        }
        const int32 Minutes=FMath::FloorToInt(Time.Hour*60.+1.e-8);
        if(Scene->Channel==1 && Scene->LastVoice47>=83 &&
           Minutes==Scene->LastMinute && Scene->LastBeat47!=Scene->Beat54(Time.Seconds,Scene->LastVoice47))
            Scene->Bulletin();
        if(Minutes!=Scene->LastMinute)
        {
            Scene->LastMinute=Minutes;
            if(Scene->Channel==1 || (Scene->Channel==2 && !Scene->Panel.ShowingRadar())) Scene->Bulletin();
            Scene->Hour->SetRelativeLocationAndRotation(Interior::Clock,FRotator(0.,0.,-.5*(Minutes%720)));
            Scene->Minute->SetRelativeLocationAndRotation(Interior::Clock,FRotator(0.,0.,-6.*(Minutes%60)));
        }
        if(Time.Day!=Scene->LastDay)
        {
            if(Scene->LastDay<1 || (Scene->LastDay-1)/DaysPerWeek!=(Time.Day-1)/DaysPerWeek)
            {
                Scene->WeekLabel->SetText(FText::FromString(FString::Printf(TEXT("WEEK %d OF %d"),
                    Time.SeasonWeek(),WeeksPerSeason)));
                const int32 FirstDate=Time.SeasonDay()-Time.WeekdayIndex();
                for(int32 I=0;I<DaysPerWeek;++I)
                    Scene->WeekDates[I]->SetText(FText::FromString(FString::FromInt(FirstDate+I)));
            }
            Scene->LastDay=Time.Day;
            Scene->Date->SetText(FText::FromString(Time.CalendarDate()));
            Scene->Marker->SetRelativeLocation(Interior::Calendar+FVector(0.,14.4-4.8*Time.WeekdayIndex(),0.));
        }
    }

    bool FHomeControls::Interact(FVector Eye,FVector Aim,bool Pressed,FString& Prompt,FString& Status,
                                 bool& AdvanceHour,bool& AdvanceDay)
    {
        using namespace Interior;
        if(!Scene || Decorating() || Eye.X>7.) return false;
        const bool Front=Eye.Y<214.;
        const bool Back=Eye.Y>226.;
        const auto OnWall=[&](FVector Target,double HalfWidth,double HalfHeight,bool SideWall=false)
        {
            // Entry wall and bedroom divider both face +Y.
            const double Dot=SideWall ? -Aim.X : -Aim.Y;
            if(Dot<=.1) return false;
            const double Dist=SideWall ? Eye.X-Target.X : Eye.Y-Target.Y;
            const double Range=Dist/Dot;
            if(Range<=0. || Range>205.) return false;
            const FVector Offset=Eye+Aim*Range-Target;
            return FMath::Abs(SideWall ? Offset.Y : Offset.X)<HalfWidth && FMath::Abs(Offset.Z)<HalfHeight;
        };
        const auto At=[&](FVector Target,double Radius,double Reach)
        {
            const FVector To=Target-Eye;
            const double Range=To|Aim;
            return Range>0. && Range<=Reach && (To-Range*Aim).SizeSquared()<Radius*Radius;
        };
        if(!Front && !Back) return false;
        const bool ClockHit=Front && OnWall(Clock,21.,21.,true);
        const bool PageHit=Front && OnWall(Calendar,21.,26.,true);
        const bool BedHit=Back && Aim.Z<-.18 && [&]()
        {
            const double Range=(50.-Eye.Z)/Aim.Z;
            const FVector Hit=Eye+Range*Aim;
            return Range>0. && Range<=222. && Hit.X>=-429. && Hit.X<=-349. && Hit.Y>=349. && Hit.Y<=543.;
        }();
        if(ClockHit || PageHit || BedHit)
        {
            Prompt=ClockHit ? TEXT("Advance one hour") : BedHit ? TEXT("Sleep until 08:00 tomorrow") :
                TEXT("Turn to tomorrow   /   08:00");
            Status=Scene->Now.CalendarDate()+TEXT("   /   ")+Scene->Now.ClockText()+
                TEXT("     Tests and deliveries keep running");
            if(Pressed)
            {
                AdvanceHour=ClockHit;
                AdvanceDay=!ClockHit;
            }
            return true;
        }

        int32 Light=INDEX_NONE;
        if(Front && (OnWall(Switches[0],11.,14.) || At({-197.,0.,249.},25.,204.))) Light=0;
        else if(Back && (OnWall(Switches[1],11.,14.) || At({-194.,461.,278.},22.,204.))) Light=1;
        else if(MoveInReady(4) && Front && At(Lamps[0],20.,190.)) Light=2;
        else if(MoveInReady(4) && Back && At(Lamps[1],19.,190.)) Light=3;
        else if(bHasBench && (BayPose().Y>220. ? Back : Front) && At(BayPoint(Lamps[2]),16.,184.)) Light=4;
        if(Light!=INDEX_NONE)
        {
            constexpr const TCHAR* Names[]={TEXT("living room light"),TEXT("bedroom light"),
                TEXT("reading lamp"),TEXT("bedside lamp"),TEXT("work lamp")};
            const uint16 Mask=uint16(1<<Light);
            if(Pressed) { Choices^=Mask; Scene->Apply(Choices); }
            Prompt=FString(Choices&Mask ? TEXT("Switch on ") : TEXT("Switch off "))+Names[Light];
            return true;
        }
        if(AimTV(Eye,Aim))
        {
            if(Pressed) NextChannel();
            Prompt=Scene->Channel==0 ? TEXT("Turn on TV") :
                Scene->Channel==1 ? TEXT("Switch to weather") :
                Scene->Channel==2 ? TEXT("Switch to Chip Lab") :
                Scene->Channel==3 ? TEXT("Switch to Quick Five") : Scene->Channel>=5 ? AfterHours::FPanel::Title(Scene->Channel+1) : TEXT("Turn off TV");
            if(Scene->Channel) Status=Scene->Channel==4 ? TEXT("Quick Five    /    Play from the sofa") : TVTitle();
            return true;
        }
        return false;
    }
}
