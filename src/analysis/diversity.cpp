// MG-270 originality and diversity measurements (see diversity.h). Units are kept as explicit token tuples
// (no hashing) so matches are exact and inspectable. Concepts: interval / inter-onset-ratio n-grams
// (Doraisamy & Rueger 2003), k-NN coverage (Naeem et al. 2020), intra/inter-set distances (Yang & Lerch 2020).
// Independent implementation; Qt-free; no I/O.
#include "midigenesis/analysis/diversity.h"

#include "midigenesis/analysis/motif_search.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>

namespace mg::analysis {

const char* const kSimilarityDisclaimer =
    "Similarity measurement of shared symbolic interval/rhythm units against the given batch and the project's own references only; "
    "not a legal determination of originality, infringement or non-infringement.";

namespace {
bool pitchedTrack(const Track& t) { return t.role != TrackRole::Drums && t.role != TrackRole::Percussion; }  // metric-family policy

std::vector<Note> skyline(const Track& t) {
    std::map<Tick, Note> top;
    for (const auto& n : t.notes) {
        if (n.duration <= 0) continue;
        auto it = top.find(n.start);
        if (it == top.end() || n.pitch > it->second.pitch) top[n.start] = n;
    }
    std::vector<Note> line;
    for (auto& [tick, n] : top) line.push_back(n);
    return line;
}

double jaccard(const InvariantFingerprint& a, const InvariantFingerprint& b, std::size_t* shared) {
    std::size_t inter = 0;
    for (const auto& [u, occ] : a.units) if (b.units.count(u)) ++inter;
    if (shared) *shared = inter;
    std::size_t uni = a.units.size() + b.units.size() - inter;
    return uni ? double(inter) / double(uni) : 0.0;
}

bool approvedProvenance(const std::string& p) {
    return p == "original" || (p.rfind("project:fixture:", 0) == 0 && p.size() > 16) || (p.rfind("project:output:", 0) == 0 && p.size() > 15);
}
}  // namespace

const char* fingerprintVoicesName(FingerprintVoices v) { return v == FingerprintVoices::All ? "all" : "top"; }

namespace {
void addLineUnits(InvariantFingerprint& f, int ti, const std::string& voice, const std::vector<Note>& line) {
    const std::size_t k = static_cast<std::size_t>(f.unitSteps);
    if (line.size() < k + 2) return;
    std::vector<FingerprintStep> steps;  // steps[j] is the step into note j + 2
    for (std::size_t i = 2; i < line.size(); ++i) {
        double ratio = double(line[i].start - line[i - 1].start) / double(line[i - 1].start - line[i - 2].start);
        int rhythm = std::clamp(static_cast<int>(std::lround(2.0 * std::log2(ratio))), -6, 6);
        steps.push_back({std::clamp(line[i].pitch - line[i - 1].pitch, -12, 12), rhythm});
    }
    for (std::size_t j = 0; j + k <= steps.size(); ++j) {
        FingerprintUnit u(steps.begin() + static_cast<std::ptrdiff_t>(j), steps.begin() + static_cast<std::ptrdiff_t>(j + k));
        UnitOccurrence o;
        o.track = ti;
        o.start = line[j].start;
        Tick end = 0;
        for (std::size_t n = j; n < j + k + 2; ++n) {
            o.noteIds.push_back(line[n].id);
            end = std::max(end, line[n].end());
        }
        o.end = end;
        o.voice = voice;
        f.units[u].push_back(std::move(o));
    }
}
}  // namespace

InvariantFingerprint invariantFingerprint(const Composition& c, int unitSteps, FingerprintVoices voices) {
    InvariantFingerprint f;
    f.unitSteps = unitSteps;
    if (unitSteps < 1) return f;
    for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
        const Track& t = c.tracks[ti];
        if (!pitchedTrack(t)) continue;
        if (voices == FingerprintVoices::Top) addLineUnits(f, static_cast<int>(ti), "top1", skyline(t));
        else
            for (const auto& vl : voiceLines(t)) addLineUnits(f, static_cast<int>(ti), vl.label, vl.notes);
    }
    return f;
}

FingerprintComparison compareFingerprints(const InvariantFingerprint& a, const InvariantFingerprint& b) {
    FingerprintComparison r;
    r.disclaimer = kSimilarityDisclaimer;
    if (a.empty() || b.empty()) return r;
    r.known = true;
    std::size_t shared = 0;
    r.similarity = jaccard(a, b, &shared);
    r.distance = 1.0 - r.similarity;
    r.containmentAinB = double(shared) / double(a.units.size());
    r.containmentBinA = double(shared) / double(b.units.size());
    for (const auto& [u, occ] : a.units) {
        auto it = b.units.find(u);
        if (it != b.units.end()) r.matches.push_back({u, occ, it->second});
    }
    return r;
}

Result<BatchDiversityReport> analyzeBatchDiversity(const std::vector<NamedComposition>& batch, const std::vector<ReferencePiece>& references,
                                                   const DiversityOptions& o) {
    using R = Result<BatchDiversityReport>;
    if (o.unitSteps < 1 || !(o.duplicateThreshold > 0.0 && o.duplicateThreshold <= 1.0) || o.coverageK < 1)
        return R::fail("originality.bad_options", "unitSteps >= 1, 0 < duplicateThreshold <= 1 and coverageK >= 1 are required");
    for (const auto& ref : references)
        if (!approvedProvenance(ref.provenance))
            return R::fail("originality.unapproved_reference",
                           "reference '" + ref.name + "' has provenance '" + ref.provenance + "'; only original material or the project's own fixtures/outputs are accepted");
    BatchDiversityReport rep;
    rep.disclaimer = kSimilarityDisclaimer;
    const std::size_t n = batch.size();
    std::vector<InvariantFingerprint> fp;
    for (const auto& [name, c] : batch) fp.push_back(invariantFingerprint(c, o.unitSteps, o.voices));
    rep.similarity.assign(n, std::vector<double>(n, -1.0));
    for (std::size_t i = 0; i < n; ++i)
        for (std::size_t j = 0; j < n; ++j)
            if (!fp[i].empty() && !fp[j].empty()) rep.similarity[i][j] = jaccard(fp[i], fp[j], nullptr);
    std::size_t withFp = 0, duplicates = 0, nearestCount = 0;
    double nearestSum = 0.0, nearestMin = std::numeric_limits<double>::infinity();
    for (std::size_t i = 0; i < n; ++i) {
        BatchItemResult it;
        it.name = batch[i].first;
        it.hasFingerprint = !fp[i].empty();
        it.units = fp[i].units.size();
        if (it.hasFingerprint) {
            ++withFp;
            for (std::size_t j = 0; j < i; ++j)
                if (rep.similarity[i][j] >= o.duplicateThreshold) { it.duplicateOf = static_cast<int>(j); ++duplicates; break; }
            for (std::size_t j = 0; j < n; ++j) {
                if (j == i || rep.similarity[i][j] < 0) continue;
                double d = 1.0 - rep.similarity[i][j];
                if (it.nearest < 0 || d < it.nearestDistance) { it.nearest = static_cast<int>(j); it.nearestDistance = d; }
            }
            if (it.nearest >= 0) {
                ++nearestCount;
                nearestSum += it.nearestDistance;
                nearestMin = std::min(nearestMin, it.nearestDistance);
            }
        }
        rep.items.push_back(std::move(it));
    }
    if (withFp >= 2) { rep.duplicateRateKnown = true; rep.duplicateRate = double(duplicates) / double(withFp); }
    if (nearestCount > 0) { rep.nearestKnown = true; rep.meanNearestDistance = nearestSum / double(nearestCount); rep.minNearestDistance = nearestMin; }

    std::vector<std::pair<std::string, InvariantFingerprint>> refs;
    for (const auto& ref : references) {
        auto f = invariantFingerprint(ref.composition, o.unitSteps, o.voices);
        if (!f.empty()) refs.push_back({ref.name, std::move(f)});
    }
    rep.referencesWithFingerprint = refs.size();
    for (std::size_t i = 0; i < n; ++i) {
        if (fp[i].empty()) continue;
        for (const auto& [name, f] : refs) {
            double d = 1.0 - jaccard(fp[i], f, nullptr);
            if (!rep.items[i].referenceKnown || d < rep.items[i].nearestReferenceDistance) {
                rep.items[i].referenceKnown = true;
                rep.items[i].nearestReference = name;
                rep.items[i].nearestReferenceDistance = d;
            }
        }
    }
    if (refs.size() >= 2 && withFp >= 1) {
        rep.coverageKnown = true;
        std::size_t covered = 0;
        const std::size_t k = std::min(static_cast<std::size_t>(o.coverageK), refs.size() - 1);
        for (std::size_t r = 0; r < refs.size(); ++r) {
            std::vector<double> others;
            for (std::size_t q = 0; q < refs.size(); ++q)
                if (q != r) others.push_back(1.0 - jaccard(refs[r].second, refs[q].second, nullptr));
            std::sort(others.begin(), others.end());
            const double radius = others[k - 1];
            bool hit = false;
            for (std::size_t i = 0; i < n && !hit; ++i) {
                if (fp[i].empty()) continue;
                double d = 1.0 - jaccard(fp[i], refs[r].second, nullptr);
                hit = d < radius || d == 0.0;
            }
            if (hit) { ++covered; rep.coveredReferences.push_back(refs[r].first); }
        }
        rep.coverage = double(covered) / double(refs.size());
    }

    // MG-2415: the same figures over the references, the pairwise means and the differences batch minus reference.
    ReferenceComparison& cmp = rep.referenceComparison;
    const std::size_t m = refs.size();
    if (m >= 2) {
        std::size_t refDuplicates = 0;
        double sum = 0.0, low = std::numeric_limits<double>::infinity();
        for (std::size_t r = 0; r < m; ++r) {
            for (std::size_t q = 0; q < r; ++q)
                if (jaccard(refs[r].second, refs[q].second, nullptr) >= o.duplicateThreshold) { ++refDuplicates; break; }
            double nearest = std::numeric_limits<double>::infinity();
            for (std::size_t q = 0; q < m; ++q)
                if (q != r) nearest = std::min(nearest, 1.0 - jaccard(refs[r].second, refs[q].second, nullptr));
            sum += nearest;
            low = std::min(low, nearest);
        }
        cmp.duplicateRateKnown = true;
        cmp.duplicateRate = double(refDuplicates) / double(m);
        cmp.nearestKnown = true;
        cmp.meanNearestDistance = sum / double(m);
        cmp.minNearestDistance = low;
        double pairSum = 0.0;
        for (std::size_t r = 0; r < m; ++r)
            for (std::size_t q = r + 1; q < m; ++q) pairSum += 1.0 - jaccard(refs[r].second, refs[q].second, nullptr);
        cmp.referenceMeanPairKnown = true;
        cmp.referenceMeanPairDistance = pairSum / double(m * (m - 1) / 2);
    }
    {
        std::size_t pairs = 0;
        double pairSum = 0.0;
        for (std::size_t i = 0; i < n; ++i)
            for (std::size_t j = i + 1; j < n; ++j)
                if (!fp[i].empty() && !fp[j].empty()) { ++pairs; pairSum += 1.0 - jaccard(fp[i], fp[j], nullptr); }
        if (pairs > 0) { cmp.batchMeanPairKnown = true; cmp.batchMeanPairDistance = pairSum / double(pairs); }
    }
    if (withFp >= 1 && m >= 1) {
        double between = 0.0;
        for (std::size_t i = 0; i < n; ++i) {
            if (fp[i].empty()) continue;
            for (const auto& [name, f] : refs) between += 1.0 - jaccard(fp[i], f, nullptr);
        }
        cmp.betweenMeanKnown = true;
        cmp.betweenMeanDistance = between / double(withFp * m);
    }
    if (rep.duplicateRateKnown && cmp.duplicateRateKnown) { cmp.duplicateRateDeltaKnown = true; cmp.duplicateRateDelta = rep.duplicateRate - cmp.duplicateRate; }
    if (rep.nearestKnown && cmp.nearestKnown) { cmp.meanNearestDeltaKnown = true; cmp.meanNearestDelta = rep.meanNearestDistance - cmp.meanNearestDistance; }
    if (cmp.batchMeanPairKnown && cmp.referenceMeanPairKnown) { cmp.meanPairDeltaKnown = true; cmp.meanPairDelta = cmp.batchMeanPairDistance - cmp.referenceMeanPairDistance; }
    return rep;
}

// ---------------- MG-1231 archive merge explanation ----------------

namespace {
std::string fixed3(double v) {
    char b[32];
    std::snprintf(b, sizeof b, "%.3f", v);
    return b;
}
}  // namespace

Result<ArchiveMergeReport> explainArchiveMerges(const RankingResult& ranking, double archiveMinDistance, const std::vector<NamedComposition>& music,
                                                const std::map<std::string, std::string>& classOf, const ArchiveMergeOptions& o) {
    using R = Result<ArchiveMergeReport>;
    if (o.unitSteps < 1 || !(o.nearCopyThreshold > 0.0 && o.nearCopyThreshold <= 1.0))
        return R::fail("originality.bad_options", "unitSteps >= 1 and 0 < nearCopyThreshold <= 1 are required");
    std::map<std::string, const Composition*> byId;
    for (const auto& [name, c] : music) byId.emplace(name, &c);
    std::map<std::string, InvariantFingerprint> prints;
    auto print = [&](const std::string& id) -> const InvariantFingerprint* {
        auto it = byId.find(id);
        if (it == byId.end()) return nullptr;
        auto p = prints.find(id);
        if (p == prints.end()) p = prints.emplace(id, invariantFingerprint(*it->second, o.unitSteps)).first;
        return p->second.empty() ? nullptr : &p->second;
    };
    std::map<std::size_t, std::string> idOfIndex;
    for (const auto& c : ranking.ranked) idOfIndex[c.index] = c.id;
    ArchiveMergeReport rep;
    rep.disclaimer = kSimilarityDisclaimer;
    std::map<std::string, ArchiveClassRate> rates;
    for (const auto& d : ranking.archiveDecisions) {
        ArchiveMergeExplanation e;
        e.id = d.id;
        e.decision = d.decision;
        e.minDistance = archiveMinDistance;
        auto cl = classOf.find(d.id);
        e.cls = cl == classOf.end() ? "unlabelled" : cl->second;
        auto& rate = rates[e.cls];
        rate.cls = e.cls;
        ++rate.total;
        if (d.decision == "kept") {
            ++rate.kept;
            e.explanation = "kept in the archive";
        } else if (d.decision == "merged" && d.mergedInto) {
            ++rate.dropped;
            e.mergedInto = idOfIndex[*d.mergedInto];
            e.objectiveDistance = d.distance;
            const InvariantFingerprint* a = print(e.id);
            const InvariantFingerprint* b = print(e.mergedInto);
            if (a && b) {
                e.musicKnown = true;
                e.musicSimilarity = compareFingerprints(*a, *b).similarity;
            }
            const std::string dist = "RMS distance " + fixed3(e.objectiveDistance) + " < archive minimum distance " + fixed3(archiveMinDistance);
            if (e.musicKnown && e.musicSimilarity >= o.nearCopyThreshold) {
                e.reason = "near_copy";
                e.explanation = "near copy of " + e.mergedInto + ": musical similarity " + fixed3(e.musicSimilarity) + " >= " + fixed3(o.nearCopyThreshold) +
                                "; objective " + dist;
            } else {
                e.reason = "objective_vector_close";
                e.explanation = "merged into " + e.mergedInto + " only because their objective vectors are close (" + dist + "); " +
                                (e.musicKnown ? "musical similarity " + fixed3(e.musicSimilarity) + " is below " + fixed3(o.nearCopyThreshold) + ": musically distinct"
                                              : std::string("musical similarity unknown"));
            }
        } else {
            ++rate.notConsidered;
            e.explanation = d.decision == "archive_full" ? "not considered: the archive was full" : "not considered: every objective is unknown";
        }
        rep.entries.push_back(std::move(e));
    }
    for (auto& [k, r] : rates) {
        r.keepRate = r.total ? double(r.kept) / double(r.total) : 0.0;
        r.dropRate = r.total ? double(r.dropped) / double(r.total) : 0.0;
        rep.classes.push_back(r);
    }
    return rep;
}

}  // namespace mg::analysis
