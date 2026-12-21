// MG-2159 (backlog.cap_0527.ac01_choose_analysis_profile_declared_sty): the declared style picks the composite profile
// without --weights. Planted metadata only (no notes needed: the rule reads the song's records). Order: explicit,
// project preset, declared style (mgl.style), declared genre (mgl.genre), default; a declaration never selects a
// range-... profile or industrial-v2. Contract: specs/2159-mg-2159-performance-bench-system-interact/contracts/profile-choice.md.
#include "mg_test_main.h"

#include <cstdio>
#include <map>
#include <optional>
#include <string>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/analysis/profile_calibration.h"
#include "midigenesis/generators/preset_alias.h"

namespace {

#define DP_CHECK(x) do { if (!(x)) { std::printf("declared_profile_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

mg::Composition song(const std::map<std::string, std::string>& meta) {
    mg::Composition c;
    for (const auto& [k, v] : meta) c.metadata[k] = v;
    return c;
}

bool has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

}  // namespace

MG_TEST_MAIN_ARGS(declared_profile_check, int, char**) {
    using mg::analysis::chooseCompositeProfile;
    const std::string fallback = mg::gen::kPromptFallbackPreset;
    // AC-1: a declared style naming a catalogue profile picks it without --weights (fails today: default).
    auto a = chooseCompositeProfile(song({{"mgl.style", "jazz"}}), std::nullopt);
    DP_CHECK(a.profile == "jazz" && a.source == "declared_style" && has(a.note, "mgl.style") && has(a.note, "'jazz'"));
    // Surrounding spaces are trimmed.
    a = chooseCompositeProfile(song({{"mgl.style", "  ambient "}}), std::nullopt);
    DP_CHECK(a.profile == "ambient" && a.source == "declared_style");
    // Explicit weights win.
    a = chooseCompositeProfile(song({{"mgl.style", "jazz"}}), std::string("techno"));
    DP_CHECK(a.profile == "techno" && a.source == "explicit" && a.note.empty());
    // A recorded preset with a profile wins over a different declaration.
    a = chooseCompositeProfile(song({{"preset", "techno"}, {"mgl.style", "jazz"}}), std::nullopt);
    DP_CHECK(a.profile == "techno" && a.source == "project" && a.note.empty());
    // Genre only.
    a = chooseCompositeProfile(song({{"mgl.genre", "rock"}}), std::nullopt);
    DP_CHECK(a.profile == "rock" && a.source == "declared_style" && has(a.note, "mgl.genre"));
    // Style wins over genre.
    a = chooseCompositeProfile(song({{"mgl.style", "jazz"}, {"mgl.genre", "rock"}}), std::nullopt);
    DP_CHECK(a.profile == "jazz" && a.source == "declared_style");
    // Style without a profile, genre with one: the genre, and the note names the unmatched style.
    a = chooseCompositeProfile(song({{"mgl.style", "planted unknown style"}, {"mgl.genre", "rock"}}), std::nullopt);
    DP_CHECK(a.profile == "rock" && a.source == "declared_style" && has(a.note, "'planted unknown style' has no weight profile"));
    // Neither has a profile: the default, and the note names both values (never a silent fallback).
    a = chooseCompositeProfile(song({{"mgl.style", "planted style"}, {"mgl.genre", "planted genre"}}), std::nullopt);
    DP_CHECK(a.profile == fallback && a.source == "default" && has(a.note, "'planted style'") && has(a.note, "'planted genre'"));
    // Case differs: not matched.
    a = chooseCompositeProfile(song({{"mgl.style", "Jazz"}}), std::nullopt);
    DP_CHECK(a.profile == fallback && a.source == "default" && has(a.note, "'Jazz' has no weight profile"));
    // Empty or spaces only: not declared.
    a = chooseCompositeProfile(song({{"mgl.style", "   "}}), std::nullopt);
    DP_CHECK(a.profile == fallback && a.source == "default" && !has(a.note, "declared"));
    // CHART profiles are never selected from a declaration (decision 325).
    for (const std::string& chart : {std::string("range-funk"), std::string(mg::analysis::kIndustrialV2Profile)}) {
        a = chooseCompositeProfile(song({{"mgl.style", chart}}), std::nullopt);
        DP_CHECK(a.profile == fallback && a.source == "default");
        a = chooseCompositeProfile(song({{"mgl.genre", chart}}), std::nullopt);
        DP_CHECK(a.profile == fallback && a.source == "default");
    }
    // No declarations: unchanged default with the MG-895 note.
    a = chooseCompositeProfile(song({}), std::nullopt);
    DP_CHECK(a.profile == fallback && a.source == "default" && a.note == std::string("no preset recorded in the file; scored with the default profile ") + fallback);
    std::printf("declared_profile_check: OK\n");
    return 0;
}
