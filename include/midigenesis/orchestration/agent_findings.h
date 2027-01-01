#pragma once
// Agent findings view (MG-472). Contract: specs/472-mg-472-agent-findings-view/contracts/agent-findings.md.
// One list of the findings the specialists of a durable song session (MG-359) left in storage, read from three
// append-only sources only: critic findings records (this feature: an MG-216 critic report of a task, stored as one
// content-addressed blob of kind diagnostic plus one critic.findings event, so severity, measured values and cited notes
// survive restart), the bar-linked findings of candidate rationale records (MG-455) and the cited finding of every
// evaluated critique round (MG-374). Nothing is recomputed: severity is shown only when a record holds one (levels
// high/medium/low from fixed cut-offs, always as words), otherwise "severity not recorded". Each finding resolves to a
// navigation target on the head of the session's branch (track, bars, ticks, sections covering the bars, cited notes
// still present or missing) so an editor can jump straight to the note or section. Metric findings carry the metric
// registry caveats (direction, kind, advisory range, unknown conditions) and the measurement basis; stated findings are
// labelled as the result's own statement, never as a measurement or as the model's reasoning. Viewing stores nothing,
// reads no transcript or raw response and contacts no provider. Part of mg_core: no Qt, no network.
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/orchestration/independent_critic.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

inline constexpr const char* kCriticFindingsSchema = "mg.critic.findings/1";
inline constexpr const char* kCriticFindingsEvent = "critic.findings";
inline constexpr std::size_t kMaxFindingTextBytes = 500;
inline constexpr double kHighSeverity = 0.67;
inline constexpr double kMediumSeverity = 0.34;
inline constexpr const char* kStatedFindingCaveat =
    "Stated by the result itself; not a measurement and not the model's reasoning.";
inline constexpr const char* kUnregisteredMetricCaveat = "This metric is not in the registry; no caveats are available.";

enum class FindingSource { Critic, Result, CritiqueRound };
std::string_view findingSourceName(FindingSource s);  // critic | result | critique_round

enum class SeverityLevel { High, Medium, Low, NotRecorded };
std::string_view severityLevelName(SeverityLevel l);  // high | medium | low | not recorded
// High >= 0.67, Medium >= 0.34, Low otherwise; NotRecorded without a value.
SeverityLevel severityLevelOf(std::optional<double> severity);

// Stores `report` (its findings, metrics, unknowns and basis) for the durable task `task`. Returns 1 when stored, 0 for
// an empty report or an identical existing record of the task. Errors: orch.findings.record (bar or bars < 1, severity
// or confidence outside 0..1, text or suggestion over 500 bytes or with control characters, more than 64 findings),
// orch.findings.task (no durable task row), ws.service.read_only, ws.store.*.
Result<std::size_t> recordCriticFindings(ws::WorkspaceService& song, ws::IdGenerator& ids, const ws::TaskId& task, const CriticReport& report,
                                         ws::UtcTime at);

struct NavigationTarget {
    std::string track;               // "" = every track
    int fromBar = 1, toBar = 1;      // 1-based inclusive
    Tick fromTick = 0, toTick = 0;   // [fromTick, toTick)
    std::vector<std::string> sections;  // labels of song sections overlapping the bars, song order
    std::vector<StableId> notes;        // cited notes present in the score
    std::vector<StableId> missingNotes; // cited notes no longer present
    bool inSong = true;                 // fromBar lies within the song
    // MG-2243: the song has at least one bar, no note is cited and the bars run from bar 1 to the song's last bar or
    // beyond. Such a finding is about the whole song: it is shown as "whole song" and choosing it moves no view.
    bool wholeSong = false;
    // MG-2526: the immutable revision the target was resolved on (text() does not show it).
    std::string revision;
    // MG-2672: false for a finding that names no place in the song (an unlocated critique round); text() says so.
    bool located = true;
    std::string text() const;           // e.g. "Bass, bars 6-6 (verse), notes 12"; "Bass, whole song"
};
// Resolves bars (1-based first bar and count >= 1; smaller values are clamped to 1) and note ids against `score`.
NavigationTarget resolveTarget(const Composition& score, const std::string& track, int bar, int bars, const std::vector<StableId>& notes);

// Registry caveats of a metric plus the measurement basis; kUnregisteredMetricCaveat for an unknown id.
std::vector<std::string> metricCaveats(std::string_view metric);

struct AgentFinding {
    FindingSource source = FindingSource::Critic;
    ws::TaskId task;
    std::string taskKey, role;
    std::string metric;  // "" for stated findings
    std::string kind;    // bar | track | phrase | stated
    std::optional<double> severity;  // as recorded
    SeverityLevel level = SeverityLevel::NotRecorded;
    std::optional<double> value, typical, deviation, confidence;
    std::string explanation, suggestion;
    bool locked = false;
    std::vector<StableId> noteIds;
    std::string track;
    int bar = 1, bars = 1;
    bool located = true;    // MG-2672: false for an unlocated critique round (no bar; no navigation target)
    std::string candidate;  // result findings: the candidate record hash
    std::string record;     // the stored record (blob hash or event id)
    std::vector<std::string> caveats;
    NavigationTarget target;
    ws::UtcTime at;
    std::string where() const;  // "Bass, bars 6-6 (verse)"
    std::string sourceText() const;  // MG-2705: "Source: METRIC measured V, typical T, bars A-B (SECTION)."
    // MG-2243: what the finding rests on, as recorded and never recomputed: "confidence C; P of N cited notes present",
    // "confidence C; no notes cited", "confidence not recorded; P of N cited notes present" or "support not recorded"
    // (C with three significant digits, P = cited notes still in the song, N = cited notes).
    std::string supportText() const;
    std::string text() const;   // one readable line: severity, support, role, where, explanation, source
};

struct FindingsView {
    ws::SessionId session;
    std::string branch;
    // MG-2526: the head revision id and token of `branch` the targets were resolved on (text() does not show them).
    std::string revision, token;
    std::vector<AgentFinding> findings;  // recorded severity desc (not recorded last), bar, track, source, record order
    std::vector<std::string> notes;      // damaged records, with task and reason
    std::string text() const;
};
// Errors: orch.session.not_found, orch.session.corrupt, ws.*. Stores nothing.
Result<FindingsView> buildFindingsView(ws::WorkspaceService& song, SessionService& sessions, const ws::SessionId& session);

// MG-2526: resolves `finding` (its recorded track, bar, bars and cited notes) on the score of the saved revision
// `revision`, never the branch head, so navigation reproduces what a view built on that revision showed. Errors: those
// of WorkspaceService::snapshotAt. Stores nothing. Contract:
// specs/2526-mg-2526-extends-mg-472-agent-findings-view/contracts/revision-link.md.
Result<NavigationTarget> resolveFindingAt(ws::WorkspaceService& song, std::string_view revision, const AgentFinding& finding);
// MG-2526: true when the head of view.branch is no longer the version the view was built on. Stores nothing.
Result<bool> findingsViewStale(ws::WorkspaceService& song, const FindingsView& view);

// MG-2990 (contract: specs/2990-mg-2990-cap-evaluation-metrics-finding-screen-eng/contracts/fix-status.md): the place a
// finding was recorded at, never moved by later edits: "TRACK, bar N" or "TRACK, bars N-M" (whole-song findings: "TRACK,
// whole song"), then " (recorded at revision R)" with the first 8 characters of the revision it was resolved on.
std::string anchorText(const AgentFinding& finding);

enum class FixKind { Present, PartlyRemoved, Removed, CannotTell };
// Whether the notes a finding cites are still in the song at the head of the view's branch, compared with the revision the
// view was built on. Nothing is recomputed or measured.
struct FixStatus {
    std::string anchor;  // anchorText
    FixKind kind = FixKind::CannotTell;
    std::vector<StableId> removedNotes;  // empty unless partly_removed or removed
    std::size_t present = 0, cited = 0;  // cited notes present at the head, cited notes present at the recorded revision
    // Each version that removed cited notes for good (a deletion that was undone does not count), oldest first.
    struct Removal {
        std::string revision;
        std::vector<StableId> notes;
        bool beyondCap = false;          // the walk stopped at its cap: removed by or before `revision`
    };
    std::vector<Removal> removals;
    std::string removedAt;               // the first removal's version
    bool beyondCap = false;              // the first removal's beyondCap
    std::string reason;                  // cannot_tell only
    std::string text() const;
};
std::string_view fixKindName(FixKind k);  // present | partly_removed | removed | cannot_tell
// One status per finding of `view`, in view order. Walks at most 500 versions back from the head. Errors: those of the
// workspace service. Stores nothing.
Result<std::vector<FixStatus>> findingFixStatus(ws::WorkspaceService& song, const FindingsView& view);

}  // namespace mg::orch
