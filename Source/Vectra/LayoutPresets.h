#pragma once

#include "WorkshopMovement.h"
#include "WorkshopEquipment.h"
#include "PlantPlacement.h"
#include "Worktop.h"
#include <cstdint>

namespace Vectra
{
    // A snapshot contains poses and finishes only. Live company state (including
    // plant care, purchases and jobs) stays with the company during a recall.
    struct FLayoutPreset
    {
        std::uint32_t Bits=0;
        std::uint8_t Layout=0, Bay=0, HasBayPose=0, Positioned=0, Required=0;
        bool Used=false;
        WorkshopMovement::FSeats Seats{};
        double BayX=0., BayY=460., BayAngle=0.;
        double RugX=-80., RugY=0., RugYaw=0.;
        bool operator==(const FLayoutPreset&) const = default;
    };

    struct FLayoutPresets
    {
        static constexpr int Count=3;
        // Explicit wire fields per slot: 14 byte flags/fields, 36 doubles.
        static constexpr int FieldBytes=Count*(14+36*8);
        FLayoutPreset Slots[Count]{};
        bool operator==(const FLayoutPresets&) const = default;

        // InstalledMask excludes all outstanding deliveries, including held boxes.
        bool Store(int Index,const FLayoutPreset& Draft,int InstalledMask);
        // Build a candidate only. Check room access, the occupant, the printer
        // and rug against the live scene before staging it as a single edit.
        bool Recall(int Index,int InstalledMask,FLayoutPreset& InOutCurrent) const;
        bool Valid() const;
        template<class Archive> bool Serialize(Archive& Ar);
    };
}

#include "LayoutPresets.inl"
