const int32 ResearchTier=Vectra::VisualTier(Sim);
const bool ResearchHot=Over(546,54,282,46);
if ((Click && ResearchHot) || Pressed(Walker->Bindings.AppKey(EKeys::R)) || (VisualStudy && Pressed(EKeys::BackSpace)))
{
    bCashStatement=false;
    VisualStudy=VisualStudy ? 0 : FMath::Max(1,ResearchTier);
    Cue(VisualStudy ? Vectra::UiOpen : Vectra::UiBack);
}
const FStudioUI ResearchUI(Canvas,Left,Top,Scale);
ResearchUI.Chip(546,54,282,46,ResearchHot ? StudioRule : StudioPanel,7);
ResearchUI.Type(VisualStudy ? FString(Walker->Bindings.AppLabel(EKeys::R)+TEXT("   COMPANY VALUE")) :
    Walker->Bindings.AppLabel(EKeys::R)+TEXT("   RESEARCH   ")+Digits(ResearchTier)+TEXT("/3"),687,77,21,StudioLime,600,.5f);
const bool CashHot=Over(842,54,278,46);
if ((CashHot && Click) || Pressed(Walker->Bindings.AppKey(EKeys::L)) || (bCashStatement && Pressed(EKeys::BackSpace)))
{
    bCashStatement=!bCashStatement;
    VisualStudy=0;
    Cue(bCashStatement ? Vectra::UiOpen : Vectra::UiBack);
}
ResearchUI.Chip(842,54,278,46,CashHot ? StudioRule : StudioPanel,7);
ResearchUI.Type(bCashStatement ? Walker->Bindings.AppLabel(EKeys::L)+TEXT("   COMPANY VALUE") : Walker->Bindings.AppLabel(EKeys::L)+TEXT("   CASH FLOW"),981,77,21,StudioLime,600,.5f);
if (bCashStatement)
{
    const auto Ledger=Sim.Statement();
    const auto& U=ResearchUI;
    U.Rect(80,109,1440,685,StudioPanel);
    U.Type(TEXT("Cash flow"),128,168,42,StudioWhite,700);
    U.Type(TEXT("SINCE OPENING"),1472,161,20,StudioMuted,600,1.f);
    U.Type(FString::Printf(TEXT("%s    /    %d paid order%s    /    %d card%s sold"),*MakerName,
        Ledger.Orders,Ledger.Orders==1 ? TEXT("") : TEXT("s"),Ledger.Units,Ledger.Units==1 ? TEXT("") : TEXT("s")),
        129,215,22,StudioMuted,500,0.f,1270.f);
    const auto Row=[&](float X,float Y,const TCHAR* Label,int32 Amount,bool Emphasis=false)
    {
        const auto Color=Emphasis ? StudioLime : StudioWhite;
        U.Type(Label,X,Y,Emphasis ? 26.f : 22.f,Color,Emphasis ? 700 : 500,0.f,377.f);
        U.Type((Amount<0 ? FString(TEXT("-")) : FString())+Money(FMath::Abs(Amount)),
            X+594,Y,Emphasis ? 28.f : 23.f,Color,Emphasis ? 700 : 500,1.f,208.f);
    };
    U.Line(129,254,1471,254,StudioRule);
    U.Line(800,289,800,612,StudioRule);
    U.Type(TEXT("SALES"),129,300,20,StudioMuted);
    U.Type(TEXT("CASH BALANCE"),872,300,20,StudioMuted);
    Row(129,333,TEXT("Customer payments"),Ledger.Revenue-Sim.TuningBonusSpent());
    Row(129,370,TEXT("Relay challenges"),Sim.TuningBonusSpent());
    Row(129,408,TEXT("Parts and production"),-Ledger.CostOfSales);
    Row(129,450,TEXT("Fees, lease and onboarding"),-Ledger.Fees+Sim.Service().Spent()+Sim.Line45().Wages());
    Row(129,489,TEXT("Repairs and warranty"),-Sim.Service().Spent());
    Row(129,524,TEXT("Production wages"),-Sim.Line45().Wages());
    U.Line(129,543,723,543,StudioRule);
    Row(129,586,TEXT("Profit on sales"),Ledger.Profit,true);
    Row(872,345,TEXT("Starting cash"),Ledger.Opening);
    Row(872,386,TEXT("Profit on sales"),Ledger.Profit);
    Row(872,427,TEXT("Workshop equipment"),-Ledger.Equipment);
    Row(872,468,TEXT("Household spend and bills"),-Ledger.Household);
    Row(872,509,TEXT("Unfinished orders"),-Ledger.InProgress);
    U.Line(872,543,1466,543,StudioRule);
    Row(872,586,TEXT("Cash on hand"),Ledger.Balance,true);
    U.Rect(125,646,1349,114,Graphite);
    U.Rect(125,646,4,114,StudioLime);
    U.Type(Money(Sim.GroceryBudget())+TEXT(" available for household supplies"),155,683,24,StudioWhite);
    U.Type(Ledger.InProgress ? TEXT("Paid parts and production stay under unfinished orders until you collect payment.") :
        Sim.Service().Spent() ? TEXT("See Service for claims. This total also includes power stages replaced at the bench.") :
        Ledger.Fees ? TEXT("On financed orders, Jon covers production and deducts his fee when you collect.") :
        TEXT("Your supply budget leaves enough cash for the remaining tools and required parts."),
        155,725,20,StudioMuted,500,0.f,1260.f);
    return;
}
if (VisualStudy)
{
#include "VisualStudy.inl"
    return;
}

// The line traces dated events. The live dot adds the current balance sheet
// without silently dating undated fees or adjustments at the end of the plot.
const int32 Events=Sim.ValueCount();
const FLinearColor ChartWell=Graphite, CardFill=SurfaceUI;
const FLinearColor Grid=Hairline, ChartMuted=MutedUI;
const FLinearColor LiveFill=Swatch(0x23332B);
{
    FCanvasFill MktChrome(160);
    MktChrome.SoftRect(Left+79.f*Scale,Top+108.f*Scale,1442.f*Scale,687.f*Scale,10.f*Scale,StudioRule.CopyWithNewOpacity(.92f));
    MktChrome.SoftRect(Left+80.f*Scale,Top+109.f*Scale,1440.f*Scale,685.f*Scale,9.f*Scale,ChartWell);
    MktChrome.SoftRect(Left+104.f*Scale,Top+109.5f*Scale,1392.f*Scale,1.5f*Scale,.75f*Scale,StudioWhite.CopyWithNewOpacity(.14f));
    MktChrome.Flush(Canvas);
}
const auto DeltaMoney=[](int32 N)
{
    return (N>0 ? TEXT("+") : N<0 ? TEXT("-") : TEXT(""))+Money(FMath::Abs(N));
};
const auto DateTime=[](double When)
{
    const auto Stamp=Vectra::WorldTime(When);
    return Stamp.CalendarDate()+TEXT("   ")+Stamp.ClockText();
};

// Time ranges follow the calendar, while history is saved in real seconds.
constexpr double HourSpan=60.*Vectra::SecondsPerMinute;
constexpr double RangeWindow[]={0.,HourSpan,4.*HourSpan,24.*HourSpan};
const TCHAR* Ranges[]={TEXT("All"),TEXT("1H"),TEXT("4H"),TEXT("1D")};
int32 Choice=FMath::Clamp(MarketRange,0,3);
if (Pressed(EKeys::Up)) Choice=(Choice+1)%4;
if (Pressed(EKeys::Down)) Choice=(Choice+3)%4;
if (Click && Over(758,185,336,46))
    Choice=(FMath::FloorToInt32((MX-758)/84.f)+1)%4;
Round(755,182,342,52,4,CardFill);
for (int32 I=0; I<4; ++I)
{
    const int32 Index=(I+1)%4;
    const float X=800+84.f*I;
    const bool Hot=Over(X-41,185,82,46);
    const bool Selected=Choice==Index;
    if (Selected || Hot) Round(X-39,187,78,42,3,Selected ? LiveFill : Grid);
    Text(Ranges[Index],X,197,21,Hot ? StudioWhite : Selected ? StudioLime : ChartMuted,.5f,true);
    if (Selected) Box(X-12,226,24,2,StudioLime);
}
if (MarketRange!=Choice) { MarketRange=Choice; Cue(Vectra::UiAdjust); }
const Vectra::FValuation45 Estimate45(Sim,RangeWindow[Choice]);
const double Begin=Estimate45.Begin, Now=Estimate45.Now;
const int32 Valuation=Estimate45.Live;
const double First=Sim.ValueTimeAt(0);
const double Span=Now-Begin;
const int32 OpenIndex=Estimate45.First, Opening=Estimate45.Opening;
const int32 Change=Estimate45.Recorded-Opening;
const FLinearColor Decline=FaultRed;
const FLinearColor LineColor=ChartMuted;
const FLinearColor ChangeColor=Change>0 ? Signal : Change<0 ? Decline : ChartMuted;

Text(TEXT("Company value"),126,135,31,ReadoutWhite,0,true,212);
Round(351,137,94,28,3,CardFill);
Readout(TEXT("PRIVATE"),398,142,17,ChartMuted,.5f);
Round(810,137,75,28,3,LiveFill);
Round(821,147,8,8,4,Signal);
Readout(TEXT("LIVE"),838,142,17,Signal);
Text(DateTime(Now),1093,141,20,ChartMuted,1,false,194);
Text(Money(Valuation),125,176,52,ReadoutWhite,0,true,330);
Text(TEXT("Recorded change"),475,180,18,ChartMuted);
Text(DeltaMoney(Change)+(Opening ? FString::Printf(TEXT("   (%s%.2f%%)"),Change>0 ? TEXT("+") : TEXT(""),100.*Change/Opening) : FString()),
    475,205,22,ChangeColor,0,true,256);
Box(130,254,28,2,LineColor);
Text(TEXT("Recorded activity"),169,246,18,LineColor,0,true,226);
Round(416,250,10,10,5,Signal);
Text(TEXT("Live estimate with assets, fees and bonuses"),436,246,18,Signal,0,false,655);

// Quote axis uses whole-dollar intervals. The live marker gets its own
// space on the right, even for a brand-new company with a single sample.
constexpr float X0=130.f, X1=976.f, Y0=277.f, Y1=626.f;
const int32 Step=Estimate45.Step, FloorPrice=Estimate45.Floor, CeilingPrice=Estimate45.Ceiling;
const auto PlotX=[&](double When)
{
    return Span>0. ? X0+(X1-X0)*float(FMath::Clamp((When-Begin)/Span,0.,1.)) : X1;
};
const auto PlotY=[&](int32 Value)
{
    return Y1-18.f-(Y1-Y0-36.f)*float(Value-FloorPrice)/(CeilingPrice-FloorPrice);
};
const float LastY=PlotY(Valuation);
const bool Inspect=Over(X0,Y0,X1-X0+7,Y1-Y0) || Over(X1+7,LastY-15,125,30);
const bool IsLive45=!Inspect || Span<=0. || MX>=X1-6;
const float CrossX=IsLive45 ? X1 : FMath::Clamp(MX,X0,X1);
const double CrossTime=IsLive45 ? Now : Begin+Span*double((CrossX-X0)/(X1-X0));
const int32 CrossValue=Estimate45.QuoteAt(Sim,CrossTime);
const float CrossY=PlotY(CrossValue);
for (int32 Price=FloorPrice; Price<=CeilingPrice; Price+=Step)
{
    const float Y=PlotY(Price);
    for (float X=X0; X<X1; X+=11.f) Box(X,Y,2,1.5f,Grid);
    Box(X1,Y,5,1,Hairline);
    if (FMath::Abs(Y-LastY)>25.f)
        Text(Money(Price),1098,Y-10,19,ChartMuted,1,false,110);
}
const bool AcrossDays=Vectra::WorldTime(Begin).Day!=DeskTime.Day;
// Use fewer ticks for short sessions so a minute never repeats.
const int32 Intervals=FMath::FloorToInt32(FMath::Min(5.,Span/Vectra::SecondsPerMinute));
for (int32 I=0; I<=Intervals; ++I)
{
    const double T=I==Intervals ? Now : Begin+Span*I/Intervals;
    const float X=PlotX(T);
    const float Anchor=I==Intervals ? 1.f : I==0 ? 0.f : .5f;
    for (float Y=Y0; Y<Y1; Y+=11.f) Box(X,Y,1.5f,2,Grid);
    Box(X,Y1,1,6,Hairline);
    const auto Stamp=Vectra::WorldTime(T);
    Readout(Stamp.ClockText(),X,641,18,ChartMuted,Anchor);
    if (AcrossDays) Text(Stamp.CalendarDate(),X,662,17,ChartMuted,Anchor);
}

// Canvas line draws ignore alpha on this renderer. Use a single gradient
// below each level and pixel-snapped quads for continuous, square joints.
VectraUI::FCanvasFill Plot(Events*16+320);
const auto PixelX=[&](float X){return FMath::RoundToFloat(Left+X*Scale);};
const auto PixelY=[&](float Y){return FMath::RoundToFloat(Top+Y*Scale);};
const float Half=FMath::Max(1.f,FMath::RoundToFloat(1.35f*Scale));
for (int32 I=OpenIndex; I<Events; ++I)
{
    const float X=PixelX(I==OpenIndex ? X0 : PlotX(Sim.ValueTimeAt(I)));
    const float End=PixelX(I+1==Events ? X1 : PlotX(Sim.ValueTimeAt(I+1)));
    const float Y=PixelY(PlotY(Sim.CompanyValueAt(I)));
    if (End>X)
        Plot.Gradient(X,Y+Half,End,PixelY(Y1),LineColor.CopyWithNewOpacity(.175f),LineColor.CopyWithNewOpacity(0.f));
    Plot.Gradient(X,Y-Half,End+Half,Y+Half,LineColor,LineColor);
    if (I>OpenIndex)
    {
        const float PriorLevelY=PixelY(PlotY(Sim.CompanyValueAt(I-1)));
        Plot.Gradient(X-Half,FMath::Min(Y,PriorLevelY)-Half,X+Half,FMath::Max(Y,PriorLevelY)+Half,LineColor,LineColor);
        if (End-X>22.f*Scale)
        {
            Plot.SoftRect(X-4*Scale,Y-4*Scale,8*Scale,8*Scale,4*Scale,LineColor);
            Plot.SoftRect(X-2*Scale,Y-2*Scale,4*Scale,4*Scale,2*Scale,ChartWell);
        }
    }
}
Plot.SoftRect(PixelX(X1)-5*Scale,PixelY(LastY)-5*Scale,10*Scale,10*Scale,5*Scale,
              Signal.CopyWithNewOpacity(.33f),6*Scale,6*Scale);
Plot.SoftRect(PixelX(X1)-4*Scale,PixelY(LastY)-4*Scale,8*Scale,8*Scale,4*Scale,Signal);
Plot.Flush(Canvas);
Round(X1+10,LastY-15,121,30,3,Signal);
Text(Money(Valuation),X1+70,LastY-10,19,Graphite,.5f,true,112);
if (Inspect)
{
    // Follow the pointer in time and snap vertically to the actual estimate.
    const auto Guide=White.CopyWithNewOpacity(.53f);
    for (float Y=Y0; Y<Y1; Y+=9.f) Box(CrossX,Y,1.3f,4,Guide);
    for (float X=X0; X<X1; X+=9.f) Box(X,CrossY,4,1.3f,Guide);
    Round(CrossX-7,CrossY-7,14,14,7,White);
    Round(CrossX-4,CrossY-4,8,8,4,Graphite);
    const float TX=CrossX<X1-250 ? CrossX+18 : CrossX-246;
    const float TY=CrossY<(Y0+Y1)*.5f ? CrossY+16 : CrossY-105;
    Round(TX-1,TY-1,230,91,4,Hairline);
    Round(TX,TY,228,89,3,CardFill);
    Text(IsLive45 ? TEXT("Live estimate") : DateTime(CrossTime),TX+15,TY+13,19,ChartMuted,0,false,198);
    Text(Money(CrossValue),TX+15,TY+43,27,ReadoutWhite,0,true,IsLive45 ? 198.f : 106.f);
    if (!IsLive45)
        Text(DeltaMoney(CrossValue-Opening),TX+211,TY+48,19,
            CrossValue<Opening ? Decline : CrossValue>Opening ? Signal : ChartMuted,1,false,86);
}

Round(110,694,1000,87,4,CardFill);
const auto Stat=[&](float X,const TCHAR* Label,const FString& Value)
{
    Text(Label,X,712,19,ChartMuted);
    Readout(Value,X,741,23,White);
};
Stat(131,TEXT("Recorded start"),Money(Opening));
Stat(380,TEXT("Recorded high"),Money(Estimate45.High));
Stat(621,TEXT("Recorded low"),Money(Estimate45.Low));
Stat(861,TEXT("Events"),Digits(Events-1-OpenIndex));
if (Sim.JobIndex()>=1 || BonusEarnedUSD>0)
{
    const auto MktTrend=Vectra::CurrentMarketTrend(Sim.ElapsedSeconds());
    Round(114,768,996,20,4,FLinearColor(.07f,.14f,.10f,1.f));
    Text(FString::Printf(TEXT("%s   •   Tuning bonuses paid: +$%d%s"),
        Vectra::TrendBadge(MktTrend),Sim.TuningBonusSpent(),
        PersonalRecords.FastestFPS>0.f ? *FString::Printf(TEXT("   •   Best: %.1f FPS / %.1f dBA"),PersonalRecords.FastestFPS,PersonalRecords.QuietestDBA) : TEXT("")),
        612,771,12.5f,Signal,.5f,true,980.f);
}

// Separate cash from projected profit. This rail always shows the present
// balance, even when the pointer is reading an older point on the chart.
Round(1144,122,355,350,4,CardFill);
Round(1144,482,355,299,4,CardFill);
Text(TEXT("Current estimate"),1178,140,27,White,0,true);
const auto ComponentRow=[&](float Y,const TCHAR* Name,int32 Amount,bool Total=false)
{
    Text(Name,1178,Y,21,Total ? White : BodyText,0,Total,165);
    Text(Money(Amount),1468,Y,21,Total ? Signal : White,1,true,119);
};
ComponentRow(185,TEXT("Cash"),Sim.Cash());
ComponentRow(222,TEXT("Equipment"),Estimate45.Equipment);
ComponentRow(259,TEXT("Work and stock"),Estimate45.Inventory);
ComponentRow(296,TEXT("Projected profit"),Estimate45.Forecast);
Box(1178,340,290,1,Grid);
ComponentRow(363,TEXT("Private value"),Valuation,true);
Text(Paid ? TEXT("Equipment and open orders") : TEXT("Base profit estimate includes"),
    1178,409,19,ChartMuted,0,false,290);
Text(Paid ? TEXT("are valued at cost.") : TEXT("50% on pass, 75% once booked."),
    1178,435,19,ChartMuted,0,false,290);
Text(TEXT("Recorded activity"),1178,501,24,White,0,true);
for (int32 I=Events-1; I>=0 && I>=Events-3; --I)
{
    const int32 Price=Sim.CompanyValueAt(I);
    const int32 Move=I>0 ? Price-Sim.CompanyValueAt(I-1) : 0;
    const float Y=553.f+(Events-1-I)*72.f;
    // Family tiers reset at Northline. The payment history spans both
    // families, including groceries bought while waiting for a pickup.
    int32 SaleJob=INDEX_NONE;
    bool Pickup=false;
    const int32 ContractValue=Price+Sim.HouseholdSpentAt(I)-Sim.PairNetAt(I);
    for (int32 Job=0; Move>0 && Job<=Sim.JobIndex(); ++Job)
    {
        if (ContractValue==Sim.JobCash(Job+1)) SaleJob=Job;
        if (ContractValue==Sim.JobCash(Job)+(Sim.PriceFor(Job)-Sim.ProductCost(Job))*3/4) Pickup=true;
    }
    const char* Activity45=Vectra::FValuation45::Activity(Sim,Ledger36,I,Vectra::WorldTime(Sim.ValueTimeAt(I)).Day);
    const FString Reason=I==0 ? (First>0 ? TEXT("First record") : TEXT("Opening value")) :
        Activity45 ? UTF8_TO_TCHAR(Activity45) :
        Sim.HouseholdSpentAt(I)>Sim.HouseholdSpentAt(I-1) ? TEXT("Home supplies") :
        SaleJob!=INDEX_NONE ? TEXT("Payment received") : Pickup ? TEXT("Pickup booked") :
        Move<0 ? TEXT("Design revised") : TEXT("Test passed");
    Text(Reason,1178,Y,21,BodyText,0,true,164);
    Text(I==0 ? Money(Price) : DeltaMoney(Move),1468,Y,20,Move>0 ? Signal : Move<0 ? Decline : White,1,true,120);
    // Only the unrecognised share of profit moves the estimate at pickup.
    // Keep the delta visible while inspecting the full amount paid in cash.
    const bool SaleHover=SaleJob!=INDEX_NONE && I>0 && Sim.PairNetAt(I)==Sim.PairNetAt(I-1) && Over(1165,Y-8,315,62);
    FString Detail=DateTime(Sim.ValueTimeAt(I));
    if (SaleHover) Detail=FString(UTF8_TO_TCHAR(Sim.BuyerName(SaleJob,Sim.Foundry().Cards[SaleJob].Buyer)))+
        TEXT("    /    ")+Money(Sim.PriceFor(SaleJob)+Sim.CraftPremium(SaleJob))+TEXT(" paid");
    Text(Detail,1178,Y+27,18,SaleHover ? White : ChartMuted,0,false,290);
}
