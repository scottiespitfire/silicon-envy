// Included at the end of DrawStudioWalk in StudioWalk.inl.
// App-based 3D smartphone held in a sculpted right hand (Q toggle).
// Existing keys 1..6 are stable. 7 Calendar, 8 Wallet, 9 Apartment.
{
    const double WorldNow=GetWorld()->GetTimeSeconds();
    const bool CoOpGuest = IsCoopGuest();
    const bool PhoneAllowed=!bEntry36 && !bTitle && !bSettings && !Home.Decorating() && !SlidingRail &&
        !bInspectWeather && !Entertainment.CameraActive && !Entertainment.Console.IsOpen() &&
        !bSaveFailed && !CoOpGuest && PizzaState!=3;
    int32 UnpackedCount=0;
    for (int32 I=0; I<7; ++I) if (MoveInBits & (1u<<I)) ++UnpackedCount;
    const bool LampAtDoor=Sim.SecondSpinSpent() && !SpinPlace && Sim.ElapsedSeconds()>=SpinDue;
    const int32 Arrivals=(WaitingEquipment.Ready(Sim.ElapsedSeconds()) & ~int32(WaitingEquipment.Held)) |
        (int32(Sim.Kit()==Vectra::EKit::Delivered)<<8) | (int32(Sim.GroceriesAtDoor())<<9) |
        (int32(PizzaState==2)<<10) | (int32(LampAtDoor)<<11);
    const bool HasDelivery=Arrivals!=0;
    const bool MailWaiting=(ReadMail & (Sim.AtDestination() ? 8 : 1))==0;
    const auto Inbox47=Vectra::LateShift47::Inbox(Sim,FirstAir47);
    // Announce only new information. The first projection after loading a
    // company silently restores the archive, including any missed broadcast.
    const unsigned NewCalls47=Inbox47.Mask & ~Phone3D.HeardOffers;
    // Defer the next alert while a reply is being read. Never replace it
    // mid-sentence with the radio recap or a listener lead.
    if(PhoneAllowed && !HomeArrival && !Phone3D.CallPlaying && Phone3D.JulesAnswer<0)
    {
        if(Phone3D.InboxReady && NewCalls47)
        {
            for(int32 I=0;I<Inbox47.Count;++I)
            {
                const int32 Clip=Inbox47.Items[I];
                if(!(NewCalls47&(1u<<(Clip-91)))) continue;
                Phone3D.Incoming=Clip;
                Phone3D.SelectedCall=0;
                if(!bMuted && !HasDelivery && AirAge47<0.)
                    Fixture(TEXT("RingCall"),Local,.32f*Vectra::NoticeGain(GetWorld()));
                if(!bPhoneOpen && WorldNow>=ToastUntil && AirAge47<0.)
                    ShowToast(FString::Printf(TEXT("%s   /   Q  1  C"),
                        UTF8_TO_TCHAR(Vectra::LateShift47::Message(Clip).Name)),4.5f);
                break;
            }
        }
        Phone3D.InboxReady=true;
        Phone3D.HeardOffers|=Inbox47.Mask;
    }
    if(Phone3D.Incoming && !(Inbox47.Mask&(1u<<(Phone3D.Incoming-91)))) Phone3D.Incoming=0;
    if(!bPhoneOpen || PhoneTab!=1 || !Inbox47.Count) Phone3D.Calls=false;
    if(!Phone3D.Calls) Phone3D.CallPlaying=0;
    if(!Phone3D.CallPlaying)
    {
        int32 Chosen=0;
        const int32 Wanted=Phone3D.SelectedCall ? Phone3D.SelectedCall : Phone3D.Incoming;
        for(int32 I=0;I<Inbox47.Count;++I) if(Inbox47.Items[I]==Wanted) Chosen=I;
        Phone3D.SelectedCall=Inbox47.Items[Chosen];
    }
    const bool HasAlert=MailWaiting || HasDelivery;
    const bool EliActive=Sim.Starter() && Sim.JobIndex()==0 && !Sim.BuildSpec().Buyer && !Sim.AtDestination();
    const int32 NoticeApp=HasDelivery ? 2 : Phone3D.Incoming || MailWaiting || (EliActive && !EliReply36) ? 1 :
        Ledger36.Rent(WalkTime.Day)+Ledger36.Utilities(WalkTime.Day)>0 ? 9 : 7;
    const bool StarterDone=Sim.JobIndex()>0 || Sim.AtDestination();
    const bool Equipped50=Sim.Equipment().Mask!=0;
    const bool Parts50=Sim.Kit()!=Vectra::EKit::Empty || StarterDone;
    const bool Leased50=Sim.Team44().Leased!=0;
    const int32 GoalsDone=int32(Equipped50)+int32(Parts50)+int32(Sim.ApprovedCount()>0)
        +int32(Sim.ApprovedCount()>=5)+int32(Leased50)+int32(UnpackedCount>=7);

    static int32 BuzzFlip=0;
    const bool NewDrop=(Arrivals & ~Phone3D.LastArrivals)!=0;
    Phone3D.LastArrivals=Arrivals;
    if (NewDrop && bPhoneOpen && PhoneAllowed && PhoneTab!=0 && PhoneTab!=2)
    {
        PhoneFeedbackText=TEXT("2   Delivery at the front door");
        PhoneFeedbackUntil=WorldNow+2.2;
    }
    // Deliveries already ring the physical bell at 3B. Keep the phone badge
    // and on-screen delivery update without playing a buzz over the chime.
    if(!HomeArrival && MailWaiting && !HasDelivery && !Phone3D.Incoming && !bArrivalAlert &&
       !bPhoneOpen && !bMuted && PhoneAllowed && Vectra::NoticeGain(GetWorld())>0.f)
    {
        Fixture((BuzzFlip++ & 1) ? TEXT("PhoneBuzz1") : TEXT("PhoneBuzz0"),Local,.19f*Vectra::NoticeGain(GetWorld()));
        Vectra::PlayStudioCue(GetWorld(),Vectra::UiPhoneNotify);
    }
    bArrivalAlert=HasAlert && !HomeArrival;


    const bool WasPhoneOpen=bPhoneOpen;
    if (!PhoneAllowed) bPhoneOpen=false;
    else if (!bEntry36 && (QuickAction49==EQuick49::Phone || (Walker->Bindings.Key(EKeys::Q)==EKeys::Q && PlayerOwner->WasInputKeyJustPressed(EKeys::Q))))
    {
        bPhoneOpen=!bPhoneOpen;
        if (bPhoneOpen)
        {
            PhoneTab=0;
            Phone3D.BillPick=-1;
            Phone3D.ReplyPick=Phone3D.CalendarOffset=Phone3D.LedgerOffset=0;
            PhoneFeedbackUntil=-1.;
            if(MoveInBits!=0x7F)
                for(int I=0;I<7;++I) if(!(MoveInBits&(1u<<I))) {PhoneGearRow=I;break;}
        }
        if (!bMuted) Vectra::PlayStudioCue(GetWorld(),bPhoneOpen ? Vectra::UiPhoneOpen : Vectra::UiPhoneClose);
    }
    else if (bPhoneOpen && PlayerOwner->WasInputKeyJustPressed(EKeys::Escape))
    {
        bPhoneOpen=false;
        if (!bMuted) Vectra::PlayStudioCue(GetWorld(),Vectra::UiPhoneClose);
    }
    // Unlock cursor & pause walking while phone is raised so direct app clicks work cleanly.
    if (bPhoneOpen && PhoneAllowed && !bPhoneCursor)
    {
        bPhoneCursor=true;
        if (Walker) Walker->SetWalking(false);
        PlayerOwner->bShowMouseCursor=true;
        FInputModeGameAndUI PhoneInput;
        PhoneInput.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        PhoneInput.SetHideCursorDuringCapture(false);
        PlayerOwner->SetInputMode(PhoneInput);
    }
    else if (!bPhoneOpen && bPhoneCursor)
    {
        bPhoneCursor=false;
        if (PhoneAllowed && View==EView::Walk && !bOnSofa && WasPhoneOpen)
        {
            if (Walker) Walker->SetWalking(true);
            PlayerOwner->bShowMouseCursor=false;
            PlayerOwner->SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
        }
    }

    // Input handling while the 3D smartphone is raised.
    if (bPhoneOpen && PhoneAllowed)
    {
        const auto Feedback=[&](const FString& Msg)
        {
            PhoneFeedbackText=Msg;
            PhoneFeedbackUntil=WorldNow+2.2;
        };

        const int32 StartTab=PhoneTab;
        const auto HitPhoneKey=[&](const FKey& Key){ return PlayerOwner->WasInputKeyJustPressed(Key); };
        for (int32 K=0; K<Vectra::PhoneLayout::AppCount; ++K)
        {
            static const FKey NumKeys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
            static const FKey PadKeys[]={EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree,EKeys::NumPadFour,EKeys::NumPadFive,EKeys::NumPadSix,EKeys::NumPadSeven,EKeys::NumPadEight,EKeys::NumPadNine};
            if (HitPhoneKey(NumKeys[K]) || HitPhoneKey(PadKeys[K]))
            {
                PhoneTab=K+1;
                PhoneHomeCursor=K;
                if (!bMuted) Vectra::PlayStudioCue(GetWorld(),Vectra::UiPhoneTab);
                break;
            }
        }
        if (PhoneTab!=0 && (HitPhoneKey(EKeys::BackSpace) || HitPhoneKey(EKeys::Zero) || HitPhoneKey(EKeys::NumPadZero)))
        {
            PhoneTab=0;
            if (!bMuted) Vectra::PlayStudioCue(GetWorld(),Vectra::UiPhoneTab);
        }

        bool ArrangeAll=false;
        bool Trigger=HitPhoneKey(EKeys::Enter) && StartTab==PhoneTab;
        int32 PhoneStep=0;
        bool ToggleGuidance=false;
        bool SwitchCalls47=HitPhoneKey(EKeys::C);
        int32 AskJules=INDEX_NONE;
        bool Follow54=false;
        bool NoticeCalls47=false;

        // Direct mouse-click hit-testing onto the live 3D phone screen (full keyboard parity kept!).
        if (PhoneTab==StartTab && HitPhoneKey(EKeys::LeftMouseButton))
        {
            FVector RayO, RayD;
            FVector2D Px;
            if (PlayerOwner->DeprojectMousePositionToWorld(RayO,RayD) && Phone3D.HitScreen(RayO,RayD,Px))
            {
                if (PhoneTab==0)
                {
                    for (int32 I=0; I<Vectra::PhoneLayout::AppCount; ++I)
                    {
                        const float AX=Vectra::PhoneLayout::Left(I), AY=Vectra::PhoneLayout::Top(I);
                        if (Px.X>=AX && Px.X<=AX+84.f && Px.Y>=AY && Px.Y<=AY+114.f)
                        {
                            PhoneHomeCursor=I;
                            PhoneTab=I+1;
                            if (!bMuted) Vectra::PlayStudioCue(GetWorld(),Vectra::UiPhoneOpen);
                            break;
                        }
                    }
                    if (PhoneTab==0 && Px.X>=22.f && Px.X<=338.f && Px.Y>=550.f && Px.Y<=620.f)
                    {
                        PhoneHomeCursor=NoticeApp-1;
                        NoticeCalls47=NoticeApp==1 && Phone3D.Incoming;
                        Trigger=true;
                    }
                }
                else
                {
                    if (Px.X<=92.f && Px.Y>=52.f && Px.Y<=108.f)
                    {
                        PhoneTab=0;
                        if (!bMuted) Vectra::PlayStudioCue(GetWorld(),Vectra::UiPhoneTab);
                    }
                    else if (PhoneTab==1 && Px.X>=18 && Px.X<=342 && Px.Y>=602 && Px.Y<=648 && Inbox47.Count)
                        SwitchCalls47=true;
                    else if (PhoneTab==1 && Phone3D.Calls)
                    {
                        if(Phone3D.JulesPage)
                        {
                            if(Px.X>=18 && Px.X<=342)
                            {
                                if(Px.Y>=410 && Px.Y<451) AskJules=0;
                                else if(Px.Y>=455 && Px.Y<496) AskJules=1;
                                else if(Px.Y>=501 && Px.Y<545) Trigger=true;
                            }
                        }
                        else if(Px.X>=18 && Px.X<=342 && Px.Y>=475 && Px.Y<=537) Trigger=true;
                        else if(Px.X>=18 && Px.X<=342 && Px.Y>=387 && Px.Y<=460) Follow54=true;
                        if(Px.X>=18 && Px.X<=342 && Px.Y>=550 && Px.Y<=598) PhoneStep=Px.X<180 ? -1 : 1;
                    }
                    else if (PhoneTab==1 && EliActive && !EliReply36 && Px.X>=18 && Px.X<=342 && Px.Y>=382 && Px.Y<=489)
                    {
                        Phone3D.ReplyPick=Px.Y<436 ? 0 : 1;
                        Trigger=true;
                    }
                    else if (PhoneTab==1 && bGuided36 && Px.X>=18 && Px.X<=342 && Px.Y>=600 && Px.Y<=648)
                    {
                        PhoneTab=9;
                        PhoneHomeCursor=8;
                        if(!bMuted) Vectra::PlayStudioCue(GetWorld(),Vectra::UiPhoneTab);
                    }
                    else if (PhoneTab==3)
                    {
                        for (int32 I=0; I<3; ++I)
                            if (Px.Y>=128.f+I*98.f && Px.Y<=212.f+I*98.f) PhonePizzaRow=I;
                        if (Px.Y>=444.f && Px.Y<=508.f) Trigger=true;
                    }
                    else if (PhoneTab==4)
                    {
                        if(Px.X>=18.f && Px.X<=342.f && Px.Y>=536.f && Px.Y<=582.f && MoveInBits!=0x7F)
                            ArrangeAll=true;
                        for (int32 I=0; I<7; ++I)
                            if (Px.Y>=144.f+I*54.f && Px.Y<=190.f+I*54.f) { PhoneGearRow=I; Trigger=true; }
                    }
                    else if (PhoneTab==5)
                    {
                        for (int32 I=0; I<2; ++I)
                            if (Px.Y>=154.f+I*166.f && Px.Y<=300.f+I*166.f) { PhoneShopRow=I; Trigger=true; }
                    }
                    else if (PhoneTab==6 && Px.Y>=116.f && Px.Y<=154.f)
                    {
                        PhoneGoalsPage=Px.X<180.f ? 0 : 1;
                        if (!bMuted) Vectra::PlayStudioCue(GetWorld(),Vectra::UiPhoneTab);
                    }
                    else if(PhoneTab==6 && Px.X>=18 && Px.X<=342 && Px.Y>=548 && Px.Y<=599)
                        ToggleGuidance=true;
                    else if(PhoneTab==7 && Px.X>=19 && Px.X<341 && Px.Y>=233 && Px.Y<=276)
                        Phone3D.CalendarOffset=FMath::Clamp(int32((Px.X-19)/46),0,6);
                    else if((PhoneTab==7 || PhoneTab==8) && Px.X>=18 && Px.X<=342 && Px.Y>=550 && Px.Y<=598)
                        PhoneStep=Px.X<180 ? -1 : 1;
                    else if(PhoneTab==9 && Px.X>=18 && Px.X<=342)
                    {
                        if(Px.Y>=334 && Px.Y<458) { Phone3D.BillPick=Px.Y<396 ? 0 : 1; Trigger=false; }
                        else if(Px.Y>=528 && Px.Y<=590 && Phone3D.BillPick>=0) Trigger=true;
                    }
                }
            }
        }

        if (PhoneTab==0)
        {
            // Home screen wraps in both directions.
            const int32 DX=int32(PlayerOwner->WasInputKeyJustPressed(EKeys::Right) || PlayerOwner->WasInputKeyJustPressed(EKeys::D))-
                           int32(PlayerOwner->WasInputKeyJustPressed(EKeys::Left) || PlayerOwner->WasInputKeyJustPressed(EKeys::A));
            const int32 DY=int32(PlayerOwner->WasInputKeyJustPressed(EKeys::Down) || PlayerOwner->WasInputKeyJustPressed(EKeys::S))-
                           int32(PlayerOwner->WasInputKeyJustPressed(EKeys::Up) || PlayerOwner->WasInputKeyJustPressed(EKeys::W));
            if (DX!=0 || DY!=0)
            {
                int32 Col=PhoneHomeCursor%3, Row=PhoneHomeCursor/3;
                Col=(Col+DX+3)%3;
                Row=(Row+DY+3)%3;
                PhoneHomeCursor=Row*3+Col;
                if (!bMuted) Vectra::PlayStudioCue(GetWorld(),Vectra::UiPhoneTab);
            }
            if (Trigger)
            {
                PhoneTab=PhoneHomeCursor+1;
                if(NoticeCalls47) { Phone3D.Calls=true; Phone3D.SelectedCall=Phone3D.Incoming; }
                if (!bMuted) Vectra::PlayStudioCue(GetWorld(),Vectra::UiPhoneOpen);
            }
        }
        else
        {
            const int32 Step=
                int32(PlayerOwner->WasInputKeyJustPressed(EKeys::Down) || PlayerOwner->WasInputKeyJustPressed(EKeys::S) || PlayerOwner->WasInputKeyJustPressed(EKeys::MouseScrollDown))-
                int32(PlayerOwner->WasInputKeyJustPressed(EKeys::Up) || PlayerOwner->WasInputKeyJustPressed(EKeys::W) || PlayerOwner->WasInputKeyJustPressed(EKeys::MouseScrollUp));
            if (Step!=0 && StartTab==PhoneTab)
            {
                if (PhoneTab==3) { PhonePizzaRow=(PhonePizzaRow+Step+3)%3; if (!bMuted) Vectra::PlayStudioCue(GetWorld(),Vectra::UiPhoneTab); }
                else if (PhoneTab==4) { PhoneGearRow=(PhoneGearRow+Step+7)%7; if (!bMuted) Vectra::PlayStudioCue(GetWorld(),Vectra::UiPhoneTab); }
                else if (PhoneTab==5) { PhoneShopRow=(PhoneShopRow+Step+2)%2; if (!bMuted) Vectra::PlayStudioCue(GetWorld(),Vectra::UiPhoneTab); }
            }
            if (PhoneTab==6 && (PlayerOwner->WasInputKeyJustPressed(EKeys::Left) || PlayerOwner->WasInputKeyJustPressed(EKeys::Right) || PlayerOwner->WasInputKeyJustPressed(EKeys::Tab)))
            {
                PhoneGoalsPage=1-PhoneGoalsPage;
                if (!bMuted) Vectra::PlayStudioCue(GetWorld(),Vectra::UiPhoneTab);
            }
#include "PhoneAction.inl"

            // App 3: Cherry Hill Slice (Pizza)
            if (PhoneTab==3 && Trigger)
            {
                if (PizzaState==0 || PizzaState==5)
                {
                    PizzaKind=uint8(FMath::Clamp(PhonePizzaRow,0,2));
                    PizzaSlices=6;
                    PizzaDue=Sim.ElapsedSeconds()+15.;
                    PizzaState=1;
                    bPizzaEverOrdered=true;
                    if (SaveProgress(true))
                    {
                        if (!bMuted) Vectra::PlayStudioCue(GetWorld(),Vectra::UiConfirm);
                        Feedback(TEXT("Pizza ordered — 15s!"));
                        ShowToast(TEXT("Pizza ordered — arrives at front door in 15s!"),3.0f);
                    }
                }
                else { Feedback(TEXT("Finish current pizza first!")); if (!bMuted) Vectra::PlayStudioCue(GetWorld(),Vectra::UiMiss); }
            }
            // Leave the player's own positions intact when arranging the rest.
            else if (PhoneTab==4)
            {
                const bool ShiftHeld=PlayerOwner->IsInputKeyDown(EKeys::LeftShift) || PlayerOwner->IsInputKeyDown(EKeys::RightShift);
                ArrangeAll|=ShiftHeld && PlayerOwner->WasInputKeyJustPressed(EKeys::U) && MoveInBits!=0x7F;
                if((ArrangeAll || Trigger) && !CanUnpack) Feedback(TEXT("Put down what you're holding first."));
                else if(ArrangeAll)
                {
                    if(SettleCartons(0x7F)) Feedback(TEXT("The apartment is ready."));
                    else Feedback(TEXT("Step clear and try again."));
                }
                else if(Trigger)
                {
                    if((MoveInBits&(1u<<PhoneGearRow)) && (PhoneGearRow==4 || PhoneGearRow==5))
                        Feedback(TEXT("Already unpacked."));
                    else UnpackAndPlace(PhoneGearRow);
                }
            }
            // App 5: Balcony Shop (PAID real cash deduction!)
            else if (PhoneTab==5 && Trigger)
            {
                const int32 Bit=(PhoneShopRow==0) ? 1 : 2;
                const int32 Price=(Bit==1) ? Vectra::FCompanySimulation::ScopePrice : Vectra::FCompanySimulation::StationPrice;
                const TCHAR* Name=(Bit==1) ? TEXT("Balcony Telescope") : TEXT("Weather Station");
                if (InstrumentSetup.Owned & Bit) { Feedback(TEXT("Already owned!")); if (!bMuted) Vectra::PlayStudioCue(GetWorld(),Vectra::UiMiss); }
                else if (Sim.GroceryBudget()<Price) { Feedback(FString::Printf(TEXT("Need $%d more!"),Price-Sim.GroceryBudget())); if (!bMuted) Vectra::PlayStudioCue(GetWorld(),Vectra::UiMiss); }
                else if (Sim.BuyRailGear(Bit,Sim.Revision()))
                {
                    InstrumentSetup.Owned|=uint8(Bit);
                    if (SaveProgress(true))
                    {
                        UpdateInstruments();
                        if (!bMuted) Vectra::PlayStudioCue(GetWorld(),Vectra::UiPaid);
                        Feedback(FString::Printf(TEXT("Purchased for $%d!"),Price));
                        ShowToast(FString::Printf(TEXT("Purchased & mounted %s ($%d)!"),Name,Price),3.4f);
                    }
                }
                else Feedback(TEXT("Purchase declined."));
            }
        }
        if (StartTab!=PhoneTab)
        {
            Phone3D.BillPick=-1;
            PhoneFeedbackUntil=-1.;
        }
    }

    bool JulesOpen=bPhoneOpen && PhoneAllowed && PhoneTab==1 && Phone3D.Calls &&
        Vectra::Jules::IsRecording(Phone3D.SelectedCall);
#if !UE_BUILD_SHIPPING
    if(bAutomated && FParse::Param(FCommandLine::Get(),TEXT("JulesVoiceOnly52"))) JulesOpen=false;
#endif
    if(!JulesOpen && Phone3D.JulesPage) Phone3D.ResetJules();
    if(JulesOpen && Phone3D.JulesPage!=Phone3D.SelectedCall)
    {
        Phone3D.ResetJules();
        Phone3D.JulesPage=Phone3D.SelectedCall;
        Phone3D.JulesOpened=WorldNow;
    }
    if(bDialogue54 && LineKey54.StartsWith(TEXT("J")) && !LineKey54.StartsWith(TEXT("June")) && (!JulesOpen || Phone3D.JulesAnswer<0)) Hush54();
    JulesBehavior.Update(*this,JulesOpen,Phone3D.CallPlaying!=0 || (JulesOpen && bDialogue54),WorldNow);
    // Push live state onto the 3D smartphone held in the player's right hand.
    if (Walker)
    {
        Vectra::FPhoneScreenState PState;
        PState.App=PhoneTab;
        PState.HomeCursor=PhoneHomeCursor;
        PState.PizzaRow=PhonePizzaRow;
        PState.MoveRow=PhoneGearRow;
        PState.ShopRow=PhoneShopRow;
        PState.MoveInBits=MoveInBits;
        PState.RailOwned=InstrumentSetup.Owned;
        PState.PizzaState=PizzaState;
        PState.PizzaKind=PizzaKind;
        PState.PizzaSlices=PizzaSlices;
        PState.PizzaEta=PizzaState==1 ? FMath::Max(0,FMath::CeilToInt32(PizzaDue-Sim.ElapsedSeconds())) : 0;
        PState.Cash=Sim.Cash();
        PState.ShopBudget=FMath::Max(0,Sim.GroceryBudget());
        PState.UnpackedCount=0;
        for(int I=0;I<7;++I) PState.UnpackedCount+=int32((MoveInBits>>I)&1u);
        PState.GoalsDone=GoalsDone;
        PState.Equipped50=Equipped50; PState.Parts50=Parts50; PState.Leased50=Leased50;
        PState.GoalsPage=PhoneGoalsPage;
        PState.FastestFPS=PersonalRecords.FastestFPS;
        PState.BestEfficiency=PersonalRecords.BestEfficiency;
        PState.QuietestDBA=PersonalRecords.QuietestDBA;
        PState.BestProfitUSD=PersonalRecords.BestProfitUSD;
        PState.Badges=PersonalRecords.Badges;
        PState.BonusEarnedUSD=BonusEarnedUSD;
        const auto Chall=Vectra::ChallengeForJob(Sim.JobIndex());
        if (Chall.bActive)
            PState.ActiveChallenge=FString::Printf(TEXT("%s: %s (+$%d)"),WCHAR_TO_TCHAR(Chall.Title),WCHAR_TO_TCHAR(Chall.GoalText),Chall.BonusUSD);
        PState.HasAlert=Phone3D.Incoming || MailWaiting || (EliActive && !EliReply36);
        PState.HasDelivery=HasDelivery;
        PState.HasPizzaOrdered=bPizzaEverOrdered || PizzaState>0;
        PState.StarterDone=StarterDone;
        PState.Clock=WalkTime.ClockText();
        PState.Sender=FString(UTF8_TO_TCHAR(Sim.BuyerName(Sim.JobIndex(),Sim.BuildSpec().Buyer)));
        const TCHAR* Contract40=Sim.AtDestination() ? TEXT("Approved") : Shipped ? TEXT("Paid") :
            Kit==EKit::Empty ? TEXT("Draft") : TEXT("Committed");
        PState.Subject=FString::Printf(TEXT("%s   /   %d GB   /   $%d base"),Contract40,
            Sim.Capacity(Sim.JobIndex()),Sim.PriceFor(Sim.JobIndex()));
        PState.NextStep=MovingDay ? FString(TEXT("Open Mail on your PC.")) : NextAction+(TaskTail.IsEmpty() ? FString() : FString(TEXT(" "))+TaskTail);
        if (WorldNow<PhoneFeedbackUntil) PState.Feedback=PhoneFeedbackText;

        const int32 GearReady=WaitingEquipment.Ready(Sim.ElapsedSeconds());
        PState.GearOrder=GearReady ? FString(TEXT("At front door")) :
            WaitingEquipment.Mask ? FString::Printf(TEXT("%d s"),FMath::CeilToInt32(WaitingEquipment.Due-Sim.ElapsedSeconds())) :
            Sim.Equipment().Complete() ? FString(TEXT("All installed")) : FString(TEXT("Order on PC"));
        PState.GpuOrder=Sim.Kit()==Vectra::EKit::Delivered ? FString(TEXT("At front door")) :
            Sim.Kit()==Vectra::EKit::Ordered ? FString::Printf(TEXT("%d s"),FMath::CeilToInt32(Sim.DeliverySecondsLeft())) :
            Sim.Kit()==Vectra::EKit::AtBench ? FString(TEXT("At workbench")) :
            Sim.Kit()==Vectra::EKit::Empty ? FString(TEXT("Not ordered")) : FString(TEXT("Unpacked"));
        PState.GroceryOrder=Sim.GroceriesAtDoor() ? FString(TEXT("At front door")) :
            Sim.GroceriesOrdered() ? FString::Printf(TEXT("%d s"),FMath::CeilToInt32(Sim.GrocerySecondsLeft())) :
            FString(TEXT("None pending"));

        if (bPhoneOpen || Phone3D.Raise>.005f)
        {
#include "PhoneData.inl"
        }
        Phone3D.Update(Walker->FindComponentByClass<UCameraComponent>(),bPhoneOpen && PhoneAllowed,
            WorldNow,GetWorld()->GetDeltaSeconds(),bReducedMotion,PState);
    }

    // Punchy top-center Toast notification card for rewarding feedback!
    if (!bPhoneOpen && WorldNow<ToastUntil && !ToastText.IsEmpty())
    {
        const float Alpha=FMath::Clamp(float(ToastUntil-WorldNow)/.45f,0.f,1.f);
        const float TW=FMath::Clamp(HudTextWidth(ToastText,16.f)+54.f,240.f,680.f);
        const float TX=HudCX-TW*.5f, TY=56.f;
        FCanvasFill TFill(240);
        TFill.SoftRect(TX*HudScale,(TY+3.f)*HudScale,TW*HudScale,40.f*HudScale,8.f*HudScale,
            StudioInk.CopyWithNewOpacity(.35f*Alpha),4.f*HudScale,6.f*HudScale);
        TFill.SoftRect((TX-1.f)*HudScale,(TY-1.f)*HudScale,(TW+2.f)*HudScale,42.f*HudScale,8.5f*HudScale,
            StudioLime.CopyWithNewOpacity(.85f*Alpha));
        TFill.SoftRect(TX*HudScale,TY*HudScale,TW*HudScale,40.f*HudScale,8.f*HudScale,
            StudioInk.CopyWithNewOpacity(.94f*Alpha));
        TFill.SoftRect((TX+6.f)*HudScale,(TY+10.f)*HudScale,3.f*HudScale,20.f*HudScale,1.5f*HudScale,
            StudioLime.CopyWithNewOpacity(Alpha));
        TFill.Flush(Canvas);
        HudUI.Type(ToastText,HudCX+4.f,TY+20.f,16,StudioWhite.CopyWithNewOpacity(Alpha),600,.5f,TW-26.f);
    }

    // Compact [Q] PHONE chip beside [H] CONTROLS.
    if (ShowTip && PhoneAllowed && !bWalkHints && HasAlert && !HomeArrival && Walker->Bindings.Key(EKeys::Q)==EKeys::Q)
    {
        const float PChipW=106.f;
        const float PX=HudW-121.f-HintWidth-10.f-PChipW;
        const float PY=HudH-48.f;
        FCanvasFill PFill(320);
        PFill.SoftRect(PX*HudScale,(PY+2.f)*HudScale,PChipW*HudScale,36.f*HudScale,6.f*HudScale,
            StudioInk.CopyWithNewOpacity(.34f),4.f*HudScale,6.f*HudScale);
        PFill.SoftRect((PX-1.f)*HudScale,(PY-1.f)*HudScale,(PChipW+2.f)*HudScale,38.f*HudScale,6.5f*HudScale,
            bPhoneOpen ? StudioLime : StudioRule.CopyWithNewOpacity(.82f));
        PFill.SoftRect(PX*HudScale,PY*HudScale,PChipW*HudScale,36.f*HudScale,6.f*HudScale,
            StudioInk.CopyWithNewOpacity(.88f));
        PFill.SoftRect((PX+7.f)*HudScale,(PY+.5f)*HudScale,(PChipW-14.f)*HudScale,HudScale,.5f*HudScale,
            StudioWhite.CopyWithNewOpacity(.11f));
        PFill.SoftRect((PX+8.f)*HudScale,(PY+8.5f)*HudScale,22.f*HudScale,22.f*HudScale,3.5f*HudScale,
            StudioInk.CopyWithNewOpacity(.95f));
        PFill.SoftRect((PX+7.25f)*HudScale,(PY+6.25f)*HudScale,23.5f*HudScale,23.5f*HudScale,3.75f*HudScale,
            Swatch(0x45585B));
        PFill.SoftRect((PX+8.f)*HudScale,(PY+7.f)*HudScale,22.f*HudScale,22.f*HudScale,3.f*HudScale,
            Swatch(0x223033));
        if (!HomeArrival && HasAlert && !bPhoneOpen)
        {
            PFill.SoftRect((PX+PChipW-14.f)*HudScale,(PY+6.f)*HudScale,8.f*HudScale,8.f*HudScale,4.f*HudScale,
                StudioLime.CopyWithNewOpacity(.32f),2.f*HudScale,2.f*HudScale);
            PFill.SoftRect((PX+PChipW-12.5f)*HudScale,(PY+7.5f)*HudScale,5.f*HudScale,5.f*HudScale,2.5f*HudScale,
                StudioLime);
        }
        PFill.Flush(Canvas);
        HudUI.Type(TEXT("Q"),PX+19.f,PY+18.f,15,StudioLime,700,.5f,18);
        HudUI.Type(TEXT("PHONE"),PX+37.f,PY+18.f,15,bPhoneOpen ? StudioLime : StudioWhite,600,0.f,62);
    }

    // Compact AI Co-op Friend chip + multi-line speech bubble + clickable G Quick-Chat bar.
    if (CoopBot.bActive && !bTitle && !bSettings && View==EView::Walk && !bOnSofa && !Home.Decorating() && !Entertainment.Console.IsOpen())
    {
        const TCHAR* RoleTag =
            CoopBot.Mode==Vectra::EBotWorkflow::BenchHelper ? TEXT("  •  +25% BENCH") :
            (CoopBot.Mode==Vectra::EBotWorkflow::CourierFetch && HasDelivery) ? TEXT("  •  BOX READY!") :
            CoopBot.Mode==Vectra::EBotWorkflow::CourierFetch ? TEXT("  •  DOOR WATCH") :
            TEXT("");
        const FString BotTitle=FString::Printf(TEXT("%s  •  %s%s"),
            Vectra::FCoopBot::CastName(CoopBot.StyleId),Vectra::FCoopBot::ModeName(CoopBot.Mode),RoleTag);
        const FString BotKeys=TEXT("Tab    Companion actions");
        // Keep both lines readable on smaller screens.
        const float BW=FMath::Max(430.f,FMath::Max(HudTextWidth(BotKeys,13.f),HudTextWidth(BotTitle,14.5f))+64.f);
        const float BH=52.f;
        const float BX=HudW-BW-18.f;
        const float BY=54.f;
        FCanvasFill BFill(120);
        BFill.SoftRect(BX*HudScale,(BY+2.f)*HudScale,BW*HudScale,BH*HudScale,6.f*HudScale,
            StudioInk.CopyWithNewOpacity(.34f),4.f*HudScale,6.f*HudScale);
        BFill.SoftRect((BX-1.f)*HudScale,(BY-1.f)*HudScale,(BW+2.f)*HudScale,(BH+2.f)*HudScale,6.5f*HudScale,
            StudioRule.CopyWithNewOpacity(.92f));
        BFill.SoftRect(BX*HudScale,BY*HudScale,BW*HudScale,BH*HudScale,6.f*HudScale,
            StudioInk.CopyWithNewOpacity(.90f));
        BFill.SoftRect((BX+7.f)*HudScale,(BY+10.f)*HudScale,3.f*HudScale,(BH-20.f)*HudScale,1.5f*HudScale,
            StudioLime);
        BFill.Flush(Canvas);
        HudUI.Type(BotTitle,BX+16.f,BY+17.f,14,StudioLime,700,0.f,BW-24.f);
        HudUI.Type(BotKeys,BX+16.f,BY+37.f,12,StudioMuted,500,0.f,BW-24.f);

        // Live speech bubble: true multi-line wrap (up to 4 lines), dynamic height, crisp contrast.
        if (CoopBot.Dialogue.IsVisible(WorldNow))
        {
            const float SW=FMath::Max(BW,396.f);
            const float MaxTextW=SW-30.f;
            static FString CachedBotLine;
            static float CachedBotWrapW=-1.f;
            static TArray<FString> Lines;
            if (CachedBotLine!=CoopBot.Dialogue.LastLine || !FMath::IsNearlyEqual(CachedBotWrapW,MaxTextW,1.f))
            {
                CachedBotLine=CoopBot.Dialogue.LastLine;
                CachedBotWrapW=MaxTextW;
                Lines.Reset();
                TArray<FString> Words;
                CoopBot.Dialogue.LastLine.ParseIntoArrayWS(Words);
                FString Cur;
                for (const FString& W : Words)
                {
                    const FString Cand=Cur.IsEmpty() ? W : Cur+TEXT(" ")+W;
                    if (!Cur.IsEmpty() && HudTextWidth(Cand,13.5f)>MaxTextW && Lines.Num()<3)
                    {
                        Lines.Add(Cur);
                        Cur=W;
                    }
                    else Cur=Cand;
                }
                if (!Cur.IsEmpty()) Lines.Add(Cur);
            }
            const float SX=HudW-SW-18.f;
            const float SY=BY+BH+10.f;
            const float LineH=19.f;
            const float SH=34.f+FMath::Max(1,Lines.Num())*LineH+8.f;
            FCanvasFill SFill(120);
            SFill.SoftRect(SX*HudScale,(SY+2.f)*HudScale,SW*HudScale,SH*HudScale,7.f*HudScale,
                StudioInk.CopyWithNewOpacity(.42f),4.f*HudScale,6.f*HudScale);
            SFill.SoftRect((SX-1.f)*HudScale,(SY-1.f)*HudScale,(SW+2.f)*HudScale,(SH+2.f)*HudScale,7.5f*HudScale,
                StudioRule.CopyWithNewOpacity(.95f));
            SFill.SoftRect(SX*HudScale,SY*HudScale,SW*HudScale,SH*HudScale,7.f*HudScale,
                StudioInk.CopyWithNewOpacity(.96f));
            SFill.SoftRect((SX+7.f)*HudScale,(SY+10.f)*HudScale,3.f*HudScale,(SH-20.f)*HudScale,1.5f*HudScale,
                StudioLime.CopyWithNewOpacity(.75f));
            const float TagW=86.f;
            SFill.SoftRect((SX+SW-TagW-10.f)*HudScale,(SY+8.f)*HudScale,TagW*HudScale,19.f*HudScale,3.5f*HudScale,
                StudioLime.CopyWithNewOpacity(.20f));
            SFill.Flush(Canvas);
            HudUI.Type(CoopBot.Dialogue.LastSpeaker.ToUpper(),SX+16.f,SY+17.f,13,StudioLime,700,0.f,SW-TagW-34.f);
            HudUI.Type(CoopBot.Dialogue.LastSource,SX+SW-TagW*.5f-10.f,SY+17.f,11,StudioLime,700,.5f,TagW-6.f);
            for (int32 LI=0; LI<Lines.Num(); ++LI)
                HudUI.Body(Lines[LI],SX+16.f,SY+38.f+LI*LineH,13.5f,StudioWhite,0,MaxTextW);
        }

        // Clickable + keyboard G Quick-Chat command bar (1–6 function-calling prompts).
        if (CoopBot.Dialogue.bChatOpen && !bPhoneOpen)
        {
            int32 NumQ=0;
            const auto* Prompts=Vectra::QuickPrompts(NumQ);
            const float CW=912.f;
            const float CH=76.f;
            const float CX=HudCX-CW*.5f;
            const float CY=HudH-134.f;
            float CursorX=-1.f, CursorY=-1.f;
            const bool HasMouse=PlayerOwner && PlayerOwner->GetMousePosition(CursorX,CursorY);
            const float VMX=HasMouse ? CursorX/HudScale : -1.f;
            const float VMY=HasMouse ? CursorY/HudScale : -1.f;
            const bool MouseClick=PlayerOwner && PlayerOwner->WasInputKeyJustPressed(EKeys::LeftMouseButton);
            const float CellW=(CW-24.f)/6.f;
            int32 HoveredPill=INDEX_NONE;
            for (int32 K=0; K<NumQ && K<6; ++K)
            {
                const float PX=CX+12.f+K*CellW+3.f;
                const float PW=CellW-6.f;
                if (VMX>=PX && VMX<=PX+PW && VMY>=CY+32.f && VMY<=CY+66.f) HoveredPill=K;
            }
            if (HoveredPill!=INDEX_NONE && MouseClick)
            {
                Vectra::FBotContext BotCtx;
                BotCtx.FriendName=Vectra::FCoopBot::CastName(CoopBot.StyleId);
                BotCtx.StyleId=CoopBot.StyleId;
                BotCtx.WorkflowMode=uint8(CoopBot.Mode);
                BotCtx.Cash=Sim.Cash();
                BotCtx.OrderIndex=Sim.JobIndex();
                BotCtx.OrderLabel=FString(UTF8_TO_TCHAR(Sim.Brand().Models[Sim.GetOrder().Lab.Selection()]));
                BotCtx.BestFPS=PersonalRecords.FastestFPS;
                BotCtx.BestEfficiency=PersonalRecords.BestEfficiency;
                BotCtx.QuietestDBA=PersonalRecords.QuietestDBA;
                BotCtx.BonusEarnedUSD=BonusEarnedUSD;
                BotCtx.UnpackedCount=UnpackedCount;
                BotCtx.bDoorDelivery=HasDelivery;
                BotCtx.bCatInside=Neighborhood.CatInside();
                BotCtx.bCatInPizzaBox=Neighborhood.CatInPizzaBox();
                BotCtx.bPizzaAtDoor=PizzaState==2;
                BotCtx.bPizzaPlaced=PizzaState>=4;
                const auto Act=CoopBot.Dialogue.Submit(Prompts[HoveredPill].Prompt,BotCtx,WorldNow);
                CoopBot.ApplyAction(Act,GetWorld(),Surface.Get(),WorldNow);
                CoopBot.Dialogue.bChatOpen=false;
                if (!bMuted) Vectra::PlayStudioCue(GetWorld(),Vectra::UiConfirm);
            }
            FCanvasFill QFill(220);
            QFill.SoftRect(CX*HudScale,(CY+3.f)*HudScale,CW*HudScale,CH*HudScale,8.f*HudScale,
                StudioInk.CopyWithNewOpacity(.42f),4.f*HudScale,6.f*HudScale);
            QFill.SoftRect((CX-1.f)*HudScale,(CY-1.f)*HudScale,(CW+2.f)*HudScale,(CH+2.f)*HudScale,8.5f*HudScale,
                StudioRule.CopyWithNewOpacity(.95f));
            QFill.SoftRect(CX*HudScale,CY*HudScale,CW*HudScale,CH*HudScale,8.f*HudScale,
                StudioInk.CopyWithNewOpacity(.96f));
            QFill.SoftRect((CX+12.f)*HudScale,(CY+28.f)*HudScale,(CW-24.f)*HudScale,HudScale,.5f*HudScale,
                StudioWhite.CopyWithNewOpacity(.10f));
            for (int32 K=0; K<NumQ && K<6; ++K)
            {
                const float PX=CX+12.f+K*CellW+3.f;
                const float PW=CellW-6.f;
                const bool Hot=K==HoveredPill;
                QFill.SoftRect((PX-.5f)*HudScale,(CY+32.5f)*HudScale,(PW+1.f)*HudScale,35.f*HudScale,5.f*HudScale,
                    Hot ? StudioLime : Swatch(0x36484B));
                QFill.SoftRect(PX*HudScale,(CY+33.f)*HudScale,PW*HudScale,34.f*HudScale,4.5f*HudScale,
                    Hot ? Swatch(0x283B37) : Swatch(0x1C282B));
                QFill.SoftRect((PX+5.f)*HudScale,(CY+39.f)*HudScale,20.f*HudScale,22.f*HudScale,3.f*HudScale,
                    StudioLime.CopyWithNewOpacity(Hot ? .34f : .20f));
            }
            QFill.Flush(Canvas);
            HudUI.Type(FString::Printf(TEXT("TALK TO %s  (%s)  —  Click or press 1–6  •  G / ESC close"),
                *FString(Vectra::FCoopBot::CastName(CoopBot.StyleId)).ToUpper(),*CoopBot.Dialogue.BackendLabel()),
                CX+16.f,CY+15.f,12.5f,StudioLime,700,0.f,CW-32.f);
            for (int32 K=0; K<NumQ && K<6; ++K)
            {
                const float PX=CX+12.f+K*CellW+3.f;
                const float PW=CellW-6.f;
                const bool Hot=K==HoveredPill;
                HudUI.Type(FString::FromInt(K+1),PX+15.f,CY+50.f,12.5f,StudioLime,700,.5f,18.f);
                HudUI.Type(Prompts[K].ShortLabel,PX+30.f,CY+50.f,13.f,Hot ? StudioLime : StudioWhite,600,0.f,PW-34.f);
            }
        }
    }
}
