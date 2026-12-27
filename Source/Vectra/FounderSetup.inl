// One optional step between choosing a slot and creating a company.
// Until Move in, nothing on this page can change a save or the live company.
if(bTitle && !bSettings && bMakingFounder)
{
    FStudioUI Sheet(Canvas,Left,Top,Scale);
    const bool Ready=Clock>=AllowClickAt;
    const bool ShiftDown=PlayerOwner->IsInputKeyDown(EKeys::LeftShift) || PlayerOwner->IsInputKeyDown(EKeys::RightShift);
    const bool CtrlDown=PlayerOwner->IsInputKeyDown(EKeys::LeftControl) || PlayerOwner->IsInputKeyDown(EKeys::RightControl);
    const auto TypingName=[&](){return FounderFocus==0 || FounderFocus==1;};
    const auto SetFocusTo=[&](int32 Index){
        FounderFocus=Index;
        bReplaceFounder=TypingName();
        MenuNotice.Reset();
    };
    const bool BackHover=Over(236,728,172,62);
    if((Ready && Pressed(EKeys::Escape)) || (Click && BackHover))
    {
        if(TypingName() && !Click) SetFocusTo(INDEX_NONE);
        else { bMakingFounder=false; AllowClickAt=Clock+.14; MenuNotice.Reset(); Cue(Vectra::UiBack); }
        return;
    }
    if(Ready && Pressed(EKeys::Tab)) SetFocusTo(FounderFocus<0 ? (ShiftDown ? 10 : 0) : (FounderFocus+(ShiftDown ? 10 : 1))%11);
    if(Click)
    {
        if(Over(633,217,334,54)) SetFocusTo(0);
        else if(Over(987,217,374,54)) SetFocusTo(1);
        else SetFocusTo(INDEX_NONE);
    }
    const bool SubmitName=Ready && Pressed(EKeys::Enter);
    const bool WasTyping=TypingName();
    if(WasTyping)
    {
        FString& Value=FounderFocus==0 ? FounderName : FounderBusiness;
        const auto Insert=[&](TCHAR Letter){
            if(bReplaceFounder) {Value.Reset(); bReplaceFounder=false;}
            MenuNotice.Reset();
            if(Letter=='\b') { if(!Value.IsEmpty()) Value.LeftChopInline(1); return; }
            if(Value.Len()>=20 || (Value.IsEmpty() && Letter==' ')) return;
            if(ShiftDown || Value.IsEmpty() || Value.EndsWith(TEXT(" "))) Letter=FChar::ToUpper(Letter);
            Value.AppendChar(Letter);
        };
        if(SubmitName) SetFocusTo(INDEX_NONE);
        else if(CtrlDown) { if(Pressed(EKeys::A)) bReplaceFounder=true; }
        else
        {
            static const FKey AlphaKeys[]={EKeys::A,EKeys::B,EKeys::C,EKeys::D,EKeys::E,EKeys::F,EKeys::G,EKeys::H,EKeys::I,EKeys::J,EKeys::K,EKeys::L,EKeys::M,EKeys::N,EKeys::O,EKeys::P,EKeys::Q,EKeys::R,EKeys::S,EKeys::T,EKeys::U,EKeys::V,EKeys::W,EKeys::X,EKeys::Y,EKeys::Z};
            static const FKey DigitKeys[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
            for(int K=0;K<26;++K) if(Pressed(AlphaKeys[K])) Insert(TCHAR('a'+K));
            for(int K=0;K<10;++K) if(Pressed(DigitKeys[K])) Insert(ShiftDown && K==7 ? TCHAR('&') : TCHAR('0'+K));
            if(Pressed(EKeys::BackSpace)) Insert(TCHAR('\b'));
            if(Pressed(EKeys::SpaceBar)) Insert(TCHAR(' '));
            if(Pressed(EKeys::Hyphen)) Insert(TCHAR('-'));
            if(Pressed(EKeys::Period)) Insert(TCHAR('.'));
        }
    }
    // The shortcut is deliberately outside text input. Clicking the control
    // also dismisses focus via the same path as the other mouse choices.
    const bool GuideHover=Over(1141,91,220,46);
    if(Ready && ((Click && GuideHover) || (!WasTyping && !CtrlDown && Pressed(EKeys::G))))
    {
        bGuided36=!bGuided36;
        Cue(Vectra::UiOpen);
    }
    const bool StartHover=Over(1104,727,257,62);
    const bool QuickHover=Over(865,727,218,62);
    const bool Quick=(Click && QuickHover) || (SubmitName && FounderFocus==10);
    if(Quick || (Click && StartHover) || (SubmitName && !WasTyping && (FounderFocus==9 || FounderFocus==INDEX_NONE)))
    {
        FounderDraft.Keys=Quick ? 1 : 0;
        StartSlot(true);
        if(!bTitle) Cue(Vectra::UiConfirm);
        return;
    }
    const auto BorderTone=Swatch(0x384649);
    const auto QuietTone=Swatch(0xB0C1BF);
    const auto DarkTone=Swatch(0x101719);
    const auto FillTone=Swatch(0x1D292C);
    Box(-Left/Scale,-Top/Scale,Canvas->SizeX/Scale,Canvas->SizeY/Scale,DarkTone.CopyWithNewOpacity(.46f));
    Sheet.Chip(194,69,1212,762,BorderTone,17);
    Sheet.Chip(195,70,1210,760,DarkTone,17);
    Sheet.Rect(238,112,30,4,StudioLime);
    Sheet.Type(TEXT("CHERRY HILL FLATS   /   APARTMENT 3B"),280,114,19,StudioLime,600);
    Sheet.Body(TEXT("Show your next task as you play"),1119,114,19,QuietTone,1,410);
    Sheet.Chip(1141,91,220,46,GuideHover ? StudioWhite : bGuided36 ? StudioLime : BorderTone,6);
    Sheet.Chip(1142,92,218,44,bGuided36 ? Swatch(0x24371F) : FillTone,5);
    Sheet.Chip(1154,100,28,28,WasTyping ? BorderTone : Swatch(0x465759),4);
    Sheet.Type(TEXT("G"),1168,114,17,WasTyping ? QuietTone : StudioWhite,600,.5f);
    Sheet.Type(bGuided36 ? TEXT("Task hints ON") : TEXT("Task hints OFF"),1196,114,19,
        bGuided36 ? StudioLime : StudioWhite,600,0,151);
    Sheet.Line(238,149,1361,149,StudioRule);
    Sheet.Chip(238,183,344,506,FillTone,12);
    Sheet.Type(TEXT("FOUNDER ID"),260,214,18,QuietTone,600);
    Sheet.Type(TEXT("APT 3B"),558,214,18,StudioLime,600,1);
    Sheet.Rect(260,242,300,300,Swatch(0xA2C3B9));
    Sheet.Rect(260,501,300,41,Swatch(0x88AAA2));
    Sheet.Type(FounderName,260,583,32,StudioWhite,700,0,300);
    Sheet.Type(FounderBusiness,260,619,21,QuietTone,500,0,300);
    Sheet.Line(260,648,510,648,BorderTone);
    Sheet.Line(510,648,524,662,BorderTone);
    Sheet.Line(524,662,554,662,BorderTone);
    Sheet.Rect(554,659,6,6,StudioLime);
    for(int I=0;I<2;++I)
    {
        const float X=I ? 987.f : 633.f, W=I ? 374.f : 334.f;
        const bool Active=FounderFocus==I;
        const auto& Value=I ? FounderBusiness : FounderName;
        Sheet.Type(I ? TEXT("COMPANY NAME") : TEXT("YOUR NAME"),X,194,17,Active ? StudioLime : QuietTone);
        if(Active) Sheet.Type(FString::Printf(TEXT("%d/20"),Value.Len()),X+W,194,16,QuietTone,500,1);
        Sheet.Chip(X,217,W,54,Active ? StudioLime : Over(X,217,W,54) ? QuietTone : BorderTone,6);
        Sheet.Chip(X+1,218,W-2,52,Active && bReplaceFounder ? Swatch(0x344B30) : FillTone,5);
        Sheet.Type(Active && !bReplaceFounder && FMath::Fmod(Clock,1.)<.5 ? Value+TEXT("|") : Value,X+16,244,22,StudioWhite,600,0,W-32);
    }
    const auto PickStyle=[&](int Id,const TCHAR* Caption,uint8& Value,std::initializer_list<const TCHAR*> Values){
        const float X=(Id%2) ? 987.f : 633.f, W=(Id%2) ? 374.f : 334.f, Y=313.f+81.f*(Id/2);
        const bool Prev=Over(X,Y,54,47), Next=Over(X+54,Y,W-54,47);
        const bool Focused=FounderFocus==Id+2;
        const int Delta=(Click && Prev) || (Focused && Pressed(EKeys::Left)) ? -1 :
            (Click && Next) || (Focused && (Pressed(EKeys::Right)||SubmitName)) ? 1 : 0;
        if(Delta)
        {
            SetFocusTo(Id+2);
            const int Count=int(Values.size());
            Value=uint8((Value+Delta+Count)%Count);
            Cue(Vectra::UiOpen);
        }
        Sheet.Type(Caption,X,Y-16,16,QuietTone,600);
        Sheet.Chip(X,Y,W,47,Focused || Prev || Next ? Swatch(0x293A3D) : FillTone,5);
        Sheet.Type(*(Values.begin()+Value),X+W*.5f,Y+23,21,StudioWhite,600,.5f,W-87);
        for(int Dir : {-1,1})
        {
            const float A=Dir<0 ? X+24 : X+W-24;
            const auto Tint=(Dir<0 ? Prev : Next) || Focused ? StudioLime : QuietTone;
            for(int Side : {-1,1}) Sheet.Line(A+3*Dir,Y+23,A-4*Dir,Y+23+Side*7,Tint,2.f);
        }
    };
    auto& Person=FounderDraft;
    PickStyle(0,TEXT("SKIN"),Person.Skin,{TEXT("Porcelain"),TEXT("Sand"),TEXT("Honey"),TEXT("Caramel"),TEXT("Chestnut"),TEXT("Umber")});
    PickStyle(1,TEXT("HAIR"),Person.Hair,{TEXT("Shaved"),TEXT("Side sweep"),TEXT("Coils"),TEXT("Bob"),TEXT("High bun"),TEXT("Long waves")});
    PickStyle(2,TEXT("HAIR COLOR"),Person.HairColor,{TEXT("Espresso"),TEXT("Chestnut"),TEXT("Copper"),TEXT("Honey blond"),TEXT("Silver")});
    PickStyle(3,TEXT("FACIAL HAIR"),Person.FacialHair,{TEXT("None"),TEXT("Moustache"),TEXT("Full beard")});
    PickStyle(4,TEXT("SHIRT"),Person.Shirt,{TEXT("Spruce"),TEXT("Cobalt"),TEXT("Clay"),TEXT("Plum"),TEXT("Graphite"),TEXT("Oat")});
    PickStyle(5,TEXT("GLASSES"),Person.Glasses,{TEXT("None"),TEXT("Round"),TEXT("Square")});
    DrawFounderPortrait(Canvas,Left+260*Scale,Top+242*Scale,300*Scale,Person);
    Sheet.Type(TEXT("CHOOSE ONE STARTING PERK"),633,562,19,StudioWhite,600);
    Sheet.Body(TEXT("Tab to select   /   Arrows to change"),1361,562,17,QuietTone,1,354);
    static const TCHAR* const Reasons[]={TEXT("Gamer"),TEXT("Repairer"),TEXT("Entrepreneur")};
    static const TCHAR* const Perks[]={TEXT("Score preview"),TEXT("Less damage"),TEXT("Faster deliveries")};
    static const TCHAR* const Stories[]={
        TEXT("My old PC left me out on game night. I build for friends on a budget."),
        TEXT("I learned to fix PCs by rescuing the ones our school threw out."),
        TEXT("I used to build PCs for friends. Now I want my name on the box.")};
    static const TCHAR* const Benefits[]={
        TEXT("See an estimated score before the Relay benchmark finishes."),
        TEXT("Scorching the board costs 5 quality points instead of 10."),
        TEXT("Workshop equipment arrives in 10 seconds instead of 15.")};
    if(FounderFocus==8 && (Pressed(EKeys::Left)||Pressed(EKeys::Right)||SubmitName))
        Person.Story=uint8((Person.Story+(Pressed(EKeys::Left)?2:1))%3);
    for(int I=0;I<3;++I)
    {
        const float X=633+246*I;
        const bool Hot=Over(X,588,236,52);
        if(Hot && Click) {Person.Story=uint8(I); SetFocusTo(8); Cue(Vectra::UiOpen);}
        const bool Chosen=Person.Story==I;
        Sheet.Chip(X,588,236,52,Chosen ? StudioLime : Hot ? QuietTone : BorderTone,6);
        Sheet.Chip(X+1,589,234,50,Chosen ? Swatch(0x24371F) : FillTone,5);
        Sheet.Type(Reasons[I],X+118,603,20,Chosen ? StudioLime : StudioWhite,700,.5f);
        Sheet.Body(Perks[I],X+118,625,17,Chosen ? StudioWhite : QuietTone,.5f,223);
        if(Chosen && FounderFocus==8) Sheet.Rect(X+68,636,100,2,StudioLime);
    }
    Sheet.Body(Benefits[Person.Story],633,660,21,StudioLime,0,728);
    Sheet.Body(Stories[Person.Story],633,686,18,QuietTone,0,728);
    Sheet.Line(238,707,1361,707,StudioRule);
    Sheet.Type(TEXT("ESC  BACK"),238,758,20,BackHover ? StudioLime : StudioBody);
    if(!MenuNotice.IsEmpty()) Sheet.Body(MenuNotice,407,758,19,WarnAmber,0,436);
    else
    {
        const bool QuickInfo=QuickHover || FounderFocus==10;
        Sheet.Body(TEXT("Move in   /   Unlock 3B and place furniture."),407,745,18,
            QuickInfo ? QuietTone : StudioWhite,0,436);
        Sheet.Body(TEXT("Quick start   /   Furniture already in place."),407,771,18,
            QuickInfo ? StudioWhite : QuietTone,0,436);
    }
    Sheet.Chip(865,727,218,62,QuickHover || FounderFocus==10 ? StudioLime : BorderTone,8);
    Sheet.Chip(866,728,216,60,FillTone,7);
    Sheet.Type(TEXT("QUICK START"),974,758,20,QuickHover || FounderFocus==10 ? StudioLime : StudioBody,600,.5f);
    Sheet.Chip(1104,727,257,62,StartHover || FounderFocus==9 ? StudioWhite : StudioLime,8);
    Sheet.Type(TEXT("MOVE IN"),1132,758,25,StudioInk,700);
    Sheet.Arrow(1326,758,StudioInk,11);
    Sheet.Body(TEXT("Both starts include a home PC. Open Mail there for your first order."),1361,809,18,QuietTone,1,930);
    return;
}
