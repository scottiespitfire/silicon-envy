// The yard and garage occupy the same world. Only session teardown unloads
// the building. Crossing a sill never repositions the player or camera.
#include "GarageRoute49.h"

void Vectra::FGarageAudio49::Reset()
{
    if(auto* Voice=Rail.Get()) Voice->FadeOut(.02f,0.f);
    *this=FGarageAudio49{};
}

void Vectra::FGarageAudio49::Door(UWorld* World,FVector Origin,float OldSlide,float Slide,bool Muted)
{
    if(OldSlide==Slide) return;
    const bool Forward=Slide>OldSlide;
    const bool Begin=OldSlide==0.f || OldSlide==1.f || Opening!=Forward;
    const bool End=Slide==0.f || Slide==1.f;
    Opening=Forward;
    if(Begin || End || Muted)
    {
        if(auto* Voice=Rail.Get()) Voice->FadeOut(.024f,0.f);
        Rail.Reset();
    }
    if(Muted) return;
    // The overhead track is fixed to the exterior. Only the travelling
    // leaf can hit a stop. Instant movement gets that stop alone.
    if(End)
    {
        const TCHAR* Stop=Forward ? TEXT("GateStop0") : TEXT("GateStop1");
        PlayFixture(World,StudioMaster(Stop) ? Stop : TEXT("Switch"),
            Origin+FVector(-507.,Forward ? 175. : -56.,209.),Forward ? .125f : .14f,Forward ? .91f : .84f);
    }
    else if(Begin)
    {
        const TCHAR* Take=StudioMaster(TEXT("GateRail")) ? TEXT("GateRail") :
            Forward ? TEXT("Slide") : TEXT("SlideClose");
        Rail=PlayFixture(World,Take,Origin+FVector(-507.,60.,206.),.205f,Forward ? 1.31f : 1.08f);
    }
}

void Vectra::FGarageAudio49::Technician(UWorld* World,FVector Origin,const FGaragePose48& Pose,
    double Now,bool Audible)
{
    using ETask=FGaragePose48::ETask;
    using ELoad=FGaragePose48::ELoad;
    // Observe actual contacts only. A skipped phase, first frame in the
    // room or restored save must not replay the movement leading up to it.
    if(Audible && SampledAt>=0. && Now>SampledAt && Now-SampledAt<=.20)
    {
        // The animated heel hits concrete when the leg lift crosses zero.
        // Skip the short reset between two path segments.
        if(((Previous.Lift>0. && Pose.Lift<=0.) || (Previous.Lift<0. && Pose.Lift>=0.)) &&
           FMath::Abs(Pose.Stride)>.35 && Now-LastShoe>.25)
        {
            static const TCHAR* const Feet[]={TEXT("HardHD1"),TEXT("HardHD6"),TEXT("HardHD3"),TEXT("HardHD4"),
                TEXT("HardHD7"),TEXT("HardHD2"),TEXT("HardHD5"),TEXT("HardHD0")};
            const TCHAR* Take=Feet[Shoe++%UE_ARRAY_COUNT(Feet)];
            const double Side=Previous.Lift>0. ? 9. : -9.;
            const FVector Heel(Pose.X-Pose.AlongY*Side,Pose.Y+Pose.AlongX*Side,3.);
            PlayFixture(World,Take,Origin+Heel,.34f,.94f);
            LastShoe=Now;
        }
        if(Pose.Task==ETask::Pick && Pose.Load==ELoad::Kit && Previous.Load==ELoad::Empty)
            PlayFixture(World,TEXT("Bag"),Origin+FVector(66.,-273.,93.),.079f,1.06f);
        if(Pose.Task==ETask::Assemble && Previous.Load==ELoad::Kit)
            PlayFixture(World,TEXT("BoxThud1"),Origin+FVector(145.,-306.,96.),.099f,1.14f);
        if(Pose.Task==ETask::Stand && Previous.Task==ETask::Stage && Previous.Reach>.6)
            PlayFixture(World,TEXT("BoxThud1"),Origin+FVector(2.,268.,92.),.123f,.94f);
        if(Pose.Task==ETask::Coffee && Previous.Task==ETask::Coffee && !Pose.Yielding && !Previous.Yielding &&
           Previous.Reach>.085 && Pose.Reach<=.085)
            PlayFixture(World,TEXT("Dish"),Origin+FVector(-232.,-272.,76.),.052f,1.14f);
    }
    else if(!Audible || Now<SampledAt) LastShoe=-1.;
    Previous=Pose;
    SampledAt=Audible ? Now : -1.;
}


void AVectraLab::ReturnHome44()
{
    Sites54.Reset();
    if (auto* Staff54=GetWorld()->GetSubsystem<UEmployeeDuty54>()) Staff54->Leave();
    if(Speaking54()) Hush54();
    GarageAudio49.Reset();
    GaragePreview45=INDEX_NONE;
    GarageTalkUntil48=-1.;
    GarageReply48.Reset();
    bAtGarage44=false;
    if(Walker)
    {
        Walker->bGarage44=Walker->bGarageOpen49=false;
        Walker->GarageSlide49=0.f;
    }
    if(IsValid(GarageSpace44.Get())) GarageSpace44->Destroy();
    GarageSpace44=nullptr;
}

void AVectraLab::ToggleGarage44()
{
    Note44=bAtGarage44 ? TEXT("Walk out under EXIT. Turn left at the court for the patio gate.") :
        TEXT("Take the patio gate. Turn left before the hoop. Follow the arrows past the apartments.");
}

void AVectraLab::UpdateGarageRoute49()
{
    if(!Walker || !Mode || !Surface || !Office || bTitle || bSettings)
    {
        if(bAtGarage44)
            if(auto* Staff54=GetWorld()->GetSubsystem<UEmployeeDuty54>()) Staff54->Leave();
        return;
    }
    const auto& Sim=Mode->Simulation;
    const bool Leased=Sim.InGarage43();
    const bool Spawn=!IsValid(GarageSpace44.Get());
    if(Spawn)
    {
        AActor* Space=GetWorld()->SpawnActor<AActor>();
        if(!Space) return;
        auto* Root49=NewObject<USceneComponent>(Space);
        Space->SetRootComponent(Root49);
        Root49->RegisterComponent();
        Space->SetActorLocation(AWorkshopPawn::GarageOrigin44());
        GarageSpace44=Space;
        GarageAudio49.Reset();
        Walker->GarageSlide49=0.f;
        Walker->bGarageOpen49=false;
        Vectra::BuildGarageShell44(Space,Surface);
    }
    Walker->GarageCart45=uint8((GarageStyle45>>4)&3);
    const auto Local=Walker->GetActorLocation()-Office->GetActorLocation();
    const auto Room=Walker->GetActorLocation()-AWorkshopPawn::GarageOrigin44();
    Sites54.UpdateGarage(GetWorld(),Leased,Room,Sim.Team44().Hired!=0);
    using FRoute49=Vectra::FGarageRoute49;
    const bool InRoom=Leased && FRoute49::Inside(Local.X) && !Walker->bVisitControlled;
    Walker->bGarage44=InRoom;
    // Only the occupied room needs reservations. Sam's existing deterministic
    // pose and the line clock remain authoritative outside and after reload.
    if(InRoom || bAtGarage44)
    {
        if(auto* Staff54=GetWorld()->GetSubsystem<UEmployeeDuty54>())
        {
            if(!InRoom || !Sim.Team44().Hired || CompanyVisit || bReducedMotion)
            {
                if(bAtGarage44) Staff54->Leave();
            }
            else
            {
                const double Time54=GetWorld()->GetTimeSeconds();
                const auto Pose54=Vectra::FGarageLife48::GiveWay(
                    Vectra::FGarageLife48::Sample(Sim.Line45(),Sim.ElapsedSeconds(),false),
                    Room.X,Room.Y,Walker->GarageCart45);
                const auto Wanted54=Vectra::FEmployeeDutyPolicy54::Station(Sim.Line45(),Sim.ElapsedSeconds(),
                    Pose54,GaragePreview45!=INDEX_NONE || bSaveFailed || View!=EView::Walk,
                    GarageTalkUntil48>Time54,false);
                Staff54->Observe(*GarageSpace44.Get(),Wanted54,Time54);
            }
        }
    }
    if(bAtGarage44!=InRoom)
    {
        bAtGarage44=InRoom;
        if(!InRoom && Speaking54()) Hush54();
        GarageAudio49.Shift.Previous=-1;
        GarageTalkUntil48=-1.;
        GarageReply48.Reset();
        GaragePreview45=Confirm44=Quote43=Action45=INDEX_NONE;
        Note44.Reset(); AssetNote43.Reset(); LineNote45.Reset();
        Order45=0; Quantity45=1;
        StudyAt42=-1.; StudyNote42.Reset();
        // The sill is continuous. Retain the current stride while walking
        // through it, but discard a QA relocation or a restored position.
        if(FVector::Dist2D(LastWalkPosition,Walker->EyeLocation())>120.)
        {
            LastWalkPosition=Walker->EyeLocation();
            StepDistance=0.;
        }
        StationReadyAt=GetWorld()->GetTimeSeconds()+.18;
    }
    // Refresh the frontage on company changes. The normal apartment walk
    // needs no component scans, material work or technician sampling.
    if(Spawn || (!InRoom && Walker->GarageRevision49!=Sim.Revision()))
    {
        Walker->GarageRevision49=Sim.Revision();
        Vectra::BuildGarageFittings44(GarageSpace44,Surface,Sim,Sites54);
        Vectra::SetGarageFinish45(GarageSpace44,GarageStyle45);
    }
    if(Leased && !InRoom && Local.X>800.)
    {
        const bool Staff=Sim.Team44().Hired!=0;
        const auto Pose49=Staff ? Vectra::FGarageLife48::Sample(Sim.Line45(),Sim.ElapsedSeconds(),bReducedMotion)
            : Vectra::FGarageLife48::Mat;
        Vectra::UpdateGarageArt45(GarageSpace44,Surface,Sim.Line45(),Sim.ElapsedSeconds(),Staff,bReducedMotion,Pose49);
    }
    if(Local.X<800. && Walker->GarageSlide49==0.f)
    {
        GarageAudio49.Denied=false;
        return;
    }
    const bool Free=!Kitchen.Carrying() && !Neighborhood.Carrying() && !Court.Held() && !WaitingEquipment.Held &&
        SpinPlace!=1 && PizzaState!=3 && Sim.Kit()!=Vectra::EKit::Carried &&
        Sim.Dispatch()!=Vectra::EDispatch::Carrying && Sim.Dispatch()!=Vectra::EDispatch::LabelInHand &&
        Sim.Dispatch()!=Vectra::EDispatch::Labelled && BreakStarted<0. && !CompanyVisit && !Walker->bVisitControlled;
    const bool InDoor=Local.X>FRoute49::Outer && Local.X<FRoute49::Inner && FMath::Abs(Room.Y)<30.;
    const bool Approach=FMath::Abs(Local.X-FRoute49::Door)<249. && FMath::Abs(Room.Y)<144.;
    const bool Open=InDoor || (Leased && Approach && (InRoom || (Free && !bSaveFailed)));
    const float Goal=Open ? 1.f : 0.f;
    const float OldSlide=Walker->GarageSlide49;
    const float Slide=bReducedMotion ? Goal :
        FMath::FInterpConstantTo(OldSlide,Goal,GetWorld()->GetDeltaSeconds(),2.85f);
    const bool Hear49=!bMuted && (!bAutomated || bRouteAudio);
    if(Slide!=OldSlide)
    {
        GarageAudio49.Door(GetWorld(),AWorkshopPawn::GarageOrigin44(),OldSlide,Slide,!Hear49);
        Walker->GarageSlide49=Slide;
        for(USceneComponent* Child:GarageSpace44->GetRootComponent()->GetAttachChildren())
            if(IsValid(Child) && Child->ComponentHasTag(TEXT("SlidingGarage49")))
                Child->SetRelativeLocation({0.,123.*Slide,0.});
    }
    Walker->bGarageOpen49=Open && Slide>=.97f;
    if(!Approach || Open) GarageAudio49.Denied=false;
    if(Approach && !Open && View==EView::Walk && Local.X>1200. && FMath::Abs(Room.Y)<89. &&
       GetWorld()->GetTimeSeconds()>=StationReadyAt)
    {
        if(!GarageAudio49.Denied && Hear49)
            Vectra::PlayFixture(GetWorld(),TEXT("Switch"),AWorkshopPawn::GarageOrigin44()+FVector(-507.,-85.,133.),.16f,.82f);
        GarageAudio49.Denied=true;
        ShowToast(!Leased ? TEXT("Garage locked. Open Company on your PC, then Garage.") :
            bSaveFailed ? TEXT("Save pending. Wait for progress to save.") :
            CompanyVisit ? TEXT("Finish the visit before entering the garage.") :
            TEXT("Put down what you're carrying to enter the garage."));
        StationReadyAt=GetWorld()->GetTimeSeconds()+3.;
    }
}

void AVectraLab::WalkGarage44()
{
    using namespace VectraUI;
    using FRun44=Vectra::FLine45;
    if(!bAtGarage44 || !Walker || !PlayerOwner || !Mode || bTitle || bSettings || View!=EView::Walk) return;
    if(!IsValid(GarageSpace44.Get())) return;
    const auto& Sim=Mode->Simulation;
    const bool Leased44=Sim.InGarage43(), Hired44=Sim.Team44().Hired!=0;
    const auto& Lot44=Sim.Line45();
    const double Now44=Sim.ElapsedSeconds();
    const int Stage44=Lot44.Stage(Now44);
    // Fittings cache their layout on the root. A purchase or hire is
    // visible on the next walk frame, even after a long pause or hitch.
    Vectra::BuildGarageFittings44(GarageSpace44,Surface,Sim,Sites54);
    const FVector Eye=Walker->EyeLocation();
    const FVector Here=Eye-AWorkshopPawn::GarageOrigin44();
    using FShift48=Vectra::FGarageLife48;
    const double RoomTime48=GetWorld()->GetTimeSeconds();
    auto Sam48=Hired44 ? FShift48::GiveWay(FShift48::Sample(Lot44,Now44,bReducedMotion),
        Here.X,Here.Y,Walker->GarageCart45) : FShift48::Mat;
    const double Speaking48=GarageTalkUntil48-RoomTime48;
    bool Contact54=true;
    if(Hired44 && !bReducedMotion)
        if(const auto* Staff54=GetWorld()->GetSubsystem<UEmployeeDuty54>())
            Contact54=Staff54->Present(*GarageSpace44.Get(),Lot44,Now44,Sam48,Speaking48>0.,false);
    const FVector Voice54=AWorkshopPawn::GarageOrigin44()+FVector(Sam48.X,Sam48.Y,133.);
    if(!bReducedMotion && Speaking48>0.)
        Sam48.Talking=FMath::SmoothStep(0.,.26,5.5-Speaking48)*FMath::SmoothStep(0.,.45,Speaking48);
    if(Speaking54())
    {
        if(!Hired44 || bMuted) Hush54();
        else
        {
            Move54(Voice54);
            if(!bReducedMotion) Sam48.Mouth=Mouth54();
        }
    }
    if(Hired44 && Speaking48>0. && !bReducedMotion && !Sam48.Yielding &&
       (Sam48.Task==FShift48::ETask::Stand || Sam48.Task==FShift48::ETask::Assemble ||
        Sam48.Task==FShift48::ETask::Qualify) &&
       Sam48.AlongX==0. && Sam48.AlongY==0.)
    {
        const double Angle48=FMath::RadiansToDegrees(FMath::Atan2(Here.Y-Sam48.Y,Here.X-Sam48.X));
        const double Turn48=std::remainder(Angle48-Sam48.Yaw,360.);
        const double Age53=5.5-Speaking48;
        const double Focus53=FMath::SmoothStep(0.,.34,Age53)*(1.-FMath::SmoothStep(1.1,1.85,Age53));
        // Return attention to the work before the subtitle fades. A second
        // shorter glance acknowledges the owner at the end of the line.
        const double Again53=FMath::SmoothStep(3.8,4.35,Age53)*FMath::SmoothStep(0.,.77,Speaking48);
        Sam48.Attention=(Focus53+.58*Again53)*(1.-FMath::SmoothStep(180.,265.,FVector::Dist2D(Here,FVector(Sam48.X,Sam48.Y,0.))));
        Sam48.Glance=FMath::Clamp(Turn48< -150. ? Turn48+360. : Turn48,-46.,45.)*Sam48.Attention;
    }
    Vectra::UpdateGarageArt45(GarageSpace44,Surface,Lot44,Now44,Hired44,bReducedMotion,Sam48);
    const bool Quick=PlayerOwner->IsInputKeyDown(Walker->Bindings.Key(EKeys::LeftShift));
    const bool Hear49=!bMuted && (!bAutomated || bRouteAudio);
    GarageAudio49.Technician(GetWorld(),AWorkshopPawn::GarageOrigin44(),Sam48,Now44,Hear49 && Hired44 && Contact54);
    const double Stride44=(Quick ? 112. : 93.)+((StepIndex&1) ? 3. : -2.);
    const double Moved44=FVector::Dist2D(Eye,LastWalkPosition);
    StepDistance+=Moved44;
    LastWalkPosition=Eye;
    if(StepDistance>=Stride44 && Moved44>0.)
    {
        if(Hear49) Vectra::PlayStep(GetWorld(),Vectra::EFooting::Concrete,Quick,StepIndex,0.f);
        ++StepIndex;
        StepDistance=FMath::Fmod(StepDistance,Stride44);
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
    Panel44.Chip(49,48,454,65,StudioInk.CopyWithNewOpacity(.87f));
    Panel44.Type(Leased44?TEXT("CHERRY HILL   /   GARAGE"):TEXT("CHERRY HILL   /   TOUR"),71,81,19,StudioLime);
    Panel44.Type(Money(Sim.Cash()),482,81,21,StudioWhite,600,1,115);
    const auto Press44=[&](const FKey& Key44){return Press54(Key44);};
    const FKey& Build44=Walker->Bindings.Key(EKeys::B);
    const bool Setup44=Press44(EKeys::Tab) || Press44(Build44);
    const bool Open44=GaragePreview45==INDEX_NONE && Setup44 && Leased44 && !bSaveFailed &&
        GetWorld()->GetTimeSeconds()>=StationReadyAt;
    if(Open44)
    {
        if(LineKey54.StartsWith(TEXT("Sam"))) Hush54();
        GarageTalkUntil48=-1.;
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
        bool CloseWithBuild44=Press44(Build44) && !Open44 && Build44!=EKeys::Enter;
        for(const FKey& Option44:Keys44) if(Option44==Build44) CloseWithBuild44=false;
        const bool Settings44=Press44(EKeys::F10);
        const bool Cancel44=Settings44 || !Leased44 || bSaveFailed || Press44(EKeys::Escape) ||
            CloseWithBuild44 || (!Open44 && Press44(EKeys::Tab)) || (Click44 && Hit44(69,424,186,46));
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
    // Aim at the technician's shoulder or head to talk. The bench, jig and
    // controls below the hands still use the same primary interaction.
    const FVector Toward48(Sam48.X-Here.X,Sam48.Y-Here.Y,130.-Here.Z);
    const double Reach48=Toward48|View44.Vector();
    const bool NearSam48=Hired44 && Reach48>0. && Reach48<=175. &&
        (Toward48-Reach48*View44.Vector()).SizeSquared()<27.*27.;
    auto& Shift54=GarageAudio49.Shift;
    using ERemark54=Vectra::FSamShift54::ERemark;
    const bool Asked54=NearSam48 && RoomTime48>=StationReadyAt && Press44(Walker->Bindings.Key(EKeys::E));
    const bool CanTalk54=Hired44 && !bSaveFailed && !Speaking54() && !Asked54 &&
        !Press44(Walker->Bindings.Key(EKeys::E)) && RoomTime48>=StationReadyAt &&
        RoomTime48>=GarageTalkUntil48 && !Sam48.Yielding &&
        Sam48.Task==FShift48::ETask::Stand && !Sam48.AlongX && !Sam48.AlongY &&
        Toward48.SizeSquared()<215.*215. && Reach48>0.;
    const double Hour54=CanTalk54 ? Vectra::WorldTime(Now44).Hour : 12.;
    const auto Remark54=Shift54.Observe(RoomTime48,Stage44,Hired44,CanTalk54,Hour54>=23. || Hour54<4.);
    const bool Intro54=Remark54==ERemark54::Introduction ||
        (Asked54 && Shift54.JustHired && Stage44==FRun44::Idle);
    if(Asked54 || Remark54!=ERemark54::None)
    {
        const Vectra::FSamHistory54 History54(Sim);
        const bool Recall54=History54.Customer() && Stage44==FRun44::Idle && !Shift54.Remembered &&
            Sam48.Task!=FShift48::ETask::Coffee && Remark54==ERemark54::None;
        const TCHAR* Main54=nullptr;
        const TCHAR* Extra54=nullptr;
        const TCHAR* Memory54=nullptr;
        FString Answer48,Extra48;
        if(Sam48.Task==FShift48::ETask::Coffee)
        {
            Main54=TEXT("SamCoffee"); Extra54=TEXT("SamMug");
            Answer48=TEXT("Your clean mug is on the shelf. I left mine by the soldering iron.");
            Extra48=TEXT("You can tell which mug is mine by the solder on the handle.");
        }
        else if(Lot44.Active>=0)
        {
            const FString Customer48=UTF8_TO_TCHAR(FRun44::Buyer(Lot44.Active));
            // Quote the accepted revision and installed tools of this lot.
            // A later upgrade cannot change the work already under way.
            const int Units53=FRun44::Qty(Lot44.Active);
            const FString Cards53=Units53==1 ? FString(TEXT("one card")) : FString::Printf(TEXT("%d cards"),Units53);
            const TCHAR* Goal53=Lot44.Design==1 ? TEXT("power draw") : Lot44.Design==2 ? TEXT("cooling") :
                Lot44.Design==3 ? TEXT("throughput") : TEXT("stability");
            switch(Stage44)
            {
                case FRun44::Ready:
                    Main54=TEXT("SamReady"); Extra54=TEXT("SamWage");
                    Answer48=Customer48+TEXT(" is on the board. Want me to take this one?");
                    Extra48=FString::Printf(TEXT("Assembly and test come to $%d. You still sign off on shipping."),
                        FRun44::Qty(Lot44.Active)*FRun44::Wage);
                    break;
                case FRun44::Assembling:
                case FRun44::Built:
                    Main54=Lot44.Auto ? TEXT("SamAuto") : TEXT("SamManual"); Extra54=TEXT("SamDrift");
                    Answer48=FString::Printf(TEXT("%s needs %s. The rig takes %d seconds for this run."),
                        *Customer48,*Cards53,Lot44.TestSeconds());
                    Extra48=Lot44.Auto ? FString::Printf(TEXT("I'll watch %s when I get this to the rig."),Goal53) :
                        FString::Printf(TEXT("Keep an eye on %s when you start the test at the rig."),Goal53);
                    break;
                case FRun44::Testing:
                    Main54=Lot44.Design==1 ? TEXT("SamPower") : Lot44.Design==2 ? TEXT("SamCool") :
                        Lot44.Design==3 ? TEXT("SamSpeed") : TEXT("SamStable");
                    Extra54=TEXT("SamDrift");
                    Answer48=Lot44.Auto ? FString::Printf(TEXT("%s is on the rig. I'm checking %s under load."),*Customer48,Goal53) :
                        FString::Printf(TEXT("For %s, I'd watch %s as the load builds."),*Customer48,Goal53);
                    Extra48=FString::Printf(TEXT("That's %s in %d seconds. %s"),*Cards53,Lot44.TestSeconds(),
                        (Lot44.Tools&2) ? TEXT("The upgraded rig earns its keep.") : TEXT("I watch for drift as the boards warm up."));
                    break;
                case FRun44::Tested:
                    Main54=TEXT("SamPass"); Extra54=TEXT("SamShip");
                    Answer48=FString::Printf(TEXT("%s passed the %d-second run. You can sign off at dispatch."),
                        *Customer48,Lot44.TestSeconds());
                    Extra48=TEXT("Shipping is yours. I'll keep the aisle clear.");
                    break;
                case FRun44::Shipping:
                    Main54=TEXT("SamRoad"); Extra54=TEXT("SamFirst");
                    Answer48=TEXT("It's on the road. We can collect at dispatch when the buyer has it.");
                    Extra48=TEXT("While we wait, look for your first approved model on the wall by the door.");
                    break;
                default:
                    Main54=TEXT("SamPaid"); Extra54=TEXT("SamFirst");
                    Answer48=Customer48+TEXT(" has the order. Their payment is waiting at dispatch.");
                    Extra48=TEXT("Your first model is on the wall by the door. We should frame its receipt.");
                    break;
            }
        }
        else
        {
            Main54=Lot44.Stock ? TEXT("SamKits") : TEXT("SamEmpty");
            Extra54=History54.Customer() ? TEXT("SamRig") : TEXT("SamFirst");
            Answer48=Lot44.Stock ? TEXT("Kits are on the trolley. Pick a buyer and I'll pull the sleeves.") :
                TEXT("We're out of kits. Check the trolley before you promise anyone a delivery.");
            Extra48=History54.Customer() ? TEXT("I used to sit through every export. I'd rather be here building cards.") :
                TEXT("Your first approval deserves a frame. It's on the wall by the door.");
        }
        // The history already survives a save and reload. Sam can remember
        // the actual customer, first approved model or a paid shift.
        int Helped49=0,Regular49=-1;
        for(int I=0;I<FRun44::BuyerCount;++I)
        {
            Helped49+=Lot44.Assisted[I]*FRun44::Qty(I);
            if(Lot44.Assisted[I] && (Regular49<0 || Lot44.Assisted[I]>Lot44.Assisted[Regular49])) Regular49=I;
        }
        const auto First49=Sim.ApprovalFor47(0);
        FString Memory49;
        if(Lot44.Active>=0 && Lot44.Assisted[Lot44.Active])
            Memory49=FString::Printf(TEXT("I've built for %s before. Their name always makes me double-check the pins."),
                UTF8_TO_TCHAR(FRun44::Buyer(Lot44.Active)));
        else if(Helped49>=15)
            Memory49=FString::Printf(TEXT("%d cards through my gloves. I'm keeping the old driver when we replace it."),Helped49);
        else if(Regular49>=0)
            Memory49=FString::Printf(TEXT("I still have the test notes for %s by the lamp."),
                UTF8_TO_TCHAR(FRun44::Buyer(Regular49)));
        else if(First49.ApprovedAt>=0. && First49.Model[0])
            Memory49=FString::Printf(TEXT("The %s by the door is my favourite. Your first approval deserves a frame."),
                UTF8_TO_TCHAR(First49.Model));
        if(Lot44.Active>=0 && Lot44.Assisted[Lot44.Active]) Memory54=TEXT("SamAgain");
        else if(Helped49>=15) Memory54=TEXT("SamGloves");
        else if(Regular49>=0) Memory54=TEXT("SamAgain");
        else Memory54=TEXT("SamFirst");

        const TCHAR* Take54=Main54;
        if(Intro54 || Recall54)
        {
            if(History54.Customer())
            {
                const auto Prior54=Sim.ApprovalFor47(History54.First);
                GarageReply48=FString::Printf(TEXT("My %s, %d GB. Look for my name under it on the wall by the door."),
                    UTF8_TO_TCHAR(Prior54.Model),Prior54.GB);
                Take54=TEXT("SamHire");
            }
            else
            {
                GarageReply48=History54.Referred ? TEXT("Jules gave me your number. Now we share a bench.") :
                    TEXT("I edit video for Night Drive. I'm here to help with assembly and testing.");
                Take54=TEXT("SamNew");
            }
            Shift54.Remembered=true;
        }
        else if(Remark54==ERemark54::Late)
        {
            Take54=TEXT("SamLate");
            GarageReply48=TEXT("These cards will still be here tomorrow.");
        }
        else if(GarageReply48==Answer48 && Remark54!=ERemark54::Pass)
        {
            GarageReply48=Extra48;
            Take54=Extra54;
        }
        else if(GarageReply48==Extra48 && !Memory49.IsEmpty() && Remark54!=ERemark54::Pass)
        {
            GarageReply48=Memory49;
            Take54=Memory54;
        }
        else GarageReply48=Answer48;
        Shift54.Replied(RoomTime48,Remark54);
        GarageTalkUntil48=RoomTime48+5.5;
        if(Asked54)
        {
            StationReadyAt=RoomTime48+.50;
        }
        if(Take54 && (!bAutomated || bRouteAudio)) Speak54(Take54,Voice54);
    }
    if(RoomTime48<GarageTalkUntil48)
    {
        Panel44.Chip(340,652,920,76,StudioInk.CopyWithNewOpacity(.94f));
        // Use one transcript. Put exact, changing order information below
        // the recording instead of showing two near-identical subtitles.
        const bool Caption54=LineKey54.StartsWith(TEXT("Sam"));
        Panel44.Type(Caption54 ? TEXT("GARAGE   /   SHIFT NOTES") : TEXT("SAM RIVERA"),363,674,16,StudioLime,700);
        if(NearSam48)
            Panel44.Type(Walker->Bindings.Label(EKeys::E)+TEXT("   Ask again"),1237,674,16,StudioBody,500,1,260);
        if(Caption54 && LineKey54!=TEXT("SamHire") && LineKey54!=TEXT("SamNew"))
        {
            const FString Role54=Lot44.Auto ? FString(TEXT("Delegated to Sam")) : Stage44==FRun44::Ready ?
                FString::Printf(TEXT("Delegate for $%d"),FRun44::Qty(Lot44.Active)*FRun44::Wage) : FString(TEXT("Owner run"));
            const FString Notes54=Lot44.Active<0 ?
                FString::Printf(TEXT("Kits on trolley    %d      /      Cards settled    %d      /      Sam's wages    $%d"),
                    int(Lot44.Stock),Lot44.Units(),Lot44.Wages()) :
                FString::Printf(TEXT("%s    /    %d %s    /    %d s test    /    %s"),
                    UTF8_TO_TCHAR(FRun44::Buyer(Lot44.Active)),FRun44::Qty(Lot44.Active),
                    FRun44::Qty(Lot44.Active)==1 ? TEXT("card") : TEXT("cards"),Lot44.TestSeconds(),
                    *Role54);
            Panel44.Type(Notes54,363,704,19,StudioWhite,500,0,874);
        }
        else Panel44.Type(GarageReply48,363,704,19,StudioWhite,500,0,874);
    }
    else if(NearSam48)
    {
        Panel44.Chip(630,680,340,50,StudioInk.CopyWithNewOpacity(.91f));
        Panel44.Type(Walker->Bindings.Label(EKeys::E)+TEXT("    Talk to Sam"),800,705,19,StudioWhite,600,.5f,313);
    }
    if(NearSam48) return;
    if(Zone44<=0)
    {
        if(Here.X< -300. && FMath::Abs(Here.Y)<110.) Panel44.Type(TEXT("Walk out to the court. Turn left for the patio."),800,835,18,StudioWhite,500,.5f,681);
        return;
    }
    const bool Production44=Leased44 && (Zone44>=3 || (Zone44==2 && Hired44));
    const bool Preview44=!Leased44 && (Zone44==3 || Zone44==4);
    const TCHAR* Names44[]={TEXT("Return to apartment"),TEXT("Garage & team"),
        Hired44 ? TEXT("Sam's station   /   Production") : TEXT("Review technician hire"),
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
    if(Speaking54()) Hush54();
    GarageTalkUntil48=-1.;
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
