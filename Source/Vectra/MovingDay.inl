// On-foot placement, the phone and free placement share the same seven save bits.
void AVectraLab::FoldCarton()
{
    if(OpenMovingBox!=INDEX_NONE) MoveInProps.Open(OpenMovingBox,0.f);
    OpenMovingBox=INDEX_NONE;
}

void AVectraLab::ShowCartons(uint8 Mask)
{
    Home.SetMoveIn(Mask);
    MoveInProps.Sync(Mask);
    ArrivalKeys.Show(!bEntry36 && !FounderProfile.Keys && !(Mask&64) && !VisitBlocksWork());
    if(Walker) Walker->MoveInBits=Mask;
}

bool AVectraLab::SettleCartons(uint8 Mask)
{
    if(!Office || !Walker || Home.Decorating() || PendingCarton!=INDEX_NONE || bSaveFailed) return false;
    const uint8 Added=Mask & ~MoveInBits & 0x7F;
    if(!Added) return false;
    const FVector Origin=Office->GetActorLocation();
    const FVector Eye=Walker->EyeLocation()-Origin;
    using namespace WorkshopMovement;
    const auto& P=Home.Seats;
    const auto Chair=ChairPose(P,Home.DeskOffset().X,(Home.Layout()&Home.ChairOut)!=0);
    auto Occupied=[&](const FTurned& Piece){
        return Piece.Hits(Eye.X,Eye.Y) || CartonsHit(Piece,MoveInBits|Added);
    };
    if((Added&16) && FTurned(-400.,102.,0.,24.,22.).Hits(Eye.X,Eye.Y))
    {
        ShowToast(TEXT("Step toward the desk to leave room for the lamp table."),3.f);
        return false;
    }
    if(((Added&1) && Occupied(P.Couch())) || ((Added&2) && Occupied(P.Console())) ||
       ((Added&8) && Occupied(Chair)))
    {
        ShowToast(TEXT("Step clear of the furniture or choose another spot."),2.6f);
        return false;
    }
    FoldCarton();
    // Phone placement can pack the keys away with the plant box.
    const auto KeysBefore=FounderProfile.Keys;
    if(Added&64) FounderProfile.Keys=1;
    MoveInBits|=Added;
    ShowCartons(MoveInBits);
    if(!SaveProgress(true))
    {
        MoveInBits&=~Added;
        FounderProfile.Keys=KeysBefore;
        ShowCartons(MoveInBits);
        return false;
    }
    if(!bMuted)
    {
        if(Added==64) Vectra::PlayPlanter(GetWorld(),Office.Get(),Home.PlantSoil(),false);
        else if(Added==8) Vectra::PlayFixture(GetWorld(),TEXT("Roll"),Origin+FVector(Chair.X,Chair.Y,10.),.24f);
        else if(Added==1 || Added==4) Vectra::PlayFixture(GetWorld(),TEXT("Cloth"),
            Origin+(Added==4 ? FreeRug : FVector(P.X,P.Y,28.)),.27f);
        else if(Added==2) Vectra::PlayFixture(GetWorld(),TEXT("WoodSettle1"),Origin+FVector(P.ConsoleX,P.ConsoleY,12.),.26f);
        else Cue(Vectra::UiConfirm);
    }
    if(MoveInBits==0x7F) ShowToast(TEXT("Last box unpacked. Welcome home."),3.f);
    else if((Added&1) && !(MoveInBits&2))
        ShowToast(TEXT("Unpack the TV and media cabinet to watch from the sofa."),3.f);
    else if((Added&32) && !(MoveInBits&16) && Home.DecorIndex(7)!=1)
        ShowToast(TEXT("Books on the bedroom shelf until you unpack the lamps."),3.f);
    else if((Added&16) && !(MoveInBits&2))
        ShowToast(TEXT("Side table set up. Unpack the TV box to clear this corner."),3.f);
    return true;
}

void AVectraLab::UnpackAndPlace(int32 BoxIndex)
{
    if(BoxIndex<0 || BoxIndex>=7 || !Walker || !Office || !ViewCamera || !PlayerOwner || bSaveFailed ||
        Home.Decorating() || PendingCarton!=INDEX_NONE) return;
    const uint8 Bit=uint8(1u<<BoxIndex);
    if(BoxIndex==4 || BoxIndex==5)
    {
        if(!(MoveInBits&Bit)) SettleCartons(Bit);
        return;
    }
    if(!Home.BeginDecor(false)) return;
    PendingCarton=BoxIndex;
    FoldCarton();
    ShowCartons(MoveInBits|Bit);
    bPhoneOpen=bPhoneCursor=false;
    ToastUntil=0.;

    Walker->SetWalking(false);
    const FVector AtHome=Walker->EyeLocation()-Office->GetActorLocation();
    Home.SetBayOccupant(AtHome);
    bTVDecor=false;
    if (BoxIndex==0) StartSeatMove(true);
    else if (BoxIndex==1) StartSeatMove(false,true);
    else if (BoxIndex==2)
    {
        Home.PreviewDecor(4,0);
        bRugMove=true; bRugEye=bMoveBay=bMoveSofa=bMoveChair=bMoveConsole=bMoveDesk=false;
        RugOrbit=0.; RugGrip=FVector::ZeroVector;
        RugPreview=FreeRug;
        bRugNorth=FreeRug.Y>220.;
        SeatBlock=nullptr;
    }
    else if (BoxIndex==3) StartSeatMove(false);
    else if (BoxIndex==6) StartPlantMove(0);
    RugMouse=FVector2D(-1.,-1.);
    Home.BeginRug(FreeRug);
    bRepeatUnpack=false;
    FVector Position; FRotator Facing;
    if (PotItem!=INDEX_NONE) FramePrinter(Position,Facing);
    else Home.DecorCamera(Position,Facing);
    ViewCamera->SetActorLocationAndRotation(Office->GetActorLocation()+Position,Facing);
    const double Ratio=Canvas && Canvas->SizeY>0 ? double(Canvas->SizeX)/Canvas->SizeY : 16./9.;
    ViewCamera->GetCameraComponent()->SetFieldOfView(PotItem!=INDEX_NONE ? float(FMath::RadiansToDegrees(2.*FMath::Atan(.92*FMath::Max(1.,Ratio/1.77)))) : 76.f);
    PlayerOwner->SetViewTargetWithBlend(ViewCamera,bReducedMotion ? 0.f : .25f,VTBlend_EaseInOut,2.f,true);
    PlayerOwner->bShowMouseCursor=true;
    FInputModeGameAndUI Input;
    Input.SetHideCursorDuringCapture(false);
    Input.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    PlayerOwner->SetInputMode(Input);
    AllowClickAt=GetWorld()->GetTimeSeconds()+.2;
}

