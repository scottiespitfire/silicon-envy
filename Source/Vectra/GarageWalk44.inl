// A separate property uses the normal walking pawn, bindings and station input.
// No apartment camera pans through the landscape during the trip.
void AVectraLab::ReturnHome44()
{
    GaragePreview45=INDEX_NONE;
    if(!bAtGarage44) return;
    bAtGarage44=false;
    // Returning through the door can be a Walk -> Walk transition. Flush
    // the old velocity before restoring the exact apartment position.
    Walker->SetWalking(false);
    Walker->bGarage44=false;
    Walker->SetActorLocation(HomeAnchor44);
    Walker->SetLook(HomeLook44.Yaw,HomeLook44.Pitch);
    LastWalkPosition=Walker->EyeLocation();
    StepDistance=0.;
    if(IsValid(GarageSpace44.Get()))
    {
        GarageSpace44->Destroy();
        GarageSpace44=nullptr;
    }
}
void AVectraLab::ToggleGarage44()
{
    if(!Walker || !PlayerOwner || !Mode || bTitle || bSettings) return;
    auto& Sim=Mode->Simulation;
    if(!bAtGarage44)
    {
        if(View!=EView::Desk || CompanyPage42!=2 || bSaveFailed) return;
        if(Kitchen.Carrying() || Neighborhood.Carrying() || Court.Held() || WaitingEquipment.Held || SpinPlace==1 || PizzaState==3 ||
           Sim.Kit()==Vectra::EKit::Carried || Sim.Dispatch()==Vectra::EDispatch::Carrying ||
           Sim.Dispatch()==Vectra::EDispatch::LabelInHand || Sim.Dispatch()==Vectra::EDispatch::Labelled ||
           BreakStarted>=0. || CompanyVisit)
        {
            Note44=TEXT("Set down what you are carrying before the trip.");
            return;
        }
        if(ActiveSlot>=0 && !SaveProgress(true)) {Note44=TEXT("Save failed. Stay here until progress is saved.");return;}
        AActor* Space=GetWorld()->SpawnActor<AActor>();
        if(!Space) {Note44=TEXT("Could not open the garage.");return;}
        auto* Root44=NewObject<USceneComponent>(Space);
        Space->SetRootComponent(Root44);
        Root44->RegisterComponent();
        Space->SetActorLocation(AWorkshopPawn::GarageOrigin44());
        GarageSpace44=Space;
        Vectra::BuildGarageShell44(Space,Surface);
        Vectra::BuildGarageFittings44(Space,Surface,Sim.InGarage43()?int(Sim.Expansion43().Mask):0,Sim.Team44().Hired!=0);
        HomeAnchor44=Walker->GetActorLocation();
        HomeLook44=PlayerOwner->GetControlRotation();
        GaragePreview45=INDEX_NONE;
        Walker->GarageCart45=uint8((GarageStyle45>>4)&3);
        Vectra::SetGarageFinish45(GarageSpace44,GarageStyle45);
        Walker->bGarage44=bAtGarage44=true;
        Walker->SetActorLocation(AWorkshopPawn::GarageOrigin44()+FVector(-365.,0.,84.));
        Walker->SetLook(0.f,-4.f);
    }
    else ReturnHome44();
    Confirm44=Quote43=Action45=INDEX_NONE;
    Note44.Reset(); AssetNote43.Reset(); LineNote45.Reset();
    Order45=0; Quantity45=1;
    StudyAt42=-1.; StudyNote42.Reset();
    bDesktop=true;
    bCalendar=bMailOpen=bHouseholdShop=false;
    SetView(EView::Walk);
    PlayerOwner->SetViewTarget(Walker);
    StationReadyAt=GetWorld()->GetTimeSeconds()+.24;
    Cue(Vectra::UiOpen);
}

void AVectraLab::WalkGarage44()
{
    using namespace VectraUI;
    using FRun44=Vectra::FLine45;
    if(!bAtGarage44 || !Walker || !PlayerOwner || !Mode || bTitle || bSettings || View!=EView::Walk) return;
    if(!IsValid(GarageSpace44.Get())) {ToggleGarage44();return;}
    const auto& Sim=Mode->Simulation;
    const bool Leased44=Sim.InGarage43(), Hired44=Sim.Team44().Hired!=0;
    const auto& Lot44=Sim.Line45();
    const double Now44=Sim.ElapsedSeconds();
    const int Stage44=Lot44.Stage(Now44);
    // Fittings cache their layout on the root. A purchase or hire is
    // visible on the next walk frame, even after a long pause or hitch.
    Vectra::BuildGarageFittings44(GarageSpace44,Surface,Leased44?int(Sim.Expansion43().Mask):0,Hired44);
    Vectra::UpdateGarageArt45(GarageSpace44,Surface,Lot44,Now44,Hired44,bReducedMotion);
    const FVector Eye=Walker->EyeLocation();
    const FVector Here=Eye-AWorkshopPawn::GarageOrigin44();
    const bool Quick=PlayerOwner->IsInputKeyDown(Walker->Bindings.Key(EKeys::LeftShift));
    StepDistance+=FVector::Dist2D(Eye,LastWalkPosition);
    LastWalkPosition=Eye;
    if(StepDistance>(Quick?112.:91.))
    {
        if(!bMuted) Vectra::PlayStep(GetWorld(),Vectra::EFooting::Patio,Quick,StepIndex,0.f);
        ++StepIndex; StepDistance=0.;
    }
    const auto View44=PlayerOwner->GetControlRotation();
    int Zone44=Vectra::FGaragePlan44::Station(Here.X,Here.Y,View44.Yaw,Walker->GarageCart45);
    if(Zone44<0 && Leased44)
    {
        // Aim at the front rail of the same trolley the movement sweep uses.
        const auto Cart44=Vectra::FGaragePlan44::CartBox(Walker->GarageCart45);
        const FVector Aim44=View44.Vector().GetSafeNormal2D();
        if(Aim44.Y>=.45 && Here.Y<Cart44.Y0)
        {
            const double Reach44=(Cart44.Y0-Here.Y)/Aim44.Y;
            const double Cross44=Here.X+Reach44*Aim44.X;
            if(Reach44<=165. && Cross44>=Cart44.X0 && Cross44<=Cart44.X1) Zone44=6;
        }
    }
    const float Size44=FMath::Min(Canvas->SizeX/1600.f,Canvas->SizeY/900.f);
    const float LeftPanel44=Canvas->SizeX*.5f-800*Size44, TopPanel44=Canvas->SizeY*.5f-450*Size44;
    const FStudioUI Panel44(Canvas,LeftPanel44,TopPanel44,Size44);
    Panel44.Chip(49,48,397,65,StudioInk.CopyWithNewOpacity(.87f));
    Panel44.Type(Leased44?TEXT("CHERRY HILL   /   GARAGE"):TEXT("CHERRY HILL   /   TOUR"),71,81,19,StudioLime);
    Panel44.Type(Money(Sim.Cash()),425,81,21,StudioWhite,600,1,103);
    const auto Press44=[&](const FKey& Key44){return PlayerOwner->WasInputKeyJustPressed(Key44);};
    const FKey& Build44=Walker->Bindings.Key(EKeys::B);
    const bool Setup44=Press44(Build44);
    const bool Open44=GaragePreview45==INDEX_NONE && Setup44 && Leased44 && !bSaveFailed &&
        GetWorld()->GetTimeSeconds()>=StationReadyAt;
    if(Open44)
    {
        GaragePreview45=GarageStyle45;
        Walker->SetWalking(false);
        PlayerOwner->bShowMouseCursor=true;
        FInputModeGameAndUI Input44;
        Input44.SetHideCursorDuringCapture(false);
        Input44.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        PlayerOwner->SetInputMode(Input44);
        Cue(Vectra::UiOpen);
    }
    if(GaragePreview45!=INDEX_NONE)
    {
        // Preview owns input. Only the accepted pose goes to movement and
        // saves. A blocked preview must not put a trolley around the camera.
        float MouseX44=0.f,MouseY44=0.f;
        const bool Pointer44=Size44>0.f && PlayerOwner->GetMousePosition(MouseX44,MouseY44);
        const bool Click44=!Open44 && Pointer44 && Press44(EKeys::LeftMouseButton);
        const auto Hit44=[&](float X,float Y,float W,float H)
        {
            return Pointer44 && MouseX44>=LeftPanel44+X*Size44 && MouseX44<LeftPanel44+(X+W)*Size44 &&
                MouseY44>=TopPanel44+Y*Size44 && MouseY44<TopPanel44+(Y+H)*Size44;
        };
        // Inside the preview a rebound Build key must not swallow one
        // of the colour controls, or turn the apply key into a cancel.
        static const FKey Keys44[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six};
        bool CloseWithBuild44=Setup44 && !Open44 && Build44!=EKeys::Enter;
        for(const FKey& Option44:Keys44) if(Option44==Build44) CloseWithBuild44=false;
        const bool Settings44=Press44(EKeys::F10);
        const bool Cancel44=Settings44 || !Leased44 || bSaveFailed || Press44(EKeys::Escape) ||
            CloseWithBuild44 || (Click44 && Hit44(69,424,186,46));
        const bool Apply44=!Open44 && (Press44(EKeys::Enter) || (Click44 && Hit44(265,424,239,46)));
        const TCHAR* Labels44[][3]={{TEXT("Concrete"),TEXT("Iron gray"),TEXT("Sand")},
            {TEXT("Teal"),TEXT("Cobalt"),TEXT("Oxide red")},{TEXT("Dispatch"),TEXT("East wall"),TEXT("PC side")}};
        const TCHAR* Rows44[]={TEXT("FLOOR     1 / 2"),TEXT("WALL BAND     3 / 4"),TEXT("STOCK TROLLEY     5 / 6")};
        Panel44.Chip(49,125,475,368,StudioInk.CopyWithNewOpacity(.95f));
        Panel44.Type(TEXT("Garage setup"),69,154,22,StudioWhite,700);
        Panel44.Type(TEXT("PREVIEW"),504,154,16,StudioLime,600,1);
        const int Previous44=GaragePreview45;
        for(int I=0;I<3;++I)
        {
            const float Y=196.f+I*72.f;
            const int Shift=I*2;
            int Selected=(GaragePreview45>>Shift)&3;
            Panel44.Type(Rows44[I],69,Y-12,15,StudioMuted);
            if(!Open44 && !Cancel44 && !Apply44)
            {
                const int Delta=int(Press44(Keys44[Shift+1]))-int(Press44(Keys44[Shift]));
                Selected=(Selected+3+Delta)%3;
                for(int J=0;J<3;++J)
                    if(Click44 && Hit44(69.f+J*147.f,Y,141,37)) Selected=J;
                GaragePreview45=(GaragePreview45&~(3<<Shift)) | (Selected<<Shift);
            }
            for(int J=0;J<3;++J)
            {
                const float X=69.f+J*147.f;
                const bool Active=J==Selected;
                Panel44.Chip(X,Y,141,37,Active ? StudioLime : Hit44(X,Y,141,37) ? StudioRule : StudioPanel,5);
                Panel44.Type(Labels44[I][J],X+70.5f,Y+18.5f,17,Active ? StudioInk : StudioWhite,600,.5f,131);
            }
        }
        if(Previous44!=GaragePreview45) Cue(Vectra::UiAdjust);
        const int Trolley44=(GaragePreview45>>4)&3;
        const bool Clear44=Vectra::FGaragePlan44::Clear(Here.X,Here.Y,Trolley44);
        Panel44.Type(Clear44 ? TEXT("Choose a finish or move the trolley.") : TEXT("Trolley blocked. Cancel and step away."),
            69,400,17,Clear44 ? StudioMuted : WarnAmber,500,0,435);
        Panel44.Chip(69,424,186,46,Hit44(69,424,186,46) ? StudioRule : StudioPanel,6);
        Panel44.Type(TEXT("Esc   Cancel"),162,447,18,StudioWhite,600,.5f);
        Panel44.Chip(265,424,239,46,!Clear44 ? StudioRule : Hit44(265,424,239,46) ? StudioWhite : StudioLime,6);
        Panel44.Type(TEXT("Enter   Apply"),384.5f,447,18,Clear44 ? StudioInk : StudioMuted,700,.5f);
        if(Cancel44 || (Apply44 && Clear44))
        {
            if(!Cancel44)
            {
                const uint8 Before44=GarageStyle45;
                GarageStyle45=uint8(GaragePreview45);
                if(Before44!=GarageStyle45 && !SaveProgress(true))
                {
                    GarageStyle45=Before44;
                    Cue(Vectra::UiMiss);
                }
                else
                {
                    Walker->GarageCart45=uint8(Trolley44);
                    Cue(Vectra::UiConfirm);
                }
            }
            else if(!Settings44) Cue(Vectra::UiBack);
            GaragePreview45=INDEX_NONE;
            Vectra::SetGarageFinish45(GarageSpace44,GarageStyle45);
            // A second click may be bound to Use or Build. Never let it
            // open the station (or reopen setup) behind an accepted edit.
            StationReadyAt=GetWorld()->GetTimeSeconds()+.38;
            if(Settings44) ToggleSettings();
            else
            {
                Walker->SetWalking(true);
                PlayerOwner->bShowMouseCursor=false;
                PlayerOwner->SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
            }
            return;
        }
        if(Apply44) Cue(Vectra::UiMiss);
        const uint8 Visible44=Clear44 ? uint8(GaragePreview45) : uint8((GaragePreview45&15)|(GarageStyle45&48));
        Vectra::SetGarageFinish45(GarageSpace44,Visible44);
        return;
    }
    Vectra::SetGarageFinish45(GarageSpace44,GarageStyle45);
    Panel44.Rect(798,448,4,4,StudioWhite);
    if(Leased44 && !bSaveFailed)
    {
        Panel44.Chip(49,120,230,36,StudioInk.CopyWithNewOpacity(.87f),5);
        Panel44.Type(Walker->Bindings.Label(EKeys::B)+TEXT("   Garage setup"),71,138,16,StudioBody,600,0,196);
    }
    if(Leased44 && Lot44.Active>=0)
    {
        // Read only the company's clock. A finished test still needs the
        // owner's approval, and arrival never collects a payment by itself.
        const int Count44=FRun44::Qty(Lot44.Active);
        const int Left44=FMath::CeilToInt32(Lot44.Left(Now44));
        const TCHAR* Phase44=TEXT("Allocated");
        const TCHAR* Next44=Hired44 && Sim.GroceryBudget()>=Count44*FRun44::Wage ?
            TEXT("Start assembly or ask Sam to build and test.") : TEXT("Start assembly at the build bench.");
        switch(Stage44)
        {
            case FRun44::Assembling:
                Phase44=TEXT("Assembling");
                Next44=Lot44.Auto ? TEXT("Sam will test the lot next.") : TEXT("When built, start testing at the rig.");
                break;
            case FRun44::Built:
                Phase44=TEXT("Built"); Next44=TEXT("Start testing at the qualification rig."); break;
            case FRun44::Testing:
                Phase44=TEXT("Testing"); Next44=TEXT("After testing, approve shipping at dispatch."); break;
            case FRun44::Tested:
                Phase44=TEXT("Tested"); Next44=TEXT("Approve the shipment at dispatch."); break;
            case FRun44::Shipping:
                Phase44=TEXT("In transit"); Next44=TEXT("Collect payment after delivery."); break;
            case FRun44::Delivered:
                Phase44=TEXT("Delivered"); Next44=TEXT("Collect payment at dispatch."); break;
            default: break;
        }
        const FString Buyer44=UTF8_TO_TCHAR(FRun44::Buyer(Lot44.Active));
        const FString StageLabel44=Left44>0 ? FString::Printf(TEXT("%s  %d s"),Phase44,Left44) : FString(Phase44);
        Panel44.Chip(1024,48,527,87,StudioInk.CopyWithNewOpacity(.89f));
        Panel44.Type(Buyer44+TEXT("   /   ")+Digits(Count44)+(Count44==1 ? TEXT(" card") : TEXT(" cards")),
            1045,74,19,StudioWhite,600,0,282);
        Panel44.Type(StageLabel44,1530,74,19,StudioLime,600,1,186);
        Panel44.Type(Next44,1045,109,17,StudioBody,500,0,484);
    }
    if(Zone44<0)
    {
        if(Here.X< -300. && FMath::Abs(Here.Y)<110.) Panel44.Type(TEXT("Use the personnel door to return home"),800,835,18,StudioWhite,500,.5f,681);
        return;
    }
    const bool Production44=Leased44 && (Zone44>=3 || (Zone44==2 && Hired44));
    const bool Preview44=!Leased44 && (Zone44==3 || Zone44==4);
    const TCHAR* Names44[]={TEXT("Return to apartment"),TEXT("Garage & team"),
        Hired44 ? TEXT("Sam   /   Production") : TEXT("Review technician hire"),
        !Leased44 ? TEXT("Review assembly equipment") : Stage44==FRun44::Ready ? TEXT("Review assembly") : TEXT("Assembly   /   Production"),
        !Leased44 ? TEXT("Review qualification rig") : Stage44==FRun44::Built ? TEXT("Review lot for testing") : TEXT("Qualification   /   Production"),
        !Leased44 ? TEXT("Review garage lease") : Stage44==FRun44::Delivered ? TEXT("Review payment") :
        Stage44==FRun44::Tested ? TEXT("Review shipment") : TEXT("Dispatch   /   Production"),
        TEXT("Stock trolley   /   Production")};
    if(Zone44>=int(UE_ARRAY_COUNT(Names44))) return;
    Panel44.Chip(555,747,490,65,StudioInk.CopyWithNewOpacity(.93f));
    if(Zone44!=0 && bSaveFailed)
    {
        Panel44.Type(TEXT("Save pending. Exit available."),800,780,19,StudioWhite,600,.5f,455);
        return;
    }
    Panel44.Type(Walker->Bindings.Label(EKeys::E)+TEXT("    ")+Names44[Zone44],800,780,22,StudioWhite,600,.5f,455);
    if(GetWorld()->GetTimeSeconds()<StationReadyAt || !PlayerOwner->WasInputKeyJustPressed(Walker->Bindings.Key(EKeys::E))) return;
    if(Zone44==0) {ToggleGarage44();return;}
    SetView(EView::Desk);
    bDesktop=false; bBrandView=false; bCalendar=false;
    CompanyPage42=Production44 ? 3 : Preview44 ? 1 : 2;
    Action45=INDEX_NONE; LineNote45.Reset(); Order45=0; Quantity45=1;
    if(Production44)
    {
        const int Cap44=Sim.Expansion43().Capacity();
        if(Lot44.Active>=0) Order45=Lot44.Active;
        else
        {
            for(int BuyerIndex44=0;BuyerIndex44<FRun44::BuyerCount;++BuyerIndex44)
            {
                const int Need44=FRun44::Qty(BuyerIndex44);
                if((Lot44.Done&Need44) || Need44>Cap44) continue;
                Order45=BuyerIndex44;
                Quantity45=FMath::Max(1,Need44-int(Lot44.Stock));
                break;
            }
        }
        if(Zone44==2 && !Lot44.Auto && (Stage44==FRun44::Idle || Stage44==FRun44::Ready) &&
           !(Lot44.Done&FRun44::Qty(Order45)) && Lot44.Rounds<FRun44::MaxRounds)
            LineNote45=Stage44==FRun44::Idle ? TEXT("Allocate kits first. D reviews Sam's wage.") :
                Sim.GroceryBudget()<FRun44::Qty(Order45)*FRun44::Wage ? TEXT("Short on wages. Enter starts your own run.") :
                TEXT("D reviews Sam's wage. Confirm to delegate.");
        if(Zone44==6) LineNote45=TEXT("B reviews a kit purchase. S reviews a return.");
    }
    Asset43=Zone44==3 ? 0 : 1;
    Quote43=Confirm44=INDEX_NONE; Note44.Reset(); AssetNote43.Reset();
    Study42=Sim.Research42().Draft?Sim.Research42().Draft:1; Trial42=Sim.Research42().Proofs==1;
    StudyNote42.Reset(); StudyAt42=-1.;
    AllowClickAt=GetWorld()->GetTimeSeconds()+.55;
}
