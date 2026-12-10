// MG-976 (Round 7 HD) research.r6_e02: the E02 plan ablation suite, fixture-fed. Converted from test_e02.py
// (assertion map specs/976-mg-976-convert-entry-tests-e02-e06-e17-e29-e59-e43/evidence/test_e02.assertion-map.md).
// Each planted case of the old simulated studio (flat loses the form, identical arms, reversed, fallback, THEME effect,
// key change under flat, a refused REGISTER ablation, absent MG-286 sources, a crashed flat realisation, the MG-286
// corpus with a plan sha256 mismatch) becomes a run folder built here with tests/harness/entry_run.h in the step
// list's call order (scripts/experiments/e02/analysis.py: `mgl ablate` per arm of every unit, `metrics card --all`,
// per arm `reproduce`, per seed `snapshot`, `analyze form-score` (S3) and `adherence`, then `metrics`, then per S3 unit
// `lab perturb --kind swap` and its `adherence`) and is fed to `mg_evidence entry analyze --entry E02 --mode dry` as a
// subprocess. Expected values are the old test's hand-written constants. No studio process runs. Offline only, never
// of record.
//   mg_core_tests r6_e02 --mg-evidence EXE --repo DIR --work DIR [--mutate e02_<group>-inv-<n>]
#include "files.h"
#include "entry_run.h"
#include "mg_test_main.h"

#include <cstdio>
#include <set>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using namespace mgh::entry;
using mgh::JsonValue;

namespace {

const std::vector<std::string> kArms = {"full", "flat", "theme", "register", "looped"};
const std::vector<std::string> kKinds = {"full", "flat", "no-theme", "no-register", "looped"};
const std::vector<long long> kSeeds = {20261203, 20261204};
const char* const kAnalysisSha = "5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a5a";

// Mutation run (MG-966 driver, evidence/mutants-e02.txt): `--mutate NAME` changes one planted input the way the old
// test's mutated copy changes its simulated studio, so both must fail. Empty: the unmutated baseline.
std::string g_mutate;

struct Case {
    std::string name;
    std::string mode = "effect";  // effect | same | reverse | theme (the old Sim modes)
    bool keyShift = false;        // flat realises another key
    bool fallback = false;        // the runner's fallback flag: sign test
    bool corpusPresent = true;    // false: the MG-286 sources are absent (S1/S2 not_estimable)
    std::set<std::string> refuse;  // "<unit>.<arm>" whose compile check is refused (exit 5)
    std::set<std::string> crash;   // "<unit>.<arm>" whose every realisation crashes
    std::string firstCards;        // planted `metrics card --all` result instead of the Sim's
    std::string firstAblate;       // planted result of the first unit's first not-full ablation (rewrite pins)
    std::string firstForm;         // planted result of the first S3 form-score call (segmentation pin)
    std::string firstPerturb;      // planted result of the first `lab perturb` (swap pin)
};

struct Built {
    fs::path dir;
    int cards = 0, firstSnapshot = 0;
};

// The old Sim: which arms realise without their sections (uniform) per mode.
bool uniform(const std::string& mode, const std::string& arm) {
    if (mode == "same") return true;
    if (mode == "reverse") return arm != "flat";
    // theme: the THEME arm loses the form too (mutation e02_primary-inv-1 keeps it structured)
    if (mode == "theme") return arm == "flat" || arm == "looped" || (arm == "theme" && g_mutate != "e02_primary-inv-1");
    return arm == "flat" || arm == "looped";  // effect: flat and looped lose the form
}

// The old Sim's `metrics` values per arm.
std::string metricValues(const std::string& arm) {
    return obj({{"baseline.harmony.a", "0.5"}, {"baseline.melody.b", arm == "theme" ? "0.2" : "0.5"},
                {"form.motif_recurrence", arm == "theme" ? "0.3" : "0.6"},
                {"arrangement.register_collisions", arm == "register" ? "0.3" : "0.1"},
                {"form.repeated_block_coverage", "0.7"}, {"form.self_similarity_mean", "0.4"}, {"seam.pitch_jump", "0.2"}});
}

std::string cardsResult() {
    auto card = [](const char* id, const char* fam) {
        return obj({{"id", q(id)}, {"family", q(fam)}, {"definition", obj({{"units", q("ratio 0..1 (normalized)")}})}});
    };
    return obj({{"cards", list({card("baseline.harmony.a", "baseline.harmony"), card("baseline.melody.b", "baseline.melody"),
                                card("arrangement.register_collisions", "baseline.arrangement"),
                                card("form.motif_recurrence", "baseline.longform")})}});
}

std::string adherenceResult(const std::string& key, bool withSections) {
    std::vector<std::pair<std::string, std::string>> svp = {{"tempo", obj({{"pass", "true"}})}, {"metre", obj({{"pass", "true"}})}};
    // sections is a required key whose value may be null (src/analysis/adherence/adherence_instrument.cpp); the swap check reads its pass
    svp.push_back({"sections", obj({{"pass", withSections ? "true" : "null"}})});
    return obj({{"realised_key", obj({{"key", q(key)}})}, {"score_vs_plan", obj(svp)}});
}

struct UnitSpec {
    std::string stratum, unit, group, keyText, attrsKey;  // attrsKey: S1/S2 prompt key ("D minor")
    std::vector<long long> seeds;
};

// Builds the run folder the step list records for one case.
Built build(const fs::path& work, const Case& cs) {
    RunFolder run(work, "case-" + cs.name);
    std::vector<UnitSpec> units;
    for (int i = 1; i <= 24; ++i) {
        char s[16];
        std::snprintf(s, sizeof s, "main-%02d", i);
        units.push_back({"S3", s, s, "C major", "", kSeeds});
    }
    std::vector<std::string> excluded;
    if (cs.corpusPresent) {  // the old fake MG-286 corpus: P001 Claude (S1), P002 Claude sha mismatch, P003 local (S2)
        units.push_back({"S1", "fx-claude_claude-direct-mgl_P001_2026", "P001", "", "D minor", {2026}});
        if (g_mutate == "e02_strata-inv-1")  // the P002 plan's sha256 matches: it is a unit, not an exclusion
            units.push_back({"S1", "fx-claude_claude-tools_P002_2026", "P002", "", "D minor", {2026}});
        else
            excluded.push_back(obj({{"id", q("fx-claude/claude-tools_P002_2026")}, {"reason", q("mgl_sha256_mismatch")},
                                    {"plan_file", q("ev/MG-286/fx-claude/mgl/claude-tools_P002_2026.mgl")}}));
        units.push_back({"S2", "fx-local_local-llm_P003_7", "P003", "", "D minor", {7}});
    }
    struct ArmRec {
        std::string arm, file;
        int ablate = 0, compile = 0, metrics = 0;
        bool ablated = false;
        std::vector<std::string> seeds;
    };
    std::vector<std::vector<ArmRec>> arms(units.size());
    bool firstAblateUsed = false;
    for (std::size_t u = 0; u < units.size(); ++u) {  // 1. every arm of every plan ablated before any realisation
        for (std::size_t a = 0; a < kArms.size(); ++a) {
            ArmRec r{kArms[a], "plans/" + units[u].stratum + "/" + units[u].unit + "." + kArms[a] + ".mgl"};
            std::string res = obj({{"kind", q(kKinds[a])}, {"status", q("ablated")}, {"sections_before", "6"},
                                   {"sections_after", kArms[a] == "flat" ? "1" : "6"}, {"out", q(r.file)},
                                   {"sha256", q(mgh::sha256Hex(r.file))}});
            if (!firstAblateUsed && a > 0 && !cs.firstAblate.empty()) {
                res = cs.firstAblate;
                firstAblateUsed = true;
            }
            r.ablate = run.ok({"mgl", "ablate", "--input", "src/" + units[u].unit + ".mgl", "--kind", kKinds[a], "--out", r.file,
                               "--overwrite"},
                              res);
            r.ablated = contains(res, "\"status\":\"ablated\"");
            arms[u].push_back(r);
        }
    }
    const int cards = run.ok({"metrics", "card", "--all"}, cs.firstCards.empty() ? cardsResult() : cs.firstCards);
    int firstSnapshot = 0;
    bool firstFormUsed = false;
    std::vector<int> fullScored(units.size(), 0);
    for (std::size_t u = 0; u < units.size(); ++u) {  // 2. per arm: compile, realise per seed, metrics
        const UnitSpec& us = units[u];
        const std::string brief = us.stratum == "S3" ? us.keyText : us.attrsKey;
        for (auto& r : arms[u]) {
            if (!r.ablated) continue;
            const std::string tag = us.unit + "." + r.arm;
            if (cs.refuse.count(tag)) {
                r.compile = run.raw({"reproduce", "--mgl", r.file, "--seed", std::to_string(us.seeds[0])}, "5", "{\"ok\":false}");
                continue;
            }
            r.compile = run.ok({"reproduce", "--mgl", r.file, "--seed", std::to_string(us.seeds[0])}, "{}");
            for (const long long seed : us.seeds) {
                const std::string mid = "work/" + us.stratum + "-" + us.unit + "-" + r.arm + "-" + std::to_string(seed) + ".mid";
                const std::vector<std::string> argv = {"snapshot", "--input", r.file, "--seed", std::to_string(seed), "--out", mid,
                                                       "--overwrite"};
                if (cs.crash.count(tag)) {
                    const int n = run.raw(argv, "3221225477", "");
                    if (!firstSnapshot) firstSnapshot = n;
                    r.seeds.push_back(obj({{"seed", std::to_string(seed)}, {"snapshot", std::to_string(n)}, {"file_ok", "false"},
                                           {"form", "null"}, {"adherence", "null"}}));
                    continue;
                }
                const int sn = run.ok(argv, "{}");
                if (!firstSnapshot) firstSnapshot = sn;
                std::string form = "null";
                if (us.stratum == "S3") {
                    const bool uni = uniform(cs.mode, r.arm);
                    std::string fr = uni ? obj({{"boundaries", "[0]"}, {"labels", "[0]"}, {"count_ok", "false"}, {"order_ok", "false"},
                                                {"score", "0.0"}})
                                         : obj({{"boundaries", "[0,8,16,24,32,40]"}, {"labels", "[0,1,2,1,2,3]"}, {"count_ok", "true"},
                                                {"order_ok", "true"}, {"score", "1.0"}});
                    if (!firstFormUsed && !cs.firstForm.empty()) {
                        fr = cs.firstForm;
                        firstFormUsed = true;
                    }
                    form = std::to_string(run.ok({"analyze", "form-score", "--input", mid, "--target", "0,1,2,1,2,3"}, fr));
                }
                std::string key = brief;
                if (cs.keyShift && r.arm == "flat") key = "C# major";
                const int ad = run.ok({"adherence", "--plan", r.file, "--brief", "briefs/" + us.unit + ".json", "--score", mid},
                                      adherenceResult(key, false));
                r.seeds.push_back(obj({{"seed", std::to_string(seed)}, {"snapshot", std::to_string(sn)}, {"file_ok", "true"},
                                       {"form", form}, {"adherence", std::to_string(ad)}}));
                if (r.arm == "full" && seed == us.seeds[0]) fullScored[u] = 1;
            }
            std::string seedsArg;
            for (const long long s : us.seeds) seedsArg += (seedsArg.empty() ? "" : ",") + std::to_string(s);
            r.metrics = run.ok({"metrics", "--mgl", r.file, "--seeds", seedsArg}, obj({{"values", metricValues(r.arm)}}));
        }
    }
    std::vector<std::string> swaps(units.size(), "null");
    bool firstPerturbUsed = false;
    for (std::size_t u = 0; u < units.size(); ++u) {  // 3. RT-C17-1 after every realisation
        if (units[u].stratum != "S3") continue;
        if (!fullScored[u]) {
            swaps[u] = obj({{"perturb", "null"}, {"adherence", "null"}});
            continue;
        }
        const std::string plan = arms[u][0].file, out = "work/swap-" + units[u].unit + ".mid";
        std::string pres = obj({{"status", q("perturbed")}, {"out", q(out)}, {"sha256", q(mgh::sha256Hex(out))}});
        if (!firstPerturbUsed && !cs.firstPerturb.empty()) {
            pres = cs.firstPerturb;
            firstPerturbUsed = true;
        }
        const int p = run.ok({"lab", "perturb", "--input", "work/full.mid", "--kind", "swap", "--plan", plan, "--out", out, "--overwrite"},
                             pres);
        std::string ad = "null";
        if (contains(pres, "\"perturbed\""))
            ad = std::to_string(run.ok({"adherence", "--plan", plan, "--score", out}, adherenceResult(units[u].keyText, true)));
        swaps[u] = obj({{"perturb", std::to_string(p)}, {"adherence", ad}});
    }
    std::vector<std::string> unitsJ;
    for (std::size_t u = 0; u < units.size(); ++u) {
        const UnitSpec& us = units[u];
        std::vector<std::string> armsJ;
        for (const auto& r : arms[u])
            armsJ.push_back(obj({{"arm", q(r.arm)}, {"file", q(r.file)}, {"ablate", std::to_string(r.ablate)},
                                 {"compile", r.compile ? std::to_string(r.compile) : "null"}, {"seeds", list(r.seeds)},
                                 {"metrics", r.metrics ? std::to_string(r.metrics) : "null"}}));
        std::vector<std::string> seeds;
        for (const long long s : us.seeds) seeds.push_back(std::to_string(s));
        std::vector<std::pair<std::string, std::string>> m = {{"stratum", q(us.stratum)}, {"unit", q(us.unit)}, {"group", q(us.group)},
                                                              {"target", us.stratum == "S3" ? "[0,1,2,1,2,3]" : "null"},
                                                              {"seeds", list(seeds)}};
        if (us.stratum == "S3") m.push_back({"key_text", q(us.keyText)});
        else m.push_back({"attrs", obj({{"key_tonic", obj({{"value", q("D")}, {"pc", "2"}})}, {"mode", obj({{"value", q("minor")}})}})});
        m.push_back({"arms", list(armsJ)});
        m.push_back({"swap", swaps[u]});
        unitsJ.push_back(obj(m));
    }
    const std::string absent = cs.corpusPresent ? "null"
                                                : list({obj({{"source_path", q("ev/absent")}, {"present", "false"}}),
                                                        obj({{"source_path", q("ev/MG-286/fx-local")}, {"present", "false"}})});
    run.steps(obj({{"schema", q("mg.entry.steps/1")}, {"run_id", q(run.runId())}, {"entry", q("E02")}, {"cards_call", std::to_string(cards)},
                   {"analysis_sha256", q(kAnalysisSha)}, {"excluded", list(excluded)}, {"absent", absent},
                   {"context", obj({{"seeds", "[20261203,20261204]"}, {"fallback_active", cs.fallback ? "true" : "false"},
                                    {"dry_run", "true"}})},
                   {"units", list(unitsJ)}}));
    run.finish();
    return {run.dir(), cards, firstSnapshot};
}

JsonValue readJson(const fs::path& p) {
    try {
        return mgh::parseJson(mgh::readBytes(p));
    } catch (const std::exception&) {
        return JsonValue();
    }
}

const JsonValue* byId(const JsonValue* list, const std::string& id) {
    if (list)
        for (const auto& x : list->items)
            if (str(x.find("id")) == id) return &x;
    return nullptr;
}

// Off-target fields per ablation of result.secondary.offtarget.S3.
std::set<std::string> fields(const JsonValue* res, const std::string& ablation) {
    std::set<std::string> f;
    if (const JsonValue* rows = at(res, "secondary.offtarget.S3." + ablation))
        for (const auto& r : rows->items) f.insert(str(r.find("field")));
    return f;
}

// p-named keys (freeze.P_WORD: p, p_*, *_p) anywhere in a result.
void pKeys(const JsonValue& v, std::vector<std::string>& out) {
    for (const auto& [k, x] : v.members) {
        const bool word = !k.empty() && k.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_") == std::string::npos;
        if (word && (k == "p" || (k.size() > 2 && k.compare(0, 2, "p_") == 0) || (k.size() > 2 && k.compare(k.size() - 2, 2, "_p") == 0)))
            out.push_back(k);
        pKeys(x, out);
    }
    for (const auto& x : v.items) pKeys(x, out);
}

// Module names of the top-level import lines of a Python file (`import a, b` and `from a import b`).
std::set<std::string> imports(const std::string& py) {
    std::set<std::string> names;
    std::istringstream in(py);
    std::string l;
    while (std::getline(in, l)) {
        if (!l.empty() && l.back() == '\r') l.pop_back();
        std::string rest;
        if (l.rfind("import ", 0) == 0) rest = l.substr(7);
        else if (l.rfind("from ", 0) == 0) rest = l.substr(5, l.find(" import ") == std::string::npos ? std::string::npos : l.find(" import ") - 5);
        else continue;
        const std::size_t hash = rest.find('#');
        if (hash != std::string::npos) rest = rest.substr(0, hash);
        std::string cur;
        for (const char ch : rest + ",") {
            if (ch == ',') {
                const std::size_t b = cur.find_first_not_of(' '), e = cur.find_first_of(" .");
                if (b != std::string::npos) names.insert(cur.substr(b, (e == std::string::npos || e < b ? cur.size() : e) - b));
                cur.clear();
            } else {
                cur += ch;
            }
        }
    }
    return names;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_e02, int argc, char** argv) {
    const fs::path exe = option(argc, argv, "--mg-evidence");
    const fs::path repo = option(argc, argv, "--repo");
    const fs::path work = option(argc, argv, "--work");
    g_mutate = option(argc, argv, "--mutate");
    if (exe.empty() || repo.empty() || work.empty()) {
        std::fprintf(stderr, "usage: r6_e02 --mg-evidence EXE --repo DIR --work DIR\n");
        return 2;
    }
    fs::remove_all(work);
    fs::create_directories(work);
    mgh::Report c("r6_e02");
    try {
        // ---- block 1: registered constants through the single source (describe); section 2 pins
        const Evidence dsc = describe(exe, "E02");
        const JsonValue* k = at(dsc.doc, "result.constants");
        c.check(dsc.code() == 0 && same(at(k, "N_SEEDS.value"), "5") && same(at(k, "ABLATIONS.value"), "[\"flat\",\"theme\",\"register\"]") &&
                    same(at(k, "MARGIN.value"), "0.05") && same(at(k, "RT_C15_1_THRESHOLD.value"), "0.6") &&
                    same(at(k, "RT_C17_1_THRESHOLD.value"), "0.1") && truthy(at(k, "MAX_UNITS.overridable")),
                "E02-K1", "E02 seeds, ablation kinds as registered (FOLLOW HARMONY not ablated), margin, red-team thresholds: " + dsc.brief());

        // ---- block 2: the rewrite, segmentation and swap steps (moved to `studio mgl ablate`, `analyze form-score`,
        // `lab perturb`): the analysis carries what those calls recorded
        Case pins{"pins"};
        pins.firstAblate = obj({{"kind", q("flat")}, {"status", q("not_applicable")}, {"sections_before", "6"}, {"sections_after", "6"},
                                {"out", "null"}, {"sha256", "null"}});
        // the old planted segmentation: boundaries 0, 4, 8 with the first block recurring; count right, order wrong
        pins.firstForm = obj({{"boundaries", "[0,4,8]"},
                              {"labels", g_mutate == "e02_rewrites-inv-1" ? "[0,1,1]" : "[0,1,0]"},
                              {"count_ok", "true"}, {"order_ok", "false"}, {"score", "0.5"}});
        pins.firstPerturb = obj({{"status", q("not_applicable")}, {"out", "null"}, {"sha256", "null"}});
        const Built pb = build(work, pins);
        Evidence e = analyze(exe, "E02", pb.dir);
        const JsonValue abl = readJson(pb.dir / "ablations.json");
        bool shaOk = size(at(abl, "plans")) == 24 * 5 + 10, flatOne = true;
        int notAblatable = 0;
        if (const JsonValue* plans = at(abl, "plans"))
            for (const auto& p : plans->items) {
                const std::string st = str(p.find("status"));
                if (st == "ablated") shaOk = shaOk && str(p.find("sha256")) == mgh::sha256Hex(str(p.find("file")));
                if (st == "not_ablatable") {
                    ++notAblatable;
                    shaOk = shaOk && isNull(p.find("file")) && isNull(p.find("sha256"));
                }
            }
        flatOne = same(at(e.result(), "secondary.checks.flat_declared_sections"), "[1]");
        c.check(e.code() == 0 && shaOk && flatOne, "E02-R1",
                "rewrites: every arm's ablated file is listed with the sha256 `mgl ablate` recorded; flat declares one section: " + e.brief());
        c.check(notAblatable == 1 && str(at(abl, "plans[1].status")) == "not_ablatable", "E02-R2",
                "an ablation whose element is absent (`mgl ablate` not_applicable) is listed not_ablatable, never realised");
        const JsonValue rows = readJson(pb.dir / "realisations.json");
        const JsonValue* r0 = rows.items.empty() ? nullptr : &rows.items[0];
        c.check(same(at(r0, "boundaries"), "[0,4,8]") && same(at(r0, "labels"), "[0,1,0]"), "E02-R3",
                "segmentation: planted boundaries and recurrence carried from `analyze form-score`");
        c.check(near(at(r0, "score"), 0.5) && truthy(at(r0, "count_ok")) && !truthy(at(r0, "order_ok")), "E02-R4",
                "brief order relabelled; score = share of the two targets (count right, order wrong: 0.5)");
        c.check(same(at(e.result(), "secondary.redteam.RT-C17-1.not_swappable"), "[\"main-01\"]") &&
                    same(at(e.result(), "secondary.redteam.RT-C17-1.swapped"), "23"),
                "E02-R5", "RT-C17-1 swap: a perturb that moves no notes is not swappable, the others are swapped");

        // ---- block 3: the simulated cases of the old test as planted run folders
        const Built eb = build(work, {"effect"});  // US1-1
        e = analyze(exe, "E02", eb.dir);
        const JsonValue* res = e.result();
        c.check(str(at(res, "outcome")) == "support" && number(at(res, "primary.estimate")) > 0 && number(at(res, "primary.p_raw")) < 0.05 &&
                    same(at(res, "primary.n_units"), "24") && str(at(res, "primary.method")) == "wilcoxon_signed_rank_exact" &&
                    at(res, "primary.mde") && at(res, "primary.mde")->kind == JsonValue::Kind::Number,
                "E02-01", "US1-1 flat loses form -> support: " + e.brief());
        {
            const fs::path f = work / "result-p.json";
            mgh::writeBytes(f, res ? mgh::canonical(*res) : "null");
            const Evidence rp = runEvidence(exe, {"freeze", "result-p", f.string(), "--entry", "E02", "--root", repo.string()});
            c.check(rp.code() == 0 && size(at(rp.doc, "result.problems")) == 0, "E02-02", "SC-003 runner validation: " + rp.brief());
        }
        const JsonValue ablE = readJson(eb.dir / "ablations.json");
        bool allSha = str(at(ablE, "analysis_sha256")) == kAnalysisSha && size(at(ablE, "plans")) == 24 * 5 + 10;
        if (const JsonValue* plans = at(ablE, "plans"))
            for (const auto& p : plans->items) allSha = allSha && str(p.find("sha256")).size() == 64;
        const std::string idx = mgh::readBytes(eb.dir / "recorded/index.jsonl");
        const std::size_t lastAblate = idx.rfind("\"mgl\",\"ablate\""), firstReproduce = idx.find("\"reproduce\"");
        c.check(allSha && lastAblate != std::string::npos && firstReproduce != std::string::npos && lastAblate < firstReproduce,
                "E02-03", "SC-002 every ablated file in the manifest with its sha256, ablated before the first realisation");
        {
            const JsonValue* w = at(e.record(), "written");
            bool six = size(w) == 6;
            for (const char* f : {"ablations.json", "offtarget.json", "pairs.json", "raw.json", "realisations.json", "redteam.json"})
                six = six && member(w, f) != nullptr;
            c.check(six, "E02-04", "FR-009 evidence files: ablations, offtarget, pairs, raw, realisations, redteam");
        }
        const JsonValue* sec = at(res, "secondaries");
        const JsonValue* reg = byId(sec, "E02.register");
        c.check(size(sec) == 2 && byId(sec, "E02.theme") && reg && same(reg->find("p_raw"), "1.0") && !truthy(reg->find("step_down_rejected")),
                "E02-05", "US2 secondaries with ids");
        const auto fTheme = fields(res, "theme"), fFlat = fields(res, "flat"), fReg = fields(res, "register");
        bool flatEq = size(at(res, "secondary.offtarget.S3.flat")) > 0;
        if (const JsonValue* fr = at(res, "secondary.offtarget.S3.flat"))
            for (const auto& r : fr->items) flatEq = flatEq && truthy(r.find("equivalent"));
        c.check(!fTheme.count("baseline.melody.b") && fFlat.count("baseline.melody.b") && !fReg.count("arrangement.register_collisions") &&
                    fFlat.count("realised_key_met") && flatEq,
                "E02-06", "off-target families per element, all equivalent");
        c.check(same(at(res, "secondary.checks.flat_declared_sections"), "[1]") && same(at(res, "secondary.checks.theme.moved_as_expected"), "24") &&
                    same(at(res, "secondary.checks.register.moved_as_expected"), "24") &&
                    same(at(member(at(res, "secondary.checks.tempo_metre"), "S3.full"), "tempo_pass"), "48"),
                "E02-07", "manipulation and by-construction checks");
        bool halves = size(at(res, "secondary.redteam.RT-C15-1.rows")) == 3;
        if (const JsonValue* rr = at(res, "secondary.redteam.RT-C15-1.rows"))
            for (const auto& r : rr->items) halves = halves && near(r.find("separation"), 0.5);
        c.check(truthy(at(res, "secondary.redteam.RT-C15-1.upheld")) && halves, "E02-08", "RT-C15-1 equal looped metrics -> separation 0.5, upheld");
        c.check(number(at(res, "secondary.redteam.RT-C17-1.swapped")) > 0 && near(at(res, "secondary.redteam.RT-C17-1.rate"), 1.0) &&
                    truthy(at(res, "secondary.redteam.RT-C17-1.upheld")),
                "E02-09", "RT-C17-1 swapped notes scored by the plan-shaped check");
        c.check(same(at(res, "secondary.strata.S1"), "{\"status\":\"estimated\",\"units\":1}") && str(at(res, "secondary.strata.S2.status")) == "estimated" &&
                    size(at(res, "secondary.excluded")) == 1 && str(at(res, "secondary.excluded[0].reason")) == "mgl_sha256_mismatch",
                "E02-10", "US3-2 S1/S2 via the loader, the mismatched plan excluded and never realised");
        c.check(member(at(res, "secondary.seam.flat"), "seam.pitch_jump") != nullptr, "E02-11", "seam metrics reported per ablation");

        e = analyze(exe, "E02", build(work, {"same", "same"}).dir);  // US1-2
        res = e.result();
        c.check(str(at(res, "outcome")) == "null" && number(at(res, "primary.estimate")) == 0 && same(at(res, "primary.p_raw"), "1.0"),
                "E02-12", "US1-2 identical arms -> null: " + e.brief());
        e = analyze(exe, "E02", build(work, {"reverse", "reverse"}).dir);  // US1-3
        res = e.result();
        c.check(str(at(res, "outcome")) == "contrary" && contains(str(at(res, "reason")), "flat above full"), "E02-13",
                "US1-3 reversed -> contrary: " + e.brief());
        Case fb{"fallback"};
        fb.fallback = true;
        e = analyze(exe, "E02", build(work, fb).dir);  // US1-4
        res = e.result();
        c.check(str(at(res, "primary.method")) == "sign_test" && number(at(res, "primary.p_raw")) < 0.05, "E02-14", "US1-4 fallback sign test: " + e.brief());
        e = analyze(exe, "E02", build(work, {"theme", "theme"}).dir);  // US2-1
        res = e.result();
        const JsonValue* th = byId(at(res, "secondaries"), "E02.theme");
        const JsonValue* rg = byId(at(res, "secondaries"), "E02.register");
        c.check(th && rg && number(th->find("p_raw")) < number(rg->find("p_raw")) && truthy(th->find("step_down_rejected")) &&
                    !truthy(rg->find("step_down_rejected")),
                "E02-15", "US2-1 THEME effect, step-down flags THEME only: " + e.brief());
        Case ks{"keyshift"};
        ks.keyShift = true;
        e = analyze(exe, "E02", build(work, ks).dir);  // US2-2
        res = e.result();
        const JsonValue* keyRow = nullptr;
        if (const JsonValue* fr = at(res, "secondary.offtarget.S3.flat"))
            for (const auto& r : fr->items)
                if (str(r.find("field")) == "realised_key_met") keyRow = &r;
        bool listed = false;
        if (const JsonValue* ef = at(res, "secondary.offtarget_effects"))
            for (const auto& x : ef->items) listed = listed || x.text == "S3.flat: realised_key_met";
        c.check(keyRow && !truthy(keyRow->find("equivalent")) && listed, "E02-16", "US2-2 key change under flat listed as an off-target effect");
        Case rf{"refuse"};
        rf.refuse = {"main-02.register"};
        const Built rb = build(work, rf);  // US2-4
        e = analyze(exe, "E02", rb.dir);
        res = e.result();
        const JsonValue ablR = readJson(rb.dir / "ablations.json");
        std::string regStatus;
        if (const JsonValue* plans = at(ablR, "plans"))
            for (const auto& p : plans->items)
                if (str(p.find("unit")) == "main-02" && str(p.find("arm")) == "register") regStatus = str(p.find("status"));
        bool inUnc = false, inPairs = false;
        if (const JsonValue* un = at(res, "secondary.uncompilable"))
            for (const auto& x : un->items) inUnc = inUnc || x.text == "S3.main-02.register";
        const JsonValue pr = readJson(rb.dir / "pairs.json");
        if (const JsonValue* ids = at(member(&pr, "S3.register"), "units"))
            for (const auto& x : ids->items) inPairs = inPairs || x.text == "main-02";
        c.check(regStatus == "uncompilable" && inUnc && !inPairs && member(&pr, "S3.register"), "E02-17",
                "US2-4 uncompilable ablation listed, dropped: " + regStatus);
        Case ab{"absent"};
        ab.corpusPresent = false;
        e = analyze(exe, "E02", build(work, ab).dir);  // US3-1
        res = e.result();
        c.check(str(at(res, "secondary.strata.S1.status")) == "not_estimable" && str(at(res, "outcome")) == "support", "E02-18",
                "US3-1 absent sources: S1/S2 not_estimable, S3 still runs: " + e.brief());
        Case cr{"crash"};
        cr.crash = {"main-03.flat"};
        const Built cb = build(work, cr);
        e = analyze(exe, "E02", cb.dir);
        res = e.result();
        bool crashListed = false;
        if (const JsonValue* ex = at(e.record(), "exclusions"))
            for (const auto& x : ex->items) crashListed = crashListed || (contains(str(x.find("unit")), "main-03/flat") && str(x.find("reason")) == "crash exit 3221225477");
        c.check(same(at(res, "primary.n_units"), "23") && crashListed && number(at(res, "primary.mde")) > 0, "E02-19",
                "a crash excludes the realisations, listed; the pair drops (n 23): " + e.brief());
        // C13 (amendment (h)) raw table on the crash case: written, valid schema, the failed unit kept as a row
        const JsonValue raw = readJson(cb.dir / "raw.json");
        bool failedRow = false;
        if (const JsonValue* rr = at(raw, "rows"))
            for (const auto& x : rr->items) failedRow = failedRow || (str(x.find("unit")) == "main-03" && str(x.find("status")) == "technical_failure");
        c.check(str(at(raw, "schema")) == "mg.multiverse.raw/1" && str(at(raw, "reference")) == "flat" && failedRow &&
                    member(at(e.record(), "written"), "raw.json"),
                "E02-C13", "C13 raw.json written with the failed unit main-03 kept as a technical_failure row");
        std::vector<std::string> pk;
        if (res) pKeys(*res, pk);
        int praw = 0;
        bool onlyRaw = true;
        for (const auto& x : pk) {
            praw += x == "p_raw";
            onlyRaw = onlyRaw && x == "p_raw";
        }
        c.check(praw == 3 && onlyRaw, "E02-20", "p-named keys only at p_raw (primary and two secondaries): " + std::to_string(pk.size()));

        // ---- block 4 (row O10, section 5.5): the five refusals and the call-log difference
        for (const auto& [reason, what] : std::vector<std::pair<std::string, int>>{{"recorded.hash_mismatch", 0}, {"recorded.missing", 1},
                                                                                     {"recorded.unlisted", 2}}) {
            const Built b = build(work, {"o10-" + reason});
            const fs::path call = b.dir / RunFolder::callPath(b.firstSnapshot);
            if (what == 0) mgh::writeBytes(call, "{}");
            else if (what == 1) fs::remove(call);
            else {
                const std::string ix = mgh::readBytes(b.dir / "recorded/index.jsonl");
                std::string kept;
                std::istringstream in(ix);
                std::string l;
                const std::string tagCall = "\"call\":" + std::to_string(b.firstSnapshot) + ",";
                while (std::getline(in, l))
                    if (!contains(l, tagCall)) kept += l + "\n";
                mgh::writeBytes(b.dir / "recorded/index.jsonl", kept);
            }
            e = analyze(exe, "E02", b.dir);
            c.check(e.code() == 0 && firstTechnicalReason(e) == reason && str(at(e.record(), "technical_failures[0].source")) == "recorded_input",
                    "E02-O10-" + reason, reason + " -> technical failure: " + e.brief());
        }
        {
            const Built b = build(work, {"o10-no_manifest"});
            fs::remove(b.dir / "recorded/index.jsonl");
            e = analyze(exe, "E02", b.dir);
            c.check(e.code() == 7 && e.errorCode().rfind("entry.refused.recorded", 0) == 0, "E02-O10-no_manifest",
                    "recorded.no_manifest refuses the analysis: " + e.brief());
            const Built o = build(work, {"o10-other_run"});
            std::string st = mgh::readBytes(o.dir / "steps.json");
            st.replace(st.find("\"run_id\":\"r1\""), 13, "\"run_id\":\"r2\"");
            mgh::writeBytes(o.dir / "steps.json", st);
            e = analyze(exe, "E02", o.dir);
            c.check(e.code() == 7 && e.errorCode() == "entry.refused.recorded.other_run", "E02-O10-other_run",
                    "recorded.other_run refused: " + e.brief());
        }
        {
            RunFolder rx(work, "o10-calllog");
            rx.ok({"a"}, "{}");
            rx.ok({"b"}, "{}");
            rx.ok({"c"}, "{}");
            rx.ok({"a"}, "{}");
            rx.finish();
            Evidence extra = callLog(exe, rx, {expectedCall({"a"}), expectedCall({"b"}), expectedCall({"c"})});
            RunFolder ro(work, "o10-reordered");
            ro.ok({"b"}, "{}");
            ro.ok({"a"}, "{}");
            ro.ok({"c"}, "{}");
            ro.finish();
            Evidence reord = callLog(exe, ro, {expectedCall({"a"}), expectedCall({"b"}), expectedCall({"c"})});
            c.check(str(at(extra.doc, "result.difference.kind")) == "extra" && str(at(reord.doc, "result.difference.kind")) == "reordered",
                    "E02-O10-calls", "planted extra and reordered calls give their record: " + extra.brief() + " | " + reord.brief());
        }

        // ---- block 5 (condition 10): a cards fixture without `id` fails naming the key and the recorded file
        {
            Case nc{"cond10-id"};
            nc.firstCards = obj({{"cards", list({obj({{"family", q("baseline.harmony")}, {"definition", obj({{"units", q("ratio 0..1")}})}})})}});
            const Built b = build(work, nc);
            e = analyze(exe, "E02", b.dir);
            c.check(e.code() == 5 && e.errorCode() == "entry.validation.missing_key" && contains(e.errorMessage(), "result.cards[].id") &&
                        contains(e.errorMessage(), RunFolder::callPath(b.cards)),
                    "E02-C10", "a card without id fails (exit 5) naming the key and the recorded file: " + e.brief());
        }
        // ---- block 6 (condition 5): a planted raise gives exit 1 entry.analysis_error with the Python type name
        {
            const std::string raiseOv = overridesFile(work, "e02-raise", "{\"__raise\":\"KeyError\"}");
            e = analyze(exe, "E02", eb.dir, raiseOv);
            c.check(e.code() == 1 && e.errorCode() == "entry.analysis_error" && contains(e.errorMessage(), "KeyError"), "E02-C5",
                    "planted raise -> entry.analysis_error KeyError (runner: not_run analysis_error): " + e.brief());
        }
        // ---- block 7: the step list imports no network or process module
        {
            const auto names = imports(mgh::readBytes(repo / "scripts/experiments/e02/analysis.py"));
            std::string banned;
            for (const char* m : {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl",
                                  g_mutate == "e02_offline-inv-1" ? "json" : "ssl"})
                if (names.count(m)) banned += std::string(" ") + m;
            c.check(banned.empty() && names.count("corpus"), "E02-21", "no network or process module imported:" + banned);
        }
        // ---- block 8: the experiment registration is unchanged (freeze check on the repository)
        const Evidence fz = runEvidence(exe, {"freeze", "check", "--root", repo.string()});
        c.check(fz.code() == 0, "E02-FRZ", "freeze check: " + fz.brief());
    } catch (const std::exception& ex) {
        c.check(false, "E02-EXC", std::string("exception: ") + ex.what());
    }
    // ---- block 8 (T027): the registration pin. scripts/experiments/frozen.json is byte-unchanged (sha256 of its LF
    // form, so a CRLF checkout gives the same hash); a registration change fails here before any run of record.
    try {
        std::string fz = mgh::readBytes(repo / "scripts" / "experiments" / "frozen.json");
        for (std::size_t i = fz.find("\r\n"); i != std::string::npos; i = fz.find("\r\n", i)) fz.erase(i, 1);
        c.check(mgh::sha256Hex(fz) == "114bbf643b63d7b5922b4a37fafb8ed3c270192d780125c323ed65e300f11f77", "E02-B8",
                "frozen.json pinned by sha256 (LF form): " + mgh::sha256Hex(fz));
    } catch (const std::exception& ex) {
        c.check(false, "E02-B8", std::string("frozen.json unreadable: ") + ex.what());
    }
    return c.finish();
}
