#pragma once

#include "CoreMinimal.h"
#include "Serialization/Archive.h"
#include "DesignSession.h"
#include "GpuTuning.h"
#include "WorkshopInteraction.h"

namespace Vectra
{
    // Physical state is per sample. The company's score log and the last
    // diagnostic run have separate lifetimes from the parts on the mat.
    struct FBoardState37
    {
        static constexpr int32 EmptyBytes=1; // Number of samples, in increasing design order.
        static constexpr int32 Pixels=256*256;

        struct FContact
        {
            double X=0.,Y=0.;
            float Yaw=0.f,Coverage=0.f;
            uint8 Overhang=0;
            bool operator==(const FContact&) const = default;
            bool Valid() const
            {
                return FMath::Abs(X)<=1.35 && FMath::Abs(Y)<=1.45 && FMath::Abs(Yaw)<=14.f &&
                    Coverage>=0.f && Coverage<=100.f && Overhang<=1;
            }
        };

        struct FSample
        {
            uint8 Design=0, Chips=0, RepairSlot=0;
            bool Rolled=false, Scorched=false, Initialized=false, HeatPenalty=false;
            float Silicon=1.f;
            FAssemblyDefects Defects{};
            float Peak[9]{25.f,25.f,25.f,25.f,25.f,25.f,25.f,25.f,25.f};
            FPadRun Pads{};
            FContact Contacts[8]{};
            uint16 DieMask=0;
            TArray<uint8> Alpha, Material;
            bool operator==(const FSample&) const = default;

            bool Valid() const
            {
                if(Design>=BoardCount || Chips<2 || Chips>8 || (Chips&1) ||
                   RepairSlot>Chips+1 || !Pads.Valid(Chips) ||
                   !(Silicon>=.74f && Silicon<=1.30f) || (!Rolled && (Silicon!=1.f || Scorched))) return false;
                const auto& D=Defects;
                if(!(D.ThermalPasteCoverage>=0.f && D.ThermalPasteCoverage<=1.f &&
                     D.PadCoveragePct>=0.f && D.PadCoveragePct<=100.f &&
                     D.PeakReflowTempC>=25.f && D.PeakReflowTempC<=272.f &&
                     (D.AppliedMetalFraction==-1.f || (D.AppliedMetalFraction>=0.f && D.AppliedMetalFraction<=1.f))) ||
                   D.TotalVramChips>Chips || D.MissingVramPads+D.MisalignedVramPads>Chips ||
                   (D.ColdMask>>(Chips+1))) return false;
                for(int32 J=0;J<9;++J)
                    if(!(Peak[J]>=25.f && Peak[J]<=272.f) || ((!Initialized || J>Chips) && Peak[J]!=25.f)) return false;
                for(int32 P=0;P<8;++P)
                    if(Pads.Has(P) ? !Contacts[P].Valid() : Contacts[P]!=FContact{}) return false;
                if(Alpha.Num()!=Material.Num() || (Alpha.Num()!=0 && Alpha.Num()!=Pixels)) return false;
                if(!Initialized && (HeatPenalty || Pads.Order || RepairSlot || DieMask || Alpha.Num() || D!=FAssemblyDefects::Clean())) return false;
                // A soft brush can leave low alpha without depositing a material.
                for(uint8 Kind:Material) if(Kind>2) return false;
                return true;
            }

            bool Fields(FArchive& Ar)
            {
                // FArchive bool encoding is wider than a byte. Keep each flag
                // explicit and reject noncanonical values in damaged files.
                auto Flag=[&Ar](bool& Value)
                {
                    uint8 Bit=Value ? 1 : 0;
                    Ar<<Bit;
                    Value=Bit!=0;
                    return Bit<=1;
                };
                Ar<<Design<<Chips<<RepairSlot<<Silicon;
                auto& D=Defects;
                if(!Flag(Rolled) || !Flag(Scorched) || !Flag(Initialized) || !Flag(HeatPenalty) ||
                   !Flag(D.bColdSolderJoint) || !Flag(D.bBoardScorch) || !Flag(D.bCoolerFilmRemoved) ||
                   !Flag(D.bThermalPasteApplied) || !Flag(D.bUseLiquidMetal) ||
                   !Flag(D.bBarrierTapeApplied) || !Flag(D.bLiquidMetalShort)) return false;
                Ar<<D.ThermalPasteCoverage<<D.PadCoveragePct<<D.MissingVramPads<<D.MisalignedVramPads
                  <<D.TotalVramChips<<D.PeakReflowTempC<<D.AppliedMetalFraction<<D.ColdMask;
                for(float& T:Peak) Ar<<T;
                Ar<<Pads.Order;
                for(auto& Pad:Contacts) Ar<<Pad.X<<Pad.Y<<Pad.Yaw<<Pad.Coverage<<Pad.Overhang;
                Ar<<DieMask;
                // A shared count guarantees the two channels have exactly the same size.
                int32 Count=Alpha.Num();
                Ar<<Count;
                if(Ar.IsError() || (Count!=0 && Count!=Pixels)) return false;
                if(Ar.IsLoading())
                {
                    Alpha.SetNumUninitialized(Count);
                    Material.SetNumUninitialized(Count);
                }
                if(Count)
                {
                    Ar.Serialize(Alpha.GetData(),Count);
                    if(Ar.IsError()) return false;
                    Ar.Serialize(Material.GetData(),Count);
                }
                return !Ar.IsError();
            }
        };

        TArray<FSample> Samples;
        bool operator==(const FBoardState37&) const = default;
        bool ValidFor(int Tier,int FamilySize) const
        {
            if(Samples.Num()>BoardCount) return false;
            int32 Last=INDEX_NONE;
            for(const auto& Sample:Samples)
            {
                if(Sample.Design<=Last || Sample.Design>Tier || Sample.Design>=FamilySize || !Sample.Valid()) return false;
                Last=Sample.Design;
            }
            return true;
        }
        bool Valid() const { return ValidFor(BoardCount-1,BoardCount); }
        bool Fields(FArchive& Ar)
        {
            if(Ar.IsSaving() && !Valid()) return false;
            uint8 Count=uint8(Samples.Num());
            Ar<<Count;
            if(Ar.IsError() || Count>BoardCount) return false;
            if(Ar.IsLoading()) Samples.SetNum(Count);
            for(auto& Sample:Samples) if(!Sample.Fields(Ar)) return false;
            return !Ar.IsError() && (!Ar.IsLoading() || Valid());
        }
    };
}
