#include "../Source/Vectra/Newsroom54.h"
#include "../Source/Vectra/WorkshopRadioDSP.h"
#include <cassert>
#include <cstdio>
#include <vector>

int main()
{
    using namespace Vectra::Newsroom54;
    FHistory H;
    auto Spot=[&](int N,int Slot=2,int Original=0,bool Short=false){
        return Story(N*72.+Slot*12.,72.,Slot,Original,Short,H);
    };
    for(int N=0;N<120;++N)
    {
        assert(Spot(N)==0 && Spot(N,0)==0 && Spot(N,3)==0 && Spot(N,4)==0);
        assert(Spot(N,1,89,true)==0 && Spot(N,1,90,true)==0);
        assert(Spot(N,5,6)==0);
    }
    assert(Spot(10,1)==Recall && Spot(5,1,84)==0 && Spot(5,1,84,true)==Memory);
    for(int N=0;N<16;++N) assert(Spot(N,5,75)==0);
    assert(Spot(17,5,75)==Pizza && Spot(19,5,76)==Parts);
    H.FirstApproval=24.1;
    assert(Spot(0)==0 && Spot(1)==First && Spot(2)==0);
    H.ReviewApproval=24.1;
    assert(Spot(2)==Review);
    H.TributeEnd=232.;
    assert(Spot(2)==Review && Spot(3)==Jules && Spot(4)==0 && Spot(8)==Jules);
    H.LotPaid=730.;
    assert(Spot(10)==Garage && Spot(11)==0);
    H.Customer=true;
    assert(Spot(11)==0);
    H.Hired=true;
    assert(Spot(11)==0);
    H.Tested=true;
    assert(Spot(11)==Interview && Spot(12)==0 && Spot(16)==Interview);
    assert(NextInterview(H,730.,12.)==816. && NextInterview(H,827.,12.)==816.);
    assert(NextInterview(H,828.,12.)==1176. && NextInterview(H,1188.,12.)<0.);
    H.Customer=false;
    assert(NextInterview(H,730.,12.)<0.);
    assert(Spot(11)==0 && Spot(16)==0);
    using namespace Vectra::Radio;
    FReceiver Receiver;
    std::vector<std::int16_t> Base(2*SampleRate,8000),Newest(2*SampleRate,-4000);
    Receiver.Attach(1,Base.data(),SampleRate);
    Receiver.Append(1,Newest.data(),SampleRate);
    auto Hear=[&](int Station,int Day){
        float Test[8192];
        Receiver.Render(Test,4096,Station,1.f,false,false,-1,Day);
        return Test[8191];
    };
    assert(Hear(1,1)>0 && Hear(1,2)>0);
    assert(Hear(0,2)==0 && Hear(1,2)<0);
    assert(Hear(4,3)==0 && Hear(1,3)<0);
    assert(Hear(0,3)==0 && Hear(1,3)>0);
    std::puts("PASS signed news, station premieres and bookmarks");
}
