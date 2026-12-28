// File-scope include. All positions are centimetres from the garage floor.
// The movement controller owns the five work zones. The visit actor owns
// every mesh, including the technician, and hides or unloads them together.
#include "GPUHardware.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"
#include "GarageLife48.h"
#include "CompanySimulation.h"
#include "Sam54.h"

namespace Vectra::GarageFurniture44
{
    using FBatch=VectraHardware::FMetalwork;

    // Small printed equipment legends. Coalesce contiguous pixels into
    // flat strips, so all text shares the enamel batch and the scene lights.
    inline void Legend(FBatch& Ink,FVector Center,FVector Across,double Height,const char* Text)
    {
        constexpr char Alphabet[]=" ACEFHIKLMNOPQRSTUWYBDGJVXZ0123456789-.&";
        constexpr uint8 Rows[][7]={
            {0,0,0,0,0,0,0}, {14,17,17,31,17,17,17}, {15,16,16,16,16,16,15},
            {31,16,16,30,16,16,31}, {31,16,16,30,16,16,16}, {17,17,17,31,17,17,17},
            {31,4,4,4,4,4,31}, {17,18,20,24,20,18,17}, {16,16,16,16,16,16,31},
            {17,27,21,21,17,17,17}, {17,25,25,21,19,19,17}, {14,17,17,17,17,17,14},
            {30,17,17,30,16,16,16}, {14,17,17,17,21,18,13}, {30,17,17,30,20,18,17},
            {15,16,16,14,1,1,30}, {31,4,4,4,4,4,4}, {17,17,17,17,17,17,14},
            {17,17,17,21,21,21,10}, {17,17,10,4,4,4,4},
            {30,17,17,30,17,17,30}, {30,17,17,17,17,17,30}, {14,17,16,23,17,17,14},
            {7,2,2,2,2,18,12}, {17,17,17,17,17,10,4}, {17,17,10,4,10,17,17}, {31,1,2,4,8,16,31},
            {14,17,19,21,25,17,14}, {4,12,4,4,4,4,14}, {14,17,1,2,4,8,31}, {30,1,1,14,1,1,30},
            {2,6,10,18,31,2,2}, {31,16,16,30,1,1,30}, {14,16,16,30,17,17,14}, {31,1,2,4,8,8,8},
            {14,17,17,14,17,17,14}, {14,17,17,15,1,1,14}, {0,0,0,31,0,0,0}, {0,0,0,0,0,6,6},
            {12,18,18,12,21,18,13}
        };
        static_assert(UE_ARRAY_COUNT(Alphabet)==1+UE_ARRAY_COUNT(Rows));
        const int32 Count=FCStringAnsi::Strlen(Text);
        const FVector Right=Across*(Height/7.),Down=FVector::DownVector*(Height/7.);
        const FVector Corner=Center-Right*(3.*Count-.5)-Down*3.5;
        for(int32 I=0;I<Count;++I)
        {
            int32 Glyph=0;
            const char Letter=Text[I]>='a' && Text[I]<='z' ? char(Text[I]-'a'+'A') : Text[I];
            while(Alphabet[Glyph] && Alphabet[Glyph]!=Letter) ++Glyph;
            if(!Alphabet[Glyph]) continue;
            for(int32 R=0;R<7;++R)
            {
                int32 Start=-1;
                for(int32 C=0;C<=5;++C)
                {
                    if(C<5 && (Rows[Glyph][R]&(16>>C)))
                    {
                        if(Start<0) Start=C;
                        continue;
                    }
                    if(Start<0) continue;
                    const FVector A=Corner+Right*(6*I+Start)+Down*R,B=A+Right*(C-Start);
                    Ink.Face(A,B,B+Down,A+Down);
                    Start=-1;
                }
            }
        }
    }

}

#include "GarageArt45.inl"

namespace Vectra::GarageFurniture44
{
    // Keep the eight shipped joints independent of the furniture. The same
    // meshes, elbow pivots and work pose travel between all four handoffs.
    inline bool Technician(GarageArt45::FMeshes& Art)
    {
        TArray<uint8> Data;
        const bool Older54=!FFileHelper::LoadFileToArray(Data,*(FPaths::ProjectContentDir()/TEXT("Founders/Sam50.sev")));
        if(Older54 && !FFileHelper::LoadFileToArray(Data,*(FPaths::ProjectContentDir()/TEXT("Founders/Cast3.sev"))))
            return false;
        FMemoryReader Stream(Data);
        uint32 Magic=0,Sections=0;
        float Height=0.f,Build=0.f;
        Stream<<Magic<<Height<<Build<<Sections;
        if(Stream.IsError() || Magic!=0x31564553u || !(Height>.9f && Height<1.1f && Build>.8f && Build<1.2f) ||
           Sections==0 || Sections>128) return false;
        FTransform Joints[8];
        for(auto& JointPose:Joints) JointPose=FTransform::Identity;
        const auto Pivot=[](FVector Point,FRotator Angles)
        {
            const FQuat Q=Angles.Quaternion();
            return FTransform(Q,Point-Q.RotateVector(Point));
        };
        Joints[1]=Pivot({1.,0.,144.},FRotator(-31.,-6.,1.));
        for(int32 Arm : {2,4})
        {
            const double Side=Arm==2 ? 1. : -1.;
            Joints[Arm]=Pivot({0.,19.*Build*Side,125.},FRotator(19.,0.,11.*Side));
            Joints[Arm+1]=Pivot({-1.,24.43*Build*Side,99.6},FRotator(43.,0.,0.))*Joints[Arm];
        }
        const FTransform Station(FRotator(0.,-90.,0.),FVector(145.,-282.,0.),FVector(Height));
        GarageArt45::FParts Pieces[8],Lips54;
        bool HasMouth54=false;
        for(uint32 I=0;I<Sections;++I)
        {
            uint8 Joint=0,Kind=0,R=0,G=0,B=0;
            uint32 N=0,M=0;
            Stream<<Joint<<Kind<<R<<G<<B<<N<<M;
            if(Stream.IsError() || Joint>=8 || Kind>5 || N==0 || N>65535 || M==0 || M%3 || M>500000 ||
                Stream.TotalSize()-Stream.Tell()<9*N+2*M) return false;
            const bool Gloved=Kind==2 && (Joint==3 || Joint==5);
            using GarageArt45::EFinish;
            const EFinish Colour=Gloved ? EFinish::Glove :
                Kind==3 ? (R>=61 ? EFinish::HairLight : EFinish::Hair) :
                Kind==4 ? (R>180 ? EFinish::Ivory : R>80 ? EFinish::Iris : EFinish::Ink) :
                Kind==2 ? (R<128 ? EFinish::Hair : R<199 ? EFinish::Cheek : EFinish::Skin) :
                Kind==1 ? EFinish::Honey : R>220 ? EFinish::Ivory : Kind==5 || R<50 ? EFinish::Ink :
                B>R ? EFinish::Blue : EFinish::Cotton;
            // Both installed meshes carry independent curves for the dark
            // interior and lower lip. Leave all other skin on the head.
            const bool Jaw54=Joint==1 && Kind==2 &&
                ((R==85 && G==41 && B==48) || (R==185 && G==102 && B==81));
            HasMouth54|=Jaw54;
            FBatch& Mesh=Jaw54 ? Lips54[Colour] : Pieces[Joint][Colour];
            const FTransform Pose=Joints[Joint]*Station;
            const int32 First=Mesh.Points.Num();
            for(uint32 V=0;V<N;++V)
            {
                int16 X=0,Y=0,Z=0;
                int8 Nx=0,Ny=0,Nz=0;
                Stream<<X<<Y<<Z<<Nx<<Ny<<Nz;
                const FVector P=Pose.TransformPosition({.01*X,.01*Y,.01*Z});
                const FVector Normal=Pose.TransformVectorNoScale(FVector(Nx,Ny,Nz)).GetSafeNormal(1.e-6,FVector::UpVector);
                Mesh.Points.Add(P);
                Mesh.Normals.Add(Normal);
                const FVector Axis=FMath::Abs(Normal.Z)<.98 ? FVector::UpVector : FVector::ForwardVector;
                Mesh.Tangents.Emplace((Axis^Normal).GetSafeNormal(),false);
                // Lay the fibres down the bob, independent of head motion.
                if(Kind==3) Mesh.UV.Emplace(.00058*Z,.00094*(Y+.51*X));
                else Mesh.UV.Emplace(.0004*Y,.0004*Z);
                // Seed a few tapered highlights directly from Cast3's scalp
                // normals. They stay attached to the head through every pose.
                if(Joint==1 && Kind==3 && (R==53 || R==56) && V%17==0 && Normal.Z>-.6)
                {
                    const FVector Down=Pose.TransformVectorNoScale(FVector::DownVector);
                    const FVector Strand=(Down-Normal*(Down|Normal)).GetSafeNormal();
                    if(!Strand.IsNearlyZero())
                    {
                        const FVector Side=(Normal^Strand)*.045;
                        const FVector Tip=P+Strand*(1.2+.21*(V%11))+Normal*.044;
                        Pieces[1][EFinish::HairLight].Face(P-Side,Tip-Side*.22,Tip+Side*.22,P+Side);
                    }
                }
            }
            for(uint32 K=0;K<M;++K)
            {
                uint16 Index=0;
                Stream<<Index;
                if(Index>=N) return false;
                Mesh.Indices.Add(First+Index);
            }
            if(Stream.IsError()) return false;
        }
        if(Stream.Tell()!=Stream.TotalSize()) return false;
        using GarageArt45::ERole;
        Art.Mount(Pieces[0],ERole::Body,TEXT("SamBody48"));
        Art.Mount(Pieces[1],ERole::Head,TEXT("SamHead45"));
        if(HasMouth54) Art.Mount(Lips54,ERole::Mouth,Older54 ? TEXT("SamMouthLegacy54") : TEXT("SamMouth54"));
        Art.Mount(Pieces[2],ERole::RightSleeve,TEXT("SamSleeve48"));
        Art.Mount(Pieces[3],ERole::RightArm,TEXT("SamGlove45"));
        Art.Mount(Pieces[4],ERole::LeftSleeve,TEXT("SamSleeve48"));
        Art.Mount(Pieces[5],ERole::LeftArm,TEXT("SamSupport45"));
        Art.Mount(Pieces[6],ERole::LeftLeg,TEXT("SamLeft48"));
        Art.Mount(Pieces[7],ERole::RightLeg,TEXT("SamRight48"));
        return true;
    }
}

#include "GarageLife48.inl"

namespace Vectra
{
    inline void BuildGarageFittings44(AActor* Garage,UMaterialInterface* Paint,const FCompanySimulation& Sim)
    {
        if(!Garage || !Garage->GetRootComponent() || !Paint) return;
        const int EquipmentMask=Sim.InGarage43() ? int(Sim.Expansion43().Mask) : 0;
        const bool Hired=Sim.Team44().Hired!=0;
        const FName Tag(TEXT("GarageFittings44"));
        const FName State(TEXT("GarageLayout44"),1+(EquipmentMask&7)+(Hired ? 8 : 0));
        auto* Root=Garage->GetRootComponent();
        // Cache the physical sign and earned display separately from the
        // original layout tag. Never intern player-entered text as an FName.
        uint32 Mark=Sim.InGarage43() ? 1u : 0u;
        Mark=Mark*8u+Sim.ApprovedCount();
        Mark=Mark*4u+Sim.Foundry().Logo;
        Mark=Mark*8u+Sim.Brand().Stripe[Sim.Tier()];
        for(char C:Sim.Brand().Company) Mark=Mark*31u+uint8(C);
        const FName Exhibit(TEXT("GarageDisplay48"),1+int32(Mark&0x3fffffffu));
        if(Root->ComponentHasTag(State) && Root->ComponentHasTag(Exhibit)) return;
        Root->ComponentTags.RemoveAll([&](const FName& T){
            return T.GetComparisonIndex()==State.GetComparisonIndex() ||
                T.GetComparisonIndex()==Exhibit.GetComparisonIndex();
        });
        const auto Existing=Garage->GetComponentsByTag(UProceduralMeshComponent::StaticClass(),Tag);
        for(auto* Old:Existing) Old->DestroyComponent();
        GarageArt45::FMeshes Art{Garage,Paint};
        // The locked unit is genuinely vacant. Bring the equipment and
        // local lights online once the lease is signed, before the walk.
        TInlineComponentArray<UPointLightComponent*> Lamps49(Garage);
        for(auto* Light49:Lamps49) Light49->SetVisibility(Sim.InGarage43());
        if(Sim.InGarage43()) Art.Build(EquipmentMask,Hired);

        using GarageFurniture44::FBatch;
        using GarageFurniture44::Legend;
        FBatch Frame,Steel,Enamel,Rubber,ESD,Amber,White,Kraft,Display,LED;
        FBatch Stripes[6];
        GarageFurniture44::DressGarage48(Art,Sim,Stripes);
        if(!Sim.InGarage43())
        {
            Root->ComponentTags.Add(State);
            Root->ComponentTags.Add(Exhibit);
            return;
        }
        const FVector X=FVector::ForwardVector,Y=FVector::RightVector,Z=FVector::UpVector;
        const bool Reflow=(EquipmentMask&1)!=0,TestRig=(EquipmentMask&2)!=0,Placer=(EquipmentMask&4)!=0;
        const auto Pipe=[](FBatch& Batch,FVector A,FVector B,double Radius)
        {
            Batch.Tube({A,B},Radius,FMath::Abs((B-A).GetSafeNormal().Z)>.9 ?
                FVector::RightVector : FVector::UpVector,10);
        };
        // Reusable rectangular frames. W is the length along the front edge,
        // D is the depth. Tops use a recessed black undercut and levelling feet.
        const auto Bench=[&](double CX,double CY,double W,double D,double Top,bool East)
        {
            const auto Size=[&](double L,double B,double H){return East ? FVector(B,L,H) : FVector(L,B,H);};
            const auto At=[&](double L,double B,double H){return FVector(CX,CY,0.)+Size(L,B,H);};
            Enamel.Housing(At(0,0,Top-1.6),Size(W,D,3.2),1.16);
            Rubber.Block(At(0,0,Top-3.65),Size(W-1.4,D-1.4,.9));
            for(double S:{-1.,1.})
            {
                const double End=S*(W*.5-6.),Rail=S*(D*.5-6.);
                Frame.Block(At(0,Rail,Top-7.1),Size(W-12.,4.,6.));
                Frame.Block(At(End,0.,19.),Size(4.,D-12.,5.));
                for(double T:{-1.,1.})
                {
                    const auto P=At(End,T*(D*.5-6.),0.);
                    Frame.Block(P+Z*((Top-8.8)*.5+4.7),{5.,5.,Top-8.8});
                    Rubber.Block(P+Z*1.1,{6.6,6.6,2.2});
                    Steel.Revolve(P,{{1.85,2.2},{1.85,2.9},{1.35,3.1},{1.35,5.5}},10);
                }
            }
        };
        const auto Cart=[&](double CX,double CY,double Width,double Depth,double Top,bool East)
        {
            const FVector Front=East ? -X : Y,Right=East ? Y : X,Base(CX,CY,0.);
            const auto Size=[&](double W,double D,double H){return East ? FVector(D,W,H) : FVector(W,D,H);};
            Frame.Block(Base+Z*((Top+8.)*.5),Size(Width,Depth,Top-8.));
            for(double S:{-1.,1.}) for(double T:{-1.,1.})
            {
                const FVector Wheel=Base+Right*(S*(Width*.5-5.))+Front*(T*(Depth*.5-5.))+Z*3.45;
                Rubber.Tube({Wheel-Front*1.46,Wheel+Front*1.46},3.4,Z,14);
                Steel.Tube({Wheel-Front*2.5,Wheel+Front*2.5},1.25,Z,10);
                for(double Side:{-1.,1.}) Steel.Block(Wheel+Front*(1.86*Side)+Z*2.5,Size(3.,.68,4.8));
                if(T>0.) Amber.Block(Wheel+Front*2.4+Z*3.4,Size(5.,1.35,.63));
            }
            Steel.Housing(Base+Z*(Top-.3),Size(Width+.4,Depth+.4,.72),.32);
            const FVector Handle=Base+Front*(Depth*.5)+Z*(Top-1.26);
            Steel.Tube({Handle-Right*13.,Handle-Right*13.+Front*3.5,
                        Handle+Right*13.+Front*3.5,Handle+Right*13.},.78,Z,10);
            for(int32 I=0;I<4;++I)
            {
                const double H=(Top-10.)*.25;
                const auto P=Base+Front*(Depth*.5+.55)+Z*(9.+H*(I+.5));
                ESD.Block(P,Size(Width-1.6,1.1,H-.7));
                Steel.Block(P+Front*1.1+Z*(H*.5-2.8),Size(Width-6.,2.,1.2));
                White.Block(P+Front*.61+Right*(8.-Width*.5)-Z*1.55,Size(8.,.16,2.38));
            }
        };
        // Slim supply drops to the actual socket locations on the block wall.
        const auto Feed=[&](double SocketY,FVector End)
        {
            const FVector Plug(471.,SocketY+3.6,108.);
            Rubber.Housing(Plug,{5.,4.6,4.3},.75);
            Rubber.Tube({Plug,Plug-X*4.6,Plug-X*6.1-Z*1.5,Plug-X*7.-Z*5.,
                         FVector(463.,End.Y,94.),End+X*3.,End},.56,Y,8);
        };
        const auto EStop=[&](double CX,double CY,double H)
        {
            const FVector P(CX,CY,H);
            Frame.Block(P,{1.1,9.,9.});
            Amber.Block(P-X*.8,{1.,7.7,7.7});
            Pipe(Rubber,P-X*1.2,P-X*3.8,2.45);
            Amber.Housing(P-X*3.7,{1.7,4.1,4.1},.84);
        };
        // Two grounded benches with shallow parts bins, shelf lips and
        // a restrained task-light diffuser. All valances finish below Z 184.
        for(double Bay : {-165.,165.})
        {
            Bench(420.,Bay,250.,84.,90.,true);
            ESD.Housing({420.,Bay,90.19},{77.,244.,.38},1.);
            Cart(419.,Bay+(Bay<0. ? -77. : 77.),62.,65.,79.,true);
            for(double S:{-1.,1.})
            {
                Frame.Block({457.,Bay+S*116.,134.},{4.2,4.2,88.});
                Steel.Block({427.,Bay+S*116.,176.},{64.,3.,3.5});
                for(double H:{99.,127.,155.,172.}) Steel.Block({454.7,Bay+S*116.,H},{.65,1.5,1.5});
            }
            Frame.Block({457.,Bay,174.},{4.,234.,4.8});
            Frame.Housing({398.,Bay,177.7},{12.,238.,4.4},1.2);
            White.Block({398.,Bay,175.42},{8.8,228.,.35});
            Amber.Block({391.87,Bay-108.,177.6},{.33,12.,2.6});
            // Open material bins at the back. Leave room for full machines.
            if(Bay>0. && TestRig) continue;
            if(Bay<0. && Reflow && Placer) continue;
            const double BinY=Bay>0. ? 165. : Reflow ? -103. : -220.;
            for(int32 I=-2;I<=2;++I)
            {
                const FVector P(444.,BinY+I*17.8,90.38);
                Frame.Block(P+Z*.56,{23.,16.9,1.12});
                Frame.Block(P+X*11.+Z*7.,{1.,16.9,14.});
                for(double S:{-1.,1.}) Frame.Block(P+Y*(S*8.)+Z*6.,{22.,.9,12.});
                ESD.Block(P-X*11.+Z*3.,{1.1,16.7,6.});
                (I==1 ? Amber : White).Block(P-X*11.62+Z*3.2,{.2,9.,2.7});
            }
        }

        // Reflow oven with insulated shell, recessed inspection window,
        // vented top and a separate service panel. Floor of the oven is
        // backed away from the front edge so the handle stays inside the bay.
        if(Reflow)
        {
            for(double CX:{398.,444.}) for(double CY:{-257.,-183.})
                Rubber.Block({CX,CY,92.19},{8.,8.,3.62});
            Frame.Housing({421.,-220.,111.},{62.,97.,34.},2.);
            Enamel.Housing({421.,-220.,129.},{63.,98.,5.},1.55);
            Enamel.Housing({389.,-231.,111.},{3.1,71.,29.},1.1);
            Steel.Block({387.25,-231.,108.},{.6,61.,17.});
            Display.Block({386.8,-231.,108.},{.65,58.,14.});
            for(int32 K=0;K<7;++K)
                Steel.Block({386.39,-231.,102.+K*1.94},{.19,56.,.22});
            for(double CY:{-256.,-206.})
                Pipe(Steel,{387.5,CY,120.},{382.6,CY,120.},1.13);
            Pipe(Rubber,{382.6,-258.,120.},{382.6,-204.,120.},1.62);
            for(int32 K=-6;K<=6;++K)
            {
                Rubber.Block({437.,-239.+K*3.9,131.56},{19.,1.25,.17});
                Steel.Block({437.,-239.+K*3.9,131.71},{16.,.29,.16});
            }
            Display.Block({389.4,-183.5,119.},{1.3,17.,10.});
            LED.Block({388.62,-183.5,120.},{.4,12.,.7});
            EStop(388.,-183.5,104.);
            Legend(White,{389.74,-183.5,111.},Y,2.1,"REFLOW");
            Feed(-220.,{451.7,-216.4,100.});
        }
        // Open pick-and-place gantry. The head rides two rails, the tape
        // pockets face the operator, and the Z stage ends at the vacuum tip.
        if(Placer)
        {
            const double CY=-102.;
            Frame.Housing({421.,CY,94.38},{65.,100.,8.},1.65);
            Steel.Block({421.,CY,98.75},{59.,95.,.85});
            for(double S:{-1.,1.})
            {
                const double End=CY+S*43.;
                Frame.Block({427.,End,116.},{54.,6.,34.});
                Enamel.Block({414.,End,133.},{18.,7.,13.});
                Steel.Block({408.,End,126.},{6.,7.,10.});
                Pipe(Steel,{400.,End,112.},{454.,End,112.},1.28);
                Frame.Block({426.,CY+S*18.,100.2},{24.,2.2,2.1});
                Pipe(Steel,{414.,CY-43.,132.+S*3.4},{414.,CY+43.,132.+S*3.4},1.27);
            }
            ESD.Block({423.,CY,99.5},{18.,35.,.68});
            for(int32 K=0;K<11;++K)
                for(double S:{-1.,1.})
                    Steel.Block({423.+S*5.8,CY-14.+K*2.8,99.94},{2.8,1.44,.24});
            // Continuous overhead bus. The sliding pickup is on the head.
            Frame.Block({412.,CY,143.},{5.,91.,4.});
            for(double S:{-1.,1.}) Steel.Block({412.,CY+S*43.,140.},{4.,4.,5.});
            for(int32 Lane=0;Lane<3;++Lane)
            {
                const double Channel=394.+3.8*Lane;
                Enamel.Block({Channel,CY,99.72},{3.,64.,1.12});
                for(int32 I=0;I<20;++I)
                    Rubber.Block({Channel,CY+I*3.-28.5,100.34},{1.92,2.,.25});
            }
            EStop(388.,CY+35.,94.8);
            Legend(White,{388.38,CY-22.,94.6},Y,3.7,"PICK PLACE");
            Feed(-70.,{453.,-69.,95.});
        }

        // Commercial qualification rack. Test leads return to four keyed
        // channel sockets on the backplane. No pretend customer inventory.
        if(TestRig)
        {
            Frame.Housing({430.,165.,127.38},{46.,155.,74.},1.3);
            for(double End:{92.,238.})
            {
                Steel.Block({406.25,End,127.},{2.,5.,71.});
                for(int32 H=0;H<14;++H)
                    Rubber.Block({405.11,End,95.8+H*4.8},{.33,1.17,1.17});
            }
            for(int32 I=0;I<4;++I)
            {
                const double H=102.1+14.7*I;
                Enamel.Block({405.7,165.,H},{4.,139.,13.9});
                Rubber.Block({403.3,132.,H},{1.1,56.,9.});
                for(int32 Fin=0;Fin<28;++Fin)
                    Frame.Block({402.62,106.+Fin*1.91,H},{.4,.82,7.7});
                Display.Block({403.2,187.,H},{1.3,27.,9.});
                LED.Block({402.42,181.,H+1.6},{.37,10.,.7});
                Steel.Block({402.42,186.,H-1.6},{.37,20.,.45});
                for(double End:{101.,229.})
                    Frame.Housing({401.,End,H},{7.,2.6,11.},1.);
                const double Channel=208.+I*4.3;
                Steel.Block({402.,Channel,H},{4.,4.3,4.3});
                Rubber.Block({398.,Channel,H},{4.5,2.8,2.8});
                Rubber.Tube({{397.,Channel,H},{394.-I*2.,Channel,H},
                             {392.-I*2.,Channel,H-3.},{392.-I*2.,Channel,96.},
                             {394.-I*2.,Channel,94.}},.88,Y,9);
            }
            Rubber.Housing({391.,215.,92.3},{19.,27.,3.9},1.);
            Legend(White,{406.88,165.,158.},Y,5.1,"QUALIFY");
            Amber.Block({406.86,117.,158.},{.35,26.,2.});
            Feed(220.,{452.8,223.6,101.});
            Feed(70.,{452.8,94.2,108.});
        }

        // Planning desk under the windows. Cable ports, keys and vents are
        // geometry in the same few batches as the larger housings.
        Bench(-170.,-303.,200.,80.,76.,false);
        Cart(-228.,-302.,48.,58.,66.,false);
        Rubber.Housing({-170.,-298.,76.17},{104.,56.,.34},2.);
        Frame.Housing({-170.,-320.,77.29},{39.,16.,1.9},1.6);
        Steel.Block({-170.,-324.,95.},{7.,5.,34.});
        Frame.Housing({-170.,-320.,113.},{80.,4.6,43.},1.2);
        Display.Block({-170.,-317.54,113.},{77.,.5,40.});
        LED.Block({-198.,-317.17,129.},{14.,.25,1.});
        Steel.Block({-170.,-317.17,125.},{70.,.25,.35});
        for(int32 I=0;I<5;++I)
        {
            Steel.Block({-191.,-317.17,119.-4.*I},{27.-I*.75,.25,.75});
            ESD.Block({-158.,-317.17,119.-4.*I},{27.,.25,1.8});
            LED.Block({-171.+(7.+2.*I)*.5,-316.95,119.-4.*I},{7.+2.*I,.24,1.3});
        }
        LED.Block({-134.,-317.19,92.6},{1.2,.4,.49});
        Frame.Housing({-173.,-283.,77.25},{47.,15.8,1.85},.85);
        for(int32 I=0; I<5; ++I)
            for(int32 J=0; J<17; ++J)
            {
                if(I==4 && J>=4 && J<=10) continue;
                (J==0 && I==0 ? Amber : Rubber).Block({-193.+2.5*J,-288.4+2.7*I,78.54},{2.12,2.18,1.});
            }
        Rubber.Block({-175.5,-277.6,78.54},{17.2,2.18,1.});
        Frame.Housing({-135.,-283.,78.1},{7.2,11.1,3.53},2.9);
        Steel.Block({-135.,-285.7,79.94},{.92,2.1,.44});
        for(double CX:{-110.,-95.}) Rubber.Block({CX,-308.,77.},{3.,33.,2.});
        Frame.Housing({-102.5,-308.,98.},{22.,42.,40.},1.4);
        Steel.Block({-102.5,-286.75,97.7},{19.,.79,36.});
        for(int32 I=0;I<21;++I)
            Rubber.Block({-102.5,-286.19,83.5+I*1.12},{16.,.48,.5});
        LED.Block({-108.,-286.17,112.},{3.2,.35,.85});
        Rubber.Tube({{-170.,-324.,98.},{-170.,-331.,89.},{-154.,-336.,79.},
                     {-128.,-336.,76.95},{-102.,-334.,77.},{-102.,-329.,85.}},.67,Y,8);
        // Narrow standing bench, recessed between the end cabinets.
        // Sam's near heel stops at Y -268.5 and fingertips reach Z 83.73.
        Bench(145.,-323.,230.,40.,82.,false);
        for(double CX:{66.,224.})
        {
            Cart(CX,-296.,48.,56.,70.,false);
            ESD.Housing({CX,-297.,70.86},{48.,54.,1.72},1.7);
        }
        Rubber.Housing({145.,-322.,82.19},{96.,34.,.38},1.2);
        // Slotted component bins and two signal spools on the side returns.
        for(int32 I=0;I<4;++I)
        {
            const double CX=47.+I*12.;
            Frame.Housing({CX,-324.,87.2},{10.8,28.,10.4},.75);
            (I==1 ? Amber : Enamel).Block({CX,-309.85,87.},{8.,.55,4.3});
        }
        for(double CX:{212.,234.})
        {
            Steel.Revolve({CX,-322.,82.},{{.35,.07},{8.,.07},{8.,1.2},{4.3,1.2},
                {4.3,9.4},{8.,9.4},{8.,10.6},{1.83,10.6},{1.83,.35}},20);
            (CX>220. ? Amber : Rubber).Revolve({CX,-322.,82.},{{7.,1.2},{7.,9.4}},20);
        }
        if(Hired)
        {
            // Leave the fixture and clamps empty until a delegated run.
            Frame.Block({145.,-319.,83.},{38.,17.,.88});
            for(double S:{-1.,1.})
                Steel.Block({145.+S*12.7,-317.3,83.56},{2.8,8.,.26});
            Frame.Block({224.,-272.,76.7},{40.,4.,10.});
            Legend(White,{224.,-269.88,76.7},X,3.95,"SAM RIVERA");
            if(!GarageFurniture44::Technician(Art))
                UE_LOG(LogTemp,Warning,TEXT("Garage technician mesh missing or invalid: Founders/Cast3.sev"));
        }

        // Dispatch faces the aisle. Store cartons in flat packs until use.
        // The label web, roller stand and postage scale remain empty.
        Bench(-110.,297.5,300.,91.,88.,false);
        Frame.Block({-110.,305.,26.},{281.,58.,3.});
        for(double CX:{-254.,34.})
        {
            Frame.Block({CX,305.,23.},{4.,58.,3.});
            Steel.Block({CX+(CX<0. ? 3. : -3.),305.,24.},{9.,58.,1.});
        }
        for(int32 I=0; I<9; ++I)
        {
            const double H=28.4+I*1.89;
            Kraft.Block({-192.+I%2,302.,H},{91.,50.,1.8});
            Rubber.Block({-192.+I%2,276.93,H},{89.,.2,.26});
        }
        for(double CX:{-100.,-36.})
        {
            ESD.Housing({CX,302.,43.},{58.,47.,31.},1.8);
            Frame.Housing({CX,302.,58.96},{59.,48.,2.1},1.6);
            Rubber.Block({CX,278.32,51.6},{18.,.65,4.8});
            White.Block({CX+13.,278.22,39.},{17.,.7,9.});
        }
        // The left side holds the live order, packed once it passes test.
        // Label printer with raised release keys and a short backing strip.
        Frame.Housing({-162.,300.,97.6},{38.,43.,19.2},2.2);
        Enamel.Housing({-162.,301.,109.4},{37.6,41.,6.8},2.6);
        Rubber.Block({-162.,278.35,99.4},{31.,1.1,4.3});
        White.Tube({{-162.,278.,99.},{-162.,274.,99.},{-162.,271.,96.},
                    {-162.,269.5,93.},{-162.,267.,90.}},.11,X,5);
        White.Face({-172.,278.,99.},{-172.,273.,99.},{-152.,273.,99.},{-152.,278.,99.});
        White.Face({-172.,273.,99.},{-172.,267.,90.},{-152.,267.,90.},{-152.,273.,99.});
        LED.Block({-149.,278.16,104.},{4.,.92,1.2});
        for(double CX:{-132.,-31.})
        {
            Frame.Block({CX,330.,109.},{4.,8.,42.});
            Steel.Block({CX,330.,90.},{9.,15.,4.});
        }
        Pipe(Steel,{-136.,330.,121.},{-27.,330.,121.},2.2);
        Pipe(Kraft,{-128.,330.,121.},{-35.,330.,121.},11.5);
        for(double CX:{-128.,-35.})
        {
            // Fill the axial ends of the paper roll with concentric wraps.
            for(int32 I=0;I<24;++I)
            {
                const double A=I*UE_DOUBLE_PI/12.,B=(I+1)*UE_DOUBLE_PI/12.;
                const FVector P(CX,330.,121.);
                const FVector A1(0.,FMath::Cos(A),FMath::Sin(A)),B1(0.,FMath::Cos(B),FMath::Sin(B));
                const FVector U=CX<-80. ? B1 : A1,V=CX<-80. ? A1 : B1;
                Kraft.Face(P+U*2.2,P+U*11.5,P+V*11.5,P+V*2.2);
            }
        }
        Kraft.Face({-128.,330.,109.5},{-128.,309.,88.1},{-35.,309.,88.1},{-35.,330.,109.5});
        Kraft.Face({-128.,309.,88.1},{-128.,271.,88.1},{-35.,271.,88.1},{-35.,309.,88.1});
        Frame.Housing({2.,282.,90.35},{57.,44.,4.7},1.45);
        Steel.Housing({2.,286.,94.1},{54.,33.,3.},1.);
        Display.Block({2.,264.5,92.88},{20.,6.2,.6});
        LED.Block({2.,264.5,93.26},{6.,.92,.17});
        Frame.Block({-110.,256.,81.2},{65.,2.,7.7});
        Legend(White,{-110.,254.88,81.2},-X,4.9,"SHIP");

        const KitchenGeometry::FBuilder Builder{Garage,Paint,nullptr};
        const auto Finish=[&](const FBatch& Shape,FLinearColor Color,float Rough,float Metal,
                              bool Shadow,float Glow=0.f,float Fabric=0.f)
        {
            if(Shape.Points.IsEmpty()) return;
            auto* Surface=Builder.Finish(Color,Rough,Metal,Glow);
            Surface->SetScalarParameterValue(TEXT("World"),1.f);
            Surface->SetScalarParameterValue(TEXT("Fabric"),Fabric);
            Surface->SetScalarParameterValue(TEXT("Detail"),Fabric>0.f ? .17f : .09f);
            auto* Mesh=Builder.Skin(Garage->GetRootComponent(),Surface,Shape);
            Mesh->SetCastShadow(Shadow);
            Mesh->SetVisibleInRayTracing(Shadow);
            Mesh->ComponentTags.Add(Tag);
            Mesh->ComponentTags.Add(State);
        };
        Finish(Frame,{.041f,.061f,.077f},.47f,.39f,true);
        Finish(Steel,{.397f,.439f,.466f},.33f,.78f,false);
        Finish(Enamel,{.56f,.562f,.514f},.37f,.16f,true);
        Finish(Rubber,{.011f,.015f,.021f},.64f,.015f,false);
        Finish(ESD,{.024f,.129f,.147f},.61f,.02f,true);
        Finish(Amber,{.84f,.375f,.038f},.43f,.09f,false);
        Finish(White,{.858f,.833f,.757f},.54f,.01f,false);
        Finish(Kraft,{.456f,.261f,.123f},.78f,.01f,true);
        Finish(Display,{.012f,.043f,.061f},.19f,.11f,false,.29f);
        Finish(LED,{.429f,.841f,.113f},.35f,0.f,false,1.84f);
        const FColor Inks[]={{118,185,0},{57,197,220},{244,156,69},{162,139,245},{230,85,89},{221,227,234}};
        for(int I=0;I<6;++I) Finish(Stripes[I],FLinearColor::FromSRGBColor(Inks[I]),.42f,.17f,false,.34f);
        Root->ComponentTags.Add(State);
        Root->ComponentTags.Add(Exhibit);
    }
}
