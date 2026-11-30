#pragma once
// MG-283 local preference modeling. Extends the MG-093/MG-094 local A/B feedback with a versioned local store of
// pairwise choices (with provenance: "user" = entered by the person at this machine, "synthetic" = a labelled
// test fixture), explicit user genre preferences, an L2-regularized Bradley-Terry ranking (Bradley & Terry 1952,
// register S039) with approximate standard errors, sufficiency reporting, reset and local export/import.
// Nothing is ever uploaded: this module has no network code, the export states "upload: never", and it is only
// written to a local path chosen by the caller. A ranking fitted without user comparisons is labelled synthetic
// and never presented as a learned human preference. Pure C++20, no Qt.
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/listening.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::pref {

inline constexpr const char* kPreferenceSchema = "midigenesis.preferences";
inline constexpr int kPreferenceVersion = 1;
inline constexpr std::size_t kMaxItems = 300;
inline constexpr std::size_t kMaxComparisons = 100000;
inline constexpr std::size_t kMaxIdLength = 128;

enum class Provenance { User, Synthetic };
std::string provenanceName(Provenance p);  // "user", "synthetic"

struct Comparison {
    std::string a, b;          // item ids, a != b
    int outcome = 1;           // 1 = a preferred, -1 = b preferred, 0 = tie (counts half each way)
    std::string genre;         // optional context ("" = none)
    Provenance provenance = Provenance::User;
};

struct GenrePreference {
    std::string genre;
    int rating = 0;            // -2 (avoid) .. +2 (prefer), entered by the user
};

struct FitOptions {
    double l2 = 0.1;               // ridge penalty on log-strengths (> 0 keeps the fit unique and finite)
    int maxIterations = 100;       // Newton iterations (1..1000)
    double tolerance = 1e-10;      // max |step|
    std::size_t minComparisons = 20;     // below: insufficient
    int minPerItem = 2;            // every item needs at least this many comparisons
    std::string genre;             // "" = all comparisons; otherwise only comparisons with this genre context
};

struct ItemStrength {
    std::string id;
    double strength = 0.0;         // centered log-strength (mean 0)
    double standardError = 0.0;    // from the inverse penalized information matrix
    double low = 0.0, high = 0.0;  // strength -/+ 1.96 standard errors (approximate)
    int comparisons = 0;
};

struct PreferenceFit {
    std::vector<ItemStrength> ranking;   // strength desc, then id
    int comparisons = 0;                 // used in the fit
    int userComparisons = 0, syntheticComparisons = 0;
    int iterations = 0;
    bool converged = false;
    bool connected = false;              // comparison graph connected
    std::string sufficiency;             // "none" | "insufficient" | "sufficient"
    std::vector<std::string> reasons;    // why insufficient
    std::string dataLabel;               // "user comparisons" | "synthetic fixture only (not a human preference)" | "mixed ..." | "no data"
    double logLikelihood = 0.0;          // unpenalized
};

// Errors: pref.bad_options, pref.bad_comparison, pref.too_large.
Result<PreferenceFit> fitBradleyTerry(const std::vector<Comparison>& comparisons, const FitOptions& o = {});
// P(a preferred over b) under a fit (0.5 for unknown items).
double preferenceProbability(const PreferenceFit& fit, const std::string& a, const std::string& b);

class PreferenceStore {
public:
    Status addComparison(const Comparison& c);                       // validates ids, outcome, size limits
    Status setGenrePreference(const std::string& genre, int rating); // -2..2; 0 removes
    // Imports the resolved local A/B choices of an MG-093 listening session as user comparisons.
    int importListeningSession(const listening::ListeningSession& s, const std::string& genre = {});
    const std::vector<Comparison>& comparisons() const { return comparisons_; }
    std::vector<GenrePreference> genrePreferences() const;            // rating desc, then genre
    int genreRating(const std::string& genre) const;                  // 0 when unset
    void reset();                                                     // forget everything
    int resetGenre(const std::string& genre);                         // forget one genre's comparisons and rating; returns removed comparisons
    Json exportJson() const;                                          // local export; "upload": "never"
    static Result<PreferenceStore> importJson(const Json& j);         // pref.bad_store
    Status saveLocal(const std::string& path) const;                  // atomic local write
    static Result<PreferenceStore> loadLocal(const std::string& path);
private:
    std::vector<Comparison> comparisons_;
    std::map<std::string, int> genres_;
};

// Regularized ranking of candidate ids: fitted strength plus `genreWeight` x the user's rating of the candidate's
// genre (both on the log-strength scale). Candidates without comparisons get strength 0. Labelled with the fit's
// data label; with sufficiency other than "sufficient" the order is reported as provisional.
struct RankedCandidate { std::string id; std::string genre; double strength = 0, genreBonus = 0, score = 0; };
struct CandidateRanking { std::vector<RankedCandidate> order; std::string sufficiency; std::string dataLabel; bool provisional = true; };
CandidateRanking rankCandidates(const PreferenceFit& fit, const std::vector<std::pair<std::string, std::string>>& idAndGenre,
                                const PreferenceStore& store, double genreWeight = 0.25);

// Labelled synthetic fixture: comparisons sampled from a Bradley-Terry model with the given true log-strengths
// (random pairs, fixed seed). Provenance is always Synthetic.
std::vector<Comparison> syntheticComparisons(const std::map<std::string, double>& trueStrengths, std::size_t n, std::uint64_t seed,
                                             const std::string& genre = {});

Json fitToJson(const PreferenceFit& f);

}  // namespace mg::pref
