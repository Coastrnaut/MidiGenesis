#pragma once
// Diversity-preserving candidate selection (MG-764, R6-095). Contract:
// specs/764-mg-764-diversity-preserving-candidate-selection/contracts/archive-selection.md (copied to
// docs/lab/engineering/rounds/round6/contracts/autonomy-archive-selection.md).
// The selector `archive` keeps up to N candidates that are feasible-first and musically distinct instead of one greedy
// best: a recurrence guard first (the loop's guard flag, or a ceiling with exact recurrence unknown or above it), then
// the loop's R6-010 order (MG-761 loopObjective: satisfied hard checks, guard violations, Chebyshev score; revision for
// ties), the best kept first, then tier by tier (same satisfied count) admission by maximal marginal relevance with
// the Jaccard similarity of the MG-687 all-voices invariant fingerprints (no fingerprint code of its own). Unknown
// similarity is never imputed. The greedy flag keeps the best only (E29 ablation). Offline, part of mg_core (Qt-free).
#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/diversity.h"
#include "midigenesis/core/json.h"
#include "midigenesis/orchestration/autonomy_loop.h"

namespace mg::orch {

inline constexpr const char* kSelectRecurrenceCode = "orch.auto.select.recurrence";
inline constexpr int kMaxArchiveSize = 16;

struct ArchiveSettings {
    int size = 4;              // 1..16
    double lambda = 0.7;       // 0..1: weight of relevance against similarity
    double threshold = 0.6;    // 0..1: a Jaccard similarity at or above it to a kept song rejects a candidate
    std::optional<double> recurrenceCeiling;  // 0..1
    bool greedy = false;       // archive of the best only (E29 ablation)
    // MG-1256: optional novelty guard (default off). On: candidates with an equal loop objective are ordered by the
    // registered metric development.novelty_ratio (higher first, known before unknown) before the incumbent and revision
    // tie-breaks; the selector stages an equal-objective pool candidate with strictly higher known novelty (reason
    // better_novelty); kept entries report novelty and novelty_decided. Never outranks hard checks, guard violations or
    // the Chebyshev deviation. Off: the MG-764 order and JSON exactly.
    bool noveltyGuard = false;
    Json toJson() const;
};
std::optional<std::string> validateArchiveSettings(const ArchiveSettings& s);  // reason, or nullopt

struct ArchiveEntry {
    std::size_t index = 0;  // position in the input
    std::string revision;
    int satisfied = 0, hardTotal = 0;
    double chebyshev = 0;
    std::string admitted;      // best | mmr
    double mmr = 0;            // 0 for best
    double maxSimilarity = 0;  // to the songs kept before it; 0 for best
    // MG-1256 (guard on only; serialised only then): development.novelty_ratio of the song (nullopt when unknown), and
    // whether novelty decided its place (an equal-objective candidate ordered behind it has a different novelty).
    std::optional<double> novelty;
    bool noveltyDecided = false;
    bool noveltyReported = false;
    Json toJson() const;
};
struct ArchiveRejection {
    std::size_t index = 0;
    std::string revision;
    std::string code;  // orch.auto.select.recurrence | near_duplicate | similarity_unknown | archive_full | duplicate_revision
    std::optional<double> similarity;
    Json toJson() const;
};
struct ArchiveReport {
    std::vector<ArchiveEntry> entries;        // best first
    std::vector<ArchiveRejection> rejected;   // input order
    std::vector<double> similarities;         // kept pairs (i<j) in entry order
    ArchiveSettings settings;
    bool rejectedByGuard(std::size_t index) const;
    Json toJson() const;
};

// The archive of `candidates` (settings assumed valid). Deterministic: the same set in any order gives the same report
// up to input indexes. `fingerprints` caches fingerprints by revision across calls (may be null). `incumbent` (the
// current draft song's index) goes first among candidates with an equal objective, so a tie never displaces it.
ArchiveReport buildArchive(const std::vector<const LoopCandidate*>& candidates, const ArchiveSettings& s,
                           std::map<std::string, analysis::InvariantFingerprint>* fingerprints = nullptr,
                           std::optional<std::size_t> incumbent = std::nullopt,
                           std::map<std::string, std::optional<double>>* novelty = nullptr);
// MG-1256: development.novelty_ratio of a song (nullopt when the metric is unknown for it).
std::optional<double> songNovelty(const LoopCandidate& c);
inline constexpr const char* kSelectBetterNovelty = "better_novelty";
ArchiveReport buildArchive(const std::vector<LoopCandidate>& candidates, const ArchiveSettings& s);

class ArchiveSelector : public CandidateSelector {
public:
    explicit ArchiveSelector(ArchiveSettings s = {}) : s_(s) {}
    std::string name() const override { return "archive"; }
    std::optional<std::string> invalid() const override { return validateArchiveSettings(s_); }
    // Merges the pool into the held archive; stages the archive's best when it is a pool candidate better than
    // `current` (reason better; MG-1256 with the novelty guard: or equal with strictly higher known novelty, reason
    // better_novelty); else -1 with reason guard (every pool candidate rejected by the guard) or not_better.
    int select(const LoopCandidate& current, const std::vector<LoopCandidate>& pool, std::string& reason) override;
    // MG-4124: when no selection ran, the last report becomes the archive of the kept song alone (one row, its novelty,
    // not decided); after a selection the report stays that of the last selection. The held archive is not changed.
    void finished(const LoopCandidate& kept) override;
    std::vector<std::string> fallbacks() const;  // archive revisions after the best
    const std::vector<LoopCandidate>& archive() const { return held_; }
    const ArchiveReport& lastReport() const { return last_; }

private:
    ArchiveSettings s_;
    std::vector<LoopCandidate> held_;
    ArchiveReport last_;
    bool selected_ = false;  // MG-4124: select() ran at least once
    std::map<std::string, analysis::InvariantFingerprint> prints_;
    std::map<std::string, std::optional<double>> novelty_;  // MG-1256 cache by revision
};

}  // namespace mg::orch
