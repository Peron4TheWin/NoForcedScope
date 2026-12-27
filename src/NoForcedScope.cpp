// NoForcedScope - standalone ViceHook plugin for GTA VI 1.0.2.1.
//
// Makes long-range scoped weapons (Black Eagle Import M306 TMR and other guns
// using the 250 / 400 scope feature) aim in third person by default, while
// the sights key (R3 / C) still toggles into the scope view.
//
// It flips the second toggle flag in the loaded CWeaponFeatureScopeData
// records (metadata loaded once by the game): the reflex sights have it set
// (1 = third-person default + toggle), the sniper-style scopes have it clear
// (0 = forced first person). Data-only patch, no code hooks.

#include <windows.h>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <cwchar>
#include <cstdarg>
#include <share.h>
#include "main.h"

static constexpr uint32_t kGameBuild = 1794606036u;
static constexpr uintptr_t kCatalogGlobal = 0x0A922FC0;  // global weapon catalog header
static constexpr uintptr_t kDbBaseGlobal = 0x0AB83EC0;   // global item DB base
static constexpr uint32_t kSpecKey = 0xCF339C0Du;        // Black Eagle Import M306 TMR spec
static constexpr uint32_t kReticuleHash = 0x94638209u;
static constexpr size_t kFeatureSize = 0x48;
static constexpr uint8_t kToggleFlagOffset = 0x29;

struct Target {
    uint32_t name;
    float studyRange;
    uint32_t postFx;
    const wchar_t* label;
};

static const Target kTargets[] = {
    {0x23A99E1Cu, 250.0f, 0x335EAA99u, L"250"},  // fitted on the import M306 TMR
    {0xD6AB8DD1u, 400.0f, 0x21DA0794u, L"400"},  // other long-range scope
};
static constexpr int kTargetCount = static_cast<int>(sizeof(kTargets) / sizeof(kTargets[0]));

static HMODULE g_self = nullptr;
static wchar_t g_dir[MAX_PATH] = {};
static wchar_t g_logPath[MAX_PATH] = {};
static FILE* g_log = nullptr;
static bool g_enabled = true;
static uintptr_t g_found[kTargetCount] = {};
static bool g_announced = false;

static void logf(const char* fmt, ...) {
    char msg[512];
    va_list ap;
    va_start(ap, fmt);
    _vsnprintf_s(msg, sizeof(msg), _TRUNCATE, fmt, ap);
    va_end(ap);
    logLine(msg);
    if (!g_log) return;
    SYSTEMTIME st;
    GetLocalTime(&st);
    std::fprintf(g_log, "[%02u:%02u:%02u.%03u] %s\n", st.wHour, st.wMinute, st.wSecond,
                 st.wMilliseconds, msg);
    std::fflush(g_log);
}

static void initPaths() {
    wchar_t path[MAX_PATH] = {};
    DWORD n = GetModuleFileNameW(g_self, path, MAX_PATH);
    if (!n || n >= MAX_PATH) return;
    wcscpy_s(g_dir, path);
    wchar_t* slash = wcsrchr(g_dir, L'\\');
    if (slash) *slash = 0;
    _snwprintf_s(g_logPath, MAX_PATH, _TRUNCATE, L"%s\\NoForcedScope.log", g_dir);
    g_log = _wfsopen(g_logPath, L"w", _SH_DENYNO);
    wchar_t ini[MAX_PATH] = {};
    _snwprintf_s(ini, MAX_PATH, _TRUNCATE, L"%s\\NoForcedScope.ini", g_dir);
    g_enabled = GetPrivateProfileIntW(L"NoForcedScope", L"Enabled", 1, ini) != 0;
}

static uint32_t rd32(const void* p) {
    uint32_t v;
    std::memcpy(&v, p, sizeof(v));
    return v;
}
static uint64_t rd64(const void* p) {
    uint64_t v;
    std::memcpy(&v, p, sizeof(v));
    return v;
}
static float rdf(const void* p) {
    float v;
    std::memcpy(&v, p, sizeof(v));
    return v;
}

static bool readableRange(const void* p, size_t len) {
    MEMORY_BASIC_INFORMATION mbi;
    if (!VirtualQuery(p, &mbi, sizeof(mbi))) return false;
    if (mbi.State != MEM_COMMIT) return false;
    const DWORD prot = mbi.Protect & 0xFF;
    const bool ok = prot == PAGE_READONLY || prot == PAGE_READWRITE || prot == PAGE_WRITECOPY ||
                    prot == PAGE_EXECUTE_READ || prot == PAGE_EXECUTE_READWRITE ||
                    prot == PAGE_EXECUTE_WRITECOPY;
    if (!ok) return false;
    const uintptr_t off = reinterpret_cast<uintptr_t>(p) - reinterpret_cast<uintptr_t>(mbi.BaseAddress);
    return off < mbi.RegionSize && len <= mbi.RegionSize - off;
}

static bool writableRange(const void* p, size_t len) {
    MEMORY_BASIC_INFORMATION mbi;
    if (!VirtualQuery(p, &mbi, sizeof(mbi))) return false;
    if (mbi.State != MEM_COMMIT) return false;
    const DWORD prot = mbi.Protect & 0xFF;
    const bool ok = prot == PAGE_READWRITE || prot == PAGE_WRITECOPY ||
                    prot == PAGE_EXECUTE_READWRITE || prot == PAGE_EXECUTE_WRITECOPY;
    if (!ok) return false;
    const uintptr_t off = reinterpret_cast<uintptr_t>(p) - reinterpret_cast<uintptr_t>(mbi.BaseAddress);
    return off < mbi.RegionSize && len <= mbi.RegionSize - off;
}

static uintptr_t findM306Spec(uintptr_t base) {
    if (!readableRange(reinterpret_cast<void*>(base + kDbBaseGlobal), 8) ||
        !readableRange(reinterpret_cast<void*>(base + kCatalogGlobal), 8))
        return 0;
    const uintptr_t db = static_cast<uintptr_t>(rd64(reinterpret_cast<void*>(base + kDbBaseGlobal)));
    const uintptr_t catalog = static_cast<uintptr_t>(rd64(reinterpret_cast<void*>(base + kCatalogGlobal)));
    if (db < 0x10000 || catalog < 0x10000) return 0;
    if (!readableRange(reinterpret_cast<void*>(catalog + 0x14), 0x0C)) return 0;
    const uint32_t count = rd32(reinterpret_cast<void*>(catalog + 0x14));
    const uintptr_t offsets = static_cast<uintptr_t>(rd64(reinterpret_cast<void*>(catalog + 0x18)));
    if (count == 0 || count > 100000u || offsets < 0x10000) return 0;
    if (!readableRange(reinterpret_cast<void*>(offsets), static_cast<size_t>(count) * 4)) return 0;
    for (uint32_t i = 0; i < count; ++i) {
        const uint32_t off = rd32(reinterpret_cast<void*>(offsets + static_cast<size_t>(i) * 4));
        const uintptr_t entry = db + off;
        if (!readableRange(reinterpret_cast<void*>(entry), 0x30)) continue;
        if (rd32(reinterpret_cast<void*>(entry + 0x20)) != kSpecKey) continue;
        const uintptr_t info = static_cast<uintptr_t>(rd64(reinterpret_cast<void*>(entry + 0x28)));
        if (info < 0x10000 || !readableRange(reinterpret_cast<void*>(info + 0x10), 8)) return 0;
        const uintptr_t spec = static_cast<uintptr_t>(rd64(reinterpret_cast<void*>(info + 0x10)));
        if (spec < 0x10000) return 0;
        return spec;
    }
    return 0;
}

static bool looksLikeFeature(const uint8_t* p, const Target& t) {
    if (rd32(p) != t.name) return false;
    if (rd32(p + 0x04) != 0) return false;
    if (rd32(p + 0x08) != 1 || rd32(p + 0x0C) != 1) return false;
    if (std::fabs(rdf(p + 0x2C) - t.studyRange) > 0.01f) return false;
    if (std::fabs(rdf(p + 0x30) - 0.1f) > 1e-4f) return false;
    if (rd32(p + 0x38) != kReticuleHash) return false;
    if (rd32(p + 0x3C) != t.postFx) return false;
    return true;
}

static void scanBuffer(const uint8_t* buf, size_t size, int ti) {
    if (g_found[ti] || size < kFeatureSize) return;
    const Target& t = kTargets[ti];
    const uint8_t first = static_cast<uint8_t>(t.name & 0xFF);
    const size_t limit = size - kFeatureSize;
    size_t i = 0;
    while (i <= limit) {
        const uint8_t* q = static_cast<const uint8_t*>(std::memchr(buf + i, first, limit - i + 1));
        if (!q) break;
        const size_t pos = static_cast<size_t>(q - buf);
        if (looksLikeFeature(buf + pos, t)) {
            uint8_t* obj = const_cast<uint8_t*>(buf + pos);
            if (writableRange(obj + kToggleFlagOffset, 1)) {
                const uint8_t old = obj[kToggleFlagOffset];
                if (old != 1) obj[kToggleFlagOffset] = 1;
                g_found[ti] = reinterpret_cast<uintptr_t>(obj);
                logf("patched scope feature %ls at %p (flag %u -> 1)", t.label,
                     reinterpret_cast<void*>(obj), static_cast<unsigned>(old));
                return;
            }
        }
        i = pos + 4;
    }
}

static bool scanSpan(uintptr_t lo, uintptr_t hi, int ti) {
    if (hi <= lo) return g_found[ti] != 0;
    uintptr_t addr = lo;
    while (addr < hi && !g_found[ti]) {
        MEMORY_BASIC_INFORMATION mbi;
        if (!VirtualQuery(reinterpret_cast<LPCVOID>(addr), &mbi, sizeof(mbi))) break;
        const uintptr_t rbase = reinterpret_cast<uintptr_t>(mbi.BaseAddress);
        const uintptr_t rend = rbase + mbi.RegionSize;
        if (rend <= addr) break;
        const DWORD prot = mbi.Protect & 0xFF;
        const bool ok = mbi.State == MEM_COMMIT &&
                        (prot == PAGE_READONLY || prot == PAGE_READWRITE || prot == PAGE_WRITECOPY ||
                         prot == PAGE_EXECUTE_READ || prot == PAGE_EXECUTE_READWRITE ||
                         prot == PAGE_EXECUTE_WRITECOPY);
        if (ok) {
            const uintptr_t s = addr > rbase ? addr : rbase;
            const uintptr_t e = rend < hi ? rend : hi;
            if (e > s && e - s >= kFeatureSize)
                scanBuffer(reinterpret_cast<const uint8_t*>(s), static_cast<size_t>(e - s), ti);
        }
        addr = rend;
    }
    return g_found[ti] != 0;
}

static bool verifyPatched(int ti) {
    if (!g_found[ti]) return false;
    const uint8_t* p = reinterpret_cast<const uint8_t*>(g_found[ti]);
    if (!readableRange(p, kFeatureSize)) return false;
    if (!looksLikeFeature(p, kTargets[ti])) return false;
    if (p[kToggleFlagOffset] != 1) {
        if (writableRange(const_cast<uint8_t*>(p) + kToggleFlagOffset, 1))
            *const_cast<volatile uint8_t*>(p + kToggleFlagOffset) = 1;
        else
            return false;
    }
    return true;
}

static void tryPatch() {
    if (!g_enabled) return;
    for (int ti = 0; ti < kTargetCount; ++ti) {
        if (g_found[ti] && !verifyPatched(ti)) {
            logf("scope feature %ls at %p no longer valid; rescanning", kTargets[ti].label,
                 reinterpret_cast<void*>(g_found[ti]));
            g_found[ti] = 0;
        }
    }
    bool need = false;
    for (int ti = 0; ti < kTargetCount; ++ti)
        if (!g_found[ti]) need = true;
    if (!need) return;

    void* basep = getGameBase();
    if (!basep) return;
    const uintptr_t base = reinterpret_cast<uintptr_t>(basep);
    const uintptr_t spec = findM306Spec(base);
    if (!spec) return;

    for (int ti = 0; ti < kTargetCount; ++ti) {
        if (g_found[ti]) continue;
        // The scope feature records sit next to the weapon metadata: try a
        // small window around the spec first, then the whole allocation.
        const uintptr_t win1 = 0x00800000u;
        scanSpan(spec > win1 ? spec - win1 : 0x10000u, spec + win1, ti);
        if (!g_found[ti]) {
            const uintptr_t win2 = 0x08000000u;
            scanSpan(spec > win2 ? spec - win2 : 0x10000u, spec + win2, ti);
        }
        if (!g_found[ti]) {
            MEMORY_BASIC_INFORMATION mbi;
            if (VirtualQuery(reinterpret_cast<LPCVOID>(spec), &mbi, sizeof(mbi))) {
                const uintptr_t allocBase = mbi.AllocationBase
                                                ? reinterpret_cast<uintptr_t>(mbi.AllocationBase)
                                                : reinterpret_cast<uintptr_t>(mbi.BaseAddress);
                uintptr_t p = allocBase;
                for (int guard = 0; guard < 200000 && !g_found[ti]; ++guard) {
                    MEMORY_BASIC_INFORMATION m2;
                    if (!VirtualQuery(reinterpret_cast<LPCVOID>(p), &m2, sizeof(m2))) break;
                    if (reinterpret_cast<uintptr_t>(m2.AllocationBase) != allocBase) break;
                    const uintptr_t s = reinterpret_cast<uintptr_t>(m2.BaseAddress);
                    const uintptr_t e = s + m2.RegionSize;
                    if (e <= p) break;
                    const DWORD prot = m2.Protect & 0xFF;
                    const bool ok = m2.State == MEM_COMMIT &&
                                    (prot == PAGE_READONLY || prot == PAGE_READWRITE ||
                                     prot == PAGE_WRITECOPY || prot == PAGE_EXECUTE_READ ||
                                     prot == PAGE_EXECUTE_READWRITE || prot == PAGE_EXECUTE_WRITECOPY);
                    if (ok && e - s >= kFeatureSize)
                        scanBuffer(reinterpret_cast<const uint8_t*>(s), static_cast<size_t>(e - s), ti);
                    p = e;
                }
            }
        }
    }
    if (!g_announced && g_found[0]) {
        g_announced = true;
        logf("active: M306 TMR scope now uses third-person aim; R3/C still toggles the scope");
        showNotification("NoForcedScope: third-person scope aim active (R3 = scope)");
    }
}

static void mainLoop() {
    initPaths();
    logf("NoForcedScope 1.0.0 loading (game build %u, enabled=%d)", getGameVersion(), g_enabled ? 1 : 0);
    if (getGameVersion() == kGameBuild) {
        for (int i = 0; i < 150 && !g_found[0]; ++i) {
            tryPatch();
            if (g_found[0]) break;
            WAIT(1000);
        }
    }
    for (;;) {
        tryPatch();
        WAIT(2000);
    }
}

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(module);
        g_self = module;
        scriptRegister(module, mainLoop);
    } else if (reason == DLL_PROCESS_DETACH) {
        scriptUnregister(module);
        if (g_log) {
            std::fclose(g_log);
            g_log = nullptr;
        }
    }
    return TRUE;
}
