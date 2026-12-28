#pragma once
#include "BenchFeel39.h"
#include "GpuTuning.h"

namespace Vectra
{
    // The repair menu and the physical marks share site numbers with Relay.
    // Keep optional above-target joints out of an essential repair batch.
    struct FJointPlan52
    {
        unsigned Cold=0, Burnt=0, High=0;
        constexpr unsigned Required() const { return Cold|Burnt; }
        constexpr unsigned Offered() const { return Required() ? Required() : High; }
        constexpr bool Multiple() const { return (Offered()&(Offered()-1u))!=0; }
        constexpr bool Has(int Site) const
        {
            return Site>=0 && Site<=8 && (Offered()&(1u<<Site));
        }
        constexpr int Next(int Site) const
        {
            for(int I=Has(Site) ? Site+1 : 0; I<=8; ++I) if(Has(I)) return I;
            return -1; // wrap through "all"
        }
        constexpr unsigned Targets(int Site) const
        {
            return Site==-1 ? Offered() : Has(Site) ? 1u<<Site : 0u;
        }
        // A recorded electrical fault takes priority over a nominal peak.
        // Only a selected joint may be cleared by a single-site repair.
        static constexpr unsigned Untouched(unsigned Open,int Repair)
        {
            return Repair>=0 && Repair<=8 ? Open&~(1u<<Repair) : 0u;
        }
        static constexpr FJointPlan52 Inspect(const float (&Peaks)[9],int Chips,
                                              const FAssemblyDefects& Defects)
        {
            FJointPlan52 Plan;
            for(int I=0;I<=Chips && I<=8;++I)
            {
                const auto Bit=1u<<I;
                const auto Grade=Bench39::Joint(Peaks[I]);
                if(Grade==Bench39::EHeat::Scorched) Plan.Burnt|=Bit;
                else if(Bench39::Service(Peaks[I],(Defects.EffectiveColdMask()&Bit)!=0)) Plan.Cold|=Bit;
                else if(Grade==Bench39::EHeat::High) Plan.High|=Bit;
            }
            return Plan;
        }
    };
}
