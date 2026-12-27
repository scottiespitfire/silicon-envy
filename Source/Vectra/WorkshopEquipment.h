#pragma once

namespace Vectra
{
    // Saved as bit positions. A migrated workshop already has its tools,
    // with no purchase to deduct or add back to the founder's asset value.
    enum EWorkshopItem
    {
        EquipBench, EquipComputer, EquipMat, EquipDriver, EquipPaste,
        EquipIron, EquipHeatGun, EquipPrinter, EquipmentCount
    };
    inline constexpr int EquipmentLegacy = -1;
    inline constexpr int EquipmentAll = (1 << EquipmentCount) - 1;

    struct FEquipmentItem
    {
        const char* Name;
        const char* Spec;
        int Price;
    };

    // Game prices. The tube and solder kit cover all five starter orders.
    inline constexpr FEquipmentItem EquipmentCatalog[] = {
        {"Test bench",       "Used steel worktable with a grounded rail", 25},
        {"Spare test PC",    "Used tower with a PCIe slot and GPU leads", 95},
        {"ESD mat",          "Ground strap and anti-static work surface", 10},
        {"Screwdriver set",  "Precision bits for the cooler screws",      10},
        {"Thermal paste",    "One tube for the GPU and heatsink",          6},
        {"Soldering iron",   "Fine tip, solder and flux",                 16},
        {"Heat gun",         "Adjustable hot air for reflow",             22},
        {"Label printer",    "Used thermal printer with a roll of labels",26}
    };
    static_assert(sizeof(EquipmentCatalog) / sizeof(EquipmentCatalog[0]) == EquipmentCount);
    inline constexpr int EquipmentCost = []{
        int Total = 0;
        for (const auto& Item : EquipmentCatalog) Total += Item.Price;
        return Total;
    }();

    // Purchased items belong to the company immediately. Only placed items
    // enable their stations. A trip can carry a stack of boxes for one room.
    struct FEquipmentDelivery
    {
        unsigned char Mask=0, Held=0, AtDoor=0;
        // A later order may join a van in transit. It cannot recall a delivered box.
        int Ready(double Now) const { return (Now>=Due ? Mask : AtDoor) & Mask; }
        double Due=0.;
        bool operator==(const FEquipmentDelivery&) const = default;
        bool Has(int I) const { return I>=0 && I<EquipmentCount && (Mask&(1<<I)); }
        int Count() const
        {
            int N=0;
            for(int I=0;I<EquipmentCount;++I) if(Has(I)) ++N;
            return N;
        }
        void Order(int I,double Now,double Transit=15.)
        {
            if (I<0 || I>=EquipmentCount || Has(I)) return;
            if (!Mask || Due<=Now)
            {
                AtDoor=Mask;
                Due=Now+Transit;
            }
            Mask|=1<<I;
        }
        bool Collect(double Now,bool Printer)
        {
            if (Held) return false;
            Held=Ready(Now) & (Printer ? 1<<EquipPrinter : (1<<EquipPrinter)-1);
            return Held!=0;
        }
        int Next() const
        {
            for (int I=0;I<EquipmentCount;++I) if(Held&(1<<I)) return I;
            return -1;
        }
        void Place()
        {
            if (!Held) return;
            const int Bit=1<<Next();
            Held&=~Bit;
            Mask&=~Bit;
            AtDoor&=~Bit;
            if (!Mask) Due=0.;
        }
    };

    struct FWorkshopEquipment
    {
        int Mask = 0;
        constexpr bool operator==(const FWorkshopEquipment&) const = default;

        constexpr bool Valid() const
        {
            return Mask == EquipmentLegacy || (Mask >= 0 && Mask <= EquipmentAll &&
                (Mask == 0 || Mask == (1 << EquipPrinter) || (Mask & (1 << EquipBench))));
        }
        constexpr bool Has(int Item) const
        {
            return Item >= 0 && Item < EquipmentCount && Valid() &&
                (Mask == EquipmentLegacy || (Mask & (1 << Item)));
        }
        constexpr bool Complete() const { return Mask == EquipmentAll || Mask == EquipmentLegacy; }
        constexpr bool BuildReady() const { return Complete() || Mask == (EquipmentAll & ~(1<<EquipPrinter)); }
        constexpr int Count() const
        {
            int Total = 0;
            for (int I = 0; I < EquipmentCount; ++I) if (Has(I)) ++Total;
            return Total;
        }
        constexpr int Spent() const
        {
            int Total = 0;
            if (Mask != EquipmentLegacy)
                for (int I = 0; I < EquipmentCount; ++I) if (Has(I)) Total += EquipmentCatalog[I].Price;
            return Total;
        }
        constexpr int Remaining() const { return Complete() ? 0 : EquipmentCost - Spent(); }

        // Reserve every missing tool and the entire contract bridge. Buying
        // one tool reduces cash and the reserve by exactly the same amount.
        constexpr bool CanBuy(int Item, int Cash, int PartsReserve) const
        {
            return Item >= 0 && Item < EquipmentCount && Valid() && !Has(Item) &&
                (Item == EquipBench || Item == EquipPrinter || Has(EquipBench)) &&
                PartsReserve >= 0 && Cash >= PartsReserve && Cash - PartsReserve >= Remaining();
        }
        // Company owns the wallet. Debit this one catalog line only on success.
        constexpr bool Buy(int Item, int Cash, int PartsReserve)
        {
            if (!CanBuy(Item, Cash, PartsReserve)) return false;
            Mask |= 1 << Item;
            return true;
        }
    };
}
