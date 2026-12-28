// Called after the normal order, delivery and apartment updates. No clock
// advances here. Observing a handoff never settles a purchase or a sale.
void AVectraLab::ResetLiving48()
{
    Home.Power48(false);
    Block48.Reset();
    GarageTalkUntil48=-1.;
    GarageReply48.Reset();
}

void AVectraLab::UpdateLiving48()
{
    using namespace Vectra;
    if(!Walker || bEntry36 || bSettings || bTitle || !Surface) return;
    const auto& Sim=Mode->Simulation;
    auto& L=Block48;
    const auto Time=WorldTime(Sim.ElapsedSeconds());
    const double Now=Time.Seconds;
    const double Dt=GetWorld()->GetDeltaSeconds();
    const FVector Origin=Office->GetActorLocation();
    const FVector Eye=Walker->EyeLocation()-Origin;
    const double Range=FVector::Dist2D(Eye,FVector(-220.,-211.,0.));
    const bool Near=!bAtGarage44 && Range<196. && Eye.Y< -28.;
    const bool ParcelReady=Sim.Kit()==EKit::Delivered;
    const bool Outgoing=Sim.Dispatch()==EDispatch::Staged || Sim.Dispatch()==EDispatch::Scheduled;
    const bool Pending=Sim.Dispatch()==EDispatch::Scheduled;
    const bool Paid=Sim.Dispatch()==EDispatch::Collected;
    const bool Side=Living48.Stage==FLiving48::Landing || Living48.Stage==FLiving48::Return;
    const bool Inbound=ParcelReady || (ArrivedEquipment&~WaitingEquipment.Held)!=0;
    const bool Continuous=L.Init && Now>=L.Previous && Now-L.Previous<1.5;
    const bool Acceptance=Continuous && Paid && !L.Collected;
    const bool Drop=Continuous && ((ParcelReady && !L.Arrived) || (ArrivedEquipment&~L.LastGear));
    const double GearETA=(WaitingEquipment.Mask&~ArrivedEquipment) ? WaitingEquipment.Due-Sim.ElapsedSeconds() : 1.e6;
    const double PartsETA=Sim.Kit()==EKit::Ordered ? Sim.DeliverySecondsLeft() : 1.e6;
    const double ETA49=FMath::Min(PartsETA,GearETA);
    const bool PickupSoon=Pending && Sim.PickupSecondsLeft()<3.35;
    const bool Approach=PickupSoon || ETA49<3.35;
    if(Acceptance || Drop)
    {
        // One courier can drop several boxes. A second arrival must never
        // recall the outbound waybill, rewind footsteps or restart the walk.
        if(Acceptance || (Now-L.Departure>=3.6 && !PickupSoon))
        {
            L.Departure=Now;
            L.Outbound=Acceptance;
        }
        // Several cartons in a single visit land as one contact. The door
        // chime and an outgoing waybill scan have their own notification mix.
        if(Drop && !bMuted)
        {
            const FVector Mat=Origin+(ParcelReady && !L.Arrived ? FVector(-234.,-273.,8.) : FVector(-180.,-273.,8.));
            PlayFixture(GetWorld(),TEXT("BoxThud1"),Mat,L.Open || L.Peek ? .13f : .071f,.92f);
        }
        if(Acceptance)
        {
            ShowToast(TEXT("3B   /   Label scanned. Courier collected your parcel."),3.4f);
            if(!bMuted) PlayScanner48(GetWorld(),Origin+FVector(-219.,-281.,105.));
        }
        else ShowToast(TEXT("3B   /   A delivery is on the landing."),3.4f);
    }
    const double Since=Now-L.Departure;
    const bool Leaving=Since>=0. && Since<3.6;
    if(!Leaving || !Paid) L.Outbound=false;
    if(!Near) L.Manual=false;
    if(!L.Manual) L.Open=Near && !L.Peek && (Inbound || Outgoing || Approach || Leaving || Side || Sim.Dispatch()==EDispatch::Labelled);
    if(!L.Hall.Active() && (Near || Inbound || Outgoing || Approach || Side || Leaving))
        L.Landing(Office,BoxMesh,RoundMesh,Surface);
    if(L.Hall.Active())
    {
        const double Target=L.Open ? 1. : 0.;
        if(Target!=L.Yaw)
        {
            // The front panel rolls along a track. Opening releases the
            // catch first. On closing the stop falls at the end of travel.
            if((L.Yaw==0. || L.Yaw==1.) && !bMuted && Continuous && Now-L.LastDoorSound>.20)
            {
                L.LastDoorSound=Now;
                const FVector At=Origin+FVector(-220.,-225.,112.);
                if(bReducedMotion)
                    PlayFixture(GetWorld(),TEXT("Switch"),At,.114f,L.Open ? 1.06f : .84f);
                else
                    PlayFixture(GetWorld(),L.Open ? TEXT("RollBack") : TEXT("Roll"),At,.102f,L.Open ? 1.55f : 1.09f);
            }
            L.Yaw=bReducedMotion ? Target : FMath::FInterpConstantTo(L.Yaw,Target,Dt,L.Open ? 3.85 : 2.26);
            // Slide on the landing side. A hinged leaf would intersect the
            // staged parcel, incoming cartons and service sleeve every time.
            const double Slide=FMath::SmoothStep(0.,1.,L.Yaw);
            L.Hall.Door->SetRelativeLocation({-283.-134.*Slide,-238.-15.*FMath::SmoothStep(0.,.24,L.Yaw),0.});
        }
        if(L.SideBox.IsValid() && L.SideBox->GetVisibleFlag()!=Side) L.SideBox->SetVisibility(Side,true);
        if(L.SideBox.IsValid() && Side)
            L.SideBox->SetRelativeLocation({-181.,ArrivedEquipment ? -318. : -277.,4.6});
        if(Approach || Leaving)
        {
            const bool Collect=Leaving ? L.Outbound : PickupSoon;
            const double ETA=Collect ? Sim.PickupSecondsLeft() : ETA49;
            const double Route=Leaving ? FMath::SmoothStep(.54,3.54,Since) : FMath::SmoothStep(.38,3.35,ETA);
            const FVector Ground(-219.+(Leaving ? -176. : 225.)*Route,-345.-75.*Route,.12);
            const bool Carrying=Collect==Leaving;
            const double Heading=90.+90.*FMath::SmoothStep(0.,.27,Route);
            const bool Visible=Route<.96;
            if(Visible)
            {
                if(!L.Courier.Body.IsValid()) L.Courier.Create(GetWorld(),Surface,3);
                L.Courier.Pose(Origin+Ground,FRotator(Route<.09 ? -30. : 0.,Heading,0.),
                    Walker->EyeLocation(),Dt,Now,Carrying,Route<.09,bReducedMotion);
            }
            if(L.Shade.IsValid())
            {
                L.Shade->SetRelativeLocation({-219.+(Ground.X+219.)*.45,-214.,.17});
                L.Shade->SetVisibility(Visible && L.Yaw<.08 && Route<.32,true);
            }
            // The same outgoing mailer rides away on the courier's arms.
            const bool WithBox=Visible && Carrying;
            if(L.Outbound && !Visible && Shipping.Parcel.IsValid()) Shipping.Parcel->SetActorHiddenInGame(true);
            const bool Bringing=WithBox && !Collect;
            if(L.Transit.IsValid() && L.Transit->GetVisibleFlag()!=Bringing) L.Transit->SetVisibility(Bringing,true);
            if(WithBox && L.Transit.IsValid())
            {
                const double Lift=bReducedMotion ? 1. : FMath::SmoothStep(0.,.35,Leaving ? Since : ETA);
                const FVector Hands=Ground+FRotator(0.,Heading,0.).RotateVector({35.,0.,Collect ? 104. : 109.});
                const FVector Mat=Collect ? FVector(-220.,-274.,6.22) :
                    GearETA<PartsETA ? FVector(-180.,-273.,20.) : FVector(-234.,-273.,17.28);
                const FTransform Pose(FRotator(0.,Heading,0.),FMath::Lerp(Mat,Hands,Lift));
                // Keep the player's actual waybill, finish and issuer visible
                // until the courier clears the doorway. No second paid item.
                if(Collect && Shipping.Parcel.IsValid())
                {
                    Shipping.Parcel->SetActorTransform(Pose*Office->GetActorTransform());
                    Shipping.Parcel->SetActorHiddenInGame(false);
                }
                else if(Bringing)
                    L.Transit->SetRelativeTransform(FTransform(Pose.GetRotation(),Pose.GetLocation(),FVector(1.42,1.16,3.17)));
            }
            // FVisitFounder lifts each foot on alternating halves of its
            // distance-driven stride. A scan or handoff at rest adds no step.
            const int Contact=FMath::FloorToInt(L.Courier.Stride/UE_DOUBLE_PI+.5);
            if(Contact>L.Step && L.Step>=0 && Continuous && !bMuted && Visible && L.Courier.Visible)
            {
                static const TCHAR* const Shoes[]={TEXT("HardHD3"),TEXT("HardHD6"),TEXT("HardHD1"),TEXT("HardHD4")};
                const float Level=FMath::Lerp(.17f,.46f,L.Peek ? 1.f : float(L.Yaw));
                PlayFixture(GetWorld(),Shoes[Contact%4],L.Courier.Feet,Level,Leaving ? .97f : 1.04f);
            }
            L.Step=Contact;
            if(!Visible && L.Courier.Visible && L.Courier.Body.IsValid())
            { L.Courier.Body->SetActorHiddenInGame(true); L.Courier.Visible=false; }
        }
        else if(L.Step!=-1)
        {
            L.Step=-1;
            if(L.Shade.IsValid()) L.Shade->SetVisibility(false,true);
            if(L.Transit.IsValid()) L.Transit->SetVisibility(false,true);
            if(L.Courier.Body.IsValid()) L.Courier.Body->SetActorHiddenInGame(true);
            L.Courier.Visible=false;
        }
    }
    // The open carton and stow animation share their original indoor base.
    if(Parcel && ParcelReady && !bCartonOpen)
    {
        const FVector P=Origin+FVector(-234.,-273.,17.28);
        if(!Parcel->GetActorLocation().Equals(P,.01)) Parcel->SetActorLocation(P);
    }
    else if(Parcel && (!bCartonOpen || Now-L.PullAt>=.285) && !(Parcel->GetActorLocation()-Origin).Equals({-220.,-190.,16.2},.01))
        Parcel->SetActorLocation(Origin+FVector(-220.,-190.,16.2));
    // The landing is physical on both machines. Each camera controls its
    // own view of the door. Orders and dispatch remain host-authoritative.
    // Solo outages and keepsake changes stay outside the visit.
    L.Previous=Now; L.Init=true; L.Arrived=ParcelReady; L.LastGear=ArrivedEquipment; L.Collected=Paid;
    if(CompanyVisit) return;
    const double Strike=Yard::StrikeAge(Time);
    const bool Outage=Strike>1.85 && Strike<6.15 && int(Now/57.)%4==1 && !bReducedMotion && !bAtGarage44;
    const bool Protected=(Living48.Style()&FLiving48::Battery)!=0;
    if(Outage!=L.Brownout && Outage && Continuous)
        ShowToast(Protected ? TEXT("Storm   /   Backup power online") : TEXT("Grid dip   /   Lighting out briefly. Bench power protected."),3.6f);
    // Play one relay at each edge, without replaying a past dip on load,
    // on a sleep skip or when entering the garage.
    if(Outage!=L.Brownout && Continuous && !bMuted && !bAtGarage44 && !bReducedMotion)
    {
        const FVector Relay=Origin+(Protected ? FVector(56.,479.,102.) : FVector(-100.,229.,118.));
        if(Protected)
            PlayFixture(GetWorld(),TEXT("Switch"),Relay,.10f,Outage ? 1.13f : .89f);
        else
            PlayFixture(GetWorld(),Outage ? TEXT("Off") : TEXT("On"),Relay,.083f,Outage ? .84f : .95f);
    }
    L.Brownout=Outage;
    Home.Power48(Outage && !Protected);
    if(L.WorkLight.IsValid() && L.WorkLight->GetVisibleFlag()!=(!Outage || Protected)) L.WorkLight->SetVisibility(!Outage || Protected);

    const int Job=Living48.Piece ? Living48.Piece-1 : 0;
    const int Stamp=Sim.ApprovedCount()*256+Sim.JobIndex()*4+int(Sim.Kit()==EKit::AtBench);
    // Avoid scanning the sales history or rebuilding the wall on every frame.
    // Draft edits may keep the model name but change buyer, memory or paint.
    const bool SameLife=L.PreviousLife==Living48 && L.Profile==Stamp && L.Gallery.IsValid();
    if(SameLife && L.LastRevision==Sim.Revision()) return;
    L.LastRevision=Sim.Revision();
    const FString Model=Keepsake39::Model(Sim,Job);
    const auto Accepted=Sim.ApprovalFor47(Job);
    const FString Maker=Sim.FirstApproved() ? FString(UTF8_TO_TCHAR(Accepted.Seller)) :
        FString(UTF8_TO_TCHAR(Sim.BuyerName(Job,Sim.Foundry().Cards[Job].Buyer)));
    const int Image=Living48.Piece ? Keepsake39::Photo(Sim,Job) : -1;
    const int Memory=Sim.Capacity(Job), Price=Sim.PriceFor(Job), BladeCount=Sim.Foundry().Fans(Job);
    if(SameLife && L.Label==Model && L.PriorMaker==Maker && L.PriorImage==Image &&
       L.PriorPrice==Price && L.PriorMemory==Memory && L.PriorFans==BladeCount && L.PriorScore==Accepted.Score) return;
    L.Profile=Stamp; L.PreviousLife=Living48; L.Label=Model; L.PriorMaker=Maker;
    L.PriorImage=Image; L.PriorPrice=Price; L.PriorMemory=Memory;
    L.PriorFans=BladeCount; L.PriorScore=Accepted.Score;
    const FString Detail=FString::Printf(TEXT("%d GB    /    $%d"),Memory,Price);
    auto* Photo=Image>=0 ? VectraUI::CustomerSnapshot(Image) : nullptr;
    L.Exhibit(Office,BoxMesh,RoundMesh,Surface,Living48,Maker,Model,Detail,Photo,BladeCount,Accepted.Score);
    if(L.WorkLight.IsValid() && Outage && !Protected) L.WorkLight->SetVisibility(false);
}
