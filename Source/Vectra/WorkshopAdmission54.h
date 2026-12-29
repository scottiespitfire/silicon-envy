#pragma once

#include "CoreMinimal.h"

namespace Vectra::PrivatePlay
{
    // Server-only policy. Identities MUST come from authenticated connections, never
    // from a packet, lobby name, client view, or console. Time is host monotonic time.
    // No session ownership transfer. Losing the company host closes the session.
    enum class EBenchRequest : uint8 { Take, Use, Release };
    enum class EDecision : uint8 { Accepted, Denied, StaleView, Duplicate, OutOfOrder, Busy };

    struct FSeat54
    {
        FGuid Epoch;
        uint64 Generation = 0;
        uint64 LastSequence = 0;
    };

    class FWorkshopAdmission54
    {
        struct FGuest
        {
            FSeat54 Seat;
            double Until = 0.;
            bool bOnline = false;
        };
        FString Owner;
        FGuid Epoch;
        uint64 Generation = 0;
        int32 Capacity = 0;
        TMap<FString, FGuest> Guests;
        FString Bench;
        double Clock = 0.;

    public:
        static constexpr double HeartbeatTimeout = 5.;
        static constexpr double RejoinWindow = 30.;
        static constexpr double InviteWindow = 60.;

        bool Open(const FString& Host, int32 TotalPlayers)
        {
            if (Epoch.IsValid() || Host.IsEmpty() || TotalPlayers < 2 || TotalPlayers > 4) return false;
            Owner = Host;
            Capacity = TotalPlayers;
            Epoch = FGuid::NewGuid();
            return true;
        }

        void Close()
        {
            Bench.Reset();
            Guests.Reset();
            Owner.Reset();
            Epoch.Invalidate();
            Capacity = 0;
            Clock = 0.;
        }

        bool Tick(double Now)
        {
            if (!Epoch.IsValid() || !FMath::IsFinite(Now) || Now < Clock) return false;
            Clock = Now;
            for (auto It = Guests.CreateIterator(); It; ++It)
            {
                FGuest& Guest = It.Value();
                if (Now < Guest.Until) continue;
                if (Guest.bOnline)
                {
                    if (Bench == It.Key()) Bench.Reset();
                    Guest.bOnline = false;
                    Guest.Until += RejoinWindow;
                }
                if (Now >= Guest.Until) It.RemoveCurrent();
            }
            return true;
        }

        // Only host UI can issue a grant. A Steam lobby invite alone grants no gameplay access.
        bool Invite(const FString& Id, double Now)
        {
            if (!Tick(Now) || Id.IsEmpty() || Id == Owner || Guests.Contains(Id) ||
                Guests.Num() >= Capacity - 1) return false;
            Guests.Add(Id).Until = Now + InviteWindow;
            return true;
        }

        void Revoke(const FString& Id)
        {
            if (Guests.Remove(Id) && Bench == Id) Bench.Reset();
        }

        // Attach only after verifying the provider account, reviewed build and live
        // lobby membership. Return a fresh seat with the previous sequence cursor.
        bool Attach(const FString& Id, double Now, FSeat54& Out)
        {
            Out = {};
            if (!Tick(Now)) return false;
            FGuest* Guest = Guests.Find(Id);
            if (!Guest || Guest->bOnline) return false;
            Guest->bOnline = true;
            Guest->Seat.Epoch = Epoch;
            Guest->Seat.Generation = ++Generation;
            Guest->Until = Now + HeartbeatTimeout;
            Out = Guest->Seat;
            return true;
        }

        bool Heartbeat(const FString& Id, const FSeat54& Seat, double Now)
        {
            if (!Tick(Now)) return false;
            FGuest* Guest = Guests.Find(Id);
            if (!Guest || !Guest->bOnline || Seat.Epoch != Epoch ||
                Seat.Generation != Guest->Seat.Generation) return false;
            Guest->Until = Now + HeartbeatTimeout;
            return true;
        }

        bool Detach(const FString& Id, const FSeat54& Seat, double Now)
        {
            if (!Heartbeat(Id, Seat, Now)) return false;
            FGuest& Guest = Guests.FindChecked(Id);
            Guest.bOnline = false;
            Guest.Until = Now + RejoinWindow;
            if (Bench == Id) Bench.Reset();
            return true;
        }

        bool HostUsingBench(bool bUsing, double Now)
        {
            if (!Tick(Now) || (!Bench.IsEmpty() && Bench != Owner)) return false;
            if (bUsing) Bench = Owner;
            else Bench.Reset();
            return true;
        }

        // One reliable, ordered stream per guest. Ack a consumed request even on
        // refusal. Never call gameplay on a retry. The host must still recheck
        // reach, tool state and simulation revision immediately before mutation.
        EDecision Request(const FString& Id, const FSeat54& Seat, double Now, uint64 Sequence,
            uint32 ObservedRevision, uint32 CurrentRevision, EBenchRequest Action)
        {
            if (!Tick(Now)) return EDecision::Denied;
            FGuest* Found = Guests.Find(Id);
            if (!Found || !Found->bOnline || Seat.Epoch != Epoch ||
                Seat.Generation != Found->Seat.Generation) return EDecision::Denied;
            FGuest& Guest = *Found;
            if (Sequence <= Guest.Seat.LastSequence) return EDecision::Duplicate;
            if (Sequence != Guest.Seat.LastSequence + 1) return EDecision::OutOfOrder;
            Guest.Seat.LastSequence = Sequence;
            Guest.Until = Now + HeartbeatTimeout;
            if (Action == EBenchRequest::Release && Bench == Id)
            {
                Bench.Reset();
                return EDecision::Accepted;
            }
            if (ObservedRevision != CurrentRevision) return EDecision::StaleView;
            if (Action == EBenchRequest::Take)
            {
                if (!Bench.IsEmpty()) return EDecision::Busy;
                Bench = Id;
                return EDecision::Accepted;
            }
            return Action == EBenchRequest::Use && Bench == Id ? EDecision::Accepted : EDecision::Denied;
        }
    };
}
