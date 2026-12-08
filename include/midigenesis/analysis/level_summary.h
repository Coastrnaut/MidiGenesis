#pragma once
// MG-929 (Round 7 G5b): E43's level-set records, manifest, freeze check and per-song / per-metric summaries, ported
// from scripts/experiments/e43/analysis.py (control_value, stratum_songs, signed_rho, song_rows, verdict, cluster_rows,
// metric_rows, level_manifest, freeze_check) with the scripts/experiments/stats.py methods they call (mean, median,
// spearman, percentile and two-stage cluster bootstrap, permutation_test, bh, auc_mann_whitney, cliffs_delta,
// monotonicity, known_groups). Float sums follow CPython 3.12 `sum` (Neumaier); `stats.mean` is a plain loop. The stats
// port is private to this module until the G7 stats module (MG-935) takes it over. Contract:
// specs/929-mg-929-studio-lab-check-set/contracts/check-set-cli.md. Qt-free, no I/O, deterministic.
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/core/result.h"

namespace mg::analysis::levels {

inline constexpr std::uint64_t kSeeds[3] = {20261203, 20261204, 20261205};
inline constexpr int kLevels = 6;
inline constexpr double kThreshold = 0.8;
inline constexpr int kMinClusters = 12;  // E43 cluster_minimum default (validated_methods.json)
inline constexpr int kResamples = 10000;
inline constexpr std::uint64_t kBootstrapSeed = 20261203;

// MG-935 (Round 7 M2): the constants an E43 run may bound in test mode (`entry analyze --test-overrides`): the seeds
// the level manifest iterates and the bootstrap resamples. The defaults are the registered values, so every caller
// that passes nothing (studio validity levels --summary rho, studio lab check-set) is unchanged.
struct Options {
    std::vector<std::uint64_t> seeds{kSeeds[0], kSeeds[1], kSeeds[2]};
    int resamples = kResamples;
    std::vector<std::int64_t>* clusterCounts = nullptr;  // when set: the cluster count of every two-stage bootstrap
    static Options registered() { return {}; }
};

// Values of one (construct, metric) per level, keeping the order levels first appeared (Python dict order).
struct LevelSeries {
    std::vector<int> order;
    std::map<int, std::vector<double>> values;
    void add(int level, double v);
    bool empty() const { return values.empty(); }
};

struct SongRecord {
    std::string status = "ok";  // ok | excluded | refused
    std::map<std::string, std::map<std::string, LevelSeries>> raw;                                  // construct, metric
    std::map<std::string, std::map<std::uint64_t, std::map<int, std::optional<std::string>>>> hashes;  // construct, seed, level
    std::map<std::string, Json> eligible;
    std::map<std::string, std::map<int, std::map<std::uint64_t, Json>>> planted;  // construct, level, seed
    std::vector<std::string> dropped;
};
using Records = std::map<std::string, SongRecord>;  // song id -> record, in sorted order (Python sorted(recs.items()))

// control.constant (0.0) and control.random (random.Random(f"E43-control-{song}-{construct}-{seed}-{level}").random()).
double controlValue(std::string_view name, const std::string& song, const std::string& construct, std::uint64_t seed, int level);

// One recorded `validity levels` result (the `result` object) of `song` and `seed` (stratum_songs). A status other
// than "ok" marks the song and ends it: later calls for that song change nothing.
void addResult(SongRecord& rec, const std::string& song, std::uint64_t seed, const std::string& status, const Json& result);

// The level set planted in process for every song and construct (levels 0..5, the three seeds), hashes only.
// Errors: the planting library's codes.
Result<Records> plantLevelSet(const std::vector<std::pair<std::string, Composition>>& songs);

// level_manifest: `midigenesis.r6.construct_levels.v1` of the ok songs.
Json levelManifest(const Records& recs, const Options& opt = Options::registered());

struct FreezeCheck {
    std::string outcome;  // matches | level_set_mismatch | manifest_not_frozen
    std::string expectedSha256, actualSha256, reason;
    std::size_t compared = 0;
    std::optional<std::size_t> differing;  // empty when nothing was compared
    std::vector<std::string> entries;      // every differing "song/construct" (callers show the first 20)
};
// freeze_check: the manifest bytes against frozen.json's manifest_sha256, then every regenerated entry against the
// manifest entry of the same (song_id, construct). Errors: levels.manifest (manifest or frozen record not JSON or no
// entries / manifest_sha256).
Result<FreezeCheck> freezeCheck(std::string_view manifestBytes, std::string_view frozenBytes, const Json& regenerated);

// song_rows and metric_rows of one stratum, and the summary block E43 derives from them.
Json songRows(const std::string& stratum, const Records& recs);
Json metricRows(const std::string& stratum, const Records& recs, int minClusters, const Options& opt = Options::registered());
// {songs, metrics, controls, verdicts, void, outcome (summarised | void)}.
Json summary(const std::string& stratum, const Records& recs, int minClusters, const Options& opt = Options::registered());

// The stats.py methods (exposed for the unit goldens).
namespace stats {
double pysum(const std::vector<double>& v);
double mean(const std::vector<double>& v);
double median(std::vector<double> v);
double spearman(const std::vector<double>& x, const std::vector<double>& y);
double permutationP(const std::vector<double>& diffs);
Json bh(const std::vector<std::pair<int, std::optional<double>>>& cells, double q = 0.05);
double auc(const std::vector<double>& high, const std::vector<double>& low);
double cliffsDelta(const std::vector<double>& high, const std::vector<double>& low);
std::pair<double, double> percentileBootstrapMedian(const std::vector<double>& units, int resamples, std::uint64_t seed);
}  // namespace stats

}  // namespace mg::analysis::levels
