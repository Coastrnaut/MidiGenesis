#pragma once
// MG-2153: the reference guard, the registered Q9 rule's 9a (empty initial state rebuilt from the brief) and 9b (no
// injected reference material in any request, snapshot or tool result), plus the per-run verdict that adds the title
// and fact search and the overlap alarm of the shipped MG-669 screen. Rule:
// docs/lab/research-review-audit/agents-1210b/q9-q11/q9-rule-v2.md sections 7 and 8. References are frozen synthetic
// material given by the caller, matched by notes, bytes and content hashes, never by name. A pass states only that
// none of the listed references' material was found in what was checked. Read-only, deterministic, offline, Qt-free.
// Contract: specs/2153-mg-2153-originality-screen-system-guard/contracts/reference-guard.md.
#include <string>
#include <vector>
#include <optional>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr const char* kReferenceGuardSchema = "midigenesis.reference_guard/1";
inline constexpr int kGuardRunNotes = 16;               // 9b (ii): 16 consecutive notes
inline constexpr std::size_t kGuardByteWindow = 64;     // 9b (i): windows of 64 bytes at stride 32, so any shared
inline constexpr std::size_t kGuardByteStride = 32;     // part of at least 96 contiguous bytes is always found
inline constexpr std::size_t kGuardHexPrefix = 16;      // a reference id prefix of 16 hex digits or more counts
inline constexpr std::size_t kGuardMinTitle = 4;        // shorter titles are not searched (reported)
inline constexpr const char* kGuardStatement =
    "Reference guard: checks the run's initial state and content against the listed synthetic references only; a "
    "pass means none of their notes, bytes, ids, titles or facts were found there.";

struct GuardReference {
    std::string label;      // 1..128 bytes, unique
    std::string fileBytes;  // the reference file's bytes (may be empty when only the song is known)
    Composition score;
    std::string title;
    std::vector<std::string> facts;
};

// The brief's structured fields that 9a rebuilds the initial state from.
struct BriefShape {
    double bpm = 120.0;
    int meterNumerator = 4;
    int meterDenominator = 4;
    int bars = 0;
    std::vector<std::string> sections;  // section labels in order
    std::vector<std::string> roles;     // track role names in order (roleName)
};

// One piece of content the run sent or received. kind: system_text | user_turn | tool_description | song_facts |
// snapshot | tool_result. replayConfirmed (tool results only): the caller replayed the logged tool call on the pinned
// handler and got the same result, so a match is a GEN-replay coincidence (reported, not failing).
struct GuardContent {
    std::string kind;
    std::string place;
    std::string text;
    std::optional<Composition> snapshot;
    bool replayConfirmed = false;
};

struct GuardRun {
    BriefShape brief;
    Composition initial;
    std::vector<GuardContent> contents;
    Composition finalSong;
};

// 9a. Reasons: leftover_note, hidden_snapshot, structure_mismatch, structure_from_reference. Error guard.references.
Result<Json> initialStateCheck(const Composition& initial, const BriefShape& brief, const std::vector<GuardReference>& refs);
// 9b with the title and fact search. Reasons: reference_bytes, reference_hash, reference_run, reference_title,
// reference_fact; replay-confirmed tool-result matches go to "coincidences". Errors guard.references, guard.kind.
Result<Json> injectionScan(const std::vector<GuardContent>& contents, const std::vector<GuardReference>& refs);
// The per-run verdict: 9a, 9b and the overlap alarm (the MG-669 screen of the final song against the references,
// outcome hit). The report (schema kReferenceGuardSchema) passes only when all three pass.
Result<Json> runGuard(const GuardRun& run, const std::vector<GuardReference>& refs, double threshold = 0.35);

}  // namespace mg::analysis
