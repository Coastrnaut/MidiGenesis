// Diversity-preserving candidate selection (MG-764, R6-095). See include/midigenesis/orchestration/autonomy_select.h.
#include "midigenesis/orchestration/autonomy_select.h"

#include <algorithm>
#include <cmath>


namespace mg::orch {

namespace {

double round6(double v) { return std::round(v * 1e6) / 1e6; }

// a before b in the R6-010 order: satisfied desc, guard violations asc, Chebyshev asc.
int compareObjective(const LoopObjective& a, const LoopObjective& b) {
    if (a.satisfied != b.satisfied) return a.satisfied > b.satisfied ? -1 : 1;
    if (a.guardViolations != b.guardViolations) return a.guardViolations < b.guardViolations ? -1 : 1;
    if (a.chebyshev != b.chebyshev) return a.chebyshev < b.chebyshev ? -1 : 1;
    return 0;
}

bool guardRejects(const LoopEvaluation& e, const ArchiveSettings& s) {
    if (e.guardFlagged) return true;
    return s.recurrenceCeiling && (!e.recurrenceKnown || e.recurrence > *s.recurrenceCeiling);
}

}  // namespace

Json ArchiveSettings::toJson() const {
    JsonObject o;
    o["size"] = Json(size);
    o["lambda"] = Json(lambda);
    o["threshold"] = Json(threshold);
    o["recurrence_ceiling"] = recurrenceCeiling ? Json(*recurrenceCeiling) : Json();
    o["greedy"] = Json(greedy);
    return Json(std::move(o));
}

std::optional<std::string> validateArchiveSettings(const ArchiveSettings& s) {
    if (s.size < 1 || s.size > kMaxArchiveSize) return "archive size must be 1..16";
    if (!(s.lambda >= 0.0 && s.lambda <= 1.0)) return "lambda must be 0..1";
    if (!(s.threshold >= 0.0 && s.threshold <= 1.0)) return "similarity threshold must be 0..1";
    if (s.recurrenceCeiling && !(*s.recurrenceCeiling >= 0.0 && *s.recurrenceCeiling <= 1.0)) return "recurrence ceiling must be 0..1";
    return std::nullopt;
}

Json ArchiveEntry::toJson() const {
    JsonObject o;
    o["revision"] = Json(revision);
    o["satisfied"] = Json(satisfied);
    o["hard_total"] = Json(hardTotal);
    o["chebyshev"] = Json(round6(chebyshev));
    o["admitted"] = Json(admitted);
    o["mmr"] = Json(round6(mmr));
    o["max_similarity"] = Json(round6(maxSimilarity));
    return Json(std::move(o));
}

Json ArchiveRejection::toJson() const {
    JsonObject o;
    o["revision"] = Json(revision);
    o["code"] = Json(code);
    o["similarity"] = similarity ? Json(round6(*similarity)) : Json();
    return Json(std::move(o));
}

bool ArchiveReport::rejectedByGuard(std::size_t index) const {
    for (const auto& r : rejected)
        if (r.index == index && r.code == kSelectRecurrenceCode) return true;
    return false;
}

Json ArchiveReport::toJson() const {
    JsonArray e, r, s;
    for (const auto& x : entries) e.push_back(x.toJson());
    std::vector<ArchiveRejection> byRevision = rejected;
    std::sort(byRevision.begin(), byRevision.end(), [](const ArchiveRejection& a, const ArchiveRejection& b) {
        return a.revision != b.revision ? a.revision < b.revision : a.code < b.code;
    });
    for (const auto& x : byRevision) r.push_back(x.toJson());
    for (double v : similarities) s.push_back(Json(round6(v)));
    return Json(JsonObject{{"entries", Json(std::move(e))}, {"rejected", Json(std::move(r))}, {"similarities", Json(std::move(s))}, {"settings", settings.toJson()}});
}

ArchiveReport buildArchive(const std::vector<const LoopCandidate*>& candidates, const ArchiveSettings& s,
                           std::map<std::string, analysis::InvariantFingerprint>* fingerprints, std::optional<std::size_t> incumbent) {
    ArchiveReport rep;
    rep.settings = s;
    struct Item {
        std::size_t index;
        const LoopCandidate* c;
        LoopObjective obj;
    };
    std::vector<Item> items;
    for (std::size_t i = 0; i < candidates.size(); ++i) {
        const LoopCandidate* c = candidates[i];
        if (guardRejects(c->evaluation, s)) {
            rep.rejected.push_back({i, c->evaluation.revision, kSelectRecurrenceCode, std::nullopt});
            continue;
        }
        items.push_back({i, c, loopObjective(c->evaluation)});
    }
    std::sort(items.begin(), items.end(), [&](const Item& a, const Item& b) {
        if (int k = compareObjective(a.obj, b.obj)) return k < 0;
        if (incumbent && (a.index == *incumbent) != (b.index == *incumbent)) return a.index == *incumbent;
        if (a.c->evaluation.revision != b.c->evaluation.revision) return a.c->evaluation.revision < b.c->evaluation.revision;
        return a.index < b.index;
    });
    {  // a repeated revision keeps its first (best-ordered) copy
        std::vector<Item> unique;
        for (const auto& it : items) {
            bool seen = false;
            for (const auto& u : unique) seen = seen || u.c->evaluation.revision == it.c->evaluation.revision;
            if (seen) {
                rep.rejected.push_back({it.index, it.c->evaluation.revision, "duplicate_revision", std::nullopt});
                continue;
            }
            unique.push_back(it);
        }
        items = std::move(unique);
    }
    std::map<std::string, analysis::InvariantFingerprint> local;
    auto& prints = fingerprints ? *fingerprints : local;
    auto print = [&](const LoopCandidate& c) -> const analysis::InvariantFingerprint& {
        auto it = prints.find(c.evaluation.revision);
        if (it == prints.end())
            it = prints.emplace(c.evaluation.revision, analysis::invariantFingerprint(c.project.score, 4, analysis::FingerprintVoices::All)).first;
        return it->second;
    };
    if (items.empty()) {
        std::sort(rep.rejected.begin(), rep.rejected.end(), [](const ArchiveRejection& a, const ArchiveRejection& b) { return a.index < b.index; });
        return rep;
    }
    auto entryOf = [](const Item& it, std::string admitted, double mmr, double maxSim) {
        const LoopEvaluation& e = it.c->evaluation;
        return ArchiveEntry{it.index, e.revision, e.satisfiedHard, e.hardTotal, it.obj.chebyshev, std::move(admitted), mmr, maxSim};
    };
    std::vector<const Item*> kept{&items.front()};
    rep.entries.push_back(entryOf(items.front(), "best", 0, 0));
    const int size = s.greedy ? 1 : s.size;
    std::size_t at = 1;
    while (at < items.size()) {
        // one tier: the same satisfied count
        std::size_t end = at;
        while (end < items.size() && items[end].obj.satisfied == items[at].obj.satisfied) ++end;
        std::vector<const Item*> open;
        for (std::size_t k = at; k < end; ++k) open.push_back(&items[k]);
        while (!open.empty()) {
            if (static_cast<int>(kept.size()) >= size) {
                for (const Item* it : open) rep.rejected.push_back({it->index, it->c->evaluation.revision, "archive_full", std::nullopt});
                open.clear();
                break;
            }
            const Item* pick = nullptr;
            double pickScore = 0, pickSim = 0;
            std::vector<const Item*> still;
            for (const Item* it : open) {
                double maxSim = 0;
                bool unknown = false;
                for (const Item* k : kept) {
                    const auto cmp = analysis::compareFingerprints(print(*it->c), print(*k->c));
                    if (!cmp.known) {
                        unknown = true;
                        break;
                    }
                    maxSim = std::max(maxSim, cmp.similarity);
                }
                if (unknown) {
                    rep.rejected.push_back({it->index, it->c->evaluation.revision, "similarity_unknown", std::nullopt});
                    continue;
                }
                if (maxSim >= s.threshold) {
                    rep.rejected.push_back({it->index, it->c->evaluation.revision, "near_duplicate", maxSim});
                    continue;
                }
                still.push_back(it);
                const LoopEvaluation& e = it->c->evaluation;
                const double relevance = (static_cast<double>(e.satisfiedHard) + 1.0 - it->obj.chebyshev) / (static_cast<double>(e.hardTotal) + 1.0);
                const double score = s.lambda * relevance - (1.0 - s.lambda) * maxSim;
                if (!pick || score > pickScore || (score == pickScore && e.revision < pick->c->evaluation.revision)) {
                    pick = it;
                    pickScore = score;
                    pickSim = maxSim;
                }
            }
            if (!pick) break;
            kept.push_back(pick);
            rep.entries.push_back(entryOf(*pick, "mmr", pickScore, pickSim));
            still.erase(std::find(still.begin(), still.end(), pick));
            open = std::move(still);
        }
        at = end;
    }
    for (std::size_t i = 0; i < kept.size(); ++i)
        for (std::size_t j = i + 1; j < kept.size(); ++j) {
            const auto cmp = analysis::compareFingerprints(print(*kept[i]->c), print(*kept[j]->c));
            rep.similarities.push_back(cmp.known ? cmp.similarity : -1.0);
        }
    std::sort(rep.rejected.begin(), rep.rejected.end(), [](const ArchiveRejection& a, const ArchiveRejection& b) { return a.index < b.index; });
    return rep;
}

ArchiveReport buildArchive(const std::vector<LoopCandidate>& candidates, const ArchiveSettings& s) {
    std::vector<const LoopCandidate*> ptrs;
    for (const auto& c : candidates) ptrs.push_back(&c);
    return buildArchive(ptrs, s);
}

int ArchiveSelector::select(const LoopCandidate& current, const std::vector<LoopCandidate>& pool, std::string& reason) {
    if (validateArchiveSettings(s_)) {
        reason = "invalid_settings";
        return -1;
    }
    // candidates: the held archive, the current song, then the pool
    std::vector<const LoopCandidate*> all;
    for (const auto& h : held_) all.push_back(&h);
    all.push_back(&current);
    const std::size_t poolFrom = all.size();
    for (const auto& p : pool) all.push_back(&p);
    last_ = buildArchive(all, s_, &prints_, poolFrom - 1);
    bool allGuarded = !pool.empty();
    for (std::size_t k = 0; k < pool.size(); ++k)
        if (!last_.rejectedByGuard(poolFrom + k)) allGuarded = false;
    std::vector<LoopCandidate> next;
    for (const auto& e : last_.entries) next.push_back(*all[e.index]);
    int pick = -1;
    if (!last_.entries.empty() && last_.entries.front().index >= poolFrom) {
        const LoopCandidate& best = *all[last_.entries.front().index];
        // strictly better than the current song under the same order (a tie is no improvement)
        if (best.evaluation.revision != current.evaluation.revision &&
            (guardRejects(current.evaluation, s_) || compareObjective(loopObjective(best.evaluation), loopObjective(current.evaluation)) < 0))
            pick = static_cast<int>(last_.entries.front().index - poolFrom);
    }
    held_ = std::move(next);
    reason = pick >= 0 ? "better" : allGuarded ? "guard" : "not_better";
    return pick;
}

std::vector<std::string> ArchiveSelector::fallbacks() const {
    std::vector<std::string> out;
    for (std::size_t i = 1; i < held_.size(); ++i) out.push_back(held_[i].evaluation.revision);
    return out;
}

}  // namespace mg::orch
