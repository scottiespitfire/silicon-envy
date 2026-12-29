// Settings > Controls. Route each press once. In particular, opening capture
// must not assign that same click or the Enter that started it.
using FControls=Vectra::FWorkshopBindings;
auto& Controls=Walker->Bindings;
constexpr int32 ExtraRows=30;
constexpr int32 AccessPage=1+(FControls::Total-FControls::Count+ExtraRows-1)/ExtraRows;
constexpr int32 PageCount=AccessPage+1;
constexpr float Columns[]={266.f,630.f,994.f};
const auto FirstBinding=[](int32 Page){return Page ? FControls::Count+(Page-1)*ExtraRows : 0;};
const auto SelectPage=[&](int32 Page)
{
    Controls.Page=(Page+PageCount)%PageCount;
    Controls.Selected=Controls.Page==AccessPage ? 0 : FirstBinding(Controls.Page);
    Controls.bReference=false;
    Controls.Notice.Reset();
};
if (Controls.Page<0 || Controls.Page>=PageCount) SelectPage(0);

const bool ReferenceHot=Over(268,713,202,52);
const bool RestoreHot=Over(482,713,214,52);
const bool SingleHot=Over(708,713,170,52);
const bool PreviousHot=Over(890,713,78,52);
const bool NextHot=Over(1034,713,78,52);
const bool MoreHot=Over(630,477,332,68);
const bool AccessHot=Over(630,555,332,68);
const int32 Vertical=int32(Pressed(EKeys::Down))-int32(Pressed(EKeys::Up));
const int32 Horizontal=int32(Pressed(EKeys::Right))-int32(Pressed(EKeys::Left));
const bool Accept=Pressed(EKeys::Enter);
bool Browse=false;
if (Controls.Waiting())
{
    // The outer window also owns the close and Done buttons. All other
    // physical input (including mouse buttons and the wheel) goes to capture.
    if (Click && ReferenceHot) Controls.Cancel();
    else if (Controls.bReset)
    {
        if (Click ? RestoreHot : Accept) Controls.Restore();
    }
    else Controls.Capture(PlayerOwner);
}
else if (Click ? ReferenceHot : Pressed(EKeys::F1) || Pressed(EKeys::Tab))
{
    Controls.bReference=!Controls.bReference;
    Controls.Notice.Reset();
}
else if (Click ? PreviousHot : Pressed(EKeys::PageUp))
    SelectPage(Controls.Page-1);
else if (Click ? NextHot : Pressed(EKeys::PageDown))
    SelectPage(Controls.Page+1);
else if (!Controls.bReference)
{
    if (Click && Controls.Page==0 && MoreHot) SelectPage(1);
    else if (Click && Controls.Page==0 && AccessHot) SelectPage(AccessPage);
    else if (Click ? RestoreHot : Pressed(EKeys::Delete))
    {
        Controls.bReset=true;
        Controls.Notice.Reset();
    }
    else Browse=true;
}

const auto BindingHeading=[&](int32 Column,const TCHAR* Title)
{
    ShellUI.Type(Title,Columns[Column]+8,241,23,StudioWhite,700,0.f,315);
    Box(Columns[Column],261,332,1,Hairline);
};
const auto CompactRow=[&](int32 C){return C==2 && Controls.Page==0 && !Controls.bReference;};
const auto BindingTop=[&](int32 C,int32 Row){return 273.f+(CompactRow(C) ? 26.5f : 36.f)*Row;};
const auto BindingHeight=[&](int32 C){return CompactRow(C) ? 26.f : 34.f;};
const auto BindingRowUI=[&](int32 C,int32 Row,const FString& Caption,const FString& Value,int32 Index=INDEX_NONE)
{
    const bool Dense=CompactRow(C);
    const float X=Columns[C],Y=BindingTop(C,Row);
    const float Height=BindingHeight(C), Mid=Y+Height*.5f;
    const bool Focused=Index!=INDEX_NONE && Index==Controls.Selected;
    const bool Hot=Index>=0 && !Controls.Waiting() && Over(X,Y,332,Height);
    if (Hot || Focused) Round(X,Y,332,Height,4,Focused ? Lit : Raised);
    if (Focused) Box(X,Y+3,3,Height-6,Signal);
    ShellUI.Body(Caption,X+10,Mid,Dense ? 18 : 20,Focused || Hot ? StudioWhite : StudioBody,0,205);
    Round(X+220,Y+3,106,Height-6,3,Focused ? Signal : Graphite);
    ShellUI.Type(Focused && Controls.bCapture ? FString(TEXT("Listening")) : Value,
        X+273,Mid,Dense ? 16 : 17,Focused ? Graphite : StudioWhite,600,.5f,98);
};
if (Controls.bReference)
{
    BindingHeading(0,TEXT("Around the apartment"));
    BindingHeading(1,TEXT("Computer"));
    BindingHeading(2,TEXT("Bench and monitor"));
    BindingRowUI(0,0,TEXT("Quick menu"),Controls.Label(EKeys::X));
    BindingRowUI(0,1,TEXT("Use / unpack"),Controls.Label(EKeys::E));
    BindingRowUI(0,2,TEXT("Phone"),Controls.Label(EKeys::Q));
    BindingRowUI(0,3,TEXT("Shoot a basket"),Controls.Label(EKeys::SpaceBar));
    BindingRowUI(0,4,TEXT("Local jobs"),Controls.Label(EKeys::N));
    BindingRowUI(0,5,TEXT("Decorate"),Controls.Label(EKeys::B));
    BindingRowUI(0,6,TEXT("Undo placement"),TEXT("Ctrl + Z"));
    BindingRowUI(0,7,TEXT("Keyboard pointer"),TEXT("F6"));
    BindingRowUI(0,8,TEXT("Cancel / stand up"),TEXT("Esc"));
    BindingRowUI(0,9,TEXT("Settings"),TEXT("Esc"));
    BindingRowUI(1,0,TEXT("Open desktop apps"),TEXT("1 to 7"));
    BindingRowUI(1,1,TEXT("Return to desktop"),Controls.DeskLabel(EKeys::Home));
    BindingRowUI(1,2,TEXT("Workshop / Studio"),Controls.DeskLabel(EKeys::W)+TEXT(" / ")+Controls.DeskLabel(EKeys::I));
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
    BindingRowUI(2,4,TEXT("Start benchmark"),Controls.RelayLabel(EKeys::SpaceBar));
    BindingRowUI(2,5,TEXT("Pin result"),Controls.RelayLabel(EKeys::M));
    BindingRowUI(2,6,TEXT("Monitor history"),Controls.MonitorLabel(EKeys::H));
    BindingRowUI(2,7,TEXT("Monitor to bench"),Controls.MonitorLabel(EKeys::B));
    BindingRowUI(2,8,TEXT("Stand up"),TEXT("Esc"));
    BindingRowUI(2,9,TEXT("Lift tested card"),Controls.Label(EKeys::E));
}
else if (Controls.Page==AccessPage)
{
#include "ControlsAccess54.inl"
}
else
{
    // Keep the original 9 / 5 / 14 geometry and keyboard focus order.
    const int32 First=FirstBinding(Controls.Page);
    const int32 EndBinding=Controls.Page ? FMath::Min(First+ExtraRows,FControls::Total) : FControls::Count;
    const int32 Begins[]={First,Controls.Page ? First+10 : FControls::Apartment,
        Controls.Page ? First+20 : FControls::BenchStart,EndBinding};
    const int32 NumColumns=Controls.Page ? (EndBinding-First+9)/10 : 3;
    const auto ColumnOf=[&](int32 I){return I<Begins[1] ? 0 : I<Begins[2] ? 1 : 2;};
    if (Controls.Selected<First || Controls.Selected>=EndBinding) Controls.Selected=First;
    if (Browse)
    {
        if (Click && SingleHot) Controls.ClearSelected();
        else if (Click)
        {
            for (int32 I=First;I<EndBinding;++I)
            {
                const int32 C=ColumnOf(I);
                if (!Over(Columns[C],BindingTop(C,I-Begins[C]),332,BindingHeight(C))) continue;
                Controls.Selected=I;
                Controls.bCapture=true;
                Controls.Notice.Reset();
                break;
            }
        }
        else if (Pressed(EKeys::BackSpace)) Controls.ClearSelected();
        else if (Horizontal || Vertical)
        {
            const int32 Col=ColumnOf(Controls.Selected);
            const int32 Row=Controls.Selected-Begins[Col];
            const int32 NewCol=(Col+Horizontal+NumColumns)%NumColumns;
            const int32 Size=FMath::Min(Begins[NewCol+1],EndBinding)-Begins[NewCol];
            Controls.Selected=Begins[NewCol]+(Horizontal ? FMath::Min(Size-1,Row) : (Row+Vertical+Size)%Size);
            Controls.Notice.Reset();
        }
        else if (Accept)
        {
            Controls.bCapture=true;
            Controls.Notice.Reset();
        }
    }
    static constexpr const TCHAR* Headings[][3]={
        {TEXT("Movement"),TEXT("Apartment"),TEXT("Workbench")},
        {TEXT("Phone, mouse & camera"),TEXT("Actions & building"),TEXT("Placement")},
        {TEXT("Diagnostics"),TEXT("Photography"),TEXT("Desktop apps")},
        {TEXT("After Hours"),TEXT("Computer apps"),TEXT("Phone apps")}
    };
    for (int32 C=0;C<NumColumns;++C)
        BindingHeading(C,Controls.Page < int32(UE_ARRAY_COUNT(Headings)) ? Headings[Controls.Page][C] : TEXT("More actions"));
    for (int32 I=First;I<EndBinding;++I)
    {
        const int32 C=ColumnOf(I);
        BindingRowUI(C,I-Begins[C],Controls.Action(I),Controls.Display(I),I);
    }
    if (Controls.Page==0)
    {
        const auto JumpButton=[&](float Y,bool Hot,const TCHAR* Title,const TCHAR* Detail,const TCHAR* Shortcut)
        {
            Round(630,Y,332,68,6,Hot && !Controls.Waiting() ? Lit : Raised);
            ShellUI.Type(Title,644,Y+20,20,StudioWhite,600,0,202);
            ShellUI.Type(Shortcut,948,Y+20,17,StudioLime,600,1,90);
            ShellUI.Body(Detail,644,Y+46,17,StudioMuted,0,304);
        };
        JumpButton(477,MoreHot,TEXT("More controls"),TEXT("Phone, placement and stations"),TEXT("PgDn"));
        JumpButton(555,AccessHot,TEXT("Accessibility"),TEXT("Hold or toggle, pointer and look"),TEXT("PgUp"));
    }
}

FString BindingHelp=Controls.Notice;
if (Controls.bReset) BindingHelp=TEXT("Restore default keys and control options for all companies?");
else if (Controls.bReference) BindingHelp=TEXT("Esc backs out one step. With the keyboard pointer on, use arrows to move and Home or End to click.");
else if (BindingHelp.IsEmpty() && Controls.bCapture)
    BindingHelp=FString::Printf(TEXT("Choose a key, mouse button or wheel direction for %s. Esc cancels."),Controls.Action(Controls.Selected));
else if (BindingHelp.IsEmpty() && Controls.Page==AccessPage)
    BindingHelp=TEXT("Use Up and Down to select. Left, Right or Enter changes the setting.");
else if (BindingHelp.IsEmpty() && Controls.Page==0 &&
    (Controls.Bench(EKeys::SpaceBar)!=Controls.Relay(EKeys::SpaceBar) || Controls.Bench(EKeys::M)!=Controls.Relay(EKeys::M)))
    BindingHelp=FString::Printf(TEXT("Key conflict on Relay. Use %s to run and %s to pin, or rebind in Workbench."),
        *Controls.RelayLabel(EKeys::SpaceBar),*Controls.RelayLabel(EKeys::M));
else if (BindingHelp.IsEmpty())
    BindingHelp=TEXT("Click a row or use arrows and Enter to rebind. Page Up and Page Down switch pages.");
ShellUI.Body(BindingHelp,273,659,20,Controls.Waiting() ? StudioLime : StudioBody,0,1050);

const auto ControlButton=[&](float X,float W,bool Hot,const TCHAR* Title,bool Emphasize=false)
{
    Round(X,713,W,52,6,Hot ? Raised : Graphite);
    ShellUI.Type(Title,X+W*.5f,739,19,Emphasize ? StudioLime : StudioWhite,600,.5f,W-18);
};
ControlButton(268,202,ReferenceHot,Controls.Waiting() ? TEXT("Esc   Cancel") :
    Controls.bReference ? TEXT("F1   Edit controls") : TEXT("F1   Shortcuts"));
if (!Controls.bReference && !Controls.bCapture)
    ControlButton(482,214,RestoreHot,Controls.bReset ? TEXT("Enter   Confirm") : TEXT("Del   Reset all"),Controls.bReset);
if (!Controls.Waiting())
{
    if (!Controls.bReference && Controls.Page!=AccessPage)
        ControlButton(708,170,SingleHot,TEXT("Backspace   Reset"));
    ControlButton(890,78,PreviousHot,TEXT("PgUp"));
    ShellUI.Type(FString::Printf(TEXT("%d / %d"),Controls.Page+1,PageCount),1001,739,18,StudioLime,600,.5f,58);
    ControlButton(1034,78,NextHot,TEXT("PgDn"));
}
return;
