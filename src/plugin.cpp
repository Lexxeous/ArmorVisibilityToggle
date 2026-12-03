#include "PCH.h"
#include "CategoryPolicy.h"
#include "SceneVisibility.h"
#include "Appearance.h"
#include "ORefit.h"

#include <Windows.h>
#include <atomic>
#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstring>
#include <filesystem>
#include <vector>

namespace
{
    using Result = RE::BSContainer::ForEachResult;
    using Visitor = RE::InventoryChanges::IItemChangeVisitor;
    using VisitFunction = Result (*)(Visitor*, RE::InventoryEntryData*);
    using MaskFunction = std::uint32_t (*)(RE::InventoryChanges*);
    constexpr std::uint32_t kSerializationID = 0x41565432; // AVT2
    constexpr std::uint32_t kStateRecord = 0x53544154;     // STAT
    std::atomic_bool g_hidden{ false }, g_ready{ false };
    std::atomic_uint64_t g_generation{ 0 }, g_hiddenVisits{ 0 };
    std::atomic_uint32_t g_categoryMask{ AVT::kDefaultCategories };
    std::atomic_uint32_t g_intervalMS{ 500 };
    std::atomic_uint32_t g_hotkey{ 0x44 }; // F10 (DirectInput)
    std::uint32_t g_preserveSlots = AVT::kDefaultPreserveSlots;
    RE::BGSKeyword* g_jewelry = nullptr;
    VisitFunction g_originalVisit = nullptr;
    MaskFunction g_originalMask = nullptr;

    std::string LowerName(RE::TESForm* form)
    {
        std::string name = form && form->GetName() ? form->GetName() : "";
        std::transform(name.begin(), name.end(), name.begin(),
            [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return name;
    }
    AVT::Category ClassifyForm(RE::TESForm* form)
    {
        const auto name = LowerName(form);
        if (auto* armor = form ? form->As<RE::TESObjectARMO>() : nullptr) {
            if (armor->IsShield()) return AVT::Category::StowedWeapons;
            return AVT::ArmourCategory(name, static_cast<std::uint32_t>(armor->GetSlotMask()),
                g_jewelry && armor->HasKeyword(g_jewelry),
                armor->IsHeavyArmor() || armor->IsLightArmor(), g_preserveSlots);
        }
        if (AVT::ToolName(name)) return AVT::Category::Tools;
        if (form && (form->IsWeapon() || form->IsAmmo())) return AVT::Category::StowedWeapons;
        if (form && form->GetFormType() == RE::FormType::Light) return AVT::Category::Tools;
        return AVT::Category::BeltItems;
    }
    bool HideArmor(RE::TESObjectARMO* armor, RE::Actor* actor)
    {
        // A genuinely equipped shield stays visible. Its IED stowed duplicate
        // belongs to the StowedWeapons category in the scene adapter instead.
        if (g_categoryMask.load() == 0 || !armor || !actor || armor == actor->GetSkin() || armor->IsShield() ||
            AVT::Appearance::DeathVisual(armor, actor) ||
            static_cast<std::uint32_t>(armor->GetSlotMask()) == 0) return false;
        return (g_categoryMask.load() & AVT::Bit(ClassifyForm(armor))) != 0;
    }
    std::uint32_t VisualCoverage(RE::TESObjectARMO* armor)
    {
        auto mask = static_cast<std::uint32_t>(armor->GetSlotMask());
        for (auto* addon : armor->armorAddons) {
            if (addon) mask |= static_cast<std::uint32_t>(addon->GetSlotMask());
        }
        return mask;
    }

    // ENGINE worn-rendering visitor, not an arbitrary inventory visitor.
    // Its original object/vtable identity is retained for other mods.
    // Layout on the allowed runtimes: +08 TESNPC*, +10 Actor*, +18 biped holder.
    Result RenderVisit(Visitor* visitor, RE::InventoryEntryData* entry)
    {
        if (!g_ready.load(std::memory_order_acquire) || !g_hidden.load() ||
            !entry || !entry->object) {
            return g_originalVisit(visitor, entry);
        }
        auto* bytes = reinterpret_cast<std::byte*>(visitor);
        auto* actor = *reinterpret_cast<RE::Actor**>(bytes + 0x10);
        auto* biped = *reinterpret_cast<RE::BipedAnim**>(bytes + 0x18);
        auto* armor = entry->object->As<RE::TESObjectARMO>();
        if (!actor || !biped || !actor->GetSkin() || !HideArmor(armor, actor)) {
            return g_originalVisit(visitor, entry);
        }
        // The rebuild stages naked skin BEFORE visiting worn gear. Skip the
        // item's visual staging; retain the skin's addon, model and texture.
        // Keep .item honest for armor XP / conflict readers of the biped.
        // Inventory, ExtraData, actual slots and magic effects are untouched.
        const auto mask = static_cast<std::uint32_t>(armor->GetSlotMask());
        for (unsigned bit = 0; bit < 32; ++bit) {
            if (mask & (std::uint32_t{ 1 } << bit)) {
                auto*& item = biped->objects[bit].item;
                // Object 9 is shared with an off-hand weapon; malformed armor
                // slot declarations must never replace a weapon's identity.
                if (!item || item->IsArmor()) item = armor;
            }
        }
        ++g_hiddenVisits;
        return Result::kContinue;
    }

    // Only the head/hair RENDER caller is patched. Gameplay callers still see
    // the true worn mask, including all full-set equipment conditions.
    std::uint32_t RenderedWornMask(RE::InventoryChanges* changes)
    {
        const auto worn = g_originalMask(changes);
        if (!g_ready.load(std::memory_order_acquire) || !g_hidden.load() ||
            !changes || !changes->owner) return worn;
        auto* actor = changes->owner->As<RE::Actor>();
        if (!actor || !actor->GetSkin() || !changes->entryList) return worn;
        std::uint32_t hidden = 0, kept = 0;
        for (auto* entry : *changes->entryList) {
            if (!entry || !entry->object || !entry->IsWorn()) continue;
            if (auto* armor = entry->object->As<RE::TESObjectARMO>()) {
                if (HideArmor(armor, actor)) hidden |= AVT::HeadCoverage(VisualCoverage(armor));
                else kept |= VisualCoverage(armor);
            }
        }
        return AVT::RenderedMask(worn, hidden, kept);
    }

    // MAIN THREAD ONLY. Rebuild visuals without generating equip/unequip events.
    void RefreshActor(RE::Actor* actor)
    {
        if (!actor || !actor->Is3DLoaded()) return;
        AVT::Scene::Track(actor);
        if (g_hidden.load() && (g_categoryMask.load() & AVT::Bit(AVT::Category::Armour)) &&
            !AVT::Appearance::HasDeathVisual(actor)) {
            AVT::Appearance::NaturalBody(actor, HideArmor);
            // Recreate the naked body/skeleton rather than reusing the outfit's
            // cached body geometry and bone transforms. Only on state changes.
            actor->DoReset3D(false);
            return;
        }
        auto* process = actor->GetActorRuntimeData().currentProcess;
        if (!process || !process->middleHigh) {
            actor->DoReset3D(false);
            return;
        }
        using Flag = void (*)(RE::AIProcess*, std::uint8_t);
        using Update = void (*)(RE::AIProcess*, RE::Actor*);
        static REL::Relocation<Flag> flag{ REL::RelocationID(38867, 39907) };
        static REL::Relocation<Update> update{ REL::RelocationID(38404, 39395) };
        flag(process, 1);
        update(process, actor);
        // UpdateEquipment queues player weapon attaches. Drain its normal
        // queue so toggling does not leave a weapon missing until next update.
        if (actor == RE::PlayerCharacter::GetSingleton()) {
            using Flush = void (*)(RE::PlayerCharacter*);
            static REL::Relocation<Flush> flush{ REL::RelocationID(39367, 40439) };
            flush(RE::PlayerCharacter::GetSingleton());
        }
    }

    void RefreshLoadedActors()
    {
        // Snapshot handles before rebuilding: ForEachReference owns cell locks.
        // Enumerate only on toggle / load; newly loaded actors hit RenderVisit
        // naturally. No timer, continuous scanning or retained actor pointers.
        std::vector<RE::ActorHandle> actors;
        auto* player = RE::PlayerCharacter::GetSingleton();
        if (player && player->Is3DLoaded()) actors.push_back(player->GetHandle());
        if (auto* world = RE::TES::GetSingleton()) {
            world->ForEachReference([&](RE::TESObjectREFR* reference) {
                if (reference && reference != player) {
                    if (auto* actor = reference->As<RE::Actor>(); actor && actor->Is3DLoaded()) {
                        actors.push_back(actor->GetHandle());
                    }
                }
                return Result::kContinue;
            });
        }
        const auto generation = g_generation.load();
        for (auto handle : actors) {
            SKSE::GetTaskInterface()->AddTask([handle, generation]() mutable {
                if (generation != g_generation.load() || !g_ready.load()) return;
                if (auto actor = handle.get()) RefreshActor(actor.get());
            });
        }
        SKSE::GetTaskInterface()->AddTask(AVT::Scene::Sweep);
        SKSE::log::info("Queued visual refresh for {} loaded actors; hidden={}",
            actors.size(), g_hidden.load());
    }

    bool InstallHooks()
    {
        // Address Library resolves starts, not machine-code call offsets.
        // Never guess at visitor layouts or instruction offsets on other builds.
        const auto version = REL::Module::get().version();
        if (REL::Module::IsVR() || (version != REL::Version{ 1, 5, 97, 0 } &&
            version != REL::Version{ 1, 6, 1170, 0 })) {
            SKSE::log::critical("Unsupported runtime {}; allowed: SE 1.5.97 / Steam AE 1.6.1170",
                version.string());
            return false;
        }
        REL::Relocation<std::uintptr_t> table{ REL::RelocationID(241890, 195851) };
        REL::Relocation<std::uintptr_t> site{
            REL::RelocationID(24220, 24724), REL::Relocate(0x7C, 0x80) };
        REL::Relocation<std::uintptr_t> target{ REL::RelocationID(15806, 16044) };
        // Validate BOTH patches before writing either. Reject incompatible
        // owners instead of chaining through an unknown visitor ABI.
        const auto* call = reinterpret_cast<const std::uint8_t*>(site.address());
        std::int32_t displacement = 0;
        std::memcpy(&displacement, call + 1, sizeof(displacement));
        if (call[0] != 0xE8 || site.address() + 5 + displacement != target.address()) {
            SKSE::log::critical("Head/hair call-site mismatch or another visual mod owns it. No hooks installed.");
            return false;
        }
        const auto visit = *reinterpret_cast<const std::uintptr_t*>(table.address() + 8);
        const auto code = REL::Module::get().segment(REL::Segment::textx);
        if (visit < code.address() || visit >= code.address() + code.size()) {
            SKSE::log::critical("Worn rendering visitor already hooked or invalid. No hooks installed.");
            return false;
        }
        SKSE::AllocTrampoline(32);
        g_originalMask = reinterpret_cast<MaskFunction>(
            SKSE::GetTrampoline().write_call<5>(site.address(), RenderedWornMask));
        g_originalVisit = reinterpret_cast<VisitFunction>(table.write_vfunc(1, RenderVisit));
        SKSE::log::info("Installed render visitor and head/hair shim for {}", version.string());
        return true;
    }

    void ReadConfig()
    {
        const auto path = std::filesystem::absolute(
            "Data/SKSE/Plugins/ArmorVisibilityToggle.ini").wstring();
        const auto key = GetPrivateProfileIntW(L"General", L"ToggleKey", 0x44, path.c_str());
        if (key > 0 && key <= 255) g_hotkey = key;
        g_preserveSlots = GetPrivateProfileIntW(L"General", L"PreserveSlots",
            AVT::kDefaultPreserveSlots, path.c_str());
        SKSE::log::info("Config: hotkey={}, preserveSlots={:08X}", g_hotkey.load(), g_preserveSlots);
    }

    void ReloadMCMSettings()
    {
        const auto defaults = std::filesystem::absolute(
            "Data/MCM/Config/ArmorVisibilityToggle/settings.ini").wstring();
        const auto user = std::filesystem::absolute(
            "Data/MCM/Settings/ArmorVisibilityToggle.ini").wstring();
        const auto read = [&](const wchar_t* key, unsigned fallback) {
            const auto base = GetPrivateProfileIntW(L"General", key, fallback, defaults.c_str());
            return GetPrivateProfileIntW(L"General", key, base, user.c_str());
        };
        std::uint32_t mask = 0;
        constexpr const wchar_t* keys[] = { L"bArmour", L"bAccessories", L"bTools",
            L"bStowedWeapons", L"bBeltItems" };
        for (unsigned i = 0; i < 5; ++i) {
            if (read(keys[i], i == 1 ? 0 : 1)) mask |= 1u << i;
        }
        const auto key = read(L"iToggleKey", g_hotkey.load());
        if (key == 0 || key == 0xFFFFFFFFu) g_hotkey = 0;
        else if (key <= 255) g_hotkey = key;
        else SKSE::log::warn("MCM toggle binding must be a keyboard scan code (1-255)");
        g_intervalMS.store(std::clamp(read(L"iDisplayIntervalMS", 500), 100u, 2000u));
        const auto previous = g_categoryMask.exchange(mask);
        SKSE::log::info("MCM settings: categories={:02X}, hotkey={}, scene interval={}ms",
            mask, g_hotkey.load(), g_intervalMS.load());
        if (previous != mask && g_hidden.load()) {
            ++g_generation;
            AVT::Scene::Reset();
            RefreshLoadedActors();
        }
    }

    class InputHandler final : public RE::BSTEventSink<RE::InputEvent*>
    {
    public:
        RE::BSEventNotifyControl ProcessEvent(RE::InputEvent* const* events,
            RE::BSTEventSource<RE::InputEvent*>*) override
        {
            if (!events || !g_ready.load()) return RE::BSEventNotifyControl::kContinue;
            for (auto* event = *events; event; event = event->next) {
                if (event->GetEventType() != RE::INPUT_EVENT_TYPE::kButton ||
                    event->GetDevice() != RE::INPUT_DEVICE::kKeyboard) continue;
                auto* button = event->AsButtonEvent();
                if (button && button->IsDown() && button->GetIDCode() == g_hotkey.load()) {
                    SKSE::GetTaskInterface()->AddTask([] {
                        auto* ui = RE::UI::GetSingleton();
                        auto* player = RE::PlayerCharacter::GetSingleton();
                        if (!g_ready.load() || !player || !player->Is3DLoaded() ||
                            (ui && (ui->GameIsPaused() || ui->IsMenuOpen(RE::Console::MENU_NAME)))) return;
                        g_hidden.store(!g_hidden.load());
                        AVT::Scene::Reset();
                        ++g_generation;
                        RefreshLoadedActors();
                        RE::DebugNotification(g_hidden.load() ?
                            "Armor Visibility Toggle: everyone hidden" :
                            "Armor Visibility Toggle: everyone visible");
                        SKSE::log::info("Toggle: hidden={}, suppressed render visits={}",
                            g_hidden.load(), g_hiddenVisits.load());
                    });
                    break;
                }
            }
            return RE::BSEventNotifyControl::kContinue;
        }
    };

    void Save(SKSE::SerializationInterface* serialization)
    {
        const std::uint8_t hidden = g_hidden.load() ? 1 : 0;
        if (!serialization->WriteRecord(kStateRecord, 1, &hidden, 1)) {
            SKSE::log::error("Could not save visibility state");
        }
    }
    void Load(SKSE::SerializationInterface* serialization)
    {
        g_hidden.store(false);
        std::uint32_t type, version, length;
        while (serialization->GetNextRecordInfo(type, version, length)) {
            if (type == kStateRecord && version == 1 && length == 1) {
                std::uint8_t hidden = 0;
                if (serialization->ReadRecordData(&hidden, 1) == 1 && hidden <= 1) {
                    g_hidden.store(hidden != 0);
                }
            }
        }
    }
    void Revert(SKSE::SerializationInterface*)
    {
        g_hidden.store(false);
        AVT::ORefit::Forget();
        AVT::Scene::Reset();
        ++g_generation;
    }
    void MessageHandler(SKSE::MessagingInterface::Message* message)
    {
        switch (message->type) {
        case SKSE::MessagingInterface::kPostPostLoad:
            AVT::ORefit::Connect();
            break;
        case SKSE::MessagingInterface::kDataLoaded:
        {
            AVT::Appearance::Connect();
            AVT::ORefit::LoadRules();
            g_jewelry = RE::TESForm::LookupByEditorID<RE::BGSKeyword>("ArmorJewelry");
            if (!GetModuleHandleW(L"MCMHelper.dll")) {
                SKSE::log::warn("MCM Helper DLL is not loaded; the settings page requires SkyUI and MCM Helper");
            }
            ReloadMCMSettings();
            AVT::Scene::Install(
                [] { return g_ready.load() && g_hidden.load() && g_categoryMask.load() != 0; },
                [] { return g_categoryMask.load(); }, HideArmor, ClassifyForm, ReloadMCMSettings,
                [] { return g_intervalMS.load(); });
            static InputHandler input;
            if (auto* devices = RE::BSInputDeviceManager::GetSingleton()) devices->AddEventSink(&input);
            g_ready.store(true, std::memory_order_release);
            SKSE::log::info("v0.7.0 ready: global rendering-only toggle");
            break;
        }
        case SKSE::MessagingInterface::kPreLoadGame:
            AVT::ORefit::Forget();
            g_hidden.store(false);
            AVT::Scene::Reset();
            ++g_generation;
            break;
        case SKSE::MessagingInterface::kNewGame:
            Revert(nullptr);
            break;
        case SKSE::MessagingInterface::kPostLoadGame:
            // SKSE passes (void*)success, NOT a pointer to a bool.
            if (!message->data) Revert(nullptr);
            ReloadMCMSettings();
            // Initial skinning can precede SKSE state restoration.
            SKSE::GetTaskInterface()->AddTask(RefreshLoadedActors);
            break;
        default:
            break;
        }
    }
}

SKSEPluginLoad(const SKSE::LoadInterface* skse)
{
    SKSE::Init(skse);
    if (auto folder = SKSE::log::log_directory()) {
        auto sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(
            (*folder / "ArmorVisibilityToggle.log").string(), true);
        auto logger = std::make_shared<spdlog::logger>("AVT", std::move(sink));
        spdlog::set_default_logger(std::move(logger));
        spdlog::set_level(spdlog::level::info);
        spdlog::flush_on(spdlog::level::info);
    }
    SKSE::log::info("ArmorVisibilityToggle v0.7.0 loading");
    auto* messages = SKSE::GetMessagingInterface();
    auto* serialization = SKSE::GetSerializationInterface();
    if (!messages || !serialization || !SKSE::GetTaskInterface()) return false;
    ReadConfig();
    if (!messages->RegisterListener("SKSE", MessageHandler)) return false;
    serialization->SetUniqueID(kSerializationID);
    serialization->SetSaveCallback(Save);
    serialization->SetLoadCallback(Load);
    serialization->SetRevertCallback(Revert);
    return InstallHooks();
}
