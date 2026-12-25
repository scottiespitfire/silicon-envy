#ifdef NDEBUG
#undef NDEBUG
#endif
#include "LayoutPresets.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <limits>
#include <type_traits>

using namespace Vectra;

namespace
{
    // A bounded byte stream with the same scalar operations as the save archive.
    // No save files or player profiles are needed for these fault cases.
    struct FBytes
    {
        std::array<unsigned char,906> Data{};
        std::size_t Size=Data.size(), Offset=0;
        bool Reading=false, Error=false;
        bool IsLoading() const { return Reading; }
        bool IsError() const { return Error; }
        template<class T> FBytes& operator<<(T& V)
        {
            static_assert(std::is_same_v<T,std::uint8_t> || std::is_same_v<T,std::uint32_t> ||
                          std::is_same_v<T,double>);
            if(Error || Offset+sizeof(T)>Size) { Error=true; return *this; }
            if(Reading) std::memcpy(&V,Data.data()+Offset,sizeof(T));
            else std::memcpy(Data.data()+Offset,&V,sizeof(T));
            Offset+=sizeof(T);
            return *this;
        }
    };

    FBytes Encode(FLayoutPresets Book)
    {
        FBytes Archive;
        assert(Book.Serialize(Archive));
        assert(!Archive.Error && Archive.Offset==FLayoutPresets::FieldBytes);
        Archive.Reading=true;
        Archive.Offset=0;
        return Archive;
    }

    FLayoutPreset Example()
    {
        FLayoutPreset P{};
        P.Bits=(1u<<28)|(1u<<26)|(1u<<20)|(1u<<11)|(2u<<5)|31u;
        P.Layout=1|4|16|32|64|128;
        P.HasBayPose=1;
        P.BayX=-11.; P.BayY=426.; P.BayAngle=21.;
        P.Positioned=1;
        P.RugX=-91.; P.RugY=9.; P.RugYaw=-27.;
        auto& S=P.Seats;
        S.X=-384.; S.Y=1.; S.Yaw=2.;
        S.CustomChair=true;
        S.ChairX=-109.; S.ChairY=-118.; S.ChairYaw=4.;
        S.ConsoleX=-44.; S.ConsoleY=-198.; S.ConsoleYaw=-3.;
        S.CustomDesk=true;
        S.DeskX=6.; S.DeskY=-123.; S.DeskYaw=-7.;
        S.PrinterX=-19.; S.PrinterY=69.;
        for(int I=1; I<=6; ++I)
        {
            S.ToolX[I]=I*.01;
            S.ToolY[I]=-I*.02;
        }
        assert(WorkshopMovement::FindPotSpot(S,0) && WorkshopMovement::FindPotSpot(S,1));
        return P;
    }
}

int main()
{
    static_assert(FLayoutPresets::FieldBytes==906);
    const auto P=Example();
    FLayoutPresets Full,Other;
    assert(Full.Store(0,P,EquipmentLegacy));
    auto Inset=FLayoutPreset{};
    Inset.Bay=1;
    assert(Full.Store(1,Inset,1));
    assert(Full.Store(2,FLayoutPreset{},0));
    assert(Other.Store(1,P,EquipmentAll));
    const auto Bytes=Encode(Full);
    for(const auto& Book : {Full,Other,FLayoutPresets{}})
    {
        auto Stream=Encode(Book);
        auto Read=Book==Full ? Other : Full;
        assert(Read.Serialize(Stream) && Stream.Offset==Stream.Size && Read==Book);
        assert(Encode(Read).Data==Stream.Data);
    }
    // A short read at any boundary must leave the entire destination unchanged.
    auto Live=Other;
    for(std::size_t N=0; N<Bytes.Size; ++N)
    {
        auto Stream=Bytes;
        Stream.Size=N;
        assert(!Live.Serialize(Stream) && Stream.Error && Live==Other);
    }
    // The wire representation stores each Boolean in one canonical byte.
    for(std::size_t Slot=0; Slot<3; ++Slot)
        for(int Offset : {0,6,7,8,106,131,268,285})
        {
            auto Invalid=Bytes;
            Invalid.Data[Slot*302+Offset]=2;
            assert(!Live.Serialize(Invalid) && Live==Other);
        }
    auto Invalid=Encode(FLayoutPresets{});
    Invalid.Data[9]=1;
    assert(!Live.Serialize(Invalid) && Live==Other);
    auto Corrupt=Full;
    Corrupt.Slots[0].Seats.ToolX[0]=1.;
    FBytes Out;
    assert(!Corrupt.Serialize(Out) && Out.Offset==0);
    const auto Reject=[&](const FLayoutPreset& Bad,int Mask=EquipmentAll)
    {
        assert(!Live.Store(1,Bad,Mask) && Live==Other);
    };
    auto Bad=P; Bad.Seats.Y=std::numeric_limits<double>::quiet_NaN(); Reject(Bad);
    Bad=P; Bad.BayAngle=181.; Reject(Bad);
    Bad=P; Bad.Bay=1; Reject(Bad);
    Bad=P; Bad.Positioned=0; Reject(Bad);
    Bad=P; Bad.RugX=std::numeric_limits<double>::infinity(); Reject(Bad);
    Bad=P; Bad.Seats.CustomDesk=false; Reject(Bad);
    Bad=P; Bad.Seats.CustomChair=false; Reject(Bad);
    Bad=P; Bad.Seats.ToolY[3]=-500.; Reject(Bad);
    Bad=P; Bad.Seats.OnDesk[1]=false; Reject(Bad);
    Bad=P; Bad.Layout=3; Reject(Bad);
    Bad=P; Bad.Bits=2u<<20; Reject(Bad);
    Bad=P; Bad.Bits=1u<<29; Reject(Bad);
    Reject(P,EquipmentAll&~(1<<EquipPrinter));
    Reject(P,EquipmentAll&~(1<<EquipMat));
    Reject(Inset,0);
    auto Newer=P;
    assert(Full.Recall(2,EquipmentAll,Newer));
    assert(Newer.HasBayPose && Newer.BayX==P.BayX && Newer.BayY==P.BayY && Newer.BayAngle==P.BayAngle);
    assert(Newer.Seats.PrinterY==P.Seats.PrinterY && Newer.Seats.ToolY[6]==P.Seats.ToolY[6]);
    assert(Newer.Bits==31u && !Newer.Seats.OnDesk[0] && !Newer.Seats.OnDesk[1]);
    std::puts("PASS - 906 bytes, every truncated read, invalid flags, atomic recall and full pose round trips.");
}
