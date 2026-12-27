// Portable stock qualification and craft fixture checks. No save or engine dependencies.
#include <cstdint>
#include <cassert>
#include <cstdio>
using uint8 = std::uint8_t;
using uint16 = std::uint16_t;
#include "GpuTuning.h"
using namespace Vectra;

int main()
{
    const FBoardSpec cards[]={StarterBoards[0],StarterBoards[1],Boards[0],Boards[1],Boards[2]};
    int cases=0;
    for(auto card:cards)
    {
        for(int i=0;i<=240;++i)
            assert(ReadBenchmarkTuned(card,i/240.f,{}).Reading==ReadBenchmark(card,i/240.f));
        for(int variant=0;variant<729;++variant)
        {
            FBenchTuningConfig cfg;
            auto& build=cfg.Product;
            int choices=variant;
            for(int k=0;k<6;++k) { build.Choice(k)=choices%3; choices/=3; }
            auto clean=FAssemblyDefects::Clean();
            clean.bUseLiquidMetal=build.Interface==2;
            for(float quality:{.74f,.88f,1.f,1.14f})
            {
                const auto r=ReadBenchmarkTuned(card,1.f,{},quality,cfg,clean);
                assert(r.PassedSpec && !r.Metrics.ClockUnstable && !r.Metrics.ThermalThrottle);
                assert(r.Metrics.TunedScore>=RequiredScoreFor(card));
                for(int fault:{0,1})
                {
                    auto bad=clean;
                    bad.bLiquidMetalShort=fault==0;
                    bad.bColdSolderJoint=fault==1;
                    const auto f=ReadBenchmarkTuned(card,1.f,{},quality,cfg,bad);
                    assert(!f.PassedSpec && f.Metrics.TunedScore<RequiredScoreFor(card));
                    assert(!LoadPremiumMarks(card,RequiredScoreFor(card),{},quality,cfg,bad));
                }
                if(card.PowerWatts==60)
                    assert(ReadBenchmarkTuned(card,1.f,{10,125,0,0,10},quality,cfg,clean).Reading.Watts<=75.f);
                ++cases;
            }
        }
    }
    const auto& eli=cards[0];
    const auto& nora=cards[1];
    auto clean=FAssemblyDefects::Clean();
    assert(Craft::Value(Craft::All|LoadPremiumMarks(eli,8000,{},1.f,{},clean))==24);
    clean.bUseLiquidMetal=true;
    const FGpuTuning tuned{4,95,0,0,6};
    assert(ReadBenchmarkTuned(nora,1.f,tuned,1.f,{},clean).Metrics.TunedScore==12150);
    assert(Craft::Value(Craft::All|LoadPremiumMarks(nora,11000,tuned,1.f,{},clean))==54);
    // The applied material persists even when the player changes the selector.
    clean.AppliedMetalFraction=0.f;
    const auto base=ReadBenchmarkTuned(nora,1.f,tuned,1.f,{},clean);
    clean.AppliedMetalFraction=.5f;
    const auto mix=ReadBenchmarkTuned(nora,1.f,tuned,1.f,{},clean);
    clean.AppliedMetalFraction=1.f;
    const auto metal=ReadBenchmarkTuned(nora,1.f,tuned,1.f,{},clean);
    assert(base.Reading.Celsius>mix.Reading.Celsius && mix.Reading.Celsius>metal.Reading.Celsius);
    assert(ReadBenchmarkTuned(nora,0.f,tuned,1.f,{},clean).Reading.Celsius==ReadBenchmark(nora,0.f).Celsius);
    auto throttled=metal;
    throttled.Metrics.ThermalThrottle=true;
    assert(!EvaluateChallenge(3,metal,throttled) && !EvaluateChallenge(3,throttled,metal));
    clean.ThermalPasteCoverage=.5f;
    assert(!LoadPremiumMarks(nora,11000,tuned,1.f,{},clean));
    std::printf("GPU_EDITION_PASS %d qualification cases, both craft routes\n",cases);
}
