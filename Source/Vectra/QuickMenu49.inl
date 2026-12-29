// Walking menu. The chosen action runs on the next frame, so the click that
// selects a camera or a ball cannot also release its shutter or take a shot.
bool AVectraLab::QuickMenu49()
{
    using namespace VectraUI;
    using Action=EQuick49;
    const auto Press=[&](const FKey& K){return Press54(K);};
    const bool Toggle=Press(EKeys::Tab) || (Walker && Press(Walker->Bindings.Key(EKeys::X)));
    if(!QuickOpen49 && !Toggle) return false;
    const bool Busy=!Walker || bTitle || bEntry36 || bSettings || View!=EView::Walk || bAtGarage44 ||
        bSaveFailed || CompanyVisit || Home.Decorating() || bOnSofa || bPhoneOpen || bInspectWeather ||
        Entertainment.CameraActive || Entertainment.Console.IsOpen() || OpenMovingBox!=INDEX_NONE ||
        Block48.Page>=0 || Block48.Peek || SlidingRail || ReturnJob45!=INDEX_NONE ||
        KeyPickupAt>=0. || BreakStarted>=0. || CoopBot.Dialogue.bChatOpen;
    const auto Close=[&](){
        QuickOpen49=false;
        bWaitPrimary54=bWaitSecondary54=true;
        if(Walker && View==EView::Walk && !bSettings && !bTitle && !bOnSofa && !bPhoneOpen && !Home.Decorating())
        {
            Walker->SetWalking(true);
            PlayerOwner->bShowMouseCursor=false;
            PlayerOwner->SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
        }
    };
    if(Busy)
    {
        if(QuickOpen49) Close();
        return false;
    }
    if(!QuickOpen49)
    {
        QuickOpen49=true; QuickRow49=0;
        Walker->SetWalking(false);
        PlayerOwner->bShowMouseCursor=true;
        FInputModeGameAndUI MenuInput;
        MenuInput.SetHideCursorDuringCapture(false);
        MenuInput.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        PlayerOwner->SetInputMode(MenuInput);
        Cue(Vectra::UiOpen);
    }
    else if(Toggle || Press(EKeys::Escape) || Press(EKeys::RightMouseButton) || Press(EKeys::F10) ||
        (!bAutomated && !FSlateApplication::IsInitialized()) || (!bAutomated && !FSlateApplication::Get().IsActive()))
    {
        if(Toggle || Press(EKeys::Escape) || Press(EKeys::RightMouseButton)) Cue(Vectra::UiBack);
        Close();
        return true;
    }
    const auto& Company=Mode->Simulation;
    const auto Here=Walker->EyeLocation()-Office->GetActorLocation();
    const auto Aim=PlayerOwner->GetControlRotation().Vector();
    const bool AtDoor=Here.Y< -35. && FMath::Abs(Here.X+220.)<117. && Aim.Y<-.27 && Aim.Z>-.45 &&
        FMath::Abs(Here.X+220.+Aim.X*(-215.-Here.Y)/Aim.Y)<76.;
    using Vectra::EDispatch;
    const bool Free=!WaitingEquipment.Held && !bCartonOpen && !Court.Held() &&
        !Kitchen.Carrying() && !Neighborhood.Carrying() && PizzaState!=3 && SpinPlace!=1 &&
        Company.Kit()!=Vectra::EKit::Carried && Company.Dispatch()!=EDispatch::Carrying &&
        Company.Dispatch()!=EDispatch::Labelled && Company.Dispatch()!=EDispatch::LabelInHand;
    struct FItem49 {Action Command; const TCHAR* Title;};
    TArray<FItem49,TInlineAllocator<16>> Items;
    const auto Add=[&](Action Code,const TCHAR* Label){Items.Add(FItem49{Code,Label});};
    if(Court.Held())
    {
        Add(Action::Round,TEXT("Next court game"));
        Add(Action::Ball,TEXT("Change basketball"));
        Add(Action::Practice,TEXT("Toggle free throws"));
    }
    if(Free && AtDoor) Add(Action::Peek,TEXT("Check peephole"));
    Add(Action::Jobs,Living48.Stage ? TEXT("Resume local job") : TEXT("Local jobs & collection"));
    if(PizzaState!=3) Add(Action::Phone,TEXT("Phone"));
    if(Here.X<60. && (Free || WaitingEquipment.Next()!=INDEX_NONE))
        Add(Action::Decor,WaitingEquipment.Held ? TEXT("Choose a spot") : TEXT("Decorate apartment"));
    if(Free)
    {
        Add(Action::Camera,TEXT("Camera"));
        Add(Action::Album,TEXT("Photo album"));
        if(Here.X<60.)
        {
            if(CoopBot.bActive)
            {
                Add(Action::Chat,TEXT("Talk to companion"));
                Add(Action::Wave,TEXT("Wave"));
                Add(Action::Mode,TEXT("Change companion task"));
                Add(Action::Look,TEXT("Change companion look"));
            }
            Add(Action::Bot,CoopBot.bActive ? TEXT("Dismiss companion") : TEXT("Invite AI companion"));
        }
    }
    Add(Action::Guide,bWalkHints ? TEXT("Hide controls") : TEXT("Show controls"));
    const int Count=Items.Num();
    const int Move=Toggle ? 0 : int(Press(EKeys::Down) || Press(EKeys::MouseScrollDown))-int(Press(EKeys::Up) || Press(EKeys::MouseScrollUp));
    QuickRow49=(QuickRow49+Count+Move)%Count;
    const float Scale=FMath::Min(Canvas->SizeX/1600.f,Canvas->SizeY/900.f);
    const float X=Canvas->SizeX/Scale-504.f;
    const float Height=204.f+Count*50.f;
    const float Y=(Canvas->SizeY/Scale-Height)*.5f;
    FStudioUI Menu(Canvas,0.f,0.f,Scale);
    float MX=0.f,MY=0.f;
    const bool Test=bAutomated && bTestPointer;
    const bool Mouse=Test || PlayerOwner->GetMousePosition(MX,MY);
    MX=(Test ? float(TestPointer.X) : MX/Scale)-X;
    MY=(Test ? float(TestPointer.Y) : MY/Scale)-Y;
    const bool Click=Mouse && (Test ? bTestPress : Press(EKeys::LeftMouseButton));
    if(Test) bTestPress=false;
    Menu.Rect(X,Y,456,Height,StudioInk.CopyWithNewOpacity(.975f));
    Menu.Rect(X,Y,456,3,StudioLime);
    Menu.Type(Court.Held() ? TEXT("COURT") : TEXT("QUICK ACTIONS"),X+26,Y+25,21,StudioLime,700);
    Menu.Type(TEXT("Esc    Close"),X+427,Y+25,17,StudioMuted,500,1.f);
    Menu.Body(TEXT("Click a row   /   Scroll or arrows + Enter"),X+26,Y+52,17,StudioBody,0,400);
    if(Click && (MX<0 || MX>=456 || MY<0 || MY>=Height || (MY<70 && MX>300))) {Cue(Vectra::UiBack); Close(); return true;}
    for(int I=0;I<Count;++I)
    {
        const float Top=69.f+50.f*I;
        const bool Hot=Mouse && MX>=16 && MX<440 && MY>=Top && MY<Top+48;
        const bool Focused=I==QuickRow49;
        if(Focused || Hot) Menu.Rect(X+16,Y+Top,424,48,Focused ? StudioRule : StudioPanel);
        if(Focused) Menu.Rect(X+16,Y+Top,3,48,StudioLime);
        Menu.Body(Items[I].Title,X+32,Y+Top+24,22,Hot || Focused ? StudioWhite : StudioBody,0,362);
        if(Focused) Menu.Type(TEXT(">"),X+418,Y+Top+23,21,StudioLime,600,1.f);
        if(!Toggle && ((Click && Hot) || (!Click && Focused && Press(EKeys::Enter))))
        {
            PendingQuick49=Items[I].Command;
            // Other destinations already play a dedicated cue next frame.
            if(PendingQuick49==Action::Camera || PendingQuick49==Action::Album ||
                PendingQuick49==Action::Guide || PendingQuick49==Action::Practice ||
                PendingQuick49==Action::Round || PendingQuick49==Action::Ball)
                Cue(Vectra::UiNavigate);
            Close();
            return true;
        }
    }
    const double Now49=GetWorld()->GetTimeSeconds();
    if(Move && !Toggle && Now49-Block48.LastMenuStep>=.075)
    {
        Block48.LastMenuStep=Now49;
        Cue(Vectra::UiAdjust);
    }
    const float Foot=Y+Height-119.f;
    Menu.Rect(X+24,Foot,408,1,StudioRule);
    Menu.Type(Company.InGarage43() ? TEXT("GARAGE    /    LEASED") : TEXT("GARAGE    /    LOCKED"),X+28,Foot+30,16,StudioLime,600);
    Menu.Body(Company.InGarage43() ? TEXT("Take the patio gate. Keep both hands free.") :
        TEXT("Lease on PC   /   Company > Garage"),X+28,Foot+60,19,StudioWhite,0,405);
    Menu.Body(TEXT("Turn left before the hoop, past the flats."),X+28,Foot+87,19,StudioBody,0,405);
    return true;
}
