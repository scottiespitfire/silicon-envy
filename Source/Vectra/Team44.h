#pragma once
#include <cstdint>
namespace Vectra
{
    struct FTeam44
    {
        static constexpr int Lease=125, Onboard=60, Bytes=6;
        std::uint8_t Leased=0,Hired=0;
        std::int32_t AtMove=0;
        bool operator==(const FTeam44&) const = default;
        int Spent() const {return Lease*Leased+Onboard*Hired;}
        bool Valid(bool CanMove,int Completed) const
        {
            return Leased<=1 && Hired<=Leased && (Leased?CanMove && AtMove>=0 && AtMove<=Completed:AtMove==0);
        }
        template<class A> bool Fields(A& Ar) {Ar<<Leased<<Hired<<AtMove;return !Ar.IsError() && Valid(true,10000);}
    };
}
