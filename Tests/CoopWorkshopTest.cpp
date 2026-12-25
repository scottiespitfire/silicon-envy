#include "SharedWorkshop.h"

#include <cstdio>
#include <cstdlib>
#include <limits>
#include <source_location>

using namespace Vectra;
using Room = FSharedWorkshop;
using Id = Room::Id;
using A = Room::Action;
using R = Room::Result;
using S = Room::Station;
using Mode = FCoopAdmission::EMode;
using Join = FCoopAdmission::EJoin;
constexpr auto Protocol = FCoopAdmission::Protocol;
constexpr Id Owner = 10, Friend = 20, Other = 30, Session = 0x100000051ULL;

static void Check(bool Ok, std::source_location At = std::source_location::current())
{
    if (!Ok)
    {
        std::fprintf(stderr, "CoopWorkshopTest.cpp(%u) failed\n", At.line());
        std::exit(EXIT_FAILURE);
    }
}

static Id Admit(Room& W, Id Player)
{
    auto& Gate = W.Admission();
    const Id Invite = Gate.Invite(Player);
    Check(Invite && Gate.Join(Player, Protocol, Gate.View(), Invite) == Join::Accepted);
    Check(Gate.Seat(Player) && Gate.Players() == 2 && !Gate.Listed());
    return Gate.Seat(Player);
}

static void AdmissionAndRace()
{
    Room W(Owner, Session);
    auto& Gate = W.Admission();
    Check(Gate.Mode() == Mode::Private && Gate.SeatLimit() == 2 && !Gate.SetMode(Mode::Public));
    const Id Offer = Gate.Invite(Friend, 3.);
    const auto Initial = W.Revision();
    Check(!W.Advance(0.) && !W.Advance(-1.) && !W.Advance(std::numeric_limits<double>::infinity()));
    Check(!W.Advance(std::numeric_limits<double>::quiet_NaN()) && W.Company().ElapsedSeconds() == 0.);
    Check(W.Advance(2.75) && Gate.SecondsLeft(Friend, Offer) == .25 && W.Advance(.25));
    Check(Gate.Join(Friend, Protocol, Gate.View(), Offer) == Join::Expired && W.Revision() == Initial);
    const Id Pending = Gate.Invite(Other);
    const Id Seat = Admit(W, Friend);
    Check(Gate.Join(Other, Protocol, Gate.View(), Pending) == Join::Full && !Gate.Seat(Other));
    const Id BothSaw = W.Revision();
    Check(BothSaw != Initial);
    Check(W.Apply(Other, Seat, Session, 1, BothSaw, A::ClaimDesk) == R::Denied);
    Check(W.Apply(Friend, 0, Session, 1, BothSaw, A::ClaimDesk) == R::Denied);
    Check(W.Apply(Owner, Seat, Session, 1, BothSaw, A::ClaimDesk) == R::Denied);
    Check(W.Apply(Friend, Seat, Session + 1, 1, BothSaw, A::ClaimDesk) == R::Denied);
    Check(W.Apply(Friend, Seat, Session, 0, BothSaw, A::ClaimDesk) == R::Invalid);

    // Both send against one snapshot. The losing command cannot take the
    // station later by replaying the same sequence with a refreshed revision.
    Check(W.Apply(Owner, 0, Session, 1, BothSaw, A::ClaimDesk) == R::Ok);
    const Id Held = W.Revision();
    Check(W.Apply(Friend, Seat, Session, 1, BothSaw, A::ClaimDesk) == R::Stale);
    Check(W.Apply(Friend, Seat, Session, 1, Held, A::ClaimDesk) == R::Duplicate);
    Check(W.Apply(Friend, Seat, Session, 2, Held, A::ClaimDesk) == R::Busy);
    Check(W.Apply(Owner, 0, Session, 2, Held, A::ClaimBench) == R::Busy);
    Check(W.Revision() == Held && W.Holder(S::Desk) == Owner && !W.Holder(S::Bench));
    Check(W.Apply(Owner, 0, Session, 3, Held, A::Release) == R::Ok);
    Check(W.Apply(Friend, Seat, Session, 2, W.Revision(), A::ClaimDesk) == R::Duplicate);
    Check(W.Apply(Friend, Seat, Session, 4, W.Revision(), A::ClaimDesk) == R::Ok);
    Check(W.Apply(Friend, Seat, Session, 3, W.Revision(), A::Release) == R::Duplicate);
    Check(W.Holder(S::Desk) == Friend && W.Leave(Friend, Seat) && !W.Holder(S::Desk));
    Check(!W.Leave(Friend, Seat) && !W.Leave(Owner, 0));
}

static void FirstSale()
{
    Room W(Owner, Session);
    auto& Gate = W.Admission();
    const auto& Sim = W.Company();
    Id Guest = Friend, Seat = Admit(W, Guest), HostSeq = 0, GuestSeq = 0;
    auto Send = [&](Id Player, A What, R Expected = R::Ok, int Arg = 0,
                    std::source_location At = std::source_location::current())
    {
        const Id Before = W.Revision();
        const auto State = Sim.Snapshot();
        const auto Sequence = Player == Owner ? ++HostSeq : ++GuestSeq;
        const R Result = W.Apply(Player, Player == Owner ? 0 : Seat, Session, Sequence, Before, What, Arg);
        Check(Result == Expected, At);
        Check(W.Revision() == Before + (Result == R::Ok ? 1 : 0), At);
        if (Result != R::Ok) Check(State == Sim.Snapshot(), At);
    };
    auto Rejoin = [&](Id Player)
    {
        Check(!W.Holder(S::Bench) && !Gate.Seat(Guest) && !W.Leave(Guest, Seat));
        const auto OldSeat = Seat;
        Seat = Admit(W, Player);
        Check(Seat != OldSeat && !W.Leave(Guest, OldSeat));
        Check(W.Apply(Guest, OldSeat, Session, 999, W.Revision(), A::ClaimBench) == R::Denied);
        Guest = Player;
        GuestSeq = 0;
    };

    Check(Sim.Cash() == 750 && !Sim.Equipment().Count() && !W.Carrier());
    Send(Owner, A::BuyEquipment, R::Denied, EquipBench);
    Send(Guest, A::ClaimDesk);
    Send(Guest, A::BuyEquipment, R::Denied, EquipBench);
    Send(Guest, A::Release);
    Send(Owner, A::ClaimDesk);
    for (int I = 0; I < EquipmentCount; ++I) Send(Owner, A::BuyEquipment, R::Ok, I);
    Check(Sim.Equipment().Complete() && Sim.Cash() == 540);
    Send(Owner, A::Release);
    Send(Guest, A::ClaimDesk);
    Send(Guest, A::AddLine, R::Invalid, -1);
    Send(Guest, A::AddLine, R::Invalid, PartCount);
    for (int I = 0; I < PartCount; ++I) Send(Guest, A::AddLine, R::Ok, I);
    Check(Sim.CartReady() && Sim.CartCount(MemoryItem) == 2 && Sim.CartTotal() == 105);
    Send(Guest, A::AddLine, R::Invalid, MemoryItem);
    Send(Guest, A::Checkout, R::Denied);
    Send(Guest, A::Release);
    Send(Owner, A::ClaimDesk);
    Send(Owner, A::Checkout);
    Check(W.Apply(Owner, 0, Session, HostSeq, W.Revision(), A::Checkout) == R::Duplicate);
    Check(Sim.Cash() == 435 && Sim.Kit() == EKit::Ordered);
    const Id Ordered = W.Revision();
    Check(W.Advance(14.5) && W.Revision() == Ordered);
    Send(Guest, A::Unpack, R::Invalid);
    Check(W.Advance(.5) && W.Revision() != Ordered && Sim.Kit() == EKit::Delivered);
    for (int I = 0; I < PartCount; ++I) Send(Guest, A::Unpack);
    Check(Sim.Kit() == EKit::Stored && Sim.UnpackedCount() == Sim.Pieces());
    Send(Guest, A::TakeKit);
    Send(Owner, A::TakeKit, R::Busy);
    Send(Owner, A::SetDown, R::Denied);
    Check(W.Carrier() == Guest && W.Leave(Guest, Seat));
    Check(W.Carrier() == Owner && Sim.Kit() == EKit::Carried);
    Rejoin(Friend);
    Send(Guest, A::SetDown, R::Denied);
    Send(Owner, A::SetDown);
    Check(!W.Carrier() && Sim.Kit() == EKit::AtBench);

    Send(Guest, A::ClaimBench);
    Check(W.Holder(S::Desk) == Owner && W.Holder(S::Bench) == Guest);
    Send(Owner, A::Fit, R::Denied);
    Send(Guest, A::Fit);
    Send(Guest, A::Fit);
    Check(W.Apply(Guest, Seat, Session, GuestSeq, W.Revision(), A::Fit) == R::Duplicate);
    Check(Sim.ChipsFitted() == 1 && W.Leave(Guest, Seat));
    Send(Owner, A::Release);
    Send(Owner, A::ClaimBench);
    Send(Owner, A::Fit);
    Check(Sim.ChipsFitted() == 2);
    Send(Owner, A::Fit);
    Send(Owner, A::Fit);
    Send(Owner, A::Release);
    Rejoin(Friend);
    Send(Guest, A::Test, R::Denied);
    Send(Guest, A::ClaimBench);
    Send(Guest, A::Test);
    Check(W.Advance(5.) && W.Leave(Guest, Seat) && Sim.IsRunning());
    Check(W.Advance(7.) && !Sim.IsRunning() && Sim.MeetsSpec());
    Rejoin(Friend);
    Send(Guest, A::Lift, R::Denied);
    Send(Guest, A::ClaimBench);
    Send(Guest, A::Lift);
    Send(Owner, A::Pack, R::Denied);
    Check(Gate.Kick(Guest, Seat) && W.Carrier() == Owner && Sim.Dispatch() == EDispatch::Carrying);
    Rejoin(Friend);
    Send(Guest, A::Pack, R::Denied);
    Send(Owner, A::Pack);
    Send(Guest, A::Print, R::Denied);
    Send(Guest, A::ClaimDesk);
    Send(Guest, A::Print);
    Send(Guest, A::TakeLabel);
    Check(Gate.Block(Guest) && !Gate.Invite(Guest) && !W.Holder(S::Desk));
    Check(Sim.Dispatch() == EDispatch::LabelInHand && W.Carrier() == Owner);
    Rejoin(Other);
    Send(Guest, A::Stick, R::Denied);
    Send(Owner, A::Stick);
    Send(Guest, A::ClaimDesk);
    Send(Guest, A::TakeParcel);
    Check(Gate.SetMode(Mode::Solo) && !W.Holder(S::Desk) && W.Carrier() == Owner);
    Check(Sim.Dispatch() == EDispatch::Labelled && Gate.SetMode(Mode::Private));
    Rejoin(Other);
    Send(Guest, A::Stage, R::Denied);
    Send(Owner, A::Stage);
    Send(Guest, A::ClaimDesk);
    Send(Guest, A::Book, R::Denied);
    Send(Guest, A::Release);
    Send(Owner, A::ClaimDesk);
    Send(Owner, A::Book);
    Check(!W.Carrier() && Sim.Dispatch() == EDispatch::Scheduled);
    Check(W.Advance(9.75) && Sim.Cash() == 435 && W.Leave(Guest, Seat));
    Rejoin(Other);
    Check(W.Advance(.25) && Sim.Cash() == 584 && Sim.Dispatch() == EDispatch::Collected);
    Check(W.Apply(Owner, 0, Session, HostSeq, W.Revision(), A::Book) == R::Duplicate);
    Send(Owner, A::Book, R::Invalid);
    Send(Owner, A::Next, R::Invalid);
    const Id InTransit = W.Revision();
    Check(W.Advance(60.) && Sim.BuyerTesting() && W.Revision() != InTransit);
    const Id Testing = W.Revision();
    Check(W.Advance(60.) && Sim.CanBeginNextOrder() && W.Revision() != Testing);
    Send(Owner, A::Release);
    Send(Guest, A::ClaimDesk);
    Send(Guest, A::Next, R::Denied);
    Check(Gate.SetMode(Mode::Solo));
    Send(Owner, A::ClaimDesk);
    Send(Owner, A::Next);
    Check(Sim.Cash() == 584 && Sim.JobIndex() == 1 && Sim.Kit() == EKit::Empty && !W.Carrier());
}

int main()
{
    AdmissionAndRace();
    FirstSale();
    std::puts("PASS - private two-seat workshop, replay and recovery, one $149 credit, $584 for Nora");
}
