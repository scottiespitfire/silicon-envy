#include "VectraLab.h"
#include "OCIClient.h"
#include "VisitFounder.h"
#include "WorkshopPawn.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "HAL/PlatformTime.h"
#include "Misc/Base64.h"

void AVectraLab::HandleOnlineEvent(const TSharedPtr<FJsonObject>& Event)
{
    if (!Event.IsValid() || !OnlineSession.IsValid()) return;
    FString Kind;
    if (!Event->TryGetStringField(TEXT("type"),Kind)) return;
    if (Kind==TEXT("error"))
    {
        OnlineReleasing.Reset();
        return;
    }
    if (Kind==TEXT("lease_update"))
    {
        FString Resource;
        if (Event->TryGetStringField(TEXT("resource"),Resource))
        {
            FString Holder;
            if (!Event->TryGetStringField(TEXT("used_by"),Holder) ||
                Holder!=OnlineSession->PlayerId)
                OnlineLeases.Remove(Resource);
            if (!OnlineLeases.Contains(Resource)) OnlineReleasing.Remove(Resource);
        }
        return;
    }
    if (Kind==TEXT("object_state"))
    {
        const FString Resource=Event->GetStringField(TEXT("resource"));
        const int32 Updated=Event->GetIntegerField(TEXT("revision"));
        OnlineObjectRevisions.Add(Resource,Updated);
        if (Event->HasField(TEXT("released")) && Event->GetBoolField(TEXT("released")))
        {
            OnlineReleasing.Remove(Resource);
            OnlineLeases.Remove(Resource);
        }
        const TSharedPtr<FJsonObject>* State=nullptr;
        if (Event->TryGetObjectField(TEXT("state"),State) && State && State->IsValid())
        {
            // The same validated company snapshot used by the existing co-op
            // is replicated once when an interactable is exited, never per screw.
            FString Sender;
            Event->TryGetStringField(TEXT("owner"),Sender);
            FString Encoded;
            if (Sender!=OnlineSession->PlayerId &&
                (*State)->TryGetStringField(TEXT("company_state_b64"),Encoded))
            {
                TArray<uint8> Data;
                Vectra::FCompanySave Remote;
                if (FBase64::Decode(Encoded,Data) &&
                    Vectra::DecodeVisit(Data,Remote) && Mode &&
                    Mode->Simulation.Restore(Remote.State))
                {
                    Home.FollowRoom(Remote.HomeBits,Home.TVChannel());
                    bRigConnected=Remote.bRigConnected;
                    bCartonOpen=Remote.bCartonOpen;
                    bHarborOn=Remote.Work.FanOn!=0;
                    WaitingEquipment=Remote.Work.Delivery;
                    SyncWorkshop();
                }
            }
            bool Flag=false;
            if (Resource.StartsWith(TEXT("box:inbound:")) && (*State)->TryGetBoolField(TEXT("carton_open"),Flag))
                bCartonOpen=Flag;
            if (Resource==TEXT("room:patio") && (*State)->TryGetBoolField(TEXT("patio_open"),Flag))
                bPatioOpen=Flag;
            if (Resource==TEXT("room:window") && (*State)->TryGetBoolField(TEXT("window_open"),Flag))
                bWindowOpen=Flag;
        }
        return;
    }
    if (Kind==TEXT("player_left"))
    {
        const FString Id=Event->GetStringField(TEXT("player_id"));
        if (auto* Body=OnlineBodies.Find(Id))
            if (Body->IsValid()) (*Body)->Clear();
        OnlineBodies.Remove(Id);
        OnlinePoses.Remove(Id);
        return;
    }
    if (Kind==TEXT("player_pose"))
    {
        const FString Id=Event->GetStringField(TEXT("player_id"));
        if (Id.IsEmpty() || Id==OnlineSession->PlayerId) return;
        const TSharedPtr<FJsonObject>* PosePtr=nullptr;
        if (!Event->TryGetObjectField(TEXT("pose"),PosePtr) || !PosePtr || !PosePtr->IsValid()) return;
        const auto& Pose=*PosePtr;
        double X=0.,Y=0.,Z=0.,Yaw=0.,Pitch=0.;
        if (!Pose->TryGetNumberField(TEXT("x"),X) || !Pose->TryGetNumberField(TEXT("y"),Y) ||
            !Pose->TryGetNumberField(TEXT("z"),Z) || !Pose->TryGetNumberField(TEXT("yaw"),Yaw) ||
            !Pose->TryGetNumberField(TEXT("pitch"),Pitch)) return;
        const FVector Eye(X,Y,Z);
        if (Eye.ContainsNaN()) return;
        const FRotator Look(Pitch,Yaw,0.);
        const double Now=FPlatformTime::Seconds();
        auto& Remote=OnlinePoses.FindOrAdd(Id);
        Remote.PreviousEye=Remote.Ready ? Remote.CurrentEye : Eye;
        Remote.PreviousLook=Remote.Ready ? Remote.CurrentLook : Look;
        Remote.PreviousTime=Remote.Ready ? Remote.CurrentTime : Now-.0833;
        Remote.CurrentEye=Eye;
        Remote.CurrentLook=Look;
        Remote.CurrentTime=Now;
        Remote.Ready=true;
        return;
    }
    if (Kind==TEXT("snapshot"))
    {
        OnlineLeases.Reset();
        OnlineReleasing.Reset();
        const TSharedPtr<FJsonObject>* Locks=nullptr;
        if (Event->TryGetObjectField(TEXT("locks"),Locks) && Locks && Locks->IsValid())
            for (const auto& Entry:(*Locks)->Values)
            {
                const TSharedPtr<FJsonObject> L=Entry.Value->AsObject();
                FString Owner;
                if (L.IsValid() && L->TryGetStringField(TEXT("owner"),Owner) &&
                    Owner==OnlineSession->PlayerId)
                    OnlineLeases.Add(Entry.Key);
            }
        const TSharedPtr<FJsonObject>* Objects=nullptr;
        if (Event->TryGetObjectField(TEXT("objects"),Objects) && Objects && Objects->IsValid())
        {
            TArray<TPair<FString,TSharedPtr<FJsonObject>>> Ordered;
            for (const auto& Entry:(*Objects)->Values)
                if (Entry.Value->AsObject().IsValid())
                    Ordered.Emplace(Entry.Key,Entry.Value->AsObject());
            Ordered.Sort([](const auto& A,const auto& B)
            {
                double RevisionA=0.,RevisionB=0.;
                A.Value->TryGetNumberField(TEXT("session_revision"),RevisionA);
                B.Value->TryGetNumberField(TEXT("session_revision"),RevisionB);
                return RevisionA<RevisionB;
            });
            for (const auto& Entry:Ordered)
            {
                const auto& Value=Entry.Value;
                auto StateEvent=MakeShared<FJsonObject>();
                StateEvent->SetStringField(TEXT("type"),TEXT("object_state"));
                StateEvent->SetStringField(TEXT("resource"),Entry.Key);
                StateEvent->SetNumberField(TEXT("revision"),Value->GetIntegerField(TEXT("revision")));
                double Sequence=0.;
                Value->TryGetNumberField(TEXT("session_revision"),Sequence);
                StateEvent->SetNumberField(TEXT("session_revision"),Sequence);
                StateEvent->SetObjectField(TEXT("state"),Value->GetObjectField(TEXT("state")));
                HandleOnlineEvent(StateEvent);
            }
        }
        // Late join: after credentials are accepted the server supplies all
        // active poses and resource leases. The game supplies the full save
        // from the initial-save endpoint before applying live updates.
        const TSharedPtr<FJsonObject>* Poses=nullptr;
        if (Event->TryGetObjectField(TEXT("poses"),Poses) && Poses && Poses->IsValid())
        {
            for (const auto& Entry : (*Poses)->Values)
            {
                if (Entry.Key==OnlineSession->PlayerId) continue;
                auto Pose=Entry.Value->AsObject();
                if (!Pose.IsValid()) continue;
                auto Msg=MakeShared<FJsonObject>();
                Msg->SetStringField(TEXT("type"),TEXT("player_pose"));
                Msg->SetStringField(TEXT("player_id"),Entry.Key);
                Msg->SetObjectField(TEXT("pose"),Pose);
                HandleOnlineEvent(Msg);
            }
        }
    }
}

void AVectraLab::CommitOnlineLease(const FString& Resource)
{
    if (!OnlineLeases.Contains(Resource) || OnlineReleasing.Contains(Resource) ||
        !OnlineSession.IsValid() || !OnlineSession->Connected() || !Mode) return;
    const auto& Sim=Mode->Simulation;
    TSharedPtr<FJsonObject> State=MakeShared<FJsonObject>();
    State->SetNumberField(TEXT("simulation_revision"),double(Sim.Revision()));
    State->SetNumberField(TEXT("job"),double(Sim.JobIndex()));
    State->SetNumberField(TEXT("kit"),double(int32(Sim.Kit())));
    State->SetNumberField(TEXT("dispatch"),double(int32(Sim.Dispatch())));
    State->SetNumberField(TEXT("cash"),double(Sim.Cash()));
    State->SetNumberField(TEXT("chips"),double(Sim.ChipsFitted()));
    State->SetBoolField(TEXT("carton_open"),bCartonOpen);
    State->SetBoolField(TEXT("patio_open"),bPatioOpen);
    State->SetBoolField(TEXT("window_open"),bWindowOpen);
    TArray<uint8> Snapshot;
    if (Vectra::EncodeVisit(CaptureCompany(),Snapshot))
        State->SetStringField(TEXT("company_state_b64"),FBase64::Encode(Snapshot));
    OnlineReleasing.Add(Resource);
    OnlineSession->CommitAndRelease(Resource,OnlineObjectRevisions.FindRef(Resource),State);
    // Retain ownership until the server sends the committed unlock.
}

void AVectraLab::TickOnline()
{
    if (!OnlineSession.IsValid()) return;
    if (!OnlineSession->Connected())
    {
        OnlineSession->Reconnect();
        return; // Fail closed: no gameplay interactions while offline.
    }
    if (!Walker || !PlayerOwner || !GetWorld() || !Office) return;
    if (!bTitle && !bSettings)
    {
        const FRotator Facing=PlayerOwner->GetControlRotation();
        OnlineSession->SendPose(Walker->EyeLocation(),Facing.Yaw,Facing.Pitch);
    }
    const double Now=FPlatformTime::Seconds();
    if (Now>=NextOnlineLeaseRenew)
    {
        NextOnlineLeaseRenew=Now+4.;
        for (const FString& Resource : OnlineLeases)
            OnlineSession->RenewLease(Resource);
    }
    for (auto& Entry : OnlinePoses)
    {
        const auto& P=Entry.Value;
        if (!P.Ready) continue;
        if (Now-P.CurrentTime>5.)
        {
            if (auto* Body=OnlineBodies.Find(Entry.Key))
                if (Body->IsValid()) (*Body)->Clear();
            continue;
        }
        TSharedPtr<FVisitFounder>& Model=OnlineBodies.FindOrAdd(Entry.Key);
        if (!Model.IsValid()) Model=MakeShared<FVisitFounder>();
        if (Model->Style<0 && !Model->Create(GetWorld(),Surface,1)) continue;
        // One hundred milliseconds of interpolation delay smooths jitter in
        // the server's ~12.5 Hz snapshots without extrapolating through walls.
        const double RenderTime=Now-.10;
        const double Span=FMath::Max(.001,P.CurrentTime-P.PreviousTime);
        const float Alpha=float(FMath::Clamp((RenderTime-P.PreviousTime)/Span,0.,1.));
        const FVector Eye=FMath::Lerp(P.PreviousEye,P.CurrentEye,Alpha);
        const FRotator Facing=FMath::Lerp(P.PreviousLook,P.CurrentLook,Alpha);
        Model->Pose(Eye-FVector(0,0,165),Facing,Walker->EyeLocation(),
                    GetWorld()->GetDeltaSeconds(),GetWorld()->GetTimeSeconds(),
                    false,false,bReducedMotion);
    }
}
