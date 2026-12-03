#pragma once
#include "PCH.h"
namespace AVT::ORefit {
    void Connect();
    void LoadRules();
    bool Covering(RE::TESObjectARMO* armor, const char* displayName);
    void Update(RE::Actor* actor, bool hiddenCovering, bool visibleCovering);
    void RestoreAll();
    void Forget();
}
