#include "../Source/Vectra/CookingToast.h"
#include <cassert>

int main()
{
    using T=Vectra::FCookingToast;
    T Pan;
    assert(Pan.Act() && Pan.Hot() && !Pan.Act());
    Pan.Advance(1.99);
    assert(!Pan.Ready());
    Pan.Advance(.32);
    T Reload;
    Reload.Restore(Pan.Snapshot());
    assert(Reload.Ready() && Reload.Act() && Reload.Side==T::Second);
    assert(!Reload.Act());
    Reload.Advance(5.81);
    Reload.Restore(Reload.Snapshot());
    Reload.Advance(.25);
    assert(Reload.Side==T::Burnt && Reload.Act() && Reload.Side==T::Off);
    assert(Pan.Act());
    Pan.Advance(2.);
    assert(Pan.Act() && !Pan.Act());
    Pan.Advance(4320.);
    assert(Pan.Snapshot()==3 && T::Valid(0x80,3) && T::Valid(0x5000,3));
    assert(!T::Valid(0,3) && !T::Valid(0x8080,3) && !T::Valid(0x40,1));
    constexpr double Durations[][2]={{2.,2.},{3.,2.},{2.5,1.5},{4.,2.5}};
    T Menu;
    Menu.Cycle(-1);
    assert(Menu.Recipe==3 && !T::Valid(0,0,Menu.Recipe));
    Menu.Cycle(1);
    assert(Menu.Recipe==0 && !T::Valid(0,1,4) && !T::Valid(0,257));
    for(unsigned char Dish=0; Dish<T::Count; ++Dish)
    {
        T Cook;
        Cook.Recipe=Dish;
        assert(Cook.Act());
        for(int Face=0; Face<2; ++Face)
        {
            const double Ready=Durations[Dish][Face];
            const double Burn=Dish ? Ready+3. : 6.;
            Cook.Cycle(1);
            assert(Cook.Recipe==Dish && Cook.BurnAt()==Burn);
            for(int Quarter=0; Quarter<32; ++Quarter)
            {
                const auto Code=static_cast<unsigned char>(Face+1+8*Quarter);
                assert(T::Valid(0,Code,Dish)==(Quarter*.25<Burn));
                if(Quarter*.25>=Burn) continue;
                T Saved;
                Saved.Restore(Code,Dish);
                assert(Saved.Snapshot()==Code && Saved.Recipe==Dish);
                assert(Saved.Ready()==(Quarter*.25>=Ready));
                Saved.Advance(Burn-Quarter*.25);
                assert(Saved.Side==T::Burnt && T::Valid(0,Saved.Snapshot(),Dish));
                assert(Saved.Act() && !Saved.Recipe && Saved.Side==T::Off);
            }
            Cook.Advance(Ready-.01);
            assert(!Cook.Ready() && !Cook.Act());
            Cook.Advance(.02);
            assert(Cook.Ready() && Cook.Act());
        }
        assert(Cook.Side==T::Plated && !Cook.Act());
        assert(T::Valid(0x80,3,Dish) && T::Valid(0x3000,3,Dish) && !T::Valid(0,3,Dish));
    }
    for(unsigned I=0; I<256; ++I)
    {
        assert(T::Valid(0,I)==(!I || I==4 || (I<192 && (I%8==1 || I%8==2))));
        assert(T::Valid(0x2000,I)==(!I || I==3));
    }
}
