#include "../src/esr_state.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

static void WriteU16(uint8_t* dst, uint16_t v) { memcpy(dst, &v, sizeof(v)); }
static void WriteU32(uint8_t* dst, uint32_t v) { memcpy(dst, &v, sizeof(v)); }

static int g_failures = 0;

static void Check(bool condition, const char* name)
{
    if (condition) {
        printf("PASS %s\n", name);
    } else {
        printf("FAIL %s\n", name);
        ++g_failures;
    }
}

static bool Parse(const char* text, EsrSnapshot* snapshot)
{
    return EsrParseStateText(text, strlen(text), snapshot);
}

int main()
{
    EsrSnapshot s;

    const char* validState =
        "format_version=1\r\n"
        "status=ready\r\n"
        "edition=UE4SS\r\n"
        "version=2.6.2\r\n"
        "language=ru\r\n"
        "experience=27107\r\n"
        "gamma_tier=8\r\n"
        "gamma_title_ru=\xD0\x9B\xD0\xB5\xD0\xB3\xD0\xB5\xD0\xBD\xD0\xB4\xD0\xB0\r\n"
        "gamma_title_en=Legend\r\n"
        "gamma_title_localized=\xD0\x9B\xD0\xB5\xD0\xB3\xD0\xB5\xD0\xBD\xD0\xB4\xD0\xB0\r\n";
    Check(Parse(validState, &s), "valid_state_parses");
    Check(s.valid && s.experience == 27107 && s.tier == 8, "valid_state_values");
    Check(strcmp(s.language, "ru") == 0, "valid_state_language");
    Check(wcscmp(s.titleLocalized, L"\u041b\u0435\u0433\u0435\u043d\u0434\u0430") == 0, "valid_state_utf8_title");

    const char* pendingState =
        "format_version=1\r\n"
        "status=pending\r\n"
        "language=ru\r\n"
        "experience=100\r\n";
    Check(!Parse(pendingState, &s), "pending_state_rejected");

    const char* missingExperience =
        "format_version=1\r\n"
        "status=ready\r\n"
        "language=ru\r\n"
        "gamma_tier=2\r\n";
    Check(!Parse(missingExperience, &s), "missing_experience_rejected");

    const char* badVersion =
        "format_version=2\r\n"
        "status=ready\r\n"
        "experience=100\r\n";
    Check(!Parse(badVersion, &s), "bad_format_version_rejected");

    const char* derivedTier =
        "format_version=1\r\n"
        "status=ready\r\n"
        "language=en\r\n"
        "experience=9500\r\n"
        "gamma_title_en=Expert\r\n";
    Check(Parse(derivedTier, &s) && s.tier == 5 && wcscmp(s.titleLocalized, L"Expert") == 0,
        "derived_tier_and_english_fallback");

    const char* customThresholds =
        "format_version=1\r\n"
        "status=ready\r\n"
        "language=ru\r\n"
        "experience=500\r\n"
        "threshold_2=100\r\n"
        "threshold_3=200\r\n"
        "threshold_4=300\r\n"
        "threshold_5=400\r\n"
        "threshold_6=600\r\n"
        "threshold_7=700\r\n"
        "threshold_8=800\r\n"
        "gamma_title_ru=\xD0\x9C\xD0\xB0\xD1\x81\xD1\x82\xD0\xB5\xD1\x80\r\n";
    Check(Parse(customThresholds, &s) && s.customThresholds, "custom_thresholds_parsed");
    Check(s.tier == 5 && s.thresholds[4] == 400 && s.thresholds[5] == 600, "custom_thresholds_tier");
    Check(wcscmp(s.titleLocalized, L"\u041c\u0430\u0441\u0442\u0435\u0440") == 0, "custom_thresholds_title");

    const char* thresholdsList =
        "format_version=1\r\n"
        "status=ready\r\n"
        "experience=250\r\n"
        "thresholds=0,100,200,300,400,500,600,700\r\n";
    Check(Parse(thresholdsList, &s) && s.customThresholds && s.tier == 3, "thresholds_list_parsed");

    const int defaultExpected[kEsrTierCount] = {0, 2000, 3000, 5000, 8000, 12000, 17000, 24000};
    Check(Parse(derivedTier, &s), "derived_tier_reparse");
    for (int i = 0; i < kEsrTierCount; ++i) {
        char name[64];
        _snprintf_s(name, sizeof(name), _TRUNCATE, "default_threshold_%d", i);
        Check(s.thresholds[i] == defaultExpected[i] && !s.customThresholds, name);
    }
    Check(EsrTierIndexForPoints(-5, kDefaultEsrThresholds) == 0, "points_negative_tier0");
    Check(EsrTierIndexForPoints(0, kDefaultEsrThresholds) == 0, "points_0_tier0");
    Check(EsrTierIndexForPoints(1999, kDefaultEsrThresholds) == 0, "points_1999_tier0");
    Check(EsrTierIndexForPoints(2000, kDefaultEsrThresholds) == 1, "points_2000_tier1");
    Check(EsrTierIndexForPoints(2999, kDefaultEsrThresholds) == 1, "points_2999_tier1");
    Check(EsrTierIndexForPoints(3000, kDefaultEsrThresholds) == 2, "points_3000_tier2");
    Check(EsrTierIndexForPoints(4999, kDefaultEsrThresholds) == 2, "points_4999_tier2");
    Check(EsrTierIndexForPoints(5000, kDefaultEsrThresholds) == 3, "points_5000_tier3");
    Check(EsrTierIndexForPoints(7999, kDefaultEsrThresholds) == 3, "points_7999_tier3");
    Check(EsrTierIndexForPoints(8000, kDefaultEsrThresholds) == 4, "points_8000_tier4");
    Check(EsrTierIndexForPoints(11999, kDefaultEsrThresholds) == 4, "points_11999_tier4");
    Check(EsrTierIndexForPoints(12000, kDefaultEsrThresholds) == 5, "points_12000_tier5");
    Check(EsrTierIndexForPoints(16999, kDefaultEsrThresholds) == 5, "points_16999_tier5");
    Check(EsrTierIndexForPoints(17000, kDefaultEsrThresholds) == 6, "points_17000_tier6");
    Check(EsrTierIndexForPoints(23999, kDefaultEsrThresholds) == 6, "points_23999_tier6");
    Check(EsrTierIndexForPoints(24000, kDefaultEsrThresholds) == 7, "points_24000_tier7");
    Check(EsrTierIndexForPoints(999999999, kDefaultEsrThresholds) == 7, "points_large_tier7");

    const char* invalidUtf8Title =
        "format_version=1\r\n"
        "status=ready\r\n"
        "experience=10\r\n"
        "language=ru\r\n"
        "gamma_title_ru=\xFF\xFE\r\n";
    Check(Parse(invalidUtf8Title, &s) && s.valid && s.titleLocalized[0] == 0, "invalid_utf8_title_safe");

    const char* noTitle =
        "format_version=1\r\n"
        "status=ready\r\n"
        "experience=10\r\n"
        "language=de\r\n";
    Check(Parse(noTitle, &s) && s.valid && s.titleLocalized[0] == 0, "missing_title_valid_for_fallback");

    // ESRNativeCore.dll 2.6.2 read-only thresholds binding (ESRZR-006).
    const size_t imageSize = 0x48000;
    uint8_t* image = (uint8_t*)calloc(1, imageSize);
    Check(image != nullptr, "native_image_alloc");
    if (image) {
        image[0] = 'M';
        image[1] = 'Z';
        WriteU32(image + 0x3c, 0x80);
        image[0x80] = 'P';
        image[0x81] = 'E';
        WriteU16(image + 0x84, 0x8664);
        WriteU32(image + 0x88, kEsrNativeThresholdsTimestamp);
        WriteU16(image + 0x80 + 24, 0x20b);
        WriteU32(image + 0x80 + 24 + 56, kEsrNativeThresholdsSizeOfImage);
        memcpy(image + kEsrNativeMagicRva, "format_version=1\r\n", 18);
        const int liveExpected[kEsrTierCount] = {0, 2000, 3000, 5000, 8000, 12000, 17000, 30000};
        memcpy(image + kEsrNativeThresholdsRva, liveExpected, sizeof(liveExpected));
        int out[kEsrTierCount] = {};
        Check(EsrReadThresholdsFromNativeImage(image, out) &&
            memcmp(out, liveExpected, sizeof(liveExpected)) == 0,
            "native_image_thresholds_read");

        WriteU32(image + 0x88, kEsrNativeThresholdsTimestamp + 1);
        int unchanged[kEsrTierCount] = {7, 7, 7, 7, 7, 7, 7, 7};
        Check(!EsrReadThresholdsFromNativeImage(image, unchanged) &&
            unchanged[0] == 7 && unchanged[7] == 7,
            "native_image_wrong_timestamp_rejected");
        WriteU32(image + 0x88, kEsrNativeThresholdsTimestamp);

        const int badThresholds[kEsrTierCount] = {0, 2000, 3000, 5000, 8000, 12000, 17000, 17000};
        memcpy(image + kEsrNativeThresholdsRva, badThresholds, sizeof(badThresholds));
        Check(!EsrReadThresholdsFromNativeImage(image, out), "native_image_non_increasing_rejected");

        memcpy(image + kEsrNativeThresholdsRva, liveExpected, sizeof(liveExpected));
        image[kEsrNativeMagicRva] = 'X';
        Check(!EsrReadThresholdsFromNativeImage(image, out), "native_image_magic_mismatch_rejected");
        free(image);
    }

    const int legend30000[kEsrTierCount] = {0, 2000, 3000, 5000, 8000, 12000, 17000, 30000};
    Check(EsrTierIndexForPoints(24000, legend30000) == 6, "custom_legend_24000_master_tier6");
    Check(EsrTierIndexForPoints(29493, legend30000) == 6, "custom_legend_29493_master_tier6");
    Check(EsrTierIndexForPoints(29999, legend30000) == 6, "custom_legend_29999_master_tier6");
    Check(EsrTierIndexForPoints(30000, legend30000) == 7, "custom_legend_30000_legend_tier7");

    printf("RESULT failures=%d\n", g_failures);
    return g_failures == 0 ? 0 : 1;
}
