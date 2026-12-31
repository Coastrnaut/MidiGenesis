#pragma once
// MG-3831: how often a theme or the hook comes back, read from the played notes and not from their tags. A place is one
// statement of a recorded theme, of the declared hook or of an unnamed figure in the melody line of a part (the highest
// note at each start): the same intervals, in place, moved by a constant number of semitones or moved along the scale, in
// the same rhythm at the recorded, half or double speed. The hook is the one marked by hand (song metadata `hook.mark`),
// else a recorded theme named as hook, else the first recorded theme. The metrics longform.theme_recurrence,
// song.hook_recurrence and song.hook_distinctiveness are unchanged (they feed scores). Not a quality judgement.
// Read-only apart from the mark, deterministic, offline, Qt-free. Contract:
// specs/3831-mg-3831-theme-recurrence-from-notes/contracts/hook-recurrence.md.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr const char* kHookRecurrenceSchema = "mg.hook_recurrence/1";
inline constexpr const char* kHookMarkMetadata = "hook.mark";  // "<track id>:<first bar>:<end bar>", bars from 0
inline constexpr int kHookMarkMinNotes = 3;
inline constexpr int kFigureMinNotes = 5;
inline constexpr int kFigureMaxNotes = 16;
inline constexpr std::size_t kFiguresShown = 32;

struct HookMark {
    StableId track = 0;
    int startBar = 0;  // from 0
    int endBar = 0;    // not included
    bool operator==(const HookMark&) const = default;
};

struct HookPlace {
    int track = -1;  // index into Composition::tracks
    Tick start = 0;
    Tick end = 0;     // end of the last note
    int section = -1;  // section holding the start; -1 without one
    std::vector<StableId> noteIds;
    std::optional<int> semitones;  // constant shift from the reference; empty when moved along the scale
    bool tagged = false;           // every note carries the theme's tag (for a mark or a figure: any tag)
    // MG-3047: "exact" or "transformed" against the reference place (the marked place for a marked hook, otherwise the
    // earliest); the changes in a fixed order (transposed, moved_in_scale, quarter_speed, half_speed,
    // double_speed, four_times_speed, timing_shifted,
    // durations_changed), empty when exact. Shown only on request.
    std::string recall;
    std::vector<std::string> changes;
    bool reference = false;
};

struct ThemeRecurrence {
    std::string theme;
    int themeNotes = 0;
    bool checkable = false;
    std::string reason;  // why it is not checkable
    std::vector<HookPlace> places;
    int sectionsWithTheme = 0;
    std::optional<double> realisedIntervalRecurrence;  // sections with a place / sections; empty without sections
};

enum class HookSource { Marked, ThemeNamedHook, FirstTheme, None };
enum class HookState { Measured, NotDeclared, MarkEmpty, NotPlayed };

struct DeclaredHook {
    HookSource source = HookSource::None;
    HookState state = HookState::NotDeclared;
    std::string theme;             // when the hook is a recorded theme
    std::optional<HookMark> mark;  // when the hook is marked
    std::vector<HookPlace> places;
    int sectionsWithHook = 0;
    std::optional<double> recurrence;       // sections with a place / sections
    std::optional<double> returnMatch;      // mean best interval match in the later sections of the same type, 0..1
    std::optional<double> distinctiveness;  // 1 - best interval match in the rest of the same part, 0..1
};

struct RepeatedFigure {
    int track = -1;
    int notes = 0;
    std::vector<HookPlace> places;  // two or more
};

enum class FigureOutcome { Repeated, NotRepeated, Unknown };

struct HookRecurrenceReport {
    int sectionCount = 0;
    std::vector<ThemeRecurrence> themes;  // recorded order
    DeclaredHook hook;
    FigureOutcome outcome = FigureOutcome::Unknown;
    std::string reason;                   // why the outcome is unknown
    std::vector<RepeatedFigure> figures;  // at most kFiguresShown
    int figuresTotal = 0;
};

HookRecurrenceReport hookRecurrence(const Composition& c);

// MG-3323 (DRAFT-03d): does each recorded theme, and the measured hook, come back in the notes? Found when a place starts
// in a bar after the last bar of the first place (the earliest; ties: lower track); bars are the 1-based bars of the later
// places. Tags never count: places are read from the pitches and rhythm. Contract:
// specs/3323-mg-3323-full-review-group-draft-03d/contracts/returns.md. In hookRecurrenceJson as "returns".
struct ReturnEntry {
    std::string name;  // theme name, or "hook"
    std::string kind;  // "theme" or "hook"
    bool found = false;
    std::vector<int> bars;              // 1-based, unique, ascending; empty when not found
    std::vector<std::string> searched;  // section types of the song, once each, in song order
    std::string summary;  // "found in bars 17-18", "not found; searched verse, chorus", "not found; searched the whole
                          // song", "not checked: <reason>"
};
std::vector<ReturnEntry> planReturns(const Composition& c, const HookRecurrenceReport& report);
Json hookRecurrenceJson(const Composition& c, const HookRecurrenceReport& report);
// MG-3047: with `recall`, every place adds recall, changes and reference, and each checkable theme, the declared hook and
// each figure adds recall_counts {exact, transformed}. Without it, the two-argument form's output.
Json hookRecurrenceJson(const Composition& c, const HookRecurrenceReport& report, bool recall);
// MG-3047: recomputes every label and count of a report made with recall from its places' note_ids; refuses any
// difference with recurrence.recall_mismatch.
Status validateRecallLabels(const Composition& c, const Json& report);

// The stored mark; empty when there is none or its text cannot be read.
std::optional<HookMark> hookMarkOf(const Composition& c);
// Marks bars [startBar, endBar) of one pitched part as the hook; replaces an earlier mark and changes no note. Errors,
// nothing changed: hook.mark_track, hook.mark_range, hook.mark_notes.
Status markHook(Composition& c, StableId track, int startBar, int endBar);
void clearHookMark(Composition& c);

}  // namespace mg::analysis
