#pragma once

namespace Vectra
{
    // Indices are persisted in the company file. Cart, Pending and Purchased
    // count packs. Stock and Starter count individual uses, including spares.
    enum EGood { GoodCoffee, GoodRamen, GoodHouseplant, GoodCatFood, GoodCigarettes, GoodCount };
    enum class EPlant { Healthy, Wilting, Dead };

    struct FHouseholdGood
    {
        int Price;
        int Portions;
        int Starter;
    };

    inline constexpr FHouseholdGood Goods[GoodCount] = {
        {6, 4, 3}, {3, 1, 2}, {18, 1, 1}, {4, 2, 2}, {12, 10, 2}
    };
    inline constexpr int MaxGroceryPacks = 9;
    inline constexpr double HouseholdDay = 24. * 60. * 3.; // WorldClock's three seconds per minute.

    struct FHousehold
    {
        int Stock[GoodCount]{};
        int Cart[GoodCount]{};
        int Pending[GoodCount]{};
        int Purchased[GoodCount]{};
        double OrderedAt = -1.;
        double LastWatered = 0.;
        double LastDeskWatered = 0.;

        constexpr FHousehold()
        {
            for (int I = 0; I < GoodCount; ++I) Stock[I] = Goods[I].Starter;
        }

        bool operator==(const FHousehold&) const = default;

        static constexpr int Cost(const int (&Packs)[GoodCount])
        {
            int Total = 0;
            for (int I = 0; I < GoodCount; ++I) Total += Packs[I] * Goods[I].Price;
            return Total;
        }

        bool Valid(double Now, int MaxSpend) const
        {
            if (!(LastWatered >= 0. && LastWatered <= Now) ||
                !(LastDeskWatered >= 0. && LastDeskWatered <= Now) ||
                !(OrderedAt == -1. || (OrderedAt >= 0. && OrderedAt <= Now))) return false;
            for (int I = 0; I < GoodCount; ++I)
            {
                // Bound all untrusted quantities before pricing or multiplying packs.
                if (Purchased[I] < 0 || Purchased[I] > MaxSpend / Goods[I].Price ||
                    Pending[I] < 0 || Pending[I] > MaxGroceryPacks || Pending[I] > Purchased[I] ||
                    Cart[I] < 0 || Cart[I] > MaxGroceryPacks) return false;
                const int Available = Goods[I].Starter + (Purchased[I] - Pending[I]) * Goods[I].Portions;
                if (Stock[I] < 0 || Stock[I] > Available) return false;
                if (I == GoodHouseplant)
                {
                    // Each pot has to live for six days before it can consume
                    // one spare. Two three-day-old pots cannot spend a spare.
                    constexpr double Lifetime=6.*HouseholdDay;
                    const int Used=Available-Stock[I];
                    const int ShelfLimit=LastWatered>=Used*Lifetime ? Used : int(LastWatered/Lifetime);
                    if(LastDeskWatered<(Used-ShelfLimit)*Lifetime) return false;
                }
            }
            return (Cost(Pending) > 0) == (OrderedAt >= 0.) &&
                   (OrderedAt < 0. || Cost(Cart) == 0) && Cost(Purchased) <= MaxSpend;
        }
    };
}
