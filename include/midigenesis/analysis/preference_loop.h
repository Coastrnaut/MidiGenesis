#pragma once
// Owner preference loop (MG-632, research EP-11). Contract: specs/632-mg-632-owner-preference-loop/contracts/listening-loop.md.
// Builds a blind A/B listening package from 2..32 variants: pairs are oriented so every variant is on side A and side B
// as equally as possible (difference at most 1), the trial order is a seeded shuffle with no two adjacent trials of the
// same pair, and repeated pairs are shown again later with sides swapped. The listening folder receives only the trial
// clips (copied byte for byte) and a blank CSV listening sheet; the answer key goes to a separate path that must lie
// outside that folder. A filled sheet (A, B, = or same per trial; provenance owner-run or synthetic-test) is joined with
// the key and fitted with the MG-283 Bradley-Terry model into per-variant ranking weights (the MG-506 "preferred over
// an average" scale and a normalised weight), with the consistency rate on repeated pairs and the share of side-A
// choices. Synthetic-test ratings are labelled synthetic everywhere and never count as owner listening. Ranking writes
// nothing. Part of mg_core: no Qt, no network.
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/analysis/preference.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::pref {

inline constexpr const char* kLoopKeySchema = "mg.listening.key/1";
inline constexpr const char* kLoopRankSchema = "mg.listening.rank/1";
inline constexpr const char* kLoopSheetMagic = "# midigenesis listening sheet v1";
inline constexpr const char* kLoopSheetName = "sheet.csv";
inline constexpr const char* kProvenanceOwnerRun = "owner-run";
inline constexpr const char* kProvenanceSyntheticTest = "synthetic-test";
inline constexpr std::size_t kMaxLoopVariants = 32;
inline constexpr std::size_t kMaxLoopTrials = 200;
inline constexpr std::uintmax_t kMaxLoopClipBytes = 512ull * 1024ull * 1024ull;
inline constexpr std::size_t kMaxLoopTextBytes = 16u * 1024u * 1024u;
inline constexpr std::size_t kDefaultLoopRepeats = 2;
inline constexpr std::uint64_t kDefaultLoopSeed = 20261203;
inline constexpr int kMinRepeatGap = 2;
inline constexpr const char* kLoopSyntheticNote = "synthetic-test ratings are a labelled fixture, not owner listening";

struct LoopVariant {
    std::string id;    // 1..128 bytes of [A-Za-z0-9._:@-], unique; may be a candidate record hash
    std::string clip;  // source clip path as given (only its extension is used inside the listening folder)
};

struct LoopDesign {
    std::vector<LoopVariant> variants;                       // 2..32
    std::vector<std::pair<std::string, std::string>> pairs;  // explicit unordered pairs; empty = all pairs
    std::size_t repeats = kDefaultLoopRepeats;               // <= number of pairs
    std::uint64_t seed = kDefaultLoopSeed;
};

struct LoopTrial {
    int trial = 0;      // 1-based presentation position
    std::string a, b;   // variant on side A / side B
    int repeatOf = 0;   // 0, or the trial this one repeats with sides swapped
};

struct LoopPackage {
    std::string id;  // "lp-" + 16 hex digits
    std::uint64_t seed = 0;
    std::vector<LoopVariant> variants;
    std::vector<LoopTrial> trials;
    std::map<std::string, int> sideA, sideB;
    int maxSideImbalance = 0;  // max |sideA - sideB| over variants
    int minRepeatGap = 0;      // smallest distance between a repeat and its original (0 without repeats)
    std::string clipName(int trial, char side) const;  // "trial007_A.mid"
};

// Errors: pref.loop.variants, pref.loop.pairs, pref.loop.repeats. Pure: no file access.
Result<LoopPackage> planListeningPackage(const LoopDesign& design);
Json loopKeyJson(const LoopPackage& p);
// Errors: pref.loop.key (malformed, inconsistent or out of bounds).
Result<LoopPackage> parseLoopKey(std::string_view text);
std::string blankSheetCsv(const LoopPackage& p);
// Writes the clips (trialNNN_A/B<ext>), the key (atomic) and the sheet (atomic, last) after validating everything.
// Errors: pref.loop.key_inside (key path inside or equal to the folder), pref.loop.exists (a sheet or the key exists),
// pref.loop.clip (missing, not a regular file, empty, too large, copy size mismatch), pref.loop.io.
Status writeListeningPackage(const LoopPackage& p, const std::string& listeningDir, const std::string& keyPath);
// True when `path` is `dir` or lies inside it (absolute, weakly canonical, case-insensitive element comparison).
bool pathInsideFolder(const std::string& path, const std::string& dir);

enum class SheetChoice { None, A, B, Same };
struct ListeningSheet {
    std::string packageId;
    std::string provenance;            // "" | owner-run | synthetic-test
    std::vector<SheetChoice> choices;  // index trial - 1
    std::size_t rated() const;
};
// Errors: pref.loop.sheet (malformed, other package, unknown/duplicate/missing trial, invalid choice),
// pref.loop.provenance (ratings without owner-run or synthetic-test).
Result<ListeningSheet> parseListeningSheet(const LoopPackage& p, std::string_view csv);
// A filled sheet sampled from Bradley-Terry with the given true log-strengths; provenance is always synthetic-test.
std::string syntheticSheetCsv(const LoopPackage& p, const std::map<std::string, double>& trueStrengths, std::uint64_t seed);

struct VariantWeight {
    std::size_t position = 0;  // 1-based
    std::string id;
    bool compared = false;
    std::optional<double> strength, standardError;
    int comparisons = 0;
    std::optional<double> preferredOverAverage;  // 1 / (1 + e^-strength)
    std::optional<double> weight;                // e^strength / sum over compared variants
};

struct LoopResult {
    std::string packageId;
    std::string provenance;  // "" when nothing is rated
    bool ownerListening = false;
    bool synthetic = false;
    std::size_t trials = 0, rated = 0;
    std::size_t repeats = 0, repeatsRated = 0, consistent = 0;
    std::optional<double> consistencyRate;
    std::size_t decisive = 0, sideAChosen = 0;
    std::optional<double> sideARate;
    PreferenceFit fit;
    std::vector<VariantWeight> ranking;
};
// Errors: pref.loop.sheet (sheet of another package or wrong length), pref.* from the fit. Writes nothing.
Result<LoopResult> rankListeningSheet(const LoopPackage& p, const ListeningSheet& sheet, const FitOptions& options = {});
// Comparisons implied by the rated trials (A -> 1, B -> -1, = -> 0), provenance User for owner-run else Synthetic.
std::vector<Comparison> sheetComparisons(const LoopPackage& p, const ListeningSheet& sheet);
Json loopResultJson(const LoopResult& r);
std::string loopResultText(const LoopResult& r);

}  // namespace mg::pref
