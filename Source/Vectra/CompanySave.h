#pragma once

#include "CoreMinimal.h"
#include "AlbumIndex.h"
#include "FounderProfile.h"
#include "ArrivalLedger.h"
#include "CompanySimulation.h"
#include "WorkshopInteraction.h"
#include "LivingWorld48.h"
#include "WorkshopMovement.h"
#include "TabbyBond.h"
#include "LayoutPresets.h"
#include "Relay37.h"
#include "BoardState37.h"

namespace Vectra
{
    // Each clamp occupies a lane on the fixed east rail, in local centimetres.
    struct FRailSetup
    {
        int32 Scope=488, Station=335;
        uint8 Sash=0; // 1..3 quarter stops. Zero uses the original open/closed bit.
        uint8 Owned=3; // Bit 0: telescope, Bit 1: weather station. Legacy saves keep both.
        bool operator==(const FRailSetup&) const = default;
        bool HasScope() const { return (Owned & 1) != 0; }
        bool HasStation() const { return (Owned & 2) != 0; }
        static const TCHAR* Obstruction(int32 Y,int32 Other)
        {
            if(Y<296 || Y>714) return TEXT("Leave space at the corner");
            if(Y>534 && Y<698) return TEXT("Keep the sliding gate clear");
            if(Y>360 && Y<450) return TEXT("The shelf is in the way");
            if(Other>-1000 && FMath::Abs(int64(Y)-int64(Other))<42) return TEXT("Too close to the other clamp");
            return nullptr;
        }
        bool Valid(bool Open) const
        {
            if(Owned>3 || Sash>3 || (Sash && !Open)) return false;
            const int32 OtherForScope=HasStation() ? Station : -2000;
            const int32 OtherForStation=HasScope() ? Scope : -2000;
            if(HasScope() && Obstruction(Scope,OtherForScope)) return false;
            if(HasStation() && Obstruction(Station,OtherForStation)) return false;
            return true;
        }
        float Travel(bool Open) const {return !Open ? 0.f : Sash ? Sash*.25f : 1.f;}
    };

    // Committed local interactions only. Interrupted drags and previews are transient.
    struct FWorkshopProgress
    {
        uint8 GarageStyle45 = 0;
        uint8 SnacksUsed = 0;
        uint8 Stencils = 0;
        FPadRun Pads[BoardCount]{};
        uint8 Riser = 0;
        uint8 Bay = 0;
        // Bit 0 is a paid serving. Bit 1 preserves a trust gain in that same visit.
        uint8 BowlFilled = 0;
        static constexpr uint8 PaidBowl=1, CountedVisit=2;
        uint8 Layout = 0;
        uint8 FanOn = 0;
        uint16 Kitchen = 0;
        FEquipmentDelivery Delivery{};
        uint8 Corners[BoardCount]={0xe4,0xe4,0xe4};
        char NextModel[21]{};
        uint8 NextFinish=0;
        uint8 Positioned=0;
        double RugX=-80., RugY=0., RugYaw=0.;
        Tabby::FBond Bond{};
        uint8 HasBayPose=0;
        double BayX=0.,BayY=460.,BayAngle=0.;
        WorkshopMovement::FSeats Seats{};
        uint32 CourtBest = 0;
        uint8 Egg = 0;
        uint8 Basil = 0;
        double PickedAt = 0.; // Last harvest, retained after the meal.
        FLayoutPresets Presets{};
        int32 ArcadeBest[6]{};
        uint8 Breakfast=0, CoffeeProfile=0;
        // Box at door, in hand, or a centimetre position on the TV console.
        double SpinDue=0.;
        uint8 SpinPlace=0, SpinLit=0;
        FAlbumIndex Album{};
        FRailSetup Rail{};
        uint8 Recipe=0; // Egg toast, grilled cheese, pancake, bacon and eggs.
        uint8 MoveInBits=0x7F; // Bits 0..6: sofa, console/TV/radio, rug, chair, lamps, art/books, plants.
        uint8 PizzaState=0; // 0 none, 1 en route, 2 at door, 3 carrying, 4 placed/open, 5 empty box.
        uint8 PizzaKind=0; // 0 Cheese, 1 Pepperoni, 2 Veggie.
        uint8 PizzaSlices=0; // 0..6 slices remaining.
        double PizzaDue=0.; // Elapsed simulation seconds when pizza arrives.
        // V30 GPU Experimentation, Safe Rollback & Independent Personal Records.
        uint8 Award39=0; // 1-based approved job on the wall
        FLiving48 Living48{};
        uint8 AwardExtras46=0; // optional archive and score alongside the photograph
        FRunBook37 Runs37{};
        FBoardState37 Board37{};
        FGpuTuning ActiveTuning=FGpuTuning::Stock();
        FGpuTuning LastPassingTuning=FGpuTuning::Stock();
        uint8 HasLastPassing=0;
        FPersonalRecords Records{};
        uint8 MasteryFlags=0; // Bit 0: unlock notice seen, 1: preset saved, 2: auto-apply preset.
        uint16 BonusEarnedUSD=0;
        // V31 persists pizza box placement & real spendable tuning bonus cash.
        float PizzaX=-192.f, PizzaY=-164.f, PizzaZ=0.2f, PizzaYaw=-16.f;
        FFounderProfile Founder{};
        FLedger36 Account{};
        uint8 Guided=1, Landing=0, Reply=0;
        // Two remembered questions per phase. No dialogue text or provider state.
        uint8 JulesTopics=0;
        bool ValidMastery() const
        {
            const bool BadBits=(Records.ChallengeFlags & 0x01)!=0 || (Records.Badges & ~0x3F)!=0;
            const bool BadPass=!HasLastPassing && !(LastPassingTuning==FGpuTuning::Stock());
            // Pair clause bonuses / Jon rebates can raise BonusEarnedUSD before any customer ChallengeFlags bit is set.
            const bool BadJobs=(Records.FastestFPS>0.f && Records.FastestJob==0xFF) ||
                               (Records.BestEfficiency>0.f && Records.EfficiencyJob==0xFF) ||
                               (Records.QuietestDBA>0.f && Records.QuietestJob==0xFF) ||
                               (Records.BestProfitUSD>0 && Records.ProfitJob==0xFF);
            return ActiveTuning.Valid() && LastPassingTuning.Valid() && HasLastPassing<=1 &&
                   Records.Valid() && MasteryFlags<=0x07 && BonusEarnedUSD<=165 &&
                   !BadBits && !BadPass && !BadJobs;
        }
        bool ValidPizzaPose() const
        {
            return FMath::IsFinite(PizzaX) && FMath::IsFinite(PizzaY) && FMath::IsFinite(PizzaZ) && FMath::IsFinite(PizzaYaw) &&
                   PizzaX>=-430.f && PizzaX<=55.f && PizzaY>=-220.f && PizzaY<=690.f &&
                   PizzaZ>=-5.f && PizzaZ<=140.f && FMath::Abs(PizzaYaw)<=360.f;
        }
        void ResetMasteryDefaults()
        {
            ActiveTuning=LastPassingTuning=FGpuTuning::Stock();
            HasLastPassing=0;
            Records=FPersonalRecords{};
            MasteryFlags=0;
            BonusEarnedUSD=0;
        }
        void ResetPizzaPose()
        {
            PizzaX=-192.f; PizzaY=-164.f; PizzaZ=0.2f; PizzaYaw=-16.f;
        }
        static constexpr uint32 MaxCourtBest = 1000000;
        bool operator==(const FWorkshopProgress&) const = default;
        // V9 appends layout, fan, kitchen and the first sale's issuer.
        // V10 appends the four remaining sellers. Earlier bytes stay in place.
        static constexpr int32 SellerBytes = sizeof(FCompanySnapshot::LaterSellers);
        // V11 preserves socket order. V8–V10 only kept a running count.
        static constexpr int32 PadBytes = sizeof(uint32)*BoardCount;
        // V14 appends the couch and chair poses, then a single custom-chair byte.
        static constexpr int32 SeatBytes = 6*8+1;
        // V15 puts three doubles after that exact prefix, without C++ padding.
        static constexpr int32 ConsoleBytes = 3*8;
        // V16 appends the company's best streak. Live shots stay in the session.
        static constexpr int32 CourtBytes = sizeof(uint32);
        // V17 appends the desk flag and pose, then the egg topping byte.
        static constexpr int32 DeskBytes = 1+3*8;
        static constexpr int32 V17Bytes = DeskBytes+1;
        // V18 appends two doubles in the desk's local coordinate system.
        static constexpr int32 PrinterBytes = 2*8;
        // V19 adds six pairs of worktop-local offsets, PC through heat gun.
        static constexpr int32 WorktopBytes = 6*2*8;
        // V20 stores a support flag and desk-local X/Y for each plant.
        static constexpr int32 PlantBytes = 2*(1+2*8);
        static constexpr int32 BasilBytes = 1+8;
        // Fixed layout slots and six high scores. A running game is transient.
        static constexpr int32 ArcadeBytes = sizeof(ArcadeBest);
        static constexpr int32 AfterHarvest = FLayoutPresets::FieldBytes+ArcadeBytes;
        static constexpr int32 V20Bytes = PlantBytes+BasilBytes+AfterHarvest;
        // V21 appends a timed breakfast phase and the grinder/strength profile.
        static constexpr int32 V21Bytes = 2;
        static constexpr int32 V22Bytes = 4+8+1+1;
        // V23 stores the count, both display pins and eight immutable frame IDs.
        static constexpr int32 V23Bytes = 3+FAlbumIndex::Capacity*4*sizeof(uint32);
        // V24 extends the original breakfast clock with a dish ID.
        static constexpr int32 V24Bytes = 1;
        static constexpr int32 V25Bytes = 2*sizeof(int32)+1;
        // V26 persists per-sample benchmark approval separately from historical Score.
        static constexpr int32 V26Bytes = BoardCount;
        // V27 tracks purchasable balcony instruments (telescope & weather station).
        static constexpr int32 V27Bytes = 1;
        // V28 appends Move-In unpacking mask and pizza delivery/slice state.
        static constexpr int32 V28Bytes = 4 + 8;
        // V29 appends paid balcony rail gear mask (bit 0 scope $120, bit 1 station $95).
        static constexpr int32 V29Bytes = 1;
        // V30 appends GPU tuning, safe rollback, personal records, mastery flags, and bonus USD.
        static constexpr int32 V30Bytes = 4 + 4 + 1 + 16 + 4 + 2 + 1 + 2;
        // V31 appends real tuning bonus cash (2 B) and placed pizza box pose (4 floats = 16 B).
        static constexpr int32 V31Bytes = 2 + 16;
        static constexpr int32 V32Bytes = sizeof(FCompanySnapshot::CraftMarks);
        static constexpr int32 V33Bytes = FFoundry::Bytes;
        // V34 appends a zero-padded founder name, six appearance choices, story and keys.
        static constexpr int32 V34Bytes = FFounderProfile::FieldBytes;
        static constexpr int32 V38Bytes=FRunBook37::Empty40;
        static constexpr int32 V37Bytes=45; // eleven tuning profiles plus the framed job
        static constexpr int32 V36Bytes=FRunBook37::EmptyBytes+FBoardState37::EmptyBytes;
        static constexpr int32 V35Bytes = FLedger36::FieldBytes+3+4;
        static constexpr int32 V48Bytes=1;
        static constexpr int32 Post38Bytes=V48Bytes+FLiving48::Bytes+FLiving48::ExtraBytes+2+FLine45::Bytes+FTeam44::Bytes+FExpansion43::Bytes+FResearch42::Bytes+FService41::Bytes;
        static constexpr int32 AfterAlbum = V24Bytes+V25Bytes+V26Bytes+V27Bytes+V28Bytes+V29Bytes+V30Bytes+V31Bytes+V32Bytes+V33Bytes+V34Bytes+V35Bytes+V36Bytes+V37Bytes+V38Bytes+Post38Bytes;
        static constexpr int32 AfterLamp = V23Bytes+AfterAlbum;
        static constexpr int32 AfterBreakfast = V22Bytes+AfterLamp;
        static constexpr int32 AfterScores = V21Bytes+AfterBreakfast;
        static constexpr int32 AfterWorktop = V20Bytes+AfterScores;
        static constexpr int32 ApartmentBytes = Tabby::FBond::FieldBytes+1+3*8+SeatBytes+ConsoleBytes+CourtBytes+
            V17Bytes+PrinterBytes+WorktopBytes+AfterWorktop;
        static constexpr int32 SetupBytes = ApartmentBytes + 3 + 8 + BoardCount + 21 + 1 + 1 + 3*8;
        static constexpr int32 HomeBytes = SetupBytes + 4 + sizeof(FCompanySnapshot::FirstSeller) + SellerBytes + PadBytes;
        static constexpr int32 WireBytes = BoardCount + 5 + HomeBytes;
    };

    struct FCompanySave
    {
        static constexpr uint32 FileVersion = 48;
        FCompanySnapshot State;
        FWorkshopProgress Work;
        uint8 ReadMail = 0;
        uint32 HomeBits = 0;
        uint16 Fasteners = 0;
        bool bCartonOpen = false;
        bool bRigConnected = false;
        bool bWindowOpen = false;
        bool bPatioOpen = false;
        bool bDeskVisited = false;
        int64 SavedUtc = 0; // Unix seconds.
    };

    // Fixed-size, validated live view. Never reads or writes a guest slot.
    bool EncodeVisit(FCompanySave Value,TArray<uint8>& Bytes);
    bool DecodeVisit(const TArray<uint8>& Bytes,FCompanySave& Out);
    enum class ESaveStatus { Empty, Valid, Recovered, Invalid, Newer };

    // Slots are zero-based. Only Valid and Recovered replace Out. Reading
    // the backup leaves both files untouched until the next explicit save.
    ESaveStatus LoadCompany(int32 Slot, FCompanySave& Out);
    // For an active session, compare the file to the last successful read
    // under the write lock. Another game instance may have changed it.
    bool SaveCompany(int32 Slot, const FCompanySave& Save, const FCompanySave* Expected=nullptr,
                     ESaveStatus ExpectedStatus=ESaveStatus::Valid);
}
