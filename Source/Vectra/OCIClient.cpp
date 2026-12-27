#include "OCIClient.h"

#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Http.h"
#include "WebSocketsModule.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "IPAddress.h"
#include "Misc/Guid.h"
#include "HAL/PlatformMisc.h"
#include "GenericPlatform/GenericPlatformMisc.h"

namespace
{
    FString ErrorMessage(int32 Code, const TSharedPtr<FJsonObject>& Json)
    {
        FString Detail;
        if (Json.IsValid() && Json->TryGetStringField(TEXT("error"), Detail)) return Detail;
        return FString::Printf(TEXT("Server request failed (HTTP %d)"), Code);
    }

    TMap<FString,FString> Bearer(const FString& Token)
    {
        return {{TEXT("Authorization"), TEXT("Bearer ") + Token}};
    }

    TSharedPtr<FJsonObject> Message(const FString& Type)
    {
        TSharedPtr<FJsonObject> Out=MakeShared<FJsonObject>();
        Out->SetStringField(TEXT("type"),Type);
        return Out;
    }
}

bool FOCIClient::Configure(const FString& Input, FString& Error)
{
    FString Value=Input.TrimStartAndEnd();
    bool Secure=false;
    if (Value.StartsWith(TEXT("https://"),ESearchCase::IgnoreCase))
    {
        Secure=true;
        Value.RightChopInline(8);
    }
    else if (Value.StartsWith(TEXT("http://"),ESearchCase::IgnoreCase))
        Value.RightChopInline(7);

    FString Host=Value,Port;
    if (Value.Split(TEXT(":"),&Host,&Port))
    {
        if (Port.IsEmpty() || !Port.IsNumeric())
        {
            Error=TEXT("Port must be a number between 1 and 65535.");
            return false;
        }
    }
    int32 Number=Port.IsEmpty() ? (Secure ? 443 : 8765) : FCString::Atoi(*Port);
    FIPv4Address Parsed;
    if (!FIPv4Address::Parse(Host,Parsed) || Number<1 || Number>65535)
    {
        Error=TEXT("Enter a valid IPv4 address with optional :port.");
        return false;
    }
    BaseUrl=FString::Printf(TEXT("%s://%s:%d"),Secure ? TEXT("https") : TEXT("http"),*Host,Number);
    return true;
}

TArray<uint8> FOCIClient::Json(const TSharedPtr<FJsonObject>& Object)
{
    FString Data;
    TSharedRef<TJsonWriter<>> Writer=TJsonWriterFactory<>::Create(&Data);
    FJsonSerializer::Serialize(Object.ToSharedRef(),Writer);
    FTCHARToUTF8 Utf8(*Data);
    TArray<uint8> Bytes;
    Bytes.Append(reinterpret_cast<const uint8*>(Utf8.Get()),Utf8.Length());
    return Bytes;
}

FString FOCIClient::Sha256(const TArray<uint8>& Bytes)
{
    if (Bytes.IsEmpty()) return FString();
    FSHA256Signature Signature;
    if (!FPlatformMisc::GetSHA256Signature(Bytes.GetData(),Bytes.Num(),Signature)) return FString();
    return Signature.ToString().ToLower();
}

void FOCIClient::Request(const FString& Verb,const FString& Path,const TArray<uint8>& Bytes,
                         const TMap<FString,FString>& Headers,FHttpDone Done)
{
    TSharedRef<FHttpDone> Callback=MakeShared<FHttpDone>(MoveTemp(Done));
    TSharedRef<IHttpRequest,ESPMode::ThreadSafe> Http=FHttpModule::Get().CreateRequest();
    Http->SetURL(BaseUrl+Path);
    Http->SetVerb(Verb);
    Http->SetHeader(TEXT("Accept"),TEXT("application/json"));
    Http->SetHeader(TEXT("Content-Type"),TEXT("application/octet-stream"));
    Http->SetTimeout(20.f);
    for (const auto& Header : Headers) Http->SetHeader(Header.Key,Header.Value);
    if (!Bytes.IsEmpty()) Http->SetContent(Bytes);
    Http->OnProcessRequestComplete().BindLambda(
        [Callback](FHttpRequestPtr, FHttpResponsePtr Response, bool Successful)
        {
            int32 Status=Response.IsValid() ? Response->GetResponseCode() : 0;
            TArray<uint8> Payload=Response.IsValid() ? Response->GetContent() : TArray<uint8>{};
            TSharedPtr<FJsonObject> Parsed;
            if (Response.IsValid() && Response->GetContentType().StartsWith(TEXT("application/json")))
            {
                TSharedRef<TJsonReader<>> Reader=TJsonReaderFactory<>::Create(Response->GetContentAsString());
                FJsonSerializer::Deserialize(Reader,Parsed);
            }
            (*Callback)(Successful && Status>=200 && Status<300,Status,Payload,Parsed);
        });
    if (!Http->ProcessRequest()) (*Callback)(false,0,TArray<uint8>{},nullptr);
}

void FOCIClient::TestConnection(const FString& Input, FReply Done)
{
    FString Error;
    if (!Configure(Input,Error)) { Done(false,Error); return; }
    Status=TEXT("Testing server connection...");
    Request(TEXT("GET"),TEXT("/health"),{},{},
        [Self=AsShared(),Done=MakeShared<FReply>(MoveTemp(Done))]
        (bool Ok,int32 Code,const TArray<uint8>&,const TSharedPtr<FJsonObject>& Json)
        {
            const bool Valid=Ok && Json.IsValid() && Json->GetBoolField(TEXT("ok"));
            Self->Status=Valid ? TEXT("Server connection successful") : ErrorMessage(Code,Json);
            (*Done)(Valid,Self->Status);
        });
}

void FOCIClient::Host(const FString& Input,const TArray<uint8>& Save,FReply Done)
{
    FString Error;
    if (!Configure(Input,Error)) { Done(false,Error); return; }
    if (SessionId.Len() || Save.IsEmpty() || Sha256(Save).IsEmpty())
    {
        Done(false,TEXT("A session is already active or the save cannot be checksummed."));
        return;
    }
    ++Generation;
    UploadId.Empty();
    UploadToken.Empty();
    UploadSave=Save;
    TotalBytes=Save.Num();
    UploadedBytes=0;
    HostDone=MoveTemp(Done);
    Status=TEXT("Contacting server...");
    const int32 Attempt=Generation;
    Request(TEXT("POST"),TEXT("/api/uploads/begin"),{},{},
        [Self=AsShared(),Attempt](bool Ok,int32 Code,const TArray<uint8>&,const TSharedPtr<FJsonObject>& Json)
        {
            if (Self->Generation!=Attempt) return;
            if (!Ok || !Json.IsValid()) { Self->FailHost(ErrorMessage(Code,Json)); return; }
            Self->UploadId=Json->GetStringField(TEXT("upload_id"));
            Self->UploadToken=Json->GetStringField(TEXT("upload_token"));
            Self->SendChunk(0,Attempt);
        });
}

void FOCIClient::SendChunk(int32 Offset,int32 Attempt)
{
    if (Generation!=Attempt) return;
    if (Offset>=UploadSave.Num()) { FinishHost(Attempt); return; }
    Status=FString::Printf(TEXT("Uploading company save: %d / %d bytes"),Offset,UploadSave.Num());
    const int32 Count=FMath::Min(256*1024,UploadSave.Num()-Offset);
    TArray<uint8> Part;
    Part.Append(UploadSave.GetData()+Offset,Count);
    auto Headers=Bearer(UploadToken);
    Headers.Add(TEXT("X-Offset"),FString::FromInt(Offset));
    Request(TEXT("PUT"),TEXT("/api/uploads/")+UploadId+TEXT("/chunk"),Part,Headers,
        [Self=AsShared(),Attempt,Offset,Count](bool Ok,int32 Code,
            const TArray<uint8>&,const TSharedPtr<FJsonObject>& Json)
        {
            if (Self->Generation!=Attempt) return;
            if (!Ok) { Self->FailHost(ErrorMessage(Code,Json)); return; }
            Self->UploadedBytes=Offset+Count;
            Self->SendChunk(Offset+Count,Attempt);
        });
}

void FOCIClient::FinishHost(int32 Attempt)
{
    if (Generation!=Attempt) return;
    Status=TEXT("Server validating uploaded save...");
    auto Headers=Bearer(UploadToken);
    Headers.Add(TEXT("X-Save-SHA256"),Sha256(UploadSave));
    Headers.Add(TEXT("X-Player-Name"),PlayerName);
    Request(TEXT("POST"),TEXT("/api/uploads/")+UploadId+TEXT("/finish"),{},Headers,
        [Self=AsShared(),Attempt](bool Ok,int32 Code,
            const TArray<uint8>&,const TSharedPtr<FJsonObject>& Json)
        {
            if (Self->Generation!=Attempt) return;
            if (!Ok || !Json.IsValid()) { Self->FailHost(ErrorMessage(Code,Json)); return; }
            Self->SessionId=Json->GetStringField(TEXT("session_id"));
            Self->PlayerId=Json->GetStringField(TEXT("player_id"));
            Self->Token=Json->GetStringField(TEXT("token"));
            Self->InviteCode=Json->GetStringField(TEXT("invite_code"));
            Self->Revision=Json->GetIntegerField(TEXT("revision"));
            Self->bHosting=true;
            Self->UploadId.Empty();
            Self->UploadToken.Empty();
            Self->UploadSave.Reset();
            Self->Status=TEXT("Company save accepted; connecting live session...");
            Self->OpenSocket();
            if (Self->HostDone)
            {
                FReply Done=MoveTemp(Self->HostDone);
                Done(true,TEXT("Hosting session. Share the five-letter invitation."));
            }
        });
}

void FOCIClient::FailHost(const FString& Reason)
{
    Status=Reason;
    if (!UploadId.IsEmpty() && !UploadToken.IsEmpty())
        Request(TEXT("DELETE"),TEXT("/api/uploads/")+UploadId,{},
                Bearer(UploadToken),[](bool,int32,const TArray<uint8>&,const TSharedPtr<FJsonObject>&){});
    UploadId.Empty();
    UploadToken.Empty();
    UploadSave.Reset();
    if (HostDone) { FReply Done=MoveTemp(HostDone); Done(false,Reason); }
}

void FOCIClient::Join(const FString& Input,const FString& Code,FJoinReply Done)
{
    FString Error;
    if (!Configure(Input,Error)) { Done(false,Error,{}); return; }
    FString Clean=Code.TrimStartAndEnd().ToUpper();
    if (SessionId.Len() || Clean.Len()!=5)
    {
        Done(false,TEXT("Enter a five-letter invitation code."),{});
        return;
    }
    JoinDone=MoveTemp(Done);
    TSharedPtr<FJsonObject> Payload=MakeShared<FJsonObject>();
    Payload->SetStringField(TEXT("invite_code"),Clean);
    Payload->SetStringField(TEXT("player_name"),PlayerName);
    Status=TEXT("Joining session...");
    Request(TEXT("POST"),TEXT("/api/join"),Json(Payload),
            {{TEXT("Content-Type"),TEXT("application/json")}},
        [Self=AsShared()](bool Ok,int32 Code,const TArray<uint8>&,const TSharedPtr<FJsonObject>& Json)
        {
            if (!Ok || !Json.IsValid())
            {
                if (Self->JoinDone)
                {
                    FJoinReply Done=MoveTemp(Self->JoinDone);
                    Done(false,ErrorMessage(Code,Json),{});
                }
                return;
            }
            Self->SessionId=Json->GetStringField(TEXT("session_id"));
            Self->PlayerId=Json->GetStringField(TEXT("player_id"));
            Self->Token=Json->GetStringField(TEXT("token"));
            Self->InviteCode=Json->GetStringField(TEXT("invite_code"));
            Self->Revision=Json->GetIntegerField(TEXT("revision"));
            Self->Status=TEXT("Downloading current company...");
            Self->Request(TEXT("GET"),TEXT("/api/sessions/")+Self->SessionId+TEXT("/initial-save"),
                          {},Bearer(Self->Token),
                [Self](bool Saved,int32 StatusCode,const TArray<uint8>& Bytes,
                       const TSharedPtr<FJsonObject>& Reply)
                {
                    const bool Valid=Saved && Bytes.Num()>32;
                    if (!Valid) Self->Status=ErrorMessage(StatusCode,Reply);
                    else
                    {
                        Self->Status=TEXT("Joined server");
                        Self->OpenSocket();
                    }
                    if (Self->JoinDone)
                    {
                        FJoinReply Done=MoveTemp(Self->JoinDone);
                        Done(Valid,Self->Status,Bytes);
                    }
                });
        });
}

void FOCIClient::OpenSocket()
{
    if (Socket.IsValid()) Socket->Close();
    FString Ws=BaseUrl;
    Ws.ReplaceInline(TEXT("https://"),TEXT("wss://"));
    Ws.ReplaceInline(TEXT("http://"),TEXT("ws://"));
    Socket=FWebSocketsModule::Get().CreateWebSocket(
        Ws+TEXT("/ws/sessions/")+SessionId+TEXT("/"));
    TWeakPtr<FOCIClient> Weak=AsShared();
    Socket->OnConnected().AddLambda([Weak]()
    {
        if (auto Self=Weak.Pin())
        {
            auto Auth=Message(TEXT("auth"));
            Auth->SetStringField(TEXT("token"),Self->Token);
            Self->SendJson(Auth);
            auto Name=Message(TEXT("set_name"));
            Name->SetStringField(TEXT("name"),Self->PlayerName);
            Self->SendJson(Name);
            Self->Status=TEXT("Connected to multiplayer authority");
        }
    });
    Socket->OnMessage().AddLambda([Weak](const FString& Text)
    {
        auto Self=Weak.Pin();
        if (!Self.IsValid()) return;
        TSharedPtr<FJsonObject> Event;
        if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Event) || !Event.IsValid()) return;
        FString Kind;
        if (!Event->TryGetStringField(TEXT("type"),Kind)) return;
        if (Kind==TEXT("lease_update"))
        {
            const FString Resource=Event->GetStringField(TEXT("resource"));
            FString Owner,OwnerName;
            if (Event->TryGetStringField(TEXT("used_by"),Owner) &&
                Event->TryGetStringField(TEXT("owner_name"),OwnerName) && !Owner.IsEmpty())
                Self->ResourceOwners.Add(Resource,OwnerName);
            else
                Self->ResourceOwners.Remove(Resource);
        }
        if (Kind==TEXT("snapshot"))
        {
            Self->ResourceOwners.Reset();
            const TSharedPtr<FJsonObject>* Locks=nullptr;
            if (Event->TryGetObjectField(TEXT("locks"),Locks) && Locks && Locks->IsValid())
                for (const auto& Entry : (*Locks)->Values)
                {
                    const TSharedPtr<FJsonObject> Lock=Entry.Value->AsObject();
                    FString OwnerName;
                    if (Lock.IsValid() && Lock->TryGetStringField(TEXT("owner_name"),OwnerName))
                        Self->ResourceOwners.Add(Entry.Key,OwnerName);
                }
        }
        if (Kind==TEXT("claim_result"))
        {
            const FString Id=Event->GetStringField(TEXT("request_id"));
            if (auto* Callback=Self->Claims.Find(Id))
            {
                FClaimReply Notify=MoveTemp(*Callback);
                Self->Claims.Remove(Id);
                FString OwnerName;
                Event->TryGetStringField(TEXT("owner_name"),OwnerName);
                Notify(Event->GetBoolField(TEXT("granted")),OwnerName);
            }
        }
        else if (Kind==TEXT("snapshot") || Kind==TEXT("object_state"))
        {
            if (Event->HasField(TEXT("revision")))
                Self->Revision=FMath::Max(Self->Revision,Event->GetIntegerField(TEXT("revision")));
            if (Event->HasField(TEXT("session_revision")))
                Self->Revision=FMath::Max(Self->Revision,Event->GetIntegerField(TEXT("session_revision")));
        }
        if (Kind==TEXT("error"))
        {
            FString Message;
            Event->TryGetStringField(TEXT("message"),Message);
            Self->Status=Message;
        }
        if (Self->OnEvent) Self->OnEvent(Event);
    });
    Socket->OnConnectionError().AddLambda([Weak](const FString& Reason)
    {
        if (auto Self=Weak.Pin()) Self->Status=FString(TEXT("Connection error: "))+Reason;
    });
    Socket->OnClosed().AddLambda([Weak](int32,const FString&,bool)
    {
        if (auto Self=Weak.Pin())
        {
            Self->Status=TEXT("Disconnected; attempting reconnection");
            for (auto& Entry:Self->Claims)
                if (Entry.Value) Entry.Value(false,TEXT("Connection lost"));
            Self->Claims.Reset();
        }
    });
    Socket->Connect();
}

void FOCIClient::SendJson(const TSharedPtr<FJsonObject>& Object)
{
    if (!Connected()) return;
    FString Out;
    FJsonSerializer::Serialize(Object.ToSharedRef(),TJsonWriterFactory<>::Create(&Out));
    Socket->Send(Out);
}

void FOCIClient::ClaimResource(const FString& Resource,FClaimReply Callback)
{
    if (!Connected()) { Callback(false,TEXT("Server offline")); return; }
    FString RequestId=FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphens);
    Claims.Add(RequestId,MoveTemp(Callback));
    auto Payload=Message(TEXT("claim"));
    Payload->SetStringField(TEXT("resource"),Resource);
    Payload->SetStringField(TEXT("request_id"),RequestId);
    SendJson(Payload);
}

FString FOCIClient::OccupantName(const FString& Resource) const
{
    const FString* Name=ResourceOwners.Find(Resource);
    return Name ? *Name : FString();
}

void FOCIClient::CommitAndRelease(const FString& Resource,int32 ExpectedRevision,
                                  const TSharedPtr<FJsonObject>& State)
{
    if (!Connected() || !State.IsValid()) return;
    auto Payload=Message(TEXT("commit_release"));
    Payload->SetStringField(TEXT("resource"),Resource);
    Payload->SetNumberField(TEXT("expected_revision"),ExpectedRevision);
    Payload->SetObjectField(TEXT("state"),State);
    SendJson(Payload);
}

void FOCIClient::ReleaseResource(const FString& Resource)
{
    auto Payload=Message(TEXT("release"));
    Payload->SetStringField(TEXT("resource"),Resource);
    SendJson(Payload);
}

void FOCIClient::RenewLease(const FString& Resource)
{
    auto Payload=Message(TEXT("renew"));
    Payload->SetStringField(TEXT("resource"),Resource);
    SendJson(Payload);
}

void FOCIClient::UpdateObject(const FString& Resource,int32 ExpectedRevision,
                              const TSharedPtr<FJsonObject>& State)
{
    if (!State.IsValid()) return;
    auto Payload=Message(TEXT("object_state"));
    Payload->SetStringField(TEXT("resource"),Resource);
    Payload->SetNumberField(TEXT("expected_revision"),ExpectedRevision);
    Payload->SetObjectField(TEXT("state"),State);
    SendJson(Payload);
}

void FOCIClient::SendPose(const FVector& Position,float Yaw,float Pitch)
{
    if (!Connected()) return;
    double Now=FPlatformTime::Seconds();
    if (Now-LastPoseTime<.05) return; // 20 Hz inbound; server emits at 12.5 Hz.
    LastPoseTime=Now;
    auto Payload=Message(TEXT("pose"));
    Payload->SetNumberField(TEXT("sequence"),++PoseSequence);
    auto Pose=MakeShared<FJsonObject>();
    Pose->SetNumberField(TEXT("x"),Position.X);
    Pose->SetNumberField(TEXT("y"),Position.Y);
    Pose->SetNumberField(TEXT("z"),Position.Z);
    Pose->SetNumberField(TEXT("yaw"),Yaw);
    Pose->SetNumberField(TEXT("pitch"),Pitch);
    Payload->SetObjectField(TEXT("pose"),Pose);
    SendJson(Payload);
}

void FOCIClient::SaveAndClose(const TArray<uint8>& CurrentSave,
                              FSaveLocal PersistLocal,FReply Done)
{
    if (!bHosting || SessionId.IsEmpty() || Sha256(CurrentSave).IsEmpty())
    {
        Done(false,TEXT("Only the host can retrieve and save this company."));
        return;
    }
    SaveLocal=MoveTemp(PersistLocal);
    ExitDone=MoveTemp(Done);
    Status=TEXT("Uploading final company snapshot...");
    auto Headers=Bearer(Token);
    Headers.Add(TEXT("X-Save-SHA256"),Sha256(CurrentSave));
    Headers.Add(TEXT("X-Session-Revision"),FString::FromInt(Revision));
    Request(TEXT("PUT"),TEXT("/api/sessions/")+SessionId+TEXT("/checkpoint"),
            CurrentSave,Headers,
        [Self=AsShared()](bool Ok,int32 Code,const TArray<uint8>&,
                          const TSharedPtr<FJsonObject>& Json)
        {
            if (!Ok)
            {
                if (Self->ExitDone)
                {
                    FReply Done=MoveTemp(Self->ExitDone);
                    Done(false,ErrorMessage(Code,Json));
                }
                return;
            }
            Self->Status=TEXT("Preparing server-side save...");
            Self->Request(TEXT("POST"),TEXT("/api/sessions/")+Self->SessionId+TEXT("/exit/prepare"),
                          {},Bearer(Self->Token),
                [Self](bool Prepared,int32 StatusCode,const TArray<uint8>&,
                       const TSharedPtr<FJsonObject>& Reply)
                {
                    if (!Prepared || !Reply.IsValid())
                    {
                        if (Self->ExitDone)
                        {
                            FReply Done=MoveTemp(Self->ExitDone);
                            Done(false,ErrorMessage(StatusCode,Reply));
                        }
                        return;
                    }
                    Self->DownloadAndAcknowledge(Reply->GetStringField(TEXT("ticket")),
                                                  Reply->GetStringField(TEXT("sha256")));
                });
        });
}

void FOCIClient::DownloadAndAcknowledge(const FString& Ticket,const FString& Checksum)
{
    Status=TEXT("Downloading and verifying host save...");
    Request(TEXT("GET"),TEXT("/api/sessions/")+SessionId+TEXT("/exit/download/")+Ticket,
            {},Bearer(Token),
        [Self=AsShared(),Ticket,Checksum](bool Ok,int32 Code,const TArray<uint8>& Bytes,
                                         const TSharedPtr<FJsonObject>& Json)
        {
            if (!Ok || !Sha256(Bytes).Equals(Checksum,ESearchCase::IgnoreCase) ||
                !Self->SaveLocal || !Self->SaveLocal(Bytes))
            {
                Self->Status=TEXT("Save failed verification; server copy retained");
                if (Self->ExitDone)
                {
                    FReply Done=MoveTemp(Self->ExitDone);
                    Done(false,Self->Status);
                }
                return;
            }
            Self->Status=TEXT("Local save verified; acknowledging server...");
            auto Acknowledgement=MakeShared<FJsonObject>();
            Acknowledgement->SetStringField(TEXT("ticket"),Ticket);
            Acknowledgement->SetStringField(TEXT("sha256"),Checksum);
            Acknowledgement->SetBoolField(TEXT("persisted"),true);
            Self->Request(TEXT("POST"),TEXT("/api/sessions/")+Self->SessionId+TEXT("/exit/ack"),
                          FOCIClient::Json(Acknowledgement),
                          {{TEXT("Authorization"),TEXT("Bearer ")+Self->Token},
                           {TEXT("Content-Type"),TEXT("application/json")}},
                [Self](bool Accepted,int32 StatusCode,const TArray<uint8>&,
                       const TSharedPtr<FJsonObject>& Reply)
                {
                    if (Accepted)
                    {
                        Self->Disconnect();
                        Self->Status=TEXT("Saved locally; server session closed");
                    }
                    else Self->Status=ErrorMessage(StatusCode,Reply);
                    if (Self->ExitDone)
                    {
                        FReply Done=MoveTemp(Self->ExitDone);
                        Done(Accepted,Self->Status);
                    }
                });
        });
}

void FOCIClient::Cancel()
{
    ++Generation;
    if (!UploadId.IsEmpty() && !UploadToken.IsEmpty())
        Request(TEXT("DELETE"),TEXT("/api/uploads/")+UploadId,{},Bearer(UploadToken),
                [](bool,int32,const TArray<uint8>&,const TSharedPtr<FJsonObject>&){});
    UploadId.Empty();
    UploadToken.Empty();
    UploadSave.Reset();
    Status=TEXT("Upload cancelled; server partial data removal requested");
    if (HostDone) { FReply Done=MoveTemp(HostDone); Done(false,Status); }
}

void FOCIClient::Reconnect()
{
    if (SessionId.IsEmpty() || Connected()) return;
    const double Now=FPlatformTime::Seconds();
    if (Now<NextReconnectAt) return;
    NextReconnectAt=Now+5.;
    Status=TEXT("Reconnecting to multiplayer session...");
    OpenSocket();
}

void FOCIClient::Disconnect()
{
    if (Socket.IsValid()) Socket->Close();
    Socket.Reset();
    Claims.Reset();
    ResourceOwners.Reset();
    SessionId.Empty();
    PlayerId.Empty();
    InviteCode.Empty();
    Token.Empty();
    bHosting=false;
}
