#include "GarageOrder.h"

#include <cstdio>
#include <cstdlib>
#include <tuple>

using Vectra::ECooler;
using Vectra::EFit;
using Vectra::ELoad;
using Vectra::ETune;
using Vectra::FGarageOrder;

static_assert(FGarageOrder::MemoryGB == 8 && FGarageOrder::BoardCost == 180);
static_assert(FGarageOrder::StandardCost == 20 && FGarageOrder::QuietCost == 50);
static_assert(FGarageOrder::DepositCost == 80);
static_assert(FGarageOrder::BasePrice == 265 && FGarageOrder::QuietBonus == 40);

// Keep commands and checks active even when the caller defines NDEBUG.
static void Check(bool Passed, const char* Expression, int Line)
{
    if (Passed) return;
    std::fprintf(stderr, "GarageOrderTest.cpp(%d) failed: %s\n", Line, Expression);
    std::exit(EXIT_FAILURE);
}
#define CHECK(Expr) Check((Expr), #Expr, __LINE__)

static auto State(const FGarageOrder& Order)
{
    return std::tuple{Order.Revision(), Order.Cash(), Order.Deposit(), Order.SecondBoardDue(),
        Order.HasBoard(), Order.Cooler(), Order.Fitted(), Order.Tune(), Order.Result(),
        Order.CanSell(), Order.Offer(), Order.Sold()};
}

static FGarageOrder BuyParts(ECooler Cooler)
{
    FGarageOrder Order;
    CHECK(Order.Cash() == 300 && !Order.HasBoard() && Order.Cooler() == ECooler::None);
    CHECK(Order.Deposit() == 0 && Order.SecondBoardDue() == 180 && !Order.Sold());
    const auto Empty = State(Order);
    const unsigned Start = Order.Revision();
    CHECK(!Order.BuyBoard(Start + 1));
    CHECK(!Order.BuyCooler(Cooler, Start));
    CHECK(!Order.ReserveSecond(Start));
    CHECK(!Order.FitNext(Start) && !Order.UndoFit(Start));
    CHECK(!Order.SetTune(ETune::Quiet, Start) && !Order.TestLoad(Start) && !Order.Sell(Start));
    CHECK(State(Order) == Empty);

    CHECK(Order.BuyBoard(Start));
    CHECK(Order.Cash() == 120 && Order.HasBoard() && Order.Revision() != Start);
    const auto BoardOnly = State(Order);
    const unsigned BoardRevision = Order.Revision();
    CHECK(!Order.BuyBoard(BoardRevision) && !Order.ReserveSecond(BoardRevision));
    CHECK(!Order.BuyCooler(Cooler, Start) && !Order.BuyCooler(ECooler::None, BoardRevision));
    CHECK(!Order.FitNext(BoardRevision) && !Order.TestLoad(BoardRevision));
    CHECK(State(Order) == BoardOnly);

    CHECK(Order.BuyCooler(Cooler, BoardRevision));
    CHECK(Order.Cooler() == Cooler && Order.Cash() == (Cooler == ECooler::Standard ? 100 : 70));
    const auto Purchased = State(Order);
    CHECK(!Order.BuyCooler(ECooler::Standard, Order.Revision()));
    CHECK(!Order.BuyCooler(ECooler::Quiet, Order.Revision()));
    CHECK(!Order.ReserveSecond(BoardRevision) && !Order.UndoFit(Order.Revision()));
    CHECK(State(Order) == Purchased);
    return Order;
}

static void Assemble(FGarageOrder& Order)
{
    constexpr EFit Stages[] = {EFit::BoardSeated, EFit::CoolerMounted, EFit::FanConnected};
    const int Cash = Order.Cash();
    CHECK(Order.Stage() == EFit::Unfitted);
    for (int Step = 0; Step < 3; ++Step)
    {
        const unsigned Before = Order.Revision();
        CHECK(Order.Fitted() == Step && !Order.CanSell() && Order.Offer() == 0);
        CHECK(!Order.SetTune(ETune::Quiet, Before) && !Order.TestLoad(Before) && !Order.Sell(Before));
        CHECK(Order.FitNext(Before) && !Order.FitNext(Before));
        CHECK(Order.Stage() == Stages[Step] && Order.Fitted() == Step + 1 && Order.Cash() == Cash);
    }
    CHECK(!Order.FitNext(Order.Revision()) && Order.Tune() == ETune::Stock);
    CHECK(Order.Result() == ELoad::Untested && !Order.Sell(Order.Revision()));
}

static void Load(FGarageOrder& Order, ELoad Result, int Offer)
{
    const int Cash = Order.Cash();
    const unsigned Before = Order.Revision();
    CHECK(Order.TestLoad(Before));
    CHECK(Order.Result() == Result && Order.Offer() == Offer && Order.Cash() == Cash);
    CHECK(Order.CanSell() == (Offer > 0) && !Order.Sell(Before));
    const auto Tested = State(Order);
    CHECK(!Order.TestLoad(Order.Revision()) && !Order.SetTune(Order.Tune(), Order.Revision()));
    CHECK(State(Order) == Tested);
    if (Result == ELoad::Failed)
    {
        CHECK(!Order.ThermalPass() && !Order.SmoothPass() && !Order.QuietPass());
        CHECK(!Order.Sell(Order.Revision()) && !Order.Sold() && Order.Cash() == Cash);
    }
    else
    {
        CHECK(Order.ThermalPass() && Order.SmoothPass());
        CHECK(Order.QuietPass() == (Result == ELoad::Quiet));
    }
}

static void SellOnce(FGarageOrder& Order, int ClosingCash, int Credit)
{
    const unsigned Before = Order.Revision();
    const int Offer = Order.Offer();
    CHECK(Order.CanSell() && Order.Sell(Before));
    CHECK(Order.Sold() && !Order.CanSell() && Order.Offer() == Offer && Order.Cash() == ClosingCash);
    CHECK(Order.Deposit() == Credit && Order.SecondBoardDue() == 180 - Credit);
    const auto Paid = State(Order);
    const unsigned Final = Order.Revision();
    CHECK(!Order.Sell(Before) && !Order.Sell(Final));
    CHECK(!Order.ReserveSecond(Final) && !Order.BuyBoard(Final) && !Order.BuyCooler(ECooler::Quiet, Final));
    CHECK(!Order.FitNext(Final) && !Order.UndoFit(Final));
    CHECK(!Order.SetTune(ETune::TooSlow, Final) && !Order.TestLoad(Final));
    CHECK(State(Order) == Paid);
}

static void StandardWithDeposit(bool ReserveAfterTest)
{
    auto Order = BuyParts(ECooler::Standard);
    if (ReserveAfterTest)
    {
        Assemble(Order);
        Load(Order, ELoad::Passed, 265);
    }
    const unsigned BeforeCredit = Order.Revision();
    CHECK(Order.ReserveSecond(Order.Revision()));
    CHECK(Order.Cash() == 20 && Order.Deposit() == 80 && Order.SecondBoardDue() == 100);
    const auto Reserved = State(Order);
    CHECK(!Order.ReserveSecond(Order.Revision()) && State(Order) == Reserved);
    if (!ReserveAfterTest)
    {
        Assemble(Order);
        Load(Order, ELoad::Passed, 265);
    }
    CHECK(Order.Result() == ELoad::Passed && Order.Offer() == 265 && !Order.Sell(BeforeCredit));
    SellOnce(Order, 285, 80);
}

static void StandardQuietSetting()
{
    auto Order = BuyParts(ECooler::Standard);
    Assemble(Order);
    CHECK(Order.SetTune(ETune::TooSlow, Order.Revision()));
    Load(Order, ELoad::Failed, 0);
    CHECK(Order.SetTune(ETune::Quiet, Order.Revision()));
    CHECK(Order.Result() == ELoad::Untested && !Order.CanSell());
    Load(Order, ELoad::Passed, 265);
    SellOnce(Order, 365, 0);
}

static void QuietCooler(bool UseQuietTune)
{
    auto Order = BuyParts(ECooler::Quiet);
    const auto BeforeDeposit = State(Order);
    CHECK(!Order.ReserveSecond(Order.Revision()) && State(Order) == BeforeDeposit);
    Assemble(Order);
    Load(Order, ELoad::Passed, 265);
    const unsigned StockPass = Order.Revision();
    CHECK(Order.SetTune(ETune::TooSlow, StockPass));
    CHECK(Order.Result() == ELoad::Untested && !Order.CanSell() && Order.Offer() == 0);
    CHECK(!Order.Sell(StockPass) && !Order.Sell(Order.Revision()));
    Load(Order, ELoad::Failed, 0);
    if (!UseQuietTune)
    {
        CHECK(Order.SetTune(ETune::Stock, Order.Revision()));
        Load(Order, ELoad::Passed, 265);
        SellOnce(Order, 335, 0);
        return;
    }
    CHECK(Order.SetTune(ETune::Quiet, Order.Revision()));
    Load(Order, ELoad::Quiet, 305);

    // Changing a tested assembly invalidates both the sale and the bonus.
    CHECK(Order.UndoFit(Order.Revision()) && Order.Fitted() == 2);
    CHECK(Order.Result() == ELoad::Untested && !Order.CanSell() && Order.Offer() == 0);
    CHECK(!Order.Sell(Order.Revision()) && !Order.TestLoad(Order.Revision()));
    CHECK(Order.FitNext(Order.Revision()) && !Order.Sell(Order.Revision()));
    CHECK(Order.Tune() == ETune::Quiet && Order.Result() == ELoad::Untested);
    Load(Order, ELoad::Quiet, 305);
    SellOnce(Order, 375, 0);
}

int main()
{
    StandardWithDeposit(false);
    StandardWithDeposit(true);
    StandardQuietSetting();
    QuietCooler(false);
    QuietCooler(true);
    std::puts("PASS - Garage order: $285 plus $80 credit, $365 standard, $335 quiet cooler on stock, $375 quiet pass.");
    return 0;
}
