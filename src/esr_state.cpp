#include "esr_state.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <errno.h>
#include <stdlib.h>
#include <string.h>

const int kDefaultEsrThresholds[kEsrTierCount] = {0, 2000, 3000, 5000, 8000, 12000, 17000, 24000};

static bool ReadableRange(const void* address, size_t length)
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

static bool ReadableCopy(const void* address, void* out, size_t length)
{
    if (!ReadableRange(address, length)) return false;
    memcpy(out, address, length);
    return true;
}

bool EsrReadThresholdsFromNativeImage(const void* moduleBase, int out[kEsrTierCount])
{
    if (!moduleBase || !out) return false;
    const uint8_t* base = (const uint8_t*)moduleBase;

    uint8_t dos[0x40] = {};
    if (!ReadableCopy(base, dos, sizeof(dos))) return false;
    if (dos[0] != 'M' || dos[1] != 'Z') return false;
    uint32_t peOffset = 0;
    memcpy(&peOffset, dos + 0x3c, sizeof(peOffset));
    if (peOffset < 0x40 || peOffset > 0x1000 || (peOffset & 3u) != 0) return false;

    uint8_t nt[0x58] = {};
    if (!ReadableCopy(base + peOffset, nt, sizeof(nt))) return false;
    if (nt[0] != 'P' || nt[1] != 'E' || nt[2] != 0 || nt[3] != 0) return false;
    uint16_t machine = 0;
    memcpy(&machine, nt + 4, sizeof(machine));
    if (machine != 0x8664) return false;
    uint32_t timestamp = 0;
    memcpy(&timestamp, nt + 8, sizeof(timestamp));
    uint16_t optionalMagic = 0;
    memcpy(&optionalMagic, nt + 24, sizeof(optionalMagic));
    if (optionalMagic != 0x20b) return false;
    uint32_t sizeOfImage = 0;
    memcpy(&sizeOfImage, nt + 24 + 56, sizeof(sizeOfImage));
    if (timestamp != kEsrNativeThresholdsTimestamp ||
        sizeOfImage != kEsrNativeThresholdsSizeOfImage) {
        return false;
    }

    const char kFormatMagic[] = "format_version=1\r\n";
    char magic[sizeof(kFormatMagic)] = {};
    if (!ReadableCopy(base + kEsrNativeMagicRva, magic, sizeof(kFormatMagic) - 1)) return false;
    if (memcmp(magic, kFormatMagic, sizeof(kFormatMagic) - 1) != 0) return false;

    int values[kEsrTierCount] = {};
    int confirm[kEsrTierCount] = {};
    if (!ReadableCopy(base + kEsrNativeThresholdsRva, values, sizeof(values))) return false;
    if (!ReadableCopy(base + kEsrNativeThresholdsRva, confirm, sizeof(confirm))) return false;
    if (memcmp(values, confirm, sizeof(values)) != 0) return false;
    if (values[0] != 0) return false;
    for (int i = 1; i < kEsrTierCount; ++i) {
        if (values[i] <= values[i - 1] || values[i] > 100000000) return false;
    }
    for (int i = 0; i < kEsrTierCount; ++i) out[i] = values[i];
    return true;
}

static void CopyAscii(char* dst, size_t dstSize, const char* src, size_t srcLen)
{
    if (dstSize == 0) return;
    size_t n = srcLen < dstSize - 1 ? srcLen : dstSize - 1;
    memcpy(dst, src, n);
    dst[n] = 0;
}

static void TrimRange(const char*& begin, const char*& end)
{
    while (begin < end && (unsigned char)*begin <= 0x20) ++begin;
    while (end > begin && (unsigned char)end[-1] <= 0x20) --end;
}

static bool EqualsKey(const char* begin, const char* end, const char* key)
{
    size_t n = (size_t)(end - begin);
    return strlen(key) == n && memcmp(begin, key, n) == 0;
}

static bool ParseInt64(const char* begin, const char* end, long long* out)
{
    TrimRange(begin, end);
    if (begin == end) return false;
    char buf[64];
    size_t n = (size_t)(end - begin);
    if (n >= sizeof(buf)) return false;
    memcpy(buf, begin, n);
    buf[n] = 0;
    errno = 0;
    char* parsedEnd = nullptr;
    long long value = strtoll(buf, &parsedEnd, 10);
    if (errno != 0 || parsedEnd != buf + n) return false;
    *out = value;
    return true;
}

static bool ParseThresholdList(const char* begin, const char* end, int out[kEsrTierCount])
{
    TrimRange(begin, end);
    if (begin == end) return false;
    int values[kEsrTierCount] = {};
    int count = 0;
    const char* p = begin;
    while (p <= end && count < kEsrTierCount) {
        const char* comma = p;
        while (comma < end && *comma != ',') ++comma;
        long long v = 0;
        if (!ParseInt64(p, comma, &v) || v < 0 || v > 2000000000LL) return false;
        values[count++] = (int)v;
        if (comma == end) break;
        p = comma + 1;
    }
    if (count != kEsrTierCount) return false;
    if (values[0] != 0) return false;
    for (int i = 1; i < kEsrTierCount; ++i) {
        if (values[i] <= values[i - 1]) return false;
    }
    for (int i = 0; i < kEsrTierCount; ++i) out[i] = values[i];
    return true;
}

static void ConvertTitleToWide(const char* utf8, wchar_t* out, size_t outCount)
{
    if (outCount == 0) return;
    out[0] = 0;
    if (!utf8 || !utf8[0]) return;
    int len = (int)strlen(utf8);
    if (len <= 0) return;
    int written = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, utf8, len, out, (int)outCount - 1);
    if (written <= 0) {
        out[0] = 0;
        return;
    }
    out[written] = 0;
    while (written > 0 && (out[written - 1] == L' ' || out[written - 1] == L'\t')) {
        out[--written] = 0;
    }
}

void EsrSnapshotDefault(EsrSnapshot* snapshot)
{
    if (!snapshot) return;
    memset(snapshot, 0, sizeof(*snapshot));
    snapshot->valid = false;
    snapshot->customThresholds = false;
    snapshot->liveThresholds = false;
    snapshot->experience = 0;
    snapshot->tier = 1;
    for (int i = 0; i < kEsrTierCount; ++i) snapshot->thresholds[i] = kDefaultEsrThresholds[i];
}

int EsrTierIndexForPoints(long long points, const int thresholds[kEsrTierCount])
{
    if (!thresholds) thresholds = kDefaultEsrThresholds;
    if (points < 0) points = 0;
    int index = 0;
    for (int i = 1; i < kEsrTierCount; ++i) {
        if (points >= (long long)thresholds[i]) index = i;
        else break;
    }
    return index;
}

bool EsrParseStateText(const char* text, size_t length, EsrSnapshot* snapshot)
{
    if (!text || !snapshot || length == 0 || length > 256 * 1024) return false;

    EsrSnapshot result;
    EsrSnapshotDefault(&result);

    bool haveFormat = false;
    bool formatOk = false;
    bool haveStatus = false;
    bool statusReady = false;
    bool haveExperience = false;
    long long experience = 0;
    bool haveGammaTier = false;
    int gammaTier = 0;

    int thresholds[kEsrTierCount];
    for (int i = 0; i < kEsrTierCount; ++i) thresholds[i] = kDefaultEsrThresholds[i];
    bool customProvided = false;
    bool customInvalid = false;

    char language[kMaxLanguageChars] = {};
    char titleLocalized[kMaxTitleUtf8Bytes] = {};
    char titleRu[kMaxTitleUtf8Bytes] = {};
    char titleEn[kMaxTitleUtf8Bytes] = {};

    size_t offset = 0;
    if (length >= 3 && (unsigned char)text[0] == 0xEF && (unsigned char)text[1] == 0xBB && (unsigned char)text[2] == 0xBF) {
        offset = 3;
    }

    while (offset < length) {
        size_t lineEnd = offset;
        while (lineEnd < length && text[lineEnd] != '\n') ++lineEnd;
        const char* lineBegin = text + offset;
        const char* lineStop = text + lineEnd;
        if (lineStop > lineBegin && lineStop[-1] == '\r') --lineStop;

        const char* eq = lineBegin;
        while (eq < lineStop && *eq != '=') ++eq;
        if (eq < lineStop) {
            const char* keyBegin = lineBegin;
            const char* keyEnd = eq;
            const char* valBegin = eq + 1;
            const char* valEnd = lineStop;
            TrimRange(keyBegin, keyEnd);
            const char* valTrimBegin = valBegin;
            const char* valTrimEnd = valEnd;
            TrimRange(valTrimBegin, valTrimEnd);

            if (EqualsKey(keyBegin, keyEnd, "format_version")) {
                haveFormat = true;
                formatOk = EqualsKey(valTrimBegin, valTrimEnd, "1");
            } else if (EqualsKey(keyBegin, keyEnd, "status")) {
                haveStatus = true;
                statusReady = EqualsKey(valTrimBegin, valTrimEnd, "ready");
            } else if (EqualsKey(keyBegin, keyEnd, "experience")) {
                long long v = 0;
                if (ParseInt64(valTrimBegin, valTrimEnd, &v) && v >= 0) {
                    haveExperience = true;
                    experience = v;
                }
            } else if (EqualsKey(keyBegin, keyEnd, "gamma_tier")) {
                long long v = 0;
                if (ParseInt64(valTrimBegin, valTrimEnd, &v) && v >= 1 && v <= kEsrTierCount) {
                    haveGammaTier = true;
                    gammaTier = (int)v;
                }
            } else if (EqualsKey(keyBegin, keyEnd, "language")) {
                CopyAscii(language, sizeof(language), valTrimBegin, (size_t)(valTrimEnd - valTrimBegin));
            } else if (EqualsKey(keyBegin, keyEnd, "gamma_title_localized")) {
                CopyAscii(titleLocalized, sizeof(titleLocalized), valTrimBegin, (size_t)(valTrimEnd - valTrimBegin));
            } else if (EqualsKey(keyBegin, keyEnd, "gamma_title_ru")) {
                CopyAscii(titleRu, sizeof(titleRu), valTrimBegin, (size_t)(valTrimEnd - valTrimBegin));
            } else if (EqualsKey(keyBegin, keyEnd, "gamma_title_en")) {
                CopyAscii(titleEn, sizeof(titleEn), valTrimBegin, (size_t)(valTrimEnd - valTrimBegin));
            } else if (EqualsKey(keyBegin, keyEnd, "thresholds")) {
                int parsed[kEsrTierCount] = {};
                customProvided = true;
                if (ParseThresholdList(valBegin, valEnd, parsed)) {
                    for (int i = 0; i < kEsrTierCount; ++i) thresholds[i] = parsed[i];
                } else {
                    customInvalid = true;
                }
            } else if ((size_t)(keyEnd - keyBegin) > 10 && memcmp(keyBegin, "threshold_", 10) == 0) {
                long long indexValue = 0;
                if (ParseInt64(keyBegin + 10, keyEnd, &indexValue) && indexValue >= 1 && indexValue <= kEsrTierCount) {
                    long long v = 0;
                    if (ParseInt64(valTrimBegin, valTrimEnd, &v) && v >= 0 && v <= 2000000000LL) {
                        customProvided = true;
                        thresholds[indexValue - 1] = (int)v;
                    } else {
                        customInvalid = true;
                    }
                }
            }
        }
        offset = lineEnd < length ? lineEnd + 1 : length;
    }

    if (!haveFormat || !formatOk || !haveStatus || !statusReady || !haveExperience) return false;

    if (customProvided && !customInvalid) {
        bool valid = thresholds[0] == 0;
        for (int i = 1; i < kEsrTierCount && valid; ++i) {
            if (thresholds[i] <= thresholds[i - 1]) valid = false;
        }
        if (valid) {
            result.customThresholds = true;
        } else {
            for (int i = 0; i < kEsrTierCount; ++i) thresholds[i] = kDefaultEsrThresholds[i];
        }
    } else if (customProvided && customInvalid) {
        for (int i = 0; i < kEsrTierCount; ++i) thresholds[i] = kDefaultEsrThresholds[i];
    }

    for (int i = 0; i < kEsrTierCount; ++i) result.thresholds[i] = thresholds[i];
    result.experience = experience;
    result.tier = haveGammaTier ? gammaTier : EsrTierIndexForPoints(experience, thresholds) + 1;
    CopyAscii(result.language, sizeof(result.language), language, strlen(language));

    const char* selectedTitle = titleLocalized;
    if (!selectedTitle[0]) {
        if (_stricmp(result.language, "ru") == 0 && titleRu[0]) selectedTitle = titleRu;
        else if (titleEn[0]) selectedTitle = titleEn;
        else if (titleRu[0]) selectedTitle = titleRu;
    }
    CopyAscii(result.titleUtf8, sizeof(result.titleUtf8), selectedTitle, strlen(selectedTitle));
    ConvertTitleToWide(result.titleUtf8, result.titleLocalized, kMaxTitleChars);

    result.valid = true;
    *snapshot = result;
    return true;
}
