#include "ORefit.h"
#include "AppearancePolicy.h"
#include "Appearance.h"
#include <atomic>
#include <unordered_map>
#include <set>
#include <fstream>
#include <charconv>
#include <nlohmann/json.hpp>
#include "VisibilityPolicy.h"
// Names expected by the unmodified OBody 4.4.3 public header.
using Actor = RE::Actor;
using TESForm = RE::TESForm;
#include "OBodyAPI.h"

namespace AVT::ORefit {
namespace {
    OBody::API::IPluginInterface* api{};
    std::atomic_bool ready{false}, restorePending{false};
    bool rulesLoaded{};
    std::set<std::string> forcedNames, blackNames, blackPlugins;
    std::set<RE::FormID> forcedIds, blackIds;
    std::unordered_map<RE::FormID, RE::ActorHandle> controlled;
    class Readiness final : public OBody::API::IOBodyReadinessEventListener {
        void OBodyIsReady() override {
            ready.store(true);
            SKSE::GetTaskInterface()->AddTask([] { if (restorePending.exchange(false)) RestoreAll(); });
        }
        void OBodyIsNoLongerReady() override { ready.store(false); }
    } readiness;
    void Restore(RE::Actor* actor) {
        if (actor && !Appearance::HasDeathVisual(actor) && api && ready.load() && api->IsORefitEnabled() &&
                !api->ActorIsNaked(actor) && !api->ActorHasORefitApplied(actor)) {
            // Recompute for CURRENT equipment, not an obsolete cached outfit.
            // OBody's own implementation changes OClothe only and handles 3D absence.
            api->ForcefullyChangeORefitForActor(actor, true);
        }
    }
}
void Connect() {
    OBody::API::SKSEMessages::RequestPluginInterface message{};
    message.version = OBody::API::PluginAPIVersion::v1;
    message.pluginInterface = &api;
    message.readinessEventListener = &readiness;
    SKSE::GetMessagingInterface()->Dispatch(decltype(message)::type, &message, sizeof(message), "OBody");
    SKSE::log::info("OBody v1 outfit-only API {}", api ? "connected; waiting for readiness" : "unavailable");
}
void LoadRules() {
    forcedNames.clear();blackNames.clear();blackPlugins.clear();forcedIds.clear();blackIds.clear();rulesLoaded=false;
    if (!api) return;
    try {
        std::ifstream file("Data/SKSE/Plugins/OBody_presetDistributionConfig.json");
        if (!file) throw std::runtime_error("winning OBody configuration is missing");
        const auto config=nlohmann::json::parse(file);
        const auto names=[&](const char* key,std::set<std::string>& out) {
            if (!config.contains(key)) return;
            for (const auto& value:config.at(key)) out.insert(value.get<std::string>());
        };
        names("outfitsForceRefit",forcedNames);names("blacklistedOutfitsFromORefit",blackNames);
        names("blacklistedOutfitsFromORefitPlugin",blackPlugins);
        const auto ids=[&](const char* key,std::set<RE::FormID>& out) {
            if (!config.contains(key)) return;
            for (auto it=config.at(key).begin();it!=config.at(key).end();++it) {
                auto* data=RE::TESDataHandler::GetSingleton();
                auto* plugin=data->LookupModByName(it.key());
                if (!plugin || plugin->GetCompileIndex()==0xFF) continue;
                for (const auto& value:it.value()) {
                    auto text=value.get<std::string>();
                    if (text.starts_with("0x") || text.starts_with("0X")) text.erase(0,2);
                    std::uint32_t id{};const auto parsed=std::from_chars(text.data(),text.data()+text.size(),id,16);
                    if (parsed.ec!=std::errc{} || parsed.ptr!=text.data()+text.size()) throw std::runtime_error("invalid ORefit form ID");
                    id &= plugin->IsLight() ? 0xFFFu : 0xFFFFFFu;
                    if (auto* form=data->LookupForm(id,it.key())) out.insert(form->GetFormID());
                }
            }
        };
        ids("outfitsForceRefitFormID",forcedIds);ids("blacklistedOutfitsFromORefitFormID",blackIds);
        rulesLoaded=true;
        SKSE::log::info("ORefit rules: force names={} ids={}, excluded names={} plugins={} ids={}",forcedNames.size(),forcedIds.size(),blackNames.size(),blackPlugins.size(),blackIds.size());
    } catch (const std::exception& error) {
        SKSE::log::error("ORefit adapter disabled until restart: {}",error.what());
    }
}
bool Covering(RE::TESObjectARMO* armor,const char* displayName) {
    if (!armor || !rulesLoaded) return false;
    if (forcedIds.contains(armor->GetFormID()) || (displayName && forcedNames.contains(displayName))) return true;
    if (blackIds.contains(armor->GetFormID()) || blackNames.contains(armor->GetName() ? armor->GetName() : "")) return false;
    if (auto* file=armor->GetFile(0);file && blackPlugins.contains(std::string(file->GetFilename()))) return false;
    return (static_cast<std::uint32_t>(armor->GetSlotMask()) & (Slot(32)|Slot(46)|Slot(56)))!=0;
}
void Update(RE::Actor* actor, bool hiddenCovering, bool visibleCovering) {
    if (!actor || !api || !rulesLoaded || !ready.load()) return;
    const bool suppress = SuppressOutfitRefit(hiddenCovering, visibleCovering,
        api->IsORefitEnabled(), api->ActorIsNaked(actor));
    if (suppress) {
        // Also track actors loaded from a save made while the layer was hidden.
        controlled.try_emplace(actor->GetFormID(), actor->GetHandle());
        if (api->ActorHasORefitApplied(actor)) api->ForcefullyChangeORefitForActor(actor, false);
    } else if (controlled.erase(actor->GetFormID())) Restore(actor);
}
void RestoreAll() {
    if (api && !ready.load()) { restorePending.store(true); return; }
    if (api && ready.load()) for (const auto& [id, handle] : controlled) {
        if (auto actor = handle.get()) Restore(actor.get());
    }
    controlled.clear();
}
void Forget() { controlled.clear();restorePending.store(false); }
}
