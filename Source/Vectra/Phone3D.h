#pragma once

#include "CoreMinimal.h"
#include "FounderLook.h"

class AActor;
class UCameraComponent;
class UMaterialInterface;
class UPointLightComponent;
class UStaticMesh;
class UWidgetComponent;

namespace Vectra
{
    // Input and Slate share the same logical screen coordinates.
    namespace PhoneLayout
    {
        constexpr int32 AppCount=9;
        constexpr int32 VisibleEntries=5;
        constexpr float Left(int32 Index) { return 32.f+(Index%3)*106.f; }
        constexpr float Top(int32 Index) { return 155.f+(Index/3)*132.f; }
    }
    struct FPhoneScreenState
    {
        int32 App = 0;
        int32 HomeCursor = 0;
        int32 NoticeApp=1, Reply=0, ReplyPick=0, BillPick=-1;
        int32 Rent=0, Utilities=0, NextBillDay=8;
        int32 Day=1, CalendarOffset=0, Entries=0, Offset=0;
        int32 Approved=0, Stars=0;
        bool Guided=true, HasKeys=false, EliActive=false, EliDone=false;
        FString Date, Notice, FirstName, EliMessage, Tip;
        FString Caller, Transcript, CallHint;
        int32 CallCount=0, CallNumber=0;
        bool Calls=false, OnCall=false, Incoming=false;
        int32 Related54=0;
        int32 JulesClip=0, JulesFrame=0, JulesPose=0, JulesAnswer=-1;
        TSharedPtr<const TArray<int16>> Reply54;
        bool JulesReduced=false;
        FString JulesQuestions[2];
        FString Housing, Sky, Forecast, SelectedDate, News;
        FString LampOrder, Outbound;
        FString LedgerLine[PhoneLayout::VisibleEntries], LedgerDetail[PhoneLayout::VisibleEntries];
        int32 Delta[PhoneLayout::VisibleEntries]{}, CashAtEntry[PhoneLayout::VisibleEntries]{};
        int32 PizzaRow = 0; // 0 Cheese, 1 Pepperoni, 2 Veggie
        int32 MoveRow = 0; // 0..6 moving boxes
        int32 ShopRow = 0; // 0 Telescope ($120), 1 Weather Station ($95)
        uint8 MoveInBits = 0x7F;
        uint8 RailOwned = 3;
        uint8 PizzaState = 0;
        uint8 PizzaKind = 0;
        uint8 PizzaSlices = 0;
        int32 PizzaEta = 0;
        int32 Cash = 0;
        int32 ShopBudget = 0;
        int32 UnpackedCount = 7;
        bool Equipped50=false, Parts50=false, Leased50=false;
        int32 GoalsDone = 0;
        int32 GoalsPage = 0; // 0 Checklist, 1 GPU Personal Records & Badges
        float FastestFPS = 0.f;
        float BestEfficiency = 0.f;
        float QuietestDBA = 0.f;
        int32 BestProfitUSD = 0;
        uint8 Badges = 0;
        uint16 BonusEarnedUSD = 0;
        FString ActiveChallenge;
        bool HasAlert = false;
        bool HasDelivery = false;
        bool HasPizzaOrdered = false;
        bool StarterDone = false;
        FString Clock;
        FString Sender;
        FString Subject;
        FString NextStep;
        FString GearOrder;
        FString GpuOrder;
        FString GroceryOrder;
        FString Feedback;

        bool operator==(const FPhoneScreenState&) const = default;
    };

    struct FPhone3DRig
    {
        FFounderMaterials Look;
        AActor* Actor = nullptr;
        UWidgetComponent* Screen = nullptr;
        UPointLightComponent* ScreenGlow = nullptr;
        float ScreenGlowIntensity = 1.35f;
        float Raise = 0.f;
        // Transient UI state. Only confirmed actions belong to the company.
        int32 ReplyPick=0, BillPick=-1, LedgerOffset=0, CalendarOffset=0;
        int32 LastArrivals=0;
        bool Calls=false, InboxReady=false;
        int32 SelectedCall=0, CallPlaying=0, Incoming=0;
        unsigned HeardOffers=0;
        double CallStarted=0., CallLength=0.;
        int32 JulesAnswer=-1, JulesPage=0;
        FString JulesLine;
        uint8 JulesTopic=0;
        bool JulesRepeat=false;
        double JulesOpened=0.;
        void ResetJules()
        {
            JulesAnswer=-1;
            JulesPage=0;
            JulesLine.Reset();
            JulesTopic=0;
            JulesRepeat=false;
            JulesOpened=0.;
        }

        void Build(AActor* OwnerOffice, UStaticMesh* Cube, UStaticMesh* Cylinder, UMaterialInterface* Paint);
        void Update(UCameraComponent* Eyes, bool bOpen, double Now, float Delta, bool bReducedMotion, const FPhoneScreenState& State);
        // Raycasts a world-space cursor ray onto the 360x720 phone widget plane.
        bool HitScreen(const FVector& RayOrigin, const FVector& RayDir, FVector2D& OutPixel) const;
    };
}
