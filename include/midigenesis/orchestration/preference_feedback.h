#pragma once
// Preference feedback (MG-504). Contract: specs/504-mg-504-preference-feedback/contracts/preference-feedback.md.
// The person's pairwise choices between two stored candidates (MG-363) of the same task - first preferred, second
// preferred or no preference - with an optional reason (<= 500 bytes). Each choice is one append-only person record in
// the song workspace (candidate.preference event, subject = the task). Resetting appends one candidate.preference.reset
// record: earlier choices of that task stop being shown or used (summaries, MG-506 ranking) while every candidate,
// version, annotation and the music stay exactly as they were. Choices are local only: no network path, never part of a
// role context or provider payload (a person may include reasons explicitly in a revision request, MG-505). The summary
// counts choices per candidate and fits the local Bradley-Terry model (MG-283) on the active choices with its
// sufficiency label; it is the person's stated preference among these candidates, not a quality measure. Part of
// mg_core: no Qt, no network.
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/analysis/preference.h"
#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/task_lifecycle.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

inline constexpr const char* kPreferenceEventSchema = "mg.candidate.preference/1";
inline constexpr const char* kPreferenceEvent = "candidate.preference";
inline constexpr const char* kPreferenceResetSchema = "mg.candidate.preference.reset/1";
inline constexpr const char* kPreferenceResetEvent = "candidate.preference.reset";
inline constexpr std::size_t kMaxPreferenceReasonBytes = 500;
// MG-2546 (contract specs/2546-mg-2546-extends-mg-504-preference-feedback/contracts/section-preference.md): a choice may
// name one section of the song (its exact label, present in both takes) instead of the whole take. Stored as an optional
// `section` field only when set, so whole-take payloads and old records are unchanged; a record without it is a
// whole-take choice. Whole-take readers see only whole-take choices; a reset retires both.
inline constexpr std::size_t kMaxPreferenceSectionBytes = 64;
inline constexpr const char* kPreferenceResetNotice =
    "Reset stops the earlier choices of this task from being shown or used. Every candidate and the music are kept. The "
    "earlier choices stay in the song's history and in backups or exports made before.";

enum class PreferenceChoice { First, Second, NoPreference };
std::string_view preferenceChoiceName(PreferenceChoice c);  // first | second | no_preference

struct PreferenceInput {
    std::string first, second;  // candidate record hashes of the same task, distinct
    PreferenceChoice choice = PreferenceChoice::First;
    std::string reason;  // optional, <= 500 bytes, one paragraph
    std::string section;  // MG-2546: optional section label ("" = the whole take)
};

struct PreferenceRecord {
    std::string id;  // event id
    ws::TaskId task;
    std::string first, second;
    PreferenceChoice choice = PreferenceChoice::First;
    std::string reason;
    ws::UtcTime at;
    std::string section;  // MG-2546: "" = a whole-take choice
    std::string preferred() const;  // record hash, "" for no preference
};

// Errors: orch.preference.not_permitted, ws.service.read_only, orch.preference.same, orch.preference.task (different
// tasks), orch.preference.reason, orch.preference.section (MG-2546: label over 64 bytes, with a line break, or not a
// section of both takes), cand.*, ws.store.*.
Result<PreferenceRecord> recordPreference(ws::WorkspaceService& song, ws::IdGenerator& ids, const PreferenceInput& input, const TaskActor& actor,
                                          ws::UtcTime at);

// MG-4175 (contract specs/4175-mg-4175-damaged-preference-event/contracts/preference-damage.md): a stored choice record of
// the task that this build cannot read as a choice. Readers leave it out instead of failing; the summary and the panel
// name it; a reset retires it. Nothing is deleted or rewritten.
struct DamagedPreference {
    std::string id;      // event id
    std::string reason;  // not readable data | not a choice record | format <label> is not readable by this build |
                         // unknown choice value '<v>' (at most 64 bytes of a stored value are quoted)
};

struct PreferenceReset {
    std::string id;
    ws::TaskId task;
    std::size_t retired = 0;  // active choices no longer used
    ws::UtcTime at;
    std::size_t retiredDamaged = 0;  // MG-4175: damaged entries of the window the reset closed
};
// Errors: orch.preference.not_permitted, ws.service.read_only, orch.preference.noop (neither an active choice nor a damaged
// entry after the latest reset; MG-4175), ws.store.*. The reset record gains `retired_damaged` only when above 0.
Result<PreferenceReset> resetPreferences(ws::WorkspaceService& song, ws::IdGenerator& ids, const ws::TaskId& task, const TaskActor& actor,
                                         ws::UtcTime at);

// Active whole-take choices of the task (after its latest reset), oldest first; a damaged entry is left out (MG-4175).
// Errors: ws.store.*.
Result<std::vector<PreferenceRecord>> activePreferences(ws::WorkspaceService& song, const ws::TaskId& task);
// MG-2546: active choices of one section of the task (exact label), oldest first. Errors: as activePreferences.
Result<std::vector<PreferenceRecord>> activeSectionPreferences(ws::WorkspaceService& song, const ws::TaskId& task, std::string_view section);
// Resets of the task, oldest first.
Result<std::vector<PreferenceReset>> preferenceResets(ws::WorkspaceService& song, const ws::TaskId& task);
// MG-4175: the damaged entries of the task after its latest reset, oldest first. Errors: ws.store.*.
Result<std::vector<DamagedPreference>> damagedPreferences(ws::WorkspaceService& song, const ws::TaskId& task);

struct CandidatePreferenceTally {
    std::string candidate;
    int chosen = 0, notChosen = 0, noPreference = 0;
};
struct PreferenceSummary {
    ws::TaskId task;
    std::vector<CandidatePreferenceTally> tallies;  // candidates of the task in storage order (with or without choices)
    std::size_t choices = 0;
    pref::PreferenceFit fit;  // Bradley-Terry on the active choices (provenance user)
    std::string text;         // counts, sufficiency and the data label in plain words
    // MG-4175: damaged entries after the latest reset, left out of the counts; the text names them only when present.
    std::vector<DamagedPreference> damaged;
};
// Errors: as activePreferences, cand.*, pref.*. MG-2546: `section` empty = whole-take choices (the MG-504 summary);
// otherwise that section's choices, and the text names the section.
Result<PreferenceSummary> preferenceSummary(ws::WorkspaceService& song, const ws::TaskId& task, const pref::FitOptions& options = {},
                                            std::string_view section = {});

}  // namespace mg::orch
