// Included in DrawWalk after the reach checks. The interaction code owns
// Prompt and Status, including the early returns for hands-on activities.
const bool ShowPrinterHint=EmptyHands && !Kitchen.Carrying() && !Neighborhood.Carrying() && !Court.Held() &&
    !WaitingEquipment.Held && !Break && !Pack && !NearerBench && CanMovePrinter() && AimPrinter(Local,Aim);
// The interaction handler can collect, return or install a box before drawing.
const int32 BoxBeforeInput=WaitingEquipment.Next();
const auto DrawStudioWalk=[&](bool ShowControlsTip,bool NormalRoute=false)
{
    using namespace VectraUI;
    if (!Canvas || Canvas->SizeX<1 || Canvas->SizeY<1 || !FSlateApplication::IsInitialized()) return;
    const float HudScale=FMath::Min(Canvas->SizeX/1600.f,Canvas->SizeY/900.f);
    const float HudW=Canvas->SizeX/HudScale, HudH=Canvas->SizeY/HudScale;
    const float HudCX=HudW*.5f, HudCY=HudH*.5f;
    FStudioUI HudUI(Canvas,0.f,0.f,HudScale);
    FCanvasFill HudFill(2400);
    const auto Plate=[&](float X,float Y,float W,float H,float Radius,FLinearColor Tint)
    {
        HudFill.SoftRect(X*HudScale,Y*HudScale,W*HudScale,H*HudScale,Radius*HudScale,Tint);
    };
    const auto Card=[&](float X,float Y,float W,float H,float Radius)
    {
        const float SX=X*HudScale, SY=Y*HudScale, SW=W*HudScale, SH=H*HudScale, SR=Radius*HudScale;
        HudFill.SoftRect(SX,SY+2.f*HudScale,SW,SH,SR,StudioInk.CopyWithNewOpacity(.34f),4.f*HudScale,6.f*HudScale);
        HudFill.SoftRect(SX-HudScale,SY-HudScale,SW+2.f*HudScale,SH+2.f*HudScale,SR+.5f*HudScale,StudioRule.CopyWithNewOpacity(.82f));
        HudFill.SoftRect(SX,SY,SW,SH,SR,StudioInk.CopyWithNewOpacity(.88f));
        HudFill.SoftRect(SX+8.f*HudScale,SY+.5f*HudScale,FMath::Max(2.f*HudScale,SW-16.f*HudScale),HudScale,.5f*HudScale,StudioWhite.CopyWithNewOpacity(.11f));
    };
    const auto Keycap=[&](float X,float Y,float W,float H)
    {
        Plate(X,Y+1.5f,W,H,3.5f,StudioInk.CopyWithNewOpacity(.95f));
        Plate(X-.75f,Y-.75f,W+1.5f,H+1.5f,3.75f,Swatch(0x45585B));
        Plate(X,Y,W,H,3.f,Swatch(0x223033));
        Plate(X+3.f,Y+.5f,FMath::Max(2.f,W-6.f),1.f,.5f,StudioWhite.CopyWithNewOpacity(.18f));
    };

    // A single action, driven by the live order rather than the last page
    // visited. A ready pair still needs explicit pickup after a clock skip.
    const auto WalkTime=Vectra::WorldTime(Sim.ElapsedSeconds());
    const bool WalkDeskBedroom=OfficeDesk.GetLocation().Y>220.;
    const bool WalkBenchBedroom=Home.BayPose().Y>220.;
    const TCHAR* DeskDestination=AtDeskRoom ? TEXT("home PC") :
        WalkDeskBedroom ? TEXT("bedroom PC") : TEXT("living room PC");
    const int32 BoxItem=WaitingEquipment.Held ? WaitingEquipment.Next() : INDEX_NONE;
    const bool BoxChanged=BoxBeforeInput!=BoxItem;
    const bool HasPrompt=!BoxChanged && !Prompt.IsEmpty();
#if !UE_BUILD_SHIPPING
    if(bRecordPrompt46) WalkPrompt46=HasPrompt ? Prompt : FString();
#endif
    const bool WalkBoxTool=BoxItem>=Vectra::EquipComputer && BoxItem<=Vectra::EquipHeatGun;
    const bool CanInstallBox=BoxItem==Vectra::EquipBench || BoxItem==Vectra::EquipPrinter || (WalkBoxTool && Walker->bHasBench);
    const bool ChooseSpot=CanInstallBox && Local.X<60. && BreakStarted<0.;
    const bool QuickSetup=CanInstallBox && HasPrompt && !Break && !bOnSofa;
    const FString WalkSize=GB(Sim.Capacity(Sim.JobIndex()));
    const FString WalkerBuyer(UTF8_TO_TCHAR(Sim.BuyerName(Sim.JobIndex(),Sim.BuildSpec().Buyer)));
    FString SenderName=(Sim.Starter() || Sim.BuildSpec().Buyer) ? WalkerBuyer.ToUpper() : FString(TEXT("NORTHLINE RETAIL")), NextAction;
    bool MailIcon=false;
    if (WaitingEquipment.Mask && !bCartonOpen)
    {
        SenderName=TEXT("WORKSHOP");
        if (BoxItem!=INDEX_NONE)
        {
            if (WalkBoxTool)
            {
                constexpr const TCHAR* ToolNames[]={
                    TEXT("TEST PC"),TEXT("ESD MAT"),TEXT("DRIVER SET"),TEXT("PASTE"),TEXT("IRON"),TEXT("HEAT GUN")
                };
                static_assert(UE_ARRAY_COUNT(ToolNames)==Vectra::EquipHeatGun-Vectra::EquipComputer+1);
                SenderName=FString(ToolNames[BoxItem-Vectra::EquipComputer])+
                    (AtBenchRoom ? TEXT(" / WORKBENCH") : WalkBenchBedroom ? TEXT(" / BEDROOM") : TEXT(" / LIVING ROOM"));
            }
            else
            {
                SenderName=BoxItem==Vectra::EquipPrinter ?
                    (WalkDeskBedroom ? TEXT("PRINTER / BEDROOM PC") : TEXT("PRINTER / LIVING ROOM PC")) :
                    (WalkBenchBedroom ? TEXT("BENCH / BEDROOM WALL") : TEXT("BENCH / LIVING ROOM WALL"));
            }
            if (!CanInstallBox) NextAction=WalkKeys.Label(EKeys::R)+TEXT("  Return box. Bench first.");
            else if (!ChooseSpot) NextAction=TEXT("Go inside to place the box.");
            else
            {
                // Quick setup is available only when the actual reach check
                // offers it. Build opens the placement preview from inside.
                if (QuickSetup) NextAction=WalkKeys.Label(EKeys::E)+TEXT("  Use default spot");
                else NextAction=BoxItem==Vectra::EquipPrinter ? TEXT("Aim at the desk") :
                    BoxItem==Vectra::EquipBench ? TEXT("Face the wall") : TEXT("Aim at the bench");
                NextAction+=TEXT("  /  ")+WalkKeys.Label(EKeys::B)+TEXT("  Choose a spot");
            }
        }
        else NextAction=!ArrivedEquipment ? FString::Printf(TEXT("Equipment arriving in %d s"),FMath::CeilToInt32(FMath::Max(0.,WaitingEquipment.Due-Sim.ElapsedSeconds()))) :
            ArrivedEquipment==(1<<Vectra::EquipPrinter) ? TEXT("Printer box at the front door.") : TEXT("Collect gear at the front door.");
    }
    else if (Shipped && Sim.PairUnlocked())
    {
        const auto& WalkPairs=Sim.Pairs();
        if (WalkPairs.Active!=INDEX_NONE)
        {
            SenderName=WalkPairs.Active==Vectra::PairDrift ? TEXT("DRIFT ANIMATION") : TEXT("CEDAR COLLEGE");
            NextAction=WalkPairs.Ready(Sim.ElapsedSeconds()) ? FString(TEXT("Confirm pickup in Orders.")) :
                FString::Printf(TEXT("Partner building pair   /   %d s"),FMath::CeilToInt32(WalkPairs.Remaining(Sim.ElapsedSeconds())));
        }
        else
        {
            SenderName=TEXT("PAIR CONTRACTS");
            NextAction=WalkPairs.Completed()>=WalkPairs.MaxOrders ? TEXT("All pairs shipped.") :
                WalkPairs.RepeatsLeft() ? TEXT("Review repeats in Orders.") : TEXT("Compare offers in Orders.");
        }
    }
    else if (Shipped)
    {
        MailIcon=Sim.AtDestination();
        if (Sim.BuyerTesting()) NextAction=WalkerBuyer+TEXT(" is testing your card.");
        else if (!MailIcon)
            NextAction=FString::Printf(TEXT("Paid. In transit   /   %d s"),FMath::CeilToInt32(Sim.CourierSeconds()-Sim.TransitSeconds()));
        else if (Sim.CanBeginNextOrder() && (ReadMail&8))
            NextAction=TEXT("Review the ")+GB(Sim.NextBoard().MemoryGB)+TEXT(" offer in Mail.");
        else NextAction=TEXT("Read ")+WalkerBuyer+TEXT("'s reply in Mail.");
    }
    else if (Dispatch==EDispatch::Scheduled)
        NextAction=FString::Printf(TEXT("Pickup in %d s."),FMath::CeilToInt32(Sim.PickupSecondsLeft()));
    else if (Dispatch==EDispatch::Staged) NextAction=TEXT("Book pickup at the parcel.");
    else if (Dispatch==EDispatch::Labelled) NextAction=TEXT("Set box by the front door.");
    else if (Dispatch==EDispatch::Sealed) NextAction=TEXT("Lift the sealed parcel.");
    else if (Dispatch==EDispatch::LabelInHand) NextAction=TEXT("Stick the label on the box.");
    else if (Dispatch==EDispatch::Printed) NextAction=PrintProgress()<1.f ? TEXT("Printing shipping label.") : TEXT("Take label from printer.");
    else if (Dispatch==EDispatch::Packed && !Sim.Equipment().Has(Vectra::EquipPrinter)) NextAction=TEXT("Buy the printer in Workshop.");
    else if (Dispatch==EDispatch::Packed) NextAction=FString(TEXT("Print label in Orders on the "))+DeskDestination+TEXT(".");
    else if (Dispatch==EDispatch::Carrying)
    {
        if (!AtDeskRoom) SenderName=WalkDeskBedroom ? TEXT("PACKING   /   BEDROOM") : TEXT("PACKING   /   LIVING ROOM");
        NextAction=WalkCertified46 ? TEXT("Pack beside PC or return to mat.") : TEXT("Pack as is or return to the mat.");
    }
    else if (Kit==EKit::Empty)
    {
        MailIcon=true;
        if (!(ReadMail&1)) NextAction=FString(DeskDestination)+TEXT("  /  1  Open Mail");
        else if (!Sim.Equipment().BuildReady())
        {
            MailIcon=false;
            SenderName=FString::Printf(TEXT("WORKSHOP  /  %d OF %d"),Sim.Equipment().Count(),int32(Vectra::EquipmentCount));
            NextAction=FString(DeskDestination)+TEXT("  /  ")+WalkKeys.DeskLabel(EKeys::W)+TEXT("  Open Workshop");
        }
        else
        {
            MailIcon=false;
            SenderName=AtDeskRoom ? TEXT("CIRCUIT SUPPLY") : WalkDeskBedroom ? TEXT("BROWSER / BEDROOM PC") : TEXT("BROWSER / LIVING ROOM PC");
            NextAction=Sim.CartReady() ? FString(TEXT("Place order in Browser.")) : TEXT("Order ")+WalkSize+TEXT(" parts in Browser.");
        }
    }
    else if (Kit!=EKit::AtBench)
    {
        SenderName=TEXT("CIRCUIT SUPPLY");
        if (Kit==EKit::Ordered)
            NextAction=FString::Printf(TEXT("Parts arriving in %d s."),FMath::CeilToInt32(Sim.DeliverySecondsLeft()));
        else if (Kit==EKit::Delivered)
            NextAction=bCartonOpen ? TEXT("Unpack the parts at the door.") : TEXT("Open box by the front door.");
        else if (Kit==EKit::Stored) NextAction=TEXT("Take organizer off shelf.");
        else NextAction=AtBenchRoom ? TEXT("Set organizer on the bench.") :
            WalkBenchBedroom ? TEXT("Go to the bedroom bench.") : TEXT("Go to the living room bench.");
    }
    else
    {
        SenderName=(AtBenchRoom ? TEXT("WORKBENCH   /   ") : WalkBenchBedroom ? TEXT("BEDROOM BENCH / ") :
            TEXT("LIVING ROOM BENCH / "))+GB(Sim.GetOrder().Lab.Board().MemoryGB);
        if (Sim.IsRunning())
            NextAction=RelayStatus54;
        else if (!VrmOk) NextAction=TEXT("Service the power stage.");
        else if (WalkGuide40==EGuide40::Capacity) NextAction=TEXT("Select the ")+WalkSize+TEXT(" layout.");
        else if (Edited40 && IsSecured() && bRigConnected && (Fault40 || Sim.HasResult()))
            NextAction=WalkGuide40==EGuide40::Passed ? TEXT("Lift last pass or test changes.") : TEXT("Test new settings on Relay.");
        else if (NeedsReview40) NextAction=TEXT("Review fault on Relay.");
        else if (WalkGuide40==EGuide40::Score) NextAction=FString::Printf(TEXT("Relay   /   %s of %s pts"),*Digits(Sim.GetOrder().Lab.LastScore()),*Digits(Sim.RequiredScore()));
        else if (WalkGuide40==EGuide40::Passed && IsSecured())
            NextAction=WalkCertified46 ? TEXT("Lift card from the bench.") :
                !(Sim.CraftMarksForJob(Sim.JobIndex())&Vectra::Craft::Prep) ?
                TEXT("Ship as is or earn an assembly mark.") : TEXT("Ship as is or revise at the bench.");
        else if (ReflowDesign!=INDEX_NONE) NextAction=TEXT("Wait for reflow to finish.");
        else if (!Sim.Assembled()) NextAction=TEXT("Assemble the card.");
        else if (!IsSecured()) NextAction=TEXT("Fasten the cooler.");
        else if (!bRigConnected) NextAction=TEXT("Connect the test rig.");
        else NextAction=TEXT("Start the benchmark.");
    }

    // An apartment first, with a working PC available from the first step.
    const bool MovingDay=Sim.Starter() && !Sim.BuildSpec().Buyer && !(ReadMail&1) && Sim.JobIndex()==0 &&
        Kit==EKit::Empty && !Sim.Equipment().Count() && !WaitingEquipment.Mask;
    const bool HomeArrival=MovingDay && !MoveInBits && !bArrivalAlert && !UsePC && !bPhoneOpen && Now-ArrivedAt<25.;
    if(MovingDay)
    {
        MailIcon=true;
        SenderName=TEXT("FIRST ORDER   /   ELI");
        NextAction=WalkKeys.Label(EKeys::E)+TEXT("  Use ")+(WalkDeskBedroom ? TEXT("bedroom PC") : TEXT("living room PC"))+
            TEXT("  /  1  Open Mail");
        if(HomeArrival && !FounderProfile.Keys)
        {
            SenderName=TEXT("CHERRY HILL FLATS  /  3B");
            NextAction=TEXT("Your keys are on the plant box.");
        }
    }
    // Keep all waiting parcels visible on a combined drop without covering
    // the player's hands with another instruction panel.
    if(!WaitingEquipment.Held && !bCartonOpen)
    {
        const bool DoorGear=ArrivedEquipment!=0;
        const bool DoorParts=Kit==EKit::Delivered;
        const bool DoorFood=Sim.GroceriesAtDoor();
        if(int(DoorGear)+int(DoorParts)+int(DoorFood)>1)
        {
            SenderName=TEXT("AT THE FRONT DOOR");
            NextAction=DoorGear ? (DoorParts ? (DoorFood ? TEXT("Gear / Parts / Groceries") : TEXT("Gear / Parts")) :
                TEXT("Gear / Groceries")) : TEXT("Parts / Groceries");
            MailIcon=false;
        }
    }
    // No synthetic E prompts. Keep instructions for the current object in
    // reach, including the second action for a full mug or a finished card.
    FString Advice53;
    const bool AtLift53=Lift && Dispatch==EDispatch::Bench;
    const bool AtPack53=Pack && Dispatch==EDispatch::Carrying;
    if(NormalRoute && (AtLift53 || AtPack53) && HasPrompt && !Sim.IsRunning() && !UsePC && !bPhoneOpen)
    {
        const auto Sale53=Runs37.Shipment53(Sim);
        if(Sale53.Stars)
        {
            Status=FString::Printf(TEXT("$%d pickup   /   $%d net   /   %s %d/5 est.   /   %s"),
                Sale53.Pickup,Sale53.Net(),*WalkerBuyer,Sale53.Stars,
                Sale53.Certified ? TEXT("Certified") : TEXT("No stability award"));
            if(AtLift53) Status=WalkKeys.Label(EKeys::R)+TEXT(" Revise   /   ")+Status;
            if(Edited40) Advice53=TEXT("Last test shown. Run Relay again to use your new settings.");
            else if(Sale53.Stars<5)
            {
                Advice53=AtPack53 ? TEXT("Back at the mat   /   ") : TEXT("");
                Advice53+=UTF8_TO_TCHAR(Sale53.Advice);
            }
            if(Sim.BuildSpec().Buyer==1 && Sale53.Turn)
                Status+=FString::Printf(TEXT("   /   %d of %d FPS"),Sale53.Turn,Sim.TurnGoal41(Sim.JobIndex()));
        }
    }
    const bool Context=!BoxChanged && !Status.IsEmpty() && (!NormalRoute || bOnSofa || Break || Lift || (Pack && Dispatch==EDispatch::Carrying) || ShowPrinterHint ||
        ((UseBench || UseMonitor) && !Sim.IsRunning() && (NeedsReview40 || WalkGuide40==EGuide40::Score || WalkGuide40==EGuide40::Capacity)) ||
        (Kit==EKit::Delivered && Receiving && bCartonOpen));
    const bool ShowTip=bGuided36 && !bWalkHints && !bPhoneOpen && (ShowControlsTip || MovingDay);
    const bool FirstSteps40=ShowTip && MovingDay && !bOnSofa && !Break && !Court.Held() &&
        !IsCoopGuest() && !Kitchen.Carrying() && !Neighborhood.Carrying() && PizzaState!=3 &&
        SpinPlace!=1 && !bInspectWeather && !SlidingRail && Now-ArrivedAt<30.;
    const FString HintKey=ShowTip ? WalkKeys.Label(EKeys::X) : FString();
    const FString UseKey=HasPrompt ? (bOnSofa ? FString(TEXT("Esc")) : WalkKeys.Label(EKeys::E)) : FString();
    const float HintWidth=FMath::Max(22.f,12.f+10.f*HintKey.Len());
    const float UseWidth=FMath::Max(24.f,12.f+11.f*UseKey.Len());
    const FLinearColor KeyFill=Swatch(0x263336);
    const FLinearColor Backdrop=StudioInk.CopyWithNewOpacity(.92f);
    const auto HudMeasure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
    const auto HudTextWidth=[&](const FString& Content,float Height)
    {
        return float(HudMeasure->Measure(Content,TextFace(HudScale,Height)).X)/HudScale;
    };
    // Keep short tasks on their original plate. Split a long task once,
    // preferring the boundary between two complete key/action pairs.
    constexpr float TaskWidth=231.f, TaskSize=19.f, TaskLeading=23.f;
    FString TaskTail;
    if (HudTextWidth(NextAction,TaskSize)>TaskWidth)
    {
        int32 SplitAt=NextAction.Find(TEXT("  /  "));
        int32 Skip=5;
        if (SplitAt==INDEX_NONE)
        {
            Skip=1;
            const int32 Middle=NextAction.Len()/2;
            for (int32 I=1;I+1<NextAction.Len();++I)
                if (NextAction[I]==TEXT(' ') && (SplitAt==INDEX_NONE || FMath::Abs(I-Middle)<FMath::Abs(SplitAt-Middle)))
                    SplitAt=I;
        }
        if (SplitAt>0)
        {
            TaskTail=NextAction.Mid(SplitAt+Skip).TrimStart();
            NextAction=NextAction.Left(SplitAt).TrimEnd();
        }
    }
    const bool ShowObjective36=(bGuided36 && !bPhoneOpen) || bWalkHints;
    const float ObjH=ShowObjective36 ? 94.f+(TaskTail.IsEmpty()?0.f:TaskLeading) : 38.f;
    Card(12,10,288,ObjH,6);
    Plate(12,18,2.5f,ObjH-16.f,1.25f,StudioLime);
    if (ShowTip)
    {
        Card(HudW-121-HintWidth,HudH-48,109+HintWidth,36,6);
        Keycap(HudW-113-HintWidth,HudH-41,HintWidth,22);
    }
    if(FirstSteps40) Card(HudW-333,HudH-166,321,110,7);
    if (bWalkHints) Card(HudW-299,HudH-265,287,253,7);
    const float ActionY=HudH-56;
    constexpr float AllowedWidth=760.f;
    const float KeyArea=HasPrompt ? FMath::Min(AllowedWidth,30.f+UseWidth+HudTextWidth(Prompt,19.f)) : 0.f;
    // Detect dual-action Status prefix like "B Place TV / ..." to render a sculpted keycap!
    FString StatusKey, StatusRest=Status;
    if (Context && Status.Len()>2 && Status[1]==TEXT(' ') && FChar::IsUpper(Status[0]))
    {
        StatusKey=Status.Left(1);
        StatusRest=Status.Mid(2);
    }
    const float SKeyW=StatusKey.IsEmpty() ? 0.f : 22.f;
    const float InfoArea=Context ? FMath::Min(AllowedWidth,28.f+(StatusKey.IsEmpty() ? 0.f : SKeyW+8.f)+HudTextWidth(StatusRest,17.f)) : 0.f;
    const bool ShowAdvice53=Context && !Advice53.IsEmpty();
    const float AdviceW53=ShowAdvice53 ? FMath::Min(AllowedWidth,28.f+HudTextWidth(Advice53,17.f)) : 0.f;
    const float ActionWidth=FMath::Max(AdviceW53,FMath::Max(KeyArea,InfoArea));
    const float InfoY=HasPrompt ? ActionY-29.f : ActionY;
    if (ActionWidth>0)
    {
        const float ActionTop=Context ? InfoY-(ShowAdvice53 ? 43.f : 17.f) : ActionY-19;
        Card(HudCX-.5f*ActionWidth,ActionTop,ActionWidth,ActionY+19-ActionTop,7);
        if (!StatusKey.IsEmpty())
            Keycap(HudCX-InfoArea*.5f+14.f,InfoY-10.f,SKeyW,20.f);
        if (HasPrompt) Keycap(HudCX-KeyArea*.5f+8,ActionY-12,UseWidth,24);
    }
    if(!bPhoneOpen)
    {
        Plate(HudCX-3,HudCY-3,6,6,3,StudioInk.CopyWithNewOpacity(.76f));
        Plate(HudCX-1.8f,HudCY-1.8f,3.6f,3.6f,1.8f,StudioWhite);
    }
    const bool ShowNews=(MoveInBits&2) && RadioStation==4 && RadioVolume>0 && Local.X<80. && !bWalkHints && !bPhoneOpen;
    const double FirstAir47=Vectra::LateShift47::FirstAir(Sim.JulesApprovedAt47(),Vectra::StartMinute,Vectra::SecondsPerMinute);
    const double AirAge47=Vectra::LateShift47::LiveAge(Sim.ElapsedSeconds(),FirstAir47,Vectra::SecondsPerMinute);
    const bool ShowJules47=AirAge47>=0. && RadioStation==2 && (MoveInBits&2) && RadioVolume>0 && !bPhoneOpen &&
        !bAtGarage44 && (Home.TVChannel()==0 || Home.TVChannel()>3 || Vectra::MediaGain54(GetWorld())==0.f) &&
        Vectra::StudioMaster(TEXT("Report91"));
    if(ShowNews || ShowJules47)
    {
        Card(HudCX-303,14,606,34,7);
        Plate(HudCX-303,21,2.5f,20,1.25f,StudioLime);
    }
    HudFill.Flush(Canvas);
    if(ShowAdvice53)
        HudUI.Body(Advice53,HudCX,InfoY-26,17,Swatch(0xFFD284),.5f,AdviceW53-22);
    if(ShowJules47)
    {
        HudUI.Type(TEXT("JULES"),HudCX-290,31,15,StudioLime,600,0.f,101);
        const FString Tribute=AirAge47<2.7 ? FString(TEXT("It's Jules on Night Drive. Hear that?")) :
            AirAge47<5.6 ? FString(TEXT("That's our new editing rig, running flat out.")) :
            FString::Printf(TEXT("Thanks, %s, for our quiet studio!"),UTF8_TO_TCHAR(Sim.SaleIssuer(Sim.JulesJob47())));
        HudUI.Body(Tribute,HudCX-178,31,17,StudioWhite,0.f,467);
    }
    else if(ShowNews)
    {
        HudUI.Type(TEXT("CECIL NEWS"),HudCX-290,31,15,StudioLime,600,0.f,101);
        HudUI.Body(Home.NewsCaption(WalkTime),HudCX-178,31,17,StudioWhite,0.f,467);
    }

    HudUI.Type(TEXT("$")+FText::AsNumber(Sim.Cash()).ToString(),25,29,20,StudioWhite,500,0.f,111);
    HudUI.Type(WalkTime.CalendarDate().ToUpper(),144,29,15,StudioBody,600,0.f,86);
    HudUI.Type(WalkTime.ClockText(),287,29,15,StudioBody,600,1.f,51);
    if(ShowObjective36)
    {
    HudUI.Line(25,46,287,46,StudioRule);
    const auto Mark=[&](float X,float Y,float X1,float Y1)
    {
        HudUI.Line(X,Y,X1,Y1,StudioLime,1.5f);
    };
    if (MailIcon)
    {
        Mark(26,68,44,68); Mark(26,82,44,82);
        Mark(26,68,26,82); Mark(44,68,44,82);
        Mark(26,68,35,76); Mark(35,76,44,68);
    }
    else
    {
        Mark(26,70,35,65); Mark(35,65,44,70);
        Mark(26,70,35,75); Mark(35,75,44,70);
        Mark(26,70,26,80); Mark(44,70,44,80);
        Mark(26,80,35,85); Mark(35,85,44,80);
        Mark(35,75,35,85);
    }
    HudUI.Type(SenderName,56,62,15,StudioLime,600,0.f,231);
    HudUI.Body(NextAction,56,85,TaskSize,StudioWhite,0.f,TaskWidth);
    if (!TaskTail.IsEmpty()) HudUI.Body(TaskTail,56,85+TaskLeading,TaskSize,StudioWhite,0.f,TaskWidth);
    }
    if (Graphics.bShowFPS && MeasuredFPS>0) Vectra::DrawGameFPS(Canvas,MeasuredFPS);
    if (Context)
    {
        if (!StatusKey.IsEmpty())
        {
            const float SX0=HudCX-InfoArea*.5f+14.f;
            HudUI.Type(StatusKey,SX0+SKeyW*.5f,InfoY,13,StudioBody,700,.5f,SKeyW-4.f);
            HudUI.Body(StatusRest,SX0+SKeyW+8.f,InfoY,17,StudioBody,0.f,InfoArea-34.f-SKeyW);
        }
        else
            HudUI.Body(Status,HudCX,InfoY,17,StudioBody,.5f,InfoArea-22);
    }
    if (HasPrompt)
    {
        HudUI.Type(UseKey,HudCX-KeyArea*.5f+8+UseWidth*.5f,ActionY,17,StudioLime,700,.5f,UseWidth-6);
        HudUI.Body(Prompt,HudCX-KeyArea*.5f+17+UseWidth,ActionY,19,StudioWhite,0.f,KeyArea-26-UseWidth);
    }
    if (ShowTip)
    {
        HudUI.Type(HintKey,HudW-113-HintWidth*.5f,HudH-30,16,StudioLime,700,.5f,HintWidth-6);
        HudUI.Type(TEXT("ACTIONS"),HudW-103,HudH-30,16,StudioWhite,600);
    }
    if(FirstSteps40)
    {
        const float X=HudW-316;
        HudUI.Type(TEXT("APARTMENT 3B"),X,HudH-145,17,StudioLime,600);
        const FString Steps40=WalkKeys.Label(EKeys::W)+TEXT(" ")+WalkKeys.Label(EKeys::A)+TEXT(" ")+
            WalkKeys.Label(EKeys::S)+TEXT(" ")+WalkKeys.Label(EKeys::D);
        HudUI.Body(Steps40+TEXT("  Move     Mouse  Look"),X,HudH-119,19,StudioWhite,0,289);
        HudUI.Body(WalkKeys.Label(EKeys::E)+TEXT("  Use what you aim at"),X,HudH-95,18,StudioWhite,0,289);
        HudUI.Body(WalkKeys.Label(EKeys::X)+TEXT("   Phone, local jobs & more"),
            X,HudH-72,17,StudioMuted,0,289);
    }
    if (bWalkHints)
    {
        const auto Directions=[&](FKey A,FKey B,FKey C,FKey D)
        {
            return WalkKeys.Label(A)+TEXT(" ")+WalkKeys.Label(B)+TEXT(" ")+WalkKeys.Label(C)+TEXT(" ")+WalkKeys.Label(D);
        };
        const bool DefaultLook=WalkKeys.Key(EKeys::Up)==EKeys::Up && WalkKeys.Key(EKeys::Left)==EKeys::Left &&
            WalkKeys.Key(EKeys::Down)==EKeys::Down && WalkKeys.Key(EKeys::Right)==EKeys::Right;
        const FString WalkGuide[][2]={
            {Directions(EKeys::W,EKeys::A,EKeys::S,EKeys::D),TEXT("Move")},
            {DefaultLook ? FString(TEXT("Mouse / arrows")) : Directions(EKeys::Up,EKeys::Left,EKeys::Down,EKeys::Right),TEXT("Look")},
            {WalkKeys.Label(EKeys::LeftShift),TEXT("Move faster")},
            {WalkKeys.Label(EKeys::E),QuickSetup ? TEXT("Default spot") : TEXT("Interact")},
            {Court.Held() ? FString(TEXT("Page Up")) : WalkKeys.Label(BoxItem!=INDEX_NONE && !ChooseSpot ? EKeys::R : EKeys::B),
                Court.Held() ? TEXT("Next game") : ChooseSpot ? TEXT("Position") : BoxItem!=INDEX_NONE ? TEXT("Return box") :
                ShowPrinterHint ? TEXT("Move printer") : TEXT("Build")},
            {WalkKeys.Label(EKeys::X),TEXT("Actions")},
            {WalkKeys.Label(EKeys::LeftMouseButton),Court.Held() ? TEXT("Shoot") : TEXT("Select")},
            {TEXT("Esc"),TEXT("Back / pause")},
            {WalkKeys.Label(EKeys::H),TEXT("Hide controls")}
        };
        for (int32 BindingIndex=0;BindingIndex<UE_ARRAY_COUNT(WalkGuide);++BindingIndex)
        {
            const float BindingY=HudH-242+26.f*BindingIndex;
            HudUI.Type(WalkGuide[BindingIndex][0],HudW-152,BindingY,16,StudioLime,600,1.f,137);
            HudUI.Body(WalkGuide[BindingIndex][1],HudW-134,BindingY,17,StudioWhite,0.f,113);
        }
    }
#include "PhoneView.inl"
};
