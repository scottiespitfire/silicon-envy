// Included in Vectra::Patio. Court paint is flat, with no collision or
// shadow geometry. Only the selected stance moves during a round.
struct FDressing
{
    TWeakObjectPtr<UProceduralMeshComponent> Stance;
    TWeakObjectPtr<UMaterialInstanceDynamic> ArcPaint,Window;
    TWeakObjectPtr<USpotLightComponent> Flood;
    int32 Selected=INDEX_NONE;
    bool ArcOn=false,LightOn=false;

    static FLinearColor BallColor(int32 Skin)
    {
        if(Skin==1) return {.071f,.452f,.789f};
        if(Skin==2) return {.873f,.743f,.513f};
        return {.692f,.14f,.024f};
    }

    void Build(FMeshes& M)
    {
        using FShape=KitchenGeometry::FShape;
        // Existing lane lines end at Grade + .205. Successive single-sided
        // coats sit above that plane, including where two lines cross.
        auto Paint=[&](const FShape& Shape,FLinearColor Color,float Glow,bool Hidden=false)
        {
            auto* Mesh=NewObject<UProceduralMeshComponent>(M.Owner);
            auto* Coat=UMaterialInstanceDynamic::Create(M.Paint,Mesh);
            Coat->SetVectorParameterValue(TEXT("Color"),Color);
            Coat->SetScalarParameterValue(TEXT("Roughness"),.86f);
            Coat->SetScalarParameterValue(TEXT("Stone"),.41f);
            Coat->SetScalarParameterValue(TEXT("World"),1.f);
            Coat->SetScalarParameterValue(TEXT("Detail"),.51f);
            Coat->SetScalarParameterValue(TEXT("Emission"),Glow);
            KitchenGeometry::FBuilder B{M.Owner,M.Paint,nullptr};
            B.Configure(Mesh,M.Owner->GetRootComponent(),Coat);
            Mesh->SetLightingChannels(false,false,true);
            Mesh->SetAffectDistanceFieldLighting(false);
            Mesh->SetAffectDynamicIndirectLighting(false);
            Mesh->SetVisibleInRayTracing(false);
            Mesh->SetVisibility(!Hidden);
            Shape.Write(Mesh);
            Mesh->RegisterComponent();
            return Mesh;
        };
        // Rows advance from outer to inner radius. In the plane of the
        // court this winds the triangles toward an observer above them.
        auto Band=[](FShape& Mesh,FVector Center,double Inner,double Outer,double StartAngle,
            double Span,int32 Steps)
        {
            for(int32 Row=0;Row<2;++Row)
            for(int32 I=0;I<=Steps;++I)
            {
                const FVector R=Circle(StartAngle+Span*I/Steps);
                Mesh.Vertex(Center+R*(Row ? Inner : Outer),FVector::UpVector,
                    FVector(-R.Y,R.X,0.),I,Steps,Row);
            }
        };
        const auto& Spots=Vectra::CourtPlay::Marks;
        FShape Marks;
        for(const auto& Spot:Spots)
        {
            const FVector Center(Spot.X,Spot.Y,Grade+.27);
            // Four faded corner strokes leave the old orange chevron clear.
            for(int32 K=0;K<4;++K)
                Band(Marks,Center,22.4,25.1,K*.5*UE_DOUBLE_PI+.29,.99,8);
        }
        Paint(Marks,{.373f,.559f,.515f},.055f);

        // Intersect each edge of the 505 cm stripe with the sidelines.
        // Sampling in Y leaves the end caps square at Y=306 and Y=780.
        FShape Arc;
        constexpr int32 Steps=64;
        for(int32 Row=0;Row<2;++Row)
        for(int32 I=0;I<=Steps;++I)
        {
            const double Y=306.+474.*I/Steps,DY=Y-Hoop.Y;
            const double R=505.+(Row ? 2.25 : -2.25);
            const double DX=FMath::Sqrt(R*R-DY*DY);
            Arc.Vertex({Hoop.X-DX,Y,Grade+.26},FVector::UpVector,
                FVector(DY,DX,0.)/R,I,Steps,Row);
        }
        auto* Curve=Paint(Arc,{.47f,.60f,.565f},.055f);
        ArcPaint=CastChecked<UMaterialInstanceDynamic>(Curve->GetMaterial(0));

        // The outer edge is the legal radius for a marked shot. A solid
        // ring with four inner tabs also reads by shape in reduced contrast.
        FShape Target;
        Band(Target,{},37.5,43.,0.,2.*UE_DOUBLE_PI,64);
        for(int32 I=0;I<4;++I)
            Band(Target,{},28.,37.5,I*.5*UE_DOUBLE_PI-.101,.202,4);
        Stance=Paint(Target,{.518f,.922f,.105f},1.15f,true);

        // Extend the existing steel backstop upright at Y=-800+9*133.
        // Keep the flood head to the side of the backboard and high above
        // the rebound screen. The optical axis follows the housing.
        const FVector Post(1179.,397.,324.),Head(1160.,397.,446.);
        const FVector Aim=(FVector(753.,550.,Grade)-Head).GetSafeNormal();
        const FQuat Tilt=Aim.Rotation().Quaternion();
        auto* Steel=M.Finish({.056f,.091f,.102f});
        auto* Lip=M.Finish({.245f,.299f,.306f});
        auto* Diffuser=M.Finish({.58f,.625f,.61f});
        Window=CastChecked<UMaterialInstanceDynamic>(Diffuser->GetMaterial(0));
        FMeshes::Put(Steel,Post+FVector(0.,0.,61.),{6.,6.,123.});
        FMeshes::Put(Steel,{1170.,397.,446.},{23.,6.,5.});
        FMeshes::Put(Lip,Post+FVector(0.,0.,5.),{7.4,7.4,12.});
        FMeshes::Put(Lip,Post+FVector(0.,0.,124.),{7.2,7.2,2.});
        auto HeadPart=[&](FMeshes::FBatch* Batch,FVector Offset,FVector Size)
        {
            FMeshes::Put(Batch,Head+Tilt.RotateVector(Offset),Size,Tilt);
        };
        HeadPart(Steel,{0.,0.,0.},{8.,44.,21.});
        HeadPart(Lip,{4.05,0.,0.},{1.14,42.,19.});
        HeadPart(Diffuser,{4.8,0.,0.},{.54,39.,15.5});
        for(double Y:{-10.,0.,10.}) HeadPart(Steel,{5.21,Y,0.},{.44,.66,16.});
        HeadPart(Steel,{6.4,0.,10.09},{5.4,44.,.88});
        auto* Lamp=NewObject<USpotLightComponent>(M.Owner);
        Lamp->SetupAttachment(M.Owner->GetRootComponent());
        Lamp->SetMobility(EComponentMobility::Movable);
        Lamp->SetRelativeLocationAndRotation(Head+Aim*6.,Tilt);
        Lamp->SetLightingChannels(false,false,true);
        Lamp->SetCastShadows(false);
        Lamp->SetIndirectLightingIntensity(0.f);
        Lamp->bUseInverseSquaredFalloff=false;
        Lamp->SetLightFalloffExponent(1.5f);
        Lamp->SetLightColor({1.f,.841f,.638f});
        Lamp->SetSourceRadius(12.f);
        Lamp->SetAttenuationRadius(970.f);
        Lamp->SetInnerConeAngle(24.f);
        Lamp->SetOuterConeAngle(43.f);
        Lamp->SetIntensity(7.5f);
        Lamp->SetVisibility(false);
        Lamp->RegisterComponent();
        Flood=Lamp;
    }

    void Update(int32 ActiveMark,bool Deep,bool Night)
    {
        if(ActiveMark<0 || ActiveMark>=5) ActiveMark=INDEX_NONE;
        if(Selected!=ActiveMark && Stance.IsValid())
        {
            Selected=ActiveMark;
            if(Selected!=INDEX_NONE)
            {
                const auto& P=Vectra::CourtPlay::Marks[Selected];
                Stance->SetRelativeLocation({P.X,P.Y,Grade+.34});
            }
            Stance->SetVisibility(Selected!=INDEX_NONE);
        }
        if(Deep!=ArcOn && ArcPaint.IsValid())
        {
            ArcOn=Deep;
            ArcPaint->SetVectorParameterValue(TEXT("Color"),Deep ?
                FLinearColor(.518f,.922f,.105f) : FLinearColor(.47f,.60f,.565f));
            ArcPaint->SetScalarParameterValue(TEXT("Emission"),Deep ? 1.15f : .055f);
        }
        if(Night!=LightOn && Flood.IsValid() && Window.IsValid())
        {
            LightOn=Night;
            Window->SetScalarParameterValue(TEXT("Emission"),Night ? 4.2f : 0.f);
            Flood->SetVisibility(Night);
        }
    }
};
