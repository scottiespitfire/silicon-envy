// Input ownership stays local to the HUD and its pawn, including a visiting client.
// Text entry and the Settings capture modal always receive physical keys.
bool AVectraLab::Undo54() const
{
    return (PlayerOwner->IsInputKeyDown(EKeys::LeftControl) || PlayerOwner->IsInputKeyDown(EKeys::RightControl)) &&
        PlayerOwner->WasInputKeyJustPressed(EKeys::Z);
}

bool AVectraLab::Press54(const FKey& K) const
{
    if(!Walker || !PlayerOwner || (!bAutomated && !FSlateApplication::Get().IsActive())) return false;
    const auto& Map=Walker->Bindings;
    if(bSettings && bSettingsKeys && Map.Waiting()) return PlayerOwner->WasInputKeyJustPressed(K);
    if(K==EKeys::Tab && PlayerOwner->WasInputKeyJustPressed(EKeys::Insert)) return true;
    if(bAssistPointer54 && (K==EKeys::Up || K==EKeys::Down || K==EKeys::Left || K==EKeys::Right ||
        K==EKeys::Home || K==EKeys::End)) return false;
    if(K==EKeys::LeftMouseButton)
    {
        if(bWaitPrimary54) return false;
        if(bAssistPointer54 && PlayerOwner->WasInputKeyJustPressed(EKeys::Home)) return true;
    }
    if(K==EKeys::RightMouseButton)
    {
        if(bWaitSecondary54) return false;
        if(bAssistPointer54 && PlayerOwner->WasInputKeyJustPressed(EKeys::End)) return true;
    }
    return PlayerOwner->WasInputKeyJustPressed(Map.Pointer(K));
}

bool AVectraLab::Down54(const FKey& K) const
{
    if(!Walker || !PlayerOwner || (!bAutomated && !FSlateApplication::Get().IsActive())) return false;
    if(K==EKeys::LeftMouseButton)
    {
        if(bWaitPrimary54) return false;
        if(bAssistPointer54 && PlayerOwner->IsInputKeyDown(EKeys::Home)) return true;
    }
    if(K==EKeys::RightMouseButton)
    {
        if(bWaitSecondary54) return false;
        if(bAssistPointer54 && PlayerOwner->IsInputKeyDown(EKeys::End)) return true;
    }
    return PlayerOwner->IsInputKeyDown(Walker->Bindings.Pointer(K));
}

void AVectraLab::PrepareControls54()
{
    auto& Map=Walker->Bindings;
    const bool Focused54=bAutomated || FSlateApplication::Get().IsActive();
    const bool Cursor54=PlayerOwner->bShowMouseCursor && !Entertainment.CameraActive && !(bSettings && bSettingsKeys);
    if(!Focused54 || !Cursor54 || !Map.bKeyboardMouse) bAssistPointer54=false;
    else if(PlayerOwner->WasInputKeyJustPressed(EKeys::F6))
    {
        bAssistPointer54=!bAssistPointer54;
        if(bAssistPointer54)
        {
            float X=0.f,Y=0.f;
            if(bAutomated || !PlayerOwner->GetMousePosition(X,Y)) {X=Canvas->SizeX*.5f;Y=Canvas->SizeY*.5f;}
            AssistCoords54=FVector2D(X,Y);
        }
    }
    if(bAssistPointer54)
    {
        const auto Axis54=[this](FKey Positive,FKey Negative){
            return double(PlayerOwner->IsInputKeyDown(Positive))-double(PlayerOwner->IsInputKeyDown(Negative));};
        const FVector2D Dir54(Axis54(EKeys::Right,EKeys::Left),Axis54(EKeys::Down,EKeys::Up));
        const double Speed54=PlayerOwner->IsInputKeyDown(EKeys::LeftShift) ? .084 : .65;
        AssistCoords54+=Dir54.GetSafeNormal()*Speed54*Canvas->SizeY*FMath::Min(.05f,GetWorld()->GetDeltaSeconds());
        AssistCoords54.X=FMath::Clamp(AssistCoords54.X,0.,double(Canvas->SizeX-1));
        AssistCoords54.Y=FMath::Clamp(AssistCoords54.Y,0.,double(Canvas->SizeY-1));
        if(!bAutomated) PlayerOwner->SetMouseLocation(int32(AssistCoords54.X),int32(AssistCoords54.Y));
    }
    const auto Held54=[this,&Map](const FKey& K,const FKey& Alt){
        return PlayerOwner->IsInputKeyDown(Map.Pointer(K)) || (bAssistPointer54 && PlayerOwner->IsInputKeyDown(Alt));};
    bWaitPrimary54=!Focused54 || (bWaitPrimary54 && Held54(EKeys::LeftMouseButton,EKeys::Home));
    bWaitSecondary54=!Focused54 || (bWaitSecondary54 && Held54(EKeys::RightMouseButton,EKeys::End));
    if(!Focused54 || View!=EView::Lab || bSettings || bBenchGuide || !Map.bToggleZoom) bZoomLatched54=false;
    else if(Press54(EKeys::RightMouseButton)) bZoomLatched54=!bZoomLatched54;
    RelayInput54.Sample(PlayerOwner,Map,Focused54 && !bTitle && !bSettings && !bTestLog &&
        View==EView::Test && !WaitingForMat());
}
