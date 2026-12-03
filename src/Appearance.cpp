#include "Appearance.h"
#include "ORefit.h"
#include "AppearancePolicy.h"
#include "SKEEInterface.h"
#include "CategoryPolicy.h"
#include <algorithm>
#include <cctype>
#include <set>

namespace AVT::Appearance
{
    namespace
    {
        SKEE::INiTransformInterface* transforms = nullptr;
        std::string Lower(std::string value)
        {
            std::transform(value.begin(), value.end(), value.begin(),
                [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return value;
        }
        bool FromFEC(RE::TESForm* form)
        {
            auto* file = form ? form->GetFile(0) : nullptr;
            return file && Lower(std::string(file->GetFilename())) == "fec.esp";
        }
        // SDTA's node-name fields are ordinary JSON strings. Reject escaped or
        // malformed names rather than touching a guessed skeleton node.
        void MetadataNodes(RE::NiAVObject* root, std::set<std::string>& out)
        {
            RE::BSVisit::TraverseScenegraphObjects(root, [&](RE::NiAVObject* node) {
                auto* data = netimmerse_cast<RE::NiStringExtraData*>(node->GetExtraData("SDTA"));
                if (data && data->value) {
                    std::string_view text(data->value);
                    std::size_t pos = 0;
                    while ((pos = text.find("\"name\"", pos)) != text.npos) {
                        pos += 6;
                        while (pos < text.size() && std::isspace(static_cast<unsigned char>(text[pos]))) ++pos;
                        if (pos >= text.size() || text[pos++] != ':') continue;
                        while (pos < text.size() && std::isspace(static_cast<unsigned char>(text[pos]))) ++pos;
                        if (pos >= text.size() || text[pos++] != '"') continue;
                        const auto end = text.find('"', pos);
                        if (end == text.npos) break;
                        auto name = text.substr(pos, end - pos);
                        if (!name.empty() && name.find('\\') == name.npos) out.emplace(name);
                        pos = end + 1;
                    }
                }
                if (node->HasExtraData("HH_OFFSET")) out.emplace("NPC");
                return RE::BSVisit::BSVisitControl::kContinue;
            });
        }
    }
    void Connect()
    {
        SKEE::InterfaceExchangeMessage exchange;
        SKSE::GetMessagingInterface()->Dispatch(
            SKEE::InterfaceExchangeMessage::kMessage_ExchangeInterface,
            &exchange, sizeof(exchange), "skee");
        if (exchange.interfaceMap) {
            auto* api = exchange.interfaceMap->QueryInterface("NiTransform");
            if (api && api->GetVersion() == 3) transforms = static_cast<SKEE::INiTransformInterface*>(api);
        }
        SKSE::log::info("Natural body: RaceMenu equipment-transform adapter {}",
            transforms ? "connected" : "unavailable; naked mesh rebuild only");
    }
    bool DeathVisual(RE::TESObjectARMO* armor, RE::Actor* actor)
    {
        if (!armor) return false;
        // FEC's equipped ARMO/ARMA are replacement corpse/effect meshes, not
        // clothing. Preserve them even during the dying -> dead transition.
        if (FromFEC(armor)) return true;
        for (auto* addon : armor->armorAddons) if (FromFEC(addon)) return true;
        if (!actor || !actor->IsDead()) return false;
        const auto* name = armor->GetName();
        const auto* id = armor->GetFormEditorID();
        return DeathBodyName(Lower(name ? name : "")) || DeathBodyName(Lower(id ? id : ""));
    }
    bool HasDeathVisual(RE::Actor* actor)
    {
        if (!actor) return false;
        auto* changes = actor->GetInventoryChanges();
        if (changes && changes->entryList) {
            for (auto* entry : *changes->entryList) {
                if (entry && entry->object && entry->IsWorn() &&
                    DeathVisual(entry->object->As<RE::TESObjectARMO>(), actor)) return true;
            }
        }
        return false;
    }
    void NaturalBody(RE::Actor* actor, bool (*hideArmor)(RE::TESObjectARMO*, RE::Actor*))
    {
        if (!actor || HasDeathVisual(actor)) return;
        bool hiddenCovering = false, visibleCovering = false;
        if (auto* changes = actor->GetInventoryChanges(); changes && changes->entryList) {
            for (auto* entry : *changes->entryList) {
                auto* armor = entry && entry->object && entry->IsWorn() ? entry->object->As<RE::TESObjectARMO>() : nullptr;
                if (!armor || armor == actor->GetSkin()) continue;
                if (ORefit::Covering(armor,entry->GetDisplayName())) {
                    if (hideArmor(armor, actor)) hiddenCovering = true;
                    else visibleCovering = true;
                }
            }
        }
        ORefit::Update(actor, hiddenCovering, visibleCovering);
        if (!transforms) return;
        auto* biped = actor->GetBiped1(false).get();
        if (!biped) return;
        bool hiddenBody = false;
        std::set<std::string> hidden, kept;
        for (auto& object : biped->objects) {
            auto* armor = object.item ? object.item->As<RE::TESObjectARMO>() : nullptr;
            if (!armor || armor == actor->GetSkin()) continue;
            const bool hide = hideArmor(armor, actor);
            hiddenBody |= hide && (static_cast<std::uint32_t>(armor->GetSlotMask()) & Slot(32));
            if (object.partClone) MetadataNodes(object.partClone.get(), hide ? hidden : kept);
        }
        // BNDT is RaceMenu's list of nodes transformed by equipped mesh metadata.
        // A freshly rebuilt skin may no longer contain the hidden outfit's SDTA.
        // Keep all nodes explicitly controlled by remaining visible equipment.
        if (hiddenBody) {
            RE::BSVisit::TraverseScenegraphObjects(actor->Get3D(false), [&](RE::NiAVObject* node) {
                auto* data = netimmerse_cast<RE::NiStringsExtraData*>(node->GetExtraData("BNDT"));
                if (data && data->value) for (std::uint32_t i = 0; i < data->size; ++i) {
                    if (data->value[i]) hidden.emplace(data->value[i]);
                }
                return RE::BSVisit::BSVisitControl::kContinue;
            });
        }
        const bool female = actor->GetActorBase() && actor->GetActorBase()->GetSex() == RE::SEX::kFemale;
        if (hiddenBody) {
            struct Collect final : SKEE::INiTransformInterface::NodeVisitor {
                std::set<std::string>& names;
                explicit Collect(std::set<std::string>& n) : names(n) {}
                bool Add(const char* node, const char* key) {
                    if (node && key && std::string_view(key) == "internal") names.emplace(node);
                    return false;
                }
                bool VisitPosition(const char* n, const char* k, SKEE::INiTransformInterface::Position&) override { return Add(n,k); }
                bool VisitRotation(const char* n, const char* k, SKEE::INiTransformInterface::Rotation&) override { return Add(n,k); }
                bool VisitScale(const char* n, const char* k, float) override { return Add(n,k); }
                bool VisitScaleMode(const char* n, const char* k, SKEE::skee_u32) override { return Add(n,k); }
            } collect(hidden);
            // Covers actors first loaded while hidden, where no old BNDT exists
            // on the newly created skeleton but RaceMenu restored saved transforms.
            transforms->VisitNodes(actor, false, female, collect);
        }
        for (const auto& name : hidden) {
            if (!MayRemoveEquipmentTransform("internal", kept.contains(name))) continue;
            // 'internal' belongs to equipped SDTA/HH_OFFSET data. Preserve every
            // named mod override and all RaceMenu/OBody vertex morphs.
            if (transforms->RemoveNodeTransform(actor, false, female, name.c_str(), "internal")) {
                transforms->UpdateNodeTransforms(actor, false, female, name.c_str());
            }
        }
    }
}
