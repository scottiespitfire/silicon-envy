// Included at file scope by GarageFittings44. Geometry lives on the garage
// actor. No component, ticking object or material is retained across visits.
namespace Vectra::GarageArt45
{
    using GarageFurniture44::FBatch;
    using GarageFurniture44::Legend;
    enum class EFinish { Ink,Steel,Ivory,Glove,Honey,Kraft,Green,Light,Blue,Skin,Hair,Red,Cotton,HairLight,Cheek,Iris,Count };
    enum class ERole { Fixed,Head,RightArm,LeftArm,Driver,Probe,Jig,Slider,Nozzle,Oven,Test,
        Dispatch,Pick,Assembly,Ready,Tested,Transit,Delivered,Idle,Progress,Stock,Lot,Pack,
        Body,RightLeg,LeftLeg,CarryKit,PassSeal,Mug,Ticket,Complete,RightSleeve,LeftSleeve,Mouth };
    struct FParts
    {
        FBatch Batches[int(EFinish::Count)];
        FBatch& operator[](EFinish F) {return Batches[int(F)];}
    };

    // Group by moving part first and finish second. A single component owns
    // all sections of each joint, so there are no per-frame vertex uploads.
    struct FMeshes
    {
        AActor* Garage;
        KitchenGeometry::FBuilder B;
        UMaterialInstanceDynamic* Materials[int(EFinish::Count)]{};
        FMeshes(AActor* Owner,UMaterialInterface* Paint):Garage(Owner),B{Owner,Paint,nullptr} {}
        UMaterialInstanceDynamic* Material(EFinish Finish)
        {
            auto*& Mat=Materials[int(Finish)];
            if(Mat) return Mat;
            switch(Finish)
            {
                case EFinish::Steel: Mat=B.Finish({.397f,.439f,.466f},.32f,.77f); break;
                case EFinish::Ivory: Mat=B.Finish({.828f,.802f,.707f},.51f); break;
                case EFinish::Glove: Mat=B.Finish({.019f,.151f,.176f},.64f); break;
                case EFinish::Honey: Mat=B.Finish({.84f,.375f,.038f},.42f,.11f); break;
                case EFinish::Kraft: Mat=B.Finish({.458f,.261f,.123f},.76f); break;
                case EFinish::Green: Mat=B.Finish({.427f,.84f,.102f},.34f,0.f,1.63f); break;
                case EFinish::Light: Mat=B.Finish({.93f,.422f,.076f},.34f,0.f,1.8f); break;
                case EFinish::Cotton: Mat=B.Finish({.47f,.268f,.142f},.72f); break;
                case EFinish::Blue: Mat=B.Finish({.091f,.154f,.342f},.72f); break;
                case EFinish::Skin: Mat=B.Finish({.57f,.226f,.116f},.58f); break;
                case EFinish::Hair: Mat=B.Finish({.034f,.018f,.024f},.77f); break;
                case EFinish::HairLight: Mat=B.Finish({.062f,.033f,.041f},.69f); break;
                case EFinish::Cheek: Mat=B.Finish({.47f,.157f,.088f},.63f); break;
                case EFinish::Iris: Mat=B.Finish({.162f,.072f,.027f},.25f); break;
                case EFinish::Red: Mat=B.Finish({.721f,.082f,.031f},.46f); break;
                default: Mat=B.Finish({.023f,.034f,.042f},.58f,.11f); break;
            }
            Mat->SetScalarParameterValue(TEXT("Detail"),Finish==EFinish::Kraft ? .37f : .10f);
            if(Finish==EFinish::Blue || Finish==EFinish::Cotton)
            {
                Mat->SetScalarParameterValue(TEXT("Fabric"),.79f);
                Mat->SetScalarParameterValue(TEXT("Detail"),.36f);
            }
            if(Finish==EFinish::Hair || Finish==EFinish::HairLight ||
               Finish==EFinish::Skin || Finish==EFinish::Cheek)
            {
                const bool IsHair=Finish==EFinish::Hair || Finish==EFinish::HairLight;
                Mat->SetScalarParameterValue(TEXT("SurfaceSlot"),IsHair ? 9.f : 11.f);
                Mat->SetScalarParameterValue(TEXT("Detail"),IsHair ? .52f : .26f);
            }
            return Mat;
        }
        void Mount(FParts& Pieces45,ERole Role,const TCHAR* Label,int Slot=0,USceneComponent* Cart=nullptr)
        {
            auto* Mesh=NewObject<UProceduralMeshComponent>(Garage);
            B.Configure(Mesh,Cart ? Cart : Garage->GetRootComponent(),Material(EFinish::Ink));
            Mesh->SetVisibleInRayTracing(false);
            const bool Sleeve=Role==ERole::RightSleeve || Role==ERole::LeftSleeve;
            Mesh->SetCastShadow(Sleeve || Role==ERole::Body || Role==ERole::Head ||
                Role==ERole::LeftLeg || Role==ERole::RightLeg);
            Mesh->ComponentTags.Add(FName(TEXT("GarageMotion45"),1+int(Role)));
            Mesh->ComponentTags.Add(Label);
            if(!Cart) Mesh->ComponentTags.Add(TEXT("GarageFittings44"));
            if(Role==ERole::Stock || Role==ERole::Lot || Role==ERole::Pack ||
               Role==ERole::Ticket || Role==ERole::Complete)
                Mesh->ComponentTags.Add(FName(TEXT("Shelf45"),1+Slot));
            int32 Section=0;
            for(int Index=0;Index<int(EFinish::Count);++Index)
            {
                const FBatch& Shape=Pieces45.Batches[Index];
                if(Shape.Points.IsEmpty()) continue;
                Mesh->CreateMeshSection(Section,Shape.Points,Shape.Indices,Shape.Normals,Shape.UV,
                    TArray<FColor>(),Shape.Tangents,false);
                Mesh->SetMaterial(Section++,Material(EFinish(Index)));
            }
            Mesh->SetVisibility(Sleeve || Role==ERole::Mouth || Role==ERole::Fixed || Role==ERole::Head || Role==ERole::RightArm ||
                Role==ERole::LeftArm || Role==ERole::Body || Role==ERole::LeftLeg ||
                Role==ERole::RightLeg || Role==ERole::Mug || Role==ERole::Slider || Role==ERole::Nozzle);
            Mesh->RegisterComponent();
        }

        // A two-tier parts trolley, entirely inside the 85 x 53 cm footprint.
        // The root belongs to the property, not to a particular equipment set.
        void Trolley()
        {
            for(USceneComponent* Child:Garage->GetRootComponent()->GetAttachChildren())
                if(IsValid(Child) && Child->ComponentHasTag(TEXT("GarageStock45"))) return;
            auto* Cart=B.Group({150.,306.,0.});
            Cart->ComponentTags.Add(TEXT("GarageStock45"));
            FParts Body;
            auto& Steel=Body[EFinish::Steel];
            auto& Rubber=Body[EFinish::Ink];
            auto& Paint=Body[EFinish::Glove];
            for(double X:{-38.,38.}) for(double Y:{-22.,22.})
            {
                Steel.Block({X,Y,49.},{3.,3.,83.});
                Steel.Block({X,Y,9.3},{6.,6.,1.5});
                for(double S:{-1.,1.}) Steel.Block({X,Y+S*2.1,6.5},{3.6,.73,5.4});
                Rubber.Tube({{X,Y-1.7,4.3},{X,Y+1.7,4.3}},4.22,FVector::UpVector,14);
                Steel.Tube({{X,Y-2.7,4.3},{X,Y+2.7,4.3}},1.3,FVector::UpVector,10);
            }
            for(double Z:{20.,66.})
            {
                Paint.Housing({0.,0.,Z-1.4},{84.,52.,2.8},1.6);
                Rubber.Block({0.,0.,Z+.1},{74.,47.,.2});
                Paint.Block({0.,24.6,Z+4.},{81.,2.,8.});
                for(double X:{-41.,41.}) Paint.Block({X,0.,Z+2.8},{1.2,50.,5.6});
                for(double X:{-32.,32.}) Body[EFinish::Honey].Block({X,-26.,Z-1.4},{7.5,.23,1.8});
            }
            for(double X:{-38.,38.})
                Rubber.Tube({{X,-23.,90.},{X,23.,90.}},1.74,FVector::UpVector,12);
            Steel.Block({0.,-25.,63.5},{36.,2.,8.});
            Rubber.Block({0.,-26.08,63.5},{34.,.2,6.9});
            Legend(Body[EFinish::Ivory],{0.,-26.22,63.5},-FVector::ForwardVector,4.8,"KITS");
            Mount(Body,ERole::Fixed,TEXT("GarageCartFrame45"),0,Cart);
            // Four boxes per shelf, two side by side and two high. Barcode,
            // printed picking tab and packing tape are part of their own kit.
            for(int I=0;I<8;++I)
            {
                FParts Kit;
                const FVector P(I%2 ? 17.8 : -17.8,-.4,66.2-46.*(I/4)+11.3*((I/2)%2));
                Kit[EFinish::Kraft].Housing(P+FVector(0,0,5.55),{34.,40.,11.1},.35);
                auto& Band=Kit[EFinish::Ivory];
                Band.Block(P+FVector(0.,0.,11.18),{4.,39.9,.16});
                Band.Block(P+FVector(0.,-20.,8.3),{4.,.15,5.8});
                Band.Block(P+FVector(8.9,-20.05,5.4),{11.6,.21,6.3});
                Band.Block(P+FVector(-10.3,-20.07,5.3),{4.3,.18,4.3});
                auto& Ink=Kit[EFinish::Ink];
                for(int K=0;K<11;++K) Ink.Block(P+FVector(4.5+K*.86,-20.19,5.9),{K%3 ? .25 : .59,.12,3.});
                Ink.Block(P+FVector(8.8,-20.19,3.58),{9.1,.12,.45});
                Ink.Block(P+FVector(-10.3,-20.2,5.3),{2.2,.11,2.2});
                Mount(Kit,ERole::Stock,TEXT("KitBox45"),I,Cart);
            }
        }

        void Technician()
        {
            FParts Board,Driver,Probe;
            const FVector P(145.,-319.,83.56);
            Board[EFinish::Glove].Block(P,{30.,12.,.24});
            Board[EFinish::Steel].Block(P+FVector(0,0,.42),{5.4,5.4,.67});
            for(double S:{-1.,1.})
            {
                for(int I=0;I<4;++I)
                    Board[EFinish::Ink].Block(P+FVector(S*5.2,-4.+I*2.6,.31),{2.4,1.85,.47});
                for(double X:{7.,9.7})
                    Board[EFinish::Honey].Revolve(P+FVector(X*S,X<8. ? 1.74 : .75,0),
                        {{.74,.12},{.74,.35},{.24,.35},{0.,.18}},10);
            }
            Mount(Board,ERole::Jig,TEXT("SamBoard45"));
            // The grip stays between the palms. A passed board gets its green
            // inspection tab only on the return trip from qualification.
            FParts Kit,Seal;
            Kit[EFinish::Glove].Housing({145.,-317.,103.},{31.,20.,4.},.8);
            Kit[EFinish::Ivory].Block({145.,-317.,105.06},{10.,6.,.12});
            for(int I=0;I<11;++I)
                Kit[EFinish::Ink].Block({141.4+I*.72,-317.,105.16},{I%3 ? .18 : .38,3.5,.12});
            Seal[EFinish::Green].Block({155.,-311.,103.3},{6.,3.,.44});
            Mount(Kit,ERole::CarryKit,TEXT("SamKit48"));
            Mount(Seal,ERole::PassSeal,TEXT("SamPass48"));
            // Tools are local to the bit tip. Position follows the actual palm
            // and the bit stays perpendicular to the fixture during contact.
            Driver[EFinish::Steel].Revolve(FVector::ZeroVector,{{.18,0.},{.22,4.2},{.97,4.8},{.97,6.}},12);
            Driver[EFinish::Ink].Revolve(FVector::ZeroVector,{{1.,5.8},{1.65,6.8},{1.61,16.4},{1.88,17.2},{1.88,21.1},{0.,21.2}},16);
            Driver[EFinish::Honey].Revolve(FVector::ZeroVector,{{1.88,16.7},{2.,17.4},{2.,21.4},{1.78,21.7},{0.,21.7}},16);
            Driver[EFinish::Ivory].Revolve(FVector::ZeroVector,{{1.67,6.9},{1.67,7.7}},16);
            Driver[EFinish::Ink].Block({1.94,0.,19.3},{.18,.72,3.});
            Mount(Driver,ERole::Driver,TEXT("SamDriver45"));
            Probe[EFinish::Steel].Revolve(FVector::ZeroVector,{{.08,0.},{.23,2.3},{.24,5.8}},9);
            Probe[EFinish::Red].Revolve(FVector::ZeroVector,{{.24,5.5},{.92,6.2},{1.46,6.3},{1.46,6.9},{.88,7.2},{.88,18.5},{.56,19.2},{0.,19.2}},12);
            Probe[EFinish::Ink].Revolve(FVector::ZeroVector,{{.92,15.2},{.92,17.7}},12);
            Probe[EFinish::Green].Revolve(FVector::ZeroVector,{{.9,17.8},{.9,18.4}},12);
            Mount(Probe,ERole::Probe,TEXT("SamProbe45"));
        }
        void Build(int Mask,bool Hired);
    };

    inline void FMeshes::Build(int Mask,bool Hired)
    {
        Trolley();
        if(Hired) Technician();
        const FVector X=FVector::ForwardVector,Y=FVector::RightVector,Z=FVector::UpVector;
        FParts Cup;
        Cup[EFinish::Ivory].Revolve(FVector::ZeroVector,
            {{3.3,0.},{4.3,.8},{4.5,9.6},{4.4,10.},{3.98,10.},{3.98,8.4},{.03,8.4}},20);
        Cup[EFinish::Ink].PadFace(Z*8.54,3.98,20);
        Cup[EFinish::Ivory].Tube({{4.,0.,8.},{6.5,0.,8.},{7.,0.,6.},{6.,0.,3.},{4.,0.,2.}},.67,Y,8);
        Mount(Cup,ERole::Mug,TEXT("SamCoffee48"));

        // Paid kits stay on the movable trolley. Allocated sleeves move to
        // the intake rack on the left tool cabinet, right beside the jig.
        const FVector Intake(66.,-285.,71.72);
        FParts Rack;
        auto& Frame=Rack[EFinish::Ink];
        Frame.Housing(Intake+Z*.85,{44.,30.,1.7},.8);
        for(double Side:{-1.,1.})
        {
            Frame.Block(Intake+X*(Side*21.)+Z*19.,{2.,30.,38.});
            for(int I=0;I<8;++I)
                Rack[EFinish::Steel].Block(Intake+X*(Side*18.7)+Z*(1.92+4.32*I),{4.,29.,.44});
        }
        Frame.Block(Intake+Z*38.,{44.,30.,1.3});
        Legend(Rack[EFinish::Ivory],Intake+Y*15.12+Z*37.9,X,1.02,"INTAKE");
        Mount(Rack,ERole::Fixed,TEXT("GarageRack45"));
        for(int I=0;I<8;++I)
        {
            const FVector P=Intake+Z*(2.14+I*4.32);
            FParts Case;
            Case[EFinish::Glove].Housing(P+Z*1.72,{38.,29.,3.44},.83);
            Case[EFinish::Ink].Block(P+Y*14.56+Z*1.07,{35.,.17,.51});
            Case[EFinish::Ivory].Block(P+Y*14.65+Z*2.+X*10.,{11.,.2,1.78});
            Case[EFinish::Ivory].Block(P+Y*14.65+Z*2.-X*13.,{4.1,.2,1.78});
            Mount(Case,ERole::Lot,TEXT("GarageLot45"),I);
        }
        // The scales hold only a tested, unshipped parcel. Pack height
        // increases with the real lot, allowing eight cards in a double row.
        for(int I=0;I<FLine45::BuyerCount;++I)
        {
            FParts Parcel;
            const double H=12.+5.*I,W=38.+I*3.6;
            const FVector P(2.,286.,95.6),Lid=P+Z*(H+.08);
            Parcel[EFinish::Kraft].Housing(P+Z*(H*.5),{W,32.,H},.47);
            Parcel[EFinish::Honey].Block(Lid,{W,5.1,.16});
            Parcel[EFinish::Ink].Line(Lid-X*(W*.5)+Z*.13,Lid+X*(W*.5)+Z*.13,.18);
            for(double S:{-1.,1.})
                Parcel[EFinish::Honey].Block(Lid+X*(S*W*.5)-Z*3.5,{.24,5.1,7.});
            const FVector Label=P-Y*16.1+Z*(H*.52);
            Parcel[EFinish::Ivory].Block(Label,{15.,.2,9.});
            for(int K=0;K<17;++K)
                Parcel[EFinish::Ink].Block(Label+FVector(-5.8+.73*K,-.15,1.4),{K%3 ? .23 : .52,.16,4.5});
            for(double H2:{-2.,-3.4}) Parcel[EFinish::Ink].Block(Label+FVector(0.,-.15,H2),{12.,.16,.47});
            Mount(Parcel,ERole::Pack,TEXT("GarageParcel45"),I);
        }
        if(Mask&4)
        {
            FParts Head,Bit;
            Head[EFinish::Ink].Housing({412.,-102.,127.},{13.,19.,25.},1.5);
            Head[EFinish::Ivory].Housing({405.,-102.,127.},{3.,18.,24.},1.26);
            Head[EFinish::Steel].Block({412.,-102.,140.},{4.,6.,3.});
            Head[EFinish::Honey].Block({403.38,-102.,126.},{.43,13.,3.1});
            Bit[EFinish::Steel].Revolve({417.2,-102.,0.},{{.45,103.},{1.6,107.},{1.6,110.},{3.4,111.},{3.4,119.}},16);
            Mount(Head,ERole::Slider,TEXT("Placer45"));
            Mount(Bit,ERole::Nozzle,TEXT("PlacerVacuum45"));
        }
        if(Mask&1)
        {
            FParts Oven;
            for(int K=0;K<5;++K)
                Oven[EFinish::Light].Block({386.39,-231.,102.92+K*1.94},{.13,55.,.88});
            Mount(Oven,ERole::Oven,TEXT("ReflowHeat45"));
        }
        if(Mask&2)
        {
            FParts Ready,Testing;
            for(int K=0;K<4;++K)
            {
                Testing[EFinish::Light].Block({402.35,192.,103.7+K*14.7},{.37,9.,.96});
                Ready[EFinish::Green].Block({402.35,192.,103.7+K*14.7},{.37,9.,1.4});
            }
            Mount(Testing,ERole::Test,TEXT("TestChannels45"));
            Mount(Ready,ERole::Dispatch,TEXT("Qualified45"));
        }
        // A shop-floor annunciator over the two stations. Words distinguish
        // every state even with reduced motion or poor color discrimination.
        FParts Rail;
        Rail[EFinish::Ink].Housing({400.,0.,203.},{12.,168.,34.},2.);
        for(double S:{-1.,1.})
        {
            Rail[EFinish::Steel].Block({401.,S*49.,184.},{4.,5.,11.});
            Rail[EFinish::Honey].Block({393.83,S*77.,203.},{.55,3.,25.});
        }
        Rail[EFinish::Steel].Block({393.91,0.,192.},{.28,122.,1.3});
        Mount(Rail,ERole::Fixed,TEXT("LinePanel45"));
        const auto LegendPlate=[&](ERole Role,const char* Copy,EFinish Tint){
            FParts Words;
            Legend(Words[Tint],{393.67,0.,205.},Y,14.,Copy);
            Mount(Words,Role,TEXT("LineState45"));
        };
        LegendPlate(ERole::Idle,"IDLE",EFinish::Ivory);
        LegendPlate(ERole::Pick,"KITS READY",EFinish::Light);
        LegendPlate(ERole::Assembly,"ASSEMBLY",EFinish::Light);
        LegendPlate(ERole::Ready,"TEST NEXT",EFinish::Ivory);
        LegendPlate(ERole::Tested,"SHIP NOW",EFinish::Green);
        LegendPlate(ERole::Transit,"IN TRANSIT",EFinish::Ivory);
        LegendPlate(ERole::Delivered,"COLLECT",EFinish::Green);
        FParts TestWord,Progress;
        Legend(TestWord[EFinish::Light],{393.67,0.,205.},Y,14.,"TESTING");
        Mount(TestWord,ERole::Test,TEXT("LineState45"));
        Progress[EFinish::Green].Block({393.5,61.,192.},{.39,122.,1.88});
        Mount(Progress,ERole::Progress,TEXT("LineProgress45"));
    }
}

namespace Vectra
{
    inline void UpdateGarageArt45(AActor* Garage,UMaterialInterface* Paint,const FLine45& Line,
                                  double Now,bool Hired,bool ReducedMotion,const FGarageLife48::FPose& Sam)
    {
        using GarageArt45::ERole;
        if(!IsValid(Garage) || !Garage->GetRootComponent() || !Paint) return;
        const int Stage=Line.Stage(Now),Quantity=FLine45::Qty(Line.Active);
        const bool Assemble=Stage==FLine45::Assembling,Test=Stage==FLine45::Testing;
        const bool Working=Hired && Line.Auto && (Assemble || Test);
        const bool Placing=Assemble && (Line.Tools&4);
        const double Duration=Assemble ? Line.AssemblySeconds() : Test ? Line.TestSeconds() : Line.ShipSeconds();
        const double Done=Duration>0. ? FMath::Clamp(1.-Line.Left(Now)/Duration,0.,1.) : 0.;
        const double Age=(Assemble || Test) ? Done*Duration : 0.;
        // Match UpdateFloorMix45's contact interval. During the middle half
        // of each cycle the driver rises, crosses to the other pad and seats.
        const double Cycle=ReducedMotion ? 0. : Age/(Test ? 1.44 : Placing ? .86 : 1.36);
        const double Phase=Cycle-FMath::FloorToDouble(Cycle);
        const double Lift=FMath::Square(FMath::Max(0.,-FMath::Cos(Phase*2.*UE_DOUBLE_PI)));
        const double Wave=ReducedMotion ? 0. : FMath::Sin(Now*1.38);
        const double Shift=FMath::Clamp(1.42*FMath::Cos(UE_DOUBLE_PI*Cycle),-1.,1.);
        const auto About=[](FVector Pivot,FRotator Angle){
            const auto Rotation=Angle.Quaternion();
            return FTransform(Rotation,Pivot-Rotation.RotateVector(Pivot));
        };
        using ETask48=FGarageLife48::ETask;
        using ELoad48=FGarageLife48::ELoad;
        const auto TravelFromBench=[](double X,double Y,double Yaw){
            const FQuat Q=FRotator(0.,Yaw+90.,0.).Quaternion();
            return FTransform(Q,FVector(X,Y,0.)-Q.RotateVector({145.,-282.,0.}));
        };
        const auto Travel=TravelFromBench(Sam.X,Sam.Y,Sam.Yaw);
        const bool AtJig=Working && !Sam.Yielding &&
            (Sam.Task==ETask48::Assemble || Sam.Task==ETask48::Qualify);
        const bool AtTester=Test && !ReducedMotion;
        const auto Rig=TravelFromBench(FGarageLife48::Tester.X,FGarageLife48::Tester.Y,0.);
        const bool Holding=Sam.Load!=ELoad48::Empty;
        const bool MovingBoard=Sam.Load==ELoad48::Board || Sam.Load==ELoad48::Passed;
        const bool Picking=Sam.Task==ETask48::Pick && !Sam.Yielding;
        const bool BreakTime=Sam.Task==ETask48::Coffee && !Sam.Yielding;
        // The two brass inserts on SamBoard45 are 2.7 cm apart with a .99 cm
        // offset. Break contact before traversing. Seat over the new insert
        // before the audible click, even if a slow frame skips the lift.
        const double CycleIndex=FMath::FloorToDouble(Cycle);
        const double StartPad=FMath::Fmod(CycleIndex,2.)<1. ? 1. : 0.;
        const auto PadAt=[StartPad](double T){
            return FMath::Lerp(StartPad,1.-StartPad,FMath::SmoothStep(.34,.66,T));
        };
        const double Pad=PadAt(Phase);
        const double Rise=FMath::SmoothStep(.23,.45,Phase)*(1.-FMath::SmoothStep(.55,.77,Phase));
        const double TipZ=83.89+(AtTester ? 7.16 : 0.);
        const FVector Tip(152.+2.7*Pad,-317.26-.99*Pad,TipZ+Rise*(Test ? 2.35 : 4.45));
        const double Torque=Test ? 0. : (1.-Rise)*FMath::Sin(Phase*2.*UE_DOUBLE_PI);
        // Set the mug down below the chin for a reply, keeping the
        // supporting hand and the mug on the same analytic pose.
        const double Sip=BreakTime ? FMath::SmoothStep(0.,1.,Sam.Reach)*(1.-.55*Sam.Talking) : 0.;
        const bool Walking=Sam.AlongX!=0. || Sam.AlongY!=0.;
        const double Sway=ReducedMotion ? 0. : Walking ? -.96*Sam.Lift : .39*FMath::Sin(Now*.76);
        const double Breath=ReducedMotion ? 0. : .19*Wave;
        const double StepUp=Walking ? .78*Sam.Lift*Sam.Lift : 0.;
        // Rotate the shirt about the belt, keeping the hips over the stance.
        // Move the eyes first. The shoulders follow instead of snapping with
        // each change of pad. Glance already includes the conversation fade.
        const auto Torso=About({145.,-282.,86.},FRotator(-Sway,
            AtJig ? 2.7+1.4*Pad : Sam.Glance*.26+Sam.Stride*3.3,
            AtJig ? -5.3+Rise : Picking ? -4.2 : -1.1+1.4*Sip))*
            FTransform(FVector(.36*Sway,0.,Breath+StepUp));
        const double LookAhead=PadAt(Phase+.085);
        // Sam looks up between contacts. Keep the tool hand solved to the
        // original jig target even when the owner is standing behind Sam.
        const double Free53=AtJig ? .36+.64*Rise : 1.;
        const double Look53=Sam.Attention*Free53;
        const double Jaw54=ReducedMotion ? 0. : FMath::Clamp(Sam.Mouth,0.,1.);
        const auto Head=About({145.,-282.95,136.94},FRotator(.8*Sway,
            AtJig ? (17.+5.3*LookAhead)*(1.-Look53)+Sam.Glance*Free53 : Sam.Yielding ? 0. : Holding || Picking ? 5. :
                Walking ? 4. : 8.+.74*Sam.Glance+3.6*Wave,
            (AtJig ? -14.+3.4*Rise+29.*Look53 : BreakTime ? 6.+26.*Sip :
                Picking ? -5. : Holding ? 14. : 23.+1.6*Wave)-.78*Jaw54))*Torso;
        const FVector LoadOffset(.5*Sway,Picking ? -2.5*(1.-Sam.Reach) : 0.,
            StepUp+Breath-(Picking ? 5.*(1.-Sam.Reach) : Sam.Task==ETask48::Stage ? 4.*Sam.Reach : 0.));
        const FVector TableLocal(155.,-319.,76.);
        const auto SipTurn=FRotator(0.,0.,13.*FMath::SmoothStep(.75,1.,Sip)).Quaternion();
        const auto CoffeeBase=FMath::Lerp(TableLocal,FVector(145.,-298.8,127.5),Sip)
            +FVector(0.,-5.5,3.5)*(4.*Sip*(1.-Sip));

        // The eight source joints are already separate meshes. Solve each
        // arm analytically in stance space. Both bones retain their imported
        // lengths, with one elbow shared by the sleeve and glove transforms.
        struct FArmPose51 { FTransform Sleeve,Glove; };
        const auto SolveArm=[&](double Side){
            const bool Active=Side>0.;
            const FVector Shoulder(145.+Side*16.804,-282.,118.875);
            const FVector Elbow(145.+Side*16.91,-289.12,95.28);
            const FVector Palm(145.+Side*13.35,-318.25,88.5);
            const FVector Pivot=Torso.TransformPosition(Shoulder);
            FVector Goal;
            double Twist=0.;
            if(AtJig)
            {
                Goal=Active ? Tip+FVector(0.,0.,12.4-.24*FMath::Abs(Torque)) :
                    FVector(128.1,-316.3,88.81+(AtTester ? 7.16 : 0.));
                Twist=Active ? 10.*Torque : -4.;
            }
            else if(Holding || Picking)
            {
                Goal=FVector(145.+Side*(MovingBoard ? 15. : 15.5),-317.,103.)+LoadOffset;
            }
            else if(BreakTime && Active)
            {
                Goal=CoffeeBase+SipTurn.RotateVector({6.45,0.,5.55});
                Twist=-9.*Sip;
            }
            else
            {
                // Relax near the trouser seams while walking. Keep both
                // gloves above the bench edge in the neutral station pose.
                const FVector Resting(145.+Side*19.,-313.+Side*Wave,93.+Breath);
                const FVector Swing(145.+Side*23.,-289.-Side*Sam.Stride*14.,
                    70.+5.*Sam.Stride*Sam.Stride+StepUp);
                Goal=FMath::Lerp(Resting,Swing,FMath::Clamp(FMath::Abs(Sam.Stride)+FMath::Abs(Sam.Lift),0.,1.));
            }
            const double Upper=(Elbow-Shoulder).Size(),Lower=(Palm-Elbow).Size();
            const FVector Axis=(Goal-Pivot).GetSafeNormal();
            const double Span=FMath::Clamp((Goal-Pivot).Size(),FMath::Abs(Upper-Lower)+.01,Upper+Lower-.01);
            const double Along=(Upper*Upper-Lower*Lower+Span*Span)/(2.*Span);
            const FVector Pole(Side*9.,10.,-24.);
            const FVector Direction=(Pole-Axis*(Axis|Pole)).GetSafeNormal();
            const FVector Joint=Pivot+Axis*Along+Direction*FMath::Sqrt(FMath::Max(0.,Upper*Upper-Along*Along));
            const FVector Wrist=(Pivot+Axis*Span-Joint).GetSafeNormal();
            const FQuat UpperTurn=FQuat::FindBetweenNormals((Elbow-Shoulder).GetSafeNormal(),(Joint-Pivot).GetSafeNormal());
            const FQuat HandTurn=FQuat(Wrist,FMath::DegreesToRadians(Twist))*
                FQuat::FindBetweenNormals((Palm-Elbow).GetSafeNormal(),Wrist);
            return FArmPose51{FTransform(UpperTurn,Pivot-UpperTurn.RotateVector(Shoulder)),
                FTransform(HandTurn,Joint-HandTurn.RotateVector(Elbow))};
        };
        const auto Right=Hired ? SolveArm(1.) : FArmPose51{};
        const auto Support=Hired ? SolveArm(-1.) : FArmPose51{};
        const auto Leg=[&](double Side){
            const auto Hip=About({145.+Side*9.,-282.,82.},FRotator(0.,0.,Side*Sam.Stride*20.));
            // The shoes in Cast3 have different forward offsets. Keep the
            // lowest point of each toe or heel above the slab during a step.
            const double Front=Side>0. ? 12.25 : 19.26,Back=Side>0. ? 13.29 : 6.07;
            const auto Toe=Hip.TransformPosition({145.,-282.-Front,0.});
            const auto Heel=Hip.TransformPosition({145.,-282.+Back,0.});
            const double Raise=FMath::Max(0.,Side*Sam.Lift)*4.-FMath::Min(Toe.Z,Heel.Z);
            return Hip*FTransform(FVector(0.,0.,Raise))*Travel;
        };
        const auto Tool=FTransform(FRotator(0.,78.*Torque,0.),Tip)*Travel;
        // Rotate the tool onto the side of its handle while Sam is away.
        // Both bit tips are local origins, with the handle along local +Z.
        const FTransform Parked(FRotator(-90.,90.,0.),AtTester ? FVector(389.,118.,91.84) :
            FVector(172.,-331.,84.38));
        const auto Package=FTransform(LoadOffset)*Travel;
        const auto Carried=FTransform(FVector(0.,2.,19.44))*Package;
        const auto Fixture=AtTester ? FTransform(FVector(0.,0.,7.16))*Rig : FTransform::Identity;
        const auto Coffee=BreakTime ? FTransform(SipTurn,CoffeeBase)*Travel :
            FTransform(FVector(-232.,-272.,76.));
        const double Rail=Placing && !ReducedMotion ? 14.*Shift : 0.;
        const double Feed=Placing ? 2.94*(1.-Lift) : 0.;
        const auto SetVisible=[](USceneComponent* Part,bool On){
            if(Part->IsVisible()!=On) Part->SetVisibility(On);
        };
        const auto Pose=[](USceneComponent* Part,const FTransform& Requested){
            if(!Part->GetRelativeTransform().Equals(Requested,.00001))
                Part->SetRelativeTransform(Requested);
        };
        static const FName MotionTag(TEXT("GarageMotion45")),SlotTag(TEXT("Shelf45"));
        static const FName FanTag(TEXT("GarageFan45")),CartTag(TEXT("GarageStock45"));
        // Only visit existing scene children. Updating a load or moving a
        // trolley cannot allocate replacement geometry or reset its position.
        for(USceneComponent* Part:Garage->GetRootComponent()->GetAttachChildren())
        {
            if(!IsValid(Part)) continue;
            if(Part->ComponentHasTag(CartTag))
            {
                for(USceneComponent* Box:Part->GetAttachChildren())
                {
                    if(!IsValid(Box) || Box->ComponentTags.Num()<3) continue;
                    const auto& Shelf=Box->ComponentTags.Last();
                    if(Shelf.GetComparisonIndex()==SlotTag.GetComparisonIndex())
                        SetVisible(Box,Shelf.GetNumber()<=int(Line.Stock));
                }
                continue;
            }
            if(Part->ComponentHasTag(FanTag))
            {
                Pose(Part,ReducedMotion ? FTransform::Identity :
                    About({463.,0.,253.},FRotator(0.,0.,FMath::Fmod(Now*133.,360.))));
                continue;
            }
            const auto& Tags=Part->ComponentTags;
            if(Tags.IsEmpty() || Tags[0].GetComparisonIndex()!=MotionTag.GetComparisonIndex()) continue;
            const ERole Role=ERole(Tags[0].GetNumber()-1);
            switch(Role)
            {
                case ERole::Body: Pose(Part,Torso*Travel); break;
                case ERole::RightSleeve: Pose(Part,Right.Sleeve*Travel); break;
                case ERole::LeftSleeve: Pose(Part,Support.Sleeve*Travel); break;
                case ERole::Head: Pose(Part,Head*Travel); break;
                case ERole::Mouth:
                {
                    // Existing curved lip and dark interior are baked around the
                    // upper lip. Open the lower edge in local space. Upper teeth
                    // stay on the head. No mesh rebuild or per-frame upload.
                    static const FName Legacy54(TEXT("SamMouthLegacy54"));
                    const double Top54=Part->ComponentHasTag(Legacy54) ? 130.84 : 131.64;
                    const double Lift54=.39*Jaw54;
                    const FTransform Lips54(FQuat::Identity,{.02*Jaw54,.12*Jaw54,-Top54*Lift54},
                        {1.,1.,1.+Lift54});
                    Pose(Part,Lips54*Head*Travel);
                    break;
                }
                case ERole::RightArm: Pose(Part,Right.Glove*Travel); break;
                case ERole::LeftArm: Pose(Part,Support.Glove*Travel); break;
                case ERole::LeftLeg: Pose(Part,Leg(-1.)); break;
                case ERole::RightLeg: Pose(Part,Leg(1.)); break;
                case ERole::Mug: Pose(Part,Coffee); break;
                case ERole::CarryKit:
                    if(Holding) Pose(Part,Package);
                    SetVisible(Part,Sam.Load==ELoad48::Kit);
                    break;
                case ERole::PassSeal:
                    if(MovingBoard) Pose(Part,Package);
                    SetVisible(Part,Sam.Load==ELoad48::Passed);
                    break;
                case ERole::Driver:
                case ERole::Probe:
                    if(Working) Pose(Part,AtJig ? Tool : Parked);
                    SetVisible(Part,Working && (Role==ERole::Probe ? Test : Assemble));
                    break;
                case ERole::Jig:
                    if(Working) Pose(Part,MovingBoard ? Carried : Fixture);
                    SetVisible(Part,Working && (MovingBoard || Sam.Task==ETask48::Assemble || Sam.Task==ETask48::Qualify));
                    break;
                case ERole::Ticket: SetVisible(Part,Line.Active+1==Tags.Last().GetNumber()); break;
                case ERole::Complete:
                    SetVisible(Part,Line.Rounds==FLine45::MaxRounds || (Line.Done&FLine45::Qty(Tags.Last().GetNumber()-1))!=0);
                    break;
                case ERole::Slider: Pose(Part,FTransform(FVector(0.,Rail,0.))); break;
                case ERole::Nozzle: Pose(Part,FTransform(FVector(0.,Rail,-Feed))); break;
                case ERole::Oven: SetVisible(Part,Assemble && (Line.Tools&1)); break;
                case ERole::Test: SetVisible(Part,Test); break;
                case ERole::Dispatch:
                case ERole::Tested: SetVisible(Part,Stage==FLine45::Tested); break;
                case ERole::Assembly: SetVisible(Part,Assemble); break;
                case ERole::Ready: SetVisible(Part,Stage==FLine45::Built); break;
                case ERole::Pick: SetVisible(Part,Stage==FLine45::Ready); break;
                case ERole::Transit: SetVisible(Part,Stage==FLine45::Shipping); break;
                case ERole::Delivered: SetVisible(Part,Stage==FLine45::Delivered); break;
                case ERole::Idle: SetVisible(Part,Stage==FLine45::Idle); break;
                case ERole::Stock:
                case ERole::Fixed: break;
                case ERole::Lot:
                    SetVisible(Part,Stage>=FLine45::Ready && Stage<=FLine45::Testing &&
                        Tags.Last().GetNumber()<=Quantity-int(Working && (Holding ||
                            Sam.Task==ETask48::Assemble || Sam.Task==ETask48::Qualify)));
                    break;
                case ERole::Pack:
                    SetVisible(Part,Stage==FLine45::Tested && Tags.Last().GetNumber()==Line.Active+1);
                    break;
                case ERole::Progress:
                {
                    const bool Running=Assemble || Test || Stage==FLine45::Shipping;
                    SetVisible(Part,Running && Done>.001);
                    if(Running)
                    {
                        const double Fill=ReducedMotion ? FMath::FloorToDouble(Done*10.)*.1 : Done;
                        Pose(Part,FTransform(FQuat::Identity,{0.,-61.,0.},{1.,FMath::Max(.001,Fill),1.}));
                    }
                    break;
                }
            }
        }
    }
}
