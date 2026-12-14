// research.r6_e13 (MG-778, R6-046, User Story 1): the registered E13 analysis, run by the repository's runner on a
// planted root holding the real E13 entry and a synthetic recorded corpus (dry runs, never of record).
// Converted to C++ by MG-974 (the platform plan HC; was test_e13.py). Subject: the migrated E13 (the step list
// scripts/experiments/e13/analysis.py plus `mg_evidence entry analyze --entry E13`, MG-947) run through
// `python -I scripts/experiments/run_experiment.py E13 --root ROOT [--dev-bin DIR]` as a subprocess (T4). The planted
// corpus is the test-only port e13_corpus_fixture.cpp of e13_fixture.py.
// Usage: mg_core_tests e13_check --python PY --studio-core EXE --repo REPO --work DIR [--midigenesis EXE]
// Assertion map: specs/974-mg-974-convert-corpus-mgl-holdout/evidence/test_e13.assertion-map.md
#include "e13_corpus_fixture.h"
#include "mg_test_main.h"
#include "r6_test_util.h"
#include "report.h"

#include <cmath>
#include <cstdio>
#include <exception>
#include <map>
#include <string>
#include <vector>

namespace {

namespace fs = std::filesystem;
using mgh::JsonValue;
using r6t::at;
using r6t::contains;
using r6t::strOf;

struct Args {
    e13::Tools tools;
    fs::path work;
};

bool parseArgs(int argc, char** argv, Args& a) {
    for (int i = 1; i + 1 < argc; i += 2) {
        const std::string k = argv[i], v = argv[i + 1];
        if (k == "--python") {
            a.tools.python = v;
        } else if (k == "--studio-core") {
            a.tools.devBin = fs::absolute(r6t::u8path(v)).parent_path();
        } else if (k == "--repo") {
            a.tools.repo = fs::absolute(r6t::u8path(v));
        } else if (k == "--work") {
            a.work = fs::absolute(r6t::u8path(v));
        } else if (k != "--midigenesis") {
            return false;
        }
    }
    return !a.tools.python.empty() && !a.tools.repo.empty() && !a.work.empty();
}

std::map<std::pair<std::string, std::string>, const JsonValue*> rowsOf(const JsonValue& res) {
    std::map<std::pair<std::string, std::string>, const JsonValue*> out;
    if (const JsonValue* rows = at(at(&res, "primary"), "by_provider_class")) {
        for (const auto& r : rows->items) {
            out[{strOf(at(&r, "provider")), strOf(at(&r, "class"))}] = &r;
        }
    }
    return out;
}

std::string outcome(const std::optional<JsonValue>& res) { return res ? strOf(at(&*res, "outcome")) : std::string("(no result)"); }

long long n(const JsonValue* v) { return static_cast<long long>(r6t::numOf(v, -1)); }

int body(const Args& a) {
    mgh::Report c("r6_e13");
    int k = 0;
    const auto root = [&](const std::string& name, bool withCorpus, bool withResults, const std::string& figures) {
        return e13::Root(a.tools, a.work / (name + std::to_string(++k)), e13::plantFiles(withCorpus, withResults, figures));
    };

    {  // AC1 + AC2 + AC4
        const e13::Root p = root("design", true, true, "");
        std::optional<JsonValue> res;
        const r6t::Proc r = p.run(true, res);
        const bool ok = c.check(p.frozen() && r.code == 0 && outcome(res) == "support", "E13-001",
                                "AC1 support: " + outcome(res) + " " + p.freezeMessage() + r.out + r.err);
        if (ok) {
            const auto rows = rowsOf(*res);
            for (const auto& [key, want] : e13::expected()) {
                const auto it = rows.find(key);
                const JsonValue* row = it == rows.end() ? nullptr : it->second;
                const e13::Row got{n(at(row, "calls")), n(at(row, "with_result")), n(at(row, "cap_stops")),
                                   n(at(row, "refusals")), n(at(row, "malformed")), n(at(row, "usage_incomplete"))};
                c.check(got == want, "E13-002", "AC1 " + key.first + "/" + key.second + ": counts differ from the planted");
            }
            bool same = rows.size() == e13::expected().size();
            for (const auto& [key, v] : rows) {
                same = same && e13::expected().count(key) == 1;
            }
            c.check(same, "E13-003", "AC1 no extra or missing class");
            const JsonValue* pr = at(&*res, "primary");
            c.check(n(at(pr, "cap_stops")) == e13::kCallCap && n(at(pr, "n_calls_with_result")) == e13::kCallWithResult &&
                        std::fabs(r6t::numOf(at(pr, "estimate")) - static_cast<double>(e13::kCallCap) / e13::kCallWithResult) < 1e-6,
                    "E13-004", "AC1 pooled primary");
            c.check(strOf(at(pr, "mde")).rfind("not_applicable", 0) == 0 && at(pr, "interval") == nullptr && at(pr, "p_raw") == nullptr,
                    "E13-005", "FR-005 no interval and no p");
            const JsonValue* cl = rows.count({"claude", "call:-"}) ? rows.at({"claude", "call:-"}) : nullptr;
            c.check(r6t::sameJson(at(cl, "stop_reasons"), R"J({"(none)": 1, "end_turn": 1, "max_tokens": 2, "refusal": 1})J"),
                    "E13-006", "AC1 stop-reason table");
            bool labels = true;
            for (const auto& [key, row] : rows) {
                if (const JsonValue* ls = at(row, "labels")) {
                    for (const auto& l : ls->items) {
                        labels = labels && strOf(&l).rfind("recorded ", 0) == 0;
                    }
                }
            }
            c.check(labels, "E13-007", "recorded figures labelled with model and date");
            const JsonValue* sec = at(&*res, "secondary");
            c.check(r6t::isStr(at(at(at(sec, "rt_c12_1"), "claude"), "verdict_rt_c12_1"), "upheld"), "E13-008",
                    "RT-C12-1 from the loader census");
            std::map<std::pair<std::string, std::string>, const JsonValue*> cost;
            if (const JsonValue* cs = at(sec, "cost_by_provider_class")) {
                for (const auto& x : cs->items) {
                    cost[{strOf(at(&x, "provider")), strOf(at(&x, "class"))}] = &x;
                }
            }
            const JsonValue* lc = cost.count({"local", "call:sub"}) ? cost.at({"local", "call:sub"}) : nullptr;
            const JsonValue* cc = cost.count({"claude", "call:-"}) ? cost.at({"claude", "call:-"}) : nullptr;
            c.check(r6t::numOf(at(lc, "wall_ms_total")) == 2001 + 2002 + 2003 && r6t::numOf(at(cc, "usd_recorded")) == 0.08, "E13-009",
                    "FR-003 cost table from recorded metadata");
            bool tooFew = false;
            if (const JsonValue* tf = at(sec, "too_few")) {
                for (const auto& t : tf->items) {
                    tooFew = tooFew || (r6t::isStr(at(&t, "class"), "stage:qwen") && n(at(&t, "calls")) == 1);
                }
            }
            c.check(tooFew, "E13-010", "AC4 classes under 5 calls listed in too_few");
            const JsonValue* au = at(sec, "audit_export");
            c.check(r6t::isTrue(at(au, "ran")) && n(at(au, "calls")) == 6 && r6t::numOf(at(at(au, "fields"), "provider")) == 1.0 &&
                        r6t::numOf(at(at(au, "fields"), "millis")) == std::round(5.0 / 6.0 * 1e6) / 1e6,
                    "E13-011", "AC2 audit export completeness");
            c.check(!r6t::isFile(p.out() / "audit-calls.jsonl"), "E13-012", "FR-007 the audit arm writes no file");
            c.check(r6t::isFalse(at(at(sec, "paper_comparison"), "made")), "E13-013", "paper comparison stated as not made");
            // Mapped (equivalent): the migrated E13 makes the two loader calls through the studio CLI too (MG-947,
            // declared calls), so the call list is corpus census, corpus read, audit export.
            std::vector<std::string> calls;
            for (const auto& x : p.attempts()) {
                if (r6t::isStr(at(&x, "kind"), "call")) {
                    calls.push_back(strOf(at(at(&x, "args"), std::size_t{0})) + " " + strOf(at(at(&x, "args"), std::size_t{1})));
                }
            }
            c.check(calls == std::vector<std::string>{"corpus census", "corpus read", "audit export"}, "E13-014",
                    "the studio CLI is the only product call (loader calls and the audit export)");
            const std::string text = r6t::readFile(p.out() / "result.json");
            c.check(!contains(text, "req_") && !contains(text, "PLANTED") && !contains(text, "MGL 1"), "E13-015",
                    "FR-008 no request id, transcript or plan text in the result");
        }
    }

    {  // AC3
        const e13::Root p = root("absent", false, true, "");
        std::optional<JsonValue> res;
        const r6t::Proc r = p.run(true, res);
        int absent = 0;
        if (const JsonValue* cov = res ? at(&*res, "coverage") : nullptr) {
            for (const auto& x : cov->items) {
                absent += r6t::isFalse(at(&x, "present")) ? 1 : 0;
            }
        }
        c.check(outcome(res) == "not_estimable" && absent == 3, "E13-016",
                "AC3 absent sources -> not_estimable with coverage: " + outcome(res) + " " + r.out + r.err);
    }

    {  // AC5
        const e13::Root p = root("noresults", true, false, "");
        std::optional<JsonValue> res;
        p.run(true, res);
        c.check(outcome(res) == "null", "E13-017", "AC5 no call results -> null: " + outcome(res));
    }

    {  // falsifier: paper figures that differ
        const e13::Root p = root("differ", true, true, "FIGURES = {'claude': {'cap_hits': 1, 'refusals': 1}}\n");
        std::optional<JsonValue> res;
        p.run(true, res);
        const JsonValue* d = res ? at(at(&*res, "secondary"), "paper_comparison") : nullptr;
        c.check(outcome(res) == "contrary" &&
                    r6t::sameJson(at(d, "differences"), R"([{"provider": "claude", "figure": "cap_hits", "paper": 1, "census": 2}])"),
                "E13-018", "paper figure differs: " + outcome(res));
    }

    {  // matching paper figures
        const e13::Root p = root("match", true, true, "FIGURES = {'claude': {'cap_hits': 2, 'refusals': 1}}\n");
        std::optional<JsonValue> res;
        p.run(true, res);
        c.check(outcome(res) == "support", "E13-019", "matching paper figures keep support: " + outcome(res));
    }

    {  // no binaries. Mapped (equivalent): the migrated analysis is `mg_evidence entry analyze`, so without binaries the
       // runner cannot make the census either; the run ends not_run (the runner raises RuntimeError "no binaries for
       // mg_evidence") and the attempts log the skipped evidence-build check, instead of support with the audit arm not
       // run (the old Python analysis needed no binary).
        const e13::Root p = root("nobin", true, true, "");
        std::optional<JsonValue> res;
        const r6t::Proc r = p.run(false, res);
        bool skipped = false;
        for (const auto& x : p.attempts()) {
            skipped = skipped || (r6t::isStr(at(&x, "step"), "evidence_build") && r6t::isStr(at(&x, "status"), "skipped"));
        }
        c.check(outcome(res) == "not_run" && r6t::isStr(at(&*res, "reason"), "analysis_error: RuntimeError") && skipped,
                "E13-020", "no binaries: not_run, analysis_error, evidence build skipped: " + outcome(res) + " " + r.out + r.err);
    }
    return c.finish();
}

}  // namespace

MG_TEST_MAIN_ARGS(e13_check, int argc, char** argv) {
    Args a;
    if (!parseArgs(argc, argv, a)) {
        std::printf("usage: mg_core_tests e13_check --python PY --studio-core EXE --repo REPO --work DIR [--midigenesis EXE]\n");
        return 2;
    }
    try {
        const int rc = body(a);
        if (rc == 0) {
            r6t::removeTree(a.work);
        }
        return rc;
    } catch (const std::exception& e) {
        std::printf("FAIL: %s\n", e.what());
        return 1;
    }
}
