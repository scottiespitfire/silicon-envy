#include "PairOrders.h"

#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <limits>

using namespace Vectra;

static void Check(bool Passed, const char* Expression, int Line)
{
    if (Passed) return;
    std::fprintf(stderr, "PairOrdersTest.cpp(%d) failed: %s\n", Line, Expression);
    std::exit(EXIT_FAILURE);
}
#define CHECK(Expr) Check((Expr), #Expr, __LINE__)

static void QuotesAndCash()
{
    // Validate every possible balance from an existing Home save, including
    // the post-pantry $0 case, against independent expected receipts.
    const int Upfront[] = {976, 1140, 0};
    const int Credit[] = {1190, 1400, 164};
    const int Net[] = {214, 260, 164};
    for (int Route = 0; Route < PairCount; ++Route)
    {
        const auto Q = FPairOrders::Quote(Route);
        CHECK(Q.PartnerCost() == (Route == PairDrift ? 1140 : 976));
        CHECK(Q.BoardIndex == (Route == PairDrift ? 2 : 0));
        CHECK(Q.Sale == (Route == PairDrift ? 1400 : 1190) && Q.Fee == (Route == PairJon ? 50 : 0));
        CHECK(Q.Upfront == Upfront[Route] && Q.Credit == Credit[Route] && Q.Profit == Net[Route]);
        for (int Opening = 0; Opening <= 1252; ++Opening)
        {
            FPairOrders Run;
            int Cash = Opening;
            const bool Funded = Opening >= Upfront[Route];
            CHECK(Run.CanStart(Route, Cash) == Funded);
            CHECK(Run.Start(Route, Cash, 123.25) == Funded);
            if (!Funded)
            {
                CHECK(Cash == Opening && Run == FPairOrders{} && Run.CanStart(PairJon, Cash));
                continue;
            }
            CHECK(Run.Active == Route && Run.Screening == Route && Run.Last == -1);
            CHECK(Cash == Opening - Upfront[Route] && Cash == Opening + Run.CashDelta());
            CHECK(Run.Profit() == 0 && Run.Completed() == 0 && Run.Remaining(123.25) == 60.);
            auto Pending = Run; // Simulate restore with no replay of the signing debit.
            CHECK(Pending.Valid(183.) && Pending.Remaining(183.) == .25 && !Pending.Ready(183.));
            for (int Other = 0; Other < PairCount; ++Other)
                CHECK(!Pending.Available(Other) && !Pending.Start(Other, Cash, 183.));
            CHECK(!Pending.Collect(Cash, 183.) && Pending == Run && Cash == Opening - Upfront[Route]);
            CHECK(Pending.Ready(183.25) && Pending.Remaining(183.25) == 0.);
            CHECK(Pending.Collect(Cash, 183.25) && Cash == Opening + Net[Route]);
            const auto Paid = Pending;
            CHECK(Paid.Valid(183.25, 123.25) && !Paid.Valid(183.25, 124.));
            CHECK(Paid.Active == -1 && Paid.StartedAt == -1. && Paid.LastPaidAt == 183.25);
            CHECK(Paid.Last == Route && Paid.Screening == Route && Paid.Completed() == 1);
            CHECK(Paid.Profit() == Net[Route] && Paid.CashDelta() == Net[Route]);
            CHECK(!Pending.Collect(Cash, 5000.) && Pending == Paid && Cash == Opening + Net[Route]);
        }
    }
}

static void RepeatAndRecover()
{
    FPairOrders Run;
    int Cash = 0;
    CHECK(Run.Valid(0.) && Run.Valid(10., 120.) && !Run.Collect(Cash, 10.));
    CHECK(Run.Start(PairJon, Cash, 0.) && Run.Valid(0.) && !Run.Valid(1., 1.));
    CHECK(Run.Ready(4320.) && Run.Completed() == 0 && Cash == 0); // Slept through the deadline.
    CHECK(Run.Collect(Cash, 4320.) && Cash == 164 && Run.LastPaidAt == 4320.);
    CHECK(Run.CedarPaid == 1 && Run.JonPaid == 1 && Run.RepeatsLeft() == 6);
    double Now = 4320.;
    for (int Order = 2; Order <= 7; ++Order)
    {
        CHECK(Run.Available(PairDrift) && !Run.CanStart(PairDrift, Cash) && Run.Available(PairJon));
        const int Route = Order == 7 ? PairCedar : PairJon;
        CHECK(Run.CanStart(PairCedar, Cash) == (Order == 7));
        const auto Last = Run;
        CHECK(Run.Start(Route, Cash, Now));
        CHECK(Run.Last == Last.Last && Run.LastPaidAt == Last.LastPaidAt && Run.Screening == PairJon);
        Now += 60.;
        CHECK(Run.Collect(Cash, Now) && Run.Valid(Now) && Run.RepeatsLeft() == 7 - Order);
    }
    CHECK(Cash == 1198 && Run.CedarPaid == 7 && Run.JonPaid == 6);
    CHECK(Run.Available(PairDrift) && Run.Start(PairDrift, Cash, Now) && Cash == 58);
    Cash -= 43; // A separate pantry order can spend only the remaining cash.
    Now += 60.;
    CHECK(Run.Collect(Cash, Now) && Cash == 1415 && Cash == Run.Profit() - 43);
    CHECK(Run.Valid(Now) && Run.Screening == PairJon && Run.Last == PairDrift);
    CHECK(!Run.Available(PairDrift) && Run.Available(PairCedar) && Run.Available(PairJon));
}

static void HeldScreening()
{
    // Collect the first Drift offer after any Cedar receipt, including
    // the point where an unclaimed screening is replaced, never banked.
    for (int Pilot : {PairCedar, PairJon})
    for (int SwitchAt = 1; SwitchAt <= 7; ++SwitchAt)
    {
        FPairOrders Jobs;
        int Cash = 1139;
        double Now = 0.;
        const auto Ship = [&](int Route)
        {
            CHECK(Jobs.Start(Route, Cash, Now) && Jobs.Valid(Now));
            const auto Signed = Jobs;
            CHECK(!Jobs.Start(PairDrift, Cash, Now) && Jobs == Signed);
            Now += 60.;
            CHECK(Jobs.Collect(Cash, Now) && Jobs.Valid(Now));
            CHECK(!Jobs.Collect(Cash, Now) && Cash == 1139 + Jobs.Profit());
        };
        CHECK(!Jobs.Start(PairDrift, Cash, Now));
        for (int C = 1; C <= 7; ++C)
        {
            Ship(C == 1 ? Pilot : PairCedar);
            CHECK(Jobs.Available(PairDrift) == (C <= SwitchAt || C == 7));
            if (C == SwitchAt || C == 7)
            {
                Ship(PairDrift);
                CHECK(!Jobs.Available(PairDrift) && !Jobs.Start(PairDrift, Cash, Now));
                CHECK(Jobs.Screening == Pilot && Jobs.RepeatsLeft() == 7 - C);
            }
        }
        CHECK(Jobs.DriftPaid == (SwitchAt == 7 ? 1 : 2));
        Ship(PairJon);
        CHECK(!Jobs.Available(PairDrift)); // Later pilots do not hold a film.
    }

    // Valid historical v7 records. A film at a later boundary could be
    // signed or passed over, even if the first one was never claimed.
    const FPairOrders Pending{PairJon, PairDrift, PairCedar, 7, 1, 0, 420., 420.};
    CHECK(Pending.Valid(420.) && !Pending.Available(PairDrift));
    const FPairOrders Passed{PairCedar, -1, PairJon, 8, 1, 0, -1., 480.};
    CHECK(Passed.Valid(480.) && !Passed.Available(PairDrift));
    auto Forged = Passed;
    Forged.DriftPaid = 1;
    Forged.Last = PairDrift;
    CHECK(!Forged.Valid(540.)); // A fresh film cannot be collected at eight.
    Forged.CedarPaid = 6;
    Forged.DriftPaid = 2;
    CHECK(!Forged.Valid(540.)); // Two films before the first full run.
    Forged.CedarPaid = 7;
    Forged.Last = PairJon;
    CHECK(!Forged.Valid(540.)); // The seventh Cedar was the most recent receipt.
}

static void ScreeningAndFreshEnquiries()
{
    // A film first leaves Cedar open for a different project. A new film
    // appears only after a complete school run, and it can be declined.
    for (int First : {PairCedar, PairDrift, PairJon})
    {
        FPairOrders Run;
        int Cash = 1252;
        double Now = 0.;
        for (int I = 0; I < FPairOrders::MaxOrders; ++I)
        {
            const bool Film = (Run.CedarPaid < 7 && Run.DriftPaid == 0) ||
                              (Run.CedarPaid % 7 == 0 && Run.Last != PairDrift);
            CHECK(Run.Available(PairDrift) == Film);
            const int Route = I == 0 ? First : Film && I % 3 ? PairDrift : I % 2 ? PairCedar : PairJon;
            CHECK(Run.Start(Route, Cash, Now) && Run.Valid(Now) && Cash == 1252 + Run.CashDelta());
            Now += 60.;
            CHECK(Run.Collect(Cash, Now) && Run.Valid(Now) && Run.Screening == First);
            CHECK(Run.Completed() == I + 1 && Cash == 1252 + Run.Profit());
        }
        CHECK(!Run.Available(PairJon) && !Run.Start(PairJon, Cash, Now));
    }
}

static void RejectCorruption()
{
    FPairOrders Run;
    int Cash = 1252;
    const double Invalid = std::numeric_limits<double>::quiet_NaN();
    const double Infinite = std::numeric_limits<double>::infinity();
    for (int Route : {INT_MIN, -1, PairCount, INT_MAX})
        CHECK(!Run.Start(Route, Cash, 0.) && Run.Quote(Route).BoardIndex == -1);
    for (double Now : {-1., Invalid, Infinite})
        CHECK(!Run.Valid(Now) && !Run.Start(PairJon, Cash, Now));
    CHECK(!Run.CanStart(PairJon, -1) && !Run.CanStart(PairCedar, INT_MAX));
    CHECK(Run == FPairOrders{} && Cash == 1252);
    CHECK(Run.Start(PairDrift, Cash, 0.) && Run.Collect(Cash, 60.));
    CHECK(!Run.Start(PairDrift, Cash, 60.) && Run.Start(PairCedar, Cash, 60.));
    CHECK(Run.Collect(Cash, 120.) && Run.Start(PairJon, Cash, 120.));
    CHECK(Run.Valid(180.) && !Run.Valid(119.));
    auto Bad = Run;
    Bad.DriftPaid = INT_MAX; CHECK(!Bad.Valid(180.));
    Bad = Run; Bad.CedarPaid = INT_MIN; CHECK(!Bad.Valid(180.));
    Bad = Run; Bad.JonPaid = 1; CHECK(!Bad.Valid(180.)); // Last receipt was self-funded.
    Bad = Run; Bad.Active = PairDrift; CHECK(!Bad.Valid(180.));
    Bad = Run; Bad.Screening = PairCedar; CHECK(!Bad.Valid(180.));
    Bad = Run; Bad.Last = PairDrift; CHECK(!Bad.Valid(180.));
    Bad = Run; Bad.StartedAt = 119.; CHECK(!Bad.Valid(180.));
    Bad = Run; Bad.LastPaidAt = 119.; CHECK(!Bad.Valid(180.));
    Bad = Run; Bad.StartedAt = Invalid; CHECK(!Bad.Valid(180.));
    Bad = Run; Bad.LastPaidAt = Infinite; CHECK(!Bad.Valid(180.));
    Bad = Run; Bad.Active = -1; CHECK(!Bad.Valid(180.));
    Bad = Run; Bad.Active = INT_MAX; CHECK(!Bad.Valid(180.));
    int Over = INT_MAX;
    CHECK(!Run.Collect(Over, 180.) && Over == INT_MAX && Run.Ready(180.));
    CHECK(!Run.Collect(Cash, Infinite) && !Run.Collect(Cash, Invalid));
}

int main()
{
    QuotesAndCash();
    RepeatAndRecover();
    HeldScreening();
    ScreeningAndFreshEnquiries();
    RejectCorruption();
    std::puts("PASS - 3759 pair quotes, pickup, recovery, repeat limits, fresh enquiries and snapshot validation.");
    return 0;
}
