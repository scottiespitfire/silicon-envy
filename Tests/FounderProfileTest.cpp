#ifdef NDEBUG
#undef NDEBUG
#endif
#include "FounderProfile.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <cstring>

namespace
{
    using Vectra::FFounderProfile;
    using Byte=std::uint8_t;

    struct FWire
    {
        std::array<Byte,29> Data{};
        std::size_t Offset=0;
        bool Reading=false;
        void Serialize(void* Field,std::size_t N)
        {
            assert(Offset+N<=Data.size());
            if(Reading) std::memcpy(Field,Data.data()+Offset,N);
            else std::memcpy(Data.data()+Offset,Field,N);
            Offset+=N;
        }
        FWire& operator<<(Byte& Value) { Serialize(&Value,1); return *this; }
    };
}

int main()
{
    static_assert(FFounderProfile::FieldBytes==29);
    const FFounderProfile Original{"Alex",2,1,0,0,0,0,0,1};
    assert(Original==FFounderProfile{} && Original.Valid());
    assert(!FFounderProfile{""}.Valid());
    assert(!FFounderProfile{" Eve"}.Valid());
    assert(!FFounderProfile{"Eve "}.Valid());
    assert(!FFounderProfile{"-&."}.Valid());
    assert(!FFounderProfile{"Eve\nG"}.Valid());
    auto BadName=Original;
    BadName.Name[20]='!';
    assert(!BadName.Valid());
    std::memset(BadName.Name,'A',sizeof(BadName.Name));
    assert(!BadName.Valid());

    FFounderProfile Arriving{"Chris-Art & Sons 123",5,4,3,2,1,2,1,0};
    assert(std::strlen(Arriving.Name)==20 && Arriving.Valid());
    FWire Bytes;
    Arriving.Fields(Bytes);
    assert(Bytes.Offset==29 && !std::memcmp(Arriving.Name,Bytes.Data.data(),21));
    const Byte Expected[]={5,4,3,2,1,2,1,0};
    assert(!std::memcmp(Bytes.Data.data()+21,Expected,8));
    const Byte Limits[]={6,6,5,6,3,3,3,2};
    for(std::size_t I=0;I<8;++I)
    {
        for(unsigned Value=0;Value<256;++Value)
        {
            auto Read=Bytes;
            Read.Reading=true;
            Read.Offset=0;
            Read.Data[21+I]=static_cast<Byte>(Value);
            FFounderProfile Loaded;
            Loaded.Fields(Read);
            assert(Read.Offset==29 && Loaded.Valid()==(Value<Limits[I]));
            assert((Loaded==Arriving)==(Value==Expected[I]));
        }
    }
    std::puts("PASS founder defaults, names, 29-byte layout and 2048 choice/key values");
}
