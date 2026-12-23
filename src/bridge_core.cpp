#define _CRT_SECURE_NO_WARNINGS
#include "esr_state.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <intrin.h>

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>

extern "C" bool __fastcall BridgePointsHook(void* state, long long* out);
extern "C" void* __fastcall BridgeRowTitleHook(void* out, const wchar_t* title, int rankNumber, const wchar_t* fmt);
extern "C" void* __fastcall BridgeSummaryTitleHook(void* out, const wchar_t* title, int rankNumber, const wchar_t* fmt);

namespace {

const char* const kBridgeVersion = "0.5.1";
const char* const kBridgeBuildStage = "release";
const char* const kModuleDllName = "ZoneRankingAsi.dll";
const char* const kModuleAsiName = "ZoneRankingAsi.asi";

const uint32_t kRvaPlayerPoints = 0x3dbe0;
const uint32_t kRvaFormatTitle = 0x393d0;
const uint32_t kRvaRankIdxPlace = 0x39330;
const uint32_t kRvaUiUpdate = 0x19f20;
const uint32_t kRvaListBuild = 0x31640;
const uint32_t kRvaLanguageBlocks = 0xfff40;
const uint32_t kLanguageBlockSize = 0x140;
const uint32_t kLanguageBlockCount = 18;

const uint32_t kRetRowTitle = 0x1a9d7;
const uint32_t kRetSummaryTitle = 0x1b321;

struct PatternDef {
    uint32_t rva;
    const uint8_t* bytes;
    size_t length;
    const char* name;
};

const uint8_t kPatUiUpdate[] = {0x48, 0x8b, 0xc4, 0x48, 0x89, 0x58, 0x10, 0x48, 0x89, 0x70, 0x18, 0x48, 0x89, 0x78, 0x20, 0x55};
const uint8_t kPatListBuild[] = {0x48, 0x89, 0x5c, 0x24, 0x18, 0x55, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56, 0x41, 0x57};
const uint8_t kPatPlayerPoints[] = {0x48, 0x89, 0x5c, 0x24, 0x20, 0x41, 0x56, 0x48, 0x81, 0xec, 0xc0, 0x00, 0x00, 0x00, 0x80, 0xb9};
const uint8_t kPatFormatTitle[] = {0x40, 0x55, 0x53, 0x56, 0x57, 0x41, 0x54, 0x41, 0x56, 0x41, 0x57, 0x48, 0x8d, 0xac, 0x24, 0x40};
const uint8_t kPatRankIdxPlace[] = {0x48, 0x83, 0xec, 0x28, 0x8b, 0xc2, 0x8b, 0x91, 0x98, 0x08, 0x00, 0x00, 0x8b, 0xc8, 0xe8, 0x4d};

const PatternDef kPatterns[] = {
    {kRvaUiUpdate, kPatUiUpdate, sizeof(kPatUiUpdate), "ui_update_0x19f20"},
    {kRvaListBuild, kPatListBuild, sizeof(kPatListBuild), "list_build_0x31640"},
    {kRvaPlayerPoints, kPatPlayerPoints, sizeof(kPatPlayerPoints), "player_points_0x3dbe0"},
    {kRvaFormatTitle, kPatFormatTitle, sizeof(kPatFormatTitle), "format_title_0x393d0"},
    {kRvaRankIdxPlace, kPatRankIdxPlace, sizeof(kPatRankIdxPlace), "rank_idx_0x39330"},
};

enum WrapperId : int { kWrapPoints = 0, kWrapRowTitle = 1, kWrapSummaryTitle = 2, kWrapCount = 3 };

struct SiteDef {
    uint32_t siteRva;
    uint32_t targetRva;
    WrapperId wrapper;
    const char* name;
};

const SiteDef kSites[] = {
    {0x194ae, kRvaPlayerPoints, kWrapPoints, "points_save_restore"},
    {0x1ba27, kRvaPlayerPoints, kWrapPoints, "points_ui_total"},
    {0x31c53, kRvaPlayerPoints, kWrapPoints, "points_list_build"},
    {0x3b746, kRvaPlayerPoints, kWrapPoints, "points_watch_a"},
    {0x3b76b, kRvaPlayerPoints, kWrapPoints, "points_watch_b"},
    {0x1a9d2, kRvaFormatTitle, kWrapRowTitle, "title_row"},
    {0x1b31c, kRvaFormatTitle, kWrapSummaryTitle, "title_summary"},
};

struct PatchRecord {
    uint32_t siteRva;
    uint8_t originalRel32[4];
};

SRWLOCK g_logLock = SRWLOCK_INIT;
SRWLOCK g_stateLock = SRWLOCK_INIT;
wchar_t g_logPath[MAX_PATH * 2] = {};
wchar_t g_statePath[MAX_PATH * 2] = {};
EsrSnapshot g_snapshot;
volatile LONG g_started = 0;
volatile LONG g_stop = 0;
HANDLE g_thread = nullptr;
HANDLE g_instanceMutex = nullptr;
void* volatile g_zrBase = nullptr;
uintptr_t g_zrImageSize = 0;
volatile uintptr_t g_cachedLanguageBase = 0;
bool g_installed = false;
uintptr_t g_installedBase = 0;
void* g_stubPage = nullptr;
PatchRecord g_patches[ARRAYSIZE(kSites)] = {};
int g_patchCount = 0;
uintptr_t g_lastFailureBase = 0;
uint64_t g_lastFailureSignature = 0;
volatile LONG g_loggedPointsHook = 0;
volatile LONG g_loggedRowHook = 0;
volatile LONG g_loggedSummaryHook = 0;

void* const kWrappers[kWrapCount] = {
    (void*)&::BridgePointsHook,
    (void*)&::BridgeRowTitleHook,
    (void*)&::BridgeSummaryTitleHook,
};

bool EnsureDirectory(const wchar_t* path)
{
    DWORD attributes = GetFileAttributesW(path);
    if (attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY)) return true;
    if (CreateDirectoryW(path, nullptr)) return true;
    return GetLastError() == ERROR_ALREADY_EXISTS;
}

bool InitPaths()
{
    wchar_t localAppData[MAX_PATH] = {};
    DWORD len = GetEnvironmentVariableW(L"LOCALAPPDATA", localAppData, ARRAYSIZE(localAppData));
    if (len == 0 || len >= ARRAYSIZE(localAppData)) return false;

    wchar_t stalkerDir[MAX_PATH * 2] = {};
    wchar_t savedDir[MAX_PATH * 2] = {};
    _snwprintf_s(stalkerDir, ARRAYSIZE(stalkerDir), _TRUNCATE, L"%s\\Stalker2", localAppData);
    _snwprintf_s(savedDir, ARRAYSIZE(savedDir), _TRUNCATE, L"%s\\Saved", stalkerDir);
    EnsureDirectory(stalkerDir);
    EnsureDirectory(savedDir);
    _snwprintf_s(g_logPath, ARRAYSIZE(g_logPath), _TRUNCATE, L"%s\\ESRZoneRankingBridge.log", savedDir);
    _snwprintf_s(g_statePath, ARRAYSIZE(g_statePath), _TRUNCATE, L"%s\\ExpSystemRanks_State.txt", savedDir);
    return g_logPath[0] != 0 && g_statePath[0] != 0;
}

void RotateLogIfNeeded()
{
    if (!g_logPath[0]) return;
    WIN32_FILE_ATTRIBUTE_DATA data = {};
    if (!GetFileAttributesExW(g_logPath, GetFileExInfoStandard, &data)) return;
    ULARGE_INTEGER size;
    size.HighPart = data.nFileSizeHigh;
    size.LowPart = data.nFileSizeLow;
    if (size.QuadPart <= 2 * 1024 * 1024) return;
    wchar_t oldPath[MAX_PATH * 2] = {};
    _snwprintf_s(oldPath, ARRAYSIZE(oldPath), _TRUNCATE, L"%s.old", g_logPath);
    MoveFileExW(g_logPath, oldPath, MOVEFILE_REPLACE_EXISTING);
}

void Logf(const char* format, ...)
{
    char body[1024];
    va_list args;
    va_start(args, format);
    vsnprintf(body, sizeof(body), format, args);
    va_end(args);
    body[sizeof(body) - 1] = 0;

    SYSTEMTIME st;
    GetLocalTime(&st);
    char line[1280];
    _snprintf_s(line, sizeof(line), _TRUNCATE, "%04u-%02u-%02u %02u:%02u:%02u.%03u %s\r\n",
        st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond, st.wMilliseconds, body);

    AcquireSRWLockExclusive(&g_logLock);
    if (g_logPath[0]) {
        HANDLE file = CreateFileW(g_logPath, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE,
            nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file != INVALID_HANDLE_VALUE) {
            DWORD written = 0;
            WriteFile(file, line, (DWORD)strlen(line), &written, nullptr);
            CloseHandle(file);
        }
    }
    ReleaseSRWLockExclusive(&g_logLock);
}

bool ReadWholeFile(const wchar_t* path, char* buffer, size_t capacity, size_t* length)
{
    *length = 0;
    HANDLE file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER size = {};
    if (!GetFileSizeEx(file, &size) || size.QuadPart <= 0 || (uint64_t)size.QuadPart >= capacity) {
        CloseHandle(file);
        return false;
    }
    DWORD read = 0;
    BOOL ok = ReadFile(file, buffer, (DWORD)size.QuadPart, &read, nullptr);
    CloseHandle(file);
    if (!ok) return false;
    buffer[read] = 0;
    *length = read;
    return true;
}

bool SnapshotChanged(const EsrSnapshot& a, const EsrSnapshot& b)
{
    if (a.valid != b.valid) return true;
    if (!a.valid) return false;
    if (a.experience != b.experience || a.tier != b.tier) return true;
    if (strcmp(a.language, b.language) != 0) return true;
    if (wcscmp(a.titleLocalized, b.titleLocalized) != 0) return true;
    if (strcmp(a.titleUtf8, b.titleUtf8) != 0) return true;
    if (a.liveThresholds != b.liveThresholds) return true;
    if (a.customThresholds != b.customThresholds) return true;
    if (memcmp(a.thresholds, b.thresholds, sizeof(a.thresholds)) != 0) return true;
    return false;
}

bool ReadLiveEsrThresholds(int thresholds[kEsrTierCount])
{
    HMODULE esr = GetModuleHandleW(L"ESRNativeCore.dll");
    if (!esr) return false;
    return EsrReadThresholdsFromNativeImage((const void*)esr, thresholds);
}

void CopySnapshot(EsrSnapshot* out)
{
    AcquireSRWLockShared(&g_stateLock);
    *out = g_snapshot;
    ReleaseSRWLockShared(&g_stateLock);
}

bool UpdateStateFromDisk(bool logChanges)
{
    static bool waitingLogged = false;
    static bool invalidLogged = false;
    char buffer[32768];
    size_t length = 0;
    if (!g_statePath[0] || !ReadWholeFile(g_statePath, buffer, sizeof(buffer), &length)) {
        if (logChanges && !waitingLogged) {
            Logf("STATE waiting for ExpSystemRanks_State.txt");
            waitingLogged = true;
        }
        return false;
    }
    EsrSnapshot parsed;
    if (!EsrParseStateText(buffer, length, &parsed)) {
        if (logChanges && !invalidLogged) {
            Logf("STATE file present but not ready/invalid (keeping last good snapshot)");
            invalidLogged = true;
        }
        return false;
    }
    waitingLogged = false;
    invalidLogged = false;

    if (!parsed.customThresholds) {
        int liveThresholds[kEsrTierCount] = {};
        if (ReadLiveEsrThresholds(liveThresholds)) {
            for (int i = 0; i < kEsrTierCount; ++i) parsed.thresholds[i] = liveThresholds[i];
            parsed.customThresholds = true;
            parsed.liveThresholds = true;
        } else {
            static bool liveUnavailableLogged = false;
            if (!liveUnavailableLogged && GetModuleHandleW(L"ESRNativeCore.dll")) {
                Logf("ESR live thresholds unavailable (unsupported ESRNativeCore build) - using defaults");
                liveUnavailableLogged = true;
            }
        }
    }

    bool changed = false;
    EsrSnapshot previous;
    EsrSnapshotDefault(&previous);
    AcquireSRWLockExclusive(&g_stateLock);
    changed = SnapshotChanged(g_snapshot, parsed);
    if (changed) {
        previous = g_snapshot;
        g_snapshot = parsed;
    } else if (!g_snapshot.valid) {
        g_snapshot = parsed;
    }
    ReleaseSRWLockExclusive(&g_stateLock);

    if (changed && logChanges) {
        char titleA[256];
        WideCharToMultiByte(CP_UTF8, 0, parsed.titleLocalized, -1, titleA, sizeof(titleA), nullptr, nullptr);
        const char* thresholdSource = parsed.liveThresholds
            ? "esr-live(2.6.2)"
            : (parsed.customThresholds ? "custom" : "default(ESR)");
        Logf("STATE xp=%lld tier=%d lang=%s title=\"%s\" thresholds=%s",
            parsed.experience, parsed.tier, parsed.language[0] ? parsed.language : "?",
            titleA, thresholdSource);
        if (previous.valid && previous.experience != parsed.experience) {
            Logf("STATE XP changed %lld -> %lld", previous.experience, parsed.experience);
        }
    }
    return true;
}

bool IsRangeReadable(const void* address, size_t length)
{
    if (!address || length == 0) return false;
    const uint8_t* begin = (const uint8_t*)address;
    const uint8_t* end = begin + length - 1;
    if (end < begin) return false;
    MEMORY_BASIC_INFORMATION first = {};
    if (VirtualQuery(begin, &first, sizeof(first)) == 0) return false;
    if (first.State != MEM_COMMIT) return false;
    if (first.Protect & (PAGE_NOACCESS | PAGE_GUARD)) return false;
    const uint8_t* firstEnd = (const uint8_t*)first.BaseAddress + first.RegionSize;
    if (end < firstEnd) return true;
    MEMORY_BASIC_INFORMATION last = {};
    if (VirtualQuery(end, &last, sizeof(last)) == 0) return false;
    if (last.State != MEM_COMMIT) return false;
    if (last.Protect & (PAGE_NOACCESS | PAGE_GUARD)) return false;
    if (last.AllocationBase != first.AllocationBase) return false;
    return true;
}

bool MatchPattern(uintptr_t base, const PatternDef& pattern)
{
    const uint8_t* address = (const uint8_t*)(base + pattern.rva);
    return IsRangeReadable(address, pattern.length) && memcmp(address, pattern.bytes, pattern.length) == 0;
}

bool ValidateSite(uintptr_t base, const SiteDef& site, uint64_t* failureMask)
{
    const uint8_t* address = (const uint8_t*)(base + site.siteRva);
    if (!IsRangeReadable(address, 5) || address[0] != 0xE8) {
        *failureMask |= 1ULL;
        return false;
    }
    int32_t rel = 0;
    memcpy(&rel, address + 1, sizeof(rel));
    uint32_t target = (uint32_t)((int64_t)site.siteRva + 5 + rel);
    if (target != site.targetRva) {
        *failureMask |= 2ULL;
        return false;
    }
    return true;
}

bool ValidateModule(uintptr_t base, uint64_t* failureMask)
{
    *failureMask = 0;
    if (!IsRangeReadable((const void*)base, 0x1000)) {
        *failureMask = 0x1000;
        return false;
    }
    const uint8_t* dos = (const uint8_t*)base;
    if (dos[0] != 'M' || dos[1] != 'Z') {
        *failureMask = 0x2000;
        return false;
    }
    uint32_t peOffset = 0;
    memcpy(&peOffset, dos + 0x3c, sizeof(peOffset));
    if (peOffset < 0x40 || peOffset > 0x1000) {
        *failureMask = 0x2001;
        return false;
    }
    const uint8_t* pe = dos + peOffset;
    if (pe[0] != 'P' || pe[1] != 'E' || pe[2] != 0 || pe[3] != 0) {
        *failureMask = 0x2002;
        return false;
    }
    uint16_t optionalMagic = 0;
    memcpy(&optionalMagic, pe + 24, sizeof(optionalMagic));
    if (optionalMagic != 0x20b) {
        *failureMask = 0x2003;
        return false;
    }
    uint32_t sizeOfImage = 0;
    memcpy(&sizeOfImage, pe + 24 + 56, sizeof(sizeOfImage));
    if (sizeOfImage < 0x130000 || sizeOfImage > 0x2000000) {
        *failureMask = 0x2004;
        return false;
    }
    g_zrImageSize = sizeOfImage;

    for (size_t i = 0; i < ARRAYSIZE(kPatterns); ++i) {
        if (!MatchPattern(base, kPatterns[i])) {
            *failureMask |= (1ULL << (8 + i));
            return false;
        }
    }
    for (size_t i = 0; i < ARRAYSIZE(kSites); ++i) {
        if (!ValidateSite(base, kSites[i], failureMask)) return false;
    }
    const size_t languageTableSize = (size_t)kLanguageBlockCount * kLanguageBlockSize;
    if (!IsRangeReadable((const void*)(base + kRvaLanguageBlocks), languageTableSize)) {
        *failureMask |= (1ULL << 24);
        return false;
    }
    for (uint32_t i = 0; i < kLanguageBlockCount; ++i) {
        uintptr_t block = base + kRvaLanguageBlocks + (uintptr_t)i * kLanguageBlockSize;
        uintptr_t code = 0;
        memcpy(&code, (const void*)block, sizeof(code));
        if (code < base || code >= base + g_zrImageSize || !IsRangeReadable((const void*)code, 2)) {
            *failureMask |= (1ULL << 25);
            return false;
        }
        for (int tier = 0; tier < kEsrTierCount; ++tier) {
            uintptr_t title = 0;
            memcpy(&title, (const void*)(block + 0x70 + (uintptr_t)tier * 8), sizeof(title));
            if (title < base || title >= base + g_zrImageSize || !IsRangeReadable((const void*)title, 2)) {
                *failureMask |= (1ULL << 25);
                return false;
            }
        }
    }
    return true;
}

void* AllocateNearModule(uintptr_t base, size_t size)
{
    SYSTEM_INFO info;
    GetSystemInfo(&info);
    const uintptr_t granularity = info.dwAllocationGranularity;
    const uintptr_t maxDistance = 0x50000000ULL; // 1.25 GiB, safely inside rel32 range
    uintptr_t minimum = (uintptr_t)info.lpMinimumApplicationAddress;
    uintptr_t maximum = (uintptr_t)info.lpMaximumApplicationAddress;
    uintptr_t low = base > maxDistance ? base - maxDistance : minimum;
    if (low < minimum) low = minimum;
    uintptr_t high = base + maxDistance;
    if (high < base || high > maximum) high = maximum;

    uintptr_t alignedBase = base & ~(granularity - 1);
    for (uintptr_t address = alignedBase + granularity; address < high; address += granularity) {
        void* result = VirtualAlloc((void*)address, size, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
        if (result) {
            intptr_t delta = (intptr_t)result - (intptr_t)base;
            if (delta > -(intptr_t)maxDistance && delta < (intptr_t)maxDistance) return result;
            VirtualFree(result, 0, MEM_RELEASE);
        }
    }
    for (uintptr_t address = alignedBase; address > low + granularity;) {
        address -= granularity;
        void* result = VirtualAlloc((void*)address, size, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
        if (result) {
            intptr_t delta = (intptr_t)result - (intptr_t)base;
            if (delta > -(intptr_t)maxDistance && delta < (intptr_t)maxDistance) return result;
            VirtualFree(result, 0, MEM_RELEASE);
        }
    }
    return nullptr;
}

bool WriteCodeBytes(void* address, const void* bytes, size_t length)
{
    DWORD oldProtect = 0;
    if (!VirtualProtect(address, length, PAGE_EXECUTE_READWRITE, &oldProtect)) return false;
    memcpy(address, bytes, length);
    FlushInstructionCache(GetCurrentProcess(), address, length);
    DWORD ignored = 0;
    VirtualProtect(address, length, oldProtect, &ignored);
    return true;
}

static void RestorePatches()
{
    if (!g_installed) return;
    for (int i = 0; i < g_patchCount; ++i) {
        const uint8_t* site = (const uint8_t*)(g_installedBase + g_patches[i].siteRva);
        if (IsRangeReadable(site, 5) && site[0] == 0xE8) {
            WriteCodeBytes((void*)(site + 1), g_patches[i].originalRel32, 4);
        }
    }
    if (g_stubPage) {
        VirtualFree(g_stubPage, 0, MEM_RELEASE);
        g_stubPage = nullptr;
    }
    Logf("PATCH restored module_base=0x%llx", (unsigned long long)g_installedBase);
    g_installed = false;
    g_installedBase = 0;
    g_patchCount = 0;
    g_cachedLanguageBase = 0;
    g_zrBase = nullptr;
}

bool InstallPatches(uintptr_t base)
{
    uint64_t failureMask = 0;
    if (!ValidateModule(base, &failureMask)) {
        uint64_t signature = failureMask | ((uint64_t)(base & 0xffff));
        if (g_lastFailureBase != base || g_lastFailureSignature != signature) {
            Logf("PATCH validation failed: unsupported ZoneRankingAsi build? module_base=0x%llx mask=0x%llx",
                (unsigned long long)base, (unsigned long long)failureMask);
            g_lastFailureBase = base;
            g_lastFailureSignature = signature;
        }
        return false;
    }

    const size_t stubSize = 16 * kWrapCount;
    void* stubPage = AllocateNearModule(base, 0x1000);
    if (!stubPage) {
        Logf("PATCH failed: cannot allocate trampoline page within rel32 range of module_base=0x%llx",
            (unsigned long long)base);
        return false;
    }
    uint8_t* page = (uint8_t*)stubPage;
    for (int i = 0; i < kWrapCount; ++i) {
        uint8_t* slot = page + i * 16;
        uint64_t target = (uint64_t)(uintptr_t)kWrappers[i];
        slot[0] = 0x48;
        slot[1] = 0xB8;
        memcpy(slot + 2, &target, sizeof(target));
        slot[10] = 0xFF;
        slot[11] = 0xE0;
        slot[12] = 0xCC;
        slot[13] = 0xCC;
        slot[14] = 0xCC;
        slot[15] = 0xCC;
    }
    FlushInstructionCache(GetCurrentProcess(), stubPage, stubSize);
    DWORD oldStubProtect = 0;
    VirtualProtect(stubPage, 0x1000, PAGE_EXECUTE_READ, &oldStubProtect);

    g_cachedLanguageBase = 0;
    g_zrBase = (void*)base;
    g_patchCount = 0;
    for (size_t i = 0; i < ARRAYSIZE(kSites); ++i) {
        const SiteDef& site = kSites[i];
        uint8_t* address = (uint8_t*)(base + site.siteRva);
        uint8_t* stub = page + (int)site.wrapper * 16;
        int64_t delta = (int64_t)(uintptr_t)stub - (int64_t)(uintptr_t)(address + 5);
        if (delta < INT32_MIN || delta > INT32_MAX) {
            Logf("PATCH failed: trampoline out of range for %s", site.name);
            g_zrBase = nullptr;
            VirtualFree(stubPage, 0, MEM_RELEASE);
            return false;
        }
        int32_t rel = (int32_t)delta;
        PatchRecord& record = g_patches[g_patchCount];
        record.siteRva = site.siteRva;
        memcpy(record.originalRel32, address + 1, sizeof(record.originalRel32));
        if (!WriteCodeBytes(address + 1, &rel, sizeof(rel))) {
            Logf("PATCH failed: cannot write code at %s (error=%lu)", site.name, GetLastError());
            for (int j = 0; j < g_patchCount; ++j) {
                uint8_t* prev = (uint8_t*)(base + g_patches[j].siteRva);
                if (IsRangeReadable(prev, 5)) WriteCodeBytes(prev + 1, g_patches[j].originalRel32, 4);
            }
            g_zrBase = nullptr;
            g_patchCount = 0;
            VirtualFree(stubPage, 0, MEM_RELEASE);
            return false;
        }
        g_patchCount++;
    }

    g_stubPage = stubPage;
    g_installedBase = base;
    g_installed = true;
    Logf("PATCH installed core=%s version=%s build=%s module_base=0x%llx image_size=0x%x stubs=0x%llx sites=%d",
        "ESRZoneRankingBridgeCore", kBridgeVersion, kBridgeBuildStage,
        (unsigned long long)base, (unsigned)g_zrImageSize, (unsigned long long)(uintptr_t)stubPage,
        (int)ARRAYSIZE(kSites));
    return true;
}

HMODULE FindZoneRankingModule(uintptr_t* outBase)
{
    const wchar_t* names[] = {L"ZoneRankingAsi.dll", L"ZoneRankingAsi.asi"};
    for (int i = 0; i < 2; ++i) {
        HMODULE module = GetModuleHandleW(names[i]);
        if (module) {
            *outBase = (uintptr_t)module;
            return module;
        }
    }
    *outBase = 0;
    return nullptr;
}

int PlayerTierIndex(const EsrSnapshot& snapshot)
{
    if (!snapshot.valid) return 0;
    int tier = snapshot.tier - 1;
    if (tier < 0) tier = 0;
    if (tier >= kEsrTierCount) tier = kEsrTierCount - 1;
    return tier;
}

uintptr_t ReadPointerUnchecked(uintptr_t address)
{
    uintptr_t value = 0;
    memcpy(&value, (const void*)address, sizeof(value));
    return value;
}

bool LanguageBlockMatches(uintptr_t languageBase, const wchar_t* title, int rankNumber, const wchar_t* fmt)
{
    const uintptr_t titleSlot = languageBase + 0x70 + (uintptr_t)(rankNumber - 1) * 8;
    if (ReadPointerUnchecked(titleSlot) != (uintptr_t)title) return false;
    if (ReadPointerUnchecked(languageBase + 0x10) != (uintptr_t)fmt) return false;
    return true;
}

bool LanguageCodeMatches(uintptr_t languageBase, const char* language)
{
    if (!language || !language[0]) return false;
    const uintptr_t pointer = ReadPointerUnchecked(languageBase);
    if (pointer < 0x10000) return false;
    char code[16] = {};
    for (size_t i = 0; i + 1 < sizeof(code); ++i) {
        char c = ((const char*)pointer)[i];
        if (c == 0) break;
        code[i] = c;
    }
    return _stricmp(code, language) == 0;
}

bool FindLanguageBase(uintptr_t base, const wchar_t* title, int rankNumber, const wchar_t* fmt, const EsrSnapshot& snapshot, uintptr_t* outLanguage)
{
    if (!title || !fmt || rankNumber < 1 || rankNumber > kEsrTierCount) return false;
    const uintptr_t cached = g_cachedLanguageBase;
    if (cached && LanguageBlockMatches(cached, title, rankNumber, fmt)) {
        if (!snapshot.valid || LanguageCodeMatches(cached, snapshot.language)) {
            *outLanguage = cached;
            return true;
        }
    }
    int matches = 0;
    uintptr_t firstMatch = 0;
    for (uint32_t i = 0; i < kLanguageBlockCount; ++i) {
        uintptr_t candidate = base + kRvaLanguageBlocks + (uintptr_t)i * kLanguageBlockSize;
        if (!LanguageBlockMatches(candidate, title, rankNumber, fmt)) continue;
        ++matches;
        if (matches == 1) firstMatch = candidate;
        if (snapshot.valid && LanguageCodeMatches(candidate, snapshot.language)) {
            g_cachedLanguageBase = candidate;
            *outLanguage = candidate;
            return true;
        }
    }
    if (matches == 1) {
        g_cachedLanguageBase = firstMatch;
        *outLanguage = firstMatch;
        return true;
    }
    return false;
}

const wchar_t* TitleFromLanguage(uintptr_t languageBase, int tierIndex)
{
    if (tierIndex < 0 || tierIndex >= kEsrTierCount) return nullptr;
    const uintptr_t titleAddress = ReadPointerUnchecked(languageBase + 0x70 + (uintptr_t)tierIndex * 8);
    if (!titleAddress) return nullptr;
    return (const wchar_t*)titleAddress;
}

void MaybePatchHints(uintptr_t languageBase, const EsrSnapshot& snapshot)
{
    if (!snapshot.valid) return;
    static const wchar_t kHintRu[] = L"\u041e\u043f\u044b\u0442 \u0438 \u0440\u0430\u043d\u0433 \u0431\u0435\u0440\u0443\u0442\u0441\u044f \u0438\u0437 ExpSystemRanks.";
    static const wchar_t kLeerRu[] = L"\u041e\u0442\u043a\u0440\u043e\u0439\u0442\u0435 \u0432\u043a\u043b\u0430\u0434\u043a\u0443 \u00ab\u0421\u0442\u0430\u0442\u0438\u0441\u0442\u0438\u043a\u0430\u00bb, \u0447\u0442\u043e\u0431\u044b \u043e\u0431\u043d\u043e\u0432\u0438\u0442\u044c \u043e\u043f\u044b\u0442 ExpSystemRanks.";
    static const wchar_t kHintEn[] = L"XP and rank come from ExpSystemRanks.";
    static const wchar_t kLeerEn[] = L"Open the Statistics tab to refresh ExpSystemRanks XP.";

    const wchar_t* hint = nullptr;
    const wchar_t* leer = nullptr;
    if (_stricmp(snapshot.language, "ru") == 0) {
        hint = kHintRu;
        leer = kLeerRu;
    } else if (_stricmp(snapshot.language, "en") == 0) {
        hint = kHintEn;
        leer = kLeerEn;
    } else {
        return;
    }

    const uintptr_t hintSlot = languageBase + 0xb0;
    const uintptr_t leerSlot = languageBase + 0xb8;
    const wchar_t* currentHint = nullptr;
    const wchar_t* currentLeer = nullptr;
    memcpy(&currentHint, (const void*)hintSlot, sizeof(currentHint));
    memcpy(&currentLeer, (const void*)leerSlot, sizeof(currentLeer));
    if (currentHint == hint && currentLeer == leer) return;

    DWORD oldProtect = 0;
    const uintptr_t protectStart = hintSlot & ~(uintptr_t)0xfff;
    const size_t protectSize = (size_t)(((hintSlot + 16 + 0xfff) & ~(uintptr_t)0xfff) - protectStart);
    if (VirtualProtect((void*)protectStart, protectSize, PAGE_READWRITE, &oldProtect)) {
        memcpy((void*)hintSlot, &hint, sizeof(hint));
        memcpy((void*)leerSlot, &leer, sizeof(leer));
        FlushInstructionCache(GetCurrentProcess(), (void*)hintSlot, 16);
        DWORD ignored = 0;
        VirtualProtect((void*)protectStart, protectSize, oldProtect, &ignored);
    }
}

bool TryInstallOnce()
{
    if (g_installed) {
        uintptr_t current = 0;
        HMODULE module = FindZoneRankingModule(&current);
        if (module && current == g_installedBase) return true;
        if (!module) {
            // The module disappeared; forget the old state and release stubs.
            if (g_stubPage) {
                VirtualFree(g_stubPage, 0, MEM_RELEASE);
                g_stubPage = nullptr;
            }
            g_patchCount = 0;
            g_installed = false;
            g_installedBase = 0;
            g_cachedLanguageBase = 0;
            g_zrBase = nullptr;
            return false;
        }
        RestorePatches();
    }
    uintptr_t base = 0;
    if (!FindZoneRankingModule(&base) || !base) return false;
    return InstallPatches(base);
}

DWORD WINAPI WorkerThread(LPVOID)
{
    Logf("CORE thread started version=%s build=%s", kBridgeVersion, kBridgeBuildStage);
    bool waitingLogged = false;
    while (InterlockedCompareExchange(&g_stop, 0, 0) == 0) {
        UpdateStateFromDisk(true);
        if (!g_installed) {
            uintptr_t base = 0;
            if (FindZoneRankingModule(&base) && base) {
                if (!waitingLogged) {
                    Logf("CORE found ZoneRankingAsi module base=0x%llx", (unsigned long long)base);
                    waitingLogged = true;
                }
                TryInstallOnce();
            } else if (!waitingLogged && !g_snapshot.valid) {
                static bool moduleWaitLogged = false;
                if (!moduleWaitLogged) {
                    Logf("CORE waiting for ZoneRankingAsi.dll / ZoneRankingAsi.asi");
                    moduleWaitLogged = true;
                }
            }
        }
        Sleep(250);
    }
    Logf("CORE thread stopping");
    return 0;
}

bool IsValidPlayerTitleSnapshot(const EsrSnapshot& snapshot)
{
    return snapshot.valid && snapshot.experience >= 0 && snapshot.tier >= 1 && snapshot.tier <= kEsrTierCount;
}

} // namespace

extern "C" __declspec(noinline) bool __fastcall BridgePointsHook(void* state, long long* out)
{
    EsrSnapshot snapshot;
    CopySnapshot(&snapshot);
    if (!IsValidPlayerTitleSnapshot(snapshot)) {
        // No usable ESR snapshot yet: preserve native ZoneRanking behavior by
        // calling the original spielerPunkte instead of returning a fake 0/false.
        typedef bool (__fastcall *PlayerPointsFn)(void*, long long*);
        const uintptr_t base = (uintptr_t)g_zrBase;
        PlayerPointsFn original = (PlayerPointsFn)(base + kRvaPlayerPoints);
        if (!base || !original) {
            if (out) *out = 0;
            return false;
        }
        return original(state, out);
    }
    if (out) *out = snapshot.experience;
    if (InterlockedCompareExchange(&g_loggedPointsHook, 1, 0) == 0) {
        Logf("HOOK player points -> ESR xp=%lld tier=%d", snapshot.experience, snapshot.tier);
    }
    return true;
}

extern "C" __declspec(noinline) void* __fastcall BridgeRowTitleHook(void* out, const wchar_t* title, int rankNumber, const wchar_t* fmt)
{
    uintptr_t base = (uintptr_t)g_zrBase;
    typedef void* (__fastcall *FormatTitleFn)(void*, const wchar_t*, int, const wchar_t*);
    FormatTitleFn original = (FormatTitleFn)(base + kRvaFormatTitle);
    if (!base || (uintptr_t)_ReturnAddress() != base + kRetRowTitle) {
        return original(out, title, rankNumber, fmt);
    }

    EsrSnapshot snapshot;
    CopySnapshot(&snapshot);
    uint8_t* callerStack = (uint8_t*)_AddressOfReturnAddress() + 8;
    void* entry = nullptr;
    memcpy(&entry, callerStack + 0x58, sizeof(entry));
    if (!entry || !IsRangeReadable(entry, 0x40)) {
        return original(out, title, rankNumber, fmt);
    }
    const bool isPlayer = *(const uint8_t*)((const uint8_t*)entry + 0x38) != 0;
    if (isPlayer && !IsValidPlayerTitleSnapshot(snapshot)) {
        // Missing/invalid ESR state: keep native ZoneRanking player title.
        return original(out, title, rankNumber, fmt);
    }
    uintptr_t languageBase = 0;
    if (!FindLanguageBase(base, title, rankNumber, fmt, snapshot, &languageBase)) {
        return original(out, title, rankNumber, fmt);
    }

    int tierIndex = 0;
    const wchar_t* newTitle = nullptr;
    wchar_t localTitle[kMaxTitleChars] = {};

    if (isPlayer) {
        tierIndex = PlayerTierIndex(snapshot);
        if (snapshot.valid && snapshot.titleLocalized[0]) {
            wcsncpy_s(localTitle, ARRAYSIZE(localTitle), snapshot.titleLocalized, _TRUNCATE);
            newTitle = localTitle;
        } else {
            newTitle = TitleFromLanguage(languageBase, tierIndex);
        }
    } else {
        long long points = 0;
        memcpy(&points, (const uint8_t*)entry + 0x30, sizeof(points));
        const int* thresholds = snapshot.valid ? snapshot.thresholds : kDefaultEsrThresholds;
        tierIndex = EsrTierIndexForPoints(points, thresholds);
        newTitle = TitleFromLanguage(languageBase, tierIndex);
    }

    if (!newTitle || !newTitle[0]) {
        return original(out, title, rankNumber, fmt);
    }
    if (InterlockedCompareExchange(&g_loggedRowHook, 1, 0) == 0) {
        Logf("HOOK row title applied player=%d tierIndex=%d rankNumber=%d", isPlayer ? 1 : 0, tierIndex, tierIndex + 1);
    }
    MaybePatchHints(languageBase, snapshot);
    return original(out, newTitle, tierIndex + 1, fmt);
}

extern "C" __declspec(noinline) void* __fastcall BridgeSummaryTitleHook(void* out, const wchar_t* title, int rankNumber, const wchar_t* fmt)
{
    uintptr_t base = (uintptr_t)g_zrBase;
    typedef void* (__fastcall *FormatTitleFn)(void*, const wchar_t*, int, const wchar_t*);
    FormatTitleFn original = (FormatTitleFn)(base + kRvaFormatTitle);
    if (!base || (uintptr_t)_ReturnAddress() != base + kRetSummaryTitle) {
        return original(out, title, rankNumber, fmt);
    }

    EsrSnapshot snapshot;
    CopySnapshot(&snapshot);
    if (!IsValidPlayerTitleSnapshot(snapshot)) {
        // Missing/invalid ESR state: keep native ZoneRanking summary title.
        return original(out, title, rankNumber, fmt);
    }
    uintptr_t languageBase = 0;
    if (!FindLanguageBase(base, title, rankNumber, fmt, snapshot, &languageBase)) {
        return original(out, title, rankNumber, fmt);
    }

    const int tierIndex = PlayerTierIndex(snapshot);
    const wchar_t* newTitle = nullptr;
    wchar_t localTitle[kMaxTitleChars] = {};
    if (snapshot.valid && snapshot.titleLocalized[0]) {
        wcsncpy_s(localTitle, ARRAYSIZE(localTitle), snapshot.titleLocalized, _TRUNCATE);
        newTitle = localTitle;
    } else {
        newTitle = TitleFromLanguage(languageBase, tierIndex);
    }
    if (!newTitle || !newTitle[0]) {
        return original(out, title, rankNumber, fmt);
    }
    if (InterlockedCompareExchange(&g_loggedSummaryHook, 1, 0) == 0) {
        Logf("HOOK summary title applied tierIndex=%d rankNumber=%d", tierIndex, tierIndex + 1);
    }
    MaybePatchHints(languageBase, snapshot);
    return original(out, newTitle, tierIndex + 1, fmt);
}

extern "C" __declspec(dllexport) void BridgeStart(void)
{
    if (InterlockedCompareExchange(&g_started, 1, 0) != 0) return;

    EsrSnapshotDefault(&g_snapshot);
    InitPaths();
    RotateLogIfNeeded();
    Logf("CORE start version=%s build=%s", kBridgeVersion, kBridgeBuildStage);

    wchar_t mutexName[128];
    _snwprintf_s(mutexName, ARRAYSIZE(mutexName), _TRUNCATE, L"Local\\ESRZoneRankingBridge_%lu", (unsigned long)GetCurrentProcessId());
    g_instanceMutex = CreateMutexW(nullptr, FALSE, mutexName);
    if (g_instanceMutex && GetLastError() == ERROR_ALREADY_EXISTS) {
        Logf("CORE duplicate instance in this process - second loader ignored");
        CloseHandle(g_instanceMutex);
        g_instanceMutex = nullptr;
        InterlockedExchange(&g_started, 0);
        return;
    }

    UpdateStateFromDisk(true);
    InterlockedExchange(&g_stop, 0);
    g_thread = CreateThread(nullptr, 0, WorkerThread, nullptr, 0, nullptr);
    if (!g_thread) {
        Logf("CORE failed to start worker thread error=%lu", GetLastError());
        InterlockedExchange(&g_started, 0);
    }
}

extern "C" __declspec(dllexport) void BridgeStop(void)
{
    InterlockedExchange(&g_stop, 1);
    if (g_thread) {
        WaitForSingleObject(g_thread, 3000);
        CloseHandle(g_thread);
        g_thread = nullptr;
    }
    RestorePatches();
    if (g_instanceMutex) {
        CloseHandle(g_instanceMutex);
        g_instanceMutex = nullptr;
    }
    Logf("CORE stopped");
    InterlockedExchange(&g_started, 0);
}

extern "C" __declspec(dllexport) int luaopen_esrbridge(void* luaState)
{
    (void)luaState;
    BridgeStart();
    return 0;
}
