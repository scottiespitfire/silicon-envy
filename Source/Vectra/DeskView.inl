// The home computer never moves the physical prototype. Orders can print a
// label and schedule the courier. Payment is recorded by the simulation.
using Vectra::EDispatch;
using Vectra::EKit;
const auto Kit=Sim.Kit();
const auto Stage=Sim.Dispatch();
const bool Purchased=Kit!=EKit::Empty;
const bool Paid=Stage==EDispatch::Collected;
const bool Ready=Sim.HasResult();
const auto& Product=Paid ? Order.ShippedBoard() : Lab.Board();
const int32 PartsCost=Sim.CartTotal();
const auto& Target=Sim.BoardAt(Sim.Tier());
// A referral changes the family after Nora. Keep the buyer and technical
// platform independent from the founder's editable model name.
const bool StarterJob=Sim.Starter();
const bool EliJob=StarterJob && Sim.Tier()==0;
const FString DeskPlatform=StarterJob ? TEXT("VX 10") : TEXT("VX 90");
const int32 CustomBuyer=Sim.BuildSpec().Buyer;
const FString DeskBuyer=CustomBuyer || StarterJob ? FString(UTF8_TO_TCHAR(Sim.BuyerName(Sim.JobIndex(),CustomBuyer))) : FString(TEXT("Northline"));
const FString DeskRecipient=(StarterJob || CustomBuyer) ? DeskBuyer : FString(TEXT("Maya Ortiz"));
const FString DeskAccount=(StarterJob || CustomBuyer) ? DeskBuyer : FString(TEXT("Northline Retail"));
const FLinearColor Panel=StudioPanel, Raised=StudioRule, Rule=StudioRule;
const FLinearColor BodyText=StudioWhite, Focus=FMath::Lerp(StudioPanel,StudioLime,.08f), Bright=Swatch(0xD2FF78);
const auto Stroke=[&](float X,float Y,float X1,float Y1,FLinearColor Color,float Weight=2.f){
    DrawLine(Left+Scale*X,Top+Scale*Y,Left+Scale*X1,Top+Scale*Y1,Color,Weight*Scale);
};
const uint32 StripeColors[]={0x76B900,0x39C5DC,0xF49C45,0xA28BF5,0xE65559,0xDDE3EA};
const FString MakerName(UTF8_TO_TCHAR(Sim.Brand().Company));
const FString CurrentModel(UTF8_TO_TCHAR(Sim.Brand().Models[Sim.Tier()]));
// Only the optional research comparison is transient. Retain the chart range.
if (!bMarketTab || bDesktop) { VisualStudy=0; bCashStatement=false; }
if (bAlbum39)
{
#include "Album39.inl"
    return;
}
if (bBrandView)
{
    const auto PanelBrandView=[&]()
    {
#include "BrandView.inl"
    };
    PanelBrandView();
    return;
}
#include "Desktop.inl"

// Read each station independently. A room change need not move both.
const bool BenchInBedroom=Home.BayPose().Y>220.;
const bool DeskInBedroom=Home.DeskPose().GetLocation().Y>220.;
if (Page==9)
{
    // Keep the listing geometry out of the main desktop compilation unit.
    const auto DrawSecondSpin=[&]()
    {
#include "SecondSpinView.inl"
    };
    DrawSecondSpin();
    return;
}
if (Page==8)
{
    const auto PanelWorkshopView=[&]()
    {
#include "WorkshopView.inl"
    };
    PanelWorkshopView();
    return;
}
if (Page==1)
{
    const auto PanelMailView=[&]()
    {
#include "MailView.inl"
    };
    PanelMailView();
    return;
}

if (Page>=5)
{
    const auto DrawEntertainment=[&]()
    {
#include "Entertainment.inl"
    };
    DrawEntertainment();
    return;
}
if (Page==2)
{
    const auto PanelStoreView=[&]()
    {
#include "StoreView.inl"
    };
    PanelStoreView();
    return;
}

if (Page==4)
{
    const auto PanelMarketView=[&]()
    {
#include "MarketView.inl"
    };
    PanelMarketView();
    return;
}

if (Sim.PairUnlocked())
{
    if (bPairView)
    {
    const auto PanelPairView=[&]()
    {
#include "PairView.inl"
    };
    PanelPairView();
        return;
    }
    const bool OffersHot=Over(530,54,235,46);
    Round(530,54,235,46,4,OffersHot?Raised:SurfaceUI);
    Text(TEXT("Buyer offers"),648,66,21,Signal,.5f,true);
    if (Click && OffersHot) { bPairView=true; Cue(Vectra::UiOpen); return; }
}
    const auto PanelOrdersView=[&]()
    {
#include "OrdersView.inl"
    };
    PanelOrdersView();
