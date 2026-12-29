#pragma once
#include <cstddef>
#include <cstdint>

// The common envelope is little endian. Inspect only its stable prefix before
// invoking a schema-specific reader (even if a future file exceeds our limit).
namespace Vectra::SaveCompatibility54
{
    inline constexpr std::uint32_t Magic = 0x564E4553u;
    constexpr std::uint32_t Word(const std::uint8_t* B)
    {
        return std::uint32_t(B[0]) | (std::uint32_t(B[1]) << 8) |
               (std::uint32_t(B[2]) << 16) | (std::uint32_t(B[3]) << 24);
    }
    constexpr bool Newer(const std::uint8_t* B, std::size_t Size,
                         std::uint32_t FileVersion, std::uint32_t StateVersion)
    {
        if (Size < 8 || Word(B) != Magic) return false;
        return Word(B+4) > FileVersion || (Size >= 16 && Word(B+12) > StateVersion);
    }
    enum class ERead { Missing, Unreadable, Corrupt, Good, Newer };
    constexpr bool Protected(ERead Main, ERead Backup)
    {
        return Main == ERead::Newer || Backup == ERead::Newer;
    }
    constexpr bool Writable(ERead Main, ERead Backup)
    {
        return !Protected(Main, Backup) && Main != ERead::Unreadable && Backup != ERead::Unreadable;
    }
}
