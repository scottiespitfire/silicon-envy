#include "StudioCompany43.h"
#include "LateShift47.h"

int main()
{
    using namespace StudioTests;
    using namespace Vectra::LateShift47;
    constexpr double Start=583., Scale=3.;
    const double Midnight=(1440.-Start)*Scale;
    const double Air=FirstAir(0.,Start,Scale);
    assert(Air==Midnight+1080.*Scale && FirstAir(Midnight-.01,Start,Scale)==Air);
    assert(FirstAir(Midnight,Start,Scale)==Air+1440.*Scale);
    assert(FirstAir(-1.,Start,Scale)<0. && LiveAge(0.,-1.,Scale)<0.);
    for(int I=0;I<3;++I)
    {
        const double At=Air+I*120.*Scale;
        assert(LiveAge(At-.01,Air,Scale)<0. && LiveAge(At,Air,Scale)==0.);
        assert(LiveAge(At+5.,Air,Scale)==5. && LiveAge(At+10.,Air,Scale)<0.);
    }
    assert(LiveAge(Air+360.*Scale,Air,Scale)<0.);
    const auto Has=[](const FInbox& Box,int Clip){return (Box.Mask&(1u<<(Clip-91)))!=0;};
    FInbox All;
    for(int I=89;I<=110;++I) { All.Add(I); All.Add(I); }
    assert(All.Count==16 && All.Mask==65535u);
    assert(!Related54(All,92) && Related54(All,95)==96 && Related54(All,105)==97);
    assert(Related54(All,99)==101 && Related54(All,103)==99 && Related54(All,104)==100);
    FInbox Recent;
    Recent.Add(103);
    assert(!Related54(Recent,103));
    Recent.Add(99);
    Recent.Add(101);
    assert(Related54(Recent,99)==103 && Related54(Recent,103)==99);
    auto S=Sim::NewCompany(true);
    assert(Inbox(S,-1.).Count==1 && Inbox(S,-1.).Items[0]==95);
    Ship(S);
    assert(!Has(Inbox(S,-1.),92) && !Has(Inbox(S,-1.),96));
    S.Advance(float(S.EffectiveTransitDuration()));
    const auto Mail=Inbox(S,-1.);
    assert(Mail.Items[0]==92 && Has(Mail,96) && Has(Mail,95));
    assert(!Has(Mail,93) && !Has(Mail,99) && !Has(Mail,91));
    assert(S.BeginNextOrder(S.Revision()) && Has(Inbox(S,-1.),97));
    assert(S.DraftMail47(FEdition::Jules47,S.Revision()));
    const auto Draft=S.Snapshot();
    assert(!Has(Inbox(S,-1.),97) && Has(Inbox(S,-1.),92));
    Reopen(S);
    assert(S.Snapshot()==Draft && !Has(Inbox(S,-1.),91));
    std::puts("LATE_SHIFT_47_PASS");
}
