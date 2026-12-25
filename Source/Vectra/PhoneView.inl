// Included at the end of DrawStudioWalk in StudioWalk.inl.
// App-based 3D smartphone held in a sculpted right hand (Q toggle).
// PhoneTab: 0 Home Screen (2x3 app grid), 1 Mail, 2 Orders, 3 Slice, 4 Move-In, 5 Shop, 6 Goals.
{
    const double WorldNow=GetWorld()->GetTimeSeconds();
    const bool CoOpGuest = IsCoopGuest();
    const bool PhoneAllowed=!bTitle && !bSettings && !Home.Decorating() && !SlidingRail &&
        !bInspectWeather && !Entertainment.CameraActive && !Entertainment.Console.IsOpen() &&
        !bSaveFailed && !CoOpGuest && PizzaState!=3;
    int32 UnpackedCount=0;
    for (int32 I=0; I<7; ++I) if (MoveInBits & (1u<<I)) ++UnpackedCount;
    const bool HasAlert=((ReadMail & (Sim.AtDestination() ? 8 : 1))==0) ||
        WaitingEquipment.Ready(Sim.ElapsedSeconds())!=0 ||
        Sim.Kit()==Vectra::EKit::Delivered || Sim.GroceriesAtDoor() ||
        PizzaState==2;
    const bool HasDelivery=WaitingEquipment.Ready(Sim.ElapsedSeconds())!=0 ||
        Sim.Kit()==Vectra::EKit::Delivered || Sim.GroceriesAtDoor() || PizzaState==2;
    const bool StarterDone=Sim.JobIndex()>0 || Sim.AtDestination();
    int32 GoalsDone=0;
    if (UnpackedCount>=1) ++GoalsDone;
    if (UnpackedCount>=7) ++GoalsDone;
    if (bPizzaEverOrdered || PizzaState>0) ++GoalsDone;
    if (InstrumentSetup.Owned & 1) ++GoalsDone;
    if (InstrumentSetup.Owned & 2) ++GoalsDone;
    if (StarterDone) ++GoalsDone;

    static bool bLastPhoneAlert=false;
    static int32 BuzzFlip=0;
    if (HasAlert && !bLastPhoneAlert && !bPhoneOpen && !bMuted && PhoneAllowed)
    {
        Fixture((BuzzFlip++ & 1) ? TEXT("PhoneBuzz1") : TEXT("PhoneBuzz0"),Local,.28f);
        Vectra::PlayStudioCue(GetWorld(),Vectra::UiPhoneNotify);
    }
    bLastPhoneAlert=HasAlert;

    static bool bPhoneOwnsCursor=false;
    const bool WasPhoneOpen=bPhoneOpen;
    if (!PhoneAllowed) bPhoneOpen=false;
    else if (PlayerOwner->WasInputKeyJustPressed(EKeys::Q))
    {
        bPhoneOpen=!bPhoneOpen;
        if (bPhoneOpen) PhoneTab=0; // Wake on Home screen app grid!
        if (!bMuted) Vectra::PlayStudioCue(GetWorld(),bPhoneOpen ? Vectra::UiPhoneOpen : Vectra::UiPhoneClose);
    }
    else if (bPhoneOpen && PlayerOwner->WasInputKeyJustPressed(EKeys::Escape))
    {
        bPhoneOpen=false;
        if (!bMuted) Vectra::PlayStudioCue(GetWorld(),Vectra::UiPhoneClose);
    }
    // Unlock cursor & pause walking while phone is raised so direct app clicks work cleanly.
    if (bPhoneOpen && PhoneAllowed && !bPhoneOwnsCursor)
    {
        bPhoneOwnsCursor=true;
        if (Walker) Walker->SetWalking(false);
        PlayerOwner->bShowMouseCursor=true;
        FInputModeGameAndUI PhoneInput;
        PhoneInput.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        PhoneInput.SetHideCursorDuringCapture(false);
        PlayerOwner->SetInputMode(PhoneInput);
    }
    else if (!bPhoneOpen && bPhoneOwnsCursor)
    {
        bPhoneOwnsCursor=false;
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

        // Quick-open any app via 1–6, return to Home screen via BackSpace or 0.
        for (int32 K=0; K<6; ++K)
        {
            static const FKey NumKeys[6]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six};
            if (PlayerOwner->WasInputKeyJustPressed(NumKeys[K]))
            {
                PhoneTab=K+1;
                if (!bMuted) Vectra::PlayStudioCue(GetWorld(),Vectra::UiPhoneTab);
            }
        }
        if (PhoneTab!=0 && (PlayerOwner->WasInputKeyJustPressed(EKeys::BackSpace) || PlayerOwner->WasInputKeyJustPressed(EKeys::Zero)))
        {
            PhoneTab=0;
            if (!bMuted) Vectra::PlayStudioCue(GetWorld(),Vectra::UiPhoneTab);
        }

        bool Trigger=PlayerOwner->WasInputKeyJustPressed(EKeys::Enter);

        // Direct mouse-click hit-testing onto the live 3D phone screen (full keyboard parity kept!).
        if (PlayerOwner->WasInputKeyJustPressed(EKeys::LeftMouseButton))
        {
            FVector RayO, RayD;
            FVector2D Px;
            if (PlayerOwner->DeprojectMousePositionToWorld(RayO,RayD) && Phone3D.HitScreen(RayO,RayD,Px))
            {
                if (PhoneTab==0)
                {
                    for (int32 I=0; I<6; ++I)
                    {
                        const float AX=32.f+(I%3)*106.f, AY=192.f+(I/3)*136.f;
                        if (Px.X>=AX && Px.X<=AX+84.f && Px.Y>=AY && Px.Y<=AY+114.f)
                        {
                            PhoneHomeCursor=I;
                            PhoneTab=I+1;
                            if (!bMuted) Vectra::PlayStudioCue(GetWorld(),Vectra::UiPhoneOpen);
                            break;
                        }
                    }
                    if (PhoneTab==0 && Px.X>=24.f && Px.X<=336.f && Px.Y>=566.f && Px.Y<=634.f) Trigger=true;
                }
                else
                {
                    if (Px.X<=92.f && Px.Y>=52.f && Px.Y<=108.f)
                    {
                        PhoneTab=0;
                        if (!bMuted) Vectra::PlayStudioCue(GetWorld(),Vectra::UiPhoneTab);
                    }
                    else if (PhoneTab==3)
                    {
                        for (int32 I=0; I<3; ++I)
                            if (Px.Y>=128.f+I*98.f && Px.Y<=212.f+I*98.f) PhonePizzaRow=I;
                        if (Px.Y>=444.f && Px.Y<=508.f) Trigger=true;
                    }
                    else if (PhoneTab==4)
                    {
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
                }
            }
        }

        if (PhoneTab==0)
        {
            // Home Screen 2x3 app grid navigation (Arrows + WASD).
            const int32 DX=int32(PlayerOwner->WasInputKeyJustPressed(EKeys::Right) || PlayerOwner->WasInputKeyJustPressed(EKeys::D))-
                           int32(PlayerOwner->WasInputKeyJustPressed(EKeys::Left) || PlayerOwner->WasInputKeyJustPressed(EKeys::A));
            const int32 DY=int32(PlayerOwner->WasInputKeyJustPressed(EKeys::Down) || PlayerOwner->WasInputKeyJustPressed(EKeys::S))-
                           int32(PlayerOwner->WasInputKeyJustPressed(EKeys::Up) || PlayerOwner->WasInputKeyJustPressed(EKeys::W));
            if (DX!=0 || DY!=0)
            {
                int32 Col=PhoneHomeCursor%3, Row=PhoneHomeCursor/3;
                Col=(Col+DX+3)%3;
                Row=(Row+DY+2)%2;
                PhoneHomeCursor=Row*3+Col;
                if (!bMuted) Vectra::PlayStudioCue(GetWorld(),Vectra::UiPhoneTab);
            }
            if (Trigger)
            {
                PhoneTab=PhoneHomeCursor+1;
                if (!bMuted) Vectra::PlayStudioCue(GetWorld(),Vectra::UiPhoneOpen);
            }
        }
        else
        {
            const int32 Step=
                int32(PlayerOwner->WasInputKeyJustPressed(EKeys::Down) || PlayerOwner->WasInputKeyJustPressed(EKeys::S) || PlayerOwner->WasInputKeyJustPressed(EKeys::MouseScrollDown))-
                int32(PlayerOwner->WasInputKeyJustPressed(EKeys::Up) || PlayerOwner->WasInputKeyJustPressed(EKeys::W) || PlayerOwner->WasInputKeyJustPressed(EKeys::MouseScrollUp));
            if (Step!=0)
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
            // App 4: Move-In & Sims Drag-and-Drop Placement
            else if (PhoneTab==4)
            {
                const bool ShiftHeld=PlayerOwner->IsInputKeyDown(EKeys::LeftShift) || PlayerOwner->IsInputKeyDown(EKeys::RightShift);
                if (ShiftHeld && PlayerOwner->WasInputKeyJustPressed(EKeys::U) && MoveInBits!=0x7F)
                {
                    MoveInBits=0x7F;
                    Home.SetMoveIn(MoveInBits);
                    MoveInProps.Sync(MoveInBits);
                    if (Walker) Walker->MoveInBits=MoveInBits;
                    if (SaveProgress(true))
                    {
                        if (!bMuted) Vectra::PlayStudioCue(GetWorld(),Vectra::UiPaid);
                        Feedback(TEXT("All 7 boxes unpacked!"));
                        ShowToast(TEXT("Milestone unlocked: Apartment fully furnished (7/7)!"),3.6f);
                    }
                }
                else if (Trigger)
                {
                    UnpackAndPlace(PhoneGearRow);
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
    }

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
        PState.UnpackedCount=UnpackedCount;
        PState.GoalsDone=GoalsDone;
        PState.GoalsPage=PhoneGoalsPage;
        PState.FastestFPS=PersonalRecords.FastestFPS;
        PState.BestEfficiency=PersonalRecords.BestEfficiency;
        PState.QuietestDBA=PersonalRecords.QuietestDBA;
        PState.BestProfitUSD=PersonalRecords.BestProfitUSD;
        PState.Badges=PersonalRecords.Badges;
        PState.BonusEarnedUSD=BonusEarnedUSD;
        const auto Chall=Vectra::ChallengeForJob(Sim.JobIndex());
        if (Chall.bActive)
            PState.ActiveChallenge=FString::Printf(TEXT("%s: %s (+$%d)"),Chall.Title,Chall.GoalText,Chall.BonusUSD);
        PState.HasAlert=((ReadMail & (Sim.AtDestination() ? 8 : 1))==0);
        PState.HasDelivery=HasDelivery;
        PState.HasPizzaOrdered=bPizzaEverOrdered || PizzaState>0;
        PState.StarterDone=StarterDone;
        PState.Clock=WalkTime.ClockText();
        PState.Sender=Sim.Starter() ? (Sim.Tier()==0 ? TEXT("Eli") : TEXT("Nora")) : TEXT("Maya Ortiz");
        PState.Subject=Sim.AtDestination() ? TEXT("Test results & next offer") :
            Sim.Starter() ? (Sim.Tier()==0 ? TEXT("VX 10 / 4 GB for my old PC") : TEXT("VX 10 / 8 GB racing build")) :
            TEXT("Northline retail build");
        PState.NextStep=NextAction+(TaskTail.IsEmpty() ? FString() : FString(TEXT(" "))+TaskTail);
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

        Phone3D.Update(Walker->FindComponentByClass<UCameraComponent>(),bPhoneOpen && PhoneAllowed,
            WorldNow,GetWorld()->GetDeltaSeconds(),bReducedMotion,PState);
    }

    // Punchy top-center Toast notification card for rewarding feedback!
    if (WorldNow<ToastUntil && !ToastText.IsEmpty())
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
    if (ShowTip && PhoneAllowed && !bWalkHints)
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
        if (HasAlert && !bPhoneOpen)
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
        const FString BotKeys=TEXT("F8 Hide  •  F9 Mode  •  F7 Look  •  J Wave  •  G Talk");
        // Measure via StudioFace-aware generous width so "G Talk" never clips at 900p.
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
