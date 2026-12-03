#pragma once
#include <string_view>
#include "VisibilityPolicy.h"

namespace AVT
{
    constexpr std::uint32_t HeadPartitionCoverage(unsigned partition)
    {
        // These are NIF partition identifiers, not ARMO biped slot numbers.
        // In particular 132 is a second HAIR partition, not torso slot 32.
        switch (partition) {
        case 130: case 230: return Slot(30);
        case 131: case 132: return Slot(31);
        case 141: return Slot(41);
        case 142: return Slot(42);
        case 143: return Slot(43);
        default: return Slot(partition);
        }
    }
    constexpr bool SuppressOutfitRefit(bool hiddenCovering, bool visibleCovering, bool enabled, bool actuallyNaked)
    {
        return hiddenCovering && !visibleCovering && enabled && !actuallyNaked;
    }
    constexpr bool MayRepairHead(bool replacementDeathBody, bool dismemberedOrEaten)
    {
        return !replacementDeathBody && !dismemberedOrEaten;
    }
    constexpr bool MayRemoveEquipmentTransform(std::string_view key, bool visibleEquipmentUsesNode)
    {
        return key == "internal" && !visibleEquipmentUsesNode;
    }
    constexpr bool DeathBodyName(std::string_view name)
    {
        return name.find("charred") != name.npos || name.find("burnt") != name.npos ||
            name.find("burned") != name.npos || name.find("scorched") != name.npos ||
            name.find("skeletonized") != name.npos;
    }
}
