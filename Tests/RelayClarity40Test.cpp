#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>
using uint8=std::uint8_t;
using uint16=std::uint16_t;
using int32=std::int32_t;
#include "RelayDiagnostics39.h"

// A byte stream for the portable field-order check. Real profile migration is
// exercised by the Unreal save route separately.
struct FMath { static float Clamp(float T,float A,float B){return std::clamp(T,A,B);} };
struct FArchive
{
    std::vector<uint8> Bytes;
    size_t Index=0;
    bool Read=false,Error=false;
    bool IsLoading() const {return Read;}
    bool IsError() const {return Error;}
    template<class T> FArchive& operator<<(T& V)
    {
        if(!Read) Bytes.resize(Index+sizeof(T));
        if(Index+sizeof(T)>Bytes.size()) Error=true;
        else if(Read) std::memcpy(&V,Bytes.data()+Index,sizeof(T));
        else std::memcpy(Bytes.data()+Index,&V,sizeof(T));
        Index+=sizeof(T);
        return *this;
    }
};
#include "Relay37.h"

using namespace Vectra;
using Book=FRunBook37;
using Sim=FCompanySimulation;

// Deterministic near-perfect VX90 fixture. All comparisons use the same cooler
// and physical contact, so a tuning-related trip should not imply a bad pad.
static void CheckMemoryHeat()
{
    FRun37 R;
    R.Id=1; R.Spec=Boards[0]; R.Job=2; R.SQ=1.1377f; R.Target=18000;
    R.Product.Tech=3; R.Product.Buyer=5;
    R.Defects.TotalVramChips=4; R.Defects.PadCoveragePct=99.43f;
    FBenchTuningConfig C; C.Product=R.Product;
    const auto Run=[&](FGpuTuning Tune){
        return ReadBenchmarkRun(R.Spec,Tune,R.SQ,C,R.Defects);
    };
    const auto Trip=[&](FGpuTuning Tune,int Tick){
        R.Tune=Tune;
        const auto Trace=Run(Tune);
        R.FaultTick=Trace.FirstFaultTick;
        assert(R.Valid() && R.FaultTick==Tick && !Trace.Stable && !Trace.Final.PassedSpec);
        const auto Point=R.Sample(1.f);
        assert(Point.Metrics.Symptom==EBenchSymptom::MemoryHeat && Point.Metrics.VramTempC>108.f);
        assert(Point.Metrics==Trace.Fault.Metrics && !Book::CheckPads40(R));
    };
    Trip({10,125,0,0,9},218);
    Trip({10,115,0,0,10},233);
    const auto Slow=Run({10,115,0,0,9});
    assert(!Slow.Stable && Slow.FirstFaultTick<0 && Slow.Final.Metrics.ThermalThrottle);
    assert(Slow.Final.Metrics.TunedScore==16602 && !Slow.Final.PassedSpec);
    const auto Cooled=Run({10,115,3,0,9}), Stock=Run({});
    assert(Stock.Stable && Stock.Final.PassedSpec && Stock.Final.Metrics.TunedScore==18958);
    assert(Cooled.Stable && Cooled.Final.PassedSpec && Cooled.Final.Metrics.TunedScore==23206);
    R.Defects.PadCoveragePct=95.f; assert(!Book::CheckPads40(R));
    R.Defects.PadCoveragePct=94.99f; assert(Book::CheckPads40(R));
    R.Defects.PadCoveragePct=100.f; R.Defects.MisalignedVramPads=1; assert(Book::CheckPads40(R));
    R.Defects.MisalignedVramPads=0; R.Defects.MissingVramPads=1;
    assert(Book::CheckPads40(R) && Run({}).Fault.Metrics.Symptom==EBenchSymptom::MemoryHeat);
}

static void Assemble(Sim& S)
{
    assert(S.BuyKit(S.Revision()));
    S.Advance(Sim::DeliverySeconds);
    assert(S.Unpack(S.Revision()) && S.TakeKit(S.Revision()) && S.SetDown(S.Revision()));
    for(int I=0;I<S.Required(MemoryItem)+3;++I) assert(S.FitNext(S.Revision()));
    assert(S.Assembled() && S.SetCraft(Craft::Prep,S.Revision()));
}

static void Pickup(Sim S,int Receipt)
{
    const int Cash=S.Cash();
    const int PaidBefore=S.Statement().Orders;
    assert(S.LiftCard(S.Revision()) && S.PackCard(S.Revision()) && S.PrintLabel(S.Revision()));
    assert(S.TakeLabel(S.Revision()) && S.ApplyLabel(S.Revision()) && S.TakeParcel(S.Revision()));
    assert(S.StageBox(S.Revision()) && S.SchedulePickup(S.Revision()));
    assert(S.Cash()==Cash);
    S.Advance(Sim::PickupSeconds);
    assert(S.Cash()==Cash+Receipt && S.Statement().Orders==PaidBefore+1 && S.Restore(S.Snapshot()));
    assert(!S.SchedulePickup(S.Revision()));
    S.Advance(180.f);
    assert(S.Cash()==Cash+Receipt && S.Statement().Balance==S.Cash() && S.Statement().Orders==PaidBefore+1);
}

static Book Reload(Book Saved)
{
    FArchive Ar;
    auto Current=Saved.Latest.Tune, Passing=Current;
    assert(Saved.Fields(Ar) && Saved.Fields39(Ar,Current,Passing));
    const size_t Start=Ar.Index;
    assert(Saved.Fields40(Ar));
    Book Loaded;
    Ar.Read=true; Ar.Index=0;
    // The original five tuning fields are part of the enclosing save, outside Fields39.
    FGpuTuning A=Current,B=Passing;
    assert(Loaded.Fields(Ar) && Loaded.Fields39(Ar,A,B) && A==Current && B==Passing && Ar.Index==Start);
    const auto Prefix=Loaded;
    assert(Loaded.Fields40(Ar) && Loaded==Saved && Ar.Index==Ar.Bytes.size());
    const auto Rejected=[&](FArchive Stream){
        auto Temp=Prefix;
        Stream.Index=Start;
        return !Temp.Fields40(Stream);
    };
    // Every truncated suffix, including the custom fan curve and undervolt.
    for(size_t End=Start; End<Ar.Bytes.size(); ++End)
    {
        auto Short=Ar; Short.Bytes.resize(End);
        assert(Rejected(Short));
    }
    for(size_t Byte : {Start,Start+1,Start+2,Start+3,Start+4,Start+5,Ar.Index-4,Ar.Index-1})
    {
        auto Bad=Ar; Bad.Bytes[Byte]=255;
        assert(Rejected(Bad));
    }
    auto Foreign=Saved;
    Foreign.Best40.SQ-=.01f;
    FArchive Wrong;
    assert(!Foreign.Fields40(Wrong));
    return Loaded;
}

static void CheckItemization(const Book& History,int Lost,int Expected)
{
    const auto Diff=History.AwardChange40(History.Best40);
    assert(Diff.Lost()==Lost && Diff.Delta()==Expected && Diff.Delta()==History.Latest.Net-History.Best40.Net);
    int Items=0, Total=0;
    Diff.Each([&](int Bit,const char* Label,int Dollars)
    {
        assert(!(Items&Bit) && (Lost&Bit) && Dollars==-Craft::Value(Bit));
        if(Bit==Craft::Pads) assert(!std::strcmp(Label,"Precision pads") && Dollars==-6);
        if(Bit==Craft::Stable) assert(!std::strcmp(Label,"Stability") && Dollars==-4);
        if(Bit==Craft::Fast) assert(!std::strcmp(Label,"Speed") && Dollars==-12);
        Items|=Bit;
        Total+=Dollars;
    });
    assert(Items==Lost && Total==Expected);
    if(Lost&Craft::Pads) assert(Diff.Repair() && std::strstr(Diff.Repair(),"pad"));
    else assert(!Diff.Repair());
}

// Recorded scores are inputs here. Only the pad grade changes on the second
// 4 GB pass, even though the score rises. A third pass drops every award.
static void CheckPadRetest()
{
    auto S=Sim::NewCompany(true);
    Assemble(S);
    const int Cash=S.Cash();
    assert(S.PriceFor(0)==189 && S.PartsCost()==105);
    Book History;
    const auto Attempt=[&](int Points,int Marks)
    {
        FRun37 R;
        R.Id=++History.Serial;
        R.Job=S.JobIndex(); R.Spec=S.GetOrder().Lab.Board(); R.Product=S.BuildSpec();
        R.Target=S.RequiredScore(); R.Score=Points;
        R.Defects.TotalVramChips=2;
        R.Defects.PadCoveragePct=(Marks&Craft::Pads) ? 100.f : 94.f;
        assert(S.StartBenchmark(S.Revision()));
        S.ScheduleBenchmark(-1,Points);
        S.Advance(Sim::BenchmarkSeconds);
        assert(S.MeetsSpec() && S.SetCraft(Marks,S.Revision()));
        R.Passed=1; R.Net=S.ProjectedProfit(0); R.Premium=S.CertifiedPremium();
        History.Finish40(R,Book::Stable40,uint8(Marks));
        assert(S.Cash()==Cash && S.Statement().Orders==0);
    };
    Attempt(10208,Craft::All);
    assert(History.Best40.Net==108 && History.Best40.Premium==24);
    Attempt(10612,Craft::All & ~Craft::Pads);
    assert(History.Latest.Net==102 && History.Latest.Premium==18);
    History=Reload(History);
    CheckItemization(History,Craft::Pads,-6);
    Pickup(S,207);
    auto Legacy=History;
    Legacy.Marks40=0; // The stored premium is nonzero but itemization is absent.
    assert(!Legacy.AwardChange40(Legacy.Best40).Lost());
    auto Other=History.Best40;
    Other.Job=1;
    assert(!History.AwardChange40(Other).Lost());
    Other=History.Best40;
    Other.Product.Buyer=1;
    assert(!History.AwardChange40(Other).Lost());
    Attempt(8430,0);
    assert(!History.Marks40 && History.Latest.Net==84 && !History.Latest.Premium);
    History=Reload(History);
    CheckItemization(History,Craft::All,-24);
    assert(History.AwardChange40(History.Previous).Delta()==-18);
    Pickup(S,189);
}

// The challenge pays on completion. Reading a paid record, retesting its
// settings or collecting the card does not post that receipt to the ledger.
static void CheckPaidHistory(Sim S)
{
    const int Cash=S.Cash();
    const auto Goal=ChallengeForJob(1);
    Book H;
    FRun37 R;
    R.Spec=S.GetOrder().Lab.Board(); R.Product=S.BuildSpec(); R.Job=S.JobIndex();
    R.Target=S.RequiredScore(); R.SQ=1.1374f;
    R.Tune={3,90,0,0,0}; R.Tune.UnderSteps=1;
    FBenchTuningConfig C; C.Product=R.Product;
    assert(Goal.BonusUSD==25 && EvaluateRunChallenge(R.Job,R.Spec,R.Tune,R.SQ,C,R.Defects));
    const auto Run=ReadBenchmarkRun(R.Spec,R.Tune,R.SQ,C,R.Defects);
    R.Score=Run.Final.Metrics.TunedScore;
    R.Hairpin=Run.HairpinMinFPS; R.PeakWatts=Run.PeakMaxWatts;
    const int Marks=Craft::All|LoadPremiumMarks(R.Spec,R.Target,R.Tune,R.SQ,C,R.Defects);
    FPersonalRecords Records;
    for(int I=0;I<2;++I)
    {
        R.Id=++H.Serial;
        assert(S.StartBenchmark(S.Revision()));
        S.ScheduleBenchmark(Run.FirstFaultTick,R.Score);
        S.Advance(Sim::BenchmarkSeconds);
        assert(S.MeetsSpec() && S.SetCraft(Marks,S.Revision()));
        R.Passed=1; R.Premium=S.CertifiedPremium(); R.Net=S.ProjectedProfit(1); R.Challenge=0;
        // The live RecordRelay37 guard is in the HUD. Model it with the same
        // record bit, and check the real simulation ledger on both sides.
        if(!(Records.ChallengeFlags&(1u<<R.Job)))
        {
            const auto Rev=S.Revision();
            assert(S.CreditTuningBonus(Goal.BonusUSD,Rev) && !S.CreditTuningBonus(Goal.BonusUSD,Rev));
            Records.ChallengeFlags|=uint8(1u<<R.Job);
            R.Challenge=Goal.BonusUSD;
        }
        H.Finish40(R,Book::Stable40,uint8(Marks));
        assert(H.Latest.Challenge==(I ? 0 : 25) && H.Best40.Challenge==25);
        FArchive Ar;
        assert(H.Fields40(Ar));
        H.Best40={};
        Ar.Read=true; Ar.Index=0;
        assert(H.Fields40(Ar) && H.Best40.Challenge==25 && H.Best40.Tune==R.Tune);
        assert(S.Restore(S.Snapshot()) && S.TuningBonusSpent()==25 && S.Cash()==Cash+25);
    }
    Pickup(S,S.PriceFor(1)+R.Premium);
}

// The 8 GB case uses an independently chosen, reproducible set of parts.
// Capture Product before RecordPeak just as Relay does. Telemetry changes
// between attempts must not change the identity of the purchased card.
static void CheckRetest()
{
    auto S=Sim::NewCompany(true);
    Assemble(S);
    assert(S.StartBenchmark(S.Revision()));
    S.Advance(Sim::BenchmarkSeconds);
    assert(S.SetCraft(Craft::All,S.Revision()));
    assert(S.LiftCard(S.Revision()) && S.PackCard(S.Revision()) && S.PrintLabel(S.Revision()));
    assert(S.TakeLabel(S.Revision()) && S.ApplyLabel(S.Revision()) && S.TakeParcel(S.Revision()));
    assert(S.StageBox(S.Revision()) && S.SchedulePickup(S.Revision()));
    S.Advance(Sim::PickupSeconds); S.Advance(float(S.EffectiveTransitDuration()));
    assert(S.BeginNextOrder(S.Revision()));
    assert(S.Study(0,S.Revision()) && S.Study(3,S.Revision()));
    assert(S.Offer(5,0,false,S.Revision()) && S.SetOption(1,2,S.Revision()) && S.SetOption(2,1,S.Revision()));
    assert(S.PriceFor(1)==265 && S.PartsCost()==141);
    Assemble(S);
    CheckPaidHistory(S);
    Book History;
    const int Cash=S.Cash();
    const auto Attempt=[&](FGpuTuning Tune){
        FRun37 R;
        R.Id=++History.Serial; R.Job=S.JobIndex(); R.Spec=S.GetOrder().Lab.Board();
        R.Product=S.BuildSpec(); R.Tune=Tune; R.SQ=1.1374f; R.Target=S.RequiredScore();
        R.Defects.PadCoveragePct=99.91f; R.Defects.TotalVramChips=4;
        FBenchTuningConfig C; C.Product=R.Product;
        assert(S.StartBenchmark(S.Revision()) && S.CraftMarksForJob(1)==Craft::Prep);
        const auto Run=ReadBenchmarkRun(R.Spec,Tune,R.SQ,C,R.Defects);
        R.Score=Run.Final.Metrics.TunedScore; R.FaultTick=Run.FirstFaultTick;
        R.Hairpin=Run.HairpinMinFPS; R.PeakWatts=Run.PeakMaxWatts;
        S.ScheduleBenchmark(R.FaultTick,R.Score); S.Advance(Sim::BenchmarkSeconds);
        assert(S.MeetsSpec() && Run.Final.PassedSpec && R.Score==S.GetOrder().Lab.LastScore());
        S.RecordPeak(int(std::lround(R.PeakWatts)),int(std::lround(Run.Final.Reading.Celsius)),
                     int(std::lround(Run.Final.Reading.FanRPM)));
        const int Extra=LoadPremiumMarks(R.Spec,R.Target,Tune,R.SQ,C,R.Defects);
        if(Run.Stable) assert(S.SetCraft(Craft::All|Extra,S.Revision()));
        else assert(Run.Final.Metrics.ThermalThrottle && !Extra);
        R.Passed=1; R.Net=S.ProjectedProfit(S.Tier()); R.Premium=S.CertifiedPremium();
        assert(R.Valid() && !EvaluateRunChallenge(R.Job,R.Spec,Tune,R.SQ,C,R.Defects));
        History.Finish40(R,Run.Stable ? Book::Stable40 : Book::Throttled40,uint8(S.CraftMarksForJob(1)));
        assert(S.Cash()==Cash && !S.TuningBonusSpent());
    };
    const FGpuTuning Custom{5,105,0,0,10,1,8,16,23};
    Attempt(Custom);
    const auto Best=History.Latest;
    assert(Best.Score==13948 && Best.Net==160 && Best.Premium==36 && History.Best40==Best);
    Attempt({10,125,0,0,9});
    assert(History.Latest.Score==13227 && History.Latest.Net==144 && History.Latest.Premium==20);
    assert(History.Latest.Product!=Best.Product && History.Best40==Best && History.Previous==Best);
    assert(History.LastState40==Book::Throttled40 && History.PriorState40==Book::Stable40);
    assert((History.BestMarks40^History.Marks40)==(Craft::Stable|Craft::Fast));
    assert(History.Best40.Net-History.Latest.Net==Craft::Value(Craft::Stable|Craft::Fast));
    History=Reload(History);
    CheckItemization(History,Craft::Stable|Craft::Fast,-16);
    assert(S.Restore(S.Snapshot()) && S.Cash()==Cash);
    const auto Restored=History.Best40.Tune;
    assert(Restored==Custom && S.ProjectedProfit(1)==144 && S.CertifiedPremium()==20);
    Pickup(S,285); // Loading a tune alone still ships the latest certification.
    Attempt(Restored);
    assert(History.Latest.Net==160 && History.Best40.Id==Best.Id && History.Latest.Score==Best.Score);
    assert(History.AwardChange40(History.Previous).Delta()==16 && !History.AwardChange40(History.Best40).Lost());
    Pickup(S,301);
    auto NewCard=History.Latest;
    NewCard.Id=++History.Serial; NewCard.SQ-=.01f; NewCard.Passed=0;
    History.Finish40(NewCard,Book::Unstable40,0);
    assert(!History.Best40.Id && !History.BestMarks40);
}

static void CheckPreview50()
{
    for(const bool Upgrade : {false,true})
    {
        auto S=Sim::NewCompany(true);
        assert(S.Offer(1,0,false,S.Revision()));
        if(Upgrade) assert(S.SetCapacity(true,S.Revision()));
        const auto Draft=S.Snapshot();
        const auto Base=Book::JaeDraft50(S,false);
        const auto Extra=Book::JaeDraft50(S,true);
        assert(S.Snapshot()==Draft && Base.BaseNet==93 && Extra.BaseNet==75);
        assert(Base.TurnLow<35.f && Extra.TurnLow>35.f);
        Assemble(S);
        Book H;
        FRun37 R;
        R.Id=++H.Serial; R.Job=0; R.Spec=S.GetOrder().Lab.Board(); R.Product=S.BuildSpec();
        R.Target=S.RequiredScore(); R.Defects=FAssemblyDefects::Clean();
        FBenchTuningConfig Config; Config.Product=R.Product;
        const auto Result=ReadBenchmarkRun(R.Spec,R.Tune,1.f,Config,R.Defects);
        assert(Result.Stable && Result.Final.PassedSpec);
        assert((Upgrade ? Extra.TurnLow : Base.TurnLow)==Result.HairpinMinFPS);
        R.Score=Result.Final.Metrics.TunedScore; R.Hairpin=Result.HairpinMinFPS; R.Passed=1;
        assert(S.StartBenchmark(S.Revision()));
        assert(!H.Shipment53(S).Stars);
        S.ScheduleBenchmark(-1,R.Score);
        S.Advance(Sim::BenchmarkSeconds);
        assert(S.SetCraft(0,S.Revision())); // Assemble normally pre-credits every prep mark.
        auto ScoreOnly=H;
        ScoreOnly.Finish40(R,Book::Stable40,0);
        const auto Before=S.Snapshot();
        const auto Quote=ScoreOnly.Shipment53(S);
        assert(S.Snapshot()==Before && !Quote.Certified && !Quote.Prep && Quote.Stars==3);
        assert(Quote.Pickup==S.PriceFor(0) && Quote.Net()==S.ProjectedProfit(0) && std::strstr(Quote.Advice,"90%"));
        assert(S.MeetsSpec() && S.SetCraft(Craft::All,S.Revision()));
        R.Net=S.ProjectedProfit(0); R.Premium=S.CertifiedPremium();
        H.Finish40(R,Book::Stable40,Craft::All);
        const int Turn=H.PreviewTurn50(S);
        assert(Turn==int(R.Hairpin) && (Turn>=S.TurnGoal41(0))==Upgrade);
        const int Stars=S.RatingFor(0,Turn);
        assert(Stars==(Upgrade ? 5 : 4) && !S.TurnFPS41(0));
        const auto Invoice=H.Shipment53(S);
        assert(Invoice.Stars==Stars && Invoice.Turn==Turn && Invoice.Priority==Upgrade && Invoice.Certified);
        assert(Invoice.Pickup==Quote.Pickup+24 && Invoice.Net()==R.Net && Invoice.Parts==Quote.Parts);
        auto Wrong=H;
        Wrong.Latest.Job=1; assert(!Wrong.PreviewTurn50(S));
        Wrong=H; Wrong.Latest.Score++; assert(!Wrong.PreviewTurn50(S));
        Wrong=H; Wrong.Latest.Product.Buyer=0; assert(!Wrong.PreviewTurn50(S));
        Wrong=H; Wrong.Latest.Hairpin=34.999f; assert(Wrong.PreviewTurn50(S)==34);
        assert(S.LiftCard(S.Revision()));
        S.RecordTurn41(int(R.Hairpin));
        assert(S.RatingFor(0)==Stars && Wrong.PreviewTurn50(S)==Turn);
        assert(H.Shipment53(S).Net()==Invoice.Net() && H.Shipment53(S).Stars==Stars);
        auto Sealed=S;
        assert(Sealed.PackCard(Sealed.Revision()) && !H.Shipment53(Sealed).Stars);
        assert(S.ReturnCard(S.Revision()) && !S.TurnFPS41(0));
        assert(H.PreviewTurn50(S)==Turn && S.RatingFor(0,H.PreviewTurn50(S))==Stars);
        // An electrically stable score with no certificate cannot become a best
        // certified profile. A legacy reference still round-trips unchanged.
        Book Legacy;
        R.Premium=Craft::Value(Craft::Prep); R.Net=999; R.Id=++Legacy.Serial;
        Legacy.Finish40(R,Book::Stable40,Craft::Prep);
        assert(!Legacy.Best40.Id && !Legacy.BestCertified50());
        Legacy.Best40=R; Legacy.BestMarks40=Craft::Prep;
        FArchive Ar;
        assert(Legacy.Fields40(Ar) && !Legacy.BestCertified50());
        Book Restored=Legacy;
        Restored.Best40={}; Restored.BestMarks40=0;
        Ar.Index=0; Ar.Read=true;
        assert(Restored.Fields40(Ar) && Restored==Legacy && !Restored.BestCertified50());
        auto Fresh=H.Latest; Fresh.Id=++Legacy.Serial;
        Legacy.Finish40(Fresh,Book::Stable40,Craft::All);
        assert(Legacy.BestCertified50() && Legacy.Best40.Id==Fresh.Id);
        R.Id=++Legacy.Serial; Legacy.Finish40(R,Book::Stable40,Craft::Prep);
        assert(Legacy.BestCertified50() && Legacy.Best40.Id==Fresh.Id);
    }
}

int main()
{
    CheckPreview50();
    FAssemblyDefects D{};
    D.bCoolerFilmRemoved=true; D.bThermalPasteApplied=true; D.ThermalPasteCoverage=.80f;
    const auto Block=[&](){return Book::StabilityBlock46(D,true,Craft::Film,true,Book::Stable40);};
    assert(!Block());
    assert(Book::StabilityBlock46(D,true,0,true,Book::Stable40));
    assert(Book::StabilityBlock46(D,false,Craft::Film,true,Book::Stable40));
    assert(Book::StabilityBlock46(D,true,Craft::Film,false,Book::Stable40));
    assert(!std::strcmp(Book::StabilityBlock46(D,true,Craft::Film,true,Book::Throttled40),"Thermal throttling"));
    assert(std::strstr(Book::Remedy50(D,Craft::Film,Book::Throttled40),"stock"));
    assert(std::strstr(Book::Remedy50(D,0,Book::Stable40),"assembly"));
    D.ThermalPasteCoverage=.79f;
    assert(std::strstr(Book::Remedy50(D,Craft::Film,Book::Stable40),"90%"));
    D.ThermalPasteCoverage=.80f;
    D.ThermalPasteCoverage=.799f; assert(Block()); D.ThermalPasteCoverage=.8f;
    D.bBoardScorch=true; assert(Block()); D.bBoardScorch=false;
    D.MisalignedVramPads=1; assert(Block()); D.MisalignedVramPads=0;
    D.MissingVramPads=1; assert(Block()); D.MissingVramPads=0;
    D.bCoolerFilmRemoved=false; assert(Block());
    using G=Book::EGuide40;
    assert(Book::Guide40(true,false,16,16,0,18000,false)==G::Fault);
    assert(Book::Guide40(false,true,16,16,16602,18000,false)==G::Score);
    assert(Book::Guide40(false,true,16,16,18958,18000,true)==G::Passed);
    assert(Book::Guide40(false,true,8,16,18958,18000,false)==G::Capacity);
    assert(Book::Guide40(false,true,16,16,18958,18000,false)==G::Review);
    assert(Book::Guide40(false,false,0,16,0,18000,false)==G::Untested);
    CheckMemoryHeat();
    CheckPadRetest();
    CheckRetest();
    std::puts("RELAY_CLARITY40_PASS VX90 faults 218/233, 16602/18958/23206, $160/$144, curve, payout, archive, $108/$102/$84");
}
