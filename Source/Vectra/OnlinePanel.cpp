#include "VectraLab.h"
#include "OCIClient.h"
#include "CompanySave.h"

#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "HAL/PlatformApplicationMisc.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SVerticalBox.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Text/STextBlock.h"

void AVectraLab::CopyOnlineInvite()
{
    if (OnlineSession.IsValid() && !OnlineSession->InviteCode.IsEmpty())
        FPlatformApplicationMisc::ClipboardCopy(*OnlineSession->InviteCode);
}

void AVectraLab::CloseOnlinePanel()
{
    if (OnlinePanel.IsValid())
    {
        if (GEngine && GEngine->GameViewport)
            GEngine->GameViewport->RemoveViewportWidgetContent(OnlinePanel.ToSharedRef());
        OnlinePanel.Reset();
    }
}

void AVectraLab::OpenOnlinePanel(bool bHost)
{
    CloseOnlinePanel();
    if (!GEngine || !GEngine->GameViewport) return;
    if (!OnlineSession.IsValid()) OnlineSession=MakeShared<FOCIClient>();
    TWeakObjectPtr<AVectraLab> WeakHUD(this);
    OnlineSession->OnEvent=[WeakHUD](const TSharedPtr<FJsonObject>& Event)
    {
        if (AVectraLab* HUD=WeakHUD.Get()) HUD->HandleOnlineEvent(Event);
    };
    bInviteVisible=false;

    TSharedPtr<SEditableTextBox> ServerInput,CodeInput,NameInput;
    TSharedRef<SVerticalBox> Contents=SNew(SVerticalBox);

    Contents->AddSlot().AutoHeight().Padding(12)
    [
        SNew(STextBlock)
        .Text(bHost ? FText::FromString(TEXT("HOST COMPANY ON OCI")) :
                      FText::FromString(TEXT("JOIN COMPANY")))
    ];
    Contents->AddSlot().AutoHeight().Padding(12)
    [
        SNew(STextBlock)
        .Text(FText::FromString(TEXT("Server IP address (optional :port). Default port: 8765.")))
    ];
    Contents->AddSlot().AutoHeight().Padding(12)
    [
        SAssignNew(ServerInput,SEditableTextBox)
        .HintText(FText::FromString(TEXT("192.0.2.10:8765")))
        .MinDesiredWidth(420.f)
    ];
    Contents->AddSlot().AutoHeight().Padding(12)
    [
        SNew(STextBlock).Text(FText::FromString(TEXT("Player name")))
    ];
    Contents->AddSlot().AutoHeight().Padding(12)
    [
        SAssignNew(NameInput,SEditableTextBox)
        .HintText(FText::FromString(TEXT("Player")))
        .MinDesiredWidth(180.f)
    ];
    if (!bHost)
    {
        Contents->AddSlot().AutoHeight().Padding(12)
        [
            SNew(STextBlock).Text(FText::FromString(TEXT("Five-letter invite code")))
        ];
        Contents->AddSlot().AutoHeight().Padding(12)
        [
            SAssignNew(CodeInput,SEditableTextBox)
            .HintText(FText::FromString(TEXT("ABCDE")))
            .MinDesiredWidth(150.f)
        ];
    }
    Contents->AddSlot().AutoHeight().Padding(12)
    [
        SNew(STextBlock)
        .Text_Lambda([this]()
        {
            return FText::FromString(OnlineSession.IsValid() ?
                                     OnlineSession->Status : TEXT("Offline"));
        })
        .AutoWrapText(true)
    ];
    Contents->AddSlot().AutoHeight().Padding(8)
    [
        SNew(SButton)
        .Text(FText::FromString(TEXT("Test connection")))
        .OnClicked_Lambda([this,ServerInput]()
        {
            if (OnlineSession.IsValid())
                OnlineSession->TestConnection(ServerInput->GetText().ToString(),
                    [](bool,const FString&){});
            return FReply::Handled();
        })
    ];

    if (bHost)
    {
        Contents->AddSlot().AutoHeight().Padding(8)
        [
            SNew(SButton)
            .Text(FText::FromString(TEXT("Create server session and upload save")))
            .OnClicked_Lambda([this,ServerInput,NameInput]()
            {
                if (OnlineSession.IsValid()) OnlineSession->PlayerName=NameInput->GetText().ToString().TrimStartAndEnd();
                if (OnlineSession.IsValid() && OnlineSession->PlayerName.IsEmpty()) OnlineSession->PlayerName=TEXT("Host");
                if (!OnlineSession.IsValid() || ActiveSlot==INDEX_NONE || OnlineSession->bHosting)
                    return FReply::Handled();
                TArray<uint8> Save;
                if (!Vectra::EncodeSessionSave(CaptureCompany(),Save))
                {
                    OnlineSession->Status=TEXT("Cannot serialize the active company.");
                    return FReply::Handled();
                }
                OnlineSession->Host(ServerInput->GetText().ToString(),Save,
                    [this](bool Started,const FString&)
                    {
                        if (Started) CloseOnlinePanel();
                    });
                return FReply::Handled();
            })
        ];
        Contents->AddSlot().AutoHeight().Padding(8)
        [
            SNew(SButton)
            .Text(FText::FromString(TEXT("Save locally and close hosted session")))
            .IsEnabled_Lambda([this](){return OnlineSession.IsValid() && OnlineSession->bHosting;})
            .OnClicked_Lambda([this]()
            {
                if (!OnlineSession.IsValid() || !OnlineSession->bHosting) return FReply::Handled();
                TArray<uint8> Snapshot;
                if (!Vectra::EncodeSessionSave(CaptureCompany(),Snapshot))
                {
                    OnlineSession->Status=TEXT("Cannot encode current company; server save retained.");
                    return FReply::Handled();
                }
                OnlineSession->SaveAndClose(Snapshot,
                    [this](const TArray<uint8>& Bytes)->bool
                    {
                        Vectra::FCompanySave Record,Check;
                        TArray<uint8> Verified;
                        if (ActiveSlot==INDEX_NONE ||
                            !Vectra::DecodeSessionSave(Bytes,Record) ||
                            !Vectra::SaveCompany(ActiveSlot,Record) ||
                            Vectra::LoadCompany(ActiveSlot,Check)!=Vectra::ESaveStatus::Valid ||
                            !Vectra::EncodeSessionSave(Check,Verified) || Verified!=Bytes)
                            return false;
                        return true;
                    },
                    [this](bool Closed,const FString&)
                    {
                        if (Closed) CloseOnlinePanel();
                    });
                return FReply::Handled();
            })
        ];
    }
    else
    {
        Contents->AddSlot().AutoHeight().Padding(8)
        [
            SNew(SButton)
            .Text(FText::FromString(TEXT("Join using invite code")))
            .OnClicked_Lambda([this,ServerInput,CodeInput,NameInput]()
            {
                if (!OnlineSession.IsValid()) return FReply::Handled();
                OnlineSession->PlayerName=NameInput->GetText().ToString().TrimStartAndEnd();
                if (OnlineSession->PlayerName.IsEmpty()) OnlineSession->PlayerName=TEXT("Guest");
                OnlineSession->Join(ServerInput->GetText().ToString(),
                    CodeInput->GetText().ToString(),
                    [this](bool Joined,const FString&,const TArray<uint8>& Bytes)
                    {
                        if (!Joined || !OnlineSession.IsValid()) return;
                        Vectra::FCompanySave Record;
                        if (!Vectra::DecodeSessionSave(Bytes,Record))
                        {
                            OnlineSession->Status=TEXT("Server returned an invalid company snapshot.");
                            OnlineSession->Disconnect();
                            return;
                        }
                        EnterCompany(Record,false,true);
                        bSettings=false;
                        CloseOnlinePanel();
                    });
                return FReply::Handled();
            })
        ];
    }

    Contents->AddSlot().AutoHeight().Padding(8)
    [
        SNew(SButton)
        .Text(FText::FromString(TEXT("Cancel / Back")))
        .OnClicked_Lambda([this]()
        {
            if (OnlineSession.IsValid()) OnlineSession->Cancel();
            CloseOnlinePanel();
            return FReply::Handled();
        })
    ];

    OnlinePanel=SNew(SBorder)
        .HAlign(HAlign_Center)
        .VAlign(VAlign_Center)
        .Padding(25.f)
        [
            SNew(SBox)
            .WidthOverride(530.f)
            [
                Contents
            ]
        ];
    GEngine->GameViewport->AddViewportWidgetContent(OnlinePanel.ToSharedRef(),1000);
}
