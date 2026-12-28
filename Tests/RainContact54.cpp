// Standalone C++20 checks for the per-voice shower and single-voice footfall.
#include "../Source/Vectra/RainContact54.h"
#include "../Source/Vectra/RoomTone54.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <vector>

using namespace Vectra::Rain54;

static std::array<float,12000> Response(ESurface Source,float Open)
{
    FContact Filter;
    Vectra::Acoustics::FRoof54 Roof;
    std::array<float,12000> Result{};
    for(int I=0;I<24000;++I) assert(Filter.Filter(0.f,Source,Open)==0.f);
    for(int I=0;I<12000;++I)
    {
        float Sample=Filter.Filter(I==0 ? .5f : 0.f,Source,Open);
        if(Source==ESurface::Roof) Sample=Roof.Filter(Sample);
        assert(std::isfinite(Sample) && std::abs(Sample)<.9f);
        if(I>5000) assert(std::abs(Sample)<.00001f);
        Result[I]=Sample;
    }
    return Result;
}

int main()
{
    const auto Pane=Response(ESurface::Sash,0.f);
    const auto Garden=Response(ESurface::Sash,1.f);
    const auto Pavers=Response(ESurface::Paving,1.f);
    const auto Slider=Response(ESurface::Slider,1.f);
    const auto Roof=Response(ESurface::Roof,0.f);
    assert(Pane==Response(ESurface::Slider,0.f));
    assert(Garden[0]<Pane[0] && Pane[0]<Pavers[0]);
    assert(Pane!=Roof && Roof!=Pavers && Roof!=Garden);
    assert(std::abs(Slider[0]-Pavers[0])<.001f);
    FContact Moving;
    for(int I=0;I<48000;++I)
    {
        const float Prev=Moving.Open;
        Moving.Filter(.22f,ESurface::Slider,(I/720)%2 ? 1.f : 0.f);
        assert(std::abs(Prev-Moving.Open)<.00045f);
    }
    for(unsigned Floor=0;Floor<5;++Floor)
    {
        unsigned Seen=0;
        for(unsigned Step=0;Step<4096;++Step)
        {
            const auto Pick=ContactIndex(Step,Floor);
            assert(Pick<8 && Pick%2==Step%2);
            if(Step>=2) assert(Pick!=ContactIndex(Step-2,Floor));
            Seen|=1u<<Pick;
            if(Step%8==7) {assert(Seen==255u);Seen=0;}
        }
    }
    std::vector<float> Water(16500);
    for(int I=0;I<16500;++I) Water[I]=.043f*std::sin(I*.731f)+.016f*std::sin(I*.077f);
    const std::vector<std::int16_t> Dry(24000,190);
    auto Render=[&](EGround Floor,unsigned Step,float Wet,bool Quick,bool Missing=false){
        auto Stereo=Dry;
        WetSole(Stereo.data(),12000,Missing ? nullptr : Water.data(),int(Water.size()),
                Floor,Step,Wet,.05f,.58f,Quick);
        for(int I=0;I<24000;++I)
        {
            assert(std::abs(Stereo[I])<1800);
            if(I<830 || I>=22000) assert(Stereo[I]==Dry[I]);
        }
        return Stereo;
    };
    using G=EGround;
    for(bool Quick:{false,true})
    {
        assert(Render(G::Grass,7,0.f,Quick)==Dry);
        const auto Wet=Render(G::Concrete,7,1.f,Quick);
        assert(Wet!=Dry && Wet==Render(G::Concrete,7,1.f,Quick));
        assert(Wet!=Render(G::Paver,7,1.f,Quick));
        assert(Wet!=Render(G::Grass,7,1.f,Quick));
        assert(Wet!=Render(G::Concrete,7,.5f,Quick));
        assert(Wet!=Render(G::Concrete,15,1.f,Quick));
        assert(Render(G::Concrete,7,1.f,Quick,true)!=Dry);
    }
    std::puts("RainContact54 passed: surface responses and decay, moving apertures, 20480 shoe selections, wet/dry walk and run, missing source.");
}
