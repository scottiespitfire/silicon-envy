#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../Source/Vectra/CoffeeProfile.h"
#include <cassert>
#include <cmath>
#include <cstdio>

int main()
{
    using Vectra::FCoffeeProfile;
    FCoffeeProfile Machine;
    assert(Machine.Code()==0 && Machine.Grind()==0 && Machine.Strength()==0);
    assert(std::abs(Machine.Finish()-3.51)<1.e-6 && Machine.Duration()==1.65);
    assert(Machine.GrinderPitch()==1.f && Machine.PumpPitch()==1.f && Machine.Concentration()==1.);
    assert(Machine.Adjust(1,0) && Machine.Code()==1);
    assert(Machine.Adjust(0,1) && Machine.Code()==4);
    assert(!Machine.Adjust(1,1));
    for (int Code=0;Code<=8;++Code)
    {
        FCoffeeProfile Saved;
        Saved.SetCode(Code);
        assert(Saved.Code()==Code);
        assert(Saved.GrindEnd()<Saved.Start() && Saved.Start()+Saved.Duration()+.2<Saved.Finish());
        assert(Saved.Finish()>3. && Saved.Finish()<4.5 && Saved.Concentration()>0.);
        assert(1.6/Saved.PumpPitch()<1.68 && 1.7/Saved.GrinderPitch()<1.93);
        auto Finer=Saved;
        if (Finer.Adjust(1,0))
            assert(Finer.Duration()>Saved.Duration() && Finer.GrinderPitch()<Saved.GrinderPitch());
        auto Bolder=Saved;
        if (Bolder.Adjust(0,1))
            assert(Bolder.Finish()>Saved.Finish() && Bolder.Concentration()>Saved.Concentration());
    }
    Machine.SetCode(-1);
    assert(Machine.Code()==0);
    Machine.SetCode(255);
    assert(Machine.Code()==0);
    std::puts("PASS nine coffee profiles, dial stops, default timing, pitch and recovery");
}
