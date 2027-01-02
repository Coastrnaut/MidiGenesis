// MG-3573: an MG Chart as a song in the one workspace. The version's score is the MG-3571 expansion; the exact source
// text, its SHA-256, the dialect, the timing rules and the writer live in the score metadata, so the version's content
// hash covers them. Placement edits change only the edited bytes of the text. checkAiChartNotes is the owner's rule of
// 13 Dec 23:30, called by WorkspaceService's commit checks: notes the AI wrote are never overwritten by an engine
// unless the person accepted the change as a proposal. Qt-free, offline.
#pragma once

#include <string>
#include <string_view>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"

namespace mg::ws::chartproj {

inline constexpr const char* kSourceKey = "mgchart.source";
inline constexpr const char* kSourceShaKey = "mgchart.source_sha256";
inline constexpr const char* kDialectKey = "mgchart.dialect";
inline constexpr const char* kTimingKey = "mgchart.timing";
inline constexpr const char* kVersionKey = "mgchart.version";  // MG-3599: "2" for version-2 charts, absent for version 1
inline constexpr const char* kWriterKey = "mgchart.writer";
inline constexpr const char* kBuildDateKey = "mgchart.build_date";
inline constexpr const char* kProtectedCode = "ws.service.ai_notes_protected";

// Errors: chart.project.writer (empty writer), the build's code (chart.expand.*), ws.envelope.*.
Result<RevisionEnvelope> chartEnvelope(std::string_view text, chart::Dialect dialect, const std::string& writer,
                                       const chart::ExpandOptions& options = {});
// One version on `branch` from the chart: kind manual_edit, reason "MG Chart import". Nothing is stored on error.
// MG-4146: with `provider` (a model's chart the person applies) the version is the person's approval naming that model.
// MG-4929: with `baseToken` it is stored only on that version, otherwise ws.service.stale; empty: on the newest one.
Result<CommitResult> importChart(WorkspaceService& service, std::string_view branch, std::string_view text, chart::Dialect dialect,
                                 const std::string& writer, const Actor& caller, const chart::ExpandOptions& options = {},
                                 const std::optional<ProviderRef>& provider = std::nullopt, const std::string& baseToken = {});
// The kept source text of a chart score; chart.project.no_source when the score is not a chart version.
Result<std::string> chartSourceOf(const Composition& score);

// Sets `key` (up | vel) of the placement `placementId` ("s<section>.l<statement>.p<position>") to `value`: the value of
// an existing key= word is replaced, otherwise " key=value" is appended to the placement. Every other byte stays.
// Errors: chart.project.option, chart.project.no_occurrence, chart.project.unsupported_text (a line the reader splits
// differently from LF / CRLF / CR).
Result<std::string> setPlacementOption(std::string_view text, chart::Dialect dialect, std::string_view placementId, std::string_view key,
                                       int value);
struct PatternCopy {
    std::string text;
    std::string name;  // "<pattern>_<n>"
};
// A verbatim copy of the placement's pattern definition, inserted right after it under "<pattern>_<n>" (smallest
// unused n from 2); only the placement's pattern word is renamed. Errors: as setPlacementOption.
Result<PatternCopy> copyPatternForPlacement(std::string_view text, chart::Dialect dialect, std::string_view placementId);

// Saves edited chart text as a new version of `branch` (kind manual_edit by `caller`), keeping the head's dialect,
// writer and build date. Errors: chart.project.no_source, chart.project.problems (the edited text reads with more
// problems than the head's text), the build's code, the commit's errors.
Result<CommitResult> commitChartEdit(WorkspaceService& service, std::string_view branch, std::string_view newText, const Actor& caller,
                                     std::string reason = "MG Chart edit");

// MG-4378: true for a song whose AI writer is recorded: the notes the AI wrote are protected in it (checkAiChartNotes).
bool holdsAiNotes(const Composition& song);

// The owner's rule: ok, or ws.service.ai_notes_protected when the change alters, moves or removes a note the AI wrote
// (motif id "chart:..." in a score with mgchart.writer; every note when that score has no chart text, as after an accepted
// plan) and is none of: the person's approval or merge; undo, redo or
// restore; the person's chart edit (the new score keeps chart provenance with a different source hash); an
// interactive person's manual or lock edit; MG-4447: the agent_patch of the run writer that stores its first song on the
// person's run's own draft line (`ownRunsFirstSong`, decided by the workspace service); MG-4378: the plan that the person
// applied in the studio (`personAccepts`: mgl_compile by an interactive person, the writer's name kept).
Status checkAiChartNotes(const Composition& base, const Composition& proposed, ChangeKind kind, const Actor& caller,
                         bool ownRunsFirstSong = false, bool personAccepts = false);

}  // namespace mg::ws::chartproj
