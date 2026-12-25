#pragma once
#include "KitchenGeometry.h"
#include "Misc/FileHelper.h"
#include "Serialization/MemoryReader.h"

// The actor exists only on the observer's machine. Geometry and motion are
// cosmetic. Contact, reach, locks and inventory always use the host simulation.
struct FVisitFounder
{
    TWeakObjectPtr<AActor> Body;
    UProceduralMeshComponent* Part[8]{};
    FVector Feet=FVector::ZeroVector;
    double Scale=1.,Width=1.,Heading=0.,Look=0.,Stride=0.,Speed=0.,Work=0.;
    int32 Style=-1;
    bool Visible=false;
    void Clear()
    {
        if(Body.IsValid() && Body->GetWorld() && !Body->GetWorld()->bIsTearingDown) Body->Destroy();
        Body.Reset();
        Style=-1; Visible=false;
        Work=Speed=Stride=0.;
    }
    ~FVisitFounder(){Clear();}
    bool Create(UWorld* World,UMaterialInterface* Material,uint8 Id)
    {
        Clear();
        if(Id>=4 || !Material) return false;
        TArray<uint8> Bytes;
        if(!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/FString::Printf(TEXT("Founders/Cast%d.sev"),Id)))) return false;
        FMemoryReader R(Bytes);
        uint32 Magic=0,Sections=0;
        float Size=0,Build=0;
        R<<Magic<<Size<<Build<<Sections;
        if(R.IsError() || Magic!=0x31564553u || !(Size>.9f && Size<1.1f && Build>.8f && Build<1.2f) || !Sections || Sections>128) return false;
        AActor* Model=World->SpawnActor<AActor>();
        if(!Model) return false;
        Body=Model;
        Model->SetActorHiddenInGame(true);
        auto* Base=NewObject<USceneComponent>(Model);
        Model->SetRootComponent(Base);
        Base->SetMobility(EComponentMobility::Movable);
        Base->RegisterComponent();
        for(auto& P:Part)
        {
            P=NewObject<UProceduralMeshComponent>(Model);
            P->SetupAttachment(Base);
            P->SetMobility(EComponentMobility::Movable);
            P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            P->SetCanEverAffectNavigation(false);
            P->SetLightingChannels(true,true,false);
            P->RegisterComponent();
        }
        int32 Counts[8]{};
        for(uint32 J=0;J<Sections;++J)
        {
            uint8 Bone=0,Kind=0,Red=0,Green=0,Blue=0;
            uint32 N=0,M=0;
            R<<Bone<<Kind<<Red<<Green<<Blue<<N<<M;
            if(R.IsError() || Bone>=8 || Kind>5 || !N || N>65535 || !M || M%3 || M>500000 ||
               R.TotalSize()-R.Tell()<9*N+2*M) return false;
            KitchenGeometry::FShape Mesh;
            Mesh.Points.Reserve(N);Mesh.Normals.Reserve(N);Mesh.Indices.Reserve(M);
            for(uint32 K=0;K<N;++K)
            {
                int16 X,Y,Z;
                int8 NX,NY,NZ;
                R<<X<<Y<<Z<<NX<<NY<<NZ;
                Mesh.Points.Emplace(X*.01,Y*.01,Z*.01);
                const FVector Normal=FVector(NX,NY,NZ).GetSafeNormal(1.e-6,FVector::UpVector);
                Mesh.Normals.Add(Normal);
                const FVector Tangent=(FMath::Abs(Normal.Z)<.98 ? FVector::UpVector : FVector::ForwardVector)^Normal;
                Mesh.Tangents.Emplace(Tangent.GetSafeNormal(),false);
                Mesh.UV.Emplace(Y*.0004,Z*.0004);
            }
            for(uint32 K=0;K<M;++K)
            {
                uint16 Index;
                R<<Index;
                if(Index>=N) return false;
                Mesh.Indices.Add(Index);
            }
            if(R.IsError()) return false;
            auto* P=Part[Bone];
            const int32 Section=Counts[Bone]++;
            P->CreateMeshSection(Section,Mesh.Points,Mesh.Indices,Mesh.Normals,Mesh.UV,TArray<FColor>(),Mesh.Tangents,false);
            auto* Finish=UMaterialInstanceDynamic::Create(Material,P);
            Finish->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromPow22Color(FColor(Red,Green,Blue)));
            Finish->SetScalarParameterValue(TEXT("Metallic"),Kind==1 ? .65f : 0.f);
            Finish->SetScalarParameterValue(TEXT("Roughness"),Kind==0 ? .77f : Kind==1 || Kind==4 ? .3f : .58f);
            Finish->SetScalarParameterValue(TEXT("Fabric"),Kind==0 ? .63f : 0.f);
            Finish->SetScalarParameterValue(TEXT("Detail"),Kind==0 ? .07f : .025f);
            P->SetMaterial(Section,Finish);
        }
        for(int32 C:Counts) if(!C) return false;
        if(R.Tell()!=R.TotalSize()) return false;
        Style=Id; Scale=Size;Width=Build;
        Model->SetActorScale3D(FVector(Scale));
        UE_LOG(LogTemp,Display,TEXT("VISIT_FOUNDER_READY look=%u joints=8 sections=%u"),Id,Sections);
        return true;
    }
    void Pose(FVector Ground,FRotator Aim,FVector Camera,double Dt,double Clock,bool Hands,bool Reach,bool Reduced,int32 Emote=0)
    {
        if(!Body.IsValid() || Style<0) return;
        Dt=FMath::Clamp(Dt,.001,.09);
        const FVector Before=Feet;
        const bool Snap=!Visible || FVector::DistSquared(Feet,Ground)>10000.;
        Feet=Snap ? Ground : FMath::Lerp(Feet,Ground,1.-FMath::Exp(-23.*Dt));
        Heading=Snap ? Aim.Yaw : Heading+FMath::FindDeltaAngleDegrees(Heading,Aim.Yaw)*(1.-FMath::Exp(-14.*Dt));
        Look=FMath::FInterpTo(Look,FMath::Clamp(Aim.Pitch,-44.,42.),Dt,12.);
        const FVector Travel=Snap ? FVector::ZeroVector : Feet-Before;
        const double Distance=Travel.Size2D();
        Speed=FMath::FInterpTo(Speed,FMath::Min(1.,Distance/(Dt*170.)),Dt,12.);
        Stride+=Distance*.040;
        Work=FMath::FInterpTo(Work,Hands || Reach ? 1. : 0.,Dt,9.);
        const FRotator Turn(0.,Heading,0.);
        const bool Show=FVector::Dist2D(Camera,Feet)>43. || FMath::Abs(Camera.Z-Feet.Z-145.)>145.;
        Body->SetActorLocationAndRotation(Feet,Turn);
        if(Show!=Visible) Body->SetActorHiddenInGame(!Show);
        Visible=Show;
        if(!Show) return;
        const FVector Local=Turn.UnrotateVector(Travel.GetSafeNormal2D());
        const double Phase=FMath::Sin(Stride)*Speed;
        const double Breath=Reduced ? 0. : .38*FMath::Sin(Clock*2.3);
        const FVector Rise(0.,0.,Breath+(Reduced ? 0. : 1.4*Speed*FMath::Square(FMath::Cos(Stride))));
        auto Rotate=[&](int32 Slot,FVector Pivot,FQuat Q,FVector Offset)
        {
            Part[Slot]->SetRelativeLocationAndRotation(Pivot-Q.RotateVector(Pivot)+Offset,Q);
        };
        Part[0]->SetRelativeLocation(Rise);
        Rotate(1,FVector(1.,0.,144.),FRotator(Look*.69,FMath::Clamp(FMath::FindDeltaAngleDegrees(Heading,Aim.Yaw),-25.,25.),0.).Quaternion(),Rise);
        for(int32 Side=0;Side<2;++Side)
        {
            const double S=Side ? -1. : 1.;
            const int32 Arm=2+2*Side;
            const FVector Shoulder(0.,19.*S*Width,125.),Elbow(-1.,24.43*S*Width,99.6);
            const double Swing=Phase*S*Local.X;
            FQuat Upper=FRotator(-18.*Swing*(1.-Work)+Work*(Hands ? 28. : 40.),0.,S*Work*7.).Quaternion();
            FQuat Bend=FRotator(Work*(Hands ? 53. : 24.)+5.*Speed,0.,0.).Quaternion();
            // Expressive co-op wave / celebration on right arm (Side == 0).
            if(Side==0 && Emote==1)
            {
                const double Wave=Reduced ? 12. : FMath::Sin(Clock*9.5)*22.;
                Upper=FRotator(132.,0.,-22.-Wave*.4).Quaternion();
                Bend=FRotator(24.,0.,-Wave).Quaternion();
            }
            else if(Side==0 && Emote==2)
            {
                const double Bob=Reduced ? 0. : FMath::Sin(Clock*6.0)*5.;
                Upper=FRotator(72.+Bob,0.,-10.).Quaternion();
                Bend=FRotator(58.,0.,0.).Quaternion();
            }
            Rotate(Arm,Shoulder,Upper,Rise);
            Rotate(Arm+1,Elbow,Upper*Bend,Rise+Shoulder+Upper.RotateVector(Elbow-Shoulder)-Elbow);
            const FQuat Leg=FRotator(16.*Swing,0.,-12.*Phase*S*Local.Y).Quaternion();
            const double Lift=FMath::Max(0.,S*FMath::Cos(Stride))*Speed*5.;
            Rotate(6+Side,FVector(0.,9.*S*Width,86.),Leg,FVector(0.,0.,Lift));
        }
    }
};
