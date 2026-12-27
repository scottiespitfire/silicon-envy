// DrawHUD has already handled Escape and the bindings editor. Keep the
// pawn at its safe indoor spawn until the slot has accepted the arrival.
if(bEntry36 && !bSettings && !bTitle && View==EView::Walk && Walker)
{
    Walker->SetWalking(false);
    if(!Entry36.Active())
    {
        ArrivalKeys.Show(false);
        CarryHands.Hide();
        Entry36.Begin(Office,BoxMesh,RoundMesh,Surface);
        PlayerOwner->SetViewTarget(ViewCamera);
    }
    if(PlayerOwner->bShowMouseCursor)
    {
        PlayerOwner->bShowMouseCursor=false;
        PlayerOwner->SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
    }
    const bool EntryFocus=bAutomated || FSlateApplication::Get().IsActive();
    const bool Unlock=EntryFocus && Clock>=AllowClickAt &&
        PlayerOwner->WasInputKeyJustPressed(Walker->Bindings.Key(EKeys::E));
    const double LastEntryTime=Entry36.Elapsed;
    if(Unlock && Entry36.Elapsed<0.)
    {
        Entry36.Elapsed=0.;
        Entry36.Retry=false;
    }
    if(Entry36.Elapsed>=0. && EntryFocus)
        Entry36.Elapsed=bReducedMotion || !Entry36.Active() ? Vectra::FEntry36::Duration :
            Entry36.Elapsed+GetWorld()->GetDeltaSeconds();
    const auto EntrySound=[&](double When,const TCHAR* Sample,FVector Position,float Volume,float Rate)
    {
        if(!bMuted && (!bAutomated || bRouteAudio) && LastEntryTime<When && Entry36.Elapsed>=When)
            Vectra::PlayFixture(GetWorld(),Sample,Office->GetActorLocation()+Position,Volume,Rate);
    };
    EntrySound(1.01,TEXT("Latch"),{-164.,-241.,117.},.21f,1.17f);
    if(!bReducedMotion) EntrySound(1.69,TEXT("Hinge"),{-283.,-238.,110.},.17f,.93f);
    if(Entry36.Elapsed>=Vectra::FEntry36::Duration)
    {
        CarryHands.Hide();
        const uint8 PreviousKeys=FounderProfile.Keys;
        FounderProfile.Keys=1;
        bEntry36=false;
        if(SaveProgress(true))
        {
            Entry36.Reset();
            Walker->SetLook(22.f,-23.f);
            Walker->SetWalking(true);
            PlayerOwner->SetViewTarget(Walker);
            ArrivedAt=Clock;
            AllowClickAt=Clock+.16;
            ShowToast(FString::Printf(TEXT("Welcome home, %s."),UTF8_TO_TCHAR(FounderProfile.Name)),2.3f);
            return;
        }
        // Leave the failed write recoverable. Never mark keys collected in
        // memory or run ordinary apartment interactions on a failed arrival.
        bEntry36=true;
        FounderProfile.Keys=PreviousKeys;
        Entry36.Elapsed=-1.;
        Entry36.Retry=true;
    }
    FVector EntryEye;
    FRotator EntryLook;
    float EntryFov=87.f;
    Entry36.Pose(EntryEye,EntryLook,EntryFov);
    ViewCamera->SetActorLocationAndRotation(Office->GetActorLocation()+EntryEye,EntryLook);
    auto* EntryLens=ViewCamera->GetCameraComponent();
    if(EntryLens->FieldOfView!=EntryFov) EntryLens->SetFieldOfView(EntryFov);
    if(Entry36.Active() && Entry36.Elapsed>.57 && Entry36.Elapsed<1.99)
    {
        const auto& KeyPose=Entry36.Keyring.Root->GetComponentTransform();
        const FVector Contact=KeyPose.TransformPosition({3.47,.72,.17});
        const FVector LeverTip=Entry36.Lever->GetComponentTransform().TransformPosition(FVector(-7.,-5.5,1.));
        const double ToLever=FMath::SmoothStep(1.27,1.52,Entry36.Elapsed);
        const FVector AtHandle=FMath::Lerp(Contact,LeverTip,ToLever);
        const FVector Grip=EntryLens->GetComponentTransform().InverseTransformPosition(AtHandle);
        const double Reach=FMath::SmoothStep(.57,.84,Entry36.Elapsed)*(1.-FMath::SmoothStep(1.71,1.99,Entry36.Elapsed));
        Vectra::FCarryHandsInput Unlocking;
        Unlocking.Grip=Vectra::EHandGrip::KeyRing;
        Unlocking.bUseItemAnchor=true;
        Unlocking.ItemLocalToEyes=FTransform(FMath::Lerp(FVector(32.,22.,-36.),Grip,Reach));
        CarryHands.Update(EntryLens,Clock,GetWorld()->GetDeltaSeconds(),Unlocking);
    }
    else if(LastEntryTime>=0. && LastEntryTime<1.99 && Entry36.Elapsed>=1.99) CarryHands.Hide();
    if(Entry36.Elapsed<0.)
    {
        Round(502,700,596,150,10,Graphite.CopyWithNewOpacity(.96f));
        Round(518,716,118,118,5,VectraUI::Swatch(0xA2C3B9));
        VectraUI::DrawFounderPortrait(Canvas,Left+518*Scale,Top+716*Scale,118*Scale,FounderProfile);
        Text(TEXT("CHERRY HILL FLATS"),658,717,17,MutedUI,0,true,267);
        Text(TEXT("APT 3B"),1076,713,23,Signal,1,true,127);
        Text(UTF8_TO_TCHAR(FounderProfile.Name),658,744,24,White,0,true,417);
        Round(658,788,74,44,5,Signal);
        Text(Walker->Bindings.Label(EKeys::E),695,797,22,Graphite,.5f,true,66);
        Text(Entry36.Retry ? TEXT("Retry failed save") : TEXT("Unlock apartment 3B"),748,797,24,
            Entry36.Retry ? WarnAmber : White,0,true,328);
    }
    return;
}
