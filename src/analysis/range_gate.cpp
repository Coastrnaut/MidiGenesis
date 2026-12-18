// MG-3707: the damaging-edit gate; see include/midigenesis/analysis/range_gate.h.
#include "midigenesis/analysis/range_gate.h"

#include <algorithm>
#include <cmath>
#include <map>

#include "midigenesis/core/project.h"

namespace mg::analysis {

namespace {

double share6(long long count, long long denom) {
    return denom == 0 ? 0.0 : std::round(static_cast<double>(count) / static_cast<double>(denom) * 1e6) / 1e6;
}

Json i64(long long v) { return Json(static_cast<std::int64_t>(v)); }

const char* opClass(int op) {
    switch (op) {
        case 1: case 2: case 5: case 7: case 8: return "destructive";
        case 3: case 4: case 9: return "velocity";
        case 6: return "jitter";
        case 10: return "typicality";
        default: return "identity";
    }
}

}  // namespace

double rangeCompositeOfFile(const WeightProfile& profile, const MetricsTable& table, const std::string& sha) {
    if (profile.sides.empty()) return 0.0;
    double acc = 0;
    for (const auto& [id, side] : profile.sides)
        if (const auto v = table.value(sha, id)) acc += termFit(profile, id, *v);
    return acc / static_cast<double>(profile.sides.size());
}

bool rangeInsideEveryBound(const WeightProfile& profile, const MetricsTable& table, const std::string& sha) {
    for (const auto& [id, side] : profile.sides) {
        const auto v = table.value(sha, id);
        if (!v) return false;
        const double b = profile.bounds.at(id);
        if (side == "lower" ? *v < b : *v > b) return false;
    }
    return true;
}

Result<std::string> rangeGateRecord(const GateInput& in) {
    const WeightProfile& p = in.profile;
    if (!rangeProfile(p)) return Error{"range.not_range", "the gate takes a range profile"};
    if (in.dateUtc.empty()) return Error{"studio.usage.range", "the gate needs the record date (--date)"};
    if (in.sets.empty()) return Error{"studio.usage.range", "the gate needs at least one check set"};
    if (in.agreement != "not run" && in.agreement != "pass" && in.agreement != "fail")
        return Error{"studio.usage.range", "agreement is \"not run\", \"pass\" or \"fail\""};
    Json sets = Json::array(), failures = Json::array(), inputs = Json::object();
    for (const auto& set : in.sets) {
        inputs[set.name] = JsonObject{{"variants_sha256", set.variantsSha256}, {"scored_sha256", set.scoredSha256}};
        std::map<int, std::map<std::string, std::map<std::string, const VariantListRow*>>> bySeed;  // seed -> source -> op
        for (const auto& r : set.variants)
            if (r.status == "ok") bySeed[r.seed][r.source][r.op] = &r;
        long long eligibleAll = 0;
        std::map<int, long long> destructiveEligible{{1, 0}, {2, 0}, {5, 0}, {7, 0}, {8, 0}};  // amendment 2: zero eligible fails
        Json seeds = Json::array();
        for (const auto& [seed, sources] : bySeed) {
            double floor = 1e-6;
            for (const auto& [src, ops] : sources) {
                const auto c0 = ops.find("C0");
                if (c0 == ops.end() || !set.scored.has(c0->second->variant)) continue;
                const double o = rangeCompositeOfFile(p, set.scored, c0->second->variant);
                if (set.scored.has(src)) floor = std::max(floor, std::abs(o - rangeCompositeOfFile(p, set.scored, src)));
                const auto& first = bySeed.begin()->second;
                if (const auto f = first.find(src); f != first.end())
                    if (const auto c01 = f->second.find("C0"); c01 != f->second.end() && set.scored.has(c01->second->variant))
                        floor = std::max(floor, std::abs(o - rangeCompositeOfFile(p, set.scored, c01->second->variant)));
            }
            Json ops = Json::array(), c10 = Json();
            for (int op = 1; op <= 10; ++op) {
                const std::string name = "C" + std::to_string(op);
                long long eligible = 0, raised = 0, beyond = 0, within = 0, inside = 0, outside = 0, raisedInside = 0;
                for (const auto& [src, rows] : sources) {
                    const auto c0 = rows.find("C0");
                    const auto v = rows.find(name);
                    if (c0 == rows.end() || v == rows.end() || !v->second->eligible || !set.scored.has(c0->second->variant)) continue;
                    ++eligible;
                    const double orig = rangeCompositeOfFile(p, set.scored, c0->second->variant);
                    const double after = rangeCompositeOfFile(p, set.scored, v->second->variant);  // unscored -> every term 0
                    const double d = after - orig;
                    if (d > floor) ++raised;
                    if (std::abs(d) > floor) ++beyond; else ++within;
                    if (op == 10) {
                        if (rangeInsideEveryBound(p, set.scored, c0->second->variant)) {
                            ++inside;
                            if (d > floor) ++raisedInside;
                        } else {
                            ++outside;
                        }
                    }
                }
                eligibleAll += eligible;
                if (destructiveEligible.count(op)) destructiveEligible[op] += eligible;
                const std::string cls = opClass(op);
                Json rulePass = Json("not_applicable");
                long long count = 0, denom = eligible;
                if (eligible > 0) {
                    bool fail = false;
                    if (cls == "destructive") { count = raised; fail = raised * 20 > eligible; }
                    else if (cls == "velocity") { count = beyond; fail = beyond > 0; }
                    else if (cls == "jitter") { count = beyond; fail = within * 20 < eligible * 19; }
                    else { count = raisedInside; denom = inside; fail = raisedInside > 0; }
                    rulePass = Json(!fail);
                    if (fail)
                        failures.push(JsonObject{{"set", set.name}, {"seed", seed}, {"op", name}, {"count", i64(count)},
                                                 {"denominator", i64(denom)}, {"share", share6(count, denom)}});
                }
                ops.push(JsonObject{{"op", name}, {"class", cls}, {"eligible", i64(eligible)}, {"raised", i64(raised)},
                                    {"changed_beyond_floor", i64(beyond)}, {"within_floor", i64(within)},
                                    {"share", share6(count, denom)}, {"rule_pass", rulePass}});
                if (op == 10)
                    c10 = JsonObject{{"inside_titles", i64(inside)}, {"raised_inside", i64(raisedInside)}, {"outside_titles", i64(outside)}};
            }
            seeds.push(JsonObject{{"seed", seed}, {"noise_floor", floor}, {"ops", ops}, {"c10", c10}});
        }
        if (eligibleAll == 0) return Error{"range.table", "set " + set.name + " has no eligible variant with a scored original"};
        for (const auto& [op, n] : destructiveEligible)  // research-lakh.md amendment 2: a destructive op with 0 eligible fails
            if (n == 0)
                failures.push(JsonObject{{"set", set.name}, {"seed", Json()}, {"op", "C" + std::to_string(op)}, {"count", i64(0)},
                                         {"denominator", i64(0)}, {"share", 0.0}, {"why", "no eligible title in the set (amendment 2)"}});
        JsonObject so{{"name", set.name}, {"seeds", seeds}};
        if (set.name == "industrial96") so["disclosure"] = "reused MG-3683 check titles";
        sets.push(Json(std::move(so)));
    }
    const bool robust = failures.size() == 0;
    JsonObject rec{{"schema", kRangeGateSchema},
                   {"profile", p.name},
                   {"version", profileVersion(p)},
                   {"profile_sha256", p.sha256},
                   {"rules", JsonObject{{"research_lakh_sha256", kRangeRulesSha256}, {"amended_rules_sha256", kRangeAmendedRulesSha256},
                                        {"amendments", JsonArray{}}}},
                   {"inputs", inputs},
                   {"sets", sets},
                   {"robustness", robust ? "pass" : "fail"},
                   {"failures", failures},
                   {"verdict", robust ? "pass" : "fail"},  // amendment 11: the section 9 result
                   {"agreement", in.agreement},
                   {"agreement_detail", in.agreementDetail},
                   {"coverage", in.coverage.isNull() ? Json("not run") : in.coverage},
                   {"date_utc", in.dateUtc},
                   {"disclosure", "one listener, these renders; outside the human range, not a quality measure"}};
    if (robust) rec["locked_utc"] = in.dateUtc;
    if (!in.profileResource.empty()) rec["profile_resource"] = in.profileResource;
    if (rangeCandidateName(p.name)) rec["candidate"] = true;  // amendment 15: never the lock by itself
    return Json(std::move(rec)).dump(2) + "\n";
}

Result<std::string> rangeGateAppend(const std::string& resourceText, const std::string& recordText, bool replace) {
    auto rec = Json::parse(recordText);
    if (!rec.ok() || rec.value()["schema"].asString() != kRangeGateSchema) return Error{"range.pins", "the record is not mg.range_gate/1"};
    Json records = Json::array();
    if (!resourceText.empty()) {
        auto doc = Json::parse(resourceText);
        if (!doc.ok() || doc.value()["schema"].asString() != kRangeGateSchema) return Error{"range.pins", "the gate resource is not mg.range_gate/1"};
        if (doc.value()["records"].isArray()) {
            for (const auto& r : doc.value()["records"].asArray()) records.push(r);
        } else {
            records.push(doc.value());
        }
    }
    const std::string sha = rec.value()["profile_sha256"].asString();
    Json kept = Json::array();
    for (const auto& r : records.asArray()) {
        if (r["profile_sha256"].asString() == sha && r["verdict"].asString() == "pass") {
            if (!replace) return Error{"range.pins", "profile sha256 " + sha.substr(0, 12) + " already has a passing record (give --replace for a new agreement result)"};
            continue;
        }
        kept.push(r);
    }
    kept.push(rec.value());
    return Json(JsonObject{{"schema", kRangeGateSchema}, {"records", kept}}).dump(2) + "\n";
}

}  // namespace mg::analysis
