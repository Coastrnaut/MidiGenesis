#pragma once
// MG-1480 theme search: find every restatement of a theme in a song, in any track and voice, directly or inverted.
// Runs the unchanged MG-687 all-voices search on the theme and on its inversion (each pitch mirrored around the theme's
// first pitch, same onsets and durations, the whole inverted theme moved by octaves into 0..127 when needed) and names
// each hit's track role. Contract: specs/1480-mg-1480-evaluation-melody-and-motif-musician-interact-part-5/contracts/
// theme-search-report.md. Qt-free, offline, deterministic; the MG-680 and MG-687 reports are unchanged.
#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/analysis/development_detector.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr const char* kThemeSearchReportSchema = "midigenesis.theme_search_report.v1";
// MG-3845: version 2 needs longer fragments (themeFragmentMinimumV2); version 1 stays the default and unchanged.
inline constexpr const char* kThemeSearchReportSchemaV2 = "midigenesis.theme_search_report.v2";

struct ThemeSearchHit {
    int trackIndex = 0;
    std::string track;
    std::string role;   // roleName of the track's role
    std::string voice;  // MG-687 voice label
    int voiceOrder = 0;
    std::string family;  // "direct" or "inverted"
    std::string type;    // MG-680 type (direct); "inverted" or "inverted_<MG-680 type>" (inverted)
    bool source = false;  // only a direct hit can be the source
    int bar = 1, beat = 1, barLast = 1;
    Tick startTick = 0, endTick = 0;
    int semitones = 0;
    int matchedNotes = 0, themeNotes = 0;
};

struct ThemeSearchReport {
    int themeNotes = 0;
    Tick themeStart = 0, themeEnd = 0;
    int onsetToleranceTicks = 0;
    std::vector<ThemeSearchHit> hits;  // start tick, track index, voice order, family (direct first), type
    int version = 1;            // MG-3845: report version (1 or 2)
    int minFragmentNotes = 2;   // MG-3845: the fragment minimum the search used
    int callerMinFragmentNotes = 2;  // MG-3845: the caller's own, which version 1 uses
};

// MG-3845: the version 2 fragment minimum for a theme of n notes and a caller minimum m:
// min(n - 1, max(3, ceil(3n/4), m)). A theme of three notes or fewer has no fragments: the minimum is its length.
int themeFragmentMinimumV2(int themeNotes, int callerMinimum);

// The theme inverted around its first pitch (onsets and durations kept), moved by whole octaves into 0..127.
std::vector<Note> invertTheme(const std::vector<Note>& theme);

// Errors: development.bad_motif and development.no_top_voice, as MG-680/687.
Result<ThemeSearchReport> searchTheme(const Composition& song, const std::vector<Note>& theme, const DevelopmentOptions& options = {});
// MG-3845: reportVersion 1 = the call above; 2 = the same search with the version 2 fragment minimum (direct and
// inverted). Any other version: development.bad_version, nothing searched.
Result<ThemeSearchReport> searchTheme(const Composition& song, const std::vector<Note>& theme, const DevelopmentOptions& options,
                                      int reportVersion);

// A version 2 report adds report_version, min_fragment_notes and changes, under the v2 schema; version 1 is unchanged.
Json themeSearchReportJson(const ThemeSearchReport& report, const DevelopmentOptions& options = {});

// MG-3046: the returns of the theme in a report - every hit that restates the whole theme (any MG-680 type but fragmented,
// directly or inverted), the source excluded, in report order. Fragment hits (type fragmented or inverted_fragmented,
// fewer notes than the theme) are development, not returns; they stay in the report. The report itself is unchanged.
std::vector<ThemeSearchHit> themeReturns(const ThemeSearchReport& report);

}  // namespace mg::analysis
