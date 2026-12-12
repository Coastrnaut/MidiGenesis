#pragma once
// MG-1054 (Round 8 F13-a): one finding record, one location format and the actual-event checks of a song against a
// brief. Each finding states what was asked, what the realised notes and event maps actually do, whether it is a hard
// failure or advice, and exactly where (track, bar.beat.tick, tick span, section, note ids). There is no aggregate
// score. The checks run in the fixed order key, tempo, metre, register/role, form, pitch; inside a check by track,
// start tick, note id; at most kMaxFindingsPerCode per code, then one advisory `findings.truncated` finding.
// The key verdict reads the notes only (keyVerdictNotesOnly); declared metadata never changes a status.
// Read-only, deterministic, offline, Qt-free. Contract: specs/1054-mg-1054-finding-type-location-format-actual/
// contracts/findings.md. Consumers: MG-1055 inspector, MG-1056 hook checks, MG-1057 repair.
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/analysis/brief_adherence.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr const char* kFindingsSchema = "midigenesis.findings/1";
inline constexpr std::size_t kMaxFindingsPerCode = 100;

enum class FindingSeverity { Hard, Advisory };
enum class FindingStatus { Met, Violated, Ambiguous, NotEstimable, NotStated };

std::string findingSeverityName(FindingSeverity s);  // hard | advisory
std::string findingStatusName(FindingStatus s);      // met | violated | ambiguous | not_estimable | not_stated

struct FindingLocation {
    int track = -1;              // index into Composition::tracks; -1 = song-wide
    std::string trackName;       // empty when song-wide
    std::string role;            // empty when song-wide
    std::string position;        // MG-513 "bar.beat.tick" of startTick
    Tick startTick = 0;
    Tick endTick = 0;            // exclusive, >= startTick
    std::string section;         // label of the composition section holding startTick, else empty
    std::vector<StableId> noteIds;  // sorted ascending
};

// "T<track>:<bar.beat.tick> [<start>,<end>)" or "song:<bar.beat.tick> [<start>,<end>)".
std::string locationText(const FindingLocation& l);

// A location over [start, end) of `track` (-1 = song-wide) holding `ids` (sorted here).
FindingLocation locateNotes(const Composition& c, int track, std::vector<StableId> ids, Tick start, Tick end);
// The song-wide location [0, latest note end).
FindingLocation songLocation(const Composition& c);

struct Finding {
    std::string code;            // dotted lower-case: key.mismatch, tempo.mismatch, ...
    FindingSeverity severity = FindingSeverity::Hard;
    FindingStatus status = FindingStatus::Violated;
    std::string requested;
    std::string actual;
    std::string evidence;        // notes | event_map | metadata | default
    std::optional<double> confidence;
    FindingLocation location;
    std::string message;         // one line, no quality claim
    Json extra = Json::object(); // tied_keys, margin, declared, third_share, count, reason, ...
};

// The normalised brief items the checks use.
struct FindingSection {
    std::string label;
    int bars = 0;
    bool silent = false;
    std::vector<TrackRole> requiredRoles;
    std::vector<TrackRole> excludedRoles;
};

struct FindingRequest {
    std::optional<KeySignature> key;
    std::optional<double> tempo;
    std::optional<std::pair<int, int>> metre;
    std::optional<int> lengthBars;        // sum of section bars when sections state bars
    std::vector<FindingSection> sections;
    std::vector<RoleRange> roleRanges;
    std::vector<TrackRole> requiredRoles;  // song-wide (the brief's required_roles and instruments)
    std::vector<int> excludedPitchClasses;
    std::string chromaticism = "none";    // none | passing | free
};

FindingRequest findingRequestFromBrief(const AdherenceBrief& b);

std::vector<Finding> actualEventFindings(const FindingRequest& request, const Composition& c);

// {schema, counts{hard, advisory, met, violated, ambiguous, not_estimable, not_stated}, findings[...]}; each finding
// {code, severity, status, requested, actual, evidence, confidence?, location{...}, message, ...extra}.
Json findingJson(const Finding& f);
Json findingsJson(const std::vector<Finding>& findings);

}  // namespace mg::analysis
