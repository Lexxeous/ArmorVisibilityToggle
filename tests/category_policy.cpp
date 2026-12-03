#include "CategoryPolicy.h"
#include <cstdlib>
#include <iostream>

int main()
{
    using namespace AVT;
    unsigned checks = 0;
    auto check = [&](bool b, const char* why) {
        ++checks;
        if (!b) { std::cerr << "FAIL: " << why << '\n'; std::exit(1); }
    };
    check(ArmourCategory("steel bikini left shoulder", Slot(58), false, true) == Category::Armour,
        "TAWOBA protective shoulder overrides decorative slot");
    check(ArmourCategory("bikini pauldron left", Slot(55), false, false) == Category::Armour,
        "named pauldron without protective armor type");
    check(ArmourCategory("bikini shoulder left", Slot(58), true, false) == Category::Armour,
        "explicit shoulder wins even with an accessory keyword");
    check(ArmourCategory("earring", Slot(43), true, true) == Category::Accessories,
        "jewelry keyword protects decorative item even if armor type is set");
    check(ArmourCategory("silver circlet", Slot(42), true, false) == Category::Accessories, "circlet");
    check(ArmourCategory("steel cuirass", Slot(32), false, true) == Category::Armour, "cuirass");
    check(ArmourCategory("torch holder", Slot(49), false, false) == Category::BeltItems,
        "holder differs from actual torch");
    check(ArmourCategory("lantern", Slot(55), false, false) == Category::Tools, "worn lantern");
    check(ArmourCategory("hitus flask", Slot(55), false, false) == Category::BeltItems, "flask");
    check(ArmourCategory("coral claw", Slot(58), false, false) == Category::BeltItems, "claw");
    check(ToolName("ancient nordic pickaxe") && ToolName("woodcutter's axe"), "utility weapons");
    check(!ToolName("ebony war axe"), "combat axe is not a tool");
    check(!ParseDisplayNode("WeaponSword").recognized, "never target vanilla weapon attachment bone");
    check(!ParseDisplayNode("NPC R Hand [RHnd]").recognized, "never target hand bone");
    check(!ParseDisplayNode("OBJECT ROOT").recognized, "unidentified inner root rejected");
    check(!ParseDisplayNode("OBJECT GROUP [01000042]").recognized,
        "mixed group remains individually classified");
    for (auto prefix : { "OBJECT ARMOR [", "OBJECT SHIELD [", "OBJECT WEAPON [",
                        "OBJECT LIGHT [", "OBJECT MISC [", "OBJECT AMMO [" }) {
        const auto d = ParseDisplayNode(std::string(prefix) + "FE123ABC]");
        check(d.recognized && d.formID == 0xFE123ABC, "resolve exact IED object form ID");
    }
    check(ParseDisplayNode("OBJECT ARMOR [FE123ABC/01000042]").formID == 0xFE123ABC,
        "ARMO/ARMA display uses original armor ID");
    check(!ParseDisplayNode("OBJECT WEAPON [GG123ABC]").recognized, "invalid hex rejected");
    check(!ParseDisplayNode("OBJECT WEAPON [0012]").recognized, "short ID rejected");
    check(!ParseDisplayNode("OBJECT WEAPON [00000000]").recognized, "null ID rejected");
    check(!ParseDisplayNode("OBJECT WEAPON [00123456garbage").recognized, "invalid terminator rejected");
    check(!ParseDisplayNode("OBJECT WEAPON [00123456] unexpected").recognized, "trailing node text rejected");
    check(!ParseDisplayNode("OBJECT WEAPON [00123456/01000042]").recognized, "weapon cannot carry an ARMA ID");
    check(!ParseDisplayNode("OBJECT ARMOR [00123456/not-an-id]").recognized, "malformed ARMA suffix rejected");
    const auto fullFace = HeadCoverage(Slot(31));
    check((fullFace & Slot(30)) != 0, "hair-slot mask also releases full-face head");
    check(RenderedMask(Slot(30) | Slot(31) | Slot(42), fullFace, Slot(42)) == Slot(42),
        "a kept circlet survives full-face mask repair");
    check(HeadCoverage(Slot(32)) == Slot(32), "body hide never changes head visibility");
    check((kDefaultCategories & Bit(Category::Accessories)) == 0, "accessories visible by default");
    std::cout << checks << " category/display policy checks passed\n";
}
