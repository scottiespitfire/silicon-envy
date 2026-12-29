// Mounted to the two right-hand backstop uprights. Only refresh the
// two number faces when the streak changes, including on company load.
struct FRecordBoard
{
    TWeakObjectPtr<UTextRenderComponent> Now,Peak;
    int32 Prior=-1,Record=-1;
    void Build(FMeshes& M)
    {
        auto* Alloy=M.Finish({.135f,.185f,.19f});
        auto* Frame=M.Finish({.019f,.032f,.037f});
        auto* Inset=M.Finish({.008f,.014f,.017f});
        auto* Paint=M.Finish({.52f,.87f,.162f});
        CastChecked<UMaterialInstanceDynamic>(Paint->GetMaterial(0))->SetScalarParameterValue(TEXT("Emission"),.7f);
        for(double Z:{151.,217.})
            FMeshes::Put(Alloy,{1174.,725.,Z},{5.,151.,4.});
        FMeshes::Put(Frame,{1169.,725.,184.},{6.,142.,82.});
        FMeshes::Put(Paint,{1165.7,725.,223.},{1.,140.,1.9});
        for(double Y:{691.,759.})
            FMeshes::Put(Inset,{1165.8,Y,173.},{1.,64.,37.});
        auto* Unlit=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineMaterials/UnlitText.UnlitText"));
        auto Type=[&](double Y,double Z,float Size,const TCHAR* Caption,FColor Ink)
        {
            auto* Face=NewObject<UTextRenderComponent>(M.Owner);
            Face->SetMobility(EComponentMobility::Movable);
            Face->SetupAttachment(M.Owner->GetRootComponent());
            Face->SetRelativeLocationAndRotation(FVector(1164.,Y,Z),FRotator(0.,180.,0.));
            Face->SetCastShadow(false);
            Face->SetLightingChannels(false,false,true);
            Face->SetCanEverAffectNavigation(false);
            Face->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Face->SetHorizontalAlignment(EHTA_Center);
            Face->SetVerticalAlignment(EVRTA_TextCenter);
            if(Unlit) Face->SetTextMaterial(Unlit);
            Face->SetTextRenderColor(Ink);
            Face->SetWorldSize(Size);
            Face->SetText(FText::FromString(Caption));
            // Include the scoreboard's unlit material before its first draw.
            Face->PrecachePSOs();
            Face->RegisterComponent();
            return Face;
        };
        const FColor White(251,249,240),Lime(192,246,91);
        Type(725.,211.,11.f,TEXT("CHERRY HILL"),White);
        Type(691.,198.,8.f,TEXT("STREAK"),White);
        Type(759.,198.,8.f,TEXT("BEST"),Lime);
        Now=Type(691.,173.,26.f,TEXT("0"),White);
        Peak=Type(759.,173.,26.f,TEXT("0"),Lime);
    }

    void Update(int32 Run,int32 Best)
    {
        auto Show=[](UTextRenderComponent* Face,int32 Value,int32& Last)
        {
            if(!Face || Last==Value) return;
            Last=Value;
            const FString Digits=FString::FromInt(Value);
            Face->SetWorldSize(FMath::Min(26.f,61.f/Digits.Len()));
            Face->SetText(FText::FromString(Digits));
        };
        Show(Now.Get(),Run,Prior);
        Show(Peak.Get(),Best,Record);
    }
};
