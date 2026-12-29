// The title and confirmations use the same camera, pointer projection and
// high-DPI text path as the apartment. No menu event reaches the room.
if (Confirmation!=EPrompt::None)
{
    const bool Replacing=Confirmation==EPrompt::Replace;
    const bool Failed=Confirmation==EPrompt::FailedExit || Confirmation==EPrompt::FailedMenu;
    const bool Discard=Confirmation==EPrompt::DiscardExit || Confirmation==EPrompt::DiscardMenu;
    const bool Quit=Confirmation==EPrompt::Exit || Confirmation==EPrompt::FailedExit || Confirmation==EPrompt::DiscardExit;
    const bool Playing=ActiveSlot>=0;
    const FString Heading=Failed ? TEXT("Could not save progress") : Discard ? TEXT("Discard unsaved changes?") :
        Replacing ? FString::Printf(TEXT("Replace save %02d?"),SelectedSlot+1) :
        Quit ? TEXT("Exit game?") : TEXT("Return to main menu?");
    const FString Detail=Failed ? TEXT("Check disk space, access and other running copies of the game.") :
        Discard ? TEXT("You will lose any progress since the last successful save.") :
        Replacing ? TEXT("A new game will replace the progress in this slot.") :
        Playing ? FString::Printf(TEXT("Your progress will be saved in slot %02d."),ActiveSlot+1) :
        TEXT("Your saved companies will be here when you return.");
    const TCHAR* Action=Failed?TEXT("Retry save"):Discard?TEXT("Discard changes"):Replacing?TEXT("Replace save"):
        Quit?(Playing?TEXT("Save and exit"):TEXT("Exit game")):TEXT("Save and return");
    const bool CancelHot=Over(497,493,258,62);
    const bool ConfirmHot=Over(771,493,333,62);
    Box(-Left/Scale,-Top/Scale,Canvas->SizeX/Scale,Canvas->SizeY/Scale,FLinearColor(.002f,.004f,.007f,.74f));
    {
        VectraUI::FCanvasFill DialogShadow(160);
        DialogShadow.SoftRect(Left+452.f*Scale,Top+295.f*Scale,696.f*Scale,309.f*Scale,14.f*Scale,StudioInk.CopyWithNewOpacity(.48f),12.f*Scale,14.f*Scale);
        DialogShadow.Flush(Canvas);
    }
    FStudioUI Dialog(Canvas,Left,Top,Scale);
    Dialog.Chip(451,290,698,311,StudioRule,14);
    Dialog.Chip(452,291,696,309,StudioInk,14);
    Round(466,292,668,1.2f,.5f,StudioWhite.CopyWithNewOpacity(.12f));
    Box(497,326,48,4,Replacing ? FLinearColor(1.f,.45f,.14f) : StudioLime);
    Dialog.Type(Heading,497,375,36,StudioWhite,700,0,610);
    Dialog.Body(Detail,497,431,24,StudioBody,0,609);
    Round(496,492,260,64,8,CancelHot ? Swatch(0x45585B) : StudioRule);
    Round(497,493,258,62,7,CancelHot ? Swatch(0x2B383B) : StudioPanel);
    Round(771,493,333,62,7,ConfirmHot ? White : (Discard || Replacing) ? FLinearColor(1.f,.56f,.26f) : StudioLime);
    Dialog.Type(TEXT("Cancel"),626,524,24,StudioWhite,600,.5f);
    Dialog.Type(Action,937,524,24,StudioInk,600,.5f,301);
    if (Failed || (Playing && !Discard && !Replacing))
    {
        const bool LeaveHot=Over(497,555,607,44);
        Text(TEXT("Leave without another save..."),800,567,21,LeaveHot?White:MutedUI,.5f,true);
        if (Click && LeaveHot) { Ask(Quit ? EPrompt::DiscardExit : EPrompt::DiscardMenu); return; }
    }
    if (Click && CancelHot) Ask(EPrompt::None);
    else if ((Click && ConfirmHot) || (!Discard && Clock>=AllowClickAt && Pressed(EKeys::Enter)))
    {
        if (Replacing) StartSlot(true);
        else FinishSession(Quit);
    }
    return;
}
#include "FounderSetup.inl"
if (bTitle && !bSettings)
{
    using namespace Vectra;
    // Align to the physical left edge on wider displays. The apartment
    // remains fully live. All actions use the same logical hit region.
    const float Edge=-Left/Scale;
    FStudioUI Menu(Canvas,0,Top,Scale);
    const float Above=-Top/Scale, FullHeight=Canvas->SizeY/Scale;
    const auto Here=[&](float X,float Y,float W,float H){return Over(Edge+X,Y,W,H);};
    const auto Quiet=Swatch(0x99ABAC);
    const auto Track=Swatch(0x2B393B);
    Menu.Rect(0,Above,648,FullHeight,StudioInk.CopyWithNewOpacity(.95f));
    Menu.Rect(647,Above,1,FullHeight,StudioRule);
    Menu.Rect(646,Above,1,FullHeight,StudioWhite.CopyWithNewOpacity(.08f));
    {
        FCanvasFill RailFade(16);
        const float Y0=Top+Above*Scale, Y1=Y0+FullHeight*Scale;
        for(int32 S=0; S<4; ++S)
        {
            const float T0=S/4.f, T1=(S+1)/4.f;
            const float F0=1.f-T0, F1=1.f-T1;
            RailFade.HGradient((648.f+240.f*T0)*Scale,Y0,(648.f+240.f*T1)*Scale,Y1,
                StudioInk.CopyWithNewOpacity(.76f*F0*F0),
                StudioInk.CopyWithNewOpacity(.76f*F1*F1));
        }
        RailFade.Flush(Canvas);
    }
    const auto Cued=[&](bool Commit){
        if (!bMuted && !bAutomated) Vectra::PlayStudioCue(GetWorld(),Commit);
    };
    const auto Loadable=[&](int SlotIndex){
        return SlotStatus[SlotIndex]==ESaveStatus::Valid || SlotStatus[SlotIndex]==ESaveStatus::Recovered;
    };
    const bool Returning=Loadable(TitleLastSlot);
    const auto PickSlots=[&](bool Fresh){
        bTitleSlots=true;
        bTitleNew=Fresh;
        SelectedSlot=TitleLastSlot;
        if(Fresh) for(int Index=0;Index<3;++Index)
            if(SlotStatus[Index]==ESaveStatus::Empty) { SelectedSlot=Index; break; }
        TitleCursor=0;
        MenuNotice.Reset();
        AllowClickAt=Clock+.12;
        Cued(false);
    };
    const auto BackHome=[&](){
        SelectedSlot=TitleLastSlot;
        bTitleNew=bTitleSlots=false;
        TitleCursor=0;
        MenuNotice.Reset();
        AllowClickAt=Clock+.12;
        Cued(false);
    };
    const auto Activate=[&](bool Fresh){
        if (SlotStatus[SelectedSlot]==ESaveStatus::Newer)
        {
            MenuNotice=TEXT("Update the game to open this company.");
            return;
        }
        bool Setup=Fresh;
#if !UE_BUILD_SHIPPING
        if(bAutomated && FParse::Param(FCommandLine::Get(),TEXT("VectraRetailFixture"))) Setup=false;
#endif
        if(Setup)
        {
            bMakingFounder=true;
            FounderDraft={};
            FounderDraft.Keys=0;
            bGuided36=true;
            FounderName=UTF8_TO_TCHAR(FounderDraft.Name);
            const auto Initial=FCompanySimulation::NewCompany();
            FounderBusiness=UTF8_TO_TCHAR(Initial.Brand().Company);
            FounderFocus=INDEX_NONE;
            MenuNotice.Reset();
            AllowClickAt=Clock+.18;
            Cued(false);
            return;
        }
        StartSlot(Fresh);
        if(!bTitle) Cued(true);
    };
    if(Pressed(EKeys::G))
    {
        ToggleSettings(); bSettingsGraphics=true; Cued(false); return;
    }
    if(!bTitleSlots && (Pressed(EKeys::S) || Pressed(EKeys::N)))
    {
        PickSlots(Pressed(EKeys::N)); return;
    }
    const bool PrevKey=Pressed(EKeys::Up);
    const bool NextKey=Pressed(EKeys::Down) || Pressed(EKeys::Tab);
    const bool Submit=Pressed(EKeys::Enter) || Pressed(EKeys::SpaceBar);
    const bool BackKey=Pressed(EKeys::Escape) || Pressed(EKeys::BackSpace);
    const bool PointerMoved=Mouse && !TitlePointer.Equals(FVector2D(MX,MY),.5);
    const bool FirstPointer=TitlePointer.X==-1. && TitlePointer.Y==-1.;
    if(Mouse) TitlePointer=FVector2D(MX,MY);
    const auto Describe=[](const FCompanySave& Save)->FString
    {
        const auto& State=Save.State;
        const auto& Delivery=Save.Work.Delivery;
        const int Job40=State.Tier+(State.Campaign==2 ? Vectra::StarterCount : 0);
        const int Buyer40=State.Product.Cards[Job40].Buyer;
        const FString Customer40=Buyer40 ? FString(UTF8_TO_TCHAR(Vectra::FEdition::Contact(Buyer40))) :
            State.Campaign==1 ? (State.Tier==0 ? TEXT("Eli") : TEXT("Nora")) : TEXT("Northline");
        if (Delivery.Held) return TEXT("Place the boxed equipment");
        if (Delivery.Ready(State.History.Elapsed)) return TEXT("Equipment at the door");
        if(Save.Work.Landing) return TEXT("Unlock apartment 3B");
        if (Delivery.Mask) return TEXT("Equipment in transit");
        if (State.Campaign==1 && State.Tier==0 && !State.Equipment.Mask && !(Save.ReadMail&1) &&
            Save.Work.MoveInBits!=0x7F) return TEXT("3B   /   Check PC Mail");
        if (!State.Equipment.BuildReady())
            return (Save.ReadMail&1) ? TEXT("Set up in Workshop") : TEXT("Open Mail on the home PC");
        if (State.Pairs.Active>=0) return State.Pairs.Ready(State.History.Elapsed) ? TEXT("Pair ready for pickup") : TEXT("In production");
        if (State.Pairs.Completed()>=State.Pairs.MaxOrders) return TEXT("All pairs shipped");
        if (State.Pairs.Completed()) return TEXT("Review buyer offers");
        if (State.Dispatch==EDispatch::Collected)
            return Customer40+TEXT(" paid");
        if (State.Dispatch==EDispatch::Scheduled) return TEXT("Pickup scheduled");
        if (State.Dispatch==EDispatch::Staged) return TEXT("Book a courier");
        if (State.Dispatch==EDispatch::Labelled) return TEXT("Parcel in hand");
        if (State.Dispatch==EDispatch::LabelInHand) return TEXT("Label in hand");
        if (State.Dispatch==EDispatch::Sealed) return TEXT("Sealed on desk");
        if (State.Dispatch==EDispatch::Printed) return TEXT("Label printed");
        if (State.Dispatch==EDispatch::Packed) return TEXT("Card packed");
        if (State.Dispatch==EDispatch::Carrying) return TEXT("Card in hand");
        if (State.BenchmarkRemaining>0.) return TEXT("Test in progress");
        if (State.Kit==EKit::AtBench) return State.Scores[State.Selection] ? TEXT("Test log ready") : TEXT("Assembly bench");
        if (State.Kit==EKit::Ordered) return TEXT("Parts in transit");
        if (State.Kit==EKit::Delivered) return TEXT("Parts delivered");
        if (State.Kit==EKit::Stored || State.Kit==EKit::Carried) return TEXT("Ready to build");
        for(int N : State.Cart) if (N) return TEXT("Shopping for parts");
        if (State.Campaign==1 || Buyer40) return Customer40+TEXT("   /   Draft");
        return TEXT("Apartment");
    };

    if (bTitleSlots)
    {
        Menu.Logo(59,65,398);
        Menu.Type(bTitleNew ? TEXT("NEW GAME") : TEXT("SAVED GAMES"),66,227,38,StudioWhite,700);
        Menu.Type(TEXT("03 SLOTS"),580,227,19,StudioMuted,600,1);
        Menu.Rect(66,269,514,1,StudioRule);
        if(PrevKey || NextKey) { SelectedSlot=(SelectedSlot+(PrevKey?2:1))%3; MenuNotice.Reset(); }
        for(int Index=0;Index<3;++Index)
        {
            const float Y=302+Index*103;
            const bool Hot=Here(66,Y,514,92);
            if(Hot && Click) { SelectedSlot=Index; MenuNotice.Reset(); }
            const bool Pick=Index==SelectedSlot;
            const auto& Slot=Slots[Index];
            if(Pick || Hot) Menu.Chip(66,Y,514,92,Pick?Swatch(0x203025):StudioPanel,8);
            else Menu.Chip(66,Y,514,92,StudioPanel.CopyWithNewOpacity(.52f),8);
            if(Pick) Menu.Rect(66,Y+10,4,70,StudioLime);
            Menu.Type(FString::Printf(TEXT("%02d"),Index+1),88,Y+46,22,Pick?StudioLime:Quiet);
            if(Loadable(Index))
            {
                const int64 Minutes=FMath::Max<int64>(0,(FDateTime::UtcNow().ToUnixTimestamp()-Slot.SavedUtc)/60);
                const FString Age=Minutes==0 ? TEXT("Just now") :
                    Minutes<60 ? FString::Printf(TEXT("%d min ago"),int(Minutes)) :
                    Minutes<1440 ? FString::Printf(TEXT("%d h ago"),int(Minutes/60)) :
                    FDateTime::FromUnixTimestamp(Slot.SavedUtc).ToString(TEXT("%Y-%m-%d"));
                Menu.Type(FString(UTF8_TO_TCHAR(Slot.State.Brand.Company)),146,Y+29,24,StudioWhite,600,0,270);
                Menu.Type(Money(Slot.State.Cash),560,Y+29,24,Pick?StudioLime:StudioBody,500,1,138);
                const bool Recovery=SlotStatus[Index]==ESaveStatus::Recovered;
                Menu.Body(Recovery?FString(TEXT("Backup available")):Describe(Slot)+TEXT("    /    ")+Age,
                    146,Y+63,21,Recovery?WarnAmber:StudioMuted,0,410);
            }
            else if (SlotStatus[Index]==ESaveStatus::Newer)
                Menu.Type(TEXT("Newer save protected"),146,Y+46,23,WarnAmber);
            else if (SlotStatus[Index]==ESaveStatus::Invalid)
                Menu.Type(TEXT("Unreadable save"),146,Y+46,23,WarnAmber);
            else if (Pick)
            {
                Menu.Type(TEXT("Empty slot"),146,Y+29,23,StudioBody);
                Menu.Body(TEXT("Cherry Hill Flats   /   Apartment 3B"),146,Y+63,21,StudioMuted,0,410);
            }
            else Menu.Type(TEXT("Empty slot"),146,Y+46,23,StudioBody);
        }
        const bool Fresh=bTitleNew || !Loadable(SelectedSlot);
        const bool Protected54=SlotStatus[SelectedSlot]==ESaveStatus::Newer;
        const bool Replacement=Fresh && SlotStatus[SelectedSlot]!=ESaveStatus::Empty;
        const bool Hot=Here(66,638,514,73);
        Menu.Chip(66,638,514,73,Hot?StudioWhite:StudioLime,10);
        Menu.Type(Protected54 ? TEXT("UPDATE REQUIRED") : Replacement ? TEXT("REPLACE SAVE...") : Fresh ? TEXT("NEW GAME") :
              SlotStatus[SelectedSlot]==ESaveStatus::Recovered ? TEXT("LOAD BACKUP") : TEXT("CONTINUE"),93,675,27,StudioInk,700);
        Menu.Arrow(540,675,StudioInk,12);
        if(Protected54) Menu.Body(TEXT("Update the game to open this company."),66,752,22,WarnAmber,0,514);
        else if(Replacement || !MenuNotice.IsEmpty()) Menu.Body(MenuNotice.IsEmpty()?FString(TEXT("Confirm before replacing this company.")):MenuNotice,66,752,22,WarnAmber,0,514);
        else if(Fresh) Menu.Body(TEXT("Choose a perk and how to furnish 3B."),66,752,22,StudioMuted,0,514);
        Menu.Rect(66,795,514,1,StudioRule);
        const bool BackHot=Here(66,800,190,68);
        Menu.Type(TEXT("ESC   BACK"),66,835,20,BackHot?StudioLime:StudioBody);
        if (BackKey || (Click && BackHot)) BackHome();
        else if (Submit || (Click && Hot)) Activate(Fresh);
        return;
    }

    // Six etched leads echo the processor contacts. Leave a clear field
    // around the supplied wordmark, including its outlined subtitle.
    for(int Pin=0;Pin<6;++Pin)
    {
        const float X=454+22*Pin;
        const float J=16+9*Pin;
        const float Tail=J+63;
        Menu.Rect(X,Above,1,J-Above,Track);
        Menu.Line(X,J,X+33,J+33,Track,1);
        Menu.Rect(X+33,J+33,1,Tail-J-33,Track);
        Menu.Rect(X+30,Tail,7,7,Pin==3?Swatch(0x8AAA53):StudioRule);
        Menu.Rect(X+32,Tail+2,3,3,StudioInk);
    }
    Menu.Logo(54,163,538);
    Menu.Line(67,338,235,338,StudioRule);
    Menu.Line(235,338,253,356,StudioRule);
    Menu.Line(253,356,579,356,StudioRule);
    Menu.Rect(65,335,7,7,StudioLime);
    Menu.Rect(575,353,7,7,StudioRule);
    const auto& Recent=Slots[TitleLastSlot];
    if(Returning)
    {
        const bool Recovered=SlotStatus[TitleLastSlot]==ESaveStatus::Recovered;
        Menu.Chip(66,372,62,62,Swatch(0xA2C3B9),3);
        DrawFounderPortrait(Canvas,66*Scale,Top+372*Scale,62*Scale,Recent.Work.Founder);
        Menu.Type(FString(TEXT("FOUNDER  /  "))+UTF8_TO_TCHAR(Recent.Work.Founder.Name),143,382,16,StudioMuted,600,0,318);
        Menu.Type(FString(UTF8_TO_TCHAR(Recent.State.Brand.Company)).ToUpper(),143,416,24,StudioWhite,600,0,316);
        Menu.Type(FString::Printf(TEXT("SAVE %02d"),TitleLastSlot+1),580,416,20,Quiet,600,1);
        Menu.Body(Recovered?FString(TEXT("Backup available")):Describe(Recent),66,461,25,Recovered?WarnAmber:StudioMuted,0,340);
        Menu.Type(Money(Recent.State.Cash),580,461,26,StudioBody,500,1,164);
    }
    else
    {
        Menu.Type(TEXT("YOUR APARTMENT"),66,382,16,StudioMuted,600);
        Menu.Type(TEXT("YOUR COMPANY"),335,382,16,StudioMuted,600);
        Menu.Type(TEXT("CHERRY HILL  /  3B"),66,416,20,StudioWhite,600,0,250);
        Menu.Type(TEXT("YOU NAME IT"),335,416,20,StudioWhite,600,0,245);
        Menu.Body(TEXT("Unpack at your own pace. Your PC is ready."),66,456,21,StudioBody,0,513);
        Menu.Body(TEXT("Open Mail on the PC for Eli's first order."),66,483,21,StudioMuted,0,513);
    }
    // Order, positions and focus are shared for mouse and keyboard.
    enum class EMenuAction : uint8 { Resume, New, Saves, Options, Exit };
    struct FMenuEntry { EMenuAction Action; const TCHAR* Caption; float Y; };
    const FMenuEntry Choices[]={
        {EMenuAction::Resume,SlotStatus[TitleLastSlot]==ESaveStatus::Recovered?TEXT("LOAD BACKUP"):TEXT("CONTINUE"),548},
        {EMenuAction::New,TEXT("NEW GAME"),Returning?635.f:548.f},
        {EMenuAction::Saves,TEXT("SAVED GAMES"),692.f},
        {EMenuAction::Options,TEXT("SETTINGS"),Returning?749.f:635.f},
        {EMenuAction::Exit,TEXT("EXIT GAME"),839}
    };
    const int Indices[]={Returning?0:1,Returning?1:3,2,Returning?3:4,4};
    const int Length=Returning?5:4;
    const int Previous=TitleCursor;
    if(NextKey || PrevKey) TitleCursor=(TitleCursor+(PrevKey?Length-1:1))%Length;
    bool ActionClick=false;
    for(int Index=0;Index<Length;++Index)
    {
        const float Height=Index==0?76:54;
        if(Here(66,Choices[Indices[Index]].Y-Height*.5f,Choices[Indices[Index]].Action==EMenuAction::Exit ? 190.f : 514.f,Height) &&
           (Click || (PointerMoved && !FirstPointer && !NextKey && !PrevKey)))
        {
            TitleCursor=Index;
            ActionClick=Click;
        }
    }
    if(Previous!=TitleCursor) TitleFocusAt=Clock;
    const float Ease=bReducedMotion ? 1.f : FMath::SmoothStep(0.f,.13f,float(Clock-TitleFocusAt));
    Menu.Rect(66,799,514,1,StudioRule);
    for(int Index=0;Index<Length;++Index)
    {
        const auto& Row=Choices[Indices[Index]];
        const bool Focused=Index==TitleCursor;
        const float Mid=Row.Y;
        const bool Exit=Row.Action==EMenuAction::Exit;
        const auto FG=Focused?StudioInk:(Index==0?StudioLime:StudioBody);
        if(Focused)
        {
            const float H=Index==0?76:52;
            {
                FCanvasFill FocusShadow(160);
                FocusShadow.SoftRect(66.f*Scale,Top+(Mid-H*.5f+2.f)*Scale,(Exit?190.f:514.f)*Scale,H*Scale,(Index==0?12.f:8.f)*Scale,
                    StudioLime.CopyWithNewOpacity(.22f),6.f*Scale,8.f*Scale);
                FocusShadow.Flush(Canvas);
            }
            Menu.Chip(66,Mid-H*.5f,Exit?190:514,H,StudioLime,Index==0?12:8);
            if(!Exit) Menu.Arrow(533+7*Ease,Mid,StudioInk,Index==0?12:10);
        }
        if(Row.Action==EMenuAction::Options && !Focused)
        {
            for(int I=0;I<3;++I)
            {
                const float PosY=Mid-11+I*11;
                Menu.Rect(541,PosY,30,2,StudioMuted);
                Menu.Rect(546+(I%2)*13,PosY-3,7,8,StudioMuted);
            }
        }
        Menu.Type(Row.Caption,Focused?85+7*Ease:69,Mid,Exit?20:Index==0?29:25,FG,Focused?700:600);
    }
    // The menu follows the project version shipped with this build.
    static const FString MenuVersion=[](){
        FString Value;
        if (GConfig) GConfig->GetString(TEXT("/Script/EngineSettings.GeneralProjectSettings"),
            TEXT("ProjectVersion"),Value,GGameIni);
        FString Revision;
        if (GConfig && GConfig->GetString(TEXT("SiliconEnvy.Build"),TEXT("Revision"),Revision,GGameIni) && !Revision.IsEmpty())
            Value+=TEXT(" ")+Revision;
        return Value;
    }();
    if (Returning) Menu.Body(TEXT("Cherry Hill, Maryland"),267,839,19,Quiet,0,190);
    if (!MenuVersion.IsEmpty()) Menu.Type(MenuVersion,580,839,19,Quiet,500,1.f,118);
    if (!MenuNotice.IsEmpty()) Menu.Body(MenuNotice,66,311,21,WarnAmber,0,514);
    if(BackKey) { Ask(EPrompt::Exit); return; }
    if(Submit || ActionClick)
    {
        switch(Choices[Indices[TitleCursor]].Action)
        {
        case EMenuAction::Resume: Activate(false); break;
        case EMenuAction::New:
            if(!Returning && SlotStatus[0]==ESaveStatus::Empty) Activate(true);
            else PickSlots(true);
            break;
        case EMenuAction::Saves: PickSlots(false); break;
        case EMenuAction::Options: ToggleSettings(); Cued(false); break;
        case EMenuAction::Exit: Ask(EPrompt::Exit); break;
        }
    }
    return;
}
