// In-memory campaign regressions. No engine, save slots or serialized files.
#include <cstdint>
#include <cstdio>
#include <initializer_list>
using uint8 = std::uint8_t;
using uint16 = std::uint16_t;
#include "CompanySimulation.h"

namespace
{
using namespace Vectra;
using Sim = FCompanySimulation;

// Run independent scenarios even when a preceding one fails.
struct Failure { int Line; const char* Condition; };
#define CHECK(condition) do { if (!(condition)) throw Failure{__LINE__, #condition}; } while (false)

void Reload(Sim& S)
{
    const auto Saved = S.Snapshot();
    const auto Prior = S.Revision();
    CHECK(S.Statement().Balance == S.Cash() && S.GroceryBudget() >= 0);
    Sim Fresh;
    CHECK(Fresh.Restore(Saved) && Fresh.Snapshot() == Saved);
    CHECK(Fresh.Statement() == S.Statement() && Fresh.Credits() == S.Credits());
    CHECK(S.Restore(Saved) && S.Revision() == Prior+1 && S.Snapshot() == Saved);
    CHECK(!S.SetOption(0, 1, Prior));
}

void Reject(Sim& S, const FCompanySnapshot& Bad)
{
    const auto Before = S.Snapshot();
    const unsigned Version = S.Revision();
    CHECK(!S.Restore(Bad) && S.Revision() == Version && S.Snapshot() == Before);
}

Sim Equipped()
{
    Sim S = Sim::NewCompany();
    for (int Item = 0; Item < EquipmentCount; ++Item)
        CHECK(S.PurchaseEquipment(Item, S.Revision()));
    CHECK(S.Cash() == 540 && S.Statement().Equipment == 210);
    return S;
}

void Assemble(Sim& S)
{
    const int Cost = S.PartsCost(), Before = S.Cash();
    for (int I = 0; I < PartCount; ++I) CHECK(S.ChangeCart(I, S.Required(I), S.Revision()));
    CHECK(S.CartReady() && S.CartTotal() == Cost && S.Cash() == Before);
    CHECK(S.Checkout(S.Revision()) && !S.Checkout(S.Revision()));
    CHECK(S.Cash() == Before-Cost && S.Statement().InProgress == Cost);
    CHECK(!S.SetOption(0, 1, S.Revision()) && !S.Offer(1, 0, false, S.Revision()));
    CHECK(!S.SetCapacity(!S.BuildSpec().Extra, S.Revision()));
    S.Advance(7.f);
    Reload(S);
    S.Advance(8.f);
    for (int I = 0; I < PartCount; ++I) CHECK(S.UnpackOne(S.Revision()));
    CHECK(S.TakeKit(S.Revision()) && S.SetDown(S.Revision()));
    for (int I = 0; I < S.Required(MemoryItem)+3; ++I) CHECK(S.FitNext(S.Revision()));
    CHECK(S.Assembled() && S.ChipsFitted() == S.Required(MemoryItem));
    CHECK(S.StartBenchmark(S.Revision()));
    S.Advance(12.f);
    CHECK(S.MeetsSpec());
}

void PinExpandedCard()
{
    auto S = Equipped();
    CHECK(S.SetCapacity(true, S.Revision()));
    Assemble(S);
    CHECK(S.Mount(S.Revision()) && S.GetOrder().Reference().MemoryGB == 8);
    // Expanded Eli and the locked Nora preview both have 8 GB.
    CHECK(S.Snapshot().ReferenceIndex == S.Tier());
    Reload(S);
    CHECK(S.GetOrder().Reference().Score == 8400);
}

void ReopenPackedCard()
{
    auto S = Equipped();
    Assemble(S);
    CHECK(S.LiftCard(S.Revision()) && S.PackCard(S.Revision()));
    CHECK(S.UnpackCard(S.Revision()) && S.Dispatch() == EDispatch::Carrying);
    Reload(S);
    CHECK(S.ReturnCard(S.Revision()) && S.MeetsSpec());
    CHECK(S.LiftCard(S.Revision()) && S.PackCard(S.Revision()));
    Reload(S);
}

// Exercise the six selectors as one real invoice, independently of UnitExtra().
void AllStarterQuotes()
{
    const auto Start = Equipped();
    constexpr int Deltas[][3] = {{0,-3,7},{0,-5,12},{0,-1,2},{0,-3,9},{0,4,7},{0,-2,6}};
    for (int Expand : {0,1})
    for (int Code=0; Code<729; ++Code)
    {
        auto S = Start;
        if (Expand) CHECK(S.SetCapacity(true, S.Revision()));
        int Pick[6]{}, Amount[6]{};
        int Choices=Code;
        for (int I=0; I<6; ++I)
        {
            Pick[I]=Choices%3;
            Choices/=3;
            Amount[I]=Deltas[I][Pick[I]];
            if (Pick[I]) CHECK(S.SetOption(I, Pick[I], S.Revision()));
        }
        const int Chips=2+2*Expand;
        const int Prices[]={15+Amount[0]+Amount[5],40+Amount[1],15+Amount[2],12+Amount[4],8+Amount[3]};
        int Total=0;
        for (int Item=0; Item<PartCount; ++Item)
        {
            const int Qty=Item==MemoryItem ? Chips : 1;
            CHECK(S.Catalog(Item).Price == Prices[Item] && S.Required(Item) == Qty);
            CHECK(S.ChangeCart(Item, Qty, S.Revision()));
            Total+=Prices[Item]*Qty;
        }
        CHECK(S.Foundry().Fans(0) == (Pick[3]==1 ? 1 : Pick[3]==2 ? 3 : 2));
        CHECK(S.CartReady() && S.CartTotal() == Total && S.ProductCost(0) == Total);
        CHECK(S.Cash() == 540 && S.Statement().InProgress == 0);
        for (int Buyer=0; Buyer<3; ++Buyer)
        {
            const int Limit=Buyer==0 ? 5 : Buyer==1 ? 15 : 10;
            const int Extra=Buyer==0 ? 0 : Buyer==1 ? 9 : 14;
            const int Price=189+Extra+Limit+Expand*(Buyer==2 ? 42 : 12);
            CHECK(S.PriceLimit(Buyer) == Limit && !S.Offer(Buyer, Limit+5, false, S.Revision()));
            CHECK(S.Offer(Buyer, Limit, false, S.Revision()));
            CHECK(S.PriceFor(0) == Price && S.ProjectedProfit(0) == Price-Total);
            CHECK(S.PartsReserve() == Total+398-Price);
        }
        Reload(S);
    }
}

void OffersAndLimits()
{
    auto S = Equipped();
    const auto V = S.Revision();
    const auto Blank = S.Snapshot();
    CHECK(!S.SetOption(-1,1,V) && !S.SetOption(6,2,V) && !S.SetOption(0,3,V));
    CHECK(!S.Offer(-1,0,false,V) && !S.Offer(3,0,false,V) && !S.Offer(1,7,false,V));
    CHECK(!S.Study(0,V) && !S.SetLook(1,true) && !S.SetLook(27,false));
    CHECK(S.Snapshot() == Blank && S.Revision() == V);
    CHECK(S.Offer(2,10,false,V));
    CHECK(!S.Offer(0,5,false,V) && !S.SetCapacity(true,V));
    CHECK(S.Offer(2,0,true,S.Revision()) && S.PriceFor(0)==189);
    CHECK(S.Offer(1,0,true,S.Revision()));
    Reload(S);
    CHECK(!S.Offer(2,0,false,S.Revision()) && !S.Offer(0,0,true,S.Revision()));
    CHECK(S.BuildSpec().Declined==6 && S.BuildSpec().Buyer==0 && S.Cash()==540);
    CHECK(S.SetCapacity(true,S.Revision()) && S.ChangeCart(MemoryItem,4,S.Revision()));
    CHECK(!S.SetCapacity(false,S.Revision()) && S.CartTotal()==60);
    CHECK(S.ChangeCart(MemoryItem,-2,S.Revision()) && S.SetCapacity(false,S.Revision()));
    CHECK(S.CartTotal()==30 && S.PartsCost()==105 && S.GroceryBudget()==226);
    // Protect the exact bridge to Northline. A cheaper PCB frees three dollars.
    CHECK(S.BuyRailGear(1,S.Revision()) && S.BuyRailGear(2,S.Revision()));
    CHECK(S.ChangeGrocery(GoodCoffee,1,S.Revision()) && S.ChangeGrocery(GoodCatFood,1,S.Revision()));
    CHECK(S.BuyGroceries(S.Revision()) && S.GroceryBudget()==1);
    const auto Tight=S.Snapshot();
    CHECK(!S.SetOption(2,2,S.Revision()) && !S.SetCapacity(true,S.Revision()));
    CHECK(S.Snapshot()==Tight && S.SetOption(0,1,S.Revision()));
    CHECK(S.GroceryBudget()==4 && S.SetOption(2,2,S.Revision()) && S.GroceryBudget()==0);
    CHECK(S.CartTotal()==34 && S.PartsCost()==106);
    Reload(S);
}

void Ship(Sim& S, bool Draft)
{
    CHECK(S.LiftCard(S.Revision()) && S.PackCard(S.Revision()));
    CHECK(!S.SetLook(7,false));
    if (Draft) CHECK(S.SetLook(S.JobIndex()+2,true) == (S.JobIndex()+1<S.JobCount()));
    CHECK(S.PrintLabel(S.Revision()) && S.TakeLabel(S.Revision()));
    CHECK(S.ApplyLabel(S.Revision()) && S.TakeParcel(S.Revision()));
    CHECK(S.StageBox(S.Revision()) && S.SchedulePickup(S.Revision()));
    const int Before=S.Cash();
    S.Advance(9.f);
    CHECK(S.Cash()==Before && !S.AtDestination());
    Reload(S);
    S.Advance(1.f);
    CHECK(S.Dispatch()==EDispatch::Collected);
}

void ZeroBalanceBridge()
{
    auto S=Equipped();
    CHECK(S.Offer(2,10,false,S.Revision()) && S.SetCapacity(true,S.Revision()));
    // $135 parts, $255 quote. Spend exactly $262 outside the company.
    CHECK(S.PartsReserve()==278 && S.GroceryBudget()==262);
    CHECK(S.BuyRailGear(1,S.Revision()) && S.BuyRailGear(2,S.Revision()));
    CHECK(S.ChangeGrocery(GoodHouseplant,2,S.Revision()));
    CHECK(S.ChangeGrocery(GoodRamen,1,S.Revision()));
    CHECK(S.ChangeGrocery(GoodCatFood,2,S.Revision()));
    CHECK(S.GroceryTotal()==47 && S.BuyGroceries(S.Revision()));
    CHECK(S.GroceryBudget()==0 && S.Cash()==278);
    const auto Locked=S.Snapshot();
    CHECK(!S.Offer(2,5,false,S.Revision()) && !S.Offer(2,0,true,S.Revision()));
    CHECK(!S.SetCapacity(false,S.Revision()) && !S.SetOption(0,2,S.Revision()));
    CHECK(S.Snapshot()==Locked);
    Reload(S);
    for (int I=0; I<3; ++I)
    {
        Assemble(S);
        CHECK(S.Cash()==(I==0 ? 143 : I==1 ? 263 : 0));
        if (!I) CHECK(S.CollectGroceries(S.Revision()));
        Reload(S);
        Ship(S,false);
        S.Advance(120.f);
        CHECK(S.BeginNextOrder(S.Revision()));
    }
    CHECK(S.Cash()==660 && S.Statement().Household==262);
    Reload(S);
}

void Campaign(bool Custom)
{
    constexpr int Stock[]={105,135,512,556,600};
    constexpr int BaseSale[]={189,249,660,740,770};
    constexpr int Memory[]={4,8,16,24,32};
    constexpr int CustomCost[]={164,196,579,625,625};
    constexpr int CustomSale[]={255,295,687,832,804};
    constexpr int Expanded[]={8,12,24,32,32};
    constexpr int Buyers[]={2,1,0,2,1}, Bids[]={10,25,15,20,25};
    constexpr int StudyPath[]={3,2,0,1,4};
    constexpr int Tech[]={0,264,396,429,495};
    Sim S=Equipped();
    int Revenue=0, Cost=0;
    for (int I=0; I<5; ++I)
    {
        CHECK(S.JobIndex()==I && S.ApprovedCount()==I && S.Starter()==(I<2));
        CHECK(S.Foundry().Generation==I+1 && S.Foundry().PendingLook==-1);
        CHECK(S.JobBoard(I).MemoryGB==Memory[I] && S.BuildSpec().Buyer==0);
        const int GB=Custom ? Expanded[I] : Memory[I];
        const int Price=Custom ? CustomSale[I] : BaseSale[I];
        const int Materials=Custom ? CustomCost[I] : Stock[I];
        if (Custom)
        {
            if (!I) CHECK(S.SetLook(1,false));
            CHECK(S.BuildSpec().Look==I+1 && S.BuildSpec().Tech==Tech[I]);
            CHECK(S.PriceLimit(Buyers[I])==Bids[I] && S.Offer(Buyers[I],Bids[I],false,S.Revision()));
            CHECK(S.SetCapacity(true,S.Revision())==(I<4));
            const int Choices[]={2,1,2,2,1,2};
            for (int J=0; J<6; ++J) CHECK(S.SetOption(J,Choices[J],S.Revision()));
        }
        CHECK(S.Capacity(I)==GB && S.BoardAt(S.Tier()).MemoryGB==GB);
        CHECK(S.PartsCost()==Materials && S.PriceFor(I)==Price && S.DealNet(I)==Price-Materials);
        Reload(S);
        Assemble(S);
        int Score=S.JobBoard(I).Score;
        if (Custom)
        {
            Score=(S.RequiredScore()*11+9)/10;
            S.OverrideBenchmarkScore(Score);
            CHECK(S.SetCraft(Craft::Known,S.Revision()) && S.CertifiedPremium()==54);
            S.RecordPeak(70+I,67,1460);
            CHECK(S.BuildSpec().Watts==70+I && S.RatingFor(I)==5);
        }
        CHECK(!S.PairUnlocked() && S.ProjectedProfit(S.Tier())==Price-Materials+(Custom?54:0));
        Ship(S,Custom);
        Cost+=Materials;
        Revenue+=Price+(Custom?54:0);
        CHECK(S.Cash()==540+Revenue-Cost && S.Statement().Revenue==Revenue);
        CHECK(S.Statement().CostOfSales==Cost && S.Statement().InProgress==0);
        CHECK(S.ApprovedCount()==I && !S.CanBeginNextOrder() && !S.PairUnlocked());
        CHECK(S.BuildSpec().Score==Score && S.LatestApproval().GB==(I ? S.Capacity(I-1) : 0));
        Reload(S);
        S.Advance(119.f);
        CHECK(S.BuyerTesting() && !S.BeginNextOrder(S.Revision()) && S.ApprovedCount()==I);
        if(Custom) CHECK(!S.Study(StudyPath[I],S.Revision()));
        S.Advance(1.f);
        CHECK(S.ApprovedCount()==I+1 && S.CanBeginNextOrder()==(I<4));
        CHECK(S.LatestApproval().GB==GB && S.LatestApproval().Score==Score);
        CHECK(S.LatestApproval().ApprovedAt==S.ElapsedSeconds() && S.JobCash(I+1)==S.Cash()+210);
        if(Custom)
        {
            const auto Sold=S.BuildSpec();
            const int Node=StudyPath[I];
            const auto V=S.Revision();
            CHECK(S.Credits()==2 && !S.Study(Node+5,V) && !S.Study(-1,V) && !S.Study(10,V));
            CHECK(S.Study(Node,V) && !S.Study(Node+5,V) && !S.Study(Node,S.Revision()));
            CHECK(S.Study(Node+5,S.Revision()) && !S.Credits() && S.BuildSpec()==Sold);
        }
        Reload(S);
        const unsigned Prior=S.Revision();
        CHECK(S.BeginNextOrder(Prior)==(I<4) && !S.BeginNextOrder(Prior));
        CHECK(S.Cash()==540+Revenue-Cost && S.LatestApproval().Score==Score);
    }
    CHECK(S.PairUnlocked() && S.Cash()==(Custom?1494:1240));
    CHECK(S.Foundry().Research==(Custom?1023:0));
    CHECK(S.StartPair(PairDrift,S.Revision()));
    Reload(S);
    S.Advance(65.f);
    CHECK(S.CollectPair(S.Revision()) && !S.CollectPair(S.Revision()));
    CHECK(S.Cash()==540+Revenue-Cost+260 && S.ApprovedCount()==5);
    Reload(S);
}

void LegacyDefaults()
{
    // Replicate CompanySave's default for records without a V33 tail.
    // Real byte-level migration remains a separate engine check.
    for (bool ShortCampaign : {false,true})
    {
        Sim S=ShortCampaign ? Sim{} : Sim::NewCompany(true);
        CHECK(S.Foundry()==FFoundry{} && S.Equipment().Spent()==0 && S.JobCount()==(ShortCampaign?3:5));
        const int FirstCost=ShortCampaign ? 512 : 105;
        const int Receipt=ShortCampaign ? 660 : 189;
        CHECK(S.PartsCost()==FirstCost && S.PriceFor(0)==Receipt);
        Assemble(S);
        CHECK(S.SetCraft(Craft::All,S.Revision()));
        Ship(S,false);
        S.Advance(120.f);
        CHECK(S.BeginNextOrder(S.Revision()));
        auto Legacy=S.Snapshot();
        Legacy.Product={};
        Sim Recovered;
        CHECK(Recovered.Restore(Legacy) && Recovered.Foundry()==FFoundry{});
        CHECK(Recovered.Cash()==750+Receipt+24-FirstCost);
        CHECK(Recovered.LatestApproval().Score==(ShortCampaign?18450:8400));
        CHECK(Recovered.LatestApproval().GB==(ShortCampaign?16:4));
        CHECK(Recovered.PartsCost()==(ShortCampaign?556:135) && Recovered.Credits()==2);
        CHECK(Recovered.Foundry().Fans(1)==2 && Recovered.CraftPremium(0)==24);
        Reload(Recovered);
    }
}

void DeferredResearch()
{
    auto S=Equipped();
    Assemble(S);
    Ship(S,false);
    auto Bad=S.Snapshot();
    Bad.Product.Research=1;
    Reject(S,Bad); // A receipt does not grant credits during customer testing.
    S.Advance(120.f);
    Bad=S.Snapshot();
    Bad.Product.Research=1<<7;
    Reject(S,Bad); // Two credits do not waive the prerequisite.
    CHECK(S.BeginNextOrder(S.Revision()));
    CHECK(S.SetCapacity(true,S.Revision()) && S.PartsCost()==165);
    CHECK(S.Study(3,S.Revision()) && S.PartsCost()==163);
    CHECK(S.BoardAt(S.Tier()).CostUSD==S.PartsCost());
    CHECK(S.BuildSpec().Tech==8 && S.BuyKit(S.Revision()));
    const auto Invoice=S.BuildSpec();
    CHECK(S.Study(2,S.Revision()) && S.Foundry().Research==12);
    CHECK(S.BuildSpec()==Invoice && S.CartTotal()==163 && S.PartsCost()==163 && !S.Credits());
    Reload(S);
}

void Ratings()
{
    // Matching a brief and doing the physical prep are independent stars.
    CHECK(FFoundry::Stars(0,0,0)==3 && FFoundry::Stars(0,0,Craft::All)==5);
    CHECK(FFoundry::Stars(1,0,Craft::All)==4 && FFoundry::Stars(1,0,Craft::All|Craft::Cool)==5);
    CHECK(FFoundry::Stars(1,1,Craft::All|Craft::Quiet)==4);
    CHECK(FFoundry::Stars(1,1,Craft::All|Craft::Fast)==5);
    CHECK(FFoundry::Stars(1,2,Craft::All|Craft::Fast)==4);
    CHECK(FFoundry::Stars(1,2,Craft::All|Craft::Quiet)==5);
    CHECK(FFoundry::Ceiling(1,3,0)==15 && FFoundry::Ceiling(1,4,0)==20);
}

void ProductFields()
{
    // Exercise the real field visitor, including its declared serialized size.
    struct Fields
    {
        int Data[FFoundry::Bytes/4]{};
        int Count=0;
        bool Reading=false;
        Fields& operator<<(int& Field)
        {
            CHECK(Count<FFoundry::Bytes/4);
            if (Reading) Field=Data[Count++];
            else Data[Count++]=Field;
            return *this;
        }
    } Archive;
    FFoundry Before;
    Before.Cards[0]={1,2,1,2,1,2,2,10,3,0,26,8400,64,60,1240,1};
    Before.Cards[4]={2,1,2,1,2,1,1,20,4,1023,16,21200,340,67,1800,0};
    Before.Apply(16);
    Before.Generation=5;
    Before.Research=1023;
    CHECK(Before.Valid(4,5));
    Before.Fields(Archive);
    CHECK(Archive.Count*4==FFoundry::Bytes);
    Archive.Count=0;
    Archive.Reading=true;
    FFoundry After;
    After.Fields(Archive);
    CHECK(After==Before && Archive.Count*4==FFoundry::Bytes);
}

void InvalidRecords()
{
    auto S = Equipped();
    auto Saved = S.Snapshot();
    const auto Corrupt = [&](auto Edit)
    {
        auto Bad = Saved;
        Edit(Bad.Product);
        Reject(S, Bad);
    };
    for (int Row=0; Row<6; ++Row)
        for (int Bad : {-1, 3}) Corrupt([&](FFoundry& F){ F.Cards[0].Choice(Row)=Bad; });
    Corrupt([](FFoundry& F){ F.Cards[0].Extra=2; });
    Corrupt([](FFoundry& F){ F.Cards[0].Buyer=3; });
    Corrupt([](FFoundry& F){ F.Cards[0].Declined=1; });
    Corrupt([](FFoundry& F){ F.Cards[0].Bid=4; });
    Corrupt([](FFoundry& F){ F.Cards[0].Bid=10; });
    Corrupt([](FFoundry& F){ F.Cards[0].Tech=1; });
    Corrupt([](FFoundry& F){ F.Cards[0].Look=1; });
    Corrupt([](FFoundry& F){ F.Cards[0].RPM=5001; });
    Corrupt([](FFoundry& F){ F.Cards[1].Cooler=1; });
    Corrupt([](FFoundry& F){ F.PendingLook=27; });
    Corrupt([](FFoundry& F){ F.Research=1; });
    Corrupt([](FFoundry& F){ F.Generation=6; });
    Saved.Cash++;
    Reject(S, Saved);
}
}

int main()
{
    int Errors=0;
    const auto Test = [&](const char* Name, auto Use)
    {
        try { Use(); std::printf("PASS %s\n", Name); }
        catch (const Failure& F) {
            ++Errors;
            std::fprintf(stderr,"FAIL %s at line %d: %s\n",Name,F.Line,F.Condition);
        }
    };
    Test("expanded pin", PinExpandedCard);
    Test("reopen packed card", ReopenPackedCard);
    Test("invalid saves", InvalidRecords);
    Test("1458 starter designs x three buyers", AllStarterQuotes);
    Test("offer and reserve limits", OffersAndLimits);
    Test("zero balance at retail checkout", ZeroBalanceBridge);
    Test("stock referrals", []{ Campaign(false); });
    Test("expanded campaign", []{ Campaign(true); });
    Test("legacy campaign defaults", LegacyDefaults);
    Test("deferred research", DeferredResearch);
    Test("buyer preferences", Ratings);
    Test("foundry field round trip", ProductFields);
    if (!Errors) std::puts("FOUNDRY_SCENARIOS_PASS");
    return Errors ? 1 : 0;
}
