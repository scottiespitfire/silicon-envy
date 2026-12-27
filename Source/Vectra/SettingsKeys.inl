// Settings > Controls. Capture reads the physical keyboard, including keys
// which select tabs outside this modal state. Back and reset stay reachable.
using FControls=Vectra::FWorkshopBindings;
auto& Controls=Walker->Bindings;
const int32 Begins[]={0,FControls::Apartment,FControls::BenchStart,FControls::Count};
const float Columns[]={266.f,630.f,994.f};
const auto ColumnOf=[](int32 I){return I<FControls::Apartment ? 0 : I<FControls::BenchStart ? 1 : 2;};
const auto ControlY=[&](int32 C,int32 Row){return 273.f+(C==2 && !Controls.bReference ? 26.5f : 36.f)*Row;};
const bool ReferenceHot=Over(268,713,222,52);
const bool RestoreHot=Over(506,713,277,52);
if (Controls.Waiting())
{
    if (Click && ReferenceHot) Controls.Cancel();
    else if (Controls.bReset)
    {
        if ((Click && RestoreHot) || Pressed(EKeys::Enter)) Controls.Restore();
    }
    else if (!Click) Controls.Capture(PlayerOwner);
}
else if ((Click && ReferenceHot) || Pressed(EKeys::Tab))
{
    Controls.bReference=!Controls.bReference;
    Controls.Notice.Reset();
}
else if (!Controls.bReference)
{
    const int32 Col=ColumnOf(Controls.Selected);
    const int32 Vertical=int32(Pressed(EKeys::Down))-int32(Pressed(EKeys::Up));
    const int32 Horizontal=int32(Pressed(EKeys::Right))-int32(Pressed(EKeys::Left));
    if (Horizontal || Vertical)
    {
        const int32 Row=Controls.Selected-Begins[Col];
        const int32 NewCol=(Col+Horizontal+3)%3;
        const int32 Size=Begins[NewCol+1]-Begins[NewCol];
        Controls.Selected=Begins[NewCol]+(Horizontal ? FMath::Min(Size-1,Row) : (Row+Vertical+Size)%Size);
        Controls.Notice.Reset();
    }
    if (Click)
        for (int32 I=0;I<FControls::Count;++I)
        {
            const int32 C=ColumnOf(I);
            if (Over(Columns[C],ControlY(C,I-Begins[C]),332,C==2 ? 26.f : 34.f))
            {
                Controls.Selected=I;
                Controls.bCapture=true;
                break;
            }
        }
    if (Pressed(EKeys::Enter)) Controls.bCapture=true;
    if (!Controls.bCapture && ((Click && RestoreHot) || Pressed(EKeys::Delete))) Controls.bReset=true;
    if (Controls.Waiting()) Controls.Notice.Reset();
}

const auto BindingHeading=[&](int32 Column,const TCHAR* Title)
{
    ShellUI.Type(Title,Columns[Column]+8,241,23,StudioWhite,700);
    Box(Columns[Column],261,332,1,Hairline);
};
const auto BindingRowUI=[&](int32 C,int32 Row,const FString& Caption,const FString& Value,int32 Index=INDEX_NONE)
{
    const float X=Columns[C],Y=ControlY(C,Row);
    const bool Dense=C==2 && !Controls.bReference;
    const float Height=Dense ? 26.f : 34.f, Mid=Y+Height*.5f;
    const bool Focused=Index==Controls.Selected;
    const bool Hot=Index>=0 && !Controls.Waiting() && Over(X,Y,332,Height);
    if (Hot || Focused) Round(X,Y,332,Height,4,Focused ? Lit : Raised);
    if (Focused) Box(X,Y+3,3,Height-6,Signal);
    ShellUI.Body(Caption,X+10,Mid,Dense ? 18 : 20,Focused || Hot ? StudioWhite : StudioBody,0,205);
    Round(X+220,Y+3,106,Height-6,3,Focused ? Signal : Graphite);
    ShellUI.Type(Focused && Controls.bCapture ? FString(TEXT("Press key")) : Value,
        X+273,Mid,Dense ? 16 : 17,Focused ? Graphite : StudioWhite,600,.5f,98);
};
if (!Controls.bReference)
{
    BindingHeading(0,TEXT("Movement"));
    BindingHeading(1,TEXT("Apartment"));
    BindingHeading(2,TEXT("Workbench"));
    for (int32 I=0;I<FControls::Count;++I)
    {
        const int32 C=ColumnOf(I);
        BindingRowUI(C,I-Begins[C],Controls.Action(I),Controls.Display(I),I);
    }
    Box(638,478,314,1,Hairline);
    ShellUI.Type(TEXT("AT THE BENCH"),639,505,17,StudioLime,600);
    ShellUI.Body(Controls.BenchLabel(EKeys::Enter)+TEXT(" aligns a part. Press again to fit."),639,534,19,StudioBody,0,314);
    ShellUI.Body(TEXT("Hold for stencil, heat and paste."),639,560,19,StudioBody,0,314);
    ShellUI.Body(TEXT("Tap for each pad, screw and lead."),639,586,19,StudioBody,0,314);
    ShellUI.Body(TEXT("Mouse controls stay available."),639,612,19,StudioMuted,0,314);
}
else
{
    BindingHeading(0,TEXT("Around the apartment"));
    BindingHeading(1,TEXT("Computer"));
    BindingHeading(2,TEXT("Bench and monitor"));
    BindingRowUI(0,0,TEXT("Look around"),TEXT("Mouse"));
    BindingRowUI(0,1,TEXT("Use / unpack"),Controls.Label(EKeys::E)+TEXT(" / Hold"));
    BindingRowUI(0,2,TEXT("Phone / pizza / move-in"),TEXT("Q"));
    BindingRowUI(0,3,TEXT("Shoot a basket"),TEXT("Click / ")+Controls.Label(EKeys::SpaceBar));
    BindingRowUI(0,4,TEXT("Radio volume"),TEXT("+ / -"));
    BindingRowUI(0,5,TEXT("Decorate"),Controls.Label(EKeys::B));
    BindingRowUI(0,6,TEXT("Choose decor"),TEXT("Arrows"));
    BindingRowUI(0,7,TEXT("Move desk rug"),TEXT("WASD"));
    BindingRowUI(0,8,TEXT("Apply / cancel decor"),TEXT("Enter / Esc"));
    BindingRowUI(0,9,TEXT("Settings"),TEXT("Esc / F10"));
    BindingRowUI(1,0,TEXT("Open desktop apps"),TEXT("1 to 7"));
    BindingRowUI(1,1,TEXT("Return to desktop"),TEXT("Home"));
    BindingRowUI(1,2,TEXT("Workshop / Studio"),TEXT("W / I"));
    BindingRowUI(1,3,TEXT("Open selected mail"),TEXT("Enter"));
    BindingRowUI(1,4,TEXT("Return to inbox"),TEXT("Backspace"));
    BindingRowUI(1,5,TEXT("Add required parts"),TEXT("A"));
    BindingRowUI(1,6,TEXT("Place order"),TEXT("B"));
    BindingRowUI(1,7,TEXT("Print shipping label"),TEXT("P"));
    BindingRowUI(1,8,TEXT("Book collection"),TEXT("S"));
    BindingRowUI(1,9,TEXT("Leave computer"),TEXT("Esc"));
    BindingRowUI(2,0,TEXT("Choose memory"),TEXT("1 / 2 / 3"));
    BindingRowUI(2,1,TEXT("Turn or tilt"),TEXT("Drag / arrows"));
    BindingRowUI(2,2,TEXT("Open field guide"),Controls.BenchLabel(EKeys::H));
    BindingRowUI(2,3,TEXT("Use tool"),Controls.BenchLabel(EKeys::Enter));
    BindingRowUI(2,4,TEXT("Start benchmark"),Controls.BenchLabel(EKeys::SpaceBar));
    BindingRowUI(2,5,TEXT("Monitor trace"),TEXT("Arrows"));
    BindingRowUI(2,6,TEXT("Monitor history"),TEXT("H"));
    BindingRowUI(2,7,TEXT("Monitor to bench"),TEXT("B"));
    BindingRowUI(2,8,TEXT("Stand up"),TEXT("Esc"));
    BindingRowUI(2,9,TEXT("Lift tested card"),Controls.Label(EKeys::E));
}
FString BindingHelp=Controls.Notice;
if (Controls.bReset) BindingHelp=TEXT("Restore all movement, apartment and workbench keys for every company?");
else if (Controls.bReference) BindingHelp=TEXT("Menus, computer apps, decorating and the test monitor use their own shortcuts.");
else if (BindingHelp.IsEmpty() && Controls.bCapture)
    BindingHelp=FString(TEXT("Choose a key for "))+Controls.Action(Controls.Selected)+TEXT(". Letters, numbers, arrows, Shift, Enter, Space, Backspace, Home or End.");
else if (BindingHelp.IsEmpty())
    BindingHelp=TEXT("Select with arrows, then press Enter or click a row. Walking and workbench keys can overlap.");
ShellUI.Body(BindingHelp,273,659,20,Controls.Waiting() ? StudioLime : StudioBody,0,1050);
Round(268,713,222,52,6,ReferenceHot ? Raised : Graphite);
ShellUI.Type(Controls.Waiting() ? TEXT("Esc   Cancel") : Controls.bReference ? TEXT("Tab   Edit keys") : TEXT("Tab   Shortcuts"),
    379,739,19,StudioWhite,600,.5f,201);
if (!Controls.bReference && !Controls.bCapture)
{
    Round(506,713,277,52,6,RestoreHot ? Raised : Graphite);
    ShellUI.Type(Controls.bReset ? TEXT("Enter   Confirm reset") : TEXT("Del   Restore defaults"),
        644,739,19,Controls.bReset ? StudioLime : StudioWhite,600,.5f,256);
}
return;
