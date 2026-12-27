#pragma once

#include "Foundry.h"
#include "DesignSession.h"
#include <cstdint>

namespace Vectra
{
    // A single proprietary design for this product line. It uses the upper
    // two edition bits, never the ten study flags or their credit budget.
    struct FResearch42
    {
        std::uint8_t Draft=0, Proofs=0, Released=0, ReleasedAt=0;
        static constexpr int Bytes=4;
        bool operator==(const FResearch42&) const = default;

        struct FReading
        {
            int Score=0, Watts=0, Temp=0;
            bool operator==(const FReading&) const = default;
        };
        struct FComparison
        {
            FReading Base{}, Candidate{};
            bool Passed=false;
        };

        static FComparison Comparison(int Design,int Trial)
        {
            if(Design<1 || Design>3 || Trial<0 || Trial>1) return {};
            // Fixed 8 GB reference trace, 5 s flyby / 12 s sustained load.
            // The test checks both against Relay. Using the unrounded stock
            // sensors here keeps the company model independent of the HUD
            // and avoids pulling GpuTuning back into CompanySimulation.
            const float StockW=Trial ? 119.07295f : 104.47670f;
            const float StockC=Trial ? 65.57593f : 54.77424f;
            const auto Measure=[&](int Revision)
            {
                FEdition Product;
                Product.Tech=Revision<<10;
                const float Gain=float(Product.GainPct())*.01f;
                const float Watts=22.f+(StockW-22.f)*(1.f-.35f*Gain)*(1.f+float(Product.WattsPct())*.01f);
                const float Temp=34.f+(StockC-34.f)*(.55f+.45f*Watts/StockW)+float(Product.CoolingC());
                return FReading{int(float(StarterBoards[1].Score)*(1.f+Gain)+.5f),int(Watts+.5f),int(Temp+.5f)};
            };
            const auto Base=Measure(0), Candidate=Measure(Design);
            const bool NoRegression=Candidate.Score>=Base.Score && Candidate.Watts<=Base.Watts &&
                                    Candidate.Temp<=Base.Temp;
            const bool Improved=Design==1 ? Candidate.Watts<=Base.Watts-3 :
                                Design==2 ? Candidate.Temp<=Base.Temp-3 :
                                            Candidate.Score*100>=Base.Score*103;
            return {Base,Candidate,NoRegression && Improved};
        }

        bool Valid(int Approved) const
        {
            if(Approved<0 || Approved>5) return false;
            if(!Draft) return !Proofs && !Released && !ReleasedAt;
            if(!Approved || Draft>3 || (Proofs!=0 && Proofs!=1 && Proofs!=3)) return false;
            if(!Released) return !ReleasedAt;
            return Released==Draft && Proofs==3 && ReleasedAt>0 && ReleasedAt<=Approved;
        }

        bool Choose(int Design,int Approved)
        {
            if(!Valid(Approved) || !Approved || Released || Design<1 || Design>3 || Design==Draft) return false;
            Draft=std::uint8_t(Design);
            Proofs=0;
            return true;
        }

        bool Prove(int Design,int Trial,int Approved)
        {
            if(!Valid(Approved) || Released || !Draft || Design!=Draft ||
               Trial<0 || Trial>1 || Proofs!=Trial || !Comparison(Design,Trial).Passed) return false;
            Proofs=std::uint8_t(Proofs|(1<<Trial));
            return true;
        }

        bool Release(int Design,int Approved)
        {
            if(!Valid(Approved) || Released || Design!=Draft || Proofs!=3) return false;
            Released=Draft;
            ReleasedAt=std::uint8_t(Approved);
            return true;
        }

        int TechFor(int Job) const
        {
            // Approved count is the first zero-based job eligible for this design.
            return Released && Job>=ReleasedAt && Valid(5) ? int(Released)<<10 : 0;
        }

        template<class Archive> bool Fields(Archive& Ar)
        {
            auto Record=*this;
            Ar<<Record.Draft<<Record.Proofs<<Record.Released<<Record.ReleasedAt;
            // The owner checks Valid(actual approvals) after restoring transit.
            if(Ar.IsError() || !Record.Valid(5)) return false;
            *this=Record;
            return true;
        }
    };
}
