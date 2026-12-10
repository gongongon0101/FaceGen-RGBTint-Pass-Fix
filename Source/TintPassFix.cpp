#include <RE/Skyrim.h>
#include <SKSE/SKSE.h>
#include <Windows.h>
#include <spdlog/sinks/rotating_file_sink.h>
#include <algorithm>
#include <atomic>
#include <array>
#include <cstddef>
#include <limits>

using namespace REL::literals;

// SE/AE releases with SKSE and Address Library support. VR/LE are excluded.
// The shader structs used here are not among the structures changed in AE 1.6.629.
// Use PluginVersionData so unused compatibleVersions entries are zero-initialized.
SKSE_PLUGIN_VERSION = [] {
    SKSE::PluginVersionData version;
    version.PluginVersion("0.3.2.0"_v);
    version.PluginName("FaceGenTintPassFix");
    version.AuthorName("houseCARL");
    version.UsesNoStructs();  // No dependence on structures changed at 1.6.629.
    version.UsesAddressLibrary(); // Includes Address Library v5 capability from this NG snapshot.
    return version;
}();

bool supportedRuntime(const SKSE::QueryInterface* skse)
{
    if (!skse || skse->IsEditor()) {
        return false;
    }
    // Keep unknown future runtimes closed until their ABI has been reviewed.
    constexpr std::array runtimes{
        "1.5.3.0"_v, "1.5.16.0"_v, "1.5.23.0"_v, "1.5.39.0"_v,
        "1.5.50.0"_v, "1.5.53.0"_v, "1.5.62.0"_v, "1.5.73.0"_v,
        "1.5.80.0"_v, "1.5.97.0"_v,
        "1.6.317.0"_v, "1.6.318.0"_v, "1.6.323.0"_v, "1.6.342.0"_v,
        "1.6.353.0"_v, "1.6.629.0"_v, "1.6.640.0"_v, "1.6.659.0"_v,
        "1.6.1130.0"_v, "1.6.1170.0"_v, "1.6.1179.0"_v,
        "1.7.99.0"_v, "1.7.104.0"_v
    };
    return std::ranges::find(runtimes, skse->RuntimeVersion()) != runtimes.end();
}

SKSE_PLUGIN_QUERY(const SKSE::QueryInterface* skse, SKSE::PluginInfo* info)
{
    if (!info) {
        return false;
    }
    info->infoVersion = SKSE::PluginInfo::kVersion;
    info->name = "FaceGenTintPassFix";
    info->version = "0.3.2.0"_v.pack();
    return supportedRuntime(skse);
}

#if !defined(ENABLE_SKYRIM_SE) || !defined(ENABLE_SKYRIM_AE) || defined(ENABLE_SKYRIM_VR)
#error This build requires CommonLibSSE-NG with SE and AE enabled, and VR disabled.
#endif

// Fail the build if the library's flat-runtime layout changes under this port.


static_assert(offsetof(RE::BSShaderProperty, material) == 0x78);

static_assert(offsetof(RE::BSRenderPass, passEnum) == 0x18);
static_assert(offsetof(RE::BSRenderPass, next) == 0x28);

namespace Fix {
constexpr unsigned featureOf(std::uint32_t t) { return ((t - 0x4800002Du) >> 24) & 0x3F; }
static_assert(featureOf(0x4C4046CB) == 4);
static_assert(featureOf(0x4D4046CB) == 5);

std::shared_ptr<spdlog::logger> log;
std::atomic<bool> active{ false };
std::atomic<std::uint64_t> sequence{ 0 };

struct Technique {
    RE::BSShader* shader{};
    std::uint32_t id{};
    bool valid{};
};
thread_local Technique technique;

template <class... A>
void record(fmt::format_string<A...> f, A&&... a) noexcept
{
    try {
        log->info("seq={} {}", ++sequence, fmt::format(f, std::forward<A>(a)...));
        log->flush();
    } catch (...) {
    }
}

void retarget(RE::BSShaderProperty::RenderPassArray* array, unsigned materialFeature)
{
    if (!array || materialFeature != 5) {
        return;
    }
    unsigned rewritten = 0;
    for (auto* pass = array->head; pass; pass = pass->next) {
        if (featureOf(pass->passEnum) == 4) {
            pass->passEnum += 0x01000000u;
            ++rewritten;
        }
    }
    if (rewritten) {
        record("PASS_RETARGET count={} materialFeature=5", rewritten);
    }
}

using TechniqueFn = bool (*)(RE::BSShader*, std::uint32_t);
using RestoreFn = void (*)(RE::BSShader*, std::uint32_t);
using MaterialFn = void (*)(RE::BSShader*, const RE::BSShaderMaterial*);
using PassFn = RE::BSShaderProperty::RenderPassArray* (*)(RE::BSLightingShaderProperty*, RE::BSGeometry*, std::uint32_t, RE::BSShaderAccumulator*);
TechniqueFn originalTechnique{};
RestoreFn originalRestore{};
MaterialFn originalMaterial{};
PassFn originalPass{};

bool setupTechnique(RE::BSShader* s, std::uint32_t t)
{
    technique = { s, t, false };
    bool result = originalTechnique(s, t);
    technique = { s, t, result };
    return result;
}

void restoreTechnique(RE::BSShader* s, std::uint32_t t)
{
    originalRestore(s, t);
    if (technique.shader == s) {
        technique.valid = false;
    }
}

void setupMaterial(RE::BSShader* s, const RE::BSShaderMaterial* m)
{
    if (s && m && technique.valid && technique.shader == s) {
        const auto techFeature = featureOf(technique.id);
        const auto matFeature = static_cast<unsigned>(m->GetFeature());
        if (techFeature == 4 && matFeature == 5) {
            const auto rgb = technique.id + 0x01000000u;
            originalRestore(s, technique.id);
            const bool ok = originalTechnique(s, rgb);
            technique = { s, rgb, ok };
            record("TECHNIQUE_REPAIR from={:08X} to={:08X} setupOk={} material={:X}",
                rgb - 0x01000000u, rgb, ok, reinterpret_cast<std::uintptr_t>(m));
        }
    }
    originalMaterial(s, m);
}

RE::BSShaderProperty::RenderPassArray* getPasses(RE::BSLightingShaderProperty* p, RE::BSGeometry* g, std::uint32_t mode, RE::BSShaderAccumulator* accumulator)
{
    auto* result = originalPass(p, g, mode, accumulator);
    if (result && p && p->material) {
        retarget(result, static_cast<unsigned>(p->material->GetFeature()));
    }
    return result;
}

bool replace(void** slot, void* expected, void* replacement)
{
    DWORD old{};
    if (!VirtualProtect(slot, sizeof(void*), PAGE_READWRITE, &old)) {
        return false;
    }
    bool ok = InterlockedCompareExchangePointer(slot, replacement, expected) == expected;
    DWORD ignored{};
    VirtualProtect(slot, sizeof(void*), old, &ignored);
    return ok;
}

bool executable(std::uintptr_t address)
{
    MEMORY_BASIC_INFORMATION info{};
    if (!VirtualQuery(reinterpret_cast<void*>(address), &info, sizeof(info))) {
        return false;
    }
    return info.State == MEM_COMMIT && (info.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY));
}

// RaceMenu b7 has six zero-RVA material overrides plus a deleting destructor
// that indirectly calls through the PE header. Repair this exact build only.
void repairRaceMenuB7()
{
    const auto runtime = REL::Module::get().version();
    if (runtime != "1.7.99.0"_v && runtime != "1.7.104.0"_v) {
        record("RACEMENU_B7_SKIP runtime outside targeted 1.7 releases");
        return;
    }
    const auto module = GetModuleHandleW(L"skee64.dll");
    if (!module) {
        record("RACEMENU_B7_SKIP skee64.dll not loaded");
        return;
    }
    const auto base = reinterpret_cast<std::uintptr_t>(module);
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew <= 0 || dos->e_lfanew > 0x1000) {
        record("RACEMENU_B7_SKIP invalid DOS header");
        return;
    }
    const auto* pe = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
    if (pe->Signature != IMAGE_NT_SIGNATURE || pe->FileHeader.Machine != IMAGE_FILE_MACHINE_AMD64 ||
        pe->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC ||
        pe->FileHeader.TimeDateStamp != 0x6AE156A2 || pe->OptionalHeader.SizeOfImage != 0x7DC000) {
        record("RACEMENU_B7_SKIP build fingerprint differs");
        return;
    }
    constexpr std::array<std::uintptr_t, 14> expected{
        0x2AE5E0, 0, 0, 0x3BD770, 0, 0x3BD7F0, 0,
        0x3BD830, 0x3BD840, 0x3BD890, 0x3BD8C0, 0x3BD930, 0, 0
    };
    auto** table = reinterpret_cast<void**>(base + 0x654D50);
    for (std::size_t i = 0; i < expected.size(); ++i) {
        if (reinterpret_cast<std::uintptr_t>(table[i]) != base + expected[i]) {
            record("RACEMENU_B7_SKIP vtable fingerprint differs slot={:X}", i);
            return;
        }
    }
    static REL::Relocation<std::uintptr_t> nativeTable{
        RE::BSLightingShaderMaterialFacegenTint::VTABLE[0]
    };
    auto** native = reinterpret_cast<void**>(nativeTable.address());
    constexpr std::array<std::size_t, 7> indices{ 0, 1, 2, 4, 6, 0xC, 0xD };
    std::array<void*, 7> targets{};
    const auto game = reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
    const auto* gameDos = reinterpret_cast<const IMAGE_DOS_HEADER*>(game);
    const auto* gamePE = reinterpret_cast<const IMAGE_NT_HEADERS64*>(game + gameDos->e_lfanew);
    const auto gameEnd = game + gamePE->OptionalHeader.SizeOfImage;
    MEMORY_BASIC_INFORMATION tableMemory{};
    const auto tableAddress = nativeTable.address();
    if (tableAddress < game || tableAddress > gameEnd - 14 * sizeof(void*) ||
        !VirtualQuery(native, &tableMemory, sizeof(tableMemory)) ||
        tableMemory.State != MEM_COMMIT || (tableMemory.Protect & (PAGE_NOACCESS | PAGE_GUARD)) ||
        tableAddress + 14 * sizeof(void*) >
            reinterpret_cast<std::uintptr_t>(tableMemory.BaseAddress) + tableMemory.RegionSize) {
        record("RACEMENU_B7_INACTIVE native vtable invalid");
        return;
    }
    for (std::size_t i = 0; i < indices.size(); ++i) {
        targets[i] = native[indices[i]];
        const auto address = reinterpret_cast<std::uintptr_t>(targets[i]);
        if (address < game || address >= gameEnd || !executable(address)) {
            record("RACEMENU_B7_INACTIVE native target invalid slot={:X}", indices[i]);
            return;
        }
    }
    std::size_t installed = 0;
    for (; installed < indices.size(); ++installed) {
        if (!replace(table + indices[installed], reinterpret_cast<void*>(base + expected[indices[installed]]), targets[installed])) {
            break;
        }
    }
    if (installed != indices.size()) {
        while (installed) {
            --installed;
            const bool restored = replace(table + indices[installed], targets[installed], reinterpret_cast<void*>(base + expected[indices[installed]]));
            if (!restored) {
                record("RACEMENU_B7_ROLLBACK_FAILED slot={:X}", indices[installed]);
            }
        }
        record("RACEMENU_B7_INACTIVE install failed");
        return;
    }
    for (std::size_t i = 0; i < indices.size(); ++i) {
        record("RACEMENU_B7_SLOT slot={:X} gameRva={:X}", indices[i],
            reinterpret_cast<std::uintptr_t>(targets[i]) - game);
    }
    record("RACEMENU_B7_REPAIRED count=7 includes deleting destructor");
}

void install()
{
    static bool attempted = false;
    if (attempted) {
        return;
    }
    attempted = true;
    // CommonLib's VariantIDs select SE (305261/304424) or AE (255053/254668).
    // The four virtual slots and their signatures are shared by these flat runtimes.
    static REL::Relocation<std::uintptr_t> shaderTable{ RE::BSLightingShader::VTABLE[0] };
    static REL::Relocation<std::uintptr_t> propertyTable{ RE::BSLightingShaderProperty::VTABLE[0] };
    auto** shader = reinterpret_cast<void**>(shaderTable.address());
    auto** props = reinterpret_cast<void**>(propertyTable.address());
    std::array<void**, 4> slots{ shader + 2, shader + 3, shader + 4, props + 0x2A };
    std::array<void*, 4> before{ *slots[0], *slots[1], *slots[2], *slots[3] };
    std::array<void*, 4> after{ reinterpret_cast<void*>(&setupTechnique), reinterpret_cast<void*>(&restoreTechnique),
        reinterpret_cast<void*>(&setupMaterial), reinterpret_cast<void*>(&getPasses) };
    for (unsigned i = 0; i < 4; ++i) {
        record("HOOK_TARGET index={} rva={:X}", i,
            reinterpret_cast<std::uintptr_t>(before[i]) - reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr)));
        if (!executable(reinterpret_cast<std::uintptr_t>(before[i]))) {
            record("INACTIVE target not executable");
            return;
        }
    }
    // This SE-only ID is diagnostic, not the hook target. Never resolve it in AE's database.
    // Both runtimes chain to the current slot value, preserving earlier vtable wrappers.
    if (REL::Module::IsSE()) {
        static REL::Relocation<std::uintptr_t> expectedMaterial{ REL::ID(100563) };
        const auto materialAddr = reinterpret_cast<std::uintptr_t>(before[2]);
        if (materialAddr != expectedMaterial.address()) {
            record("WRAPPED SetupMaterial already detoured expected={:X} current={:X}", expectedMaterial.address(), materialAddr);
        }
    }
    originalTechnique = reinterpret_cast<TechniqueFn>(before[0]);
    originalRestore = reinterpret_cast<RestoreFn>(before[1]);
    originalMaterial = reinterpret_cast<MaterialFn>(before[2]);
    originalPass = reinterpret_cast<PassFn>(before[3]);
    unsigned installed = 0;
    for (; installed < 4; ++installed) {
        if (!replace(slots[installed], before[installed], after[installed])) {
            break;
        }
    }
    if (installed != 4) {
        while (installed) {
            --installed;
            replace(slots[installed], after[installed], before[installed]);
        }
        record("INACTIVE vtable install failed; rolled back");
        return;
    }
    active = true;
    record("ACTIVE runtime={} FaceGen technique/material mismatch repair", REL::Module::get().version().string());
}

void message(SKSE::MessagingInterface::Message* m)
{
    if (m && m->type == SKSE::MessagingInterface::kDataLoaded) {
        repairRaceMenuB7();
        install();
        record("DATA_LOADED active={}", active.load());
    }
}
}

SKSEPluginLoad(const SKSE::LoadInterface* skse)
{
    if (!supportedRuntime(skse)) {
        return false;
    }
    SKSE::Init(skse, { .log = false });
    auto dir = SKSE::log::log_directory();
    if (!dir) {
        return false;
    }
    auto filename = *dir / ("FaceGenTintPassFix-" + std::to_string(GetCurrentProcessId()) + ".log");
    try {
        auto sink = std::make_shared<spdlog::sinks::rotating_file_sink_mt>(filename.string(), 1024 * 1024, 2, true);
        Fix::log = std::make_shared<spdlog::logger>("fix", sink);
        Fix::log->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [thread %t] %v");
        Fix::record("START version=0.3.2 runtime={}", skse->RuntimeVersion().string());
        return SKSE::GetMessagingInterface()->RegisterListener(Fix::message);
    } catch (...) {
        return false;
    }
}






