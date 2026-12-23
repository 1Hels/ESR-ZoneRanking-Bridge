#pragma once

#include <stddef.h>
#include <stdint.h>

constexpr int kEsrTierCount = 8;
constexpr int kMaxLanguageChars = 16;
constexpr int kMaxTitleChars = 96;
constexpr int kMaxTitleUtf8Bytes = 256;

extern const int kDefaultEsrThresholds[kEsrTierCount];

// Exact ESRNativeCore.dll 2.6.2 (build 2026-12-11, SHA256 e71329bf...) read-only
// binding used when ExpSystemRanks_State.txt has no threshold fields.
constexpr uint32_t kEsrNativeThresholdsTimestamp = 0xCCF761E0u;
constexpr uint32_t kEsrNativeThresholdsSizeOfImage = 0x64C000u;
constexpr uint32_t kEsrNativeThresholdsRva = 0x470D0u;
constexpr uint32_t kEsrNativeMagicRva = 0x44A54u;

struct EsrSnapshot {
    bool valid;
    bool customThresholds;
    bool liveThresholds;
    long long experience;
    int tier; // 1..8 (ESR gamma_tier)
    int thresholds[kEsrTierCount];
    char language[kMaxLanguageChars];
    char titleUtf8[kMaxTitleUtf8Bytes];
    wchar_t titleLocalized[kMaxTitleChars];
};

void EsrSnapshotDefault(EsrSnapshot* snapshot);

// Reads effective ESR rank thresholds from a loaded ESRNativeCore.dll image.
// Validates the exact supported 2.6.2 build fingerprint and threshold
// invariants; never writes to the module. Returns false on any mismatch.
bool EsrReadThresholdsFromNativeImage(const void* moduleBase, int out[kEsrTierCount]);

// Parses the contents of ExpSystemRanks_State.txt.
// Returns true only for format_version=1, status=ready, a valid experience
// value and a usable tier (gamma_tier or derived from optional thresholds).
bool EsrParseStateText(const char* text, size_t length, EsrSnapshot* snapshot);

// NPC/leaderboard title tier index (0..7) for a point value.
int EsrTierIndexForPoints(long long points, const int thresholds[kEsrTierCount]);
