#include "AppearancePolicy.h"
#include "CategoryPolicy.h"
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string>

int main()
{
    unsigned checks = 0;
    const auto check = [&](bool ok) { ++checks; if (!ok) { std::cerr << "Licentia AVT check " << checks << " failed\n"; std::abort(); } };
    for (unsigned flags = 0; flags < 16; ++flags) {
        const bool hidden = flags & 1, visible = flags & 2, enabled = flags & 4, naked = flags & 8;
        check(AVT::SuppressOutfitRefit(hidden, visible, enabled, naked) == (flags == 5));
    }
    for (unsigned slot = 0; slot < 100; ++slot) {
        const auto mask = AVT::Slot(slot);
        check((mask != 0) == (slot >= 30 && slot <= 61));
        if (mask) check((mask & (mask - 1)) == 0);
    }
    check(AVT::Slot(std::numeric_limits<unsigned>::max()) == 0);
    // Full-face ARMA coverage must retain a visible circlet/earring's slots.
    const auto coverage = AVT::HeadCoverage(AVT::Slot(31));
    for (unsigned slot : {30u, 31u, 41u, 42u, 43u, 44u}) {
        const auto kept = AVT::Slot(slot);
        check((AVT::RenderedMask(coverage | AVT::Slot(32), coverage, kept) & kept) == kept);
        check((AVT::RenderedMask(coverage | AVT::Slot(32), coverage, kept) & AVT::Slot(32)) != 0);
    }
    for (bool deathBody : {false, true}) for (bool gore : {false, true})
        check(AVT::MayRepairHead(deathBody, gore) == (!deathBody && !gore));
    // Personal RaceMenu/OBody keys and visible high-heel metadata survive.
    for (const auto* key : {"OBody", "RaceMenu", "NiOverride", "my-preset", "Internal", "internal-extra", ""}) {
        check(!AVT::MayRemoveEquipmentTransform(key, false));
        check(!AVT::MayRemoveEquipmentTransform(key, true));
    }
    check(AVT::MayRemoveEquipmentTransform("internal", false));
    check(!AVT::MayRemoveEquipmentTransform("internal", true));
    // Actual IED armor/addon syntax, ESL ids, and malformed adjacent wrappers.
    check(AVT::ParseDisplayNode("OBJECT ARMOR [FE123ABC/FE456DEF]").formID == 0xFE123ABC);
    check(AVT::ParseDisplayNode("OBJECT SHIELD [FF000001/00000002]").recognized);
    check(AVT::ParseDisplayNode("OBJECT WEAPON [000139B9]").recognized);
    for (const auto* name : {"OBJECT WEAPON [000139B9/00000001]", "OBJECT ARMOR [00000000]",
        "OBJECT ARMOR [FE123ABC/FE456DEG]", "OBJECT ARMOR [FE123ABC/FE456DEF]extra",
        "OBJECT ARMOR [FE123ABC/FE456DEF", "OBJECT WEAPON [000139B9] child", "NPC Head [Head]",
        "WeaponSword", "OBJECT ARMOR [FE123ABC//FE456DEF]", "OBJECT ARMOR [FE123ABC]\\mesh.nif"})
        check(!AVT::ParseDisplayNode(name).recognized);
    const std::string nul("OBJECT ARMOR [00000001]\0suffix", 29);
    check(!AVT::ParseDisplayNode(nul).recognized);
    // TAWOBA pauldrons are armor even on decorative slots; jewelry stays separate.
    check(AVT::ArmourCategory("bikini shoulder guard", AVT::Slot(58), true, true) == AVT::Category::Armour);
    check(AVT::ArmourCategory("amulet of mara", AVT::Slot(35), true, false) == AVT::Category::Accessories);
    check(AVT::ArmourCategory("belt potion holder", AVT::Slot(55), false, false) == AVT::Category::BeltItems);
    std::cout << checks << " Licentia AVT edge checks passed\n";
}
