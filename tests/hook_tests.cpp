#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>

// Include the production core in this translation unit so the offline test can
// exercise the exact validation, patch, restore and title-selection code paths.
#include "../src/bridge_core.cpp"

namespace {

int g_failures = 0;

void Check(bool condition, const char* name)
{
    printf("%s %s\n", condition ? "PASS" : "FAIL", name);
    if (!condition) ++g_failures;
}

void WriteU32(uint8_t* dst, uint32_t v) { memcpy(dst, &v, sizeof(v)); }
void WriteU64(uint8_t* dst, uint64_t v) { memcpy(dst, &v, sizeof(v)); }

void WriteAbsJump(uint8_t* dst, void* target)
{
    dst[0] = 0x48;
    dst[1] = 0xB8;
    WriteU64(dst + 2, (uint64_t)(uintptr_t)target);
    dst[10] = 0xFF;
    dst[11] = 0xE0;
}

const wchar_t* g_recordedTitle = nullptr;
int g_recordedRank = 0;
const wchar_t* g_recordedFmt = nullptr;
void* g_recordedOut = nullptr;
wchar_t g_recordedTitleCopy[96] = {};

void* __fastcall RecorderOriginal(void* out, const wchar_t* title, int rankNumber, const wchar_t* fmt)
{
    g_recordedOut = out;
    g_recordedTitle = title;
    g_recordedRank = rankNumber;
    g_recordedFmt = fmt;
    if (title) {
        wcsncpy_s(g_recordedTitleCopy, ARRAYSIZE(g_recordedTitleCopy), title, _TRUNCATE);
    } else {
        g_recordedTitleCopy[0] = 0;
    }
    return out;
}

bool g_recordedNativePointsCalled = false;
long long g_recordedNativePoints = 0;
bool __fastcall RecorderPointsOriginal(void* state, long long* out)
{
    (void)state;
    g_recordedNativePointsCalled = true;
    if (out) *out = 27693;
    return true;
}

struct FakeEntry {
    uint8_t reserved[0x30];
    long long points;
    uint8_t isPlayer;
    uint8_t rest[7];
};

uint8_t* BuildFakeModule(uintptr_t* outBase)
{
    const size_t imageSize = 0x200000;
    uint8_t* base = (uint8_t*)VirtualAlloc(nullptr, imageSize, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    if (!base) return nullptr;
    memset(base, 0xCC, imageSize);
    memset(base, 0, 0x1000);

    base[0] = 'M';
    base[1] = 'Z';
    WriteU32(base + 0x3c, 0x80);
    memcpy(base + 0x80, "PE\0\0", 4);
    uint16_t magic = 0x20b;
    memcpy(base + 0x80 + 24, &magic, sizeof(magic));
    WriteU32(base + 0x80 + 24 + 56, 0x130000);

    for (size_t i = 0; i < ARRAYSIZE(kPatterns); ++i) {
        memcpy(base + kPatterns[i].rva, kPatterns[i].bytes, kPatterns[i].length);
    }
    for (size_t i = 0; i < ARRAYSIZE(kSites); ++i) {
        uint8_t* site = base + kSites[i].siteRva;
        site[0] = 0xE8;
        int32_t rel = (int32_t)((int64_t)kSites[i].targetRva - (int64_t)(kSites[i].siteRva + 5));
        memcpy(site + 1, &rel, sizeof(rel));
    }

    // Fabricated ZoneRanking language block (0x140 bytes) plus rank strings.
    uint8_t* language = base + kRvaLanguageBlocks;
    char* languageCode = (char*)(base + 0x112000);
    strcpy_s(languageCode, 16, "ru");
    uint64_t languageCodePtr = (uint64_t)(uintptr_t)languageCode;
    memcpy(language, &languageCodePtr, sizeof(languageCodePtr));
    wchar_t* strings = (wchar_t*)(base + 0x110000);
    static const wchar_t* names[8] = {
        L"Rookie", L"Apprentice", L"Experienced", L"Professional",
        L"Veteran", L"Expert", L"Master", L"Legend"
    };
    for (int i = 0; i < 8; ++i) {
        wchar_t* dst = strings + i * 32;
        wcsncpy_s(dst, 32, names[i], _TRUNCATE);
        uint64_t ptr = (uint64_t)(uintptr_t)dst;
        memcpy(language + 0x70 + i * 8, &ptr, sizeof(ptr));
    }
    wchar_t* fmt = strings + 8 * 32;
    wcsncpy_s(fmt, 32, L"Rank %d", _TRUNCATE);
    wchar_t* hint = fmt + 32;
    wcsncpy_s(hint, 32, L"hint", _TRUNCATE);
    wchar_t* leer = hint + 32;
    wcsncpy_s(leer, 32, L"leer", _TRUNCATE);
    uint64_t fmtPtr = (uint64_t)(uintptr_t)fmt;
    uint64_t hintPtr = (uint64_t)(uintptr_t)hint;
    uint64_t leerPtr = (uint64_t)(uintptr_t)leer;
    memcpy(language + 0x10, &fmtPtr, sizeof(fmtPtr));
    memcpy(language + 0xb0, &hintPtr, sizeof(hintPtr));
    memcpy(language + 0xb8, &leerPtr, sizeof(leerPtr));

    // Remaining 17 blocks keep their language code pointers readable while
    // never matching the main block's rank/format pair.
    for (uint32_t n = 1; n < kLanguageBlockCount; ++n) {
        uint8_t* block = base + kRvaLanguageBlocks + (uintptr_t)n * kLanguageBlockSize;
        memcpy(block, language, kLanguageBlockSize);
        char* code = (char*)(base + 0x112100 + n * 16);
        _snprintf_s(code, 16, _TRUNCATE, "x%02u", n);
        uint64_t codePtr = (uint64_t)(uintptr_t)code;
        memcpy(block, &codePtr, sizeof(codePtr));
        wchar_t* alt = (wchar_t*)(base + 0x111000 + n * 64);
        wcsncpy_s(alt, 32, L"Other", _TRUNCATE);
        uint64_t altPtr = (uint64_t)(uintptr_t)alt;
        memcpy(block + 0x10, &altPtr, sizeof(altPtr));
        for (int i = 0; i < 8; ++i) memcpy(block + 0x70 + i * 8, &altPtr, sizeof(altPtr));
        memcpy(block + 0xb0, &altPtr, sizeof(altPtr));
        memcpy(block + 0xb8, &altPtr, sizeof(altPtr));
    }

    *outBase = (uintptr_t)base;
    return base;
}

void SetSnapshot(bool valid, long long xp, int tier, const wchar_t* title, const char* language)
{
    EsrSnapshot snap;
    EsrSnapshotDefault(&snap);
    snap.valid = valid;
    snap.experience = xp;
    snap.tier = tier;
    if (title) wcsncpy_s(snap.titleLocalized, ARRAYSIZE(snap.titleLocalized), title, _TRUNCATE);
    if (language) strncpy_s(snap.language, sizeof(snap.language), language, _TRUNCATE);
    AcquireSRWLockExclusive(&g_stateLock);
    g_snapshot = snap;
    ReleaseSRWLockExclusive(&g_stateLock);
}

typedef void* (__fastcall *TitleFn)(void*, const wchar_t*, int, const wchar_t*);
typedef void (__fastcall *RowTrampolineFn)(void);

// Calls a patched mid-function CALL site with the same stack alignment as the
// real ZoneRanking function (RSP % 16 == 0 before the CALL instruction).
bool BuildSummaryTrampoline(uint8_t** outCode, uintptr_t callSite)
{
    uint8_t* code = (uint8_t*)VirtualAlloc(nullptr, 0x1000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    if (!code) return false;
    size_t p = 0;
    // sub rsp, 8
    code[p++] = 0x48; code[p++] = 0x83; code[p++] = 0xEC; code[p++] = 0x08;
    // lea rax, [rip + after] (after is at offset 28; next RIP = 11)
    code[p++] = 0x48; code[p++] = 0x8D; code[p++] = 0x05;
    int32_t afterDisp = (int32_t)(28 - 11);
    memcpy(code + p, &afterDisp, sizeof(afterDisp)); p += 4;
    // mov [rsp], rax
    code[p++] = 0x48; code[p++] = 0x89; code[p++] = 0x04; code[p++] = 0x24;
    // mov r11, callSite; jmp r11
    code[p++] = 0x49; code[p++] = 0xBB; WriteU64(code + p, (uint64_t)callSite); p += 8;
    code[p++] = 0x41; code[p++] = 0xFF; code[p++] = 0xE3;
    // ret (stack top already holds the original caller return address)
    code[p++] = 0xC3;
    FlushInstructionCache(GetCurrentProcess(), code, p);
    *outCode = code;
    return true;
}

bool BuildRowTrampoline(uint8_t** outCode, uintptr_t callSite, void* out, const wchar_t* title, int rankNumber, const wchar_t* fmt, void* entry)
{
    uint8_t* code = (uint8_t*)VirtualAlloc(nullptr, 0x1000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    if (!code) return false;
    size_t p = 0;
    // sub rsp, 0x70
    code[p++] = 0x48; code[p++] = 0x83; code[p++] = 0xEC; code[p++] = 0x70;
    // mov rax, entry
    code[p++] = 0x48; code[p++] = 0xB8; WriteU64(code + p, (uint64_t)(uintptr_t)entry); p += 8;
    // The trampoline calls the fake call site, which itself executes a CALL to
    // the wrapper. Therefore the wrapper observes caller RSP 8 bytes below the
    // trampoline RSP; place the fake entry where [caller_rsp + 0x58] resolves.
    // mov [rsp+0x50], rax
    code[p++] = 0x48; code[p++] = 0x89; code[p++] = 0x44; code[p++] = 0x24; code[p++] = 0x50;
    // mov rcx, out
    code[p++] = 0x48; code[p++] = 0xB9; WriteU64(code + p, (uint64_t)(uintptr_t)out); p += 8;
    // mov rdx, title
    code[p++] = 0x48; code[p++] = 0xBA; WriteU64(code + p, (uint64_t)(uintptr_t)title); p += 8;
    // mov r8d, rankNumber
    code[p++] = 0x41; code[p++] = 0xB8; WriteU32(code + p, (uint32_t)rankNumber); p += 4;
    // mov r9, fmt
    code[p++] = 0x49; code[p++] = 0xB9; WriteU64(code + p, (uint64_t)(uintptr_t)fmt); p += 8;
    // mov rax, callSite
    code[p++] = 0x48; code[p++] = 0xB8; WriteU64(code + p, (uint64_t)callSite); p += 8;
    // call rax
    code[p++] = 0xFF; code[p++] = 0xD0;
    // add rsp, 0x70
    code[p++] = 0x48; code[p++] = 0x83; code[p++] = 0xC4; code[p++] = 0x70;
    // ret
    code[p++] = 0xC3;
    FlushInstructionCache(GetCurrentProcess(), code, p);
    *outCode = code;
    return true;
}

} // namespace

int main()
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    uintptr_t base = 0;
    uint8_t* module = BuildFakeModule(&base);
    Check(module != nullptr, "fake_module_allocated");
    if (!module) return 1;

    uint64_t mask = 0;
    Check(ValidateModule(base, &mask), "synthetic_module_validated");
    Check(mask == 0, "synthetic_validation_mask_zero");

    Check(InstallPatches(base), "install_patches_succeeds");
    Check(g_installed && g_zrBase == (void*)base, "patched_state_set");
    Check(g_patchCount == (int)ARRAYSIZE(kSites), "all_sites_patched");
    for (size_t i = 0; i < ARRAYSIZE(kSites); ++i) {
        const uint8_t* site = module + kSites[i].siteRva;
        uint32_t stubSlot = kSites[i].wrapper * 16;
        uint8_t* expectedStub = (uint8_t*)g_stubPage + stubSlot;
        int32_t rel = 0;
        memcpy(&rel, site + 1, sizeof(rel));
        uint8_t* target = (uint8_t*)(site + 5) + rel;
        char label[96];
        _snprintf_s(label, sizeof(label), _TRUNCATE, "site_%s_patched_to_stub", kSites[i].name);
        Check(site[0] == 0xE8 && target == expectedStub, label);
    }

    // Player points hook behavior. With no valid ESR snapshot the hook must
    // call the original ZoneRanking spielerPunkte (native points/title stay).
    WriteAbsJump(module + kRvaPlayerPoints, (void*)&RecorderPointsOriginal);
    FlushInstructionCache(GetCurrentProcess(), module + kRvaPlayerPoints, 16);
    SetSnapshot(false, 0, 1, L"", "ru");
    long long outPoints = 123;
    g_recordedNativePointsCalled = false;
    g_recordedNativePoints = 0;
    Check(BridgePointsHook(nullptr, &outPoints) && g_recordedNativePointsCalled && outPoints == 27693,
        "points_hook_invalid_state_fallback_original");
    SetSnapshot(true, 27107, 8, L"\u041b\u0435\u0433\u0435\u043d\u0434\u0430", "ru");
    g_recordedNativePointsCalled = false;
    outPoints = 0;
    Check(BridgePointsHook(nullptr, &outPoints) && !g_recordedNativePointsCalled && outPoints == 27107,
        "points_hook_esr_xp");

    // Replace original format-title function with a recorder stub and put RET
    // at the expected return addresses so patched call sites can be invoked.
    WriteAbsJump(module + kRvaFormatTitle, (void*)&RecorderOriginal);
    module[kRetRowTitle] = 0xC3;
    module[kRetSummaryTitle] = 0xC3;
    FlushInstructionCache(GetCurrentProcess(), module + kRvaFormatTitle, 16);
    FlushInstructionCache(GetCurrentProcess(), module + kRetRowTitle, 1);
    FlushInstructionCache(GetCurrentProcess(), module + kRetSummaryTitle, 1);

    uint8_t* language = module + kRvaLanguageBlocks;
    const wchar_t* fmt = nullptr;
    memcpy(&fmt, language + 0x10, sizeof(fmt));
    const wchar_t* origTitle = nullptr;
    memcpy(&origTitle, language + 0x70, sizeof(origTitle)); // tier 0
    const wchar_t* origTitleTier1 = nullptr;
    memcpy(&origTitleTier1, language + 0x70 + 8, sizeof(origTitleTier1));
    const wchar_t* origTitleTier7 = nullptr;
    memcpy(&origTitleTier7, language + 0x70 + 7 * 8, sizeof(origTitleTier7));

    // Summary hook: player title comes from ESR, rank number from ESR tier.
    int dummyOut = 0;
    uint8_t* summaryCode = nullptr;
    Check(BuildSummaryTrampoline(&summaryCode, base + 0x1b31c), "summary_trampoline_built");
    TitleFn summary = (TitleFn)summaryCode;
    void* ret = summary(&dummyOut, origTitleTier7, 8, fmt);
    Check(ret == &dummyOut, "summary_returns_original_out");
    Check(g_recordedRank == 8 && wcscmp(g_recordedTitleCopy, L"\u041b\u0435\u0433\u0435\u043d\u0434\u0430") == 0,
        "summary_uses_esr_title_and_tier");
    Check(g_recordedFmt == fmt, "summary_keeps_format_string");

    // Summary hook with pending/unknown state falls back to native ZoneRanking title/rank.
    SetSnapshot(false, 0, 1, L"", "ru");
    ret = summary(&dummyOut, origTitleTier7, 8, fmt);
    Check(ret == &dummyOut, "summary_unknown_returns_original_out");
    Check(g_recordedRank == 8 && g_recordedTitle == origTitleTier7 && wcscmp(g_recordedTitleCopy, origTitleTier7) == 0,
        "summary_unknown_native_fallback");
    VirtualFree(summaryCode, 0, MEM_RELEASE);
    summaryCode = nullptr;

    // Row hook: NPC title depends on NPC points, not leaderboard place.
    FakeEntry npcEntry = {};
    npcEntry.points = 6000; // 5000..7999 => tier index 3 (Professional)
    npcEntry.isPlayer = 0;
    FakeEntry playerEntry = {};
    playerEntry.points = 6000;
    playerEntry.isPlayer = 1;

    uint8_t* rowCode = nullptr;
    Check(BuildRowTrampoline(&rowCode, base + 0x1a9d2, &dummyOut, origTitle, 1, fmt, &npcEntry),
        "row_trampoline_built");
    // Snapshot invalid -> NPC thresholds still default, points 6000 -> tier 3.
    ((RowTrampolineFn)rowCode)();
    Check(g_recordedRank == 4 && wcscmp(g_recordedTitleCopy, L"Professional") == 0,
        "row_npc_points_6000_tier_professional");

    // Custom thresholds apply to NPC rows as well.
    EsrSnapshot custom;
    EsrSnapshotDefault(&custom);
    custom.valid = true;
    custom.customThresholds = true;
    custom.experience = 1000;
    custom.tier = 1;
    const int customThresholds[8] = {0, 100, 500, 1000, 2000, 3000, 4000, 5000};
    for (int i = 0; i < 8; ++i) custom.thresholds[i] = customThresholds[i];
    AcquireSRWLockExclusive(&g_stateLock);
    g_snapshot = custom;
    ReleaseSRWLockExclusive(&g_stateLock);
    npcEntry.points = 250; // 100..499 => tier index 1 (Apprentice)
    ((RowTrampolineFn)rowCode)();
    Check(g_recordedRank == 2 && wcscmp(g_recordedTitleCopy, L"Apprentice") == 0,
        "row_npc_custom_thresholds");

    // Player row uses ESR title and ESR tier regardless of row placement.
    SetSnapshot(true, 27107, 8, L"\u041b\u0435\u0433\u0435\u043d\u0434\u0430", "ru");
    VirtualFree(rowCode, 0, MEM_RELEASE);
    rowCode = nullptr;
    Check(BuildRowTrampoline(&rowCode, base + 0x1a9d2, &dummyOut, origTitleTier1, 2, fmt, &playerEntry),
        "row_trampoline_player_built");
    ((RowTrampolineFn)rowCode)();
    Check(g_recordedRank == 8 && wcscmp(g_recordedTitleCopy, L"\u041b\u0435\u0433\u0435\u043d\u0434\u0430") == 0,
        "row_player_uses_esr_title_and_tier");

    // Missing/invalid ESR state: player row keeps native ZoneRanking title/rank.
    SetSnapshot(false, 0, 1, L"", "ru");
    ((RowTrampolineFn)rowCode)();
    Check(g_recordedRank == 2 && g_recordedTitle == origTitleTier1 && wcscmp(g_recordedTitleCopy, origTitleTier1) == 0,
        "row_player_invalid_state_native_fallback");

    // Hints are replaced only for supported languages (ru/en).
    MaybePatchHints((uintptr_t)language, g_snapshot);
    const wchar_t* hintNow = nullptr;
    const wchar_t* leerNow = nullptr;
    memcpy(&hintNow, language + 0xb0, sizeof(hintNow));
    memcpy(&leerNow, language + 0xb8, sizeof(leerNow));
    Check(hintNow && wcsstr(hintNow, L"ExpSystemRanks") != nullptr, "hint_ru_patched");
    Check(leerNow && wcsstr(leerNow, L"ExpSystemRanks") != nullptr, "leer_ru_patched");

    // Restore and validation negative control.
    RestorePatches();
    Check(!g_installed, "restore_clears_installed");
    Check(g_patchCount == 0, "restore_clears_patch_count");
    bool restored = true;
    for (size_t i = 0; i < ARRAYSIZE(kSites); ++i) {
        const uint8_t* site = module + kSites[i].siteRva;
        int32_t rel = 0;
        memcpy(&rel, site + 1, sizeof(rel));
        uint32_t target = (uint32_t)((int64_t)kSites[i].siteRva + 5 + rel);
        if (target != kSites[i].targetRva) restored = false;
    }
    Check(restored, "restore_original_call_targets");
    module[kRvaPlayerPoints] ^= 0xFF;
    uint64_t badMask = 0;
    Check(!ValidateModule(base, &badMask) && badMask != 0, "validation_negative_control_bad_pattern");

    VirtualFree(rowCode, 0, MEM_RELEASE);
    VirtualFree(module, 0, MEM_RELEASE);
    printf("RESULT failures=%d\n", g_failures);
    return g_failures == 0 ? 0 : 1;
}
