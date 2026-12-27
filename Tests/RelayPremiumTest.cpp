#include <cstdint>
#include <cassert>
#include <cstdio>
using uint8 = uint8_t;
using uint16 = uint16_t;
#include "GpuTuning.h"
using namespace Vectra;
int main()
{
    using namespace Craft;
    const auto clean=FAssemblyDefects::Clean();
    FBenchTuningConfig cfg;
    auto s=FCompanySimulation::NewCompany(true);
    for(int job=0;job<5;++job)
    {
        const auto card=s.BoardAt(s.Tier());
        const int target=s.RequiredScore();
        float minrpm=4000; int observed=0, best=0, count=0;
        for(int cooling=0;cooling<=2;++cooling)
        for(int watts=80;watts<=125;watts+=5)
        for(int core=0;core<=10;++core)
        for(int mem=0;mem<=10;mem+=2)
        for(int fan : {-2,0,3})
        {
            FGpuTuning tune{int8_t(core),int8_t(watts),int8_t(fan),uint8_t(cooling==1),int8_t(mem)};
            auto def=clean; def.bUseLiquidMetal=cooling==2;
            const int mask=LoadPremiumMarks(card,target,tune,1.f,cfg,def);
            assert(!LoadPremiumMarks(card,target,tune,1.f,cfg,def,BenchPeakStart-.01f));
            assert(mask==LoadPremiumMarks(card,target,tune,1.f,cfg,def,1.01f));
            observed|=mask;
            const auto end=ReadBenchmarkTuned(card,1.f,tune,1.f,cfg,def);
            if(end.PassedSpec && !end.Metrics.ThermalThrottle && !end.Metrics.PowerUnstable && !end.Metrics.VramOverheat) minrpm=std::min(minrpm,end.Reading.FanRPM);
            if(end.Metrics.PowerUnstable || end.Metrics.ThermalThrottle || !end.PassedSpec) assert(!mask);
            if(Value(mask)>Value(best)) best=mask;
            ++count;
        }
        printf("min rpm %.1f  ",minrpm);printf("%d GB, %d tunes, reachable %d, best %d\n",card.MemoryGB,count,observed,Value(best));
        assert(observed==(job?Extras:0));
        auto damaged=clean;
        damaged.bLiquidMetalShort=true;
        assert(!LoadPremiumMarks(card,target,FGpuTuning{},1.f,cfg,damaged));
        for(int i=0;i<PartCount;++i) assert(s.ChangeCart(i,s.Required(i),s.Revision()));
        assert(s.Checkout(s.Revision()));
        s.Advance(16);
        assert(s.Unpack(s.Revision()) && s.TakeKit(s.Revision()) && s.SetDown(s.Revision()));
        for(int i=0;i<12 && !s.Assembled();++i) assert(s.FitNext(s.Revision()));
        assert(s.Assembled() && s.SetCraft(Prep,s.Revision()));
        const int before=s.Cash();
        for(int repeat=0;repeat<2;++repeat)
        {
            assert(s.StartBenchmark(s.Revision()));
            assert(s.CraftMarksForJob(job)==Prep);
            s.Advance(13);
            assert(s.MeetsSpec());
            if(best&Fast) s.OverrideBenchmarkScore((target*11+9)/10);
            assert(s.SetCraft(All|best,s.Revision()));
            assert(!s.SetCraft(All|best,s.Revision()));
            assert(s.Cash()==before && s.CertifiedPremium()==Value(All|best));
            assert(s.Restore(s.Snapshot()));
        }
        auto changed=s;
        assert(changed.UndoFit(changed.Revision()) && changed.FitNext(changed.Revision()));
        assert(changed.Assembled() && changed.WasTested(changed.Tier()) && !changed.HasResult());
        assert(!changed.CertifiedPremium() && !changed.LiftCard(changed.Revision()));
        assert(changed.Restore(changed.Snapshot()) && !changed.CertifiedPremium());
        assert(s.LiftCard(s.Revision()) && s.PackCard(s.Revision()) && s.PrintLabel(s.Revision()));
        assert(s.TakeLabel(s.Revision()) && s.ApplyLabel(s.Revision()) && s.TakeParcel(s.Revision()));
        assert(s.StageBox(s.Revision()) && s.SchedulePickup(s.Revision()));
        s.Advance(10.f);
        assert(s.Cash()==before+FFirstOrder::UnitPrice(card.Score)+Value(All|best));
        assert(s.Restore(s.Snapshot()) && s.Statement().Balance==s.Cash());
        s.Advance(60.f); s.Advance(60.f);
        if(job<4) assert(s.BeginNextOrder(s.Revision()) && s.Restore(s.Snapshot()));
    }
    puts("RELAY_PREMIUM_PASS");
}
