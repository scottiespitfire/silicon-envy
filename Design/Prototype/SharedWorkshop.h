#pragma once

#include "CoopAdmission.h"
#include "../../Source/Vectra/CompanySimulation.h"
#include <cmath>
#include <limits>

namespace Vectra
{
    // One serialized host command stream. The caller verifies the sender and
    // physical reach. Only the host manages admission, departures and time.
    class FSharedWorkshop
    {
    public:
        using Id = FCoopAdmission::Id;
        enum class Station { Desk, Bench };
        enum class Action
        {
            ClaimDesk, ClaimBench, Release, BuyEquipment, AddLine, Checkout, Unpack,
            TakeKit, SetDown, Fit, Test, Lift, Pack, Print, TakeLabel, Stick, TakeParcel, Stage, Book, Next
        };
        enum class Result { Ok, Busy, Denied, Stale, Invalid, Duplicate };

        FSharedWorkshop(Id Owner, Id Session) : Host(Owner), Gate(Owner, Session, 2)
        {
            Gate.SetMode(FCoopAdmission::EMode::Private);
        }

        FCoopAdmission& Admission() { return Gate; }
        const FCompanySimulation& Company() const { return Sim; }

        // A roster change also invalidates commands prepared before a handoff.
        Id Revision() const { return Changes + Gate.View().Revision; }
        Id Holder(Station Where) const
        {
            if (Where == Station::Desk) return Active(Desk) ? Desk.Player : 0;
            if (Where == Station::Bench) return Active(Bench) ? Bench.Player : 0;
            return 0;
        }
        Id Carrier() const
        {
            if (!Hands.Player) return 0;
            return Active(Hands) ? Hands.Player : Host;
        }

        // Locks and carry ownership depend on the original seat, even if the
        // host uses Block, Kick or Solo directly. A rejoin cannot inherit them.
        bool Leave(Id Player, Id Seat) { return Gate.Kick(Player, Seat); }

        bool Advance(double Seconds)
        {
            if (!(Seconds > 0.) || Seconds > (std::numeric_limits<float>::max)()) return false;
            const float Delta = static_cast<float>(Seconds);
            const double Next = Clock + Seconds;
            if (!(Delta > 0.f) || Next <= Clock || !Gate.AdvanceTo(Next)) return false;
            Clock = Next;
            const auto Before = Sim.Revision();
            const bool Testing = Sim.BuyerTesting(), Delivered = Sim.AtDestination();
            Sim.Advance(Delta);
            // Continuous progress should not invalidate every in-flight input.
            // Arrival and approval are derived from time, not model revisions.
            if (Before != Sim.Revision() || Testing != Sim.BuyerTesting() || Delivered != Sim.AtDestination())
                ++Changes;
            return true;
        }

        Result Apply(Id Player, Id Seat, Id Session, Id Sequence, Id ExpectedRevision, Action A, int Arg = 0)
        {
            const FSeat Sender{Player, Seat};
            if (!Session || Session != Gate.View().Session || !Active(Sender)) return Result::Denied;
            if (!Sequence) return Result::Invalid;
            // One guest seat at a time. Retire even a rejected request so it
            // cannot be replayed after a station becomes available.
            if (Player != Host && Seat != GuestSeat)
            {
                GuestSeat = Seat;
                GuestSequence = 0;
            }
            Id& Last = Player == Host ? HostSequence : GuestSequence;
            if (Sequence <= Last) return Result::Duplicate;
            Last = Sequence;
            if (ExpectedRevision != Revision()) return Result::Stale;

            const Result Outcome = Execute(Sender, A, Arg);
            if (Outcome == Result::Ok) ++Changes;
            return Outcome;
        }

    private:
        struct FSeat { Id Player = 0, Token = 0; };
        bool Active(FSeat Who) const
        {
            if (!Who.Player) return false;
            if (Who.Player == Host) return Who.Token == 0;
            return Who.Token && Gate.Seat(Who.Player) == Who.Token;
        }

        Result Execute(FSeat Sender, Action A, int Arg)
        {
            const Id Player = Sender.Player;
            const bool AtDesk = Holder(Station::Desk) == Player;
            const bool AtBench = Holder(Station::Bench) == Player;
            if (A == Action::ClaimDesk || A == Action::ClaimBench)
            {
                const bool WantDesk = A == Action::ClaimDesk;
                if (AtDesk || AtBench || Holder(WantDesk ? Station::Desk : Station::Bench)) return Result::Busy;
                (WantDesk ? Desk : Bench) = Sender;
                return Result::Ok;
            }
            if (A == Action::Release)
            {
                if (!AtDesk && !AtBench) return Result::Denied;
                (AtDesk ? Desk : Bench) = {};
                return Result::Ok;
            }

            const bool HostOnly = A == Action::BuyEquipment || A == Action::Checkout ||
                A == Action::Book || A == Action::Next;
            if (HostOnly && Player != Host) return Result::Denied;
            if (!AtDesk && (HostOnly || A == Action::AddLine || A == Action::Print)) return Result::Denied;
            if (!AtBench && (A == Action::Fit || A == Action::Test || A == Action::Lift)) return Result::Denied;
            const bool Take = A == Action::TakeKit || A == Action::Lift ||
                A == Action::TakeLabel || A == Action::TakeParcel;
            const bool Put = A == Action::SetDown || A == Action::Pack || A == Action::Stick || A == Action::Stage;
            if (Take && Carrier()) return Result::Busy;
            if (Put && Carrier() != Player) return Result::Denied;

            const unsigned Version = Sim.Revision();
            bool Done = false;
            switch (A)
            {
            case Action::BuyEquipment: Done = Sim.PurchaseEquipment(Arg, Version); break;
            case Action::AddLine:
                if (Arg < 0 || Arg >= PartCount) return Result::Invalid;
                Done = Sim.ChangeCart(Arg, Sim.Required(Arg) - Sim.CartCount(Arg), Version);
                break;
            case Action::Checkout:   Done = Sim.Checkout(Version); break;
            case Action::Unpack:     Done = Sim.UnpackOne(Version); break;
            case Action::TakeKit:    Done = Sim.TakeKit(Version); break;
            case Action::SetDown:    Done = Sim.SetDown(Version); break;
            case Action::Fit:        Done = Sim.FitNext(Version); break;
            case Action::Test:       Done = Sim.StartBenchmark(Version); break;
            case Action::Lift:       Done = Sim.LiftCard(Version); break;
            case Action::Pack:       Done = Sim.PackCard(Version); break;
            case Action::Print:      Done = Sim.PrintLabel(Version); break;
            case Action::TakeLabel:  Done = Sim.TakeLabel(Version); break;
            case Action::Stick:      Done = Sim.ApplyLabel(Version); break;
            case Action::TakeParcel: Done = Sim.TakeParcel(Version); break;
            case Action::Stage:      Done = Sim.StageBox(Version); break;
            case Action::Book:       Done = Sim.SchedulePickup(Version); break;
            case Action::Next:       Done = Sim.BeginNextOrder(Version); break;
            default: return Result::Invalid;
            }
            if (!Done) return Result::Invalid;
            if (Take) Hands = Sender;
            if (Put) Hands = {};
            return Result::Ok;
        }

        const Id Host;
        FCoopAdmission Gate;
        FCompanySimulation Sim = FCompanySimulation::NewCompany();
        FSeat Desk, Bench, Hands;
        Id Changes = 0, HostSequence = 0, GuestSeat = 0, GuestSequence = 0;
        double Clock = 0.;
    };
}
