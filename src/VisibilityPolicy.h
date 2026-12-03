#pragma once
#include <cstdint>

namespace AVT
{
    constexpr std::uint32_t Slot(unsigned number)
    {
        return number >= 30 && number <= 61 ? (std::uint32_t{ 1 } << (number - 30)) : 0;
    }
    constexpr auto kCoreSlots = Slot(30) | Slot(31) | Slot(32) | Slot(33) |
                                Slot(34) | Slot(37) | Slot(38);
    constexpr auto kDefaultPreserveSlots = Slot(35) | Slot(36) | Slot(39) |
                                          Slot(42) | Slot(43) | Slot(55) |
                                          Slot(58) | Slot(60);
    constexpr bool ShouldHide(std::uint32_t mask, bool jewelry, bool shield,
        bool actorSkin, std::uint32_t preserveSlots = kDefaultPreserveSlots)
    {
        if (actorSkin || shield || mask == 0) return false;
        if ((mask & kCoreSlots) != 0) return true;
        return !jewelry && (mask & preserveSlots) == 0;
    }
    constexpr std::uint32_t RenderedMask(std::uint32_t worn,
        std::uint32_t hidden, std::uint32_t kept)
    {
        return (worn & ~hidden) | kept;
    }
}
