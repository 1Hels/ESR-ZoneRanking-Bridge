#pragma once

#include <stddef.h>
#include <stdint.h>

constexpr int kEsrTierCount = 8;
constexpr int kMaxLanguageChars = 16;
constexpr int kMaxTitleChars = 96;
constexpr int kMaxTitleUtf8Bytes = 256;

extern const int kDefaultEsrThresholds[kEsrTierCount];

struct EsrSnapshot {
    bool valid;
    bool customThresholds;
    long long experience;
    int tier; // 1..8 (ESR gamma_tier)
    int thresholds[kEsrTierCount];
    char language[kMaxLanguageChars];
    char titleUtf8[kMaxTitleUtf8Bytes];
    wchar_t titleLocalized[kMaxTitleChars];
};

void EsrSnapshotDefault(EsrSnapshot* snapshot);

// Parses the contents of ExpSystemRanks_State.txt.
// Returns true only for format_version=1, status=ready, a valid experience
// value and a usable tier (gamma_tier or derived from optional thresholds).
bool EsrParseStateText(const char* text, size_t length, EsrSnapshot* snapshot);

// NPC/leaderboard title tier index (0..7) for a point value.
int EsrTierIndexForPoints(long long points, const int thresholds[kEsrTierCount]);
