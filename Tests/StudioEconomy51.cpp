// Offline campaign sampler for Tools/StudioPlayers.py. No Unreal or save files.
// Time advances only through delivery, Relay, pickup and buyer transit.
#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <random>
using uint8=std::uint8_t;
using uint16=std::uint16_t;
using int32=std::int32_t;
#include "CompanySimulation.h"
#include "GpuTuning.h"
#include "LivingWorld48.h"

// Relay's certification predicate is portable. Its archive/UI methods aren't used.
struct FMath { static float Clamp(float,float,float); };
struct FArchive {
    bool IsLoading() const;
    bool IsError() const;
    template<class T> FArchive& operator<<(T&);
};
#include "Relay37.h"

namespace {
using namespace Vectra;
using Sim=FCompanySimulation;
enum Style { Beginner,Builder,Business,Speedrunner,Designer,Casual,Completionist,Destructive,Count };
constexpr const char* Names[]={"beginner","builder","business","speedrunner","designer","casual","completionist","destructive"};
// Scenario injection rates, not estimates of human error frequency.
constexpr unsigned ErrorPercent[]={45,12,5,0,8,20,10,100};
unsigned Seed,Company;
bool Nominal=false;
int Player,Job;

[[noreturn]] void Fail(int Line,const char* Expression)
{
    std::fprintf(stderr,"seed=%u company=%u player=%s job=%d line=%d failed %s\n",
                 Seed,Company,Names[Player],Job,Line,Expression);
    std::exit(1);
}
#define REQUIRE(Expr) do { if(!(Expr)) Fail(__LINE__,#Expr); } while(false)

void Reopen(Sim& S)
{
    const auto Record=S.Snapshot();
    Sim Loaded;
    REQUIRE(Loaded.Restore(Record) && Loaded.Snapshot()==Record);
    REQUIRE(Loaded.Statement()==S.Statement() && Loaded.Statement().Balance==S.Cash());
    REQUIRE(Loaded.GroceryBudget()>=0);
    S=Loaded;
}

// Every scenario compares the live, eligible stock offers at their own legal
// bid ceilings, before customization or awards. Preserve ties, including Jules.
struct Market {
    int Best=-1, Leaders=0, Options=0, Pick=-1;
    explicit Market(const Sim& S)
    {
        for(int I=0; I<=FEdition::Jules47; ++I)
        {
            auto Trial=S;
            if(I==FEdition::Jules47) {
                if(!Trial.DraftMail47(I,Trial.Revision())) continue;
            } else if(!Trial.Offer(I,Trial.PriceLimit(I),false,Trial.Revision())) continue;
            ++Options;
            const int Net=Trial.DealNet(Job);
            if(Net>Best) { Best=Net; Leaders=0; Pick=I; }
            if(Net==Best) Leaders|=1<<I;
        }
        REQUIRE(Pick>=0);
    }
};

struct Order {
    Sim& S;
    std::mt19937& Rng;
    int Rejected=0, Repairs=0, Faults=0, Retunes=0, RefusedCart=0, Scorched=0;
    float Grade=1.f;
    unsigned Roll(unsigned N) { return Rng()%N; }
    // Pair the same physical chip percentile across strategies; keep the
    // original pilot as the nominal calibration. No reroll on a repair.
    void RollChip()
    {
        if(!Job || Nominal) return;
        std::seed_seq Receipt{Seed,Company,unsigned(Job)};
        std::mt19937 GradeRoll(Receipt);
        const FBenchTuningConfig Config;
        const bool Qualified=Job==1 && S.BuildSpec().Buyer==0;
        const float Floor=Qualified ? 1.f : Config.SiliconQualityMin;
        Grade=Floor+(Config.SiliconQualityMax-Floor)*std::generate_canonical<float,24>(GradeRoll);
    }
    // Failed actions must not alter either the company or its transaction token.
    template<class F> void Denied(F Attempt)
    {
        const auto Prior=S.Snapshot();
        const auto Token=S.Revision();
        REQUIRE(!Attempt() && S.Revision()==Token && S.Snapshot()==Prior);
        ++Rejected;
    }
    void Choose(const Market& M,bool FromMail)
    {
        int Who=0;
        const int Buyers=FEdition::BuyerCount(Job);
        if(Player==Builder) Who=Job ? (Roll(2) ? 1 : 4) : 1;
        if(Player==Business) Who=M.Pick;
        if(Player==Designer) Who=Job ? 3 : 2;
        if(Player==Casual || Player==Destructive) Who=int(Roll(Buyers));
        if(Player==Completionist) {
            constexpr int Tour[]={0,FEdition::Jules47,2,3,5};
            Who=Tour[Job];
        }
        if(Player==Destructive)
            Denied([&]{return S.Offer(Who,S.PriceLimit(Who)+5,false,S.Revision());});
        if(FromMail) REQUIRE(S.BuildSpec().Buyer==Who && S.BuildSpec().Bid==S.PriceLimit(Who));
        else if(Who==FEdition::Jules47) REQUIRE(S.DraftMail47(Who,S.Revision()));
        else {
            const int Bid=Player==Business || Player==Builder || Player==Designer || Player==Completionist ?
                S.PriceLimit(Who) : 0;
            if(Who || Bid) REQUIRE(S.Offer(Who,Bid,false,S.Revision()));
        }
        if(Player==Business) REQUIRE(S.DealNet(Job)==M.Best);
        if(Player==Builder) {
            if(!Job) REQUIRE(S.SetCapacity(true,S.Revision()));
            if(Who==4) {
                REQUIRE(S.SetOption(0,2,S.Revision()) && S.SetOption(5,2,S.Revision()));
            } else if(Job==2) REQUIRE(S.SetOption(1,2,S.Revision()));
        }
        if(Player==Designer) {
            REQUIRE(S.SetLook(1+int(Roll(26)),false));
            if(!Job) {
                REQUIRE(S.SetCapacity(true,S.Revision()));
                REQUIRE(S.BuySecondSpin(S.SecondSpinPrice(),S.Revision()));
            } else if(!FromMail) REQUIRE(S.SetOption(3,2,S.Revision()) && S.SetOption(5,2,S.Revision()));
            if(Job) REQUIRE(S.BuildSpec().Cooler==2 && S.BuildSpec().Power==2);
        }
        if(Player==Completionist && Who==2 && S.JobBoard(Job).ChipsRequired()<=6)
            REQUIRE(S.SetCapacity(true,S.Revision()));
        if(Player==Casual) {
            const int Food=Roll(2) ? GoodCoffee : GoodRamen;
            REQUIRE(S.ChangeGrocery(Food,1,S.Revision()) && S.BuyGroceries(S.Revision()));
        }
    }
    void BuyAndFit()
    {
        const int Before=S.Cash();
        for(int Part=0;Part<PartCount;++Part) {
            if(Part==MemoryItem && (Player==Beginner || Player==Destructive)) {
                Denied([&]{return S.Checkout(S.Revision());});
                ++RefusedCart;
            }
            REQUIRE(S.ChangeCart(Part,S.Required(Part),S.Revision()));
        }
        const auto Token=S.Revision();
        REQUIRE(S.CartReady() && S.CartTotal()==S.PartsCost() && S.Checkout(Token));
        REQUIRE(S.Cash()==Before-S.PartsCost());
        if(Player==Destructive) {
            Denied([&]{return S.Checkout(Token);});
            Denied([&]{return S.SetOption(0,1,S.Revision());});
            Denied([&]{return S.Unpack(S.Revision());});
        }
        S.Advance(Sim::DeliverySeconds);
        REQUIRE(S.Unpack(S.Revision()) && S.TakeKit(S.Revision()) && S.SetDown(S.Revision()));
        for(int I=0;I<S.Required(MemoryItem)+3;++I) REQUIRE(S.FitNext(S.Revision()));
        REQUIRE(S.Assembled());
    }
    FBenchRunSummary Measure(const FGpuTuning& Tune,const FAssemblyDefects& Defects)
    {
        FBenchTuningConfig Config;
        Config.Product=S.BuildSpec();
        const auto Board=S.GetOrder().Lab.Board();
        const auto Run=ReadBenchmarkRun(Board,Tune,Grade,Config,Defects);
        REQUIRE(Tune.Valid() && S.StartBenchmark(S.Revision()));
        S.ScheduleBenchmark(Run.FirstFaultTick,Run.Final.Metrics.TunedScore);
        S.Advance(Run.FirstFaultTick<0 ? Sim::BenchmarkSeconds :
                  std::max(1,Run.FirstFaultTick)*Sim::BenchmarkSeconds/BenchRunTicks);
        REQUIRE(!S.IsRunning());
        if(Run.FirstFaultTick>=0) {
            if(Defects.HasAnyDefect()) ++Faults;
            REQUIRE(!S.HasResult());
            Denied([&]{return S.LiftCard(S.Revision());});
            return Run;
        }
        if(Run.Final.PassedSpec && S.MeetsSpec()) {
            S.RecordPeak(int(std::lround(Run.PeakMaxWatts)),int(std::lround(Run.Final.Reading.Celsius)),
                         int(std::lround(Run.Final.Reading.FanRPM)));
            const int Prep=S.CraftMarksForJob(Job)&Craft::Prep;
            if(!FRunBook37::StabilityBlock46(Defects,true,Prep,true,
                                            Run.Stable ? FRunBook37::Stable40 : FRunBook37::Unstable40)) {
                const int Awards=LoadPremiumMarks(Board,S.RequiredScore(),Tune,Grade,Config,Defects);
                REQUIRE(S.SetCraft(Prep|Craft::Stable|Awards,S.Revision()));
            }
        }
        return Run;
    }
    void Repair()
    {
        auto Bad=FAssemblyDefects::Clean();
        if(Player==Destructive && Roll(2)) Bad.bThermalPasteApplied=false;
        else Bad.ColdMask=2;
        REQUIRE(S.SetCraft(Craft::Prep & ~(Bad.ColdMask ? Craft::Joints : Craft::Contact),S.Revision()));
        const auto Failed=Measure({},Bad);
        REQUIRE(Failed.FirstFaultTick>=0);
        if(Failed.Fault.Metrics.FailReason==EBenchFailReason::ScorchedVRM) {
            REQUIRE(S.ScorchPower41(S.Tier()));
            ++Scorched;
            Denied([&]{return S.StartBenchmark(S.Revision());});
        }
        while(S.Fitted()>2) REQUIRE(S.UndoFit(S.Revision()));
        if(Scorched) REQUIRE(S.ReplacePower41(S.Tier(),S.Revision()));
        while(!S.Assembled()) REQUIRE(S.FitNext(S.Revision()));
        ++Repairs;
    }
    void Ship()
    {
        if(Roll(100)<ErrorPercent[Player]) Repair();
        // Assume a clean reassembly and secured cooler. No pointer input is modeled.
        REQUIRE(S.SetCraft(Craft::Prep,S.Revision()));
        FGpuTuning Tune{};
        if(Player==Builder) Tune.ClockOffsetSteps=4;
        if(Player==Designer || S.BuildSpec().Buyer==FEdition::Jules47) {
            Tune.FanCurveSteps=-2;
            Tune.UnderSteps=5;
        }
        auto Run=Measure(Tune,FAssemblyDefects::Clean());
        if(!Run.Stable || !Run.Final.PassedSpec || !S.MeetsSpec()) {
            ++Retunes;
            Run=Measure({},FAssemblyDefects::Clean());
        }
        REQUIRE(Run.Stable && Run.Final.PassedSpec && S.MeetsSpec());
        REQUIRE(S.LiftCard(S.Revision()));
        S.RecordTurn41(int(Run.HairpinMinFPS));
        REQUIRE(S.PackCard(S.Revision()));
        if(!S.Equipment().Has(EquipPrinter)) {
            Denied([&]{return S.PrintLabel(S.Revision());});
            REQUIRE(S.PurchaseEquipment(EquipPrinter,S.Revision()));
        }
        REQUIRE(S.PrintLabel(S.Revision()) && S.TakeLabel(S.Revision()) && S.ApplyLabel(S.Revision()));
        REQUIRE(S.TakeParcel(S.Revision()) && S.StageBox(S.Revision()) && S.SchedulePickup(S.Revision()));
        const int Before=S.Cash();
        if(Player==Destructive) Denied([&]{return S.SchedulePickup(S.Revision());});
        S.Advance(float(S.EffectivePickupSeconds()));
        REQUIRE(S.Cash()==Before+S.PriceFor(Job)+S.CraftPremium(Job));
        REQUIRE(S.Statement().Orders==Job+1 && S.ApprovedCount()==Job);
        Reopen(S);
        const int Paid=S.Cash();
        S.Advance(float(S.EffectiveTransitDuration()));
        REQUIRE(S.ApprovedCount()==Job+1 && S.LatestApproval().ApprovedAt==S.ElapsedSeconds());
        REQUIRE(S.Cash()==Paid && S.SaleIssuer(Job)[0]);
        if(Player==Destructive) Denied([&]{return S.SchedulePickup(S.Revision());});
    }
    void Invest()
    {
        if(Player==Casual) REQUIRE(S.CollectGroceries(S.Revision()));
        if(Player==Business || Player==Completionist || Player==Builder || Player==Designer) {
            constexpr int Tech[]={3,8,2,7,0,5,1,6,4,9};
            for(int I=0;I<2;++I) REQUIRE(S.Study(Tech[2*Job+I],S.Revision()));
        }
        if(Player==Business || Player==Completionist || Player==Builder) {
            if(Job==1) REQUIRE(S.Buy43(0,S.Revision()));
            if(Job==S.JobCount()-1) {
                REQUIRE(S.Buy43(1,S.Revision()) && S.Lease44(S.Revision()));
                if(Player==Completionist) REQUIRE(S.Hire44(S.Revision()));
            }
        }
    }
    void Play()
    {
        // Market is always the untouched stock basket. Compare a priced repeat
        // with the same policy entered by hand before the first debit.
        bool FromMail=false;
        auto Inbox=S;
        if(Job) REQUIRE(S.BeginNextOrder(S.Revision()));
        const Market M(S);
        if(Player==Designer && Job && Inbox.Lead52(0)==3) {
            const auto Before=Inbox.Snapshot();
            const auto Plan=Inbox.PreviewBrief52(0);
            REQUIRE(Plan.Affordable && Inbox.Snapshot()==Before);
            REQUIRE(Inbox.DraftBrief52(0,Inbox.Revision()) && Inbox.Cash()==S.Cash());
            REQUIRE(Inbox.PartsCost()==Plan.PartsUSD && Inbox.PriceFor(Job)==Plan.Pickup);
            REQUIRE(Inbox.DealNet(Job)==Plan.Margin() && !Inbox.DraftBrief52(0,Inbox.Revision()));
            S=Inbox;
            FromMail=true;
        }
        Choose(M,FromMail);
        RollChip();
        BuyAndFit();
        Ship();
        Invest();
        Reopen(S);
        const auto F=S.Statement();
        const auto E=S.BuildSpec();
        std::cout<<Names[Player]<<' '<<Company<<' '<<Job<<' '<<F.Opening<<' '<<M.Options<<' '<<M.Leaders<<' '<<M.Best
                 <<' '<<E.Buyer<<' '<<E.Bid<<' '<<E.Look<<' '<<E.Extra<<' '<<S.PriceFor(Job)<<' '<<S.PartsCost()
                 <<' '<<S.CraftPremium(Job)<<' '<<S.DealNet(Job)<<' '<<S.RatingFor(Job)<<' '<<S.PriorityMet(Job)
                 <<' '<<S.ReferralFor(Job)<<' '<<S.CustomerScore(Job)<<' '<<S.TurnFPS41(Job)
                 <<' '<<Rejected<<' '<<RefusedCart<<' '<<Faults<<' '<<Repairs<<' '<<Scorched<<' '<<Retunes
                 <<' '<<F.Equipment<<' '<<F.Household<<' '<<F.Fees<<' '<<F.Profit<<' '<<F.Balance
                 <<' '<<S.Foundry().Studied()<<' '<<S.InGarage43()<<' '<<int(S.Team44().Hired)
                 <<' '<<S.ElapsedSeconds()-S.EffectiveTransitDuration()<<' '<<S.ElapsedSeconds()
                 <<' '<<FromMail<<' '<<int(std::lround(Grade*10000.f))<<'\n';
    }
};

// This wallet is independent of the company. Test every lot on each day of
// four seasons. Branch from the same purchased card and settle each choice.
void Resale()
{
    using W=FLiving48;
    std::cout<<"day lot purchase invoice stock tuned salvage\n";
    for(Company=1;Company<=112;++Company) for(Job=1;Job<=3;++Job) {
        const int Day=int(Company);
        W Card;
        const int Start=Card.Wallet();
        const int Price=Card.BuyPrice(Job,Day);
        REQUIRE(Card.Start(Job,Day) && Card.Wallet()==Start-Price);
        REQUIRE(Card.HandleDoor() && Card.Bench(0,Day) && Card.Bench(0,Day));
        auto Fixed=Card;
        const int Fault=Card.Fault();
        REQUIRE(!Fixed.Bench((Fault+1)%3,Day) && Fixed==Card);
        REQUIRE(Fixed.Bench(Fault,Day) && Fixed.Invoice()==Card.RepairCost(Fault));
        const auto Settle=[&](W Sale,int Mode) {
            REQUIRE(Sale.Bench(Mode,Day));
            const int Due=Sale.Resale(Day);
            const int Before=Sale.Wallet();
            REQUIRE(Sale.Bench(0,Day) && !Sale.Bench(0,Day));
            REQUIRE(Sale.Wallet()==Before+Due && !Sale.Invoice() && Sale.Valid(0,Day));
            return Sale.Wallet()-Start;
        };
        const int Stock=Settle(Fixed,0), Tuned=Settle(Fixed,std::max(1,Fixed.Preference()));
        int Best=-Price;
        for(int Part=0;Part<3;++Part) if(Part!=Fault) {
            auto Sale=Card;
            REQUIRE(Sale.Bench(3,Day) && !Sale.Bench(Fault,Day) && Sale.Bench(Part,Day));
            auto Keep=Sale;
            REQUIRE(Keep.Bench(1,Day) && Keep.Spares(Part)==1 && Keep.Wallet()==Card.Wallet());
            REQUIRE(Sale.Bench(0,Day) && !Sale.Bench(0,Day) && !Sale.Spares(Part));
            REQUIRE(Sale.Wallet()==Card.Wallet()+Card.SalvageValue(Part,Day));
            Best=std::max(Best,Sale.Wallet()-Start);
        }
        std::cout<<Day<<' '<<Job<<' '<<Price<<' '<<Fixed.Invoice()<<' '<<Stock<<' '<<Tuned<<' '<<Best<<'\n';
    }
}

bool Parse(const char* Arg,unsigned& Value)
{
    const char* End=Arg+std::strlen(Arg);
    const auto Result=std::from_chars(Arg,End,Value);
    return Result.ec==std::errc{} && Result.ptr==End;
}
}

int main(int argc,char** argv)
{
    if(argc==2 && !std::strcmp(argv[1],"--resale")) { Resale(); return 0; }
    if(argc==4 && !std::strcmp(argv[3],"--nominal")) { Nominal=true; --argc; }
    unsigned Runs;
    if(argc!=3 || !Parse(argv[1],Runs) || Runs<1 || Runs>1000 || !Parse(argv[2],Seed)) return 2;
    std::cout<<"style company job opening options leaders best buyer bid look expanded quote parts premium net stars priority "
                "referral score hairpin denied underfilled faults repaired scorched retunes equipment household fees "
                "profit cash research leased hired pickup approved mail grade\n";
    for(Player=0;Player<Count;++Player) for(Company=0;Company<Runs;++Company) {
        std::seed_seq Key{Seed,Company,unsigned(Player)};
        std::mt19937 Rng(Key);
        Sim S=Sim::NewCompany();
        Job=0;
        REQUIRE(S.JobCount()==5 && S.Cash()==Sim::StartingCash && !S.Equipment().Mask);
        for(int I=0;I<EquipmentCount;++I)
            if(I!=EquipPrinter || Player!=Beginner) REQUIRE(S.PurchaseEquipment(I,S.Revision()));
        for(;Job<S.JobCount();++Job) {
            Order{S,Rng}.Play();
        }
    }
}
