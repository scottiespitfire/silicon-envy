#pragma once

namespace Vectra
{
    struct FPart
    {
        const char* Name;
        int Price;
        int Required;
    };

    // Maximum retail quantities. A smaller order buys just its required chips.
    // Catalog order also determines the placement of each piece in the carton.
    inline constexpr int PartCount = 5;
    inline constexpr FPart Parts[PartCount] = {
        {"VX 90 PCB",         92, 1},
        {"VX 90 GPU package", 254, 1},
        {"4 GB memory module",   22, 8},
        {"Heatsink",           46, 1},
        {"Dual-fan shroud",    32, 1}
    };

    inline constexpr FPart StarterParts[PartCount] = {
        {"VX 10 PCB",15,1}, {"VX 10 GPU package",40,1},
        {"2 GB memory module",15,4}, {"Heatsink",12,1}, {"Dual-fan shroud",8,1}
    };

    inline constexpr int MemoryItem = 2;
    // Contract tiers start at zero. The first two builds teach one line at a time.
    inline constexpr int FirstBulkTier = 2;
    constexpr bool BulkAddUnlocked(int Tier) { return Tier >= FirstBulkTier; }

    constexpr int PartQuantity(int Item, int Chips)
    {
        if (Item < 0 || Item >= PartCount) return 0;
        return Item == MemoryItem ? Chips : Parts[Item].Required;
    }

    constexpr int KitPrice(int Chips, bool Starter = false)
    {
        int Total = 0;
        for (int Item = 0; Item < PartCount; ++Item)
            Total += PartQuantity(Item, Chips) * (Starter ? StarterParts : Parts)[Item].Price;
        return Total;
    }

    inline constexpr int PieceCount = []{
        int Total = 0;
        for (const auto& Part : Parts) Total += Part.Required;
        return Total;
    }();

    constexpr int PieceType(int Index, int Chips = Parts[MemoryItem].Required)
    {
        if (Index < 0) return -1;
        for (int Item = 0; Item < PartCount; ++Item)
        {
            const int Count = PartQuantity(Item, Chips);
            if (Index < Count) return Item;
            Index -= Count;
        }
        return -1;
    }
}
