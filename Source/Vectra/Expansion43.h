#pragma once
#include <cstdint>
namespace Vectra
{
    struct FExpansion43
    {
        std::uint8_t Mask{};
        static constexpr int Bytes=1;
        bool operator==(const FExpansion43&) const = default;
        bool Has(int Row) const {return Row>=0 && Row<3 && (Mask&(1u<<Row));}
        static constexpr int Price(int Row) {return Row==0?165:Row==1?300:Row==2?420:0;}
        int Cost() const { return Has(2)?885:165*Has(0)+300*Has(1); }
        int Capacity() const {return Has(2)?8:Has(0)?(Has(1)?4:2):1;}
        bool Valid(int Approved,bool Retail,int Pairs) const
        {
            return Mask<=7 && (!Has(0)||Approved>=2) && (!Has(1)||Retail) &&
                (!Has(2)||(Pairs>0 && Has(0) && Has(1)));
        }
        template<class A> bool Fields(A& Ar) {Ar<<Mask;return !Ar.IsError() && Mask<=7;}
    };
}
