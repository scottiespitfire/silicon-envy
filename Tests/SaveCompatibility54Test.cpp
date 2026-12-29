#include "SaveCompatibility54.h"
#include <array>
#include <cassert>
#include <cstdio>

int main()
{
    using namespace Vectra::SaveCompatibility54;
    std::array<std::uint8_t,16> Bytes{0x53,0x45,0x4e,0x56,48,0,0,0,0,0,0,0,8};
    auto Probe=[&](unsigned N){ return Newer(Bytes.data(),N,48,8); };
    assert(!Probe(16));
    Bytes[4]=49;
    assert(!Probe(7) && Probe(8) && Probe(16));
    Bytes[0]=0;
    assert(!Probe(16));
    Bytes[0]=0x53;
    Bytes[4]=0;
    Bytes[5]=1;
    assert(Probe(16));
    Bytes[4]=48; Bytes[5]=0; Bytes[12]=9;
    assert(!Probe(15) && Probe(16));
    Bytes[12]=7;
    Bytes[4]=24;
    assert(!Probe(16));
    for (auto A : {ERead::Good,ERead::Unreadable,ERead::Missing,ERead::Newer,ERead::Corrupt})
        for (auto B : {ERead::Good,ERead::Unreadable,ERead::Missing,ERead::Newer,ERead::Corrupt})
        {
            bool Reserved=A==ERead::Newer || B==ERead::Newer;
            assert(Protected(A,B)==Reserved);
            assert(Writable(A,B)==(!Reserved && A!=ERead::Unreadable && B!=ERead::Unreadable));
        }
    std::puts("PASS save header boundaries and all 25 primary/backup combinations");
}
