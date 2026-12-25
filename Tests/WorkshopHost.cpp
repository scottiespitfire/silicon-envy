// Local QA adapter. Uses the real company model behind a private pair of
// inherited pipes. It has no listener, login provider or access to save files.
// The test coordinator owns the host clock and the mapping of peers to seats.
#include "SharedWorkshop.h"
#include <iostream>
#include <sstream>
#include <string>

using Workshop=Vectra::FSharedWorkshop;
using Gate=Vectra::FCoopAdmission;
using Action=Workshop::Action;
using Result=Workshop::Result;
using Station=Workshop::Station;
using Id=Workshop::Id;
constexpr Id Owner=1, Guest=2, Session=0x1192100000001ULL;

static const char* Outcome(Result Value)
{
    switch(Value)
    {
    case Result::Ok:return "ok";
    case Result::Busy:return "busy";
    case Result::Denied:return "denied";
    case Result::Stale:return "stale";
    case Result::Duplicate:return "duplicate";
    case Result::Invalid:return "invalid";
    }
    return "unknown";
}

static void Reply(Workshop& Room, const char* Status, Id Invite=0)
{
    const auto& S=Room.Company();
    auto& G=Room.Admission();
    // No local paths, personal data, party secrets or raw snapshots cross
    // the test boundary. The guest gets an explicit projection of this job.
    std::cout << Status << ' ' << G.View().Session << ' ' << Room.Revision()
        << ' ' << G.Seat(Guest) << ' ' << Room.Holder(Station::Desk)
        << ' ' << Room.Holder(Station::Bench) << ' ' << Room.Carrier()
        << ' ' << S.JobIndex() << ' ' << S.Cash() << ' ' << S.Equipment().Count()
        << ' ' << S.CartTotal() << ' ' << S.UnpackedCount() << ' ' << S.ChipsFitted()
        << ' ' << S.Fitted() << ' ' << S.GetOrder().Lab.LastScore()
        << ' ' << int(S.Kit()) << ' ' << int(S.Dispatch()) << ' ' << S.AtDestination()
        << ' ' << S.BuyerTesting() << ' ' << S.PickupSecondsLeft() << ' ' << Invite << std::endl;
}

int main()
{
    Workshop Room(Owner,Session);
    auto& G=Room.Admission();
    for (std::string Line;std::getline(std::cin,Line);)
    {
        std::istringstream In(Line);
        std::string Op;
        In >> Op;
        Id Seat=0,Token=0,Seq=0,Expected=0,Epoch=0;
        int Code=0,Arg=0;
        double Seconds=0;
        if (Op=="quit") return 0;
        if (Op=="view") Reply(Room,"ok");
        else if (Op=="invite") Reply(Room,"ok",G.Invite(Guest));
        else if (Op=="join" && In>>Epoch>>Token)
        {
            auto View=G.View();
            View.Session=Epoch;
            const auto Joined=G.Join(Guest,Gate::Protocol,View,Token);
            Reply(Room,Joined==Gate::EJoin::Accepted ? "ok" :
                Joined==Gate::EJoin::Expired ? "expired" : "denied");
        }
        else if (Op=="drop" && In>>Seat) Reply(Room,Room.Leave(Guest,Seat) ? "ok":"denied");
        else if (Op=="tick" && In>>Seconds) Reply(Room,Room.Advance(Seconds) ? "ok":"invalid");
        else if (Op=="solo")
        {
            G.SetMode(Gate::EMode::Solo);
            const auto Before=Room.Company().Snapshot();
            Vectra::FCompanySimulation Reopened;
            const bool Ok=Reopened.Restore(Before) && Reopened.Snapshot()==Before &&
                !Reopened.SchedulePickup(Reopened.Revision()) && Reopened.Cash()==Before.Cash &&
                !Room.Carrier() && !G.Listed() && G.Players()==1;
            Reply(Room,Ok ? "ok":"invalid");
        }
        else if ((Op=="host" || Op=="peer") && In>>Seat>>Epoch>>Seq>>Expected>>Code>>Arg &&
                 Code>=0 && Code<=int(Action::Next))
        {
            const auto Before=Room.Company().Snapshot();
            const auto A=static_cast<Action>(Code);
            const auto Who=Op=="host" ? Owner : Guest;
            const auto R=Room.Apply(Who,Seat,Epoch,Seq,Expected,A,Arg);
            if (R!=Result::Ok && Room.Company().Snapshot()!=Before) return 3;
            Reply(Room,Outcome(R));
        }
        else Reply(Room,"invalid");
    }
    return 0;
}
