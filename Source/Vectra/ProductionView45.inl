// Company desk / Production. The line owns inventory, clock and payments.
// In particular the physical garage monitors can paint this page without
// consuming input, advancing work, or accepting an open quote.
using FBatch45=Vectra::FLine45;
const auto& Batch45=Sim.Line45();
const auto RowY45=[](int I){return 221.f+91.f*I;};
const auto RowHot45=[&](int I){return Over(104,RowY45(I),390,82);};
const bool Less45=Over(560,499,64,50), More45=Over(752,499,64,50);
const bool BuyHot45=Over(560,581,234,56), SellHot45=Over(810,581,233,56);
const bool StaffHot45=Over(1086,647,394,56), NextHot45=Over(1130,751,350,62);
const bool CancelHot45=Over(952,751,153,62);
const auto Next45=[](int Stage45)->int{
    switch(Stage45)
    {
        case FBatch45::Idle: return FBatch45::Start;
        case FBatch45::Ready: return FBatch45::Assemble;
        case FBatch45::Built: return FBatch45::Test;
        case FBatch45::Tested: return FBatch45::Ship;
        case FBatch45::Delivered: return FBatch45::Collect;
        default: return INDEX_NONE;
    }
};
const auto BuyerName45=[](int I){return FString(UTF8_TO_TCHAR(FBatch45::Buyer(I)));};
const auto Amount45=[](int N){return N<0 ? FString(TEXT("-"))+Money(-N) : Money(N);};
const auto Kits45=[](int N){return Digits(N)+(N==1 ? TEXT(" kit") : TEXT(" kits"));};
const auto ForOrder45=[&](){
    return Batch45.Active>=0 ? int(Batch45.Active) : FMath::Clamp(Order45,0,FBatch45::BuyerCount-1);
};
if(bAcceptKeys)
{
    const auto Before45=Sim.Context45();
    const int Prior45=ForOrder45();
    const int Phase45=Batch45.Stage(Before45.Now);
    const int Units45=FMath::Clamp(Quantity45,1,Before45.Cap);
    const FKey Keys45[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four};
    const FKey Pad45[]={EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree,EKeys::NumPadFour};
    int Choose45=INDEX_NONE;
    for(int I=0;I<FBatch45::BuyerCount;++I)
        if((Click && RowHot45(I)) || Pressed(Keys45[I]) || Pressed(Pad45[I])) {Choose45=I;break;}
    if(Pressed(EKeys::Up) || Pressed(EKeys::Down))
        Choose45=(Prior45+FBatch45::BuyerCount+(Pressed(EKeys::Up) ? -1 : 1))%FBatch45::BuyerCount;
    const int Step45=int((Click && More45) || Pressed(EKeys::Right) || Pressed(EKeys::Add) || Pressed(EKeys::Equals))-
        int((Click && Less45) || Pressed(EKeys::Left) || Pressed(EKeys::Subtract) || Pressed(EKeys::Hyphen));
    const auto Arg45=[&](int Command){
        return Command==FBatch45::Buy || Command==FBatch45::Sell ? Units45 : Command==FBatch45::Start ? Prior45 : 0;
    };
    // Mutually exclusive navigation and settlement. Quotes survive only while
    // the actual lot, selected buyer, funds and terms remain unchanged.
    if(Choose45>=0 || Step45 || (Action45!=INDEX_NONE && (Pressed(EKeys::C) || (Click && CancelHot45))))
    {
        Action45=INDEX_NONE;
        LineNote45.Reset();
        if(Choose45>=0)
        {
            if(Batch45.Active>=0) LineNote45=TEXT("Collect this order before choosing another buyer.");
            else
            {
                Order45=Choose45;
                Quantity45=FMath::Clamp(FBatch45::Qty(Order45)-int(Batch45.Stock),1,Before45.Cap);
            }
        }
        else if(Step45) Quantity45=FMath::Clamp(Units45+Step45,1,Before45.Cap);
        Cue(Choose45>=0 ? Vectra::UiNavigate : Vectra::UiAdjust);
    }
    else if(Action45!=INDEX_NONE &&
        (!Batch45.SameOffer45(QuotedLine45,QuotedTerms45,Before45,QuotedBuyer45,Prior45,QuotedUnits45,Units45) ||
         !Batch45.Can(Action45,Arg45(Action45),Before45)))
    {
        Action45=INDEX_NONE;
        LineNote45=TEXT("Conditions changed. Review the price again.");
        Cue(Vectra::UiMiss);
    }
    else
    {
        // Revalidate the matching quote against the current revision before
        // passing it to the simulation. The simulation still rejects stale calls.
        if(Action45!=INDEX_NONE) QuoteRev45=Revision;
        const int Command45=Pressed(EKeys::B) || (Click && BuyHot45) ? int(FBatch45::Buy) :
            Pressed(EKeys::S) || (Click && SellHot45) ? int(FBatch45::Sell) :
            ((Pressed(EKeys::D) || (Click && StaffHot45)) && !(Batch45.Done&FBatch45::Qty(Prior45)) &&
              Batch45.Rounds<FBatch45::MaxRounds) ? int(FBatch45::Delegate) :
            Pressed(EKeys::Enter) || (Click && NextHot45) ? Next45(Phase45) : INDEX_NONE;
        if(Command45!=INDEX_NONE)
        {
            const bool Costly45=Command45==FBatch45::Buy || Command45==FBatch45::Sell || Command45==FBatch45::Delegate;
            const int Value45=Arg45(Command45);
            if(Action45!=INDEX_NONE && !Costly45)
            {
                LineNote45=TEXT("Cancel the quote before advancing.");
                Cue(Vectra::UiMiss);
            }
            else if(Command45==FBatch45::Start && ((Batch45.Done&FBatch45::Qty(Prior45)) || Batch45.Rounds>=FBatch45::MaxRounds))
            {
                // A repeated collect must leave the actual receipt intact.
                Cue(Vectra::UiMiss);
            }
            else if(!Batch45.Can(Command45,Value45,Before45))
            {
                Action45=INDEX_NONE;
                LineNote45=!Before45.Leased ? TEXT("Relocate to the garage before running production.") :
                    Command45==FBatch45::Sell ? TEXT("Return only unallocated kits. Lower the quantity.") :
                    Command45==FBatch45::Buy && Value45+Batch45.Stock>Before45.Cap ? TEXT("Not enough storage. Lower the quantity.") :
                    Command45==FBatch45::Buy ? TEXT("Insufficient available cash after reserves.") :
                    Command45==FBatch45::Delegate && Phase45!=FBatch45::Ready ? TEXT("Delegate after allocation, before assembly.") :
                    Command45==FBatch45::Delegate && !Before45.Sam ? TEXT("Hire Sam before delegating.") :
                    Command45==FBatch45::Delegate ? TEXT("Cannot cover wages. Run the lot yourself.") :
                    TEXT("Check stock, capacity and buyer availability.");
                Cue(Vectra::UiMiss);
            }
            else if(Costly45 && Action45!=Command45)
            {
                Action45=Command45;
                QuotedLine45=Batch45; QuotedTerms45=Before45;
                QuotedBuyer45=Prior45; QuotedUnits45=Units45;
                QuoteRev45=Revision;
                LineNote45.Reset();
                AllowClickAt=Clock+.46;
                Cue(Vectra::UiCompare);
            }
            else
            {
                const int PrevCash45=Sim.Cash(), LotBefore45=FBatch45::Qty(Prior45);
                const int Profit45=Batch45.Sale()-LotBefore45*(FBatch45::Material+(Batch45.Auto ? FBatch45::Wage : 0));
                const unsigned Expected45=Costly45 ? QuoteRev45 : Revision;
                Action45=INDEX_NONE;
                AllowClickAt=Clock+.46;
                if(!Sim.Act45(Command45,Value45,Expected45))
                {
                    LineNote45=TEXT("Order changed. No payment made. Review again.");
                    Cue(Vectra::UiMiss);
                }
                else
                {
                    const int Move45=Sim.Cash()-PrevCash45;
                    auto Sound45=Vectra::UiConfirm;
                    switch(Command45)
                    {
                        case FBatch45::Buy:
                            LineNote45=Kits45(Value45)+TEXT(" added. Paid ")+Money(-Move45)+TEXT(".");
                            Sound45=Vectra::UiCheckout;break;
                        case FBatch45::Sell:
                            LineNote45=Kits45(Value45)+TEXT(" returned. Refunded ")+Money(Move45)+TEXT(".");
                            Sound45=Vectra::UiPaid;break;
                        case FBatch45::Start:
                            LineNote45=Kits45(LotBefore45)+TEXT(" allocated. Sale price locked.");
                            Quantity45=1; Order45=Prior45;break;
                        case FBatch45::Delegate:
                            LineNote45=TEXT("Paid Sam ")+Money(-Move45)+TEXT(" for assembly and testing.");
                            Sound45=Vectra::UiPaid;break;
                        case FBatch45::Assemble:
                            LineNote45=TEXT("Assembly started. Start testing when built.");
                            Sound45=Vectra::MachineSwitch;break;
                        case FBatch45::Test:
                            LineNote45=TEXT("Testing started. You approve shipment.");
                            Sound45=Vectra::UiInstrument;break;
                        case FBatch45::Ship:
                            LineNote45=TEXT("Shipment released. Collect after delivery.");
                            Sound45=Vectra::UiBooked;break;
                        case FBatch45::Collect:
                            LineNote45=BuyerName45(Prior45)+TEXT(" paid ")+Money(Move45)+TEXT(". Lot profit ")+Amount45(Profit45)+TEXT(".");
                            Sound45=Vectra::UiSale;
                            Order45=Prior45;
                            for(int J=0;J<FBatch45::BuyerCount;++J)
                                if(!(Batch45.Done&FBatch45::Qty(J)) && FBatch45::Qty(J)<=Before45.Cap)
                                {Order45=J;break;}
                            Quantity45=FMath::Clamp(FBatch45::Qty(Order45)-int(Batch45.Stock),1,Before45.Cap);
                            break;
                    }
                    if(!SaveProgress(true))
                    {
                        LineNote45=TEXT("Recorded locally. Retry saving before leaving.");
                        Sound45=Vectra::UiMiss;
                    }
                    Cue(Sound45);
                }
            }
        }
    }
}

// Render after input. A payment changes both ledgers on the same frame.
const auto Ctx45=Sim.Context45();
const int J45=ForOrder45(), N45=FBatch45::Qty(J45), At45=Batch45.Stage(Ctx45.Now);
const int Q45=FMath::Clamp(Quantity45,1,Ctx45.Cap);
const bool Running45=Batch45.Active>=0;
const bool Sold45=(Batch45.Done&N45)!=0;
const bool Full45=Batch45.Rounds>=FBatch45::MaxRounds;
// Saved counters cover lifetime assisted lots.
// Keep the original receipts and wages for all paid orders.
const bool Paid45=Sold45 || Full45;
const int Cards45=Batch45.Sold(J45)*N45;
const int Receipts45=Batch45.ReceiptsFor(J45);
const int Payroll45=Batch45.WagesFor(J45);
const int Income45=Batch45.ProfitFor(J45);
const int Design45=Running45 ? Batch45.Design : Ctx45.Research;
const int Tools45=Running45 ? Batch45.Tools : Ctx45.Equipment;
const int Unit45=FBatch45::UnitPrice(J45,Design45);
const int Sale45=Running45 ? Batch45.Sale() : Unit45*N45;
const int Parts45=FBatch45::Material*N45;
const int Fee45=FBatch45::Wage*N45;
const int Preview45=Sale45-Parts45-(Batch45.Auto || Action45==FBatch45::Delegate ? Fee45 : 0);
const int Steps45[]={FBatch45::AssemblySeconds(J45,Tools45),FBatch45::TestSeconds(J45,Tools45),FBatch45::ShipSeconds(J45)};
const int Seconds45=FMath::Max(0,FMath::CeilToInt32(Batch45.Left(Ctx45.Now)));
const int Advance45=Next45(At45);
const bool Quote45=Action45!=INDEX_NONE && QuoteRev45==Sim.Revision();
const bool Buy45=Batch45.Can(FBatch45::Buy,Q45,Ctx45);
const bool Sell45=Batch45.Can(FBatch45::Sell,Q45,Ctx45);
const bool Hire45=Batch45.Can(FBatch45::Delegate,0,Ctx45);
const bool Proceed45=!Quote45 && Advance45!=INDEX_NONE &&
    Batch45.Can(Advance45,Advance45==FBatch45::Start ? J45 : 0,Ctx45);
const auto Amber45=Swatch(0xFFC37A);
const auto Picked45=Swatch(0x233522);
const auto Button45=[&](float X,float Y,float W,float H,const FString& Caption,bool Hot,bool Enabled,bool Primary=false,bool Review=false){
    const auto Back=Review ? Amber45 : Primary ? (Hot ? Bright : StudioLime) : Hot && Enabled ? StudioRule : StudioPanel;
    Co42.Chip(X,Y,W,H,Back,6);
    Co42.Type(Caption,X+W*.5f,Y+H*.5f,20,Review || Primary ? StudioInk : !Enabled ? StudioMuted : Hot ? StudioLime : StudioWhite,
        600,.5f,W-22);
};
Co42.Rect(80,140,438,710,StudioPanel);
Co42.Type(TEXT("Buyer orders"),110,182,26,StudioWhite,700,0,221);
Co42.Type(Full45 ? FString(TEXT("CLOSED")) : TEXT("ROUND ")+Digits(Batch45.Rounds+1),493,182,18,StudioMuted,600,1,151);
for(int I=0;I<FBatch45::BuyerCount;++I)
{
    const float Y=RowY45(I);
    const int Count=FBatch45::Qty(I);
    const bool Selected=J45==I;
    const bool Filled=Full45 || (Batch45.Done&Count)!=0;
    const bool Locked=Count>Ctx45.Cap;
    const bool Current=Batch45.Active==I;
    const int Pay=Current ? Batch45.Sale() : Count*FBatch45::UnitPrice(I,Ctx45.Research);
    Co42.Chip(104,Y,390,82,Selected ? Picked45 : !Running45 && RowHot45(I) ? StudioRule : StudioInk,6);
    if(Selected) Co42.Rect(104,Y+8,4,66,StudioLime);
    Co42.Type(Digits(I+1),125,Y+25,19,Selected ? StudioLime : StudioMuted);
    Co42.Type(BuyerName45(I),155,Y+25,21,Selected ? StudioLime : StudioWhite,600,0,222);
    Co42.Type(Filled ? FString(TEXT("PAID")) : Money(Pay),475,Y+25,21,Filled ? StudioLime : StudioWhite,600,1,91);
    const FString Detail=Current ? TEXT("Active order") : Filled ? TEXT("Complete") : Locked ?
        TEXT("Expand capacity") : Running45 ? TEXT("Next available") : Count<=Batch45.Stock ?
        TEXT("Stock ready") : TEXT("Need ")+Kits45(Count-Batch45.Stock);
    Co42.Body(Digits(Count)+(Count==1 ? TEXT(" card") : TEXT(" cards")),155,Y+57,18,StudioBody);
    Co42.Body(Detail,475,Y+57,18,Locked ? Amber45 : StudioMuted,1,205);
}
Co42.Type(TEXT("1-4    Select a buyer"),110,609,18,StudioWhite,600,0,377);
Co42.Body(TEXT("Complete all four to refresh orders."),110,640,19,StudioMuted,0,377);
Co42.Rect(110,662,378,1,StudioRule);
Co42.Type(TEXT("LINE CASH FLOW"),110,689,17,StudioMuted);
Co42.Type(Digits(Batch45.Units())+TEXT(" sold"),485,689,17,StudioBody,500,1,150);
const auto Sum45=[&](float Y,const TCHAR* Caption,int Value,bool Total=false){
    Co42.Body(Caption,110,Y,19,Total ? StudioWhite : StudioMuted,0,187);
    Co42.Type(Amount45(Value),485,Y,20,Total ? (Value<0 ? Amber45 : StudioLime) : StudioWhite,500,1,188);
};
Sum45(720,TEXT("Receipts"),Batch45.Revenue());
Sum45(751,TEXT("All kits bought"),-Batch45.Costs()-Batch45.InProgress());
Sum45(782,TEXT("Wages paid"),-Batch45.Wages());
Sum45(819,TEXT("Cash change"),Batch45.Net(),true);

// Physical stages use the equipment snapshot for this lot. There is no
// animated progress while the line waits for an operator or sign-off.
const TCHAR* Stages45[]={TEXT("Plan a lot"),TEXT("Allocated"),TEXT("Assembling"),TEXT("Built"),
    TEXT("Testing"),TEXT("Tested"),TEXT("In transit"),TEXT("Delivered")};
const TCHAR* Profiles45[]={TEXT("Standard"),TEXT("Efficiency"),TEXT("Cooling"),TEXT("Throughput")};
Co42.Type(BuyerName45(J45)+TEXT("   /   ")+FString(Paid45 ? TEXT("Paid") : Stages45[At45]),560,181,28,StudioWhite,700,0,636);
Co42.Type(TEXT("CAPACITY   ")+Digits(Ctx45.Cap)+(Ctx45.Cap==1 ? TEXT(" CARD") : TEXT(" CARDS")),
    1480,181,19,StudioLime,600,1,273);
if(Paid45)
    Co42.Body(Digits(Cards45)+(Cards45==1 ? TEXT(" card sold") : TEXT(" cards sold"))+
        TEXT("   /   All paid orders for this buyer"),560,222,21,StudioBody,0,650);
else Co42.Body(FString(Profiles45[Design45])+TEXT("   /   ")+Digits(N45)+TEXT(" x ")+Money(Unit45)+
    (Running45 ? TEXT("   /   Locked sale price") : TEXT("   /   Quote before allocation")),
    560,222,21,StudioBody,0,650);
Co42.Type(Batch45.Auto ? TEXT("SAM   /   PAID") : Running45 && At45!=FBatch45::Ready ? TEXT("OWNER RUN") :
    TEXT("GARAGE LINE"),1480,222,18,StudioMuted,600,1,247);
const TCHAR* Stations45[]={TEXT("Assembly"),TEXT("Test"),TEXT("Delivery")};
const int Execute45[]={FBatch45::Assembling,FBatch45::Testing,FBatch45::Shipping};
for(int I=0;I<3;++I)
{
    const float X=560+312.f*I;
    const bool Done=Paid45 || At45>Execute45[I], Live=At45==Execute45[I];
    const float Fraction=Done ? 1.f : Live ? FMath::Clamp(1.f-float(Batch45.Left(Ctx45.Now))/Steps45[I],0.f,1.f) : 0.f;
    const FString Duration=Done ? FString(TEXT("Done")) : Digits(Live ? Seconds45 : Steps45[I])+(Live ? TEXT(" s left") : TEXT(" s"));
    Co42.Type(Stations45[I],X,280,21,Live || Done ? StudioLime : StudioWhite,600,0,148);
    Co42.Type(Duration,X+291,280,19,Live ? StudioLime : StudioBody,500,1,131);
    Co42.Rect(X,305,291,7,StudioRule);
    Co42.Rect(X,305,291*Fraction,7,StudioLime);
}
if(Paid45)
    Co42.Body(TEXT("Collected in full. Materials and wages included."),560,349,19,StudioMuted,0,480);
else Co42.Body(TEXT("Time on line   ")+Digits(Steps45[0]+Steps45[1])+TEXT(" s   /   Transit   ")+Digits(Steps45[2])+TEXT(" s"),
    560,349,19,StudioMuted,0,480);
Co42.Body(TEXT("Available after reserves   ")+Money(Ctx45.Budget),1480,349,20,StudioBody,1,425);
Co42.Rect(560,378,920,1,StudioRule);
Co42.Type(TEXT("Materials"),560,416,25,StudioWhite,700);
Co42.Type(Digits(Batch45.Stock)+TEXT(" / ")+Digits(Ctx45.Cap)+TEXT(" in stock"),1043,416,20,StudioLime,600,1,289);
Co42.Body(Money(FBatch45::Material)+TEXT(" per kit    /    ")+Digits(FBatch45::Qty(Batch45.Active))+TEXT(" allocated"),
    560,462,20,StudioBody,0,479);
Button45(560,499,64,50,TEXT("-"),Less45,Q45>1);
Button45(752,499,64,50,TEXT("+"),More45,Q45<Ctx45.Cap);
Co42.Type(Kits45(Q45),688,524,22,StudioWhite,600,.5f,119);
Co42.Type(Money(Q45*FBatch45::Material),1043,524,24,StudioWhite,600,1,211);
Button45(560,581,234,56,Action45==FBatch45::Buy ? TEXT("B   Confirm buy") : TEXT("B   Buy kits"),BuyHot45,Buy45,false,Action45==FBatch45::Buy);
Button45(810,581,233,56,Action45==FBatch45::Sell ? TEXT("S   Confirm return") : TEXT("S   Return kits"),SellHot45,Sell45,false,Action45==FBatch45::Sell);
Co42.Body(TEXT("+ / -   Quantity. Return spare kits at cost."),560,675,19,StudioMuted,0,483);
Co42.Rect(1064,403,1,298,StudioRule);
Co42.Type(Paid45 ? TEXT("Buyer totals") : TEXT("Lot terms"),1086,416,25,StudioWhite,700);
const auto Ledger45=[&](float Y,const TCHAR* Caption,int Value,bool Gain=false){
    Co42.Body(Caption,1086,Y,20,Gain ? StudioWhite : StudioMuted,0,230);
    Co42.Type(Amount45(Value),1480,Y,21,Gain ? StudioLime : StudioWhite,500,1,154);
};
if(Paid45)
{
    Ledger45(462,TEXT("Payments received"),Receipts45);
    Ledger45(500,TEXT("Material cost"),-FBatch45::Material*Cards45);
    Ledger45(538,TEXT("Wages paid"),-Payroll45);
    Co42.Rect(1086,567,394,1,StudioRule);
    Ledger45(601,TEXT("Profit earned"),Income45,true);
    Co42.Body(TEXT("Includes all rounds for this buyer."),1086,675,19,StudioMuted,0,394);
}
else
{
Ledger45(462,TEXT("Customer pays"),Sale45);
Ledger45(500,TEXT("Material cost"),-Parts45);
Ledger45(538,Batch45.Auto ? TEXT("Sam paid") : Action45==FBatch45::Delegate ? TEXT("Sam's fee") : TEXT("Owner labor"),
    Batch45.Auto || Action45==FBatch45::Delegate ? -Fee45 : 0);
Co42.Rect(1086,567,394,1,StudioRule);
Ledger45(601,Running45 ? TEXT("Projected profit") : TEXT("Owner profit"),Preview45,true);
Button45(1086,647,394,56,Batch45.Auto ? TEXT("Assembly + test delegated") : !Ctx45.Sam ? TEXT("Hire Sam to delegate") :
    (Action45==FBatch45::Delegate ? TEXT("D   Confirm wage   ") : TEXT("D   Sam builds + tests   "))+Money(Fee45),
    StaffHot45,Hire45,false,Action45==FBatch45::Delegate);
}
Co42.Rect(560,722,920,1,StudioRule);
if(Quote45)
{
    const bool PaySam45=Action45==FBatch45::Delegate;
    const bool Return45=Action45==FBatch45::Sell;
    const int Charge45=PaySam45 ? Fee45 : Q45*FBatch45::Material;
    const FString Request45=PaySam45 ? FString(TEXT("D   Pay Sam "))+Money(Charge45) :
        (Return45 ? TEXT("S   Refund ") : TEXT("B   Pay "))+Money(Charge45)+TEXT(" for ")+Kits45(Q45);
    Co42.Type(Request45,560,761,21,Amber45,600,0,380);
    Co42.Body(TEXT("Cash after   ")+Money(Sim.Cash()+(Return45 ? Charge45 : -Charge45)),560,803,20,StudioBody,0,378);
    Button45(952,751,153,62,TEXT("C  Cancel"),CancelHot45,true);
    Co42.Body(TEXT("Confirm on the highlighted button."),1305,782,20,StudioMuted,.5f,348);
}
else
{
    FString Lead45, ButtonText45;
    if(!Ctx45.Leased)
    {
        Lead45=TEXT("Move into the garage to start production.");
        ButtonText45=TEXT("Garage required");
    }
    else if(Full45)
    {
        Lead45=TEXT("All production rounds are complete.");
        ButtonText45=TEXT("Complete");
    }
    else if(Sold45)
    {
        Lead45=Ctx45.Cap==1 ? TEXT("F2   Add reflow for larger orders.") :
            Ctx45.Cap==4 && (Batch45.Done&7)==7 ? TEXT("F2   Add a placer for 8-card lots.") :
            TEXT("Already paid. Select another buyer.");
        ButtonText45=TEXT("Order closed");
    }
    else if(N45>Ctx45.Cap)
    {
        Lead45=Ctx45.Cap==1 ? TEXT("F2   Add a reflow station first.") :
            TEXT("F2   Add the automatic placer.");
        ButtonText45=Digits(N45)+TEXT(" card slots needed");
    }
    else if(At45==FBatch45::Idle && Batch45.Stock<N45)
    {
        Lead45=TEXT("Buy ")+Kits45(N45-Batch45.Stock)+TEXT(" to fill this order.");
        ButtonText45=TEXT("Waiting for kits");
    }
    else if(At45==FBatch45::Idle)
    {
        Lead45=TEXT("Allocation locks the order until payment.");
        ButtonText45=TEXT("Enter   Allocate ")+Kits45(N45);
    }
    else if(At45==FBatch45::Ready)
    {
        Lead45=Ctx45.Sam ? (Hire45 ? TEXT("Start yourself or pay Sam for both stages.") :
            TEXT("Short on wages. Run this lot yourself.")) : TEXT("Run this lot yourself or hire Sam.");
        ButtonText45=TEXT("Enter   Assemble");
    }
    else if(At45==FBatch45::Built)
    {
        Lead45=TEXT("Assembly complete. Test before shipping.");
        ButtonText45=TEXT("Enter   Test lot");
    }
    else if(At45==FBatch45::Tested)
    {
        Lead45=TEXT("Tests passed. Approve the shipment.");
        ButtonText45=TEXT("Enter   Ship lot");
    }
    else if(At45==FBatch45::Delivered)
    {
        Lead45=TEXT("Delivered. Collect the buyer's payment.");
        ButtonText45=TEXT("Enter   Collect ")+Money(Sale45);
    }
    else
    {
        Lead45=At45==FBatch45::Shipping ? TEXT("Courier in transit. Payment on delivery.") :
            Batch45.Auto ? TEXT("Sam handles both stages. You ship.") : TEXT("Work continues with the app closed.");
        ButtonText45=FString(Stages45[At45])+TEXT("   ")+Digits(Seconds45)+TEXT(" s");
    }
    Co42.Type(Lead45,560,761,22,StudioWhite,600,0,544);
    const FString Guide45=!Ctx45.Leased ? FString(TEXT("F2   Review equipment and lease requirements.")) :
        TEXT("1 kit per card. Review each price before paying.");
    Co42.Body(LineNote45.IsEmpty() ? Guide45 : LineNote45,560,803,20,bSaveFailed ? Amber45 : StudioMuted,0,544);
    Button45(1130,751,350,62,ButtonText45,NextHot45,Proceed45,Proceed45);
}
