// Non-shipping buyer fixture. The receipt and shop are Canvas controls inside
// SViewport, not separate Slate widgets. Exercise Slate -> viewport -> controller
// -> Canvas and let the existing receipt/draft/checkout assertions verify them.
const auto SlateInput54=[this,&At,Passed](float Time54,FKey Code54,bool Down54,
                                        FVector2D Target54=FVector2D::ZeroVector)
{
    At(Time54,[this,Time54,Code54,Down54,Target54,Passed](){
        const auto Reject54=[Passed,Time54](const TCHAR* Reason54){
            *Passed=false;
            UE_LOG(LogTemp,Error,TEXT("BUYER54 Slate input failed at %.2f (%s)"),Time54,Reason54);
        };
        auto* Client54=GetWorld()->GetGameViewport();
        if(!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")) ||
           !FSlateApplication::IsInitialized() || !Client54 || !Client54->GetWindow() ||
           !Client54->GetGameViewportWidget() || bTestPointer || bTestPress || bTestHeld)
            return Reject54(TEXT("requires isolated offscreen viewport without input overrides"));

        auto& App54=FSlateApplication::Get();
        const auto Widget54=Client54->GetGameViewportWidget();
        // Acquire the offscreen window once. Do not repair focus between
        // opening Mail and activating the lead, as that would mask a regression.
        if(Code54==EKeys::E && Down54)
        {
            App54.UsePlatformCursorForCursorUser(false);
            App54.SetUserFocus(0,Widget54);
        }
        if(App54.IsUsingPlatformCursorForCursorUser()) return Reject54(TEXT("virtual cursor unavailable"));
        const bool Focus54=App54.GetUserFocusedWidget(0).Get()==Widget54.Get();
        if(Code54!=EKeys::LeftMouseButton)
        {
            if(!Focus54) return Reject54(TEXT("keyboard focus left the viewport"));
            const FKeyEvent Event54(Code54,FModifierKeysState(),0u,false,0u,0u);
            if(Down54) App54.ProcessKeyDownEvent(Event54);
            else App54.ProcessKeyUpEvent(Event54);
        }
        else
        {
            const auto& Geometry54=Widget54->GetCachedGeometry();
            const FVector2D Size54=Geometry54.GetLocalSize();
            int32 Width54=0,Height54=0;
            PlayerOwner->GetViewportSize(Width54,Height54);
            if(Width54<=0 || Height54<=0 || Size54.X<=0. || Size54.Y<=0.)
                return Reject54(TEXT("empty viewport"));
            // Convert HUD coordinates through the actual letterbox and DPI.
            const double Scale54=FMath::Min(Width54/1600.,Height54/900.);
            const FVector2D Pixel54=FVector2D(Width54*.5,Height54*.5)+(Target54-FVector2D(800.,450.))*Scale54;
            const FVector2D Pos54=Geometry54.LocalToAbsolute(FVector2D(Pixel54.X*Size54.X/Width54,Pixel54.Y*Size54.Y/Height54));
            const auto Prev54=App54.GetCursorPos();
            App54.SetCursorPos(Pos54);
            App54.ProcessMouseMoveEvent(FPointerEvent(0,Pos54,Prev54,App54.GetPressedMouseButtons(),EKeys::Invalid,0.f,FModifierKeysState()));
            if(Down54) App54.OnMouseDown(Client54->GetWindow()->GetNativeWindow(),EMouseButtons::Left,Pos54);
            else App54.OnMouseUp(EMouseButtons::Left,Pos54);
            if(App54.GetPressedMouseButtons().Contains(EKeys::LeftMouseButton)!=Down54)
                return Reject54(TEXT("mouse button state mismatch"));
        }
        UE_LOG(LogTemp,Display,TEXT("STUDIO51 BUYER54 Slate t=%.2f focus=%d key=%s down=%d hud=%.0f,%.0f"),
               Time54,int(Focus54),*Code54.ToString(),int(Down54),Target54.X,Target54.Y);
    });
};
