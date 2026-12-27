#pragma once

#include "CoreMinimal.h"
#include "Dom/JsonObject.h"
#include "IWebSocket.h"

class FOCIClient : public TSharedFromThis<FOCIClient>
{
public:
    using FReply = TFunction<void(bool,const FString&)>;
    using FJoinReply = TFunction<void(bool,const FString&,const TArray<uint8>&)>;
    using FSaveLocal = TFunction<bool(const TArray<uint8>&)>;
    using FClaimReply = TFunction<void(bool,const FString&)>;

    FString Status = TEXT("Offline");
    FString InviteCode;
    FString PlayerName = TEXT("Player");
    TMap<FString,FString> ResourceOwners;
    FString SessionId;
    FString PlayerId;
    FString BaseUrl;
    FString Token;
    int32 Revision = 0;
    int32 UploadedBytes = 0;
    int32 TotalBytes = 0;
    bool bHosting = false;

    // The game subscribes to server-approved object/pose events. Never animate
    // resource entry until its corresponding claim callback returns true.
    TFunction<void(const TSharedPtr<FJsonObject>&)> OnEvent;

    bool Configure(const FString& Input, FString& Error);
    void TestConnection(const FString& Input, FReply Done);
    void Host(const FString& Input, const TArray<uint8>& Save, FReply Done);
    void Join(const FString& Input, const FString& Code, FJoinReply Done);
    void SaveAndClose(const TArray<uint8>& CurrentSave, FSaveLocal PersistLocal, FReply Done);
    void Cancel();
    void ClaimResource(const FString& Resource, FClaimReply Callback);
    void ReleaseResource(const FString& Resource);
    void UpdateObject(const FString& Resource, int32 ExpectedRevision, const TSharedPtr<FJsonObject>& State);
    void CommitAndRelease(const FString& Resource, int32 ExpectedRevision, const TSharedPtr<FJsonObject>& State);
    FString OccupantName(const FString& Resource) const;
    void SendPose(const FVector& Position, float Yaw, float Pitch);
    void RenewLease(const FString& Resource);
    bool Connected() const { return Socket.IsValid() && Socket->IsConnected(); }
    void Disconnect();
    void Reconnect();

private:
    using FHttpDone = TFunction<void(bool,int32,const TArray<uint8>&,const TSharedPtr<FJsonObject>&)>;
    void Request(const FString& Verb, const FString& Path, const TArray<uint8>& Bytes,
                 const TMap<FString,FString>& Headers, FHttpDone Done);
    void OpenSocket();
    void SendJson(const TSharedPtr<FJsonObject>& Object);
    void SendChunk(int32 Offset, int32 Generation);
    void FinishHost(int32 Generation);
    void FailHost(const FString& Reason);
    void DownloadAndAcknowledge(const FString& Ticket, const FString& Checksum);
    static TArray<uint8> Json(const TSharedPtr<FJsonObject>& Object);
    static FString Sha256(const TArray<uint8>& Bytes);

    TSharedPtr<IWebSocket> Socket;
    TMap<FString,FClaimReply> Claims;
    TArray<uint8> UploadSave;
    FString UploadId, UploadToken;
    FReply HostDone, ExitDone;
    FJoinReply JoinDone;
    FSaveLocal SaveLocal;
    int32 Generation = 0;
    uint32 PoseSequence = 0;
    double LastPoseTime = 0.;
    double NextReconnectAt = 0.;
};
