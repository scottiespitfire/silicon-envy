#pragma once

#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <set>

namespace Vectra
{
    // One instance per host session. Serialize commands on the authority thread.
    // The transport supplies verified, nonzero player IDs and a fresh session ID.
    // The numbers below identify decisions. They do not authenticate a player.
    class FCoopAdmission
    {
    public:
        using Id = std::uint64_t;
        static constexpr std::uint32_t Protocol = 1;
        static constexpr std::size_t Capacity = 4;
        static constexpr double DefaultInviteSeconds = 120.;
        enum class EMode { Solo, Closed, Private, Public };
        enum class EJoin { Accepted, Closed, InvalidPlayer, Incompatible, Blocked, Duplicate, Stale, InviteRequired, Full, Expired };
        struct FView
        {
            Id Session, Revision;
            bool operator==(const FView&) const = default;
        };

        FCoopAdmission(Id Owner, Id Session, std::size_t Seats = Capacity)
            : Host(Owner), Limit(Seats), Current{Session, 1} {}
        EMode Mode() const { return Access; }
        FView View() const { return Current; }
        std::size_t SeatLimit() const { return Limit; }
        std::size_t Players() const { return Guests.size() + 1; }
        bool Listed() const { return Access == EMode::Public && Players() < Limit; }
        Id Seat(Id Player) const
        {
            const auto It = Guests.find(Player);
            return It == Guests.end() ? 0 : It->second;
        }

        // Local host actions only. Closed stops new admissions while retaining
        // the current party. Returning to Solo also releases every guest.
        bool SetMode(EMode Next)
        {
            if (!Host || !Current.Session || Next == Access || Next < EMode::Solo || Next > EMode::Public)
                return false;
            // Smaller trials are invitation-only. Invalid configurations stay solo.
            if (Limit < 2 || Limit > Capacity || (Next == EMode::Public && Limit != Capacity)) return false;
            if (Next == EMode::Closed && Access == EMode::Solo) return false;
            Invites.clear();
            if (Next == EMode::Solo) Guests.clear();
            Access = Next;
            ++Current.Revision;
            return true;
        }

        // Supply monotonic host seconds before processing each batch, including
        // while gameplay is paused. No peer clock or simulated day is involved.
        bool AdvanceTo(double Seconds)
        {
            if (!std::isfinite(Seconds) || Seconds < Now) return false;
            Now = Seconds;
            return true;
        }

        Id Invite(Id Player, double Lifetime = DefaultInviteSeconds)
        {
            if (Access != EMode::Private || !Player || Player == Host || Seat(Player) || Blocks.contains(Player) ||
                !std::isfinite(Lifetime) || Lifetime <= 0. || LastInvite == UINT64_MAX) return 0;
            const double Deadline = Now + Lifetime;
            if (!std::isfinite(Deadline) || Deadline <= Now) return 0;
            const Id Token = SessionId(++LastInvite);
            Invites[Player] = {Token, Deadline};
            return Token;
        }

        double SecondsLeft(Id Player, Id Invitation) const
        {
            const auto It = Invites.find(Player);
            if (It == Invites.end() || It->second.Token != Invitation || Now >= It->second.Deadline) return 0.;
            return It->second.Deadline - Now;
        }

        // Only an immediate local host action may withdraw the latest offer
        // unconditionally. Delayed actions must identify the exact offer.
        bool Revoke(Id Player) { return Invites.erase(Player) != 0; }
        bool Revoke(Id Player, Id Invitation)
        {
            return SecondsLeft(Player, Invitation) > 0. && Revoke(Player);
        }
        bool Decline(Id Player, Id Invitation) { return Revoke(Player, Invitation); }

        // Fetch the current view at join confirmation. An invitation belongs
        // to its recipient and original session. Refresh only the revision.
        // Full and incompatible attempts do not spend the invitation.
        EJoin Join(Id Player, std::uint32_t PeerProtocol, FView Expected, Id Invitation = 0)
        {
            if (Access != EMode::Private && Access != EMode::Public) return EJoin::Closed;
            if (!Player || Player == Host) return EJoin::InvalidPlayer;
            if (PeerProtocol != Protocol) return EJoin::Incompatible;
            if (Blocks.contains(Player)) return EJoin::Blocked;
            if (Seat(Player)) return EJoin::Duplicate;
            if (Expected != Current) return EJoin::Stale;
            if (Invitation)
            {
                const auto It = Invites.find(Player);
                if (It == Invites.end() || It->second.Token != Invitation) return EJoin::Stale;
                if (Now >= It->second.Deadline) return EJoin::Expired;
            }
            else if (Access == EMode::Private) return EJoin::InviteRequired;
            if (Players() >= Limit) return EJoin::Full;
            Invites.erase(Player);
            Guests.emplace(Player, SessionId(++Current.Revision));
            return EJoin::Accepted;
        }

        // Also used for departures. A delayed disconnect cannot evict a rejoin.
        bool Kick(Id Player, Id ExpectedSeat)
        {
            if (!ExpectedSeat || Seat(Player) != ExpectedSeat) return false;
            Guests.erase(Player);
            ++Current.Revision;
            return true;
        }

        bool Block(Id Player)
        {
            if (!Player || Player == Host || !Blocks.insert(Player).second) return false;
            Invites.erase(Player);
            Guests.erase(Player);
            ++Current.Revision;
            return true;
        }

    private:
        // Keep consecutive host sessions from reusing the same low decision
        // numbers. Remap the one zero result to the unused serial-zero value.
        // Full identity is still (session, decision), never a credential.
        Id SessionId(Id Serial) const
        {
            const Id Base = std::rotl(Current.Session, 32);
            return Serial == Base ? Base : Base ^ Serial;
        }
        struct FOffer { Id Token; double Deadline; };
        const Id Host;
        const std::size_t Limit;
        FView Current;
        EMode Access = EMode::Solo;
        double Now = 0.;
        Id LastInvite = 0;
        std::map<Id, Id> Guests;
        std::map<Id, FOffer> Invites;
        std::set<Id> Blocks;
    };
}
