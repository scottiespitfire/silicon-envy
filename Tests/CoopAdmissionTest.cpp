#include "CoopAdmission.h"

#include <cstdio>
#include <cstdlib>
#include <limits>

using Host = Vectra::FCoopAdmission;
using Mode = Host::EMode;
using Join = Host::EJoin;
constexpr auto Protocol = Host::Protocol;

// Keep checks active under NDEBUG as well.
#define CHECK(Expr) do { if (!(Expr)) { std::fprintf(stderr, "CoopAdmissionTest.cpp(%d) failed: %s\n", \
    __LINE__, #Expr); std::exit(EXIT_FAILURE); } } while (false)

static void PrivateParty()
{
    Host H(1, 100);
    CHECK(H.Mode() == Mode::Solo && !H.Listed() && H.Players() == 1);
    CHECK(!H.Invite(2) && H.Join(2, Protocol, H.View()) == Join::Closed);
    CHECK(!H.SetMode(static_cast<Mode>(99)) && H.Mode() == Mode::Solo);
    CHECK(H.SetMode(Mode::Private) && !H.Listed());
    CHECK(!H.Invite(0) && !H.Invite(1) && !H.Block(1) && !H.Block(0));
    const auto Before = H.View();
    const auto Invite = H.Invite(2);
    CHECK(Invite && H.Join(2, Protocol, Before) == Join::InviteRequired);
    CHECK(H.Join(3, Protocol, Before, Invite) == Join::Stale);
    CHECK(H.Join(2, Protocol + 1, Before, Invite) == Join::Incompatible);
    CHECK(H.View() == Before && H.Players() == 1);
    CHECK(H.Join(2, Protocol, Before, Invite) == Join::Accepted);
    CHECK(H.Join(2, Protocol, Before, Invite) == Join::Duplicate && !H.Invite(2));
    CHECK(H.Kick(2, H.Seat(2)));
    CHECK(H.Join(2, Protocol, H.View(), Invite) == Join::Stale);

    const auto Revoked = H.Invite(3);
    CHECK(Revoked && H.Revoke(3) && !H.Revoke(3));
    const auto Replacement = H.Invite(3);
    CHECK(Replacement && H.Join(3, Protocol, H.View(), Revoked) == Join::Stale);
    const auto Pending = H.Invite(4);
    CHECK(Pending && H.Join(3, Protocol, H.View(), Replacement) == Join::Accepted);
    const auto Previous = H.View();
    CHECK(H.SetMode(Mode::Closed) && H.Players() == 2 && H.Seat(3));
    CHECK(!H.Listed() && !H.Invite(4) && H.Join(4, Protocol, H.View(), Pending) == Join::Closed);
    CHECK(H.SetMode(Mode::Private) && !H.Listed());
    const auto Fresh = H.Invite(4);
    CHECK(Fresh && H.Join(4, Protocol, Previous, Fresh) == Join::Stale);
    CHECK(H.Join(4, Protocol, H.View(), Pending) == Join::Stale);
    CHECK(H.Join(4, Protocol, H.View(), Fresh) == Join::Accepted);
    CHECK(H.SetMode(Mode::Solo) && H.Players() == 1 && !H.Seat(3) && !H.Seat(4));
}

static void PublicParty()
{
    Host H(1, 200);
    CHECK(H.SetMode(Mode::Public) && H.Listed());
    CHECK(H.Join(0, Protocol, H.View()) == Join::InvalidPlayer);
    CHECK(H.Join(1, Protocol, H.View()) == Join::InvalidPlayer);
    CHECK(H.Join(2, Protocol, H.View()) == Join::Accepted);
    CHECK(H.Join(2, Protocol, H.View()) == Join::Duplicate);
    CHECK(H.Join(3, Protocol, H.View()) == Join::Accepted);
    const auto LastPlace = H.View();
    CHECK(H.Join(4, Protocol, LastPlace) == Join::Accepted);
    CHECK(H.Join(5, Protocol, LastPlace) == Join::Stale);
    CHECK(H.Join(5, Protocol, H.View()) == Join::Full);
    CHECK(H.Players() == 4 && !H.Listed() && !H.Seat(5));
    const auto OldSeat = H.Seat(2);
    CHECK(H.Kick(2, OldSeat) && H.Listed() && !H.Kick(2, OldSeat));
    CHECK(H.Join(2, Protocol, H.View()) == Join::Accepted);
    CHECK(H.Seat(2) != OldSeat && !H.Kick(2, OldSeat) && H.Players() == 4);
    CHECK(H.Block(2) && !H.Block(2) && !H.Seat(2) && H.Listed());
    CHECK(H.Join(2, Protocol, H.View()) == Join::Blocked);
    const auto OldListing = H.View();
    CHECK(H.SetMode(Mode::Closed) && !H.Listed());
    CHECK(H.SetMode(Mode::Private) && !H.Listed() && !H.Invite(2));
    CHECK(H.Join(5, Protocol, H.View()) == Join::InviteRequired);
    CHECK(H.SetMode(Mode::Public) && H.Listed());
    CHECK(H.Join(5, Protocol, OldListing) == Join::Stale);
    CHECK(H.SetMode(Mode::Solo) && !H.Listed() && H.Players() == 1);
    CHECK(H.Join(5, Protocol, H.View()) == Join::Closed);
    Host Restart(1, 201);
    CHECK(Restart.Mode() == Mode::Solo && Restart.SetMode(Mode::Public));
    CHECK(Restart.Join(5, Protocol, Host::FView{200, Restart.View().Revision}) == Join::Stale);
}

static void PrivateTrial()
{
    Host H(1, 300, 2);
    CHECK(H.Mode() == Mode::Solo && H.SeatLimit() == 2 && H.Players() == 1);
    CHECK(!H.SetMode(Mode::Public) && H.SetMode(Mode::Private) && !H.Listed());
    const auto Empty = H.View();
    const auto First = H.Invite(2);
    const auto Second = H.Invite(3);
    CHECK(First && Second && First != Second);
    CHECK(H.Join(2, Protocol, Empty, First) == Join::Accepted);
    const auto OldSeat = H.Seat(2);
    CHECK(OldSeat && H.Players() == H.SeatLimit());
    CHECK(H.Join(3, Protocol, Empty, Second) == Join::Stale);
    CHECK(H.Join(3, Protocol, H.View(), Second) == Join::Full && !H.Seat(3));
    CHECK(!H.SetMode(Mode::Public) && !H.Listed() && H.Mode() == Mode::Private);
    CHECK(H.Kick(2, OldSeat) && H.Join(2, Protocol, H.View(), First) == Join::Stale);
    CHECK(H.Join(3, Protocol, H.View(), Second) == Join::Accepted);
    CHECK(H.Block(3) && !H.Seat(3) && H.Players() == 1);
    CHECK(H.Join(3, Protocol, H.View(), Second) == Join::Blocked);
    const auto Return = H.Invite(2);
    CHECK(Return && Return != First && H.Join(2, Protocol, H.View(), Return) == Join::Accepted);
    CHECK(H.Seat(2) != OldSeat && !H.Kick(2, OldSeat));
    CHECK(H.AdvanceTo(1000.) && H.Seat(2)); // Expiry never evicts a guest.
    CHECK(H.SetMode(Mode::Solo) && H.Players() == 1 && !H.Seat(2));
    CHECK(H.SetMode(Mode::Private) && !H.Invite(3));
    CHECK(H.Join(2, Protocol, H.View(), Return) == Join::Stale);
    CHECK(!Host(1, 301, 1).SetMode(Mode::Private));
    CHECK(!Host(1, 301, 5).SetMode(Mode::Private));
}

static void DeadlinesAndRotation()
{
    Host H(1, 400, 2);
    constexpr double Infinity = std::numeric_limits<double>::infinity();
    constexpr double Nan = std::numeric_limits<double>::quiet_NaN();
    CHECK(H.SetMode(Mode::Private) && !H.AdvanceTo(-1.) && H.AdvanceTo(10.));
    const auto Before = H.View();
    const auto First = H.Invite(2, 5.);
    CHECK(First && H.SecondsLeft(2, First) == 5. && H.SecondsLeft(3, First) == 0.);
    CHECK(!H.AdvanceTo(Nan) && !H.AdvanceTo(Infinity) && H.AdvanceTo(10.));
    CHECK(!H.Invite(2, 0.) && !H.Invite(2, -1.) && !H.Invite(2, Nan) && !H.Invite(2, Infinity));
    CHECK(H.AdvanceTo(14.75) && H.SecondsLeft(2, First) == .25);
    CHECK(H.AdvanceTo(15.) && !H.AdvanceTo(14.) && H.SecondsLeft(2, First) == 0.);
    CHECK(H.Join(2, Protocol, Before, First) == Join::Expired && !H.Decline(2, First));
    CHECK(H.Join(3, Protocol, Before, First) == Join::Stale);

    const auto Offer = H.Invite(2);
    CHECK(Offer && H.SecondsLeft(2, Offer) == Host::DefaultInviteSeconds);
    CHECK(H.AdvanceTo(16.));
    const auto Newer = H.Invite(2, 2.);
    CHECK(Newer && Newer != Offer && !H.Decline(2, Offer) && !H.Revoke(2, Offer));
    CHECK(!H.Decline(3, Newer) && !H.Decline(2, 0));
    CHECK(H.Join(2, Protocol, Before, Offer) == Join::Stale);
    CHECK(H.Decline(2, Newer) && !H.Decline(2, Newer) && H.SecondsLeft(2, Newer) == 0.);
    CHECK(H.Join(2, Protocol, Before, Newer) == Join::Stale);
    const auto Revoked = H.Invite(2);
    CHECK(H.Revoke(2, Revoked) && !H.Revoke(2, Revoked));
    CHECK(H.Join(2, Protocol, Before, Revoked) == Join::Stale);
    const auto Live = H.Invite(2, 1.);
    CHECK(H.AdvanceTo(16.99) && H.View() == Before && H.Players() == 1);
    CHECK(H.Join(2, Protocol + 1, Before, Live) == Join::Incompatible);
    CHECK(H.Join(2, Protocol, Before, Live) == Join::Accepted);
    CHECK(H.SecondsLeft(2, Live) == 0. && !H.Decline(2, Live));
}

static void RestartedSession()
{
    Host Old(1, 500, 2), Fresh(1, 501, 2);
    CHECK(Old.SetMode(Mode::Private) && Fresh.SetMode(Mode::Private));
    const auto OldView = Old.View();
    const auto Used = Old.Invite(2);
    CHECK(Old.Join(2, Protocol, OldView, Used) == Join::Accepted);
    const auto Current = Fresh.Invite(2);
    CHECK(Current && Current != Used && !Fresh.Decline(2, Used));
    CHECK(Fresh.Join(2, Protocol, OldView, Current) == Join::Stale);
    CHECK(Fresh.Join(2, Protocol, Fresh.View(), Used) == Join::Stale);
    CHECK(Fresh.Join(2, Protocol, Fresh.View(), Current) == Join::Accepted);
    CHECK(!Fresh.Kick(2, Old.Seat(2)) && Fresh.Seat(2));
}

static void LastPrivateSeat()
{
    for (unsigned Winner : {4u,5u})
    {
        Host H(1,500+Winner);
        CHECK(H.SetMode(Mode::Private));
        for (unsigned Member : {2u,3u})
        {
            const auto Grant=H.Invite(Member);
            CHECK(Grant && H.Join(Member,Protocol,H.View(),Grant)==Join::Accepted);
        }
        const auto Other=9u-Winner;
        const auto A=H.Invite(Winner);
        const auto B=H.Invite(Other);
        const auto Shared=H.View();
        CHECK(H.Join(Winner,Protocol,Shared,A)==Join::Accepted);
        const auto Occupied=H.View();
        CHECK(H.Join(Winner,Protocol,Shared,A)==Join::Duplicate);
        CHECK(H.Join(Other,Protocol,Shared,B)==Join::Stale);
        CHECK(H.Join(Other,Protocol,Occupied,B)==Join::Full);
        CHECK(H.Players()==4 && H.Seat(Winner) && !H.Seat(Other) && H.View()==Occupied && !H.Listed());
        CHECK(H.Kick(Winner,H.Seat(Winner)));
        CHECK(H.Join(Other,Protocol,H.View(),B)==Join::Accepted);
        CHECK(H.Players()==4 && !H.Seat(Winner) && H.Seat(Other));
    }
}

int main()
{
    CHECK(!Host(0, 1).SetMode(Mode::Public) && !Host(1, 0).SetMode(Mode::Private));
    PrivateParty();
    PublicParty();
    PrivateTrial();
    LastPrivateSeat();
    DeadlinesAndRotation();
    RestartedSession();
    std::puts("Co-op admission policy passed");
}
