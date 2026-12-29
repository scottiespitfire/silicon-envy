#pragma once
#include "CoreMinimal.h"

// Deliberately absent from ordinary solo builds. The opt-in experiment is
// initialized by an explicit multiplayer action, never on startup or save load.
#if defined(VECTRA_LOBBY_LAB) && VECTRA_LOBBY_LAB && !UE_BUILD_SHIPPING
#include "OnlineSubsystem.h"
#include "OnlineSessionSettings.h"
#include "Interfaces/OnlineIdentityInterface.h"
#include "Interfaces/OnlineSessionInterface.h"

namespace Vectra::PrivatePlay
{
    // One adapter per local game instance. Inject the world-specific OSS, so a
    // second service can supply this boundary without touching company state.
    // Call Leave before discarding the adapter and keep it until Idle.
    class FWorkshopLobby54 final : public TSharedFromThis<FWorkshopLobby54>
    {
    public:
        enum class EState : uint8 { Idle, Creating, Hosting, Joining, Joined, Leaving, RetryLeave };

        static TSharedPtr<FWorkshopLobby54> Open(IOnlineSubsystem& Service, FName Provider,
            const FString& ReviewedCompatibility)
        {
            if (!IsInGameThread() || Provider.IsNone() || Service.GetSubsystemName() != Provider ||
                ReviewedCompatibility.IsEmpty() || ReviewedCompatibility.Len() > 64) return nullptr;
            auto Accounts = Service.GetIdentityInterface();
            auto Sessions = Service.GetSessionInterface();
            if (!Accounts || !Sessions || Accounts->GetLoginStatus(0) != ELoginStatus::LoggedIn ||
                Sessions->GetNamedSession(SessionName())) return nullptr;
            FUniqueNetIdPtr Local = Accounts->GetUniquePlayerId(0);
            if (!Local || !Local->IsValid()) return nullptr;
            TSharedPtr<FWorkshopLobby54> Lobby = MakeShareable(
                new FWorkshopLobby54(Accounts, Sessions, Local, ReviewedCompatibility));
            Lobby->Bind();
            return Lobby;
        }

        ~FWorkshopLobby54()
        {
            Sessions->ClearOnSessionUserInviteAcceptedDelegate_Handle(InviteHandle);
            Sessions->ClearOnCreateSessionCompleteDelegate_Handle(CreateHandle);
            Sessions->ClearOnJoinSessionCompleteDelegate_Handle(JoinHandle);
            Sessions->ClearOnDestroySessionCompleteDelegate_Handle(DestroyHandle);
        }

        EState State() const { return Phase; }

        bool Create(int32 Slots)
        {
            if (Slots < 2 || Slots > 4 || !CanStart()) return false;
            FOnlineSessionSettings Spec;
            Spec.bUsesPresence = Spec.bUseLobbiesIfAvailable = true;
            Spec.bShouldAdvertise = Spec.bIsLANMatch = Spec.bIsDedicated = false;
            Spec.bAllowInvites = Spec.bAllowJoinInProgress = true;
            Spec.bAllowJoinViaPresence = Spec.bAllowJoinViaPresenceFriendsOnly = false;
            Spec.bUseLobbiesVoiceChatIfAvailable = false;
            // Steam counts the host in public slots. Privacy comes from the flags above.
            Spec.NumPublicConnections = Slots;
            Spec.NumPrivateConnections = 0;
            Spec.Set(CompatibilityKey(), Compatibility, EOnlineDataAdvertisementType::ViaOnlineService);
            Pending.Reset();
            Phase = EState::Creating;
            if (Sessions->CreateSession(0, SessionName(), Spec)) return true;
            if (Phase == EState::Creating) Failed();
            return false;
        }

        bool SendInvite(const FUniqueNetId& Account) const
        {
            return Phase == EState::Hosting && SameAccount() && Account.IsValid() &&
                Account.GetType() == Local->GetType() && !(Account == *Local) &&
                Sessions->SendSessionInviteToFriend(0, SessionName(), Account);
        }

        // Invitation acceptance only stages an offer. The caller must show the
        // expected host and bind the exact lobby ID to a separate confirmation.
        const FOnlineSessionSearchResult* Offer() const
        {
            return Phase == EState::Idle && Pending.IsSet() && SameAccount() ? &Pending.GetValue() : nullptr;
        }

        bool ConfirmJoin(const FString& LobbyId, const FUniqueNetId& ExpectedOwner)
        {
            if (!CanStart() || !Pending.IsSet() || LobbyId.IsEmpty()) return false;
            const auto Candidate = Pending.GetValue();
            if (!Compatible(Candidate) ||
                !Candidate.GetSessionIdStr().Equals(LobbyId, ESearchCase::CaseSensitive) ||
                ExpectedOwner.GetType() != Local->GetType() ||
                !(ExpectedOwner == *Candidate.Session.OwningUserId)) return false;
            ExpectedHost = Candidate.Session.OwningUserId;
            ExpectedLobby = LobbyId;
            Pending.Reset();
            Phase = EState::Joining;
            if (Sessions->JoinSession(0, SessionName(), Candidate)) return true;
            if (Phase == EState::Joining) Failed();
            return false;
        }

        // Never travel, promote a host or load a save from a session callback.
        // An authorized network harness must separately validate the transport.
        bool Resolve(FString& Address) const
        {
            Address.Reset();
            if (Phase != EState::Joined || !SameAccount() || !SameLobby()) return false;
            FString Result;
            if (!Sessions->GetResolvedConnectString(SessionName(), Result) || Result.IsEmpty()) return false;
            Address = MoveTemp(Result);
            return true;
        }

        void Leave()
        {
            Pending.Reset();
            if (Phase == EState::Idle || Phase == EState::Leaving) return;
            if (Phase == EState::Creating || Phase == EState::Joining)
            {
                bCloseRequested = true;
                return;
            }
            if (!Sessions->GetNamedSession(SessionName())) { Reset(); return; }
            Phase = EState::Leaving;
            if (!Sessions->DestroySession(SessionName()) && Phase == EState::Leaving)
                Phase = EState::RetryLeave;
        }

    private:
        FWorkshopLobby54(IOnlineIdentityPtr Users, IOnlineSessionPtr Service, FUniqueNetIdPtr Player,
            const FString& Build) : Accounts(Users), Sessions(Service), Local(Player), Compatibility(Build) {}
        FWorkshopLobby54(const FWorkshopLobby54&) = delete;
        FWorkshopLobby54& operator=(const FWorkshopLobby54&) = delete;
        static FName SessionName() { return FName(TEXT("GameSession")); }
        static FName CompatibilityKey() { return FName(TEXT("SECOMPAT")); }

        bool SameAccount() const
        {
            const auto Current = Accounts->GetUniquePlayerId(0);
            return Current && Current->IsValid() && Current->GetType() == Local->GetType() &&
                *Current == *Local && Accounts->GetLoginStatus(0) == ELoginStatus::LoggedIn;
        }
        bool CanStart() const
        {
            return Phase == EState::Idle && SameAccount() && !Sessions->GetNamedSession(SessionName());
        }
        bool Compatible(const FOnlineSessionSearchResult& OfferResult) const
        {
            if (!OfferResult.IsValid()) return false;
            const auto& Host = OfferResult.Session.OwningUserId;
            const auto& Spec = OfferResult.Session.SessionSettings;
            FString Build;
            return Host->IsValid() && Host->GetType() == Local->GetType() && !(*Host == *Local) &&
                !Spec.bIsLANMatch && !Spec.bIsDedicated && !Spec.bShouldAdvertise &&
                !Spec.bAllowJoinViaPresence && !Spec.bAllowJoinViaPresenceFriendsOnly &&
                Spec.bUsesPresence && Spec.bUseLobbiesIfAvailable && Spec.bAllowInvites &&
                Spec.NumPublicConnections >= 2 && Spec.NumPublicConnections <= 4 &&
                Spec.NumPrivateConnections == 0 && Spec.BuildUniqueId == FOnlineSessionSettings().BuildUniqueId &&
                Spec.Get(CompatibilityKey(), Build) && Build.Equals(Compatibility, ESearchCase::CaseSensitive);
        }
        bool SameLobby() const
        {
            const auto* Named = Sessions->GetNamedSession(SessionName());
            return Named && ExpectedHost && Named->OwningUserId &&
                Named->OwningUserId->GetType() == ExpectedHost->GetType() &&
                *Named->OwningUserId == *ExpectedHost && Named->GetSessionIdStr().Equals(ExpectedLobby, ESearchCase::CaseSensitive);
        }
        void Reset()
        {
            ExpectedHost.Reset();
            ExpectedLobby.Reset();
            Pending.Reset();
            Phase = EState::Idle;
            bCloseRequested = false;
        }
        void Failed()
        {
            if (!Sessions->GetNamedSession(SessionName())) Reset();
            else { Phase = EState::RetryLeave; Leave(); }
        }
        void OnOffer(bool bOk, int32 ControllerId, FUniqueNetIdPtr User, const FOnlineSessionSearchResult& Candidate)
        {
            if (ControllerId != 0 || !CanStart()) return;
            Pending.Reset();
            if (bOk && User && User->GetType() == Local->GetType() && *User == *Local && Compatible(Candidate))
                Pending = Candidate;
        }
        void Created(FName Name, bool bOk)
        {
            if (Name != SessionName() || Phase != EState::Creating) return;
            if (!bOk) { Failed(); return; }
            Phase = EState::Hosting;
            if (bCloseRequested || !SameAccount()) Leave();
        }
        void Joined(FName Name, EOnJoinSessionCompleteResult::Type Result)
        {
            if (Name != SessionName() || Phase != EState::Joining) return;
            if (Result != EOnJoinSessionCompleteResult::Success) { Failed(); return; }
            Phase = EState::Joined;
            if (bCloseRequested || !SameAccount() || !SameLobby()) Leave();
        }
        void Left(FName Name, bool bOk)
        {
            if (Name != SessionName() || Phase != EState::Leaving) return;
            if (bOk || !Sessions->GetNamedSession(Name)) Reset();
            else Phase = EState::RetryLeave;
        }
        void Bind()
        {
            InviteHandle = Sessions->AddOnSessionUserInviteAcceptedDelegate_Handle(
                FOnSessionUserInviteAcceptedDelegate::CreateSP(AsShared(), &FWorkshopLobby54::OnOffer));
            CreateHandle = Sessions->AddOnCreateSessionCompleteDelegate_Handle(
                FOnCreateSessionCompleteDelegate::CreateSP(AsShared(), &FWorkshopLobby54::Created));
            JoinHandle = Sessions->AddOnJoinSessionCompleteDelegate_Handle(
                FOnJoinSessionCompleteDelegate::CreateSP(AsShared(), &FWorkshopLobby54::Joined));
            DestroyHandle = Sessions->AddOnDestroySessionCompleteDelegate_Handle(
                FOnDestroySessionCompleteDelegate::CreateSP(AsShared(), &FWorkshopLobby54::Left));
        }
        IOnlineIdentityPtr Accounts;
        IOnlineSessionPtr Sessions;
        FUniqueNetIdPtr Local;
        FString Compatibility;
        FUniqueNetIdPtr ExpectedHost;
        FString ExpectedLobby;
        TOptional<FOnlineSessionSearchResult> Pending;
        FDelegateHandle InviteHandle, CreateHandle, JoinHandle, DestroyHandle;
        EState Phase = EState::Idle;
        bool bCloseRequested = false;
    };
}
#endif
