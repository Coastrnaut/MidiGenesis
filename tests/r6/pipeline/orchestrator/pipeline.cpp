// MG-971 (Round 7 HB): the converted orchestrator harnesses governance.r6_pipeline_{plan,order,not_run,reuse}
// (formerly tests/r6/pipeline/orchestrator/test_pipeline_<mode>.py). Runs `mg_evidence run-all|registry` as a
// subprocess on planted pipeline roots (tests/r6/hb); the fixture analyses e81-e87 stay Python files run by the
// pipeline's runner (T4). Expected values: hand-written constants and the sha256-pinned plan-golden.json only.
// Assertion ids: specs/971-mg-971-convert-orchestrator-journal-release/evidence/map-test_pipeline_<mode>.md.
//   mg_core_tests r6_pipeline <plan|order|not_run|reuse> --mg-evidence EXE --midigenesis EXE --studio-core EXE
//                 --python EXE --source DIR
#include "hb_evidence.h"
#include "files.h"
#include "hb_pipeline_root.h"
#include "mg_temp_dir.h"
#include "mg_test_main.h"
#include "report.h"

#include <algorithm>
#include <cstdlib>
#include <set>
#include <system_error>
#include <utility>

namespace {

namespace fs = std::filesystem;
using hb::Bins;
using hb::Deps;
using hb::EvidenceRun;
using hb::PipelineRoot;

std::vector<std::string> lines(const std::string& text) {
    std::vector<std::string> out;
    std::size_t start = 0;
    while (start < text.size()) {
        auto nl = text.find('\n', start);
        std::string l = text.substr(start, nl == std::string::npos ? std::string::npos : nl - start);
        if (!l.empty() && l.back() == '\r') l.pop_back();
        out.push_back(l);
        if (nl == std::string::npos) break;
        start = nl + 1;
    }
    return out;
}

bool startsWith(const std::string& s, const std::string& p) { return s.compare(0, p.size(), p) == 0; }
bool contains(const std::string& s, const std::string& p) { return s.find(p) != std::string::npos; }
bool pathExists(const fs::path& p) {
    std::error_code ec;
    return fs::exists(p, ec);
}

std::string lf(const std::string& s) {
    std::string o;
    for (std::size_t i = 0; i < s.size(); ++i)
        if (!(s[i] == '\r' && i + 1 < s.size() && s[i + 1] == '\n')) o += s[i];
    return o;
}

// ---- plan (test_pipeline_plan.py, 11 sites) -----------------------------------------------------------------------

void repository(mgh::Report& rep, const Bins& bins, const fs::path& scratch) {
    // PLN-001: the repository registry check is complete and lists every preregistered entry.
    const auto r = hb::runEvidence(bins, {"registry", "check"}, bins.source, bins.source, 300);
    rep.check(r.code() == 0 && r.str("outcome") == "complete" && r.hasDoc &&
                  hb::text(r.doc.find("entries")) == hb::text(r.doc.find("preregistered")),
              "PLN-001", "repository registry check: " + r.brief());
    // PLN-002: the committed registry equals its regeneration (written to a scratch file, never to the repository).
    const fs::path regen = scratch / "regenerated-registry.json";
    const auto w = hb::runEvidence(bins, {"registry", "write", "--registry", regen.string()}, bins.source, scratch, 300);
    const std::string have = lf(hb::readText(bins.source / "scripts/experiments/evidence_registry.json"));
    rep.check(w.code() == 0 && !have.empty() && lf(hb::readText(regen)) == have, "PLN-002",
              "committed evidence_registry.json differs from its regeneration (" + w.brief() + ")");
    // PLN-003: no optional-extension arm and only offline entries.
    bool clean = !have.empty();
    try {
        const auto reg = mgh::parseJson(have);
        const auto* es = reg.find("entries");
        clean = clean && es && es->kind == mgh::JsonValue::Kind::Array;
        if (es)
            for (const auto& e : es->items)
                clean = clean && !e.find("arm") && !e.find("arms") && hb::text(e.find("cost")) == "offline";
    } catch (const std::exception&) {
        clean = false;
    }
    rep.check(clean, "PLN-003", "the repository registry carries an optional-extension arm or a non-offline entry");
}

void planted(mgh::Report& rep, const Bins& bins) {
    PipelineRoot p(bins, {"E81", "E82", "E83"}, Deps{{"E83", {"E81", "E82"}}});
    if (!rep.check(p.ok(), "PLN-000", "planted root: " + p.error())) return;
    const fs::path dev = p.devBin();
    const auto base = p.registry();
    auto entryAt = [](mgh::JsonValue& reg, std::size_t i) -> mgh::JsonValue& { return reg.members["entries"].items[i]; };
    // PLN-004: each planted registry defect gives its outcome naming the entry.
    struct Variant {
        const char* name;
        void (*mutate)(mgh::JsonValue&);
        const char* outcome;
        const char* word;
    };
    const Variant variants[] = {
        {"missing", [](mgh::JsonValue& g) { g.members["entries"].items.erase(g.members["entries"].items.begin() + 2); },
         "selfcheck_failed", "E83"},
        {"duplicate", [](mgh::JsonValue& g) { g.members["entries"].items.push_back(g.members["entries"].items[0]); },
         "selfcheck_failed", "E81"},
        {"not preregistered",
         [](mgh::JsonValue& g) {
             auto e = g.members["entries"].items[0];
             e.members["id"] = hb::jstring("E99");
             g.members["entries"].items.push_back(e);
         },
         "selfcheck_failed", "E99"},
        {"cost mismatch", [](mgh::JsonValue& g) { g.members["entries"].items[0].members["cost"] = hb::jstring("paid"); },
         "selfcheck_failed", "E81"},
        {"paid arm",
         [](mgh::JsonValue& g) {
             auto arm = hb::jobject();
             arm.members["id"] = hb::jstring("claude-live");
             arm.members["cost"] = hb::jstring("paid");
             mgh::JsonValue arms;
             arms.kind = mgh::JsonValue::Kind::Array;
             arms.items.push_back(arm);
             g.members["entries"].items[1].members["arms"] = arms;
         },
         "selfcheck_failed", "E82"},
        {"stale hash",
         [](mgh::JsonValue& g) { g.members["entries"].items[1].members["entry_sha256"] = hb::jstring(std::string(64, '0')); },
         "entry_hash_mismatch", "E82"},
    };
    for (const auto& v : variants) {
        auto reg = base;
        v.mutate(reg);
        p.writeRegistry(reg, "variant.json");
        const auto rr = p.run({"registry", "check", "--registry", (p.root() / "variant.json").string()});
        rep.check(rr.code() == 0 && rr.hasDoc && rr.str("outcome") == v.outcome && contains(mgh::canonical(rr.doc), v.word),
                  "PLN-004", std::string(v.name) + ": expected " + v.outcome + " naming " + v.word + ": " + rr.brief());
    }
    // PLN-005: a stale hash in a run: that entry is not run, the others are.
    {
        auto reg = base;
        entryAt(reg, 1).members["entry_sha256"] = hb::jstring(std::string(64, '0'));
        p.writeRegistry(reg, "stale.json");
        const auto r = p.run({"run-all", "--registry", (p.root() / "stale.json").string(), "--dev-bin", dev.string(),
                              "--out", (p.tmp() / "stale").string()});
        const auto st = r.hasDoc ? hb::byId(r.doc, "status") : std::map<std::string, std::string>{};
        const std::map<std::string, std::string> want{{"E81", "ran"}, {"E82", "entry_hash_mismatch"}, {"E83", "blocked_by"}};
        rep.check(r.code() == 0 && r.str("outcome") == "entry_hash_mismatch" && st == want &&
                      !pathExists(p.tmp() / "stale" / "E-82"),
                  "PLN-005", "stale hash run: " + hb::show(st) + " " + r.brief());
    }
    // PLN-006: a cycle or bad JSON exits 5.
    {
        auto reg = base;
        entryAt(reg, 0).members["depends_on"] = hb::jarray({"E83"});
        p.writeRegistry(reg, "cycle.json");
        mgh::writeBytes(p.root() / "bad_json.json", "{not json");
        for (const char* name : {"cycle.json", "bad_json.json"}) {
            const auto r = p.run({"run-all", "--dry-run", "--registry", (p.root() / name).string()});
            rep.check(r.code() == 5, "PLN-006", std::string(name) + ": expected exit 5: " + r.brief());
        }
    }
    // PLN-007: a missing registry exits 3.
    {
        const auto r = p.run({"registry", "check", "--registry", (p.root() / "no-such.json").string()});
        rep.check(r.code() == 3, "PLN-007", "missing registry: expected exit 3: " + r.brief());
    }
    // PLN-008: a bad option exits 2.
    {
        const auto r = p.run({"run-all", "--no-such-option"});
        rep.check(r.code() == 2, "PLN-008", "bad option: expected exit 2: " + r.brief());
    }
    // PLN-009..011: the dry-run plan is byte-identical across invocations and registry orders, equals plan-golden.json
    // and lists the dependency order.
    const auto a = p.run({"run-all", "--dry-run"});
    const auto b = p.run({"run-all", "--dry-run"}, p.root());
    auto rev = base;
    std::reverse(rev.members["entries"].items.begin(), rev.members["entries"].items.end());
    p.writeRegistry(rev, "reversed.json");
    const auto c = p.run({"run-all", "--dry-run", "--registry", (p.root() / "reversed.json").string()});
    rep.check(a.code() == 0 && a.r.out == b.r.out && a.r.out == c.r.out, "PLN-009",
              "dry-run plans differ between invocations or registry orders");
    const std::string golden = lf(hb::readText(bins.source / "tests/r6/pipeline/orchestrator/plan-golden.json"));
    rep.check(!golden.empty() && lf(a.r.out) == golden, "PLN-010", "dry-run plan differs from plan-golden.json");
    rep.check(!a.hasDoc || hb::strings(a.doc.find("order")) == std::vector<std::string>{"E81", "E82", "E83"}, "PLN-011",
              "plan order: " + (a.hasDoc ? hb::text(a.doc.find("order")) : std::string("(no plan)")));
}

// ---- order (test_pipeline_order.py, 13 sites) ---------------------------------------------------------------------

std::vector<std::string> homeVariants() {
#ifdef _WIN32
    const char* h = std::getenv("USERPROFILE");  // NOLINT(concurrency-mt-unsafe): read-only
#else
    const char* h = std::getenv("HOME");  // NOLINT(concurrency-mt-unsafe): read-only
#endif
    std::vector<std::string> out;
    if (!h || !*h) return out;
    std::string s = h, fwd = h, dbl;
    std::replace(fwd.begin(), fwd.end(), '\\', '/');
    for (char ch : s) dbl += ch == '\\' ? std::string("\\\\") : std::string(1, ch);
    return {s, fwd, dbl};
}

void order(mgh::Report& rep, const Bins& bins) {
    PipelineRoot p(bins, {"E81", "E82", "E83", "E84", "E85"}, Deps{{"E83", {"E81", "E82"}}, {"E85", {"E84"}}});
    if (!rep.check(p.ok(), "ORD-000", "planted root: " + p.error())) return;
    const std::string dev = p.devBin().string();
    {
        const fs::path out = p.tmp() / "three";
        const auto r = p.run({"run-all", "--only", "E83", "--dev-bin", dev, "--out", out.string()});
        const auto st = r.hasDoc ? hb::byId(r.doc, "status") : std::map<std::string, std::string>{};
        const std::map<std::string, std::string> want{{"E81", "ran"}, {"E82", "ran"}, {"E83", "ran"}};
        // ORD-001: --only E83 runs E83 and its two dependencies, outcome complete.
        if (rep.check(r.code() == 0 && r.str("outcome") == "complete" && st == want, "ORD-001",
                      "three-entry run: " + hb::show(st) + " " + r.brief())) {
            std::vector<std::string> starts;
            for (const auto& l : lines(hb::readText(out / "run.log"))) {
                const auto sp = l.find(' ');
                const std::string rest = sp == std::string::npos ? std::string() : l.substr(sp + 1);
                if (startsWith(rest, "start") || startsWith(rest, "end")) starts.push_back(rest);
            }
            long startE83 = -1, lastDep = -1;
            for (std::size_t i = 0; i < starts.size(); ++i) {
                if (starts[i] == "start E83" && startE83 < 0) startE83 = static_cast<long>(i);
                if (startsWith(starts[i], "end E81") || startsWith(starts[i], "end E82")) lastDep = static_cast<long>(i);
            }
            // ORD-002: E83 starts only after both dependencies ended.
            rep.check(startE83 >= 0 && lastDep >= 0 && startE83 > lastDep, "ORD-002",
                      "E83 started before its dependencies ended");
            bool songs = true, files = true, calls = true;
            std::string missFiles, missCalls;
            for (const auto& e : r.doc.find("entries")->items) {
                const auto* sg = e.find("songs");
                songs = songs && sg && sg->kind == mgh::JsonValue::Kind::Object && !sg->members.empty() &&
                        sg->find("index_sha256");
                const std::string folder = hb::text(e.find("folder"));
                if (!pathExists(out / folder / "manifest.json")) {
                    files = false;
                    missFiles += hb::text(e.find("id")) + " ";
                }
                bool any = false;
                for (const auto& l : lines(hb::readText(out / folder / "attempts.jsonl"))) {
                    if (l.find_first_not_of(" \t") == std::string::npos) continue;
                    try {
                        const auto c = mgh::parseJson(l);
                        any = any || (hb::text(c.find("kind")) == "call" &&
                                      hb::text(c.find("program")) == "midigenesis_studio_core");
                    } catch (const std::exception&) {
                    }
                }
                if (!any) {
                    calls = false;
                    missCalls += hb::text(e.find("id")) + " ";
                }
            }
            rep.check(songs, "ORD-003", "summary entries lack the songs block");                  // ORD-003
            rep.check(files, "ORD-004", "runner files missing for " + missFiles);                 // ORD-004
            rep.check(calls, "ORD-005", "no studio CLI call in the attempt log of " + missCalls);  // ORD-005
            // ORD-006: no home-directory path in plan.json or summary.json.
            bool homeFree = true;
            for (const char* name : {"plan.json", "summary.json"}) {
                const std::string t = hb::readText(out / name);
                for (const auto& v : homeVariants()) homeFree = homeFree && !contains(t, v);
            }
            rep.check(homeFree, "ORD-006", "home-directory path in plan.json or summary.json");
        }
    }
    const fs::path out = p.tmp() / "five";
    {
        const auto r = p.run({"run-all", "--dev-bin", dev, "--out", out.string(), "--jobs", "2"});
        const auto st = r.hasDoc ? hb::byId(r.doc, "status") : std::map<std::string, std::string>{};
        const std::map<std::string, std::string> want{
            {"E81", "ran"}, {"E82", "ran"}, {"E83", "ran"}, {"E84", "failed"}, {"E85", "blocked_by"}};
        // ORD-007: a failure blocks only its dependant; outcome run_failed, exit 0.
        if (rep.check(r.code() == 0 && r.str("outcome") == "run_failed" && st == want, "ORD-007",
                      "five-entry run: " + hb::show(st) + " " + r.brief())) {
            std::vector<std::string> ids;
            for (const auto& e : r.doc.find("entries")->items) ids.push_back(hb::text(e.find("id")));
            // ORD-008: summary entries in plan order.
            rep.check(ids == std::vector<std::string>{"E81", "E82", "E83", "E84", "E85"}, "ORD-008",
                      "summary entries not in plan order");
        }
        // ORD-009: the failed entry keeps its runner exit (7) and reason.
        std::string exitCode, reason;
        if (r.hasDoc && r.doc.find("entries"))
            for (const auto& e : r.doc.find("entries")->items)
                if (hb::text(e.find("id")) == "E84") {
                    exitCode = hb::text(e.find("runner_exit"));
                    reason = hb::text(e.find("reason"));
                }
        rep.check(exitCode == "7" && contains(reason, "analysis_error"), "ORD-009",
                  "failed entry keeps its runner exit and reason: exit " + exitCode + " reason " + reason);
    }
    // ORD-010..013: tool failures.
    rep.equal(p.run({"run-all", "--dev-bin", dev, "--jobs", "5", "--out", (p.tmp() / "j5").string()}).code(), 2, "ORD-010");
    rep.equal(p.run({"run-all", "--out", (p.tmp() / "nobins").string()}).code(), 2, "ORD-011");
    rep.equal(p.run({"run-all", "--dev-bin", dev, "--out", out.string()}).code(), 3, "ORD-012");
    rep.equal(p.run({"run-all", "--dev-bin", dev, "--only", "E77"}).code(), 2, "ORD-013");
}

// ---- not_run (test_pipeline_not_run.py, 7 sites) ------------------------------------------------------------------

void notRun(mgh::Report& rep, const Bins& bins) {
    PipelineRoot p(bins, {"E81", "E85", "E86", "E87"}, Deps{{"E85", {"E86"}}});
    if (!rep.check(p.ok(), "NRN-000", "planted root: " + p.error())) return;
    const fs::path out = p.tmp() / "run";
    const auto r = p.run({"run-all", "--dev-bin", p.devBin().string(), "--out", out.string()});
    std::map<std::string, const mgh::JsonValue*> st;
    std::size_t count = 0;
    if (r.hasDoc && r.doc.find("entries")) {
        for (const auto& e : r.doc.find("entries")->items) st[hb::text(e.find("id"))] = &e;
        count = r.doc.find("entries")->items.size();
    }
    rep.check(r.code() == 0 && r.str("outcome") == "complete", "NRN-001", "run: " + r.brief());
    std::vector<std::string> ids;
    for (const auto& [k, v] : st) ids.push_back(k);
    rep.check(ids == std::vector<std::string>{"E81", "E85", "E86", "E87"} && count == 4, "NRN-002",
              "every entry needs exactly one status");
    for (const auto& [eid, cost] : {std::pair<std::string, std::string>{"E86", "paid"}, {"E87", "live-local"}}) {
        const auto* e = st.count(eid) ? st[eid] : nullptr;
        rep.check(e && hb::text(e->find("status")) == "not_run" && startsWith(hb::text(e->find("reason")), "cost_class_" + cost),
                  "NRN-003", eid + ": not recorded not_run with reason cost_class_" + cost);
        const std::string folder = "E-" + eid.substr(1);
        rep.check(!pathExists(out / folder) && !pathExists(p.root() / "out/experiments" / folder), "NRN-004",
                  eid + ": a process was started for a non-offline entry");
    }
    const auto* e85 = st.count("E85") ? st["E85"] : nullptr;
    rep.check(e85 && hb::text(e85->find("status")) == "blocked_by" &&
                  hb::strings(e85->find("blocked_by")) == std::vector<std::string>{"E86"},
              "NRN-005", "E85 not blocked_by E86");
    rep.check(st.count("E81") && hb::text(st["E81"]->find("status")) == "ran", "NRN-006", "E81 did not run");
    const auto d = p.run({"run-all", "--dry-run"});
    const auto dec = d.hasDoc ? hb::byId(d.doc, "decision") : std::map<std::string, std::string>{};
    const std::map<std::string, std::string> want{{"E81", "run"}, {"E85", "blocked"}, {"E86", "not_run"}, {"E87", "not_run"}};
    rep.check(dec == want, "NRN-007", "dry-run decisions: " + hb::show(dec));
}

// ---- reuse (test_pipeline_reuse.py, 7 sites) ----------------------------------------------------------------------

// evidence.py REUSE_KEY, written down by hand (equivalent row: the old test imported the tuple).
const std::set<std::string> kReuseKey = {"entry_sha256",   "evidence_source_commit", "preset",
                                         "compiler",       "seeds",                  "fixture_set_sha256",
                                         "driving_commit", "scripts_r6_sha256",      "runner_version"};

void reuse(mgh::Report& rep, const Bins& bins) {
    hb::PlantOptions opt;
    opt.evidenceBuild = true;
    PipelineRoot p(bins, {"E81", "E82"}, {}, opt);
    if (!rep.check(p.ok(), "REU-000", "planted root: " + p.error())) return;
    const std::string binRoot = p.binRoot().string();
    for (const char* eid : {"E81", "E82"}) {
        const auto r = p.runner({eid, "--bin-root", binRoot});
        // REU-001: the registered runs of E81 and E82 succeed (setup of the committed results).
        if (!rep.check(r.code() == 0, "REU-001", std::string("registered run ") + eid + ": " + r.brief())) return;
        p.commit();
    }
    const fs::path res = p.root() / "docs/lab/engineering/rounds/round6/results";
    const fs::path man = res / "E-82" / "manifest.json";
    auto doc = mgh::parseJson(hb::readText(man));
    doc.members["scripts_r6_sha256"] = hb::jstring(std::string(64, '0'));
    mgh::writeBytes(man, hb::pyDumps(doc) + "\n");
    p.commit();
    const auto before81 = hb::digest(res / "E-81");
    const auto before82 = hb::digest(res / "E-82");
    const auto plan = p.run({"run-all", "--dry-run"});
    const auto dec = plan.hasDoc ? hb::byId(plan.doc, "decision") : std::map<std::string, std::string>{};
    const auto why = plan.hasDoc ? hb::byId(plan.doc, "reason") : std::map<std::string, std::string>{};
    rep.check(dec.count("E81") && dec.at("E81") == "reuse" && dec.count("E82") && dec.at("E82") == "run" &&
                  why.at("E82") == "reuse key differs: scripts_r6_sha256",
              "REU-002", "dry-run decisions: " + hb::show(dec) + " reasons " + hb::show(why));
    const fs::path out = p.tmp() / "pipe";
    const auto r = p.run({"run-all", "--bin-root", binRoot, "--out", out.string()});
    std::map<std::string, const mgh::JsonValue*> st;
    if (r.hasDoc && r.doc.find("entries"))
        for (const auto& e : r.doc.find("entries")->items) st[hb::text(e.find("id"))] = &e;
    rep.check(r.code() == 0 && r.str("outcome") == "complete", "REU-003", "pipeline run: " + r.brief());
    std::set<std::string> matched;
    const mgh::JsonValue* e81 = st.count("E81") ? st["E81"] : nullptr;
    if (e81 && e81->find("reuse") && e81->find("reuse")->find("matched"))
        for (const auto& [k, v] : e81->find("reuse")->find("matched")->members) matched.insert(k);
    rep.check(e81 && hb::text(e81->find("status")) == "reused" && !pathExists(out / "E-81") && matched == kReuseKey,
              "REU-004", "E81 not reused with its matched key");
    const mgh::JsonValue* e82 = st.count("E82") ? st["E82"] : nullptr;
    rep.check(e82 && hb::text(e82->find("status")) == "ran" &&
                  hb::text(e82->find("rerun_because")) == "reuse key differs: scripts_r6_sha256" &&
                  pathExists(out / "E-82" / "result.json"),
              "REU-005", "E82 not re-run for the mismatching field");
    rep.check(hb::digest(res / "E-81") == before81 && hb::digest(res / "E-82") == before82, "REU-006",
              "a committed result changed");
    const auto all = p.run({"run-all", "--bin-root", binRoot, "--out", (p.tmp() / "all").string(), "--rerun-all"});
    const auto st2 = all.hasDoc ? hb::byId(all.doc, "status") : std::map<std::string, std::string>{};
    rep.check(all.code() == 0 && st2 == std::map<std::string, std::string>{{"E81", "ran"}, {"E82", "ran"}}, "REU-007",
              "--rerun-all: " + hb::show(st2) + " " + all.brief());
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_pipeline, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    mgh::Report rep("r6_pipeline_" + mode);
    const Bins bins = hb::parseBins(argc, argv);
    if (!rep.check(bins.error.empty() && !bins.studioCore.empty() && !bins.python.empty(), "ARGS",
                   "usage: r6_pipeline <plan|order|not_run|reuse> --mg-evidence --midigenesis --studio-core --python "
                   "--source (" + bins.error + ")"))
        return rep.finish();
    if (mode == "plan") {
        mgtest::ScopedTempDir scratch("mg971-plan-");
        if (rep.check(scratch.ok(), "PLN-000", "cannot create a scratch folder")) repository(rep, bins, scratch.path());
        planted(rep, bins);
    } else if (mode == "order") {
        order(rep, bins);
    } else if (mode == "not_run") {
        notRun(rep, bins);
    } else if (mode == "reuse") {
        reuse(rep, bins);
    } else {
        rep.check(false, "ARGS", "unknown mode " + mode);
    }
    return rep.finish();
}
