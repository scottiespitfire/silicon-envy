#pragma once

// I01 / L01. Standalone gameplay proposal. Does not depend on an Unreal world,
// allocate a save slot, charge for food, or own the existing bowl.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string_view>

namespace Vectra::Tabby
{
    enum class ETrust : std::uint8_t { Shy, Familiar, Friendly, Guest, Adopted };
    enum class EContact { QuietGreeting, MealFinished, HandSniff, Pet };
    enum class EPlace { Yard, Patio, Inside };

    // Transient evidence from the current visit. Begin stays fixed through
    // a late feed that rewinds the existing pose animation.
    struct FVisit
    {
        double Begin = 0.;
        bool Present = false;
        bool Settled = false;
        bool Eating = false;
        bool ClearSight = false;
        bool HandsFree = false;
        bool InReach = false;
        bool Consent = false;    // The cat approached and leaned in.
        EPlace Place = EPlace::Yard;
        bool PaidBowlCleared = false; // Single full-to-empty edge during a live visit.

        bool CanGreet() const { return Present && Settled && !Eating && ClearSight && HandsFree; }
        bool CanTouch() const { return CanGreet() && InReach && Consent; }
    };

    struct FBond
    {
        ETrust Trust = ETrust::Shy;
        double LastAdvance = -1.;
        std::array<char,21> Name{};
        bool operator==(const FBond&) const = default;
        static constexpr int FieldBytes = 1 + 8 + 21; // Individual fields, never sizeof(FBond).
        static constexpr double VisitSeconds = 38.;  // Existing outdoor approach to departure.

        static bool GoodName(std::string_view S)
        {
            if (S.empty() || S.size()>20 || S.front()==' ' || S.back()==' ') return false;
            bool HasLetter = false;
            for (char C : S)
            {
                if ((C>='a' && C<='z') || (C>='A' && C<='Z')) HasLetter=true;
                else if (!(C==' ' || C=='-' || C=='\'' || (C>='0' && C<='9'))) return false;
            }
            return HasLetter;
        }

        bool Valid(double Now) const
        {
            if (!std::isfinite(Now) || Now<0. || Trust>ETrust::Adopted) return false;
            if (Trust==ETrust::Shy) return *this==FBond{};
            if (!(LastAdvance>=0. && LastAdvance<=Now)) return false;
            if (Trust!=ETrust::Adopted) return Name==std::array<char,21>{};
            const auto End=std::find(Name.begin(),Name.end(),'\0');
            return End!=Name.end() && GoodName({Name.data(),static_cast<std::size_t>(End-Name.begin())})
                && std::all_of(End,Name.end(),[](char C){ return C==0; });
        }

        // A false result means no durable change. Repeat pets can still play
        // a purr or cheek rub. Each visit can change the relationship once.
        bool Meet(EContact Event, const FVisit& Visit, double Now)
        {
            if (!Valid(Now) || !Visit.Present || !(Visit.Begin>=0. && Visit.Begin<=Now)) return false;
            if (LastAdvance>=0. && (Visit.Begin<=LastAdvance || Now-LastAdvance<VisitSeconds)) return false;
            const bool Meal=Event==EContact::MealFinished && Visit.PaidBowlCleared && !Visit.Eating;
            switch (Trust)
            {
            case ETrust::Shy:
                if (!Meal && !(Event==EContact::QuietGreeting && Visit.CanGreet())) return false;
                Trust=ETrust::Familiar;
                break;
            case ETrust::Familiar:
                if (!Meal && !(Event==EContact::HandSniff && Visit.CanTouch())) return false;
                Trust=ETrust::Friendly;
                break;
            case ETrust::Friendly:
                if (!(Event==EContact::Pet && Visit.CanTouch())) return false;
                Trust=ETrust::Guest;
                break;
            default: return false;
            }
            LastAdvance=Now;
            return true;
        }

        bool Adopt(const FVisit& Visit, bool Confirmed, std::string_view ChosenName={})
        {
            if (!Confirmed || Trust!=ETrust::Guest || Visit.Place!=EPlace::Inside || !Visit.CanTouch()) return false;
            if (ChosenName.empty()) ChosenName="Tabby";
            if (!GoodName(ChosenName)) return false;
            Trust=ETrust::Adopted;
            return Rename(ChosenName);
        }

        bool Rename(std::string_view NewName)
        {
            if (Trust!=ETrust::Adopted || !GoodName(NewName)) return false;
            std::array<char,21> Next{};
            std::copy(NewName.begin(),NewName.end(),Next.begin());
            Name=Next;
            return true;
        }
    };

    // Compute only the next reachable destination. Navigation, occupied
    // sockets and collision checks belong to the live placement integration.
    enum class EStop { Wait, CrossGate, CrossSlider, EmptyBox, Bed, Sill, Sofa, Case };
    enum class ECarton { Absent, Reserved, InUse, Occupied, DiscardedEmpty };
    struct FAccess
    {
        bool GateClear=false, SliderClear=false;
        ECarton Box=ECarton::Absent;
        bool Bed=false, Sill=false, Sofa=false, SafeCase=false;
    };

    inline EStop NextStop(const FBond& Bond, EPlace From, const FAccess& Route)
    {
        if (Bond.Trust!=ETrust::Guest && Bond.Trust!=ETrust::Adopted) return EStop::Wait;
        const auto Rest = Route.Box==ECarton::DiscardedEmpty ? EStop::EmptyBox : Route.Bed ? EStop::Bed :
            Route.Sill ? EStop::Sill : Route.Sofa ? EStop::Sofa : Route.SafeCase ? EStop::Case : EStop::Wait;
        if (Rest==EStop::Wait) return Rest;
        if (From==EPlace::Inside) return Rest;
        if (!Route.SliderClear) return EStop::Wait;
        if (From==EPlace::Patio) return EStop::CrossSlider;
        return From==EPlace::Yard && Route.GateClear ? EStop::CrossGate : EStop::Wait;
    }
}
