#pragma once
#include <cmath>
#include <cstdint>

namespace Vectra::Acoustics
{
    // Furniture shortens the high-frequency tail. Keep the reflections of
    // tile, the open landing and the bay distinct from a furnished room.
    enum class ESpace : std::uint8_t
    {
        Dry, Living, Workshop, Kitchen, Landing, Garage, OpenBay,
        EngineeringLab, ProductionHall, Offices
    };

    struct FRoomResponse54
    {
        float EarlyDelay,EarlyGain,High,Delay,Seconds,HighDecay,Gain,Send;
    };

    constexpr FRoomResponse54 Response54(ESpace Room)
    {
        switch(Room)
        {
            case ESpace::Living:         return {.006f,.13f,.43f,.012f,.26f,.43f,.45f,.26f};
            case ESpace::Workshop:       return {.008f,.22f,.63f,.012f,.43f,.60f,.64f,.26f};
            case ESpace::Kitchen:        return {.004f,.32f,.78f,.010f,.38f,.73f,.62f,.30f};
            case ESpace::Landing:        return {.010f,.30f,.68f,.017f,.59f,.67f,.69f,.34f};
            case ESpace::Garage:         return {.014f,.34f,.82f,.023f,.78f,.78f,.91f,.36f};
            case ESpace::OpenBay:        return {.014f,.28f,.80f,.023f,.57f,.73f,.76f,.28f};
            case ESpace::EngineeringLab: return {.009f,.19f,.62f,.015f,.39f,.53f,.54f,.24f};
            case ESpace::ProductionHall: return {.027f,.36f,.76f,.047f,1.28f,.66f,.83f,.39f};
            case ESpace::Offices:        return {.011f,.16f,.44f,.016f,.32f,.48f,.53f,.23f};
            default: return {};
        }
    }

    // Keep separate enter and exit thresholds on both sides of a doorway.
    inline ESpace Apartment54(ESpace Last,float X,float Y,float Front)
    {
        if(X>=(Last==ESpace::Dry ? 58.f : 80.f)) return ESpace::Dry;
        if(Y>(Last==ESpace::Workshop ? 211.f : 229.f)) return ESpace::Workshop;
        const bool AtDoor=Last==ESpace::Landing;
        if(Front>(AtDoor ? .26f : .66f) && Y<(AtDoor ? -87.f : -113.f) &&
            std::abs(X+219.f)<(AtDoor ? 145.f : 125.f)) return ESpace::Landing;
        const bool Cooking=Last==ESpace::Kitchen;
        if(Y>(Cooking ? 15.f : 42.f) && X>(Cooking ? -169.f : -143.f)) return ESpace::Kitchen;
        return ESpace::Living;
    }

    // One extra spatial voice at most. House events use the saved clock and
    // never consume the street scheduler's RNG. No overdue event on reload.
    enum class EHouse54 : std::uint8_t
    {
        Quiet, Key, Laundry, TV, Hall, Dog, Van, Ignition, Robin
    };
    struct FHouseSchedule54
    {
        double Prior=-1.,NextVisit=0.,NextArrival=0.;
        double LastDelivery=-100.;
        int Variant=0;
        EHouse54 Poll(double Now,double Hour,int Day,double Departure,bool Garage,
                      bool DryPerch,bool Clear)
        {
            using E=EHouse54;
            const double Before=Prior;
            Prior=Now;
            if(Before<0. || Now<Before || Now-Before>2.)
            {
                NextArrival=NextVisit=Now;
                LastDelivery=Departure;
                return E::Quiet;
            }
            if(Now<=Before) return E::Quiet;
            const double Today=Hour*180.;
            const double Delta=Now-Before;
            const auto Cross=[Delta](double Age){ return Age>=0. && Age<Delta; };
            E Pick=E::Quiet;
            // A courier is seen on the landing for ~3.6 s. Leave the scanner,
            // payout and bell clear before the occasional response next door.
            if(!Garage && Departure>=0. && Departure!=LastDelivery && Now>=NextArrival &&
                Hour>=7. && Hour<21.5 && Cross(Now-Departure-1.86))
            {
                LastDelivery=Departure;
                NextArrival=Now+123.;
                const int Visit=int(std::fmod(std::floor(Departure),7.));
                if(Visit%3==0) Pick=E::Dog;
                else if(Visit%3==1) Pick=E::Van;
            }
            if(Pick==E::Quiet && Now>=NextVisit)
            {
                // Shift the household routine each day. The first company
                // morning starts at 09:43, well before the first wash spin.
                const int Offset=(Day%11)*17%61;
                const double Min=Today/3.;
                const auto At=[&](double Minute){return Cross((Min-Minute)*3.);};
                if(At(443+Offset) || At(1027+Offset) || At(1195+Offset)) Pick=E::Ignition;
                else if(!Garage)
                {
                    if(At(467+Offset) || At(1042+Offset) || At(1260+Offset)) Pick=E::Key;
                    else if(At(601+Offset) || At(1110+Offset)) Pick=E::Laundry;
                    else if(At(516+Offset) || At(1168+Offset) || At(1300+Offset)) Pick=E::TV;
                    else if(At(663+Offset) || At(968+Offset) || At(1221+Offset)) Pick=E::Hall;
                    else if(DryPerch && Hour>6.65 && Hour<18.)
                    {
                        // Same 34 s perch and rail hops as FYardWildlife.
                        const int Lap=int(std::fmod(std::floor(Now/34.),15.));
                        if((Lap==0 || Lap==4 || Lap==7 || Lap==12) &&
                           Cross(std::fmod(Now,34.)-10.48)) Pick=E::Robin;
                    }
                }
            }
            if(Pick==E::Quiet || !Clear) return E::Quiet;
            Variant=(Day+int(std::fmod(std::floor(Now/34.),12.)))%2;
            NextVisit=Now+(Pick==E::Robin ? 23. : 42.);
            return Pick;
        }
    };

    // Two slightly different metal modes on the garage roof. Driven by the
    // current rain recording, with no synthetic impacts in dry weather.
    struct FRoof54
    {
        float A=0.f,B=0.f,C=0.f,D=0.f;
        float Filter(float Input)
        {
            const float X=.016f*Input+1.9843f*A-.991f*B;
            const float Y=.018f*Input+1.955f*C-.985f*D;
            B=A; A=X; D=C; C=Y;
            return .91f*Input+.037f*X+.029f*Y;
        }
    };
}
