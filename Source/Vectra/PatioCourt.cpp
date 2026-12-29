#include "PatioCourt.h"
#include "CourtRounds.h"
#include "Components/SpotLightComponent.h"
#include "Components/TextRenderComponent.h"
#include "WorkshopAudio.h"

#include "Kitchen.h"
#include "KitchenGeometry.h"
#include "WorkshopPawn.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace Vectra::Patio
{
    constexpr double BallRadius=12., HoopRadius=23.4, WireRadius=.95, Gravity=981.;
    constexpr double Grade=-13., PoleX=1114., BoardFace=1068., BoardBounce=.73;
    const FVector Hoop(1030.,580.,291.);
    const FVector Start(510.,615.,Grade+BallRadius);
    const FVector GateCenter(333.,616.,0.);
    constexpr int32 RecordLimit=1000000;
    constexpr double StripeX=702., SpotX=657., SpotY=580.;
    const FVector ReturnSpot(734.,SpotY,Grade+BallRadius);

    double GroundContact(FVector Point)
    {
        return (Point.X>=422. && Point.Y>=290. ? Grade : -14.)+BallRadius;
    }

    FVector Circle(double A)
    {
        return {FMath::Cos(A),FMath::Sin(A),0.};
    }

    // Register one batch per mesh and finish. Only the large solids cast
    // shadows. Net twine, paint, and ball seams don't need shadow pages.
    struct FMeshes
    {
        using FBatch = UInstancedStaticMeshComponent;
        AActor* Owner;
        UStaticMesh* Cube;
        UStaticMesh* Cylinder;
        UMaterialInterface* Paint;
        TArray<FBatch*> Batches;

        USceneComponent* Group()
        {
            auto* Root=NewObject<USceneComponent>(Owner);
            Root->SetMobility(EComponentMobility::Movable);
            Root->SetupAttachment(Owner->GetRootComponent());
            Root->RegisterComponent();
            return Root;
        }

        FBatch* Finish(FLinearColor Tint,UStaticMesh* Shape=nullptr,USceneComponent* Parent=nullptr,
                       bool Shadow=false,float Detail=.18f)
        {
            auto* Mesh=NewObject<FBatch>(Owner);
            Mesh->SetMobility(EComponentMobility::Movable);
            Mesh->SetupAttachment(Parent ? Parent : Owner->GetRootComponent());
            Mesh->SetLightingChannels(false,false,true);
            Mesh->SetStaticMesh(Shape ? Shape : Cube);
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetCanEverAffectNavigation(false);
            Mesh->SetCastShadow(Shadow);
            if (!Shadow) Mesh->SetAffectDistanceFieldLighting(false);
            auto* Material=UMaterialInstanceDynamic::Create(Paint,Mesh);
            Material->SetVectorParameterValue(TEXT("Color"),Tint);
            Material->SetScalarParameterValue(TEXT("Roughness"),.73f);
            Material->SetScalarParameterValue(TEXT("Detail"),Detail);
            Mesh->SetMaterial(0,Material);
            Batches.Add(Mesh);
            return Mesh;
        }

        static void Put(FBatch* Mesh,FVector P,FVector Size,FQuat R=FQuat::Identity)
        {
            Mesh->AddInstance(FTransform(R,P,Size/100.),false);
        }

        static void Rod(FBatch* Mesh,FVector A,FVector B,double Diameter)
        {
            const FVector Axis=B-A;
            Put(Mesh,(A+B)*.5,{Diameter,Diameter,Axis.Size()+Diameter*.18},
                FQuat::FindBetweenNormals(FVector::UpVector,Axis.GetSafeNormal()));
        }

        // This geometry follows its parent rigidly. Build the section once.
        // Ball, rim and net retain the same world-space contact primitives.
        void Trim(USceneComponent* Parent,const KitchenGeometry::FShape& Shape,
                  FLinearColor Color,float Roughness,float Metal=0.f)
        {
            auto* Mesh=NewObject<UProceduralMeshComponent>(Owner);
            Mesh->SetupAttachment(Parent);
            Mesh->SetMobility(EComponentMobility::Movable);
            Mesh->SetLightingChannels(false,false,true);
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetCanEverAffectNavigation(false);
            Mesh->SetCastShadow(false);
            Mesh->SetAffectDistanceFieldLighting(false);
            Mesh->SetAffectDynamicIndirectLighting(false);
            Mesh->SetVisibleInRayTracing(false);
            auto* Material=UMaterialInstanceDynamic::Create(Paint,Mesh);
            Material->SetVectorParameterValue(TEXT("Color"),Color);
            Material->SetScalarParameterValue(TEXT("Roughness"),Roughness);
            Material->SetScalarParameterValue(TEXT("Metallic"),Metal);
            Mesh->SetMaterial(0,Material);
            Shape.Write(Mesh);
            Mesh->RegisterComponent();
        }

        // Close both rings with matching frames. A fixed world up vector
        // would twist the channels at the top and bottom of the basketball.
        template<typename Curve>
        static void Loop(KitchenGeometry::FShape& Shape,const FVector& Center,int32 Steps,
                         int32 Sides,double Radius,Curve Path)
        {
            for(int32 I=0; I<=Steps; ++I)
            {
                const double Step=2.*UE_DOUBLE_PI/Steps;
                const double A=(I%Steps)*Step;
                const FVector P=Path(A);
                const FVector Axis=(Path(A+Step)-Path(A-Step)).GetSafeNormal();
                const FVector U=(P^Axis).GetSafeNormal(), V=Axis^U;
                for(int32 J=0; J<=Sides; ++J)
                {
                    const double Angle=(J%Sides)*2.*UE_DOUBLE_PI/Sides;
                    const FVector N=U*FMath::Cos(Angle)+V*FMath::Sin(Angle);
                    Shape.Vertex(Center+P+N*Radius,N,Axis^N,J,Sides,I);
                }
            }
        }

        void BuildGate(USceneComponent* Gate)
        {
            auto* Frame=Finish({.044f,.090f,.095f},nullptr,Gate,true);
            auto* Oak=Finish({.236f,.124f,.061f},nullptr,Gate,false,.86f);
            auto* Latch=Finish({.78f,.354f,.052f},Cylinder,Gate);
            for (double Y : {-58.,58.}) Put(Frame,{0,Y,47},{6,5,94});
            for (double Z : {8.,89.}) Put(Frame,{0,0,Z},{5,113,5});
            for (int I=-4;I<=4;++I) Put(Frame,{0,I*12.,47},{3,2.6,78});
            auto* Cap=CastChecked<UMaterialInstanceDynamic>(Oak->GetMaterial(0));
            Cap->SetScalarParameterValue(TEXT("World"),1.f);
            Cap->SetScalarParameterValue(TEXT("Grain"),.83f);
            Put(Oak,{0,0,96},{9,122,5});
            // The raised pull clears the fixed rail as the gate slides left.
            for (double Y : {32.,50.}) Put(Latch,{0,Y,103},{3,3,10});
            Rod(Latch,{0,31,108},{0,51,108},3.5);
        }

        void BuildSurface()
        {
            auto* Surface=Finish({.068f,.159f,.156f},nullptr,nullptr,false,.91f);
            auto* Lane=Finish({.079f,.124f,.158f},nullptr,nullptr,false,.87f);
            Surface->ComponentTags.Add(TEXT("YardPaving"));
            Lane->ComponentTags.Add(TEXT("YardPaving"));
            auto* Line=Finish({.703f,.68f,.55f},nullptr,nullptr,false,.58f);
            auto* Stripe=Finish({.792f,.37f,.085f});
            // Map the aggregate in centimetres through the paint. One UV tile
            // stretched over the entire court made the surface read as vinyl.
            for(auto* Layer:{Surface,Lane,Line,Stripe})
            {
                auto* Coat=CastChecked<UMaterialInstanceDynamic>(Layer->GetMaterial(0));
                Coat->SetScalarParameterValue(TEXT("World"),1.f);
                Coat->SetScalarParameterValue(TEXT("Stone"),Layer==Line || Layer==Stripe ? .41f : .82f);
                Coat->SetScalarParameterValue(TEXT("Roughness"),.86f);
            }
            Line->ComponentTags.Add(TEXT("YardPaving"));
            Stripe->ComponentTags.Add(TEXT("YardPaving"));
            Put(Surface,{790,543,Grade-1.2},{736,506,2.4});
            Put(Lane,{887,580,Grade+.038},{369,270,.065});
            const double Z=Grade+.14;
            for (double X : {437.,1072.}) Put(Line,{X,543,Z},{4,474,.09});
            for (double Y : {306.,780.}) Put(Line,{754.5,Y,Z},{631,4,.09});
            for (double Y : {445.,715.})
            {
                Put(Line,{887,Y,Z},{365,4,.09});
                for (double X : {810.,884.,958.})
                    Put(Line,{X,Y+(Y<580. ? -10. : 10.),Z},{5,14,.09});
            }
            Put(Line,{StripeX,SpotY,Z},{4,274,.09});
            // Orange corners frame the legal stance behind the white stripe.
            // Two short chevron strokes point at the centre of the rim.
            for(double Side : {-1.,1.})
            {
                const double Y=SpotY+58.*Side;
                for(double X : {620.,695.})
                {
                    Put(Stripe,{X,Y-11.*Side,Z},{4.,26.,.09});
                    Put(Stripe,{X+(X<SpotX ? 10. : -10.),Y,Z},{16.,4.,.09});
                }
                Put(Stripe,{SpotX,SpotY+9.*Side,Z},{5.,18.,.09},
                    FQuat(FVector::UpVector,Side*.56));
            }
            auto Arc=[&](double X,double R,int Count,bool Dashed,FBatch* Ink)
            {
                for (int I=0;I<Count;++I)
                {
                    if (Dashed && I%4>1) continue;
                    const double A=(Dashed ? -.5 : .5)*PI+(I+.5)*PI/Count;
                    const double Length=2.*R*FMath::Tan(.5*PI/Count);
                    Put(Ink,FVector(X,580,Z+.025)+Circle(A)*R,{4,Length+.04,.08},FQuat(FVector::UpVector,A));
                }
            };
            Arc(StripeX,135.,36,false,Line);
            Arc(StripeX,135.,36,true,Line);
            Arc(Hoop.X,90.,26,false,Stripe);

            // Leave a real opening for the movement capsule, including at
            // the edges of the ramp. The tall net stays behind the hoop.
            auto* Rail=Finish({.052f,.092f,.105f},nullptr,nullptr,true);
            auto* Cord=Finish({.08f,.118f,.124f});
            const auto RailSpan=[&](double From,double To,int Posts,bool Net)
            {
                const double H=Net ? 338. : 94.;
                for(int Post=0;Post<Posts;++Post)
                    Put(Rail,{1179.,From+(To-From)*Post/Posts,Grade+H*.5},{6,6,H});
                for(double Height : {6.,76.})
                    Put(Rail,{1179.,(From+To)*.5,Height},{5,To-From,5});
            };
            RailSpan(-800.,FGarageRoute49::RailLeft,2,false);
            Put(Rail,{1179.,FGarageRoute49::RailLeft,Grade+47.},{6,6,94});
            RailSpan(FGarageRoute49::RailRight,264.,5,false);
            RailSpan(264.,796.,4,true);
            Put(Rail,{1179.,796.,Grade+169.},{6,6,338});
            Put(Rail,{1179,530,324},{6,538,6});
            for (int I=0;I<33;++I) Put(Cord,{1179,272.+16*I,156},{.72,.72,329});
            for (int I=0;I<20;++I) Put(Cord,{1179,530,-3.+16*I},{.72,526,.72});
            // Continue the boundary past the south end of the planting bed.
            for (double Y : {-808.,-616.,-424.}) Put(Rail,{327,Y,37},{6,6,100});
            for (double H : {4.,84.}) Put(Rail,{327,-616,H},{5,384,5});
        }

        void BuildHoop(USceneComponent* Net)
        {
            auto* Post=Finish({.041f,.063f,.082f},nullptr,nullptr,true);
            auto* White=Finish({.743f,.748f,.676f},nullptr,nullptr,true,.34f);
            auto* Ink=Finish({.026f,.058f,.083f});
            auto* Orange=Finish({.85f,.108f,.021f});
            auto* Cable=Finish({.196f,.249f,.247f},Cylinder);
            Put(Post,{PoleX,Hoop.Y,Grade+2.},{36,36,4});
            Put(Post,{PoleX,Hoop.Y,160},{12,12,342});
            Put(Post,{PoleX,Hoop.Y,55},{18,18,116});
            Put(Post,{1094,Hoop.Y,328},{44,12,11});
            for (double Side : {-1.,1.})
            {
                for (double Edge : {-1.,1.})
                    Put(Cable,{PoleX+Side*13,Hoop.Y+Edge*13,Grade+5},{4,4,2});
                Rod(Cable,{PoleX,Hoop.Y,260},{1074,Hoop.Y+Side*47,314},4.);
                Put(Ink,{1067.5,Hoop.Y+Side*72,334},{1,3,94});
                Put(Orange,{1067.4,Hoop.Y+Side*29,315},{1.2,3.6,45});
            }
            Put(White,{1071,Hoop.Y,334},{6,154,103});
            for (double Z : {288.,380.}) Put(Ink,{1067.5,Hoop.Y,Z},{1,141,3});
            for (double Z : {294.,336.}) Put(Orange,{1067.4,Hoop.Y,Z},{1.2,55,3.6});
            Put(Post,{1071,Hoop.Y,282},{10,156,4});
            Put(Orange,{1064,Hoop.Y,290},{5,19,13});
            Put(Orange,{1058,Hoop.Y,290},{10,10,3});
            KitchenGeometry::FShape Rim;
            Loop(Rim,Hoop,72,10,WireRadius,[](double A){ return Circle(A)*HoopRadius; });
            Trim(Owner->GetRootComponent(),Rim,{.865f,.126f,.023f},.33f,.19f);
            // Lugs and through-bolts on the breakaway bracket.
            for (double Side : {-1.,1.})
            {
                Put(Orange,{1058.,Hoop.Y+Side*6.4,288.4},{10,1.6,5.2});
                for(double Z:{286.,294.})
                    Put(Cable,{1061.,Hoop.Y+Side*6.4,Z},{2.1,2.1,1.55},
                        FQuat(FVector::RightVector,.5*UE_DOUBLE_PI));
            }

            // Interlaced hanging cord scaled about the rim on a made shot.
            KitchenGeometry::FShape Twine;
            const double R[]={22.9,20.8,17.2,14.5,14.3};
            auto Knot=[&](int Row,int Strand) {
                return Circle((Strand+(Row%2)*.5)*PI/6.)*R[Row]-FVector(0,0,1.+Row*10.);
            };
            // Two interlocking sets of uninterrupted strands form the diamonds.
            for(int32 I=0; I<12; ++I)
                for(int32 Direction:{-1,1})
                {
                    TArray<FVector> Strand;
                    Strand.Reserve(5);
                    for(int32 Row=0; Row<5; ++Row)
                    {
                        const int32 J=I+(Direction>0 ? Row/2 : -((Row+1)/2));
                        Strand.Add(Knot(Row,J));
                    }
                    Twine.Tube(Strand,.275,Circle(I*UE_DOUBLE_PI/6.),5);
                }
            Trim(Net,Twine,{.81f,.79f,.673f},.84f);
        }

        UMaterialInstanceDynamic* BuildBall(USceneComponent* Ball,UStaticMesh* Sphere)
        {
            auto* Leather=Finish({.692f,.14f,.024f},Sphere,Ball,true,1.f);
            auto* Cover=CastChecked<UMaterialInstanceDynamic>(Leather->GetMaterial(0));
            Cover->SetScalarParameterValue(TEXT("Roughness"),.64f);
            Cover->SetScalarParameterValue(TEXT("Stone"),.67f);
            KitchenGeometry::FShape Seams;
            Put(Leather,FVector::ZeroVector,FVector(2.*BallRadius));
            // Two great circles and two curved channels around the side panels.
            for (int Band=0;Band<4;++Band)
            {
                auto Path=[&](double A) {
                    const FVector P=Circle(A);
                    if (Band==0) return P*BallRadius;
                    if (Band==1) return FVector(P.X,0.,P.Y)*BallRadius;
                    const double Offset=(Band==2 ? 1. : -1.)*(.45+.68*P.X*P.X);
                    return FVector(P.X,Offset,P.Y).GetSafeNormal()*BallRadius;
                };
                Loop(Seams,FVector::ZeroVector,80,6,.225,Path);
            }
            Trim(Ball,Seams,{.024f,.013f,.008f},.86f);
            return Cover;
        }
    };

#include "CourtDressing.inl"
#include "CourtRecord.inl"
}

struct Vectra::FPatioCourt::FCourtScene
{
    TWeakObjectPtr<AActor> Office;
    TWeakObjectPtr<USceneComponent> Gate, Ball, Net;
    FVector Position=Patio::Start, Velocity=FVector::ZeroVector, Spin=FVector::ZeroVector;
    FQuat Rotation=FQuat::Identity;
    double Slide=0., NetAge=1., SoundDelay=0., Impact=0., CatchDelay=0.;
    ECourtSound HitSurface=ECourtSound::Ground;
    TOptional<ECourtSound> HandSound;
    int32 Baskets=0, Shots=0, Run=0, Best=0, DribbleCount=0;
    bool bBoardHit=false, bLastBank=false, bDribbling=false;
    FVector LastEye=FVector::ZeroVector;
    double Drop=0., DropSpeed=0.;
    bool LastGateOpen=false;
    bool bOpen=false, bHeld=false, bInPlay=false, bShot=false;
    enum class EPass { None, OnLanding, Rebound, Rolling, Ready };
    EPass Pass=EPass::None;
    CourtPlay::FRound Round;
    Patio::FDressing Dressing;
    Patio::FRecordBoard Record;
    TWeakObjectPtr<UMaterialInstanceDynamic> Leather;
    int32 Skin=0;
    double RollLeft=0.;
    FVector ReturnTo=Patio::ReturnSpot;

    void SetChallenge(CourtPlay::EMode Mode)
    {
        Round.Start(Mode);
        Pass=EPass::None;
    }

    void SetSkin(int32 Index)
    {
        Skin=Index;
        if(Leather.IsValid()) Leather->SetVectorParameterValue(TEXT("Color"),Patio::FDressing::BallColor(Skin));
    }

    void Refresh(bool Night)
    {
        using CourtPlay::EMode;
        const bool Active=!Round.Finished();
        const bool Deep=Round.Mode==EMode::Threes || (Round.Mode==EMode::Tricks && Round.Made==2);
        int32 Spot=INDEX_NONE;
        if(Round.Mode==EMode::World) Spot=Round.Made;
        if(Round.Mode==EMode::Tricks && Round.Made==1) Spot=0;
        Dressing.Update(Active ? Spot : INDEX_NONE,Active && Deep,Night);
        Record.Update(Run,Best);
    }

    void PlaceBall()
    {
        if (Ball.IsValid()) Ball->SetRelativeLocationAndRotation(Position,Rotation);
    }

    void ReturnBall(bool AtLine=false)
    {
        Pass=AtLine ? EPass::Ready : EPass::None;
        Position=AtLine ? ReturnTo : Patio::Start;
        Velocity=Spin=FVector::ZeroVector;
        Rotation=FRotator(12.,-17.,24.).Quaternion();
        bHeld=bInPlay=bShot=false;
        bDribbling=bBoardHit=false;
        Drop=DropSpeed=0.;
        HandSound.Reset();
        CatchDelay=0.;
        PlaceBall();
    }

    bool AtGate(FVector Eye,FVector Aim) const
    {
        // Keep the full opening usable from both sides. Never close on a crossing.
        if (Eye.X<108. || (Eye.X>292. && Eye.X<360.) || FMath::Abs(Aim.X)<.1) return false;
        const double Along=(Patio::GateCenter.X-Eye.X)/Aim.X;
        if (Along<=0. || Along>215.) return false;
        const FVector Hit=Eye+Along*Aim;
        return Hit.Z>=-5. && Hit.Z<=178. && Hit.Y>=(bOpen ? 463. : 543.) && Hit.Y<=690.;
    }

    bool CanCatch(FVector Eye,FVector Aim) const
    {
        if (Eye.X<360. || Position.Z>202. || CatchDelay>0.) return false;
        const FVector Offset=Position-Eye;
        const double Reach=Offset.Size2D();
        if(Pass==EPass::Ready && Reach<=150. && (Offset.GetSafeNormal2D()|Aim.GetSafeNormal2D())>.25) return true;
        return Reach<=150. && ((Reach<60. && Aim.Z<.12) || (Offset.GetSafeNormal()|Aim)>.77);
    }

    static FVector Hand(FVector Eye,FVector Aim)
    {
        const FVector Right=(FVector::UpVector ^ Aim).GetSafeNormal();
        const FVector Up=Aim ^ Right;
        FVector P=Eye+Aim*65.+Right*24.-Up*19.;
        P.X=FMath::Clamp(P.X,347.,1163.);
        P.Y=FMath::Clamp(P.Y,-791.,791.);
        return P;
    }

    // The player controls the horizontal path. Gravity takes the ball from
    // the hand to the paving and back. Only a new downward contact counts.
    void Dribble(double Dt,bool Active,bool Reduced,bool Muted,UWorld* World)
    {
        using namespace Vectra::Patio;
        const double Height=Position.Z-GroundContact(Position);
        for(const auto& Box : WorkshopMovement::YardBlockers)
        {
            // The pawn's blockers include a larger radius than the ball.
            constexpr double Inset=WorkshopMovement::Radius-BallRadius;
            if(Position.X>Box.MinX+Inset && Position.X<Box.MaxX-Inset &&
               Position.Y>Box.MinY+Inset && Position.Y<Box.MaxY-Inset) Active=false;
        }
        if(!Active || Reduced || Height<=0. || (!bDribbling && Drop>0.))
        {
            bDribbling=false;
            DropSpeed=0.;
            Drop=Reduced ? 0. : FMath::Clamp(Drop-840.*Dt,0.,FMath::Max(0.,Height));
        }
        else
        {
            bDribbling=true;
            // A firm push compensates for energy lost on the rebound.
            if(Drop<=0.) DropSpeed=FMath::Sqrt(1.125*Gravity*Height+10000.);
            // Catch at the apex even if one slow frame spans both sides of it.
            const bool AtHand=DropSpeed<0. && DropSpeed+Gravity*Dt>=0.;
            Drop=AtHand ? 0. : Drop+DropSpeed*Dt+.5*Gravity*Dt*Dt;
            DropSpeed+=Gravity*Dt;
            if(Drop>=Height && DropSpeed>0.)
            {
                Drop=Height;
                ++DribbleCount;
                if(!Muted && SoundDelay<=0.)
                {
                    const float Strength=float(FMath::Clamp(DropSpeed/2200.,.17,.32));
                    PlayCourtImpact(World,Strength,ECourtSound::Ground,Office.Get(),
                        Position-FVector(0.,0.,Height));
                    SoundDelay=.095;
                }
                DropSpeed=-FMath::Sqrt(2.*Gravity*Height+6400.);
            }
            Drop=FMath::Clamp(Drop,0.,Height);
        }
        Position.Z-=Drop;
        Rotation=Rotation*FQuat(FVector::RightVector,-Drop/BallRadius*.18);
    }

    void Miss()
    {
        if(bShot)
        {
            Run=0;
            Round.Resolve(false,false);
        }
        bShot=false;
    }

    void Release(FVector Eye,FVector Aim,bool Shot)
    {
        using namespace Vectra::Patio;
        Position=Hand(Eye,Aim);
        bHeld=false;
        bInPlay=true;
        bShot=Shot;
        bBoardHit=bDribbling=false;
        Drop=DropSpeed=0.;
        CatchDelay=Shot ? .36 : .17;
        if (!Shot)
        {
            Velocity={0.,0.,-28.};
            Spin=FVector::ZeroVector;
            return;
        }
        ++Shots;
        if(Round.Mode!=CourtPlay::EMode::Free)
        {
            // Each drill returns to the original stance, never to a moving player.
            ReturnTo=ReturnSpot;
            if(Round.Mode!=CourtPlay::EMode::Stripe)
            {
                ReturnTo=Eye+(Hoop-Eye).GetSafeNormal2D()*68.;
                ReturnTo.X=FMath::Clamp(ReturnTo.X,449.,1046.);
                ReturnTo.Y=FMath::Clamp(ReturnTo.Y,324.,764.);
                ReturnTo.Z=Grade+BallRadius;
            }
            Pass=EPass::OnLanding;
        }
        bLastBank=false;
        HandSound=ECourtSound::Throw;

        // Aim at the rim with a light, skill-rewarding tolerance for keyboard/mouse
        // play instead of an automatic swish from anywhere on the court.
        const FVector ToRim=Hoop-Eye;
        const double Range=ToRim.Size();
        const FVector Error=Aim*Range-ToRim;
        const double Offset=Error.Size();
        // Aim error survives release even on a close shot. Retain a small
        // tolerance for the marked drills and a much narrower bank window.
        const bool FreePlay=Round.Mode==CourtPlay::EMode::Free;
        const double Forgiveness=FreePlay ? 0. : Range*.003;
        FVector Target=Hoop+Error.GetSafeNormal()*FMath::Max(0.,Offset-Forgiveness);
        // Aim through the shooter's square. Unfold the second leg of the
        // trajectory using the same board restitution as the contact solver.
        // Physics still decides whether the ball clears the lip on both legs.
        const FVector Square(BoardFace,Hoop.Y,322.);
        const FVector Glass=Square-Eye;
        if(Position.X<Hoop.X-90. && Aim.X>.3 && Offset>6. &&
            (Aim*Glass.Size()-Glass).Size()<FMath::Min(6.,Glass.Size()*.011))
        {
            constexpr double Face=BoardFace-BallRadius;
            Target=FVector(Face+(Face-Hoop.X)/BoardBounce,Hoop.Y,Hoop.Z);
        }
        const FVector Travel=Target-Position;
        const double Arc=FMath::Max(88.,Travel.Size2D()*.225);
        const double Time=FMath::Sqrt(2.*(Arc+FMath::Max(0.,Travel.Z))/Gravity)
                         +FMath::Sqrt(2.*(Arc+FMath::Max(0.,-Travel.Z))/Gravity);
        const FVector Toss=Travel/Time+FVector(0,0,.5*Gravity*Time);
        const FVector Free=Aim*645.+FVector(0,0,252.);
        Velocity=FMath::Lerp(Toss,Free,FMath::SmoothStep(.035,.14,Offset/FMath::Max(1.,Range)));
        Spin=(Velocity ^ FVector::UpVector).GetSafeNormal()*12.;
    }

    // Resolve the sphere against a surface normal. Only inward motion can
    // produce a new impulse or a sound, so a resting contact stays quiet.
    void RecordImpact(double Speed,ECourtSound Surface)
    {
        if (Speed<=Impact) return;
        HitSurface=Surface;
        Impact=Speed;
    }

    void Bounce(FVector Normal,double Depth,double Restitution,ECourtSound Surface=ECourtSound::Fence)
    {
        if (Depth<=0.) return;
        Position+=Normal*Depth;
        const double Inward=-(Velocity|Normal);
        if (Inward<=0.) return;
        if(bShot && Surface==ECourtSound::Board) bBoardHit=true;
        RecordImpact(Inward,Surface);
        Velocity+=Normal*((1.+Restitution)*Inward);
    }

    void Contact(FVector Nearest,double Radius,double Restitution,ECourtSound Surface)
    {
        const FVector Delta=Position-Nearest;
        if (Delta.SizeSquared()>=Radius*Radius) return;
        const double Dist=Delta.Size();
        if (Dist>UE_SMALL_NUMBER) Bounce(Delta/Dist,Radius-Dist,Restitution,Surface);
    }

    void Step(double Dt)
    {
        using namespace Vectra::Patio;
        const FVector Before=Position;
        if(Pass==EPass::Rolling)
        {
            // Coast to the mark with constant deceleration and no auto-pickup.
            const double T=FMath::Min(1.,Dt/RollLeft);
            Position=FMath::Lerp(Position,ReturnTo,T*(2.-T));
            const FVector Roll=FVector::UpVector ^ (Position-Before);
            if(!Roll.IsNearlyZero()) Rotation=(FQuat(Roll.GetSafeNormal(),Roll.Size()/BallRadius)*Rotation).GetNormalized();
            RollLeft-=Dt;
            if(RollLeft<=0.)
            {
                Velocity=Spin=FVector::ZeroVector;
                Pass=EPass::Ready;
                bInPlay=false;
            }
            return;
        }
        Position+=Velocity*Dt-FVector(0,0,.5*Gravity*Dt*Dt);
        Velocity.Z-=Gravity*Dt;

        // Closest point on the hoop's centreline gives continuous torus
        // contact even between the visible segments of the orange rim.
        const FVector Radial=(Position-Hoop).GetSafeNormal2D();
        if (!Radial.IsNearlyZero())
            Contact(Hoop+Radial*HoopRadius,BallRadius+WireRadius,.63,ECourtSound::Rim);
        Contact({FMath::Clamp(Position.X,BoardFace,BoardFace+6.),
                 FMath::Clamp(Position.Y,Hoop.Y-77.,Hoop.Y+77.),
                 FMath::Clamp(Position.Z,280.,385.5)},BallRadius,BoardBounce,ECourtSound::Board);
        Contact({PoleX,Hoop.Y,FMath::Clamp(Position.Z,Grade,331.)},
            BallRadius+(Position.Z<114. ? 10. : 6.),.59,ECourtSound::Fence);

        if (bShot && Before.Z>Hoop.Z && Position.Z<=Hoop.Z && Velocity.Z<0.)
        {
            const double At=(Before.Z-Hoop.Z)/(Before.Z-Position.Z);
            const FVector Cross=FMath::Lerp(Before,Position,At);
            if (FVector::Dist2D(Cross,Hoop)<=HoopRadius-WireRadius-BallRadius)
            {
                ++Baskets;
                Round.Resolve(true,bBoardHit);
                Run=FMath::Min(RecordLimit,Run+1);
                Best=FMath::Max(Best,Run);
                bLastBank=bBoardHit;
                bShot=false;
                NetAge=0.;
                // The strings slow and centre the falling ball.
                Velocity.X*=.19;
                Velocity.Y*=.19;
                Velocity.Z*=.78;
                Spin*=.4;
            }
        }

        // Fences, gate sill and the lip of the planter keep low rebounds
        // within walking reach. A high miss over the fence returns at grade.
        // Prevent ball from clipping through the apartment exterior wall & window.
        if (Position.Z<310. && Before.X>=104. && Position.X-BallRadius<104. && Position.Y<560.)
            Bounce({1,0,0},104.+BallRadius-Position.X,.56);
        if (Position.Z<333. && Position.Y>264. && Before.X<=1179.)
            Bounce({-1,0,0},Position.X+BallRadius-1176.,.45);
        else if (Position.Z<89. && FGarageRoute49::RailContact(Position.Y,BallRadius) && Before.X<=1179.)
            Bounce({-1,0,0},Position.X+BallRadius-1176.,.54);
        if (Position.Z<186. && FMath::Abs(Before.Y)<810.)
        {
            Bounce({0,-1,0},Position.Y+BallRadius-807.,.64);
            Bounce({0,1,0},-807.+BallRadius-Position.Y,.64);
        }
        if (Position.Z<106. && Before.X>=327.)
            Bounce({1,0,0},335.+BallRadius-Position.X,.54);
        if (Position.Z<10. && Position.Y<410. && Position.Y>-425.)
        {
            const bool InPocket=Position.Y>=-311. && Position.Y<=-159.;
            const double Edge=InPocket ? 482. : 418.;
            if (Before.X>=Edge && Before.Y<410. && Before.Y>-425. &&
                (!InPocket || (Before.Y>=-311. && Before.Y<=-159.)))
                Bounce({1,0,0},Edge+BallRadius-Position.X,.44);
            else if (InPocket && Position.X<418. && Before.X>=418. && (Before.Y>-159. || Before.Y<-311.))
                Bounce({1,0,0},418.+BallRadius-Position.X,.44);
            else if (Before.Y>=410. && Position.X<418.) Bounce({0,1,0},410.+BallRadius-Position.Y,.44);
            else if (Before.Y<=-425. && Position.X<418.) Bounce({0,-1,0},Position.Y+BallRadius+425.,.44);
            else if (InPocket && Position.X>=418. && Position.X<482.)
            {
                if (Before.Y>-159.) Bounce({0,1,0},-159.+BallRadius-Position.Y,.44);
                else if (Before.Y<-311.) Bounce({0,-1,0},Position.Y+BallRadius+311.,.44);
            }
        }

        const double Floor=GroundContact(Position);
        if (Position.Z<Floor-18.) { ReturnBall(); return; }
        if (Position.Z<=Floor)
        {
            Miss();
            // Only a legal attempt earns a return. Keep the shot itself under
            // normal gravity and collisions through the first floor contact.
            if(Pass==EPass::OnLanding || Pass==EPass::Rebound)
            {
                if(Position.X<422. || Position.X>BoardFace || Position.Y<290. || Position.Y>795.)
                {
                    ReturnBall(true);
                    return;
                }
                Position.Z=Floor;
                RecordImpact(-Velocity.Z,ECourtSound::Ground);
                if(Pass==EPass::OnLanding)
                {
                    Pass=EPass::Rebound;
                    const FVector Travel=ReturnTo-Position;
                    const double Time=FMath::Clamp(Travel.Size2D()/440.,.38,1.);
                    RollLeft=.55;
                    Velocity=Travel/(Time+.5*RollLeft);
                    Velocity.Z=.5*Gravity*Time;
                    Spin=(FVector::UpVector ^ Velocity)/BallRadius;
                }
                else Pass=EPass::Rolling;
                return;
            }
            if (Position.X<327. || Position.X>1179. || FMath::Abs(Position.Y)>=810. ||
                (Position.X<418. && Position.Y<410. && Position.Y>-425.) ||
                (Position.X<482. && Position.Y<-159. && Position.Y>-311.))
            {
                ReturnBall();
                return;
            }
            Position.Z=Floor;
            if (Velocity.Z< -48.)
            {
                RecordImpact(-Velocity.Z,ECourtSound::Ground);
                Velocity.Z*=-.72;
                Velocity.X*=.8;
                Velocity.Y*=.8;
            }
            else
            {
                Velocity.Z=0.;
                Velocity*=FMath::Exp(-1.65*Dt);
                if (Velocity.Size2D()<5.)
                {
                    Velocity=FVector::ZeroVector;
                    bInPlay=false;
                }
            }
            Spin=(FVector::UpVector ^ Velocity)/BallRadius;
        }
        const double Speed=Spin.Size();
        if (Speed>UE_SMALL_NUMBER)
            Rotation=(FQuat(Spin/Speed,Speed*Dt)*Rotation).GetNormalized();
    }
};

void Vectra::FPatioCourt::Setup(AActor* Office,UStaticMesh* Cube,UStaticMesh* Cylinder,UStaticMesh* Sphere,
                               UMaterialInterface* Paint)
{
    if (Scene || !Office || !Cube || !Cylinder || !Sphere || !Paint) return;
    Scene=MakeShared<FCourtScene>();
    Scene->Office=Office;
    Patio::FMeshes Meshes{Office,Cube,Cylinder,Paint,{}};
    Scene->Ball=Meshes.Group();
    Scene->Net=Meshes.Group();
    Scene->Gate=Meshes.Group();
    Scene->Net->SetRelativeLocation(Patio::Hoop);
    Meshes.BuildGate(Scene->Gate.Get());
    Meshes.BuildSurface();
    Meshes.BuildHoop(Scene->Net.Get());
    Scene->Leather=Meshes.BuildBall(Scene->Ball.Get(),Sphere);
    Scene->Dressing.Build(Meshes);
    Scene->Record.Build(Meshes);
    Reset();
    for (auto* Batch : Meshes.Batches) Batch->RegisterComponent();
}

void Vectra::FPatioCourt::Reset()
{
    if (!Scene) return;
    Scene->LastGateOpen=Scene->bOpen=false;
    Scene->Baskets=Scene->Shots=Scene->Run=Scene->Best=Scene->DribbleCount=0;
    Scene->SetChallenge(CourtPlay::EMode::Free);
    Scene->SetSkin(0);
    Scene->Refresh(false);
    Scene->bLastBank=false;
    Scene->LastEye=FVector::ZeroVector;
    Scene->NetAge=1.;
    Scene->Slide=Scene->SoundDelay=Scene->Impact=0.;
    Scene->ReturnBall();
    if (Scene->Gate.IsValid()) Scene->Gate->SetRelativeLocation(Patio::GateCenter);
    if (Scene->Net.IsValid()) Scene->Net->SetRelativeScale3D(FVector::OneVector);
}

void Vectra::FPatioCourt::Tick(float Delta,AWorkshopPawn* Walker,bool bReducedMotion,bool bMuted,bool bNight)
{
    if (!Scene || !Walker || !Scene->Office.IsValid()) return;
    auto& S=*Scene;
    const double Dt=FMath::Clamp(double(Delta),0.,.25);
    const double Target=S.bOpen ? 1. : 0.;
    if (S.LastGateOpen!=S.bOpen)
    {
        S.LastGateOpen=S.bOpen;
        if (!bMuted) PlayGate(Walker->GetWorld(),S.Gate.Get(),S.bOpen,bReducedMotion ? 0.f : float(FMath::Abs(Target-S.Slide)/1.9));
    }
    if (S.Slide!=Target && S.Gate.IsValid())
    {
        S.Slide=bReducedMotion ? Target : FMath::FInterpConstantTo(S.Slide,Target,Dt,1.9);
        S.Gate->SetRelativeLocation(Patio::GateCenter-FVector(0,130.*FMath::SmoothStep(0.,1.,S.Slide),0));
    }
    Walker->bCourtAccess=S.bOpen && S.Slide>=.98;
    Walker->bHoldingBall=S.bHeld;
    const FVector Eye=Walker->EyeLocation()-S.Office->GetActorLocation();
    S.LastEye=Eye;
    S.CatchDelay=FMath::Max(0.,S.CatchDelay-Dt);
    S.SoundDelay=FMath::Max(0.,S.SoundDelay-Dt);
    if (S.HandSound.IsSet())
    {
        if (!bMuted) PlayCourtImpact(Walker->GetWorld(),.78f,S.HandSound.GetValue());
        S.HandSound.Reset();
    }
    if (S.bHeld)
    {
        const FRotator View=Walker->GetControlRotation();
        S.Position=FCourtScene::Hand(Eye,View.Vector());
        S.Rotation=View.Quaternion()*FRotator(4.,-15.,26.).Quaternion();
        const auto* PC=Cast<APlayerController>(Walker->GetController());
        const bool Active=Eye.X>=360. && PC && !PC->bShowMouseCursor && PC->IsInputKeyDown(Walker->Bindings.Pointer(EKeys::RightMouseButton));
        S.Dribble(Dt,Active,bReducedMotion,bMuted,Walker->GetWorld());
        S.PlaceBall();
    }
    else if (S.bInPlay && Dt>0.)
    {
        // At most ~4 cm per substep at a normal throw speed.
        const int32 Steps=FMath::CeilToInt(Dt*240.);
        const int32 BeforeScore=S.Baskets;
        S.Impact=0.;
        for (int32 I=0;I<Steps && S.bInPlay;++I) S.Step(Dt/Steps);
        S.PlaceBall();
        const double Gain=1./(1.+FVector::DistSquared(Eye,S.Position)/640000.);
        if (!bMuted && S.Baskets>BeforeScore)
            PlayCourtImpact(Walker->GetWorld(),float(Gain),ECourtSound::Net,S.Office.Get(),Patio::Hoop);
        if (!bMuted && S.SoundDelay<=0. && S.Impact>42.)
        {
            const double Level=FMath::Min(1.,S.Impact/610.)*Gain;
            PlayCourtImpact(Walker->GetWorld(),float(Level),S.HitSurface,S.Office.Get(),S.Position);
            S.SoundDelay=.095;
        }
    }
    S.Refresh(bNight);
    if (S.NetAge<.65 && S.Net.IsValid())
    {
        S.NetAge=FMath::Min(.65,S.NetAge+Dt);
        const double Pull=bReducedMotion ? 0. : FMath::Sin(15.*S.NetAge)*FMath::Exp(-6.*S.NetAge);
        S.Net->SetRelativeScale3D(FVector(1.-.1*Pull,1.-.1*Pull,1.+.42*Pull));
    }
}

bool Vectra::FPatioCourt::AtGate(FVector Eye,FVector Aim) const
{
    return Scene && Scene->AtGate(Eye,Aim);
}

FString Vectra::FPatioCourt::Prompt(FVector Eye,FVector Aim) const
{
    if (!Scene) return {};
    if (Held()) return TEXT("Drop basketball");
    if (Scene->CanCatch(Eye,Aim))
        return Scene->Pass==FCourtScene::EPass::Ready ? TEXT("Take return ball") : TEXT("Pick up basketball");
    if (Scene->AtGate(Eye,Aim)) return Scene->bOpen ? TEXT("Close patio gate") : TEXT("Open patio gate");
    return {};
}

bool Vectra::FPatioCourt::Use(FVector Eye,FVector Aim)
{
    if (!Scene) return false;
    if (Held()) Scene->Release(Eye,Aim,false);
    else if (Scene->CanCatch(Eye,Aim))
    {
        Scene->bHeld=true;
        Scene->HandSound=ECourtSound::Gather;
        Scene->Miss();
        Scene->Pass=FCourtScene::EPass::None;
        Scene->bInPlay=false;
    }
    else if (Scene->AtGate(Eye,Aim)) Scene->bOpen=!Scene->bOpen;
    else return false;
    return true;
}

bool Vectra::FPatioCourt::Shoot(FVector Eye,FVector Aim)
{
    if (!Held()) return false;
    if(Scene->Round.Finished()) Scene->SetChallenge(CourtPlay::EMode::Free);
    if(!Scene->Round.Begin(Eye.X,Eye.Y)) return false;
    Scene->Release(Eye,Aim,true);
    return true;
}

bool Vectra::FPatioCourt::Held() const { return Scene && Scene->bHeld; }
bool Vectra::FPatioCourt::GateOpen() const { return Scene && Scene->bOpen && Scene->Slide>=.98; }
void Vectra::FPatioCourt::SetGate(bool Open) { if (Scene) Scene->bOpen=Open; }
int32 Vectra::FPatioCourt::Score() const { return Scene ? Scene->Baskets : 0; }
bool Vectra::FPatioCourt::Dribbling() const { return Scene && Scene->bDribbling; }
int32 Vectra::FPatioCourt::Dribbles() const { return Scene ? Scene->DribbleCount : 0; }
int32 Vectra::FPatioCourt::Attempts() const { return Scene ? Scene->Shots : 0; }
int32 Vectra::FPatioCourt::Streak() const { return Scene ? Scene->Run : 0; }
int32 Vectra::FPatioCourt::BestStreak() const { return Scene ? Scene->Best : 0; }
void Vectra::FPatioCourt::RestoreBest(int32 SavedBest)
{
    if(Scene) Scene->Best=FMath::Max(Scene->Run,FMath::Clamp(SavedBest,0,Patio::RecordLimit));
}

bool Vectra::FPatioCourt::ToggleFreeThrows()
{
    if(!Held()) return false;
    Scene->SetChallenge(ModeIndex()==0 ? CourtPlay::EMode::Stripe : CourtPlay::EMode::Free);
    return true;
}

bool Vectra::FPatioCourt::FreeThrows() const { return Scene && Scene->Round.Mode==CourtPlay::EMode::Stripe; }
void Vectra::FPatioCourt::NextRound()
{
    if(Held()) Scene->SetChallenge(CourtPlay::EMode((ModeIndex()+1)%5));
}
void Vectra::FPatioCourt::NextSkin() { if(Held()) Scene->SetSkin((Scene->Skin+1)%3); }
int32 Vectra::FPatioCourt::SkinIndex() const { return Scene ? Scene->Skin : 0; }
int32 Vectra::FPatioCourt::ModeIndex() const { return Scene ? int32(Scene->Round.Mode) : 0; }
int32 Vectra::FPatioCourt::RoundAttempts() const { return Scene ? Scene->Round.Taken : 0; }
int32 Vectra::FPatioCourt::RoundMakes() const { return Scene ? Scene->Round.Made : 0; }
bool Vectra::FPatioCourt::RoundComplete() const { return Scene && Scene->Round.Finished(); }

FString Vectra::FPatioCourt::ChallengeHint() const
{
    using CourtPlay::EMode;
    if(!ModeIndex()) return {};
    const auto& S=*Scene;
    const auto& R=S.Round;
    const TCHAR* Names[]={TEXT(""),TEXT("Free throws"),TEXT("Threes"),TEXT("Around the World"),TEXT("Trick shots")};
    const int32 Goals=R.Mode==EMode::Tricks ? 3 : 5;
    const int32 Limit=R.Mode==EMode::Tricks || R.Mode==EMode::World ? 10 : 5;
    const TCHAR* Name=Names[ModeIndex()];
    if(R.Finished())
        return FString::Printf(TEXT("%s    /    %d of %d in %d shots    /    Next shot is free play"),Name,R.Made,Goals,R.Taken);
    const TCHAR* Action=TEXT("Pick up the ball");
    if(S.bHeld)
    {
        const bool Legal=R.Legal(S.LastEye.X,S.LastEye.Y);
        if(R.Mode==EMode::Stripe) Action=Legal ? TEXT("Aim at the rim") : TEXT("Stand on the orange arrow");
        if(R.Mode==EMode::Threes) Action=Legal ? TEXT("Aim at the rim") : TEXT("Step behind the lit arc");
        if(R.Mode==EMode::World) Action=Legal ? TEXT("Aim at the rim") : TEXT("Find the lit circle");
        if(R.Mode==EMode::Tricks)
        {
            if(!R.Made) Action=Legal ? TEXT("Bank off the square") : TEXT("Step inside the court");
            else if(R.Made==1) Action=Legal ? TEXT("Make it without glass") : TEXT("Go to the lit circle");
            else Action=Legal ? TEXT("Three without glass") : TEXT("Step behind the lit arc");
        }
    }
    else if(R.Pending()) Action=TEXT("Shot in flight");
    else if(S.Pass==FCourtScene::EPass::Ready) Action=TEXT("Collect at your last spot");
    else if(S.Pass!=FCourtScene::EPass::None) Action=TEXT("Ball returning");
    return FString::Printf(TEXT("%s   %d/%d    /    %d shots left    /    %s"),Name,R.Made,Goals,Limit-R.Taken,Action);
}

bool Vectra::FPatioCourt::LastBasketBanked() const { return Scene && Scene->bLastBank; }
FVector Vectra::FPatioCourt::BallLocation() const { return Scene ? Scene->Position : Patio::Start; }
