#pragma once
#include "VisibilityPolicy.h"
#include <string_view>

namespace AVT
{
    enum class Category : unsigned { Armour, Accessories, Tools, StowedWeapons, BeltItems };
    constexpr std::uint32_t Bit(Category c) { return 1u << static_cast<unsigned>(c); }
    constexpr std::uint32_t kDefaultCategories = Bit(Category::Armour) | Bit(Category::Tools) |
        Bit(Category::StowedWeapons) | Bit(Category::BeltItems);
    constexpr bool Has(std::string_view s, std::string_view part) { return s.find(part) != s.npos; }
    constexpr bool ToolName(std::string_view s)
    {
        return Has(s, "pickaxe") || Has(s, "woodcutter") || Has(s, "wood cutter") ||
            Has(s, "fishing rod") || Has(s, "torch") || Has(s, "lantern");
    }
    constexpr bool BeltName(std::string_view s)
    {
        return Has(s, "potion") || Has(s, "coin bag") || Has(s, "coinbag") || Has(s, "purse") ||
            Has(s, "flask") || Has(s, "waterskin") || Has(s, "water skin") || Has(s, "claw") ||
            Has(s, "bandolier") || Has(s, "pouch") || Has(s, "holster") || Has(s, "holder") ||
            Has(s, "toolbelt") || Has(s, "tool belt") || Has(s, "scabbard") || Has(s, "sheath");
    }
    constexpr Category ArmourCategory(std::string_view lowerName, std::uint32_t slots,
        bool jewelry, bool protective, std::uint32_t preserve = kDefaultPreserveSlots)
    {
        if (Has(lowerName, "pauldron") || Has(lowerName, "shoulder")) return Category::Armour;
        if (jewelry && !(slots & kCoreSlots)) return Category::Accessories;
        if (BeltName(lowerName)) return Category::BeltItems;
        if (ToolName(lowerName)) return Category::Tools;
        // A real protective shoulder piece must not be mistaken for jewelry
        // merely because a mod puts it on a commonly decorative custom slot.
        if (protective || (slots & kCoreSlots) || Has(lowerName, "pauldron") ||
            Has(lowerName, "shoulder")) return Category::Armour;
        return (slots & preserve) ? Category::Accessories : Category::Armour;
    }
    constexpr std::uint32_t HeadCoverage(std::uint32_t mask)
    {
        constexpr auto headgear = Slot(30) | Slot(31) | Slot(41) | Slot(42) | Slot(43) | Slot(44);
        // Full-face helmets can suppress the FaceGen head even when ARMO only
        // advertises hair. Kept headgear is unioned back by RenderedMask.
        return (mask & headgear) ? mask | headgear : mask;
    }
    struct DisplayNode { std::uint32_t formID{}; bool recognized{}; };
    constexpr DisplayNode ParseDisplayNode(std::string_view s)
    {
        constexpr std::string_view prefixes[] = { "OBJECT ARMOR [", "OBJECT SHIELD [",
            "OBJECT WEAPON [", "OBJECT LIGHT [", "OBJECT MISC [", "OBJECT AMMO [" };
        for (auto prefix : prefixes) {
            if (!s.starts_with(prefix)) continue;
            s.remove_prefix(prefix.size());
            if (s.size() < 9 || (s[8] != ']' && s[8] != '/')) return {};
            if (s[8] == ']' && s.size() != 9) return {};
            if (s[8] == '/') {
                if ((prefix != "OBJECT ARMOR [" && prefix != "OBJECT SHIELD [") ||
                    s.size() != 18 || s[17] != ']') return {};
                for (unsigned i = 9; i < 17; ++i) {
                    const auto c = s[i];
                    if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') ||
                          (c >= 'A' && c <= 'F'))) return {};
                }
            }
            std::uint32_t id = 0;
            for (unsigned i = 0; i < 8; ++i) {
                const char c = s[i];
                unsigned value;
                if (c >= '0' && c <= '9') value = c - '0';
                else if (c >= 'A' && c <= 'F') value = c - 'A' + 10;
                else if (c >= 'a' && c <= 'f') value = c - 'a' + 10;
                else return {};
                id = (id << 4) | value;
            }
            return { id, id != 0 };
        }
        return {};
    }
}
