#pragma once
#include "GpuTuning.h"
#include "RelayDiagnostics39.h"

namespace Vectra
{
    // Capture the deterministic test inputs. Sampling a historic graph must never
    // reach back into a newer assembly, clock profile, or customer's order.
    struct FRun37
    {
        int32 Id=0, Job=0, Score=0, Net=0, Premium=0, Challenge=0, Target=0, FaultTick=-1;
        float Hairpin=0, PeakWatts=0, SQ=1;
        uint8 Passed=0;
        FBoardSpec Spec{};
        FGpuTuning Tune{};
        FAssemblyDefects Defects{};
        FEdition Product{};
        bool operator==(const FRun37&) const = default;
        FTunedBenchResult Sample(float Progress) const
        {
            if(!Id) return {};
            FBenchTuningConfig C;
            C.Product=Product;
            return ReadBenchmarkTuned(Spec,FMath::Clamp(Progress,0.f,FaultTick<0 ? 1.f : float(FaultTick)/240.f),Tune,SQ,C,Defects);
        }
        bool Valid() const
        {
            if(!Id) return *this==FRun37{};
            const auto& D=Defects;
            return Id>0 && Job>=0 && Job<5 && Score>=0 && Score<=100000 && Net>=-50000 && Net<=50000 &&
                Premium>=0 && Premium<=1000 && Challenge>=0 && Challenge<=1000 && Target>=0 && Target<=100000 &&
                FaultTick>=-1 && FaultTick<=240 && Passed<=1 && (!Passed || FaultTick<0) &&
                Hairpin>=0 && Hairpin<=10000 && PeakWatts>=0 && PeakWatts<=2000 && SQ>=.1f && SQ<=2 &&
                (Spec.PackageGB==2 || Spec.PackageGB==4) && Spec.ChipsRequired()>=2 && Spec.ChipsRequired()<=8 &&
                Spec.MemoryGB%Spec.PackageGB==0 && Spec.PowerWatts>0 && Spec.PowerWatts<=1200 &&
                Spec.CostUSD>=0 && Spec.CostUSD<100000 && Spec.Score>0 && Spec.Score<=50000 &&
                Spec.BoostMHz>0 && Spec.BoostMHz<=10000 && Product.Valid() && Tune.Valid() &&
                D.ThermalPasteCoverage>=0 && D.ThermalPasteCoverage<=1 && D.PadCoveragePct>=0 && D.PadCoveragePct<=100 &&
                D.MissingVramPads<=8 && D.MisalignedVramPads<=8 && D.TotalVramChips<=8 && D.ColdMask<512 &&
                D.AppliedMetalFraction>=-1 && D.AppliedMetalFraction<=1 && D.PeakReflowTempC>=0 && D.PeakReflowTempC<=1000;
        }
        bool Fields(FArchive& Ar)
        {
            if(Ar.IsLoading()) *this={};
            Ar << Id;
            if(!Id) return !Ar.IsError();
            Ar << Job << Score << Net << Premium << Challenge << Target << FaultTick << Hairpin << PeakWatts << SQ << Passed;
            Ar << Spec.MemoryGB << Spec.CostUSD << Spec.PowerWatts << Spec.BoostMHz << Spec.Score << Spec.PackageGB;
            Ar << Tune.ClockOffsetSteps << Tune.PowerLimitPct << Tune.FanCurveSteps << Tune.Cooling << Tune.MemClockSteps;
            Product.Fields(Ar);
            auto& D=Defects;
            uint8 Flags=uint8(int(D.bColdSolderJoint) | (D.bBoardScorch<<1) | (D.bCoolerFilmRemoved<<2) |
                (D.bThermalPasteApplied<<3) | (D.bUseLiquidMetal<<4) | (D.bBarrierTapeApplied<<5) | (D.bLiquidMetalShort<<6));
            Ar << Flags << D.ThermalPasteCoverage << D.PadCoveragePct << D.MissingVramPads << D.MisalignedVramPads
               << D.TotalVramChips << D.PeakReflowTempC << D.AppliedMetalFraction << D.ColdMask;
            if(Flags>127 || Ar.IsError()) return false;
            D.bColdSolderJoint=!!(Flags&1); D.bBoardScorch=!!(Flags&2); D.bCoolerFilmRemoved=!!(Flags&4);
            D.bThermalPasteApplied=!!(Flags&8); D.bUseLiquidMetal=!!(Flags&16); D.bBarrierTapeApplied=!!(Flags&32);
            D.bLiquidMetalShort=!!(Flags&64);
            return Valid();
        }
    };
    struct FRunBook37
    {
        static constexpr int32 EmptyBytes=40;
        int32 Serial=0;
        FRun37 Latest{},Previous{},Pin{},Shipped[5]{},Active{};
        // Version 37 appends 11 fixed-size trims to the existing archive.
        // V36 remains byte-identical and loads preset curves, no undervolt.
        static constexpr int32 TrimBytes39=44;
        bool Fields39(FArchive& Ar,FGpuTuning& Current,FGpuTuning& Passing)
        {
            const auto Trim=[&](FGpuTuning& T)
            {
                Ar << T.UnderSteps << T.Fan40 << T.Fan65 << T.Fan90;
                return !Ar.IsError() && T.Valid();
            };
            const auto Visit=[&](FRun37& R){return Trim(R.Tune) && R.Valid();};
            if(!Trim(Current) || !Trim(Passing) || !Visit(Latest) || !Visit(Previous) ||
               !Visit(Pin) || !Visit(Active)) return false;
            for(auto& R:Shipped) if(!Visit(R)) return false;
            return true;
        }
        bool operator==(const FRunBook37&) const = default;
        bool Fields(FArchive& Ar)
        {
            Ar << Serial;
            if(Serial<0 || Serial>100000000) return false;
            auto Visit=[&](FRun37& R){return R.Fields(Ar) && R.Id<=Serial;};
            if(!Visit(Latest) || !Visit(Previous) || !Visit(Pin) || !Visit(Active)) return false;
            for(int I=0;I<5;++I) if(!Visit(Shipped[I]) || (Shipped[I].Id && Shipped[I].Job!=I)) return false;
            return !Ar.IsError();
        }
    };
}
