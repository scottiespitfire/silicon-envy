#ifdef NDEBUG
#undef NDEBUG
#endif
#include "LayoutPresets.h"
#include "PrintPlacement.h"
#include <cassert>
#include <cmath>
#include <cstdio>

int main()
{
    using namespace WorkshopMovement;
    using namespace Vectra;
    for(double Y : {0.,460.})
    for(double Yaw : {-180.,-157.,-37.,0.,37.,180.})
    {
        FSeats P{};
        P.CustomDesk=true;
        P.DeskX=-62.;
        P.DeskY=Y;
        P.DeskYaw=Yaw;
        AlignChair(P,-15.);
        const auto D=P.Desk(),S=P.Swivel();
        assert(P.CustomChair && P.ChairYaw>=-180. && P.ChairYaw<=180.);
        assert(std::abs(S.X-D.X+60.*D.C)<1.e-8 && std::abs(S.Y-D.Y+60.*D.S)<1.e-8);
        const double Face=S.C*D.C+S.S*D.S,Side=S.S*D.C-S.C*D.S;
        assert(Face*.819152044-Side*.573576436>=.99 && D.Overlaps(S));
        assert(ChairInReach(S,S.X-100.*D.C,S.Y-100.*D.S));
        assert(!ChairInReach(S,S.X+160.,S.Y+160.));
        assert(ChairPose(P,0.,true).X==S.X);
    }
    FSeats Default{};
    assert(ChairPose(Default,-15.,true).Y==-1.);
    assert(ChairPose(Default,-15.,false).X==-95.5);
    AlignChair(Default,-15.);
    assert(Default.ChairX==-75. && Default.ChairY==0. && Default.ChairYaw==-35.);
    assert(WallPrint::Set(0,0)==0 && WallPrint::Set(0,1)==2048);
    assert(WallPrint::Set(123,8)==123 && WallPrint::Set(123,-1)==123);
    FLayoutPresets Presets;
    for(int I=0;I<WallPrint::Count;++I)
    {
        const auto Hook=WallPrint::Hooks[I];
        assert(Hook.X-21.>=-125. && Hook.X+21.<=60. && Hook.Z+24.5<=285.);
        const unsigned Other=(1u<<28)|(1u<<14);
        FLayoutPreset P;
        P.Bits=WallPrint::Set(Other,I);
        assert(WallPrint::Index(P.Bits)==I && (P.Bits&~WallPrint::Mask)==Other);
        assert(Presets.Store(0,P,0) && Presets.Valid());
        FLayoutPreset Recalled;
        assert(Presets.Recall(0,0,Recalled) && Recalled.Bits==P.Bits);
        P.Bits|=1u<<29;
        assert(!Presets.Store(0,P,0));
    }
    std::puts("PASS chair alignment, reach, rail and eight wall print positions");
}
