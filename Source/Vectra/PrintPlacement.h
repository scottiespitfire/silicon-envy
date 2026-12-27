#pragma once

namespace Vectra::WallPrint
{
    // Keep both historical hangers at indices 0 and 1. Bit 29 stays
    // reserved. The two high bits extend the position without new fields.
    inline constexpr unsigned Mask=(1u<<11)|(3u<<30);
    struct FHook { double X,Z; };
    inline constexpr FHook Hooks[]={
        {33.,157.},{-44.,211.},{-88.,157.},{-88.,211.},
        {-44.,157.},{-5.,211.},{-5.,157.},{33.,211.}
    };
    inline constexpr int Count=sizeof(Hooks)/sizeof(Hooks[0]);
    constexpr int Index(unsigned Bits) { return int(((Bits>>11)&1u)|((Bits>>30)<<1)); }
    constexpr unsigned Set(unsigned Bits,int Pick)
    {
        return Pick<0 || Pick>=Count ? Bits :
            (Bits&~Mask)|((unsigned(Pick)&1u)<<11)|((unsigned(Pick)>>1)<<30);
    }
}
