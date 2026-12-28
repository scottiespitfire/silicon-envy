// 3B community board. A modal owns input until it closes. The simulation
// keeps running so a courier can still finish a visit and the player can
// leave at any point in a diagnostic without losing a purchased card.
void AVectraLab::CloseBoard48()
{
    if(!bJobMessage54) Hush54();
    auto& L=Block48;
    if(L.Peek)
    {
        ViewCamera->GetCameraComponent()->SetFieldOfView(float(L.PriorFov));
        PlayerOwner->SetViewTarget(Walker);
    }
    L.Peek=false; L.Page=-1; L.ReviewAt=-1.; L.DragPart50=-1; L.Notice.Reset();
    if(!bSettings && !bTitle && Walker && View==EView::Walk)
    {
        Walker->SetWalking(!bOnSofa);
        PlayerOwner->bShowMouseCursor=false;
        PlayerOwner->SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
    }
}

bool AVectraLab::LocalBoard48()
{
    using namespace VectraUI;
    using FSide=Vectra::FLiving48;
    auto& L=Block48;
    auto& W=Living48;
    const auto& Sim=Mode->Simulation;
    const auto Hit48=[&](const FKey& K){return PlayerOwner->WasInputKeyJustPressed(K);};
    const bool Busy=bTitle || bSettings || bEntry36 || bSaveFailed || bAtGarage44 || CompanyVisit || !Walker ||
        ReturnJob45!=INDEX_NONE || View!=EView::Walk || bPhoneOpen || Home.Decorating() || Entertainment.CameraActive ||
        Entertainment.Console.IsOpen() || OpenMovingBox!=INDEX_NONE || BreakStarted>=0. || KeyPickupAt>=0. ||
        SlidingRail || bInspectWeather || Home.Installing() || bOnSofa;
    if(L.Page<0 && !L.Peek)
    {
        if(Busy || (!QuickJobs49 && !Hit48(Walker->Bindings.Key(EKeys::N)))) return false;
        L.Page=W.Stage ? 1 : 0; L.Focus=0; L.DragPart50=-1;
        Walker->SetWalking(false);
        PlayerOwner->bShowMouseCursor=true;
        FInputModeGameAndUI Input;
        Input.SetHideCursorDuringCapture(false);
        Input.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
        PlayerOwner->SetInputMode(Input);
        Cue(Vectra::UiOpen);
    }
    else if(Busy || Hit48(EKeys::Escape) || Hit48(EKeys::F10) || Hit48(Walker->Bindings.Key(EKeys::N)) ||
        (L.Peek && Hit48(Walker->Bindings.Key(EKeys::V))) || (!bAutomated && !FSlateApplication::Get().IsActive()))
    {
        if(L.Peek && !Busy && !bMuted && (bAutomated || FSlateApplication::Get().IsActive()))
            Vectra::PlayFixture(GetWorld(),TEXT("Switch"),Office->GetActorLocation()+FVector(-220.,-225.,154.),.058f,.82f);
        CloseBoard48(); return !Busy;
    }
    const float Scale48=FMath::Min(Canvas->SizeX/1600.f,Canvas->SizeY/900.f);
    const float Left48=(Canvas->SizeX-1600.f*Scale48)*.5f,Top48=(Canvas->SizeY-900.f*Scale48)*.5f;
    const FStudioUI UI48(Canvas,Left48,Top48,Scale48);
    const auto Time=Vectra::WorldTime(Sim.ElapsedSeconds());
    if(L.Peek)
    {
        UI48.Rect(489,810,622,47,StudioInk.CopyWithNewOpacity(.93f));
        UI48.Type(TEXT("3B     /     LANDING                       Esc     Return"),800,834,18,StudioWhite,600,.5f);
        return true;
    }
    const FVector Eye=Walker->EyeLocation()-Office->GetActorLocation();
    const FVector Bay=Home.BayPose();
    const bool NearDoor=FVector::Dist2D(Eye,{-220.,-209.,0.})<183. && Eye.Y< -36.;
    const bool NearBench=Walker->bHasBench && FVector::Dist2D(Eye,Bay)<203. && (Eye.Y>220.)==(Bay.Y>220.);
    const bool FreeHands=!WaitingEquipment.Held && !Kitchen.Carrying() && !Neighborhood.Carrying() && !Court.Held() &&
        !bCartonOpen && SpinPlace!=1 && PizzaState!=3 && Sim.Kit()!=Vectra::EKit::Carried &&
        Sim.Dispatch()!=Vectra::EDispatch::Carrying && Sim.Dispatch()!=Vectra::EDispatch::Labelled &&
        Sim.Dispatch()!=Vectra::EDispatch::LabelInHand;
    float MX=0.f,MY=0.f;
    const bool Pointer50=bAutomated && bTestPointer;
    const bool Mouse=Pointer50 || PlayerOwner->GetMousePosition(MX,MY);
    MX=Pointer50 ? float(TestPointer.X) : (MX-Left48)/Scale48;
    MY=Pointer50 ? float(TestPointer.Y) : (MY-Top48)/Scale48;
    const bool Click=Mouse && (Pointer50 ? bTestPress : Hit48(EKeys::LeftMouseButton));
    if(Pointer50) bTestPress=false;
    const auto Hot=[&](float X,float Y,float Width,float Height)
    {return Mouse && MX>=X && MY>=Y && MX<X+Width && MY<Y+Height;};
    const auto& Ink48=StudioInk;
    UI48.Rect(181,100,1238,700,Ink48.CopyWithNewOpacity(.98f));
    UI48.Rect(181,100,5,700,StudioLime);
    UI48.Type(TEXT("CHERRY HILL    /    3B"),220,146,23,StudioLime,700);
    UI48.Type(Time.CalendarDate()+TEXT("     ")+Time.ClockText(),609,147,19,StudioMuted,500);
    UI48.Type(TEXT("SIDE WORK     $")+FString::FromInt(W.Wallet()),1191,146,22,StudioWhite,600,1.f);
    UI48.Type(TEXT("Esc    Close"),1375,146,19,StudioBody,500,1.f);
    if(Click && Hot(1223,109,175,69)) {CloseBoard48();return true;}
    UI48.Rect(218,186,1159,1,StudioRule);
    int NextPage=L.Page;
    if(Hit48(EKeys::Left)) NextPage=(NextPage+5)%6;
    if(Hit48(EKeys::Right) || Hit48(EKeys::Tab)) NextPage=(NextPage+1)%6;
    static const TCHAR* Pages[]={TEXT("Exchange"),TEXT("Service bay"),TEXT("Showcase"),TEXT("Apartment"),TEXT("Neighbors"),TEXT("Collection")};
    for(int I=0;I<6;++I)
    {
        const float Y=210.f+I*61.f;
        const bool Over=Hot(217,Y,250,55);
        if(Click && Over) NextPage=I;
        if(Over || NextPage==I) UI48.Rect(217,Y,250,55,NextPage==I ? StudioLime : StudioRule);
        UI48.Type(Pages[I],240,Y+27,22,NextPage==I ? StudioInk : StudioBody,600);
    }
    if(NextPage!=L.Page)
    {
        if(!bJobMessage54) Hush54();
        L.Page=NextPage; L.Focus=0; L.Notice.Reset(); L.ReviewAt=-1.; L.DragPart50=-1;
    }
    UI48.Type(TEXT("LOCAL HISTORY"),220,607,16,StudioMuted,600);
    UI48.Type(FString::Printf(TEXT("%d sold    /    %d repaired"),W.Sold,W.Repairs),220,643,18,StudioWhite,500);
    UI48.Type(FString::Printf(TEXT("%d salvaged    /    %d %s"),W.Stripped,W.Wins,W.Wins==1 ? TEXT("win") : TEXT("wins")),220,675,18,StudioWhite,500);
    UI48.Type(TEXT("Separate from company cash"),220,713,16,StudioMuted,400,0.f,252);
    UI48.Rect(492,211,1,507,StudioRule);
    const auto Header=[&](const FString& Title,const FString& Line,const FString& Sub)
    {
        UI48.Type(Title,531,241,33,StudioWhite,600,0.f,835);
        UI48.Type(Line,531,298,21,StudioBody,500,0.f,834);
        UI48.Type(Sub,531,335,19,StudioMuted,400,0.f,834);
    };
    int Rows=0,Choice=-1;
    const FKey Digits[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four};
    const auto Row=[&](const FString& Title,const FString& Detail,bool Enabled=true)
    {
        const int I=Rows++;
        const float Y=379.f+I*82.f;
        const bool Over=Hot(529,Y,839,73);
        UI48.Rect(529,Y,839,73,(Over || L.Focus==I) && Enabled ? StudioRule : StudioPanel);
        UI48.Type(FString::FromInt(I+1),560,Y+37,18,Enabled ? StudioLime : StudioMuted,600,.5f);
        UI48.Type(Title,593,Y+37,22,Enabled ? StudioWhite : StudioMuted,600,0.f,442);
        UI48.Type(Detail,1344,Y+37,18,Enabled ? StudioLime : StudioMuted,500,1.f,294);
        if(Enabled && ((Click && Over) || Hit48(Digits[I]) || (I==L.Focus && Hit48(EKeys::Enter)))) Choice=I;
    };
    const auto Saved=[&](const FString& Message)
    {
        L.Notice=Message; L.Focus=0;
        if(ActiveSlot>=0 && !SaveProgress(true))
        {
            L.Notice=TEXT("Save failed. Retry in the pause menu.");
            Cue(Vectra::CraftRework);
            return false;
        }
        return true;
    };
    const TCHAR* Clients[]={TEXT("June   /   Apt. 3A"),TEXT("Drew   /   Apt. 3C"),TEXT("Luis   /   Cherry Hill Photo")};
    const TCHAR* Names[]={TEXT("Juniper 4 GB"),TEXT("Pine 6 GB"),TEXT("Falcon 8 GB")};
    const TCHAR* Requests[]={TEXT("I record at home. Can you quiet the fan before my next session?"),
        TEXT("My tournament rig drops frames late in a match. I need it steady."),
        TEXT("The studio has 600 wedding photos to export. Can you speed up the queue?")};
    const TCHAR* Repeat[]={TEXT("The podcast sounds much cleaner. Could you tune my second rig?"),
        TEXT("We made the finals on your last fix. My teammate needs a hand."),
        TEXT("Those prints shipped on time. Can you fit me in again?")};
    const TCHAR* Profiles[]={TEXT("Stock settings"),TEXT("Quiet fan curve"),TEXT("Sustained load"),TEXT("Batch throughput")};
    const TCHAR* Parts[]={TEXT("Cooler and fan"),TEXT("Memory bank B"),TEXT("Power stage")};
    const int Wanted50=FSide::Shortage(Time.Day);
    const TCHAR* Rivals[]={TEXT("Northline Systems"),TEXT("Alder Thermal"),TEXT("Portico Compute"),TEXT("Lantern Micro")};
    const int Person=W.Client();
    const auto Client=Clients[Person];
    const TCHAR* First54[]={TEXT("JuneAsk"),TEXT("DrewAsk"),TEXT("LuisAsk")};
    const TCHAR* Repeat54[]={TEXT("JuneBack"),TEXT("DrewBack"),TEXT("LuisBack")};
    const TCHAR* Paid54[]={TEXT("JunePaid"),TEXT("DrewPaid"),TEXT("LuisPaid")};
    const auto Request=W.Visits(Person) ? Repeat[Person] : Requests[Person];
    const bool Installed49=Walker->bHasBench && !WaitingEquipment.Has(Vectra::EquipBench);
    if(L.Page==0)
    {
        const bool Available=!W.Stage && Installed49;
        Header(W.Stage ? TEXT("One job in progress") : TEXT("Local listings"),
            W.Stage ? TEXT("Finish the current card in Service bay or cancel an unopened order.") :
            !Installed49 ? TEXT("Install the workbench from Workshop before taking local jobs.") :
            FString::Printf(TEXT("High demand today    /    %s. Replacement parts come out of the resale bid."),Parts[Wanted50]),
            Available ? (W.Repairs>=3 ? TEXT("Your $10 discount is included. The parts quote locks at purchase. Bids change daily.") :
                TEXT("Three neighbor repairs unlock $10 off. You can start the fourth listing for free.")) :
                TEXT("You can still browse the market and meet the neighbors."));
        const int Offset=(Time.Day-1+W.Sold+W.Stripped)%3;
        for(int I=0;I<3;++I)
        {
            const int Pick=1+(I+Offset)%3;
            const int Price=W.BuyPrice(Pick,Time.Day);
            const int Bid=FSide::Offer(Pick,Time.Day);
            Row(Names[Pick-1],FString::Printf(TEXT("Buy $%d    /    Bid $%d"),Price,Bid),Available && W.Wallet()>=Price);
        }
        Row(Client,FString::Printf(TEXT("Repair    /    $%d + bonus"),W.ServiceQuote()),Available);
        if(Choice>=0 && W.Start(Choice==3 ? 4 : 1+(Choice+Offset)%3,Time.Day,Installed49))
        {
            L.Page=1;
            if(Saved(TEXT("Your teal sleeve is on the mat. Walk to 3B and open the door to collect it.")))
            {
                if(!bMuted) Vectra::PlayDelivery(GetWorld(),Office.Get());
                if(Choice==3) JobMessage54(W.Visits(Person) ? Repeat54[Person] : First54[Person],.78f);
            }
        }
    }
    else if(L.Page==1)
    {
        if(!W.Stage)
        {
            Header(TEXT("Service rack available"),TEXT("One job at a time. Your company bench stays available."),
                TEXT("A neighbor pays on return. Salvage is available only on cards you own."));
            Row(TEXT("Find a card"),TEXT("Exchange"));
            if(Choice==0) { L.Page=0; L.Notice.Reset(); }
        }
        else
        {
            const bool Door=W.Stage==FSide::Landing || W.Stage==FSide::Return;
            const bool Ready=FreeHands && (Door ? NearDoor && L.Accessible() : NearBench);
            const TCHAR* Steps[]={TEXT(""),TEXT("Your order is on the mat outside 3B."),TEXT("The seal is intact. Inspect the board under the cooler."),
                TEXT("The cooler is off. Run a cold-start diagnostic."),TEXT(""),TEXT("Replacement seated. Choose a load test before refitting."),
                TEXT("Load test passed. All three checks are stable."),TEXT("Signed off. Hand the card back at the front door."),
                TEXT("Choose one working assembly to recover. The rest goes to recycling.")};
            const TCHAR* Clues[]={TEXT("Fan 0 RPM     /     Bank B 0 errors     /     Rail 12.0 V"),
                TEXT("Fan 1480 RPM     /     Bank B 9 errors     /     Rail 12.0 V"),
                TEXT("Fan 1480 RPM     /     Bank B 0 errors     /     Rail 8.4 V")};
            const bool Customer=W.Lot==4;
            FString Instructions=W.Stage==FSide::Tested ? Clues[W.Fault()] : Steps[W.Stage];
            if(Customer && (W.Stage==FSide::Intake || W.Stage==FSide::Landing)) Instructions=Request;
            if(W.Stage==FSide::Fixed)
                Instructions=W.Preference() ? FString::Printf(TEXT("%s wants %s. Matching adds $15."),Customer ? TEXT("Your neighbor") : TEXT("The buyer"),Profiles[W.Preference()]) :
                    FString(TEXT("The buyer wants stock settings. A custom tune costs more than its bonus."));
            if(W.Stage==FSide::Salvage && W.Technique)
                Instructions=TEXT("Confirm salvage. You will recycle this card and recover one working part.");
            FString Hint=Customer ? TEXT("Customer supplies the parts. Verify the repair and return the original card.") :
                FString::Printf(TEXT("Paid $%d    /    Current bid $%d    /    Bids refresh at midnight."),W.BuyPrice(W.Lot,W.DealDay),W.Resale(Time.Day));
            if(W.Stage==FSide::Tested)
                Hint=Customer ? TEXT("Drag a part to its socket or press 1-3. The owner covers the replacement.") :
                    FString::Printf(TEXT("Drag to fit or press 1-3. Parts come out of today's $%d bid. Paid $%d."),W.Resale(Time.Day),W.BuyPrice(W.Lot,W.DealDay));
            if(W.Stage==FSide::Salvage)
                Hint=FString::Printf(TEXT("In demand today    /    %s. Whole card $%d less $%d for repair."),Parts[Wanted50],W.Resale(Time.Day),W.RepairCost(W.Fault()));
            if(!Customer && (W.Stage==FSide::Fixed || W.Stage==FSide::Verified))
            {
                const int Margin50=W.Resale(Time.Day)-W.BuyPrice(W.Lot,W.DealDay)-FSide::ProfileCost(W.Technique);
                Hint=FString::Printf(TEXT("Bid $%d + profile $%d - part $%d = $%d due   /   %s $%d after costs"),
                    W.Bid(Time.Day),W.Premium(W.Technique),W.Invoice(),W.Resale(Time.Day),
                    Margin50<0 ? TEXT("Loss") : TEXT("Profit"),FMath::Abs(Margin50));
            }
            if(!FreeHands) Hint=TEXT("Set down what you are holding first.");
            else if(!Ready) Hint=Door ? TEXT("Stand at the front door and open it before handling the sleeve.") :
                TEXT("Stand beside your installed workbench and reopen Local jobs.");
            Header(Customer ? FString(Client) : FString(Names[W.Lot-1]),Instructions,Hint);
            if(!Ready || W.Stage!=FSide::Tested) L.DragPart50=-1;
            switch(W.Stage)
            {
                case FSide::Landing:
                    Row(TEXT("Take the teal sleeve"),TEXT("Move to service rack"),Ready);
                    Row(TEXT("Cancel unopened job"),Customer ? TEXT("Decline request") : TEXT("Full refund"));
                    break;
                case FSide::Intake:
                    Row(TEXT("Remove shroud and cooler"),TEXT("Inspect board"),Ready);
                    Row(TEXT("Cancel unopened job"),Customer ? TEXT("Decline request") : TEXT("Full refund"));
                    break;
                case FSide::Open: Row(TEXT("Run cold-start test"),TEXT("Three checks"),Ready); break;
                case FSide::Tested:
                {
#include "LocalSockets50.inl"
                    if(!Customer) Row(TEXT("Compare salvage bids"),TEXT("Sell or keep one part"),Ready);
                    break;
                }
                case FSide::Salvage:
                    if(W.Technique)
                    {
                        const int Part=W.Technique-1;
                        Row(FString(TEXT("Sell ")) + Parts[Part],FString::Printf(TEXT("Collect $%d today"),W.SalvageValue(Part,Time.Day)),Ready);
                        Row(FString(TEXT("Keep ")) + Parts[Part],FString::Printf(TEXT("%d/9   /   Up to $%d later"),W.Spares(Part),FSide::Credit(Part)),
                            Ready && W.Spares(Part)<9);
                        Row(TEXT("Back to bids"),TEXT("Keep card"),Ready);
                        break;
                    }
                    for(int I=0;I<3;++I)
                        Row(Parts[I],I==W.Fault() ? FString(TEXT("Failed test")) :
                            FString::Printf(TEXT("Sell $%d  /  Keep up to $%d"),W.SalvageValue(I,Time.Day),FSide::Credit(I)),Ready && I!=W.Fault());
                    Row(TEXT("Keep the card"),TEXT("Back to repair"),Ready);
                    break;
                case FSide::Fixed:
                    Row(TEXT("Refit and test at stock settings"),TEXT("No charge"),Ready);
                    for(int I=1;I<=3;++I)
                        Row(Profiles[I],FString::Printf(TEXT("Cost $6    /    Bonus $%d"),W.Premium(I)),Ready && W.Wallet()>=6);
                    break;
                case FSide::Verified:
                    Row(Customer ? TEXT("Seal for return") : TEXT("Sell refurbished card"),
                        Customer ? FString::Printf(TEXT("$%d due on return"),W.ReturnFee()) :
                            FString::Printf(TEXT("Accept bid    +$%d"),W.Resale(Time.Day)),Ready);
                    break;
                case FSide::Return: Row(TEXT("Return to owner"),FString::Printf(TEXT("+$%d"),W.ReturnFee()),Ready); break;
            }
            if(Choice>=0)
            {
                L.DragPart50=-1;
                const int Before=W.Wallet(),FromStage=W.Stage,Recovered=W.Technique-1;
                const bool StorePart=W.Stage==FSide::Salvage && W.Technique && Choice==1;
                const bool Cancel=Choice==1 && (W.Stage==FSide::Landing || W.Stage==FSide::Intake);
                if(Cancel ? W.Cancel() : Door ? W.HandleDoor() : W.Bench(Choice,Time.Day))
                {
                    FString Result48;
                    if(Cancel) Result48=Customer ? TEXT("Request declined. No charge.") : TEXT("Returned unopened. Purchase refunded.");
                    else if(StorePart) Result48=TEXT("Stored. The next match saves a replacement fee or earns a neighbor credit.");
                    else if(W.Stage==FSide::Fixed && W.Wallet()>Before)
                        Result48=FString::Printf(TEXT("Spare fitted. The supplier credited $%d."),W.Wallet()-Before);
                    else if(W.Stage==FSide::Free && Customer)
                        Result48=FString::Printf(TEXT("%s paid $%d. Trust is now %d."),Client,W.Wallet()-Before,W.Trust[Person]);
                    else if(W.Stage==FSide::Free) Result48=FString::Printf(TEXT("Complete. $%d added to your side work balance."),W.Wallet()-Before);
                    else if(W.Stage==FSide::Fixed) Result48=W.Invoice() ?
                        FString::Printf(TEXT("Part seated. Supplier takes $%d only when you sell."),W.Invoice()) :
                        FString(TEXT("Part seated. No replacement fee."));
                    else if(W.Stage==FSide::Tested) Result48=TEXT("Healthy readings    /    Fan spinning    /    No memory errors    /    12 V rail");
                    else if(W.Stage==FSide::Salvage) Result48=TEXT("Keeping a part pays nothing now. Only the next matching repair uses it.");
                    else Result48=W.Stage==FSide::Intake ? TEXT("Card received. Head to the bench.") : TEXT("Progress saved.");

                    // One gesture per change. Previewing or backing out of salvage never touches the card.
                    const bool Committed54=Saved(Result48);
                    if(Committed54 && Cancel && bJobMessage54) Hush54();
                    if(Committed54 && Customer && !Cancel && W.Stage==FSide::Free) JobMessage54(Paid54[Person],.47f);
                    if(Committed54 && !bMuted)
                    {
                        if(Cancel) Cue(Vectra::UiBack);
                        else if(StorePart) Vectra::PlayUnpack(GetWorld(),Recovered==0 ? 4 : Recovered==1 ? 2 : 1,true);
                        else if(W.Stage==FSide::Free) Cue(Customer ? Vectra::CraftPaid : Vectra::UiSale);
                        else if(W.Stage==FSide::Intake) Vectra::PlayUnpack(GetWorld(),2,false);
                        else if(W.Stage==FSide::Open) Vectra::PlayAssembly(GetWorld(),3,true);
                        else if(FromStage==FSide::Open)
                            Vectra::PlayFixture(GetWorld(),TEXT("Switch"),Office->GetActorLocation()+FVector(Bay.X,Bay.Y,103.),.28f);
                        else if(W.Stage==FSide::Fixed) Vectra::PlayAssembly(GetWorld(),Choice==0 ? 4 : Choice==1 ? 2 : 1,false);
                        else if(W.Stage==FSide::Verified) Cue(Vectra::CraftPass);
                        else if(W.Stage==FSide::Return) Vectra::PlaySeal(GetWorld());
                    }
                }
                else
                {
                    L.Notice=TEXT("That component passed. Check the failed reading before replacing anything.");
                    Cue(Vectra::CraftRework);
                }
            }
        }
    }
    else if(L.Page==2)
    {
        const int Job=W.Piece ? W.Piece-1 : Sim.ApprovedCount()-1;
        if(Job<0) Header(TEXT("Cherry Hill Hardware Show"),TEXT("Your first approved card unlocks the daily challenge and a local review."),
            TEXT("Every edition uses its own saved Relay score."));
        else
        {
            const auto Card=Sim.ApprovalFor47(Job);
            const int Target=Vectra::RequiredScoreFor(Sim.JobBoard(Job));
            const int Fans49=Sim.Foundry().Fans(Job);
            const int Rival=FSide::Rival(Target,Time.Day,Card.GB,Fans49);
            const int Sponsor49=FSide::Sponsor(Time.Day);
            const bool Entered=W.LastEvent==Time.Day;
            const TCHAR* Trial[]={TEXT("Open Relay"),TEXT("Dual fan    /    4% allowance"),TEXT("8 GB or more    /    4% allowance"),TEXT("Single fan    /    5% allowance")};
            const TCHAR* Show[]={TEXT("Spring launch"),TEXT("Summer silicon fair"),TEXT("Autumn trade show"),TEXT("Winter invitational")};
            Header(Show[Time.Season],FString::Printf(TEXT("%s    /    %s    /    %d GB    /    %d fan%s    /    Relay %d"),
                UTF8_TO_TCHAR(Card.Seller),UTF8_TO_TCHAR(Card.Model),Card.GB,Fans49,Fans49==1 ? TEXT("") : TEXT("s"),Card.Score),
                FString::Printf(TEXT("%s    /    %s    /    Beat or tie %d"),Rivals[Sponsor49],Trial[Sponsor49],Rival));
            const double Age=GetWorld()->GetTimeSeconds()-L.ReviewAt;
            if(L.ReviewAt>=0. && Age<15.)
            {
                UI48.Rect(529,375,839,263,StudioPanel);
                if(auto* Pic=CustomerSnapshot(Vectra::Keepsake39::Photo(Sim,Job)); Pic && Pic->GetResource())
                {
                    FCanvasTileItem Tile(FVector2D(Left48+546*Scale48,Top48+400*Scale48),Pic->GetResource(),
                        FVector2D(365*Scale48,205*Scale48),FVector2D(0.,0.),FVector2D(1.,1.),FLinearColor::White);
                    Tile.BlendMode=SE_BLEND_Opaque;
                    Canvas->DrawItem(Tile);
                }
                UI48.Type(TEXT("BENCH NOTES    /    TECH REVIEW"),938,413,16,StudioLime,600);
                UI48.Type(Age<5. ? TEXT("In the customer's rig") : Age<10. ? TEXT("Relay under load") : TEXT("The verdict"),938,460,24,StudioWhite);
                const FString Transcript=Age<5. ? FString::Printf(TEXT("%d GB on this edition. %d fan%s."),Card.GB,Sim.Foundry().Fans(Job),Sim.Foundry().Fans(Job)==1 ? TEXT("") : TEXT("s")) :
                    Age<10. ? FString::Printf(TEXT("%d points against %d required."),Card.Score,Target) :
                    Card.Score>=Rival ? TEXT("It can beat today's field.") : TEXT("Stable, but the rival is quicker.");
                UI48.Type(Transcript,938,504,18,StudioBody,500,0.f,407);
                UI48.Rect(938,547,392,9,StudioRule);
                UI48.Rect(938,547,392*FMath::Clamp(float(Card.Score)/(Target*1.25f),0.f,1.f),9,StudioLime);
                UI48.Rect(529,638,839*float(Age/15.),3,StudioLime);
                UI48.Type(TEXT("Enter    End review"),529,682,18,StudioMuted);
                if(Hit48(EKeys::Enter) || Click) L.ReviewAt=-1.;
                else
                {
                    // Follow the visible cut. No timers to leak into a closed board or a different page.
                    const int Chapter48=Age<5. ? 0 : Age<10. ? 1 : 2;
                    if(L.ReviewChapter!=Chapter48)
                    {
                        L.ReviewChapter=Chapter48;
                        if(Chapter48==0)
                        {
                            if(!bMuted) Vectra::PlayFixture(GetWorld(),TEXT("ShutterB"),Walker->EyeLocation(),.14f);
                        }
                        else Cue(Chapter48==1 ? Vectra::UiInstrument : Vectra::UiCompare);
                    }
                }
            }
            else
            {
                Row(TEXT("Enter daily benchmark"),Entered ? FString(TEXT("Entered today")) :
                    FString::Printf(TEXT("Free entry    /    Win $%d"),W.Prize(Time.Day)),!Entered);
                Row(TEXT("Play Bench Notes"),TEXT("15 s   /   Captioned"));
                Row(TEXT("Choose another edition"),TEXT("Collection"),Sim.ApprovedCount()>1);
                Row(TEXT("Season trophies"),(W.Trophies&(1<<Time.Season)) ? TEXT("On the shelf") : TEXT("First win    /    $20 included"));
                if(Choice==0 && W.Enter(Card.Score,Target,Time.Day,Card.GB,Fans49))
                {
                    if(Saved(W.LastPrize ? FString::Printf(TEXT("First place against %s. You earned $%d."),Rivals[Sponsor49],W.LastPrize) :
                        FString::Printf(TEXT("%s won this round. Try another card tomorrow."),Rivals[Sponsor49])))
                        Cue(W.LastPrize ? Vectra::UiReview : Vectra::UiMiss);
                }
                else if(Choice==1) {L.ReviewAt=GetWorld()->GetTimeSeconds(); L.ReviewChapter=-1; L.Notice.Reset();}
                else if(Choice==2 || Choice==3) {L.Page=5; L.Notice.Reset(); L.Focus=0;}
            }
        }
    }
    else if(L.Page==3)
    {
        Header(TEXT("Fit out 3B"),TEXT("Spend earnings on the room. Store and reinstall anything you own for free."),
            FString::Printf(TEXT("Neighborhood trust %d    /    Help neighbors to unlock local commissions."),W.Reputation()));
        const TCHAR* Names48[]={TEXT("Battery backup"),TEXT("Warm bench task light"),TEXT("Coffee shelf and bean tins"),TEXT("Woven wall hanging")};
        for(int I=0;I<4;++I)
        {
            const int Bit=1<<I;
            const bool Locked=!(W.Owned&Bit) && W.Reputation()<FSide::RequiredTrust(Bit);
            Row(Names48[I],(W.Owned&Bit) ? ((W.Style()&Bit) ? TEXT("Store") : TEXT("Install")) :
                Locked ? FString::Printf(TEXT("Trust %d needed    /    $%d"),FSide::RequiredTrust(Bit),FSide::Cost(Bit)) :
                FString::Printf(TEXT("Buy   $%d"),FSide::Cost(Bit)),!Locked && ((W.Owned&Bit) || W.Wallet()>=FSide::Cost(Bit)));
        }
        if(Choice>=0 && W.Furnish(1<<Choice))
        {
            const bool Placed48=(W.Style()&(1<<Choice))!=0;
            if(Saved(Placed48 ? TEXT("Installed in 3B.") : TEXT("Stored. You can reinstall it here.")) && !bMuted)
            {
                // Match the mounts in FApartment48::Exhibit. Preview and save restoration stay silent.
                const FVector Sites48[]={{56.,479.,102.},{55.,423.,209.},{-91.,207.,138.},{56.,348.,207.}};
                const TCHAR* Sounds48[]={TEXT("Latch"),TEXT("Switch"),TEXT("WoodSettle1"),TEXT("Fabric")};
                constexpr float Gains48[]={.19f,.26f,.18f,.14f};
                Vectra::PlayFixture(GetWorld(),Sounds48[Choice],Office->GetActorLocation()+Sites48[Choice],
                    Gains48[Choice],Placed48 ? 1.f : .88f);
            }
        }
    }
    else if(L.Page==4)
    {
        const int Contact=L.Focus%3;
        const TCHAR* Trade[]={TEXT("Podcast producer   /   Quiet fan curve"),TEXT("League captain   /   Sustained load"),TEXT("Photographer   /   Batch throughput")};
        Header(Clients[Contact],W.Visits(Contact) ? Repeat[Contact] : Requests[Contact],FString(Trade[Contact])+TEXT("    /    Select a name to listen"));
        for(int I=0;I<3;++I)
        {
            const TCHAR* Bond=W.Trust[I]>=4 ? TEXT("Friend") : W.Trust[I]>=2 ? TEXT("Regular") : W.Trust[I] ? TEXT("Returning") : TEXT("New");
            Row(Clients[I],FString::Printf(TEXT("%s    /    %d %s    /    Trust %d"),Bond,W.Visits(I),W.Visits(I)==1 ? TEXT("job") : TEXT("jobs"),W.Trust[I]));
        }
        Row(TEXT("Next request"),Client);
        if(Choice==3) { L.Page=W.Stage ? 1 : 0; L.Focus=0; L.Notice.Reset(); }
        else if(Choice>=0)
        {
            L.Focus=Choice;
            Speak54(W.Visits(Choice) ? Repeat54[Choice] : First54[Choice]);
            L.Notice=TEXT("A completed repair builds trust. A matching profile earns extra trust and raises future fees.");
        }
    }
    else
    {
        const int Approved=Sim.ApprovedCount();
        FString Cups;
        const TCHAR* CupNames[]={TEXT("Spring"),TEXT("Summer"),TEXT("Autumn"),TEXT("Winter")};
        for(int I=0;I<4;++I)
            if(W.Trophies&(1<<I)) { if(!Cups.IsEmpty()) Cups+=TEXT("   /   "); Cups+=CupNames[I]; }
        const int SeasonWins49=W.LastEvent && (W.LastEvent-1)/28==(Time.Day-1)/28 ? W.SeasonWins : 0;
        Header(TEXT("Workshop collection"),W.Piece ? Vectra::Keepsake39::Model(Sim,W.Piece-1) + TEXT("    /    Customer photograph and display replica") :
            TEXT("First work order    /    Choose a customer edition after approval."),
            W.LastRival ? FString::Printf(TEXT("%s     %d / %d     Won $%d     /     Season wins %d"),Rivals[W.LastRival-1],
                W.LastScore,W.LastTarget,W.LastPrize,SeasonWins49) : FString(TEXT("Enter the showcase to start your trophy shelf.")));
        Row(TEXT("Next approved edition"),FString::Printf(TEXT("%d available"),Approved),Approved>0);
        Row(TEXT("Original order slip"),TEXT("First build"));
        Row(TEXT("Move or store the frame"),W.Exhibit==1 ? TEXT("Right mount") : W.Exhibit ? TEXT("Left mount") : TEXT("Stored"));
        Row(Cups.IsEmpty() ? FString(TEXT("No trophies yet")) : Cups,TEXT("Showcase"));
        if(Choice>=0)
        {
            if(Choice==3) {L.Page=2; L.Focus=0; L.Notice.Reset(); return true;}
            const int OldMount48=W.Exhibit,OldPiece48=W.Piece;
            if(Choice==0) { W.Piece=W.Piece%Approved+1; if(!W.Exhibit) W.Exhibit=1; }
            if(Choice==1) { W.Piece=0; if(!W.Exhibit) W.Exhibit=1; }
            if(Choice==2) W.Exhibit=(W.Exhibit+1)%3;
            if(Saved(W.Exhibit ? TEXT("Display updated beside the taped workshop plans.") : TEXT("Display stored.")) &&
                !bMuted && (OldMount48!=W.Exhibit || OldPiece48!=W.Piece))
            {
                const int Mount48=W.Exhibit ? W.Exhibit : OldMount48;
                const FVector At48=Office->GetActorLocation()+(Mount48==1 ? FVector(59.,508.,129.) : FVector(59.,350.,151.));
                if(OldMount48!=W.Exhibit) Vectra::PlayFixture(GetWorld(),TEXT("ClampLock0"),At48,.17f,W.Exhibit ? 1.f : .88f);
                else Vectra::PlayFixture(GetWorld(),TEXT("LabelHD"),At48,.49f);
            }
        }
    }
    if(Rows && (Hit48(EKeys::Down) || Hit48(EKeys::Up))) L.Focus=(L.Focus+(Hit48(EKeys::Down) ? 1 : Rows-1))%Rows;
    UI48.Rect(218,734,1159,1,StudioRule);
    UI48.Type(L.Notice.IsEmpty() ? TEXT("Tab   Switch section          1 - 4   Choose          Arrows   Navigate          Enter   Select") : L.Notice,
        222,766,18,L.Notice.IsEmpty() ? StudioMuted : StudioLime,500,0.f,1140);
    return true;
}
