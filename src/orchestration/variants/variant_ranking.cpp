// Variant ranking (MG-506). See include/midigenesis/orchestration/variant_ranking.h.
#include "midigenesis/orchestration/variant_ranking.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <set>
#include <utility>

#include "midigenesis/analysis/calibration.h"
#include "midigenesis/analysis/diversity.h"
#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/preference_feedback.h"

namespace mg::orch {

namespace {

Error fail(std::string code, std::string message) { return Error{std::move(code), std::move(message)}; }

std::string num(double v) {
    char b[48];
    std::snprintf(b, sizeof b, "%.3g", v);
    return b;
}

std::string criterionName(const MetricCriterion& m) {
    std::string s = "metric:" + m.metric + " (" + analysis::senseName(m.sense);
    if (m.sense == analysis::ObjectiveSense::Target) s += " " + num(m.low) + ".." + num(m.high);
    return s + ")";
}

Json criteriaJson(const RankingCriteria& c) {
    Json j = Json::object();
    Json ms = Json::array();
    for (const auto& m : c.metrics) {
        Json o = Json::object();
        o["metric"] = Json(m.metric);
        o["sense"] = Json(analysis::senseName(m.sense));
        o["weight"] = Json(m.weight);
        o["low"] = Json(m.low);
        o["high"] = Json(m.high);
        ms.push(std::move(o));
    }
    j["metrics"] = std::move(ms);
    j["preferenceWeight"] = Json(c.preferenceWeight);
    j["diversity"] = Json(c.diversity);
    j["unknowns"] = Json(std::string(unknownPlacementName(c.unknowns)));
    return j;
}

struct Item {
    std::size_t index = 0;
    LoadedCandidate loaded;
    RankedVariant row;
    analysis::InvariantFingerprint fingerprint;
    bool anyUnknown = false;
};

}  // namespace

std::string_view unknownPlacementName(UnknownPlacement p) { return p == UnknownPlacement::UnknownLast ? "unknown_last" : "known_criteria_only"; }

Json VariantRanking::toJson() const {
    Json j = Json::object();
    j["schema"] = Json(kVariantRankingSchema);
    j["criteria"] = criteriaJson(criteria);
    j["preferenceSufficiency"] = Json(preferenceSufficiency);
    j["preferenceLabel"] = Json(preferenceLabel);
    j["preferenceChoices"] = Json(static_cast<std::int64_t>(preferenceChoices));
    j["inputsHash"] = Json(inputsHash);
    j["note"] = Json(note);
    Json rows = Json::array();
    for (const auto& r : order) {
        Json o = Json::object();
        o["position"] = Json(static_cast<std::int64_t>(r.position));
        o["candidate"] = Json(r.candidate);
        Json cs = Json::array();
        for (const auto& c : r.criteria) {
            Json e = Json::object();
            e["name"] = Json(c.name);
            e["weight"] = Json(c.weight);
            if (c.value) e["value"] = Json(*c.value);
            if (c.raw) e["raw"] = Json(*c.raw);
            e["note"] = Json(c.note);
            cs.push(std::move(e));
        }
        o["criteria"] = std::move(cs);
        Json un = Json::array();
        for (const auto& u : r.unknown) un.push(Json(u));
        o["unknown"] = std::move(un);
        o["knownWeightShare"] = Json(r.knownWeightShare);
        if (r.relevance) o["relevance"] = Json(*r.relevance);
        if (r.similarity) o["similarity"] = Json(*r.similarity);
        o["similarTo"] = Json(static_cast<std::int64_t>(r.similarTo));
        o["diversityPenalty"] = Json(r.diversityPenalty);
        if (r.selectionValue) o["selectionValue"] = Json(*r.selectionValue);
        o["explanation"] = Json(r.explanation);
        rows.push(std::move(o));
    }
    j["order"] = std::move(rows);
    return j;
}

std::string VariantRanking::text() const {
    std::string t = note + "\n";
    if (!preferenceSufficiency.empty())
        t += "Your choices: " + std::to_string(preferenceChoices) + " (" + preferenceLabel + "; estimate " + preferenceSufficiency + ").\n";
    t += "Inputs hash " + inputsHash + "\n";
    for (const auto& r : order) t += std::to_string(r.position) + ". " + r.candidate.substr(0, 12) + ": " + r.explanation + "\n";
    return t;
}

Result<VariantRanking> rankVariants(ws::WorkspaceService& song, const std::vector<std::string>& candidates, const RankingCriteria& criteria) {
    if (candidates.empty() || candidates.size() > kMaxRankedVariants) return fail("orch.rank.count", "choose between 1 and 64 candidates to rank");
    {
        std::set<std::string> seen;
        for (const auto& c : candidates)
            if (!seen.insert(c).second) return fail("orch.rank.duplicate", "candidate " + c.substr(0, 12) + " is listed twice");
    }
    if (criteria.metrics.empty() && criteria.preferenceWeight == 0.0)
        return fail("orch.rank.criteria", "choose at least one metric or use your recorded choices");
    if (!std::isfinite(criteria.preferenceWeight) || criteria.preferenceWeight < 0.0) return fail("orch.rank.weight", "the weight of your choices must be 0 or more");
    if (!std::isfinite(criteria.diversity) || criteria.diversity < 0.0 || criteria.diversity > 1.0)
        return fail("orch.rank.weight", "diversity is between 0 and 1");
    for (const auto& m : criteria.metrics) {
        const auto* spec = analysis::findMetricSpec(m.metric);
        if (!spec || spec->family == "audio") return fail("orch.rank.metric", "'" + m.metric + "' is not a registered symbolic metric");
        if (!std::isfinite(m.weight) || m.weight <= 0.0) return fail("orch.rank.weight", "every metric weight must be above 0");
        if (m.sense == analysis::ObjectiveSense::Target && !(m.low >= 0.0 && m.low <= m.high && m.high <= 1.0))
            return fail("orch.rank.weight", "a target band needs 0 <= low <= high <= 1");
    }

    std::vector<Item> items;
    items.reserve(candidates.size());
    for (std::size_t i = 0; i < candidates.size(); ++i) {
        auto l = loadCandidate(song, candidates[i]);
        if (!l.ok()) return l.error();
        Item it;
        it.index = i;
        it.loaded = std::move(l).take();
        it.row.candidate = it.loaded.recordHash;
        items.push_back(std::move(it));
    }
    const ws::TaskId task = items.front().loaded.record.task;
    for (const auto& it : items)
        if (it.loaded.record.task != task) return fail("orch.rank.task", "rank candidates of one task at a time");

    VariantRanking out;
    out.criteria = criteria;
    out.note = kVariantRankingNote;
    std::map<std::string, std::optional<double>> strength;  // candidate -> BT strength (only with comparisons)
    if (criteria.preferenceWeight > 0.0) {
        auto summary = preferenceSummary(song, task);
        if (!summary.ok()) return summary.error();
        out.preferenceSufficiency = summary.value().fit.sufficiency;
        out.preferenceLabel = summary.value().fit.dataLabel;
        out.preferenceChoices = summary.value().choices;
        auto active = activePreferences(song, task);
        if (!active.ok()) return active.error();
        for (const auto& r : active.value()) out.preferenceRecords.push_back(r.id);
        for (const auto& s : summary.value().fit.ranking)
            if (s.comparisons > 0) strength[s.id] = s.strength;
    }

    // Criterion values per candidate.
    double totalWeight = criteria.preferenceWeight;
    for (const auto& m : criteria.metrics) totalWeight += m.weight;
    for (auto& it : items) {
        const auto values = analysis::computeSymbolicMetrics(it.loaded.envelope.score);
        double known = 0.0, sum = 0.0;
        for (const auto& m : criteria.metrics) {
            CriterionValue cv;
            cv.name = criterionName(m);
            cv.weight = m.weight;
            const analysis::MetricValue* mv = nullptr;
            for (const auto& v : values)
                if (v.id == m.metric) mv = &v;
            const analysis::Objective ob{m.metric, m.sense, m.weight, m.low, m.high};
            cv.value = analysis::objectiveValue(ob, mv);
            if (mv && !mv->unknown) cv.raw = mv->value;
            cv.note = cv.value ? "measured " + num(mv->value) + " (confidence " + num(mv->confidence) + ")"
                               : "unknown: " + (mv ? mv->explanation : std::string("not computed"));
            if (cv.value) {
                known += m.weight;
                sum += m.weight * *cv.value;
            } else {
                it.row.unknown.push_back(cv.name);
            }
            it.row.criteria.push_back(std::move(cv));
        }
        if (criteria.preferenceWeight > 0.0) {
            CriterionValue cv;
            cv.name = "your choices";
            cv.weight = criteria.preferenceWeight;
            auto s = strength.find(it.loaded.recordHash);
            if (s != strength.end() && s->second) {
                cv.raw = *s->second;
                cv.value = 1.0 / (1.0 + std::exp(-*s->second));
                cv.note = "chance of being preferred over an average candidate here: " + num(*cv.value) + " (estimate " + out.preferenceSufficiency + ")";
                known += criteria.preferenceWeight;
                sum += criteria.preferenceWeight * *cv.value;
            } else {
                cv.note = "unknown: you have not compared this candidate";
                it.row.unknown.push_back(cv.name);
            }
            it.row.criteria.push_back(std::move(cv));
        }
        it.row.knownWeightShare = totalWeight > 0.0 ? known / totalWeight : 0.0;
        if (known > 0.0) it.row.relevance = sum / known;
        it.anyUnknown = !it.row.unknown.empty();
        if (criteria.diversity > 0.0) it.fingerprint = analysis::invariantFingerprint(it.loaded.envelope.score);
    }

    // Greedy maximal-marginal-relevance order; deterministic tie-breaks.
    std::vector<bool> placed(items.size(), false);
    std::vector<std::size_t> orderIdx;
    const double lambda = criteria.diversity;
    while (orderIdx.size() < items.size()) {
        auto tier = [&](const Item& it) {
            if (!it.row.relevance) return 2;
            return (criteria.unknowns == UnknownPlacement::UnknownLast && it.anyUnknown) ? 1 : 0;
        };
        int bestTier = 3;
        for (std::size_t i = 0; i < items.size(); ++i)
            if (!placed[i]) bestTier = std::min(bestTier, tier(items[i]));
        std::optional<std::size_t> best;
        double bestValue = 0.0;
        for (std::size_t i = 0; i < items.size(); ++i) {
            if (placed[i] || tier(items[i]) != bestTier) continue;
            auto& it = items[i];
            it.row.similarity.reset();
            it.row.similarTo = 0;
            it.row.diversityPenalty = 0.0;
            if (lambda > 0.0) {
                for (std::size_t k = 0; k < orderIdx.size(); ++k) {
                    const auto cmp = analysis::compareFingerprints(it.fingerprint, items[orderIdx[k]].fingerprint);
                    if (!cmp.known) continue;
                    if (!it.row.similarity || cmp.similarity > *it.row.similarity) {
                        it.row.similarity = cmp.similarity;
                        it.row.similarTo = k + 1;
                    }
                }
                it.row.diversityPenalty = lambda * it.row.similarity.value_or(0.0);
            }
            if (it.row.relevance) it.row.selectionValue = (1.0 - lambda) * *it.row.relevance - it.row.diversityPenalty;
            else it.row.selectionValue.reset();
            const double v = it.row.selectionValue.value_or(0.0);
            if (!best) {
                best = i;
                bestValue = v;
                continue;
            }
            const auto& b = items[*best];
            const bool better = v > bestValue + 1e-12 ||
                                (std::fabs(v - bestValue) <= 1e-12 &&
                                 (it.row.knownWeightShare > b.row.knownWeightShare + 1e-12 ||
                                  (std::fabs(it.row.knownWeightShare - b.row.knownWeightShare) <= 1e-12 && it.index < b.index)));
            if (better) {
                best = i;
                bestValue = v;
            }
        }
        placed[*best] = true;
        orderIdx.push_back(*best);
        items[*best].row.position = orderIdx.size();
    }

    for (std::size_t k = 0; k < orderIdx.size(); ++k) {
        RankedVariant r = items[orderIdx[k]].row;
        std::string e;
        if (r.relevance) {
            e = "relevance " + num(*r.relevance) + " = weighted mean of the known criteria:";
        } else {
            e = "no criterion could be measured for this candidate, so it is placed after every candidate with a known value:";
        }
        for (const auto& c : r.criteria) e += " " + c.name + " (weight " + num(c.weight) + ") " + (c.value ? num(*c.value) : std::string("unknown")) + ";";
        e += " known share of weight " + num(r.knownWeightShare) + ".";
        if (lambda > 0.0) {
            if (r.similarity)
                e += " Most similar to position " + std::to_string(r.similarTo) + " (similarity " + num(*r.similarity) + "), diversity penalty " +
                     num(r.diversityPenalty) + " at diversity " + num(lambda) + ".";
            else if (k > 0)
                e += " Similarity to earlier positions is unknown (no melodic fingerprint); no diversity penalty.";
        }
        if (r.selectionValue && lambda > 0.0) e += " Selection value " + num(*r.selectionValue) + ".";
        if (!r.unknown.empty()) {
            e += " Unknown:";
            for (const auto& u : r.unknown) e += " " + u + ";";
            if (criteria.unknowns == UnknownPlacement::UnknownLast && r.relevance) e += " placed after the fully measured candidates.";
        }
        r.explanation = e;
        out.order.push_back(std::move(r));
    }

    Json in = Json::object();
    Json cs = Json::array();
    for (const auto& c : candidates) cs.push(Json(c));
    in["candidates"] = std::move(cs);
    in["criteria"] = criteriaJson(criteria);
    Json pr = Json::array();
    for (const auto& p : out.preferenceRecords) pr.push(Json(p));
    in["preferenceRecords"] = std::move(pr);
    in["metricSchema"] = Json(analysis::kMetricSchemaVersion);
    in["schema"] = Json(kVariantRankingSchema);
    out.inputsHash = sha256Hex(in.dump());
    return out;
}

Result<VariantRanking> rankTaskVariants(ws::WorkspaceService& song, const ws::TaskId& task, const RankingCriteria& criteria) {
    auto list = listCandidates(song, task);
    if (!list.ok()) return list.error();
    std::vector<std::string> ids;
    for (const auto& c : list.value()) ids.push_back(c.recordHash);
    return rankVariants(song, ids, criteria);
}

}  // namespace mg::orch
