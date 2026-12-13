#pragma once
// MG-759 (R6-100): song-to-song key, tempo and seam relations of an album, checked against the music.
//  - Keys come from the notes only (estimateKeyWith, KeyMode::NotesOnly; the D7 key), never a declared key field.
//  - Tempo is the realised tempo: the tempo map at the last tick of song i and at tick 0 of song i+1.
//  - A song-to-song seam joins the last 4 bars of song i and the first 4 bars of song i+1 (the whole song when it is
//    shorter, flagged window_short) into a two-section composition and reads the one boundary of the frozen MG-756
//    seamReport (no new seam definition), plus the circle-of-fifths key distance, the Krumhansl-Kessler profile
//    distance (1 - r) and the tempo ratio.
// Every value is a descriptor or guard, not a quality judgement; a value that cannot be computed is `not_measured`
// with a reason, never a pass. Schema of the report: mg.album.relations_report/1 (sorted keys, deterministic).
// Contract: specs/759-mg-759-song-to-song-key-tempo-and-seam-relations/contracts/album-relations.md.
// Part of mg_core: no Qt, no network, no file I/O.
#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/composer/autonomous_album_plan.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr const char* kRelationsReportSchema = "mg.album.relations_report/1";
inline constexpr int kAlbumSeamWindowBars = 4;  // frozen before E31 (FR-005)

// Field outcome: pass | fail | measured (declared free) | not_measured (reason given).
struct FieldResult {
    std::string outcome = "measured";
    std::string reason;  // not_measured only
};

struct KeyMeasure {
    std::optional<KeySignature> before, after;  // notes-only keys (nullopt: undefined)
    std::optional<int> fifths;                   // 0..6 between the relative majors
    std::optional<double> profileDistance;       // 1 - r of the rotated Krumhansl-Kessler profiles
    std::string reason;                          // why a value is missing
};

struct PairResult {
    int position = 1;  // 1-based position of the first song
    std::string trackBefore, trackAfter;
    std::string keyDeclared = "free";
    KeyMeasure key;
    FieldResult keyOutcome;
    album::TempoRelation tempoDeclared;
    std::optional<double> bpmEnd, bpmStart, ratio;
    FieldResult tempoOutcome;
};

struct SeamMetricResult {
    std::optional<double> value;
    std::optional<std::pair<double, double>> band;
    FieldResult outcome;
};

struct SeamResult {
    int position = 1;
    std::string trackBefore, trackAfter;
    int barsBefore = 0, barsAfter = 0;
    bool windowShort = false;
    std::map<std::string, SeamMetricResult> metrics;  // every albumSeamFieldIds() id
    std::string cadenceSubtype;                       // from the seam report ("" unknown)
    // MG-1418 AC-1: the plan marks this join as intended (album::PairRelation::intended). It describes the plan, not
    // the connection quality, and changes no measured value; written to the report only when true.
    bool intended = false;
};

struct SongInput {
    std::string trackId;
    const Composition* score = nullptr;  // nullptr: the track has no music (no branch)
};

struct RelationsReport {
    std::string planSource = "default";  // file | album | default
    std::vector<PairResult> pairs;
    std::vector<SeamResult> seams;
    std::string outcome = "measured";    // pass | fail | measured | not_applicable
    std::string reason;                  // not_applicable only
};

// Key relation test on two estimated keys (plan §Design 2). `free` is always true.
bool keyRelationHolds(const std::string& relation, const KeySignature& before, const KeySignature& after);
KeyMeasure measureKeys(const Composition& before, const Composition& after);

PairResult measurePair(const album::PairRelation& declared, const Composition& before, const Composition& after);
// The joined two-window composition the seam is read from (section "before" then "after"; one boundary).
Composition seamWindowComposition(const Composition& before, const Composition& after, int* barsBefore = nullptr,
                                  int* barsAfter = nullptr);
SeamResult measureSeam(const album::PairRelation& declared, const Composition& before, const Composition& after);

// Errors: ws.album.relations.* from validateRelationPlan(plan, songs.size()).
Result<RelationsReport> relationsReport(const album::RelationPlan& plan, const std::string& planSource,
                                        const std::vector<SongInput>& songs);
Json relationsReportToJson(const RelationsReport& r);

// R6-006: the album seam metric ids (`album_seam.<field id>`), family album_seam, descriptors with unchecked cards.
// Album-scope entries: they are not in metricRegistry() (whose values are computed per song).
const std::vector<MetricSpec>& albumSeamMetricSpecs();

}  // namespace mg::analysis
