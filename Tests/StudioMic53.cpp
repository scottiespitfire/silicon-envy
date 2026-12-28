// Standalone C++20 tests for 48 kHz phone playback and indoor contacts.
#include "../Source/Vectra/WorkshopRadioDSP.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <vector>

using namespace Vectra;
using Audio53=std::vector<float>;
constexpr int Rate53=Radio::SampleRate;

static float Rms53(const Audio53& Samples,int Start,int Length)
{
    double E=0.;
    for(int I=Start; I<Start+Length; ++I)
    {
        const float X=Samples[2*I];
        assert(std::isfinite(X) && std::abs(X)<1.f && X==Samples[2*I+1]);
        E+=X*X;
    }
    return float(std::sqrt(E/Length));
}

static Audio53 Mix53(int Id,float Level,int Block)
{
    Radio::FNewsVoice Voice;
    constexpr int N=2*Rate53;
    std::vector<std::int16_t> Take(N);
    Audio53 Samples(2*N);
    for(int I=0; I<N; I+=Block)
        Voice.Add(Samples.data()+2*I,std::min(Block,N-I),Id,I,Take.data(),N,Level,0.f,8500.f);
    Audio53 End(2048);
    Voice.Add(End.data(),1024,0,0,nullptr,0,0.f,0.f,8500.f);
    assert(Rms53(End,200,824)==0.f);
    return Samples;
}

int main()
{
    const auto Fan=Mix53(92,1.f,512),Clock=Mix53(93,1.f,512);
    assert(Fan==Mix53(92,1.f,239) && Fan==Mix53(94,1.f,1024));
    const float Noisy=Rms53(Fan,0,2*Rate53);
    assert(Noisy>.002f && Noisy<.01f);
    assert(Rms53(Mix53(92,.5f,1024),0,2*Rate53)==Noisy*.5f);
    assert(Rms53(Mix53(92,0.f,512),0,2*Rate53)==0.f);
    assert(Rms53(Mix53(95,1.f,512),0,2*Rate53)==0.f);
    for(int I=0; I<2; ++I)
    {
        const int Start=I*Rate53;
        assert(Rms53(Clock,Start,Rate53/2)==0.f);
        assert(Rms53(Clock,Start+Rate53*53/100,1700)>.001f);
    }
    // Hang up in the middle of a fan cycle. Neither the playback head
    // nor the previous room survives the standard 192-sample ramp.
    Radio::FNewsVoice Voice;
    std::vector<std::int16_t> Take(Rate53);
    Audio53 Head(8192),End(8192),Replay(8192);
    Voice.Add(Head.data(),4096,92,0,Take.data(),Rate53,1.f,0.f,8500.f);
    Voice.Add(End.data(),4096,0,0,nullptr,0,0.f,0.f,8500.f);
    assert(Rms53(End,192,3904)==0.f);
    Voice.Add(Replay.data(),4096,92,0,Take.data(),Rate53,1.f,0.f,8500.f);
    assert(Head==Replay);
    // A new phrase draws the room down without changing the voice.
    Foley53::FStudioMic Open,Talking;
    double A=0.,B=0.;
    for(int I=0;I<Rate53;++I)
    {
        const float X=Open.Room(92,I,Rate53,0.f),Y=Talking.Room(92,I,Rate53,.08f);
        A+=X*X; B+=Y*Y;
    }
    assert(B<A*.4);
    std::vector<std::int16_t> Dry(Rate53/2);
    for(int I=0; I<int(Dry.size()); ++I) Dry[I]=std::int16_t((I/2%2) ? 1800 : -1800);
    auto First=Dry,Next=Dry,Rug=Dry;
    Foley53::RollStep(First.data(),int(Dry.size()/2),false,false,0);
    Foley53::RollStep(Next.data(),int(Dry.size()/2),false,false,32);
    Foley53::RollStep(Rug.data(),int(Dry.size()/2),true,false,0);
    assert(First!=Dry && Next!=First && Rug!=First && First[0]!=Next[0]);
    for(int I=0;I<int(Dry.size());I+=2)
    {
        assert(First[I]==First[I+1] && std::abs(First[I])<3200);
        if(I>=21600) assert(First[I]==Dry[I]);
    }
    std::puts("PASS Night Drive fan, clock, gain, interruption, repeat and heel response");
}
