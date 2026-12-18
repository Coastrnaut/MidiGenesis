// MG-3707: the damaging-edit gate on a planted synthetic world (no dataset, no MIDI): composites from planted metric
// tables, the C0 noise floor, each operator class passing and failing, C10's inside/outside split, the record and its
// lock behaviour through MG-3706's guard, the candidate record and the append rules.
#include "mg_test_main.h"
#include <cmath>
#include <chrono>
#include <cstdio>
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/analysis/range_gate.h"
#include "midigenesis/core/project.h"

namespace an = mg::analysis;
using mg::Json;
using mg::JsonObject;

#define RG_CHECK(c)                                                         \
    do {                                                                    \
        if (!(c)) {                                                         \
            std::fprintf(stderr, "range_gate_check: %s:%d: %s\n", __FILE__, __LINE__, #c); \
            return 1;                                                       \
        }                                                                   \
    } while (0)

namespace {

const char* kProfile = R"({"schema": "mg.range_profile/1", "name": "range-test", "version": "range-test", "genre": "Test",
 "terms": [{"metric": "a.lo", "side": "lower", "bound": 0.4, "width": 0.2},
           {"metric": "b.hi", "side": "upper", "bound": 0.6, "width": 0.1},
           {"metric": "c.lo", "side": "lower", "bound": 0.2, "width": 0.5}]})";

// A planted world of `n` sources and one seed. `edit(op, i)` returns the metric values of source i's variant under op
// (C0 returns the original). Every variant is eligible and scored.

an::GateSet world(int n, const std::function<std::vector<double>(int op, int i)>& edit, const std::string& name = "funk200") {
    an::GateSet s;
    s.name = name;
    s.scored.metrics = {"a.lo", "b.hi", "c.lo"};
    s.scored.column = {{"a.lo", 0}, {"b.hi", 1}, {"c.lo", 2}};
    s.scoredSha256 = std::string(64, '1');
    s.variantsSha256 = std::string(64, '2');
    for (int i = 0; i < n; ++i) {
        const std::string src = "src" + std::to_string(i);
        const auto base = edit(0, i);
        s.scored.bySha[src] = {base[0], base[1], base[2]};
        for (int op = 0; op <= 10; ++op) {
            const std::string v = "v" + std::to_string(op) + "_" + std::to_string(i);
            const auto vals = edit(op, i);
            s.scored.bySha[v] = {vals[0], vals[1], vals[2]};
            an::VariantListRow r;
            r.source = src;
            r.op = "C" + std::to_string(op);
            r.variant = v;
            r.seed = 1;
            r.status = "ok";
            r.eligible = true;
            s.variants.push_back(r);
        }
    }
    return s;
}

// Originals below a lower bound with a term fit above 0 (room to rise and to fall); every edit leaves the values alone unless planted.
std::vector<double> original(int i) { return {0.3 + 0.001 * i, 0.5, 0.1}; }

const Json* opOf(const Json& rec, const std::string& op) {
    for (const auto& o : rec["sets"].asArray()[0]["seeds"].asArray()[0]["ops"].asArray())
        if (o["op"].asString() == op) return &o;
    return nullptr;
}

int gate() {
    auto p = an::readRangeProfileDocument(kProfile).value();
    // Composite and inside-every-bound.
    an::MetricsTable t;
    t.metrics = {"a.lo", "b.hi", "c.lo"};
    t.column = {{"a.lo", 0}, {"b.hi", 1}, {"c.lo", 2}};
    t.bySha["x"] = {0.5, 0.5, 0.3};
    t.bySha["y"] = {0.3, std::nullopt, 0.3};
    RG_CHECK(an::rangeCompositeOfFile(p, t, "x") == 1.0 && an::rangeInsideEveryBound(p, t, "x"));
    RG_CHECK(std::abs(an::rangeCompositeOfFile(p, t, "y") - (0.5 + 0 + 1) / 3.0) < 1e-12 && !an::rangeInsideEveryBound(p, t, "y"));
    RG_CHECK(an::rangeCompositeOfFile(p, t, "missing") == 0.0);

    // A clean world: no edit moves anything; robustness passes, the record locks with its date.
    auto clean = world(40, [](int, int i) { return original(i); });
    an::GateInput in{p, "", {clean}, "not run", Json(), Json(), "2026-12-20"};
    auto rec = an::rangeGateRecord(in);
    RG_CHECK(rec.ok());
    Json r = Json::parse(rec.value()).value();
    RG_CHECK(r["schema"].asString() == "mg.range_gate/1" && r["verdict"].asString() == "pass" && r["robustness"].asString() == "pass");
    RG_CHECK(r["profile_sha256"].asString() == p.sha256 && r["locked_utc"].asString() == "2026-12-20" && r["agreement"].asString() == "not run");
    RG_CHECK(r["sets"].asArray()[0]["seeds"].asArray()[0]["noise_floor"].asDouble() == 1e-6);
    RG_CHECK(an::rangeGateRecord(in).value() == rec.value());  // equal inputs, equal bytes
    // The record locks the profile through MG-3706's guard, with the not-validated label (agreement not run).
    const std::map<std::string, std::string> docs{{"analysis.profile.range-test", kProfile}};
    auto locked = an::rangeLatestLockedBy("range-test", rec.value(), docs);
    RG_CHECK(locked.ok() && locked->sha256 == p.sha256 && locked->basis.find(an::kRangeUnvalidatedLabel) != std::string::npos);

    // A destructive operator that raises the composite on 3 of 40 (7.5% > 5%) fails; 2 of 40 (5%) passes.
    for (int k : {2, 3}) {
        auto w = world(40, [k](int op, int i) {
            auto v = original(i);
            if (op == 1 && i < k) v[0] = 0.4;  // destruction moves a.lo up into range: the composite rises
            return v;
        });
        auto rr = Json::parse(an::rangeGateRecord({p, "", {w}, "not run", Json(), Json(), "2026-12-20"}).value()).value();
        const Json* c1 = opOf(rr, "C1");
        RG_CHECK(c1 && (*c1)["raised"].asInt() == k && (*c1)["eligible"].asInt() == 40);
        RG_CHECK(rr["verdict"].asString() == (k == 2 ? "pass" : "fail"));
        if (k == 3) {
            const Json& f = rr["failures"].asArray()[0];
            RG_CHECK(f["op"].asString() == "C1" && f["count"].asInt() == 3 && f["denominator"].asInt() == 40 && f["share"].asDouble() == 0.075);
            RG_CHECK(!rr.contains("locked_utc"));
            RG_CHECK(an::rangeLatestLockedBy("range-test", Json::parse(rr.dump()).value().dump(), docs).error().code == "range.not_gated");
        }
    }
    // Velocity: any move beyond the floor fails (one file, either direction).
    auto vel = world(40, [](int op, int i) {
        auto v = original(i);
        if (op == 4 && i == 7) v[0] -= 0.01;
        return v;
    });
    auto rv = Json::parse(an::rangeGateRecord({p, "", {vel}, "not run", Json(), Json(), "2026-12-20"}).value()).value();
    RG_CHECK(rv["verdict"].asString() == "fail" && (*opOf(rv, "C4"))["changed_beyond_floor"].asInt() == 1);
    // Jitter: 2 of 40 moved (95% within) passes; 3 fails.
    for (int k : {2, 3}) {
        auto j = world(40, [k](int op, int i) {
            auto v = original(i);
            if (op == 6 && i < k) v[0] -= 0.01;
            return v;
        });
        auto rj = Json::parse(an::rangeGateRecord({p, "", {j}, "not run", Json(), Json(), "2026-12-20"}).value()).value();
        RG_CHECK(rj["verdict"].asString() == (k == 2 ? "pass" : "fail"));
    }
    // C10: only originals inside every bound are judged; a rise of an outside original is counted, not failed.
    auto ty = world(10, [](int op, int i) {
        std::vector<double> v = i < 4 ? std::vector<double>{0.5, 0.5, 0.3} : original(i);  // 4 inside, 6 outside
        if (op == 10 && i >= 4) v[0] = 0.4;  // outside originals rise
        return v;
    });
    auto rt = Json::parse(an::rangeGateRecord({p, "", {ty}, "not run", Json(), Json(), "2026-12-20"}).value()).value();
    const Json& c10 = rt["sets"].asArray()[0]["seeds"].asArray()[0]["c10"];
    RG_CHECK(c10["inside_titles"].asInt() == 4 && c10["outside_titles"].asInt() == 6 && c10["raised_inside"].asInt() == 0);
    RG_CHECK(rt["verdict"].asString() == "pass");
    // An unscored variant scores 0 on every term (FR-002): a destructive op whose variants all fail to score cannot raise.
    auto un = world(20, [](int, int i) { return original(i); });
    for (auto& v : un.variants)
        if (v.op == "C2") un.scored.bySha.erase(v.variant);
    RG_CHECK(Json::parse(an::rangeGateRecord({p, "", {un}, "not run", Json(), Json(), "2026-12-20"}).value()).value()["verdict"].asString() == "pass");

    // Amendment 2: a destructive operator with no eligible title in a set fails; a velocity one is not applicable.
    auto noC5 = world(20, [](int, int i) { return original(i); });
    for (auto& v : noC5.variants)
        if (v.op == "C5" || v.op == "C3") v.eligible = false;
    auto rn = Json::parse(an::rangeGateRecord({p, "", {noC5}, "not run", Json(), Json(), "2026-12-20"}).value()).value();
    RG_CHECK(rn["verdict"].asString() == "fail" && rn["failures"].size() == 1 && rn["failures"].asArray()[0]["op"].asString() == "C5");
    RG_CHECK((*opOf(rn, "C3"))["rule_pass"].asString() == "not_applicable");
    // The industrial set carries its reuse disclosure.
    auto ind = world(10, [](int, int i) { return original(i); }, "industrial96");
    auto ri = Json::parse(an::rangeGateRecord({p, "", {ind}, "not run", Json(), Json(), "2026-12-20"}).value()).value();
    RG_CHECK(ri["sets"].asArray()[0]["disclosure"].asString() == "reused MG-3683 check titles");
    // SC-006: a 20,000-row set is gated in under 2 minutes.
    {
        auto big = world(1820, [](int op, int i) { auto v = original(i % 97); if (op == 1 && i % 50 == 0) v[0] = 0.4; return v; });
        const auto t0 = std::chrono::steady_clock::now();
        auto rb = an::rangeGateRecord({p, "", {big}, "not run", Json(), Json(), "2026-12-20"});
        const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        RG_CHECK(rb.ok() && big.variants.size() >= 20000 && secs < 120.0);
    }

    // Refusals.
    RG_CHECK(an::rangeGateRecord({p, "", {clean}, "not run", Json(), Json(), ""}).error().code == "studio.usage.range");
    RG_CHECK(an::rangeGateRecord({p, "", {}, "not run", Json(), Json(), "2026-12-20"}).error().code == "studio.usage.range");
    RG_CHECK(an::rangeGateRecord({p, "", {clean}, "maybe", Json(), Json(), "2026-12-20"}).error().code == "studio.usage.range");
    an::GateSet empty = clean;
    empty.variants.clear();
    RG_CHECK(an::rangeGateRecord({p, "", {empty}, "not run", Json(), Json(), "2026-12-20"}).error().code == "range.table");
    RG_CHECK(an::rangeGateRecord({an::weightProfileFor("funk").value(), "", {clean}, "not run", Json(), Json(), "2026-12-20"}).error().code == "range.not_range");

    // Append: a list in lock order; the same passing sha needs --replace; a new profile's pass makes it the latest.
    auto list = an::rangeGateAppend("", rec.value());
    RG_CHECK(list.ok() && Json::parse(list.value()).value()["records"].size() == 1);
    RG_CHECK(an::rangeGateAppend(list.value(), rec.value()).error().code == "range.pins");
    auto replaced = an::rangeGateAppend(list.value(), an::rangeGateRecord({p, "", {clean}, "pass", Json(), Json(), "2026-12-21"}).value(), true);
    RG_CHECK(replaced.ok() && Json::parse(replaced.value()).value()["records"].size() == 1);
    RG_CHECK(an::rangeGateAppend(rec.value(), rec.value()).error().code == "range.pins");  // single record converted first
    // Agreement "fail" refuses the lock again (amendment 11).
    auto failed = an::rangeGateAppend(list.value(), an::rangeGateRecord({p, "", {clean}, "fail", Json(), Json(), "2026-12-22"}).value(), true);
    RG_CHECK(an::rangeLatestLockedBy("range-test", failed.value(), docs).error().code == "range.agreement_failed");
    return 0;
}

// Amendment 15: the candidate is gated in the same run as a second record; its record never locks the primary name.
int candidate() {
    std::string cand = kProfile;
    cand.replace(cand.find("\"name\": \"range-test\""), 20, "\"name\": \"range-test-c16\"");
    auto c = an::readRangeProfileDocument(cand).value();
    auto p = an::readRangeProfileDocument(kProfile).value();
    auto clean = world(30, [](int, int i) { return original(i); });
    auto rc = an::rangeGateRecord({c, "analysis.profile.range-test-c16", {clean}, "not run", Json(), Json(), "2026-12-20"});
    auto rp = an::rangeGateRecord({p, "", {clean}, "not run", Json(), Json(), "2026-12-20"});
    RG_CHECK(rc.ok() && rp.ok());
    Json jc = Json::parse(rc.value()).value();
    RG_CHECK(jc["candidate"].asBool() && jc["profile"].asString() == "range-test-c16" && !Json::parse(rp.value()).value().contains("candidate"));
    // Same sets: the same inputs and seeds in both records.
    RG_CHECK(jc["inputs"] == Json::parse(rp.value()).value()["inputs"]);
    const std::map<std::string, std::string> docs{{"analysis.profile.range-test", kProfile}, {"analysis.profile.range-test-c16", cand}};
    // Its passing record, even in the primary's resource, never locks range-test.
    RG_CHECK(an::rangeLatestLockedBy("range-test", an::rangeGateAppend("", rc.value()).value(), docs).error().code == "range.not_gated");
    RG_CHECK(an::rangeLatestLockedBy("range-test-c16", rc.value(), docs).error().code == "range.candidate_not_target");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(range_gate_check, int argc, char** argv) {
    const std::string wanted = argc > 1 ? argv[1] : "";
    int failed = 1;
    if (wanted == "gate") failed = gate();
    if (wanted == "candidate") failed = candidate();
    if (failed == 0) std::printf("range_gate_check %s: OK\n", wanted.c_str());
    return failed;
}
