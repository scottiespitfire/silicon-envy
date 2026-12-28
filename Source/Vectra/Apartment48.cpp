#include "Apartment48.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Texture.h"

namespace Vectra
{
    namespace
    {
        void Inscription48(AActor* Owner,USceneComponent* Parent,FVector Point,const FString& Copy,
            float Size,FColor Color,float Yaw=180.f)
        {
            auto* T=NewObject<UTextRenderComponent>(Owner);
            T->SetupAttachment(Parent);
            T->SetMobility(EComponentMobility::Movable);
            T->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            T->SetCanEverAffectNavigation(false);
            T->SetCastShadow(false);
            T->SetRelativeLocationAndRotation(Point,FRotator(0.,Yaw,0.));
            T->SetHorizontalAlignment(EHTA_Center);
            T->SetVerticalAlignment(EVRTA_TextCenter);
            T->SetTextRenderColor(Color);
            T->SetText(FText::FromString(Copy));
            T->SetWorldSize(Size);
            T->RegisterComponent();
        }
    }

    void FApartment48::Reset()
    {
        Courier.Clear();
        Hall.Reset();
        if(Gallery.IsValid() && !Gallery->GetWorld()->bIsTearingDown) Gallery->Destroy();
        Gallery.Reset(); Photo.Reset(); WorkLight.Reset(); SideBox.Reset(); Shade.Reset(); Transit.Reset();
        Open=Manual=Peek=Brownout=Init=Collected=Arrived=false;
        LastDoorSound=LastMenuStep=-1.;
        Outbound=false; LastGear=0; Page=Step=Profile=ReviewChapter=-1; Focus=0; PullAt=-10.; Yaw=0.; Departure=-20.; Previous=ReviewAt=-1.;
        Label.Reset(); Notice.Reset(); PreviousLife={};
    }

    void FApartment48::Landing(AActor* Room,UStaticMesh* Cube,UStaticMesh* Disc,UMaterialInterface* Surface)
    {
        if(Hall.Active()) return;
        Hall.Begin(Room,Cube,Disc,Surface);
        if(!Hall.Active()) return;
        Hall.Keyring.Show(false);
        AActor* Floor=Hall.Landing.Get();
        const KitchenGeometry::FBuilder B{Floor,Surface,nullptr};
        auto* Oak=B.Finish({.28f,.126f,.054f},.52f);
        Oak->SetScalarParameterValue(TEXT("Grain"),.75f);
        auto* Brass=B.Finish({.57f,.34f,.15f},.33f,.78f);
        auto* Iron=B.Finish({.014f,.022f,.025f},.48f);
        auto* Paper=B.Finish({.84f,.79f,.64f},.83f);
        auto* Blue=B.Finish({.053f,.14f,.16f},.68f);
        // Interior panel, peephole and handles share the exterior leaf.
        for(double H:{56.,162.})
        {
            B.Part(Hall.Door,Cube,Oak,{63.,5.42,H},{96.,1.1,81.});
            for(double S:{-1.,1.})
                B.Part(Hall.Door,Cube,Oak,{63.+46.*S,6.3,H},{1.4,.8,81.});
        }
        for(double H:{95.,117.,154.})
        {
            const double X=H==154. ? 63. : 119.;
            const double Size=H==154. ? 3.5 : 8.;
            B.Part(Hall.Door,Disc,Brass,{X,6.6,H},{Size,Size,3.},{0.,0.,90.});
            B.Part(Hall.Door,Disc,Iron,{X,8.15,H},{Size*.58,Size*.58,.4},{0.,0.,90.});
        }
        B.Part(Hall.Door,Cube,Brass,{119.,10.,95.},{2.8,6.,2.8});
        B.Part(Hall.Door,Cube,Brass,{113.,13.,95.},{14.,2.6,2.8});
        B.Part(Floor->GetRootComponent(),Cube,Blue,{-220.,-500.,145.},{105.,1.6,29.});
        Inscription48(Floor,Floor->GetRootComponent(),{-220.,-498.9,149.},TEXT("CHERRY HILL"),7.5f,FColor(245,222,169),90.f);
        Inscription48(Floor,Floor->GetRootComponent(),{-220.,-498.9,139.},TEXT("3B    /    PARCEL COLLECTION"),3.7f,FColor::White,90.f);
        // Continue the mailroom wainscot around the return wall, with a
        // numbered bank of mail slots and a small residents' noticeboard.
        auto* Wall=Floor->GetRootComponent();
        B.Part(Wall,Cube,Blue,{-190.,-501.3,41.},{499.,2.8,82.});
        B.Part(Wall,Cube,Oak,{-190.,-498.8,84.},{499.,5.,4.});
        B.Part(Wall,Cube,Iron,{-190.,-497.8,5.},{499.,5.,10.});
        for(int I=0;I<17;++I) B.Part(Wall,Cube,Blue,{-430.+I*30.,-499.3,43.},{2.5,2.6,72.});
        B.Part(Wall,Cube,Oak,{-357.,-497.,132.},{107.,8.,79.});
        for(int I=0;I<6;++I)
        {
            const FVector Slot(-382.+(I%2)*50.,-492.,108.+(I/2)*24.);
            B.Part(Wall,Cube,Blue,Slot,{48.,2.,22.5});
            B.Part(Wall,Cube,Iron,Slot+FVector(0.,1.2,3.),{36.,1.4,4.});
            B.Part(Wall,Cube,Brass,Slot+FVector(0.,2.1,4.5),{37.,1.2,1.5});
            B.Part(Wall,Disc,Brass,Slot+FVector(16.,1.8,-5.),{3.,3.,1.5},{0.,0.,90.});
            Inscription48(Floor,Wall,Slot+FVector(-10.,1.8,-5.),FString::Printf(TEXT("%d%c"),1+I/3,TCHAR('A'+I%3)),4.f,FColor::White,90.f);
        }
        B.Part(Wall,Cube,Oak,{-95.,-497.,141.},{92.,7.,86.});
        B.Part(Wall,Cube,Iron,{-95.,-493.,141.},{87.,1.,81.});
        Inscription48(Floor,Wall,{-95.,-492.,172.},TEXT("RESIDENTS"),6.f,FColor(228,202,150),90.f);
        for(int I=0;I<3;++I)
        {
            const FVector Pin(-120.+I*25.,-491.4,I==1 ? 126. : 143.);
            B.Part(Wall,Cube,I==2 ? Blue : Paper,Pin,{23.,.32,31.},{I ? -4. : 6.,0.,0.});
            B.Part(Wall,Disc,Brass,Pin+FVector(0.,1.,13.),{1.7,1.7,.9},{0.,0.,90.});
            for(int Line=0;Line<4;++Line)
                B.Part(Wall,Cube,I==2 ? Paper : Iron,Pin+FVector(0.,.33,6.-Line*3.6),{Line==3 ? 8. : 16.,.27,Line ? .45 : 1.6});
        }
        // A separate, slim repair sleeve fits beside a full-size shipping carton.
        auto* Sleeve=B.Group({-181.,-277.,4.6});
        B.Part(Sleeve,Cube,Blue,{0.,0.,0.},{27.,22.,7.1});
        B.Part(Sleeve,Cube,Iron,{0.,0.,2.1},{27.3,22.3,.55});
        B.Part(Sleeve,Cube,Paper,{0.,0.,3.62},{19.,8.,.14});
        for(int I=0;I<10;++I) B.Part(Sleeve,Cube,Iron,{-7.+I*.73,1.,3.74},{I%3 ? .29 : .54,3.,.14});
        B.Part(Sleeve,Cube,Brass,{5.,0.,3.76},{4.,5.,.25});
        Sleeve->SetVisibility(false,true);
        SideBox=Sleeve;
        // Inbound parcel in transit, before the purchase enters stock.
        auto* Mailer=B.Group({0.,0.,0.});
        auto* Kraft=B.Finish({.36f,.203f,.106f},.85f);
        B.Part(Mailer,Cube,Kraft,{0.,0.,0.},{22.4,39.1,10.2});
        B.Part(Mailer,Cube,Oak,{0.,0.,0.},{22.6,4.,10.42});
        B.Part(Mailer,Cube,Paper,{0.,7.,5.27},{10.,14.,.17});
        for(int I=0;I<10;++I) B.Part(Mailer,Cube,Iron,{1.,3.+I*.76,5.39},{3.,I%3 ? .23 : .49,.09});
        Mailer->SetVisibility(false,true);
        Transit=Mailer;
        auto* Shadow=B.Group({-219.,-214.,.17});
        B.Part(Shadow,Disc,B.Finish({.046f,.025f,.015f},.98f),{0.,0.,0.},{42.,12.,.09});
        Shadow->SetVisibility(false,true);
        Shade=Shadow;
    }

    void FApartment48::Exhibit(AActor* Room,UStaticMesh* Cube,UStaticMesh* Disc,UMaterialInterface* Surface,
        const FLiving48& Life,const FString& Maker,const FString& Model,const FString& Job,
        UTexture* Image,int Fans,int Score)
    {
        if(Gallery.IsValid()) Gallery->Destroy();
        Photo.Reset(); WorkLight.Reset();
        auto* Art=Room->GetWorld()->SpawnActor<AActor>();
        if(!Art) return;
        Gallery=Art;
        auto* Root=NewObject<USceneComponent>(Art);
        Art->SetRootComponent(Root);
        Root->SetMobility(EComponentMobility::Movable);
        Root->RegisterComponent();
        Art->SetActorTransform(Room->GetActorTransform());
        const KitchenGeometry::FBuilder B{Art,Surface,nullptr};
        auto* Dark=B.Finish({.012f,.019f,.021f},.38f,.24f);
        auto* Case=B.Finish({.073f,.092f,.105f},.39f,.63f);
        auto* Rail=B.Finish({.27f,.123f,.053f},.6f);
        Rail->SetScalarParameterValue(TEXT("Grain"),1.f);
        auto* Paper=B.Finish({.83f,.77f,.605f},.92f);
        auto* Copper=B.Finish({.64f,.35f,.11f},.34f,.84f);
        auto* Pine=B.Finish({.023f,.115f,.073f},.55f,.21f);
        auto* Lime=B.Finish({.35f,.66f,.047f},.45f,0.f,1.3f);
        const FColor Ink(31,44,46),Ivory(244,227,197);
        auto Board=[&](USceneComponent* Parent,FVector Center,bool Bare)
        {
            B.Part(Parent,Cube,Pine,Center,{.65,23.,10.});
            B.Part(Parent,Cube,Copper,Center+FVector(0.,-1.,-5.4),{.41,13.,1.1});
            B.Part(Parent,Cube,Case,Center+FVector(0.,11.5,0.),{2.2,.4,12.});
            if(Bare)
            {
                B.Part(Parent,Cube,Case,Center+FVector(-.4,0.,0.),{.65,5.,5.});
                for(int I=0;I<6;++I) B.Part(Parent,Cube,Dark,Center+FVector(-.45,(I/3 ? -5. : 5.),(I%3-1)*2.4),{.58,2.5,1.65});
                return;
            }
            B.Part(Parent,Cube,Dark,Center+FVector(-1.3,0.,0.),{1.7,22.,9.7});
            for(int I=0;I<Fans;++I)
            {
                const double D=FMath::Min(8.7,21./Fans);
                const FVector Hub=Center+FVector(-2.3,(I-.5*(Fans-1))*D,0.);
                B.Part(Parent,Disc,Case,Hub,{D,D,.52},{90.,0.,0.});
                for(int J=0;J<5;++J)
                {
                    const FRotator Angle(0.,0.,J*72.);
                    B.Part(Parent,Cube,Dark,Hub+Angle.RotateVector({-.34,D*.23,0.}),{.27,D*.38,D*.16},FRotator(0.,0.,J*72.+24.));
                }
                B.Part(Parent,Disc,Copper,Hub+FVector(-.54,0.,0.),{2.,2.,.4},{90.,0.,0.});
            }
        };
        if(Life.Exhibit)
        {
            // The first-sale certificate sits at Z=169. Use the clear band
            // below it, or the second mount left of the pencil studies.
            auto* Frame=B.Group(Life.Exhibit==1 ? FVector(59.,508.,129.) : FVector(59.,350.,151.));
            B.Part(Frame,Cube,Rail,{0.,0.,0.},{1.55,57.,33.});
            B.Part(Frame,Cube,Dark,{-1.,0.,0.},{.7,55.5,31.5});
            B.Part(Frame,Cube,Paper,{-1.5,14.,0.},{.21,24.,26.});
            B.Part(Frame,Disc,Copper,{-1.98,14.,11.9},{1.3,1.3,.72},{90.,0.,0.});
            const auto Slip=[&](double Z,const FString& S,float H)
            {Inscription48(Art,Frame,{-1.76,14.,Z},S,H,Ink);};
            Slip(8.,Life.Piece ? TEXT("CUSTOMER BUILD") : TEXT("WORK ORDER"),2.35f);
            Slip(3.9,Maker.Left(21),1.84f);
            Slip(.3,Model.Left(20),2.25f);
            Slip(-4.,Job,1.84f);
            Slip(-8.6,Score ? FString::Printf(TEXT("RELAY   %d"),Score) : TEXT("AWAITING TEST"),2.11f);
            if(Life.Piece) Board(Frame,{-2.4,-12.6,-5.},false);
            if(Image && Life.Piece)
            {
                auto* Sheet=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Opaque.Widget3DPassThrough_Opaque"));
                auto* Card=NewObject<UProceduralMeshComponent>(Art);
                Card->SetupAttachment(Frame);
                Card->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Card->SetCastShadow(false);
                // This mount faces -X. Screen right is +Y, opposite the living room prints.
                const TArray<FVector> Corners={{-1.6,-23.,14.},{-1.6,-2.,14.},{-1.6,-2.,2.2},{-1.6,-23.,2.2}};
                TArray<FVector> N; N.Init(-FVector::ForwardVector,4);
                Card->CreateMeshSection(0,Corners,{0,2,1,0,3,2},N,{{0.,0.},{1.,0.},{1.,1.},{0.,1.}},TArray<FColor>(),TArray<FProcMeshTangent>(),false);
                if(Sheet)
                {
                    auto* Mat=UMaterialInstanceDynamic::Create(Sheet,Card);
                    Mat->SetVectorParameterValue(TEXT("BackColor"),FLinearColor::Black);
                    Mat->SetTextureParameterValue(TEXT("SlateUI"),Image);
                    Mat->SetVectorParameterValue(TEXT("TintColorAndOpacity"),FLinearColor::White);
                    Card->SetMaterial(0,Mat); Photo=Mat;
                }
                Card->RegisterComponent();
            }
            if(!Life.Piece)
            {
                Inscription48(Art,Frame,{-1.7,-12.,6.},TEXT("3B   /   WORKS"),2.74f,Ivory);
                for(int I=0;I<9;++I) B.Part(Frame,Cube,I%3 ? Case : Copper,{-1.64,-21.+2.*I,-2.},{.4,1.,2.+(I*3)%7});
            }
            if(Life.Repairs)
            {
                B.Part(Frame,Cube,Pine,{-1.9,-23.,-13.},{.62,4.,2.3});
                Inscription48(Art,Frame,{-1.9,-10.,-13.},FString::Printf(TEXT("%02d   /   BACK IN SERVICE"),Life.Repairs),1.38f,Ivory);
            }
        }
        // Pins follow the selected frame. The top rail is reserved for earned cups.
        if(Life.Exhibit && Life.Trophies)
        {
            auto* Stand=B.Group({59.,508.,196.});
            B.Part(Stand,Cube,Rail,{-4.5,0.,0.},{10.,59.,1.7});
            B.Part(Stand,Cube,Case,{-9.6,0.,0.},{.6,58.,1.1});
            constexpr const TCHAR* Seasons[]={TEXT("SPRING"),TEXT("SUMMER"),TEXT("AUTUMN"),TEXT("WINTER")};
            auto* Gold=B.Finish({.74f,.46f,.09f},.27f,.83f);
            for(int I=0;I<4;++I)
            {
                if(!(Life.Trophies&(1<<I))) continue;
                const FVector P(-5.,-21.+I*14.,.85);
                B.Part(Stand,Cube,Dark,P+FVector(0.,0.,1.9),{6.4,11.,3.8});
                Inscription48(Art,Stand,P+FVector(-3.3,0.,1.9),Seasons[I],1.7f,Ivory);
                B.Part(Stand,Disc,Gold,P+FVector(0.,0.,4.15),{5.4,5.4,.7});
                B.Part(Stand,Disc,Gold,P+FVector(0.,0.,6.),{1.5,1.5,3.5});
                for(int J=0;J<4;++J)
                {
                    const double D=3.6+1.1*J;
                    B.Part(Stand,Disc,Gold,P+FVector(0.,0.,8.+J*1.15),{D,D,1.2});
                }
                B.Part(Stand,Disc,Dark,P+FVector(0.,0.,12.07),{5.9,5.9,.10});
                for(double Sign:{-1.,1.})
                {
                    B.Part(Stand,Cube,Gold,P+FVector(0.,Sign*4.,11.),{.57,2.5,.62});
                    B.Part(Stand,Cube,Gold,P+FVector(0.,Sign*4.,9.4),{.59,.61,4.2},{0.,0.,-Sign*34.});
                }
            }
            B.Part(Stand,Cube,Dark,{-1.,0.,-4.3},{1.,51.,5.5});
            Inscription48(Art,Stand,{-1.61,0.,-4.3},FString::Printf(TEXT("RELAY    /    %d %s    /    %d vs %d"),
                Life.Wins,Life.Wins==1 ? TEXT("WIN") : TEXT("WINS"),Life.LastScore,Life.LastTarget),2.12f,Ivory);
        }
        if(Life.Exhibit && Life.Repairs)
        {
            // Correspondence lives above the bench. Returning customers leave
            // a signed card when their preferred test profile has earned trust.
            static const TCHAR* Notes[]={TEXT("Silent again!"),TEXT("Smooth at last"),TEXT("Back in print")};
            static const TCHAR* Signatures[]={TEXT("June   /   3A"),TEXT("Drew   /   3C"),TEXT("Luis   /   Photo")};
            for(int I=0;I<3;++I)
            {
                if(!Life.Trust[I]) continue;
                auto* Note=B.Group({59.,451.+I*10.6,181.+(I==1 ? 3. : 0.)});
                B.Part(Note,Cube,Paper,{0.,0.,0.},{.21,9.8,12.},{0.,0.,I==1 ? 3. : -4.});
                B.Part(Note,Disc,Copper,{-.36,0.,4.9},{1.1,1.1,.65},{90.,0.,0.});
                Inscription48(Art,Note,{-.18,0.,1.},Life.Trust[I]>=2 ? Notes[I] : TEXT("Thank you!"),1.21f,Ink);
                Inscription48(Art,Note,{-.18,0.,-2.4},Signatures[I],1.15f,Ink);
            }
        }
        if((Life.Stage>=FLiving48::Intake && Life.Stage<=FLiving48::Verified) || Life.Stage==FLiving48::Salvage)
        {
            auto* Rack=B.Group({59.,413.,185.});
            B.Part(Rack,Cube,Dark,{0.,0.,0.},{1.5,42.,17.});
            Board(Rack,{-1.72,7.,0.},(Life.Stage>=FLiving48::Open && Life.Stage<=FLiving48::Tested) || Life.Stage==FLiving48::Salvage);
            Inscription48(Art,Rack,{-1.35,-12.,2.},Life.Lot==4 ? TEXT("SERVICE") : TEXT("RESALE"),2.3f,Ivory);
            Inscription48(Art,Rack,{-1.35,-12.,-2.},FString::Printf(TEXT("BAY  %02d"),Life.Lot),1.93f,Ivory);
        }
        const int Kit=Life.Style();
        if(Kit&FLiving48::Battery)
        {
            B.Part(Root,Cube,Case,{56.,479.,102.},{7.,16.,13.});
            for(int I=0;I<4;++I) B.Part(Root,Cube,Lime,{52.4,475.+I*2.6,105.},{.34,1.6,1.});
            Inscription48(Art,Root,{52.3,479.,100.},TEXT("LINE  /  UPS"),1.74f,Ivory);
        }
        if(Kit&FLiving48::Lamp)
        {
            B.Part(Root,Cube,Case,{55.,423.,209.},{9.,85.,2.1});
            B.Part(Root,Cube,Paper,{54.,423.,207.7},{6.,82.,.64});
            auto* Light=NewObject<UPointLightComponent>(Art);
            Light->SetupAttachment(Root);
            Light->SetMobility(EComponentMobility::Movable);
            Light->SetRelativeLocation({33.,423.,199.});
            Light->SetCastShadows(false);
            Light->bUseInverseSquaredFalloff=false;
            Light->SetLightColor({1.f,.86f,.70f});
            Light->SetAttenuationRadius(154.f);
            Light->SetIntensity(1.75f);
            Light->RegisterComponent(); WorkLight=Light;
        }
        if(Kit&FLiving48::Coffee)
        {
            // Wall-mounted bean canisters above the drinks fridge.
            B.Part(Root,Cube,Rail,{-91.,207.,138.},{38.,15.,1.2});
            for(double X:{-100.,-83.})
            {
                B.Part(Root,Disc,X< -90. ? Dark : Pine,{X,207.,145.},{12.,12.,13.});
                B.Part(Root,Disc,Copper,{X,207.,152.},{12.4,12.4,1.3});
                Inscription48(Art,Root,{X,200.7,145.},X< -90. ? TEXT("NIGHT") : TEXT("DAWN"),1.75f,Ivory,-90.f);
            }
        }
        if(Kit&FLiving48::Textile)
        {
            auto* Fabric=B.Finish({.073f,.182f,.182f},.92f);
            Fabric->SetScalarParameterValue(TEXT("Fabric"),1.f);
            Fabric->SetScalarParameterValue(TEXT("Detail"),.96f);
            B.Part(Root,Cube,Rail,{56.,348.,207.},{5.,47.,1.6});
            for(int I=0;I<12;++I)
            {
                const double H=22.+(I%4)*2.;
                B.Part(Root,Cube,I==2 || I==9 ? Paper : Fabric,{56.,327.65+I*3.7,206.-H*.5},{1.4,3.65,H});
            }
        }
    }
}
