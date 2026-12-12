// MG-1231 Qt-free check core.archive_near_copies: the MG-274 ranking diversity archive on planted near-copies and
// musically distinct candidates with nearly equal objective vectors. AC-1 a melody and its inversion with equal objective
// vectors are both listed and the merge reason is objective-vector closeness (planted failure: the bare archive decision
// without a reason). AC-2 a transposed copy with an equal vector is a near_copy drop (planted failure: a keep-both filter,
// archive minimum distance 0). Per-class keep/drop rates on a planted set (original, transposition, jitter, revoicing,
// distinct); jitter and re-voicing are measured and printed, not asserted. All melodies are planted here (original).
#include "mg_test_main.h"
#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include <optional>

#include "midigenesis/analysis/ranking.h"
#include "midigenesis/analysis/diversity.h"

namespace pools {
// Synthetic two- or three-objective candidates (registered metric ids as labels only, values on the 0..1 scale).
inline const std::vector<std::string>& labels() {
    static const std::vector<std::string> l = {"pitch.range_semitones", "rhythm.syncopation", "texture.polyphony_mean"};
    return l;
}
inline mg::analysis::RankCandidate cand(const std::string& id, const std::vector<std::optional<double>>& v) {
    mg::analysis::RankCandidate c;
    c.id = id;
    for (std::size_t k = 0; k < v.size(); ++k) {
        mg::analysis::MetricValue m;
        m.id = labels()[k];
        m.unknown = !v[k].has_value();
        m.value = v[k].value_or(0.0);
        m.raw = m.value;
        m.confidence = m.unknown ? 0.0 : 1.0;
        m.explanation = "synthetic pool value";
        c.metrics.push_back(m);
    }
    return c;
}
inline std::vector<mg::analysis::Objective> objectives(std::size_t m, std::vector<double> w = {}) {
    std::vector<mg::analysis::Objective> o;
    for (std::size_t k = 0; k < m; ++k) {
        mg::analysis::Objective x{labels()[k], mg::analysis::ObjectiveSense::More};
        if (k < w.size()) x.weight = w[k];
        o.push_back(x);
    }
    return o;
}
}  // namespace pools
namespace {
using namespace mg;
using namespace mg::analysis;
int failures = 0;
int planted = 0;
void check(bool ok, const std::string& what) {
    if (!ok) { std::printf("FAIL %s\n", what.c_str()); ++failures; }
}

const std::vector<int> kIoi{240, 240, 480, 240, 120, 120, 480, 240, 240, 240, 480, 240, 120, 120, 240};
const std::vector<std::vector<int>> kOriginals{
    {2, 2, 3, -2, -1, -2, -3, 1, 4, -2, -2, 5, -1, -2, 3},
    {-1, 3, 4, -5, 2, 2, -7, 5, 1, -3, 2, -1, 6, -4, -2},
    {5, -3, -2, 7, -5, 1, 1, -4, 3, 2, -6, 4, -1, 2, -3}};
const std::vector<std::vector<int>> kDistinct{
    {1, 1, 1, -3, 6, -2, -2, -2, 4, -7, 3, 3, -1, -1, 2},
    {4, -4, 4, -1, -3, 7, -7, 2, 2, -1, 5, -5, 3, -2, 1},
    {-2, -3, 5, 5, -4, -1, 3, -6, 2, 4, -2, 1, -5, 2, 3}};

// One lead line from 60 by the given intervals and IOIs; `jitter` shifts every other onset by +-15 ticks; `voicing` adds
// a lower accompaniment note under every melody note (the top line is unchanged).
Composition melody(const std::vector<int>& iv, int transpose = 0, bool invert = false, bool jitter = false, bool voicing = false) {
    Composition c;
    Track t;
    t.name = "LEAD";
    t.role = TrackRole::Lead;
    int p = 60;
    Tick at = 0;
    for (std::size_t i = 0; i <= iv.size(); ++i) {
        if (i > 0) {
            p += invert ? -iv[i - 1] : iv[i - 1];
            at += kIoi[i - 1];
        }
        Note n;
        n.id = c.allocateId();
        n.start = at + (jitter ? (i % 2 ? 15 : -15) : 0) + 30;
        n.duration = 100;
        n.pitch = p + transpose;
        t.notes.push_back(n);
        if (voicing) {
            Note low = n;
            low.id = c.allocateId();
            low.pitch = n.pitch - 7 - static_cast<int>(i % 3);
            t.notes.push_back(low);
        }
    }
    c.tracks.push_back(t);
    return c;
}

// A merge explanation is complete when it states the reason and, for objective_vector_close, the closeness.
bool explainsCloseness(const ArchiveMergeExplanation& e) {
    return e.decision == "merged" && e.reason == "objective_vector_close" && e.explanation.find("objective vectors are close") != std::string::npos;
}
const ArchiveMergeExplanation* entry(const ArchiveMergeReport& r, const std::string& id) {
    for (const auto& e : r.entries) if (e.id == id) return &e;
    return nullptr;
}
RankingOptions options(double minDistance = 0.05) {
    RankingOptions o;
    o.objectives = pools::objectives(2);
    o.archiveSize = 20;
    o.archiveMinDistance = minDistance;
    return o;
}
}  // namespace

MG_TEST_MAIN(archive_near_copies_check) {
    // AC-1 a melody and its inversion with equal objective vectors
    {
        std::vector<RankCandidate> pool{pools::cand("mel", {0.5, 0.5}), pools::cand("inv", {0.5, 0.5})};
        auto r = rankCandidates(pool, options());
        check(r.ok() && r.value().archiveDecisions.size() == 2, "AC-1 one decision per candidate");
        std::vector<NamedComposition> music{{"mel", melody(kOriginals[0])}, {"inv", melody(kOriginals[0], 0, true)}};
        auto x = explainArchiveMerges(r.value(), 0.05, music, {});
        check(x.ok(), "AC-1 explanation ok");
        if (x.ok()) {
            check(x.value().entries.size() == 2, "AC-1 both candidates listed");
            const ArchiveMergeExplanation* merged = nullptr;
            for (const auto& e : x.value().entries) if (e.decision == "merged") merged = &e;
            check(merged != nullptr, "AC-1 one merged");
            if (merged) {
                check(explainsCloseness(*merged), "AC-1 reason objective_vector_close with closeness text");
                check(merged->musicKnown && merged->musicSimilarity < 0.8, "AC-1 inversion musically distinct");
                std::printf("inversion: %s %s (%s)\n", merged->id.c_str(), merged->reason.c_str(), merged->explanation.c_str());
                ArchiveMergeExplanation bare;  // planted: the MG-274 archive decision alone, no reason
                bare.id = merged->id;
                bare.decision = "merged";
                const bool caught = !explainsCloseness(bare);
                check(caught, "AC-1 planted: the bare decision is detected");
                planted += caught ? 1 : 0;
            }
            check(!x.value().disclaimer.empty(), "AC-1 disclaimer present");
        }
    }
    // AC-2 a transposed copy with an equal objective vector
    {
        std::vector<RankCandidate> pool{pools::cand("mel", {0.5, 0.5}), pools::cand("up5", {0.5, 0.5})};
        std::vector<NamedComposition> music{{"mel", melody(kOriginals[0])}, {"up5", melody(kOriginals[0], 5)}};
        auto r = rankCandidates(pool, options());
        auto x = explainArchiveMerges(r.value(), 0.05, music, {});
        check(x.ok(), "AC-2 explanation ok");
        int nearCopies = 0;
        if (x.ok())
            for (const auto& e : x.value().entries)
                if (e.decision == "merged") {
                    check(e.reason == "near_copy" && e.musicKnown && e.musicSimilarity == 1.0, "AC-2 near_copy with similarity 1.0");
                    std::printf("transposition: %s %s (%s)\n", e.id.c_str(), e.reason.c_str(), e.explanation.c_str());
                    ++nearCopies;
                }
        check(nearCopies == 1, "AC-2 one near-copy drop");
        auto keepBoth = rankCandidates(pool, options(0.0));  // planted: a filter that keeps both silently
        auto y = explainArchiveMerges(keepBoth.value(), 0.0, music, {});
        int plantedDrops = 0;
        for (const auto& e : y.value().entries) plantedDrops += e.reason == "near_copy" ? 1 : 0;
        const bool caught = plantedDrops != 1;
        check(caught, "AC-2 planted: the keep-both filter reports no near-copy drop");
        planted += caught ? 1 : 0;
    }
    // per-class rates on the planted set
    {
        std::vector<RankCandidate> pool;
        std::vector<NamedComposition> music;
        std::map<std::string, std::string> classOf;
        auto add = [&](const std::string& id, const std::string& cls, double v, Composition c) {
            pool.push_back(pools::cand(id, {v, v}));
            music.push_back({id, std::move(c)});
            classOf[id] = cls;
        };
        const double base[3] = {0.9, 0.6, 0.3};
        for (int k = 0; k < 3; ++k) {
            const std::string s = std::to_string(k);
            add("o" + s, "original", base[k], melody(kOriginals[k]));
            add("t" + s, "transposition", base[k] - 0.001, melody(kOriginals[k], 3 + k));
            add("j" + s, "jitter", base[k] - 0.002, melody(kOriginals[k], 0, false, true));
            add("v" + s, "revoicing", base[k] - 0.003, melody(kOriginals[k], 0, false, false, true));
            add("d" + s, "distinct", base[k] - 0.004, melody(kDistinct[k]));
        }
        pool.push_back(pools::cand("nomusic", {0.9 - 0.005, 0.9 - 0.005}));  // no composition: similarity unknown
        auto r = rankCandidates(pool, options());
        auto x = explainArchiveMerges(r.value(), 0.05, music, classOf);
        check(x.ok(), "classes ok");
        if (x.ok()) {
            for (const auto& c : x.value().classes) {
                check(c.kept + c.dropped + c.notConsidered == c.total, "class " + c.cls + " adds up");
                check(c.keepRate == double(c.kept) / double(c.total) && c.dropRate == double(c.dropped) / double(c.total), "class " + c.cls + " rates");
                std::printf("class %-13s total %zu kept %zu dropped %zu not_considered %zu keep %.2f drop %.2f\n", c.cls.c_str(), c.total, c.kept, c.dropped,
                            c.notConsidered, c.keepRate, c.dropRate);
            }
            for (const auto& e : x.value().entries) {
                if (e.cls == "original") check(e.decision == "kept", "originals kept");
                if (e.cls == "transposition") check(e.decision == "merged" && e.reason == "near_copy", "transposition drop is near_copy");
                if (e.cls == "distinct") check(explainsCloseness(e), "distinct drop is objective_vector_close");
                if (e.cls == "jitter" || e.cls == "revoicing")
                    std::printf("  %s %s similarity %s %s\n", e.id.c_str(), e.decision.c_str(), e.musicKnown ? std::to_string(e.musicSimilarity).c_str() : "unknown",
                                e.reason.c_str());
            }
            const auto* nm = entry(x.value(), "nomusic");
            check(nm && nm->cls == "unlabelled" && nm->decision == "merged" && !nm->musicKnown && explainsCloseness(*nm) &&
                      nm->explanation.find("musical similarity unknown") != std::string::npos,
                  "no composition: unknown similarity, objective_vector_close, unlabelled");
        }
        check(r.value().archive.size() == 3, "archive keeps the three originals only");
        ArchiveMergeOptions bad;
        bad.nearCopyThreshold = 0.0;
        auto e = explainArchiveMerges(r.value(), 0.05, music, classOf, bad);
        check(!e.ok() && e.error().code == "originality.bad_options", "bad options refused");
    }
    std::printf("planted failures detected: %d/2\n", planted);
    check(planted == 2, "all planted failures detected");
    if (failures) return 1;
    std::printf("archive_near_copies_check: OK\n");
    return 0;
}
