#include "GPUHardware.h"
#include "Components/PointLightComponent.h"

// Service claims live in FCompanySimulation. The physical card is a local
// presentation of one claim, never the player's in-progress shipping sample.
void AVectraLab::ResetReturn45()
{
    if(IsValid(ReturnCard45.Get())) ReturnCard45->Destroy();
    ReturnCard45=nullptr;
    ReturnJob45=ReturnShown45=INDEX_NONE;
    ReturnStroke45=0.f;
    ReturnRev45=0;
    if(bReturnWork45 && Walker && PlayerOwner && View==EView::Walk && !bTitle && !bSettings)
    {
        Walker->SetWalking(true);
        PlayerOwner->bShowMouseCursor=false;
        PlayerOwner->SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
    }
    bReturnWork45=bReturnReady45=false;
}

bool AVectraLab::DrawReturn45(bool AtMat,bool EmptyHands)
{
    using namespace VectraUI;
    using ECase=Vectra::EService41;
    auto& Company=Mode->Simulation;
    const auto Pending=[&](int J)
    {
        if(J<0 || J>=Company.ApprovedCount()) return false;
        const auto Step=Company.ServiceStage41(J);
        return Step==ECase::Claim || Step==ECase::Inspected;
    };
    const bool Held=ReturnJob45!=INDEX_NONE;
    if(Held && (!Pending(ReturnJob45) || bSaveFailed || !Walker->bHasBench))
    {
        ResetReturn45();
        return true;
    }
    int Job=Held ? ReturnJob45 : ServiceJob41;
    if(!Pending(Job))
    {
        Job=INDEX_NONE;
        for(int J=0;J<Company.ApprovedCount();++J)
            if(Pending(J)) {Job=J;break;}
    }
    if(Job==INDEX_NONE || !Office || !Surface || bAtGarage44 || CompanyVisit)
    {
        if(ReturnCard45 || Held) ResetReturn45();
        return Held;
    }
    const int Banks=FMath::Clamp(Company.Capacity(Job)/Company.JobBoard(Job).PackageGB,1,8);
    static const FName CoverTag(TEXT("ServiceCover45"));
    if(Job!=ReturnShown45 || !IsValid(ReturnCard45.Get()))
    {
        if(Held) {ResetReturn45();return true;}
        ResetReturn45();
        auto* Item=GetWorld()->SpawnActor<AActor>();
        if(!Item) return false;
        ReturnCard45=Item;
        ReturnShown45=Job;
        const auto Layer=[&](USceneComponent* Parent,FVector At=FVector::ZeroVector)
        {
            auto* Group=NewObject<USceneComponent>(Item);
            if(Parent) Group->SetupAttachment(Parent);
            else Item->SetRootComponent(Group);
            Group->SetRelativeLocation(At);
            Group->RegisterComponent();
            return Group;
        };
        auto* Base=Layer(nullptr);
        auto* PCB=Layer(Base,FVector(0.,0.,-1.9));
        auto* Cover=Layer(Base);
        Cover->ComponentTags.Add(CoverTag);
        auto* Frame=Layer(Cover,FVector(0.,0.,1.7));
        VectraHardware::FHardware HW{Surface.Get()};
        TArray<TObjectPtr<USceneComponent>> Chips;
        for(int I=0;I<Banks;++I) Chips.Add(Layer(PCB,MemoryPad(I)));
        HW.BoardParts(PCB,Chips);
        HW.Processor(PCB);
        HW.Radiator(Cover);
        const int Fans45=Company.Foundry().Fans(Job);
        HW.Casing(Frame,Fans45);
        for(int I=0;I<Fans45;++I)
        {
            auto* Rotor=Layer(Frame,FVector(0.,HW.RotorY(Fans45,I),0.));
            Rotor->SetRelativeScale3D(FVector(HW.RotorScale(Fans45)));
            HW.Impeller(Rotor);
        }
    }
    auto* Lens45=Walker->FindComponentByClass<UCameraComponent>();
    if(!Lens45) {ResetReturn45();return Held;}
    const auto& Keys45=Walker->Bindings;
    const auto Press=[&](const FKey& Key){return PlayerOwner->WasInputKeyJustPressed(Key);};
    const bool Use=Press(Keys45.Key(EKeys::E));
    const double Now=GetWorld()->GetTimeSeconds();
    const bool CanAct=Now>=StationReadyAt && Now>=AllowClickAt;
    // Left half of the open middle shelf, clear of binders and the kit above.
    const FVector Rack(-367.,-184.,57.5);
    const auto Room=Office->GetActorTransform();
    const auto Lens=Lens45->GetComponentTransform();
    const FVector Local=Room.InverseTransformPosition(Lens.GetLocation());
    const FVector Aim=Room.InverseTransformVectorNoScale(Lens.GetUnitAxis(EAxis::X));
    const double Along=(Rack-Local)|Aim;
    const FVector Hit=Local+Aim*Along-Rack;
    const bool Focus=Local.Y> -174. && Local.Y<0. && Along>0. && Along<212. &&
        Aim.Y<-.12 && FMath::Abs(Hit.X)<18. && Hit.Size()<19.;
    const auto SetPose=[&](const FTransform& Pose)
    {
        if(!ReturnCard45->GetActorTransform().Equals(Pose,1.e-5)) ReturnCard45->SetActorTransform(Pose);
    };
    if(!Held)
    {
        SetPose(FTransform(FRotator(79.,-90.,0.),Rack)*Room);
        if(!EmptyHands || !Focus || bSaveFailed || !Walker->bHasBench) return false;
    }
    if(Held && (Press(EKeys::Escape) || Press(Keys45.Bench(EKeys::BackSpace))))
    {
        ResetReturn45();
        AllowClickAt=Now+.25;
        Cue(Vectra::UiBack);
        return true;
    }
    const float Scale45=FMath::Min(Canvas->SizeX/1600.f,Canvas->SizeY/900.f);
    if(Scale45<=0.f) return Held;
    const float X45=Canvas->SizeX*.5f-800.f*Scale45,Y45=Canvas->SizeY*.5f-450.f*Scale45;
    const FStudioUI UI(Canvas,X45,Y45,Scale45);
    const FString Buyer45=UTF8_TO_TCHAR(Company.BuyerName(Job,Company.Foundry().Cards[Job].Buyer));
    if(!bReturnWork45)
    {
        if(Held)
        {
            const auto Grip=Vectra::HeldEquipmentPose(Office.Get(),Lens45,Home.DeskPose(),true);
            SetPose(FTransform(Grip.GetRotation()*FRotator(32.,0.,0.).Quaternion(),
                Grip.GetLocation(),FVector(Grip.GetScale3D().Y/.94)));
        }
        UI.Rect(798,448,4,4,StudioWhite);
        UI.Chip(434,733,732,106,StudioInk.CopyWithNewOpacity(.94f));
        UI.Type(TEXT("SERVICE   /   ")+Buyer45+TEXT("   /   ")+GB(Company.Capacity(Job)),800,762,18,StudioLime,600,.5f,680);
        const bool Inspect=Company.ServiceStage41(Job)==ECase::Claim;
        UI.Type(!Held ? Keys45.Label(EKeys::E)+TEXT("   Pick up returned card") :
            AtMat ? Keys45.Label(EKeys::E)+(Inspect ? TEXT("   Inspect at bench   /   Free") : TEXT("   Open card at bench")) :
            FString(TEXT("Bring to the workbench    /    Esc to return to shelf")),800,804,21,StudioWhite,600,.5f,680);
        if(!CanAct || !Use) return true;
        if(!Held)
        {
            ServiceJob41=ReturnJob45=Job;
            AllowClickAt=Now+.25;
            const FVector Pickup45=Room.TransformPosition(Rack);
            if(!bMuted) Vectra::PlayAssembly(GetWorld(),4,true,0.f,&Pickup45);
        }
        else if(AtMat)
        {
            if(Inspect && (!Company.Inspect41(Job,Company.Revision()) || !SaveProgress(true)))
            {
                ResetReturn45();
                return true;
            }
            Walker->SetWalking(false);
            PlayerOwner->bShowMouseCursor=true;
            FInputModeGameAndUI Input;
            Input.SetHideCursorDuringCapture(false);
            Input.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
            PlayerOwner->SetInputMode(Input);
            ReturnRev45=Company.Revision();
            bReturnWork45=true;
            // A short-reach inspection lamp travels with this returned card.
            // The ordinary ceiling light is behind the raised board here.
            auto* Inspect50=NewObject<UPointLightComponent>(ReturnCard45.Get());
            Inspect50->SetupAttachment(ReturnCard45->GetRootComponent());
            Inspect50->SetMobility(EComponentMobility::Movable);
            Inspect50->SetRelativeLocation({11.,-8.,23.});
            Inspect50->SetCastShadows(false);
            Inspect50->bUseInverseSquaredFalloff=false;
            Inspect50->SetLightFalloffExponent(2.f);
            Inspect50->SetIndirectLightingIntensity(0.f);
            Inspect50->SetSourceRadius(6.f);
            Inspect50->SetAttenuationRadius(48.f);
            Inspect50->SetLightColor({.91f,.96f,1.f});
            Inspect50->SetIntensity(5.8f);
            Inspect50->RegisterComponent();
            AllowClickAt=Now+.22;
            if(auto* Shell=ReturnCard45->FindComponentByTag<USceneComponent>(CoverTag))
                Shell->SetVisibility(false,true);
            Cue(Vectra::UiInstrument);
        }
        return true;
    }

    // Hold the bare PCB at the workbench, ahead of the current product.
    // Project every contact from the real mesh, including different FOVs.
    const FTransform Facing=FTransform(FRotator(85.,0.,0.),FVector(35.,-7.,0.))*Lens;
    SetPose(Facing);
    const int Cost=Company.ServiceCost41(Job);
    const bool Rail=Cost==18, Pads=Cost==8;
    const int Points=Pads ? Banks : Rail ? 1 : 3;
    const bool Affordable=Company.GroceryBudget()>=Cost;
    const bool Stale=ReturnRev45!=Company.Revision();
    if(Stale)
    {
        ReturnRev45=Company.Revision();
        bReturnReady45=false;
        ReturnStroke45=0.f;
    }
    const auto& Accept=Keys45.Bench(EKeys::Enter);
    const FString Caption=Keys45.BenchLabel(EKeys::Enter);
    float MX=0.f,MY=0.f;
    const bool Mouse=PlayerOwner->GetMousePosition(MX,MY);
    MX=(MX-X45)/Scale45;
    MY=(MY-Y45)/Scale45;
    const bool Button=Mouse && MX>=1090 && MX<1500 && MY>=585 && MY<647;
    const bool LeftHeld=PlayerOwner->IsInputKeyDown(EKeys::LeftMouseButton);
    const bool KeyHeld=PlayerOwner->IsInputKeyDown(Accept);
    const bool WasReady=bReturnReady45;
    bool Contact=false;
    for(int I=0;I<Points;++I)
    {
        const FVector Target=Rail ? FVector(1.5,7.46,-1.53) : Pads ? MemoryPad(I)+FVector(0.,0.,-1.474) :
            FVector(0.,(I-1)*1.1,-1.41);
        FVector2D P;
        if(!PlayerOwner->ProjectWorldLocationToScreen(Facing.TransformPosition(Target),P)) continue;
        P=(P-FVector2D(X45,Y45))/Scale45;
        const bool Done=ReturnStroke45>=I+1, Current=!Done && ReturnStroke45>=I;
        const float R=Rail ? 33.f : Pads ? 21.f : 12.f;
        if(Current && Mouse && (P-FVector2D(MX,MY)).Size()<=R+6.) Contact=true;
        if(Done || Current)
        {
            const auto Tint=Done ? StudioLime : WarnAmber;
            for(double S:{-1.,1.}) for(double T:{-1.,1.})
            {
                const float A=P.X+R*S,B=P.Y+R*T;
                UI.Line(A,B,A-S*9,B,Tint,2.f);
                UI.Line(A,B,A,B-T*9,Tint,2.f);
            }
            if(Done) UI.Rect(P.X-4,P.Y-4,8,8,Tint);
        }
    }
    if(CanAct && !Stale && !WasReady && Affordable)
    {
        if(ReturnStroke45>=Points)
        {
            if(!LeftHeld && !KeyHeld) {bReturnReady45=true; Cue(Vectra::UiConfirm);}
        }
        else if(KeyHeld || (LeftHeld && Contact))
        {
            const int Before=FMath::FloorToInt(ReturnStroke45);
            if(ReturnStroke45==0.f && Rail && !bMuted) Vectra::PlayReflow(GetWorld(),LabCenter,Home.Contacts);
            const float Step=FMath::Min(GetWorld()->GetDeltaSeconds(),.08f)*Points/1.15f;
            ReturnStroke45=FMath::Min(ReturnStroke45+Step,float(Before+1));
            if(ReturnStroke45>=Before+1) Cue(Vectra::UiAdjust);
        }
    }
    UI.Chip(1064,178,462,528,StudioInk.CopyWithNewOpacity(.97f));
    UI.Type(TEXT("SERVICE   /   ")+Buyer45,1090,216,20,StudioLime,600,0,407);
    UI.Type(Pads ? TEXT("Memory hot spots") : Rail ? TEXT("Power rail dropout") : TEXT("Core overheating"),1090,271,29,StudioWhite,700,0,409);
    UI.Body(Pads ? TEXT("Press each marked memory pad.") : Rail ? TEXT("Hold on the marked power stage.") :
        TEXT("Drag compound across the die."),1090,320,20,StudioBody,0,405);
    UI.Body(TEXT("Or hold ")+Caption+TEXT(" for guided repair."),1090,354,19,StudioMuted,0,407);
    UI.Rect(1090,394,410,6,StudioRule);
    UI.Rect(1090,394,410*ReturnStroke45/Points,6,StudioLime);
    UI.Type(TEXT("Repair total"),1090,452,21,StudioWhite);
    UI.Type(Money(Cost),1500,452,24,StudioWhite,700,1);
    UI.Body(TEXT("Available after reserves"),1090,491,18,StudioMuted);
    UI.Type(Money(Company.GroceryBudget()),1500,491,19,StudioBody,600,1);
    UI.Body(!Affordable ? TEXT("Try a free exchange at the PC.") : bReturnReady45 ? TEXT("Confirm to refit and return the card.") :
        ReturnStroke45>=Points ? TEXT("Release to review the charge.") : TEXT("No charge until you confirm."),
        1090,546,18,Affordable ? StudioBody : WarnAmber,0,410);
    const bool Authorize=Affordable && bReturnReady45;
    UI.Chip(1090,585,410,62,Authorize ? (Button ? StudioWhite : StudioLime) : StudioRule,7);
    UI.Type(!Affordable ? FString(TEXT("Insufficient funds")) : Authorize ? Caption+TEXT("   Pay ")+Money(Cost)+TEXT(" and return") :
        ReturnStroke45>=Points ? FString(TEXT("Release")) : FString(TEXT("Repair in progress")),1295,616,21,
        Authorize ? StudioInk : StudioMuted,600,.5f,386);
    UI.Type(TEXT("Esc   Return card to shelf"),1090,673,17,StudioMuted);
    if(CanAct && WasReady && Authorize && !Stale && (Press(Accept) || (Button && Press(EKeys::LeftMouseButton))))
    {
        if(Company.Resolve41(Job,true,ReturnRev45))
        {
            const bool Saved=SaveProgress(true);
            if(!bMuted) Vectra::PlayAssembly(GetWorld(),3,false,0.f,&LabCenter);
            ResetReturn45();
            AllowClickAt=Now+.45;
            if(Saved) ShowToast(Buyer45+TEXT("   /   Repaired and returned for ")+Money(Cost),3.f);
        }
        else {bReturnReady45=false; ReturnStroke45=0.f; Cue(Vectra::UiMiss);}
    }
    return true;
}
