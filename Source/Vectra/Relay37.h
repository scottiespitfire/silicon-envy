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
        // Best is a reference profile, never a second certification. A tested
        // margin outranks points, then score breaks ties for the same job.
        FRun37 Best40{};
        enum EQuality40 : uint8 { Unknown40, Stable40, Throttled40, Unstable40 };
        uint8 LastState40=0, PriorState40=0, Marks40=0, PriorMarks40=0, BestMarks40=0;
        // Relay certifies the actual run. A passing score alone still allows shipping.
        static const char* StabilityBlock46(const FAssemblyDefects& D,bool Meets,int Marks,bool Secured,EQuality40 State)
        {
            if(!Meets) return "Below buyer target";
            if(State==Throttled40) return "Thermal throttling";
            if(State==Unknown40) return "Run again for a full check";
            if(State!=Stable40) return "Unstable under load";
            if(!Secured) return "Cooler unsecured";
            if(D.bBoardScorch) return "Heat damage recorded";
            if(!D.bCoolerFilmRemoved) return "Film on cooler";
            if(D.MissingVramPads || D.MisalignedVramPads) return "Memory pad contact";
            if(!D.bThermalPasteApplied || !(D.ThermalPasteCoverage>=.80f)) return "Die coverage below 80%";
            if(!(Marks&Craft::Prep)) return "No assembly marks";
            return nullptr;
        }
        static constexpr int32 Empty40=9;
        // A failed run may have no score. A completed run may simply be slow.
        // Neither one alone tells us the wrong memory was fitted.
        enum class EGuide40 { Untested, Fault, Capacity, Score, Review, Passed };
        static EGuide40 Guide40(bool Fault, bool Measured, int InstalledGB, int RequiredGB,
                                int Score, int Target, bool Passed)
        {
            if(Fault) return EGuide40::Fault;
            if(!Measured) return EGuide40::Untested;
            if(InstalledGB<RequiredGB) return EGuide40::Capacity;
            if(Score<Target) return EGuide40::Score;
            return Passed ? EGuide40::Passed : EGuide40::Review;
        }
        static bool CheckPads40(const FRun37& R)
        {
            return R.Defects.MissingVramPads || R.Defects.MisalignedVramPads || R.Defects.PadCoveragePct<95.f;
        }
        // A measurement updates the invoice but does not replace the board.
        static bool SameDesign40(FEdition A,FEdition B)
        {
            A.Score=A.Watts=A.Temp=A.RPM=0;
            B.Score=B.Watts=B.Temp=B.RPM=0;
            return A==B;
        }
        static bool SameCard40(const FRun37& A,const FRun37& B)
        {
            return A.Id && B.Id && A.Job==B.Job && A.Spec==B.Spec && SameDesign40(A.Product,B.Product) && A.SQ==B.SQ;
        }
        // Project the exact integer written by RecordTurn41 on lift. A retune
        // does not replace the recorded test until the next complete pass.
        int PreviewTurn50(const FCompanySimulation& S) const
        {
            const int Stored=S.TurnFPS41(S.JobIndex());
            if(Stored || S.Dispatch()!=EDispatch::Bench || S.IsRunning() || !S.MeetsSpec() ||
               S.GetOrder().Lab.Selection()!=S.Tier() || !Latest.Id || !Latest.Passed || Latest.FaultTick>=0 ||
               Latest.Job!=S.JobIndex() || Latest.Spec!=S.BoardAt(S.Tier()) ||
               !SameDesign40(Latest.Product,S.BuildSpec()) || Latest.Score!=S.GetOrder().Lab.LastScore() ||
               !(Latest.Hairpin>=1.f && Latest.Hairpin<=10000.f)) return Stored;
            return int(Latest.Hairpin);
        }
        // Earlier saves kept electrically stable runs even when the assembly
        // failed certification. Keep the trace readable without endorsing it.
        bool BestCertified50() const
        {
            return Best40.Id && Best40.Passed && (BestMarks40&Craft::Stable) &&
                Craft::Value(BestMarks40)==Best40.Premium;
        }
        // Forecast only the turn at stock clocks on nominal silicon. The
        // actual grade, workmanship and full Relay test still decide the sale.
        struct FJaeDraft50 { int BaseNet; float TurnLow; };
        static FJaeDraft50 JaeDraft50(const FCompanySimulation& S,bool Expanded)
        {
            auto Spec=S.JobBoard(S.JobIndex());
            FBenchTuningConfig Config;
            Config.Product=S.BuildSpec();
            const int More=int(Expanded)-Config.Product.Extra;
            Config.Product.Extra=int(Expanded);
            Spec.MemoryGB+=2*Spec.PackageGB*int(Expanded);
            Spec.CostUSD=S.PartsCost()+More*2*S.Catalog(MemoryItem).Price;
            const int Quote=S.PriceFor(S.JobIndex())+More*12;
            float Low=10000.f;
            for(int Tick=HairpinFirstTick;Tick<=HairpinLastTick;++Tick)
            {
                const auto Frame=ReadBenchmarkTuned(Spec,float(Tick)/BenchRunTicks,FGpuTuning::Stock(),1.f,
                    Config,FAssemblyDefects::Clean());
                if(Frame.Reading.FPS<Low) Low=Frame.Reading.FPS;
            }
            return {Quote-Spec.CostUSD,Low};
        }
        static const char* Remedy50(const FAssemblyDefects& D,int Marks,EQuality40 State)
        {
            if(State==Unknown40) return "Run Relay again for a complete reading.";
            if(D.bBoardScorch || D.bColdSolderJoint || D.ColdMask) return "Lift the cooler. Reheat marked joints to 215-235 C.";
            if(!D.bCoolerFilmRemoved) return "Lift the heatsink and peel off the blue film.";
            if(D.MissingVramPads) return "Lift the cooler and place a pad on every memory chip.";
            if(D.MisalignedVramPads) return "Lift the cooler and recenter overhanging pads.";
            if(!D.bThermalPasteApplied || D.ThermalPasteCoverage<.80f) return "Clean the die. Spread fresh paste across at least 90%.";
            if(State==Throttled40) return "Try stock clocks and more fan cooling, then retest.";
            if(State==Unstable40) return "Restore stock clocks and voltage, then retest.";
            if(!(Marks&Craft::Prep)) return "For an assembly mark, cover 90% of the die with paste. Retest.";
            return "Run Relay again to check the assembled card.";
        }
        // Snapshot the live invoice, not the best or pinned run. Challenge
        // cash was already paid. An edited tune has no value until tested.
        struct FShipment53
        {
            int Pickup=0, Parts=0, Stars=0, Turn=0, Prep=0;
            bool Certified=false, Priority=false;
            const char* Advice="";
            int Net() const { return Pickup-Parts; }
        };
        FShipment53 Shipment53(const FCompanySimulation& S) const
        {
            if(S.IsRunning() || !S.MeetsSpec() || S.GetOrder().Lab.Selection()!=S.Tier() ||
               (S.Dispatch()!=EDispatch::Bench && S.Dispatch()!=EDispatch::Carrying)) return {};
            const int Job=S.JobIndex(), Marks=S.CraftMarksForJob(Job);
            FShipment53 Sale;
            Sale.Pickup=S.PriceFor(Job)+S.CertifiedPremium();
            Sale.Parts=S.PartsCost();
            Sale.Turn=PreviewTurn50(S);
            Sale.Stars=S.RatingFor(Job,Sale.Turn);
            Sale.Prep=Craft::GradeCount(Marks&Craft::Prep);
            Sale.Certified=(Marks&Craft::Stable)!=0;
            Sale.Priority=S.PriorityMet(Job,Sale.Turn);
            const bool Matched=Latest.Id && Latest.Job==Job && Latest.Passed &&
                Latest.Score==S.GetOrder().Lab.LastScore() && Latest.Spec==S.BoardAt(S.Tier()) &&
                SameDesign40(Latest.Product,S.BuildSpec());
            if(!Sale.Certified)
            {
                Sale.Advice=Matched ? Remedy50(Latest.Defects,Marks,static_cast<EQuality40>(LastState40)) :
                    "Run Relay again for a complete reading.";
            }
            else if(Sale.Prep<3)
            {
                if(!(Marks&Craft::Contact)) Sale.Advice="Cover 90% of the die with paste. Retest.";
                else if(!(Marks&Craft::Pads)) Sale.Advice="Center each pad at 95% or better. Retest.";
                else Sale.Advice="Reflow all joints at 215-235 C. Retest.";
            }
            else if(!Sale.Priority)
            {
                const int Buyer=S.BuildSpec().Buyer;
                if(Buyer==1 && S.Capacity(Job)<8) Sale.Advice="4 GB limits this turn. Try more VRAM next order.";
                else if(Buyer==1) Sale.Advice="Tune for a faster hairpin and retest.";
                else if(!Buyer && S.JobBoard(Job).MemoryGB>=8) Sale.Advice="Increase cooling. Retest below 72 C.";
                else Sale.Advice=S.BuyerGoal(Job,Buyer);
            }
            else Sale.Advice="Buyer goal met. Ready to ship.";
            return Sale;
        }
        // Only these recent run IDs carry an award breakdown. Migrated runs
        // may have a total without any marks. Never infer an item from a total.
        Craft::FAwardChange40 AwardChange40(const FRun37& Reference) const
        {
            if(!Latest.Passed || !Reference.Passed || Reference.Id==Latest.Id ||
                !SameCard40(Latest,Reference)) return {};
            const int Before=Reference.Id==Best40.Id ? BestMarks40 :
                Reference.Id==Previous.Id ? PriorMarks40 : -1;
            if(Before<0 || Craft::Value(Before)!=Reference.Premium || Craft::Value(Marks40)!=Latest.Premium ||
                Latest.Net-Latest.Premium!=Reference.Net-Reference.Premium) return {};
            return {Before,Marks40};
        }
        void Finish40(const FRun37& R,uint8 Quality,uint8 Marks)
        {
            Previous=Latest; PriorState40=LastState40; PriorMarks40=Marks40;
            Latest=R; LastState40=Quality; Marks40=R.Passed ? Marks : 0;
            if(!SameCard40(Best40,R)) { Best40={}; BestMarks40=0; }
            if(R.Passed && Quality==Stable40 && (Marks40&Craft::Stable) && Craft::Value(Marks40)==R.Premium &&
               (!BestCertified50() || R.Net>Best40.Net ||
               (R.Net==Best40.Net && R.Score>Best40.Score)))
            {
                Best40=R;
                BestMarks40=Marks40;
            }
        }
        bool Fields40(FArchive& Ar)
        {
            Ar << LastState40 << PriorState40 << Marks40 << PriorMarks40 << BestMarks40;
            if(Ar.IsError() || LastState40>Unstable40 || PriorState40>Unstable40 || !Best40.Fields(Ar)) return false;
            if(Best40.Id)
            {
                auto& T=Best40.Tune;
                Ar << T.UnderSteps << T.Fan40 << T.Fan65 << T.Fan90;
                if(Ar.IsError() || !Best40.Valid() || !Best40.Passed || Best40.Id>Serial ||
                    !SameCard40(Best40,Latest) || (Best40.Id==Latest.Id && Best40!=Latest)) return false;
            }
            const auto Consistent=[](const FRun37& R,uint8 Bits)
            {
                return !Bits || (R.Id && R.Passed && Craft::Valid(Bits,R.Spec.MemoryGB) && Craft::Value(Bits)==R.Premium);
            };
            return Consistent(Latest,Marks40) && Consistent(Previous,PriorMarks40) && Consistent(Best40,BestMarks40);
        }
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
