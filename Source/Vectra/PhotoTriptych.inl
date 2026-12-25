// Included in Vectra::AfterHours. One removable set of prints per album.
// No changes to the apartment's shared paint, cotton or walnut batches.
struct FTriptych
{
    TWeakObjectPtr<UProceduralMeshComponent> Panels;
    TWeakObjectPtr<UMaterialInstanceDynamic> Ink;
    FVector2D ImageSize=FVector2D::ZeroVector;

    FTriptych()=default;
    FTriptych(const FTriptych&)=delete;
    FTriptych& operator=(const FTriptych&)=delete;
    ~FTriptych() { Clear(); }

    void Clear()
    {
        // During level teardown the room already owns component cleanup.
        if(auto* Mesh=Panels.Get())
        {
            auto* Room=Mesh->GetOwner();
            auto* World=Mesh->GetWorld();
            if(IsValid(Room) && !Room->IsActorBeingDestroyed() && IsValid(World) && !World->bIsTearingDown)
                Mesh->DestroyComponent();
        }
        Panels.Reset();
        Ink.Reset();
        ImageSize=FVector2D::ZeroVector;
    }

    bool Show(AActor* Office,UTexture* Photo)
    {
        if(!IsValid(Office) || Office->IsActorBeingDestroyed() || !IsValid(Office->GetRootComponent()) ||
            !IsValid(Office->GetWorld()) || Office->GetWorld()->bIsTearingDown || !IsValid(Photo)) return false;
        const FVector2D Size(Photo->GetSurfaceWidth(),Photo->GetSurfaceHeight());
        if(Size.X<2. || Size.Y<2.) return false;
        if(Panels.IsValid() && Ink.IsValid() && Panels->GetAttachParent()==Office->GetRootComponent() &&
            ImageSize.Equals(Size))
        {
            Ink->SetTextureParameterValue(TEXT("SlateUI"),Photo);
            return true;
        }
        Clear();
        auto* Sheet=LoadObject<UMaterialInterface>(nullptr,
            TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Opaque.Widget3DPassThrough_Opaque"));
        if(!Sheet) return false;
        auto* Mesh=NewObject<UProceduralMeshComponent>(Office);
        auto* Material=UMaterialInstanceDynamic::Create(Sheet,Mesh);
        if(!Material) return false;
        Material->SetVectorParameterValue(TEXT("TintColorAndOpacity"),FLinearColor::White);
        Material->SetVectorParameterValue(TEXT("BackColor"),FLinearColor::Black);
        Material->SetTextureParameterValue(TEXT("SlateUI"),Photo);
        Mesh->SetupAttachment(Office->GetRootComponent());
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetCastShadow(false);
        Mesh->SetAffectDynamicIndirectLighting(false);
        Mesh->SetMaterial(0,Material);

        // The original mountains reach x=-424.19. Return all four edges
        // into the mat at x=-425.70 to cover them even from the doorway.
        constexpr double Face=-424.04,Back=-425.84,Step=45.,HalfW=16.8,HalfH=26.8;
        // Crop once in wall space. A feature behind either frame gap
        // continues at its true position on the next sheet. Sample texel
        // centres at the outer boundaries so the opposite edge cannot wrap.
        const double PixelsPerCM=FMath::Min((Size.X-1.)/(2.*(Step+HalfW)),(Size.Y-1.)/(2.*HalfH));
        const auto UVAt=[&](FVector P)
        {
            // Looking down -X, room +Y is screen left.
            return FVector2D(.5-P.Y*PixelsPerCM/Size.X,.5-(P.Z-155.)*PixelsPerCM/Size.Y);
        };
        TArray<FVector> Points,Normals;
        TArray<FVector2D> UV;
        TArray<int32> Indices;
        Points.Reserve(60);
        Normals.Reserve(60);
        UV.Reserve(60);
        Indices.Reserve(90);
        const auto Quad=[&](FVector A,FVector B,FVector C,FVector D)
        {
            const int32 Start=Points.Num();
            const FVector N=((B-A)^(D-A)).GetSafeNormal();
            for(const FVector& P:{A,B,C,D})
            {
                Points.Add(P);
                Normals.Add(N);
                UV.Add(UVAt(P));
            }
            Indices.Append({Start,Start+2,Start+1,Start,Start+3,Start+2});
        };
        for(int32 I=-1;I<=1;++I)
        {
            const double Y=I*Step;
            const FVector Corners[]={{Face,Y+HalfW,155.+HalfH},{Face,Y-HalfW,155.+HalfH},
                {Face,Y-HalfW,155.-HalfH},{Face,Y+HalfW,155.-HalfH}};
            Quad(Corners[0],Corners[1],Corners[2],Corners[3]);
            const FVector Depth(Back-Face,0.,0.);
            for(int32 J=0;J<4;++J)
            {
                const FVector A=Corners[J],B=Corners[(J+1)%4];
                Quad(B,A,A+Depth,B+Depth);
            }
        }
        Mesh->CreateMeshSection(0,Points,Indices,Normals,UV,TArray<FColor>(),TArray<FProcMeshTangent>(),false);
        Mesh->RegisterComponent();
        Panels=Mesh;
        Ink=Material;
        ImageSize=Size;
        return true;
    }
};
