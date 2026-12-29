// Included only on the last controls page. Use the same focus and hit target
// for keyboard and mouse. The pointer emulator stays off inside this editor.
struct FControlOption
{
    const TCHAR* Title;
    const TCHAR* Detail;
    bool& Value;
    bool ToggleMode;
};
FControlOption Options[]={
    {TEXT("Move faster"),TEXT("Press again to return to walking speed."),Controls.bToggleSprint,true},
    {TEXT("Zoom"),TEXT("Press again to return to your usual view."),Controls.bToggleZoom,true},
    {TEXT("Tool keys"),TEXT("Use key presses for held tool actions. Dragging stays manual."),Controls.bToggleTools,true},
    {TEXT("Invert horizontal look"),TEXT("Reverse left and right mouse movement."),Controls.bInvertX,false},
    {TEXT("Invert vertical look"),TEXT("Reverse up and down mouse movement."),Controls.bInvertY,false},
    {TEXT("Keyboard pointer"),TEXT("F6 in cursor views. Move with arrows. Home clicks, End right-clicks."),Controls.bKeyboardMouse,false}
};
constexpr int32 OptionCount=UE_ARRAY_COUNT(Options);
constexpr float OptionTop=267.f, OptionPitch=54.f;
if (Controls.Selected<0 || Controls.Selected>=OptionCount) Controls.Selected=0;
if (Browse)
{
    int32 Change=INDEX_NONE;
    if (Click)
    {
        for (int32 I=0;I<OptionCount;++I)
            if (Over(266,OptionTop+OptionPitch*I,1060,OptionPitch-2)) { Change=I; break; }
    }
    else if (Vertical)
    {
        Controls.Selected=(Controls.Selected+Vertical+OptionCount)%OptionCount;
        Controls.Notice.Reset();
    }
    else if (Accept || Horizontal || Pressed(EKeys::SpaceBar)) Change=Controls.Selected;
    if (Change!=INDEX_NONE)
    {
        Controls.Selected=Change;
        auto& Option=Options[Change];
        Option.Value=!Option.Value;
        Controls.Save();
        Controls.Notice.Reset();
    }
}
ShellUI.Type(TEXT("Accessibility"),274,241,23,StudioWhite,700);
ShellUI.Body(TEXT("Preferences   /   P   for look sensitivity and reduced motion"),1316,241,18,StudioMuted,1,700);
Box(266,261,1060,1,Hairline);
for (int32 I=0;I<OptionCount;++I)
{
    const auto& Option=Options[I];
    const float Y=OptionTop+OptionPitch*I,Mid=Y+26;
    const bool Focused=I==Controls.Selected;
    const bool Hot=!Controls.Waiting() && Over(266,Y,1060,OptionPitch-2);
    if (Focused || Hot) Round(266,Y,1060,OptionPitch-2,5,Focused ? Lit : Raised);
    if (Focused) Box(266,Y+6,3,40,Signal);
    ShellUI.Type(Option.Title,282,Mid,21,StudioWhite,600,0,242);
    ShellUI.Body(Option.Detail,542,Mid,18,Focused || Hot ? StudioBody : StudioMuted,0,612);
    Round(1174,Y+9,138,34,5,Focused ? Signal : Graphite);
    const TCHAR* State=Option.ToggleMode ? (Option.Value ? TEXT("Toggle") : TEXT("Hold")) :
        (Option.Value ? TEXT("On") : TEXT("Off"));
    ShellUI.Type(State,1243,Mid,19,Focused ? Graphite : (Option.Value ? StudioLime : StudioWhite),600,.5f,122);
}
Box(266,594,1060,1,Hairline);
ShellUI.Body(TEXT("Hold keeps an action active while pressed. Toggle starts it on one press and ends it on the next."),
    274,618,18,StudioMuted,0,1040);
