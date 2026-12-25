// Run separately from UE. No player profile or disk I/O.
#include "TabbyBond.h"
#include "../../Source/Vectra/CompanySimulation.h"
#include "../../Source/Vectra/StrayVisit.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <span>

namespace
{
    using namespace Vectra::Tabby;
    using FBytes = std::array<std::uint8_t, FBond::FieldBytes>;
    static_assert(sizeof(double)==8);
    int Checks=0;

    void Check(bool Ok, const char* What)
    {
        ++Checks;
        if (!Ok) { std::fprintf(stderr,"FAIL %s\n",What); std::exit(1); }
    }

    // Model the suggested Windows field order, independent of struct padding.
    // The director owns the actual company archive, length and version checks.
    FBytes Pack(const FBond& Cat)
    {
        FBytes Record{};
        Record[0]=static_cast<std::uint8_t>(Cat.Trust);
        std::memcpy(Record.data()+1,&Cat.LastAdvance,8);
        std::memcpy(Record.data()+9,Cat.Name.data(),Cat.Name.size());
        return Record;
    }

    bool Read(std::span<const std::uint8_t> Record, bool Legacy, double Clock, FBond& Out)
    {
        FBond Candidate;
        if (Legacy)
        {
            if (!Record.empty()) return false;
        }
        else
        {
            if (Record.size()!=FBond::FieldBytes) return false;
            Candidate.Trust=static_cast<ETrust>(Record[0]);
            std::memcpy(&Candidate.LastAdvance,Record.data()+1,8);
            std::memcpy(Candidate.Name.data(),Record.data()+9,Candidate.Name.size());
        }
        if (!Candidate.Valid(Clock)) return false;
        Out=Candidate;
        return true;
    }

    FBond Reload(const FBond& Cat, double Clock)
    {
        FBond Restored;
        Check(Read(Pack(Cat),false,Clock,Restored) && Restored==Cat,"reopen exact fields");
        return Restored;
    }

    FVisit At(double Begin)
    {
        FVisit V;
        V.Begin=Begin;
        V.Present=V.Settled=V.ClearSight=V.HandsFree=V.InReach=V.Consent=true;
        return V;
    }

    FBond Relationship()
    {
        FBond Cat=Reload({},0.);
        auto Visit=At(0.);
        Check(!Cat.Meet(EContact::Pet,Visit,12.),"do not pet a stranger");
        Check(!Cat.Rename("Patches"),"visitor is still free");
        Check(!Cat.Adopt(Visit,true),"no early adoption");
        Check(Cat.Meet(EContact::QuietGreeting,Visit,12.) && Cat.Trust==ETrust::Familiar,"slow blink");
        Cat=Reload(Cat,12.);
        Check(!Cat.Meet(EContact::HandSniff,Visit,14.),"same encounter");
        Check(!Cat.Meet(EContact::HandSniff,At(13.),28.),"reloaded approach");
        Check(!Cat.Meet(EContact::HandSniff,Visit,90.),"late feeding did not start a new visit");
        Check(!Cat.Meet(EContact::HandSniff,At(110.),105.),"future visit");
        Visit=At(120.);
        Check(Cat.Meet(EContact::HandSniff,Visit,132.) && Cat.Trust==ETrust::Friendly,"sniff");
        Cat=Reload(Cat,132.);
        for (int I=0; I<128; ++I)
        {
            auto V=At(240.);
            V.Present=(I&1)!=0; V.Settled=(I&2)!=0; V.Eating=(I&4)!=0;
            V.ClearSight=(I&8)!=0; V.HandsFree=(I&16)!=0; V.InReach=(I&32)!=0; V.Consent=(I&64)!=0;
            const bool Allowed=I==123;
            FBond Copy=Cat;
            Check(Copy.Meet(EContact::Pet,V,252.)==Allowed,"all touch preconditions");
            if (!Allowed) Check(Copy==Cat,"no mutation on missed contact");
        }
        Check(Cat.Meet(EContact::Pet,At(240.),252.) && Cat.Trust==ETrust::Guest,"gentle pet");
        Cat=Reload(Cat,252.);
        Visit=At(360.);
        Check(!Cat.Adopt(Visit,true),"no forced outdoor adoption");
        Visit.Place=EPlace::Inside;
        const auto Guest=Cat;
        Check(!Cat.Adopt(Visit,false,"Patches") && Guest==Cat,"cancel adoption");
        Check(!Cat.Adopt(Visit,true,"---") && Guest==Cat,"invalid adoption name");
        Check(Cat.Adopt(Visit,true) && Cat.Trust==ETrust::Adopted && std::string_view(Cat.Name.data())=="Tabby","optional name");
        Check(!Cat.Adopt(Visit,true,"Second"),"single adoption");
        Check(Cat.Rename("McFluff O'Malley") && Cat.Rename("Bit"),"rename shorter");
        Check(Cat.Name[4]==0 && Cat.Valid(400.),"clear stale suffix");
        for (auto Bad : {"", "   ", " Tabby", "Tabby ", "''''", "123", "abc\n", "01234567890123456789x"})
            Check(!Cat.Rename(Bad) && std::string_view(Cat.Name.data())=="Bit","reject without replacing");
        Check(Cat.Rename("0123456789012345678x"),"20 character limit");
        Check(Cat.Rename("Pixel"),"keepsake");
        return Reload(Cat,1.e8);
    }

    void Meals()
    {
        FBond Cat;
        auto V=At(Vectra::Stray::MealDelay(false,0.));
        Check(V.Begin==4.5,"existing approach");
        Check(!Cat.Meet(EContact::MealFinished,V,5.),"paid bowl alone earns nothing");
        V.Eating=true;
        Check(!Cat.Meet(EContact::MealFinished,V,17.),"no progress mid-bite");
        Cat=Reload(Cat,17.);
        V.Eating=false; V.PaidBowlCleared=true; V.Present=false;
        Check(!Cat.Meet(EContact::MealFinished,V,29.5),"no hidden or skipped meal reward");
        V.Present=true; V.HandsFree=false;
        Check(Cat.Meet(EContact::MealFinished,V,29.5),"first observed meal");
        Cat=Reload(Cat,29.5);
        Check(!Cat.Meet(EContact::MealFinished,V,29.5),"repeat notification");
        V.Begin=91.;
        Check(Cat.Meet(EContact::MealFinished,V,116.) && Cat.Trust==ETrust::Friendly,"second meal");
        V.Begin=211.;
        Check(!Cat.Meet(EContact::MealFinished,V,236.),"food alone cannot invite a cat indoors");
        Check(Reload(Cat,999999.)==Cat,"no loss across skipped days");
    }

    void CompanyComparison()
    {
        using namespace Vectra;
        auto Quiet=FCompanySimulation::NewCompany();
        auto Fed=FCompanySimulation::NewCompany();
        FBond A,B;
        const int Initial=Fed.Stock(GoodCatFood);
        Check(Initial==2,"two starter portions");
        for (int I=0; I<2; ++I)
        {
            const unsigned Revision=Fed.Revision();
            Check(Fed.Consume(GoodCatFood,Revision) && !Fed.Consume(GoodCatFood,Revision),"one debit at fill");
            const auto Paid=Fed.Snapshot();
            Check(Fed.Restore(Paid) && Paid==Fed.Snapshot(),"paid snapshot after a restart");
            const double Start=Fed.ElapsedSeconds()+Stray::MealDelay(false,0.);
            Quiet.Advance(29.5f);
            Fed.Advance(29.5f);
            auto V=At(Start);
            const auto Event=I ? EContact::HandSniff : EContact::QuietGreeting;
            Check(A.Meet(Event,V,Quiet.ElapsedSeconds()),"natural visit path");
            V.PaidBowlCleared=true;
            Check(B.Meet(EContact::MealFinished,V,Fed.ElapsedSeconds()),"paid contact path");
            Check(Reload(B,Fed.ElapsedSeconds())==A,"same trust with and without food");
            auto Expected=Quiet.Snapshot();
            Expected.Household.Stock[GoodCatFood]-=I+1;
            Check(Fed.Snapshot()==Expected,"identical company except consumed food");
            Quiet.Advance(80.f);
            Fed.Advance(80.f);
        }
        Check(!Fed.Consume(GoodCatFood,Fed.Revision()) && Quiet.Stock(GoodCatFood)==Initial,"no negative stock");
        Check(Fed.Cash()==FCompanySimulation::StartingCash && Fed.GroceryBudget()==Quiet.GroceryBudget(),"no perk or obligation");
    }

    void Access(const FBond& Adopted)
    {
        for (int Mask=0; Mask<128; ++Mask)
        {
            FAccess R{(Mask&1)!=0,(Mask&2)!=0,(Mask&4) ? ECarton::DiscardedEmpty : ECarton::Absent,(Mask&8)!=0,
                      (Mask&16)!=0,(Mask&32)!=0,(Mask&64)!=0};
            const bool Rest=(Mask&124)!=0;
            Check(NextStop({},EPlace::Yard,R)==EStop::Wait,"shy stays out");
            Check(NextStop(Adopted,EPlace::Yard,R)==(Rest && (Mask&3)==3 ? EStop::CrossGate : EStop::Wait),"gate and door");
            Check(NextStop(Adopted,EPlace::Patio,R)==(Rest && (Mask&2) ? EStop::CrossSlider : EStop::Wait),"check door again");
            const auto Stop=NextStop(Adopted,EPlace::Inside,R);
            Check((Stop!=EStop::Wait)==Rest,"already inside with closed door");
            if (Rest) Check((Mask & (1<<(static_cast<int>(Stop)-1)))!=0,"only a safe destination");
        }
        FAccess Route{true,true,ECarton::DiscardedEmpty,true,true,true,true};
        FBond Guest{ETrust::Guest,252.,{}};
        Check(NextStop(Guest,EPlace::Inside,Route)==EStop::EmptyBox,"empty box wins");
        for (auto Box : {ECarton::Absent, ECarton::Reserved, ECarton::InUse, ECarton::Occupied})
        {
            Route.Box=Box;
            Check(NextStop(Guest,EPlace::Inside,Route)==EStop::Bed,"box removed or reserved");
        }
        Route.SliderClear=false;
        Check(NextStop(Guest,EPlace::Patio,Route)==EStop::Wait,"door closed during approach");
    }

    void Corruption(const FBond& Adopted)
    {
        FBond Slot=Adopted;
        auto Bytes=Pack(Adopted);
        Check(Read({},true,400.,Slot) && Slot==FBond{},"legacy default");
        Check(Read(Bytes,false,400.,Slot) && Slot==Adopted,"adopted restored");
        for (std::size_t N=0; N<Bytes.size(); ++N)
            Check(!Read({Bytes.data(),N},false,400.,Slot) && Slot==Adopted,"short record");
        for (int I=5; I<256; ++I)
        {
            auto Bad=Bytes;
            Bad[0]=static_cast<std::uint8_t>(I);
            Check(!Read(Bad,false,400.,Slot) && Slot==Adopted,"unknown trust");
        }
        for (double Time : {-1.,401.,std::numeric_limits<double>::infinity(),std::numeric_limits<double>::quiet_NaN()})
        {
            auto Bad=Adopted;
            Bad.LastAdvance=Time;
            Check(!Read(Pack(Bad),false,400.,Slot) && Slot==Adopted,"bad time");
        }
        Bytes.back()='x';
        Check(!Read(Bytes,false,400.,Slot),"extra bytes after name");
        std::fill(Bytes.begin()+9,Bytes.end(),'A');
        Check(!Read(Bytes,false,400.,Slot),"no terminator");
        Bytes=Pack(Adopted);
        Bytes[0]=static_cast<std::uint8_t>(ETrust::Guest);
        Check(!Read(Bytes,false,400.,Slot),"unnamed guest only");
        Check(!Read(Bytes,true,400.,Slot) && Slot==Adopted,"legacy mismatch preserves slot");
        std::array<FBond,3> Slots{};
        Check(Read(Pack(Adopted),false,400.,Slots[1]) && Slots[0]==FBond{} && Slots[2]==FBond{},"independent companies");
    }
}

int main()
{
    const auto Cat=Relationship();
    Meals();
    CompanyComparison();
    Access(Cat);
    Corruption(Cat);
    std::printf("Tabby model PASS | %d checks | 5 relationship states | 128 contact and 128 route combinations | %d field bytes\n",Checks,Vectra::Tabby::FBond::FieldBytes);
}
