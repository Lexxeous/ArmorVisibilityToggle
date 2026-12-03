#pragma once
#include "PCH.h"
#include "CategoryPolicy.h"

namespace AVT::Scene
{
    void Install(bool (*enabled)(), std::uint32_t (*categories)(),
        bool (*hideArmor)(RE::TESObjectARMO*, RE::Actor*),
        Category (*classify)(RE::TESForm*), void (*reloadSettings)(),
        std::uint32_t (*intervalMS)());
    void Track(RE::Actor* actor);
    void Reset();
    void Sweep();
}
