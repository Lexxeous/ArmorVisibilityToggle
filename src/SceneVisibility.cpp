#include "SceneVisibility.h"
#include "Appearance.h"
#include "ORefit.h"
#include "AppearancePolicy.h"
#include <atomic>
#include <chrono>
#include <thread>
#include <unordered_map>
#include <algorithm>
#include <vector>

namespace AVT::Scene
{
    namespace
    {
        struct Change { RE::NiPointer<RE::NiAVObject> node; bool original; std::uint64_t epoch; };
        struct PartitionChange {
            RE::NiPointer<RE::BSDismemberSkinInstance> skin;
            std::uint16_t slot;
            bool original;
            std::uint64_t epoch;
        };
        struct ActorState {
            RE::ActorHandle handle;
            std::unordered_map<RE::NiAVObject*, Change> changes;
            std::vector<PartitionChange> partitions;
            std::uint64_t epoch{};
            bool requestedHeadReset{};
            bool headRepairActive{};
        };
        std::unordered_map<RE::FormID, ActorState> states;
        bool (*isEnabled)() = nullptr;
        std::uint32_t (*getCategories)() = nullptr;
        bool (*hideWorn)(RE::TESObjectARMO*, RE::Actor*) = nullptr;
        Category (*classifyForm)(RE::TESForm*) = nullptr;
        void (*reload)() = nullptr;
        std::uint32_t (*getInterval)() = nullptr;
        std::atomic_bool pending{ false };
        std::jthread worker;

        void Restore(ActorState& s)
        {
            for (auto& [key, change] : s.changes) {
                if (change.node) change.node->SetAppCulled(change.original);
            }
            s.changes.clear();
            for (auto& change : s.partitions)
                change.skin->UpdateDismemberPartion(change.slot, change.original);
            s.partitions.clear();
        }
        void SetVisibility(ActorState& s, RE::NiAVObject* node, bool hidden)
        {
            if (!node) return;
            auto it = s.changes.find(node);
            if (it == s.changes.end()) {
                // Do not take ownership of a display another mod already hid.
                if (node->GetFlags().any(RE::NiAVObject::Flag::kHidden) == hidden) return;
                Change c;
                c.node.reset(node);
                c.original = !hidden;
                c.epoch = s.epoch;
                it = s.changes.emplace(node, std::move(c)).first;
            }
            it->second.epoch = s.epoch;
            node->SetAppCulled(hidden);
        }
        bool NativeWeaponSubtree(RE::Actor* actor, RE::NiAVObject* candidate)
        {
            // Even an unfamiliar display mod must not cause a held weapon to
            // disappear. Refuse candidates containing a real weapon/light clone.
            const auto* biped = actor->GetBiped1(false).get();
            if (!biped) return false;
            for (unsigned bit = 0; bit < RE::BIPED_OBJECTS::kTotal; ++bit) {
                const auto& obj = biped->objects[bit];
                if (!obj.item || !obj.partClone ||
                    !(obj.item->IsWeapon() || obj.item->GetFormType() == RE::FormType::Light)) continue;
                for (auto* node = obj.partClone.get(); node; node = node->parent) {
                    if (node == candidate) return true;
                }
            }
            return false;
        }
        std::uint32_t HiddenHeadCoverage(RE::Actor* actor)
        {
            auto* changes = actor->GetInventoryChanges();
            if (!changes || !changes->entryList) return 0;
            std::uint32_t hidden = 0, kept = 0;
            // Biped slots contain the staged skin/addon while armour is hidden;
            // they are not a reliable source for guard/full-face helmet coverage.
            for (auto* entry : *changes->entryList) {
                if (!entry || !entry->object || !entry->IsWorn()) continue;
                auto* armor = entry->object->As<RE::TESObjectARMO>();
                if (!armor || armor == actor->GetSkin()) continue;
                auto mask = static_cast<std::uint32_t>(armor->GetSlotMask());
                for (auto* addon : armor->armorAddons) {
                    if (addon) mask |= static_cast<std::uint32_t>(addon->GetSlotMask());
                }
                if (hideWorn(armor, actor)) hidden |= HeadCoverage(mask);
                else kept |= mask;
            }
            return hidden & ~kept & (Slot(30) | Slot(31) | Slot(41) | Slot(42) | Slot(43) | Slot(44));
        }
        void RepairHead(RE::Actor* actor, ActorState& state)
        {
            state.headRepairActive = false;
            // Replacement death-effect bodies intentionally hide the living head.
            auto* gore = actor->extraList.GetByType<RE::ExtraDismemberedLimbs>();
            if (!MayRepairHead(Appearance::HasDeathVisual(actor), gore && (gore->limbs || gore->eaten))) return;
            const auto mask = HiddenHeadCoverage(actor);
            if (!mask) { state.requestedHeadReset = false; return; }
            // Never put a dismembered or eaten head back onto a corpse.
            state.headRepairActive = true;
            auto* face = actor->GetFaceNodeSkinned();
            auto* npc = actor->GetActorBase();
            auto* hair = npc ? npc->GetCurrentHeadPartByType(RE::BGSHeadPart::HeadPartType::kHair) : nullptr;
            const bool missingHair = (mask & (Slot(31) | Slot(41))) && hair &&
                hair->GetModel() && hair->GetModel()[0] &&
                !actor->GetHeadPartObject(RE::BGSHeadPart::HeadPartType::kHair);
            if (!face || !actor->GetHeadPartObject(RE::BGSHeadPart::HeadPartType::kFace) || missingHair) {
                // A head omitted during the original full-mask load needs one
                // complete rebuild after the render mask has been corrected.
                // Never turn this into a repeated reset/poll loop.
                if (!state.requestedHeadReset) {
                    state.requestedHeadReset = true;
                    SKSE::log::info("Requesting missing head/hair rebuild for {:08X}", actor->GetFormID());
                    actor->DoReset3D(false);
                }
                return;
            }
            SetVisibility(state, face, false);
            // Some guard helmets hide an ancestor of the FaceGen node rather
            // than only its geometry. Restore that path through the head bone.
            for (auto* parent = face->parent; parent && parent != actor->Get3D(false); parent = parent->parent) {
                SetVisibility(state, parent, false);
                const std::string_view name = parent->name.c_str() ? parent->name.c_str() : "";
                if (name == "NPC Head [Head]") break;
            }
            // The FaceGen head can still carry a disabled dismember partition
            // after the ordinary head/hair mask has been corrected (Miraak).
            RE::BSVisit::TraverseScenegraphGeometries(face, [&](RE::BSGeometry* geom) {
                auto* skin = geom->GetGeometryRuntimeData().skinInstance.get();
                auto* dis = netimmerse_cast<RE::BSDismemberSkinInstance*>(skin);
                if (dis) {
                    const auto& data = dis->GetRuntimeData();
                    for (std::int32_t i = 0; data.partitions && i < data.numPartitions; ++i) {
                        const auto slot = data.partitions[i].slot;
                        if (HeadPartitionCoverage(slot) & mask) {
                            auto found = std::find_if(state.partitions.begin(), state.partitions.end(),
                                [&](const auto& c) { return c.skin.get() == dis && c.slot == slot; });
                            if (found != state.partitions.end()) found->epoch = state.epoch;
                            else if (!data.partitions[i].editorVisible) {
                                state.partitions.push_back({ RE::NiPointer<RE::BSDismemberSkinInstance>(dis),
                                    slot, false, state.epoch });
                            }
                            dis->UpdateDismemberPartion(slot, true);
                            SetVisibility(state, geom, false);
                            // Hairline and extra hair meshes can have their own
                            // culled wrapper even when the primary hair is visible.
                            for (auto* parent = geom->parent; parent && parent != face; parent = parent->parent)
                                SetVisibility(state, parent, false);
                        }
                    }
                }
                return RE::BSVisit::BSVisitControl::kContinue;
            });
            if (mask & (Slot(30) | Slot(31) | Slot(41) | Slot(42) | Slot(43) | Slot(44))) {
                for (unsigned type : { 0u, 1u, 2u, 3u, 4u, 5u, 6u }) {
                    SetVisibility(state, actor->GetHeadPartObject(
                        static_cast<RE::BGSHeadPart::HeadPartType>(type)), false);
                }
            }
            if (mask & Slot(31)) {
                SetVisibility(state, actor->GetHeadPartObject(RE::BGSHeadPart::HeadPartType::kHair), false);
            }
        }
        void SweepActor(RE::Actor* actor, ActorState& state)
        {
            ++state.epoch;
            const auto wasRepairingHead = state.headRepairActive;
            if (auto* root = actor->Get3D(false)) {
                const auto categories = getCategories();
                auto* rightHand = actor->GetEquippedObject(false);
                auto* leftHand = actor->GetEquippedObject(true);
                RE::BSVisit::TraverseScenegraphObjects(root, [&](RE::NiAVObject* node) {
                    const std::string_view name = node->name.c_str() ? node->name.c_str() : "";
                    const auto display = ParseDisplayNode(name);
                    if (display.recognized && !NativeWeaponSubtree(actor, node)) {
                        if (auto* form = RE::TESForm::LookupByID(display.formID)) {
                            // Some custom display profiles use an IED object
                            // for a currently equipped weapon itself. Keep it
                            // even if its native biped clone is unavailable.
                            const bool equippedHandObject =
                                form == rightHand || form == leftHand;
                            const bool protectedHandObject = equippedHandObject &&
                                (form->IsWeapon() || form->GetFormType() == RE::FormType::Light ||
                                 (form->As<RE::TESObjectARMO>() && form->As<RE::TESObjectARMO>()->IsShield()));
                            if (!protectedHandObject && (categories & Bit(classifyForm(form)))) {
                                // IED owns the attachment/root visibility flags
                                // and may re-enable them on every evaluation.
                                // Suppress only this display's mesh leaves:
                                // parent visibility updates cannot unhide them.
                                // Never fall back to a provider-owned wrapper.
                                RE::BSVisit::TraverseScenegraphGeometries(node,
                                    [&](RE::BSGeometry* geometry) {
                                        SetVisibility(state, geometry, true);
                                        return RE::BSVisit::BSVisitControl::kContinue;
                                    });
                            }
                        }
                    }
                    return RE::BSVisit::BSVisitControl::kContinue;
                });
                RepairHead(actor, state);
                Appearance::NaturalBody(actor, hideWorn);
            }
            // Replaced 3D must not accumulate references until the next toggle.
            for (auto it = state.changes.begin(); it != state.changes.end();) {
                if (it->second.epoch != state.epoch) {
                    it->second.node->SetAppCulled(it->second.original);
                    it = state.changes.erase(it);
                } else ++it;
            }
            for (auto it = state.partitions.begin(); it != state.partitions.end();) {
                if (it->epoch != state.epoch) {
                    it->skin->UpdateDismemberPartion(it->slot, it->original);
                    it = state.partitions.erase(it);
                } else ++it;
            }
            // Removing a mask while hidden can reuse the same face node. Its
            // old "masked" visibility is no longer authoritative; let the
            // engine recompute the current outfit once after releasing it.
            if (wasRepairingHead && !state.headRepairActive && actor->Is3DLoaded() &&
                !Appearance::HasDeathVisual(actor)) {
                actor->DoReset3D(false);
            }
        }
        class Events final : public RE::BSTEventSink<RE::TESObjectLoadedEvent>,
                             public RE::BSTEventSink<RE::MenuOpenCloseEvent>
        {
            RE::BSEventNotifyControl ProcessEvent(const RE::TESObjectLoadedEvent* event,
                RE::BSTEventSource<RE::TESObjectLoadedEvent>*) override
            {
                if (!event || !isEnabled()) return RE::BSEventNotifyControl::kContinue;
                const auto id = event->formID;
                const auto loaded = event->loaded;
                SKSE::GetTaskInterface()->AddTask([id, loaded] {
                    if (!loaded) {
                        if (auto it = states.find(id); it != states.end()) {
                            Restore(it->second);
                            states.erase(it);
                        }
                    } else if (isEnabled()) {
                        Track(RE::TESForm::LookupByID<RE::Actor>(id));
                    }
                });
                return RE::BSEventNotifyControl::kContinue;
            }
            RE::BSEventNotifyControl ProcessEvent(const RE::MenuOpenCloseEvent* event,
                RE::BSTEventSource<RE::MenuOpenCloseEvent>*) override
            {
                if (event && !event->opening && event->menuName == RE::JournalMenu::MENU_NAME) {
                    SKSE::GetTaskInterface()->AddTask([] { reload(); });
                }
                return RE::BSEventNotifyControl::kContinue;
            }
        };
    }
    void Track(RE::Actor* actor)
    {
        if (actor && isEnabled()) states.try_emplace(actor->GetFormID(), ActorState{ .handle = actor->GetHandle() });
    }
    void Reset()
    {
        ORefit::RestoreAll();
        for (auto& [id, state] : states) Restore(state);
        states.clear();
    }
    void Sweep()
    {
        if (!isEnabled()) return;
        // MCM Helper writes its settings file while the Journal is still open.
        // Reload on the game thread before every bounded sweep so checkbox and
        // interval changes take effect immediately, without waiting for close.
        if (reload) reload();
        for (auto it = states.begin(); it != states.end();) {
            auto actor = it->second.handle.get();
            if (!actor || !actor->Is3DLoaded()) {
                Restore(it->second);
                it = states.erase(it);
            } else {
                SweepActor(actor.get(), it->second);
                ++it;
            }
        }
    }
    void Install(bool (*enabled)(), std::uint32_t (*categories)(),
        bool (*hideArmor)(RE::TESObjectARMO*, RE::Actor*), Category (*classify)(RE::TESForm*),
        void (*reloadSettings)(), std::uint32_t (*intervalMS)())
    {
        isEnabled = enabled; getCategories = categories; hideWorn = hideArmor;
        classifyForm = classify; reload = reloadSettings; getInterval = intervalMS;
        static Events events;
        RE::ScriptEventSourceHolder::GetSingleton()->AddEventSink<RE::TESObjectLoadedEvent>(&events);
        RE::UI::GetSingleton()->AddEventSink<RE::MenuOpenCloseEvent>(&events);
        // Third-party displays are created outside the worn-armour pass. A
        // bounded, coalesced timer catches those asynchronous attachments.
        // All scene/inventory operations still run on the game's task thread.
        worker = std::jthread([](std::stop_token stop) {
            auto last = std::chrono::steady_clock::now();
            while (!stop.stop_requested()) {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
                const auto now = std::chrono::steady_clock::now();
                if (!isEnabled() || now - last < std::chrono::milliseconds(getInterval())) continue;
                last = now;
                if (!pending.exchange(true)) {
                    SKSE::GetTaskInterface()->AddTask([] {
                        pending.store(false);
                        Sweep();
                    });
                }
            }
        });
    }
}
