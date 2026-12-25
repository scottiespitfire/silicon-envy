#pragma once

#include <climits>
#include <cmath>

namespace Vectra
{
    // Stable route IDs for the save file. Jon finances Cedar's identical pair.
    inline constexpr int PairCedar = 0, PairDrift = 1, PairJon = 2, PairCount = 3;

    struct FPairQuote
    {
        int Upfront;    // Debit on signing
        int Sale;       // Gross buyer receipt for BOTH cards
        int Fee;        // Financing fee, if any
        int Credit;     // Amount actually credited at pickup
        int Profit;     // Credit less Upfront
        int BoardIndex; // Maya's approved 16 or 32 GB layout

        constexpr int PartnerCost() const { return Sale - Fee - Profit; }
    };

    // One founder, one production slot. Persist the fields individually.
    // A pre-referral company starts with the default empty record.
    struct FPairOrders
    {
        static constexpr double Duration = 60.;
        static constexpr int MaxOrders = 10000;
        static constexpr int CedarRun = 7; // One pilot and six optional repeats

        int Screening = -1;
        int Active = -1;
        int Last = -1;
        int CedarPaid = 0; // Includes pairs covered by Jon
        int JonPaid = 0;
        int DriftPaid = 0;
        double StartedAt = -1.;
        double LastPaidAt = -1.;

        bool operator==(const FPairOrders&) const = default;

        static constexpr FPairQuote Quote(int Route)
        {
            if (!IsRoute(Route)) return {0, 0, 0, 0, 0, -1};
            const int Cost = Route == PairDrift ? 1140 : 976;
            const int Sale = Route == PairDrift ? 1400 : 1190;
            const int Fee = Route == PairJon ? 50 : 0;
            const int Upfront = Route == PairJon ? 0 : Cost;
            const int Net = Sale - Cost - Fee;
            return {Upfront, Sale, Fee, Net + Upfront, Net, Route == PairDrift ? 2 : 0};
        }

        constexpr int Completed() const { return CountsValid() ? CedarPaid + DriftPaid : MaxOrders; }
        constexpr int RepeatsLeft() const { return (CedarRun - CedarPaid % CedarRun) % CedarRun; }
        // The first referral can wait while Cedar funds it. A signed pair
        // occupies the only slot. At seven Cedar receipts a fresh enquiry
        // replaces any unused one. No extra token is needed in version 7.
        constexpr bool FirstScreening() const { return CedarPaid < CedarRun && DriftPaid == 0; }
        constexpr int Profit() const
        {
            if (!CountsValid()) return 0;
            return (CedarPaid - JonPaid) * Quote(PairCedar).Profit + JonPaid * Quote(PairJon).Profit
                 + DriftPaid * Quote(PairDrift).Profit;
        }
        constexpr int CashDelta() const { return Profit() - Quote(Active).Upfront; }

        constexpr bool Available(int Route) const
        {
            return IsRoute(Route) && Active == -1 && Completed() < MaxOrders && Offered(Route);
        }
        constexpr bool CanStart(int Route, int Cash) const
        {
            return Available(Route) && Cash >= Quote(Route).Upfront && Cash <= INT_MAX - Quote(Route).Profit;
        }

        bool Start(int Route, int& Cash, double Now)
        {
            if (!Valid(Now) || !CanStart(Route, Cash) || Now + Duration <= Now) return false;
            if (Screening == -1) Screening = Route;
            Active = Route;
            StartedAt = Now;
            Cash -= Quote(Route).Upfront;
            return true;
        }

        double Remaining(double Now) const
        {
            if (!IsRoute(Active)) return 0.;
            if (!(Now >= StartedAt)) return Duration;
            return Now < StartedAt + Duration ? StartedAt + Duration - Now : 0.;
        }
        bool Ready(double Now) const
        {
            return IsRoute(Active) && std::isfinite(Now) && Now >= StartedAt + Duration;
        }

        // Production completion alone does not pay. The owner confirms the
        // handoff, even after a long calendar skip or a reload at the deadline.
        bool Collect(int& Cash, double Now)
        {
            if (!Valid(Now) || !Ready(Now) || Cash < 0 || Cash > INT_MAX - Quote(Active).Credit)
                return false;
            Cash += Quote(Active).Credit;
            if (Active == PairDrift) ++DriftPaid;
            else
            {
                ++CedarPaid;
                if (Active == PairJon) ++JonPaid;
            }
            Last = Active;
            LastPaidAt = Now;
            Active = -1;
            StartedAt = -1.;
            return true;
        }

        // Validate before using any counters from a save in the cash ledger.
        // UnlockedAt may be in the future for an untouched Maya shipment.
        bool Valid(double Now, double UnlockedAt = 0.) const
        {
            if (!std::isfinite(Now) || Now < 0. || !std::isfinite(UnlockedAt) || UnlockedAt < 0. || !CountsValid())
                return false;
            // Maya's delivery comparison uses a float clock. A referral may
            // open a few microseconds before the nominal double timestamp.
            constexpr double Tolerance = .00001;
            if (Active == -1)
            {
                if (StartedAt != -1.) return false;
            }
            else if (!IsRoute(Active) || Completed() == MaxOrders || !Offered(Active) ||
                     !(StartedAt >= 0. && StartedAt + Tolerance >= UnlockedAt && StartedAt >= LastPaidAt &&
                       StartedAt <= Now && StartedAt + Duration > StartedAt))
                return false;

            if (Completed() == 0)
                return Screening == Active && Last == -1 && LastPaidAt == -1.;
            if (!IsRoute(Screening) || !IsRoute(Last) ||
                !(LastPaidAt + Tolerance >= UnlockedAt + Completed() * Duration && LastPaidAt <= Now))
                return false;
            if (Completed() == 1 && Last != Screening) return false;
            const int Paid[] = {CedarPaid - JonPaid, DriftPaid, JonPaid};
            for (int I = 0; I < PairCount; ++I)
                if (Paid[I] < int(Screening == I) + int(Completed() > 1 && Last == I)) return false;

            // The first film can now be paid during the pilot run, even if
            // Screening records Cedar or Jon. Later films still require the
            // exact boundary. A last Cedar receipt cannot fund a prior film.
            if (CedarPaid == 0) return DriftPaid == 1;
            if (Last == PairDrift && CedarPaid >= CedarRun && RepeatsLeft() != 0) return false;
            const int EarlierRuns = (CedarPaid - int(Last != PairDrift)) / CedarRun;
            return DriftPaid <= 1 + EarlierRuns;
        }

    private:
        constexpr bool CountsValid() const
        {
            return CedarPaid >= 0 && CedarPaid <= MaxOrders && JonPaid >= 0 && JonPaid <= CedarPaid &&
                   DriftPaid >= 0 && DriftPaid <= MaxOrders - CedarPaid;
        }
        static constexpr bool IsRoute(int Route) { return Route >= 0 && Route < PairCount; }
        constexpr bool Offered(int Route) const
        {
            return Route != PairDrift || (Last != PairDrift && (FirstScreening() || RepeatsLeft() == 0));
        }
    };
}
