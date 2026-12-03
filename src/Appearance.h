#pragma once
#include "PCH.h"

namespace AVT::Appearance
{
    void Connect();
    bool DeathVisual(RE::TESObjectARMO* armor, RE::Actor* actor);
    bool HasDeathVisual(RE::Actor* actor);
    void NaturalBody(RE::Actor* actor, bool (*hideArmor)(RE::TESObjectARMO*, RE::Actor*));
}
