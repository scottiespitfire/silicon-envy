#pragma once
#include <cstdint>

namespace Vectra
{
    enum class EService41 : std::uint8_t { Waiting, Healthy, Claim, Inspected, Repaired, Exchange };

    // Paid repairs and the actual low through the turn belong to the sold edition.
    // The approval clock already lives in company history. There is no second timer.
    struct FService41
    {
        std::uint8_t DamageMask{};
        std::uint16_t RepairCost{};
        std::uint8_t Stage[5]{}, Bill[5]{};
        std::uint16_t Turn[5]{};
        static constexpr int Bytes=3+5*4;
        bool operator==(const FService41&) const = default;

        int Spent() const
        {
            int Total=RepairCost;
            for(auto Amount:Bill) Total+=Amount;
            return Total;
        }
        bool Valid(int JobCount) const
        {
            if(JobCount<1 || JobCount>5 || DamageMask>=8) return false;
            for(int I=0; I<5; ++I)
            {
                if(Stage[I]>static_cast<std::uint8_t>(EService41::Exchange) || Turn[I]>10000 ||
                   (I>=JobCount && (Stage[I] || Turn[I] || Bill[I]))) return false;
                if(static_cast<EService41>(Stage[I])==EService41::Repaired)
                {
                    if(Bill[I]!=8 && Bill[I]!=12 && Bill[I]!=18) return false;
                }
                else if(Bill[I]) return false;
            }
            return true;
        }
        template<class Archive> bool Fields(Archive& Ar)
        {
            Ar<<DamageMask<<RepairCost;
            for(int I=0;I<5;++I) Ar<<Stage[I]<<Bill[I]<<Turn[I];
            return !Ar.IsError();
        }
    };
}
