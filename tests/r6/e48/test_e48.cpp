// research.r6_e48 (MG-804, R6-164; MG-979 Round 7 HD): the E48 critique-checker analysis, fixture-fed.
// Converted from tests/r6/e48/test_e48.py (assertion map specs/979-mg-979-convert-entry-tests-e48-e49-e39-e50-e56-e58/
// evidence/test_e48.assertion-map.md). Each planted case of the old simulated studio is a recorded run folder built from
// tests/r6/e48/recorded/ (the frozen R6-211 set, planted checkers) and analysed by `mg_evidence entry analyze --entry
// E48` as a subprocess; the stored-item helpers (stored_facts, item_text, the stored arm) are asserted through `entry
// step --step texts` and a recorded stand-in run (the recorded corpus is not read). Expected values are hand-written
// constants. The bounded real-binary dry run is research.r6_e48_dry_run (test_e48_dry_run.cpp).
#include "entry_cases.h"
#include "files.h"
#include "report.h"

#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace {

using r7e::Envelope;

// load_stored stays Python in the step list (the plan item 220 corpus loader import path, ruling): its source is pinned by
// hash, from `def load_stored(` up to the next top-level `def`, LF line ends.
const char* const kLoadStoredSha256 = "9ebb9039db17e92c222c88d1cbd69e75edadde7a674b070afa1a6f56ce81b70f";
// Old sites with no new assertion: the simulated studio's own stub and call-shape lines (the fake studio is removed).
[[maybe_unused]] const char* const kRetired[] = {"E48-045", "E48-055", "E48-066"};

bool contains(const std::string& s, const std::string& p) { return s.find(p) != std::string::npos; }

std::string stripCr(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (char ch : s)
        if (ch != '\r') out.push_back(ch);
    return out;
}

std::string between(const std::string& text, const std::string& from, const std::string& to) {
    const auto a = text.find(from);
    if (a == std::string::npos) return std::string();
    const auto b = text.find(to, a + from.size());
    return text.substr(a, b == std::string::npos ? std::string::npos : b - a);
}

void settingsBlock(mgh::Report& r, const r7e::Entry& e) {
    const Envelope d = e.describe();
    const std::string c = "/result/constants/";
    r.check(d.exit == 0 && d.str(c + "RECALL_BAR/value") == "0.9" && d.str(c + "FALSE_FLAG_BAR/value") == "0.02" &&
                d.count(c + "SONGS/value") == 24 && d.count(c + "SEEDS/value") == 5 && d.isNull(c + "LIMIT/value"),
            "E48-084", "frozen settings: 0.9 recall, 0.02 false flags, 24 songs x 5 seeds, all statements: " + d.brief());
    // The stored-arm inputs the old test read as mod.FACT_MAP and mod.STORED_DIR (old 134-135); hand-written from the old
    // analysis text (scripts/experiments/e48/analysis.py at 92e93de18, lines 20-21).
    r.check(d.exit == 0 && d.str(c + "FACT_MAP/value") == "tests/r6/e48/stored-fact-map.json", "E48-D01",
            "FACT_MAP is the stored fact map tests/r6/e48/stored-fact-map.json: " + d.str(c + "FACT_MAP/value"));
    r.check(d.exit == 0 && d.str(c + "STORED_DIR/value") == "tests/r6/critique/stored", "E48-D02",
            "STORED_DIR is the stored corpus folder tests/r6/critique/stored: " + d.str(c + "STORED_DIR/value"));
    // The step list (the analysis's Python remainder) imports no network or process module.
    const std::string steps = stripCr(mgh::readBytes(e.args().src / "scripts/experiments/e48/analysis.py"));
    bool clean = !steps.empty();
    for (const char* m : {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl", "multiprocessing"})
        clean = clean && !contains(steps, std::string("import ") + m) && !contains(steps, std::string("from ") + m);
    r.check(clean, "E48-153", "no network or process module imported by the step list");
    const std::string fn = between(steps, "def load_stored(", "\ndef ");
    r.equal(mgh::sha256Hex(fn), std::string(kLoadStoredSha256), "E48-LS1");
}

void perfectBlock(mgh::Report& r, const r7e::Entry& e) {
    const Envelope res = e.run("perfect");
    if (!r.check(res.exit == 0, "E48-B00", "perfect: analyze exit 0: " + res.brief())) return;
    const std::string p = "/result/result/primary/";
    // The frozen set: 600 statements (the set step's answer on the recorded run).
    const Envelope set = e.evidence({"entry", "step", "--entry", "E48", "--step", "set", "--run", res.run.string(),
                                     "--mode", "dry"});
    r.check(set.exit == 0 && set.count("/result/result/statements") == 600 && set.count("/result/result/problems") == 0,
            "E48-086", "the frozen R6-211 set has 600 statements: " + set.brief());
    r.check(res.str("/result/result/outcome") == "support" && res.integer(p + "recall/k") == 200 &&
                res.integer(p + "recall/n") == 200 && res.num(p + "recall/rate") == 1.0 &&
                res.integer(p + "false_flag/k") == 0 && res.integer(p + "false_flag/n") == 200 &&
                res.num(p + "false_flag/rate") == 0.0 && res.integer(p + "not_checkable_class/n") == 200,
            "E48-095", "US1-1 perfect checker: recall 1, false-flag 0, support: " + res.str("/result/result/outcome"));
    r.check(!res.has(p + "p_raw") && res.str(p + "mde").rfind("not_applicable", 0) == 0, "E48-098",
            "check weight: no p, census");
    // One check call per statement with --facts-song (on the recorded calls' argv).
    std::set<std::string> ids;
    if (const auto steps = res.file("steps.json"))
        if (const auto* st = steps->find("statements"))
            for (const auto& s : st->items) ids.insert(r7e::text(s.find("id")));
    int perStatement = 0;
    for (const auto& row : r7e::Entry::listing(res.run)) {
        std::vector<std::string> argv;
        for (const auto& x : row.find("argv")->items) argv.push_back(x.text);
        bool facts = false;
        std::string critique;
        for (std::size_t i = 0; i < argv.size(); ++i) {
            if (argv[i] == "--facts-song") facts = true;
            if (argv[i] == "--critique" && i + 1 < argv.size()) critique = argv[i + 1];
        }
        const auto slash = critique.find_last_of('/');
        std::string stem = critique.substr(slash == std::string::npos ? 0 : slash + 1);
        stem = stem.substr(0, stem.rfind('.'));
        perStatement += facts && argv.size() > 3 && argv[2] == "critique" && argv[3] == "check" && ids.count(stem);
    }
    r.check(ids.size() == 600 && perStatement == 600, "E48-100",
            "one check call per statement with --facts-song: " + std::to_string(perStatement));
    const std::string s2 = "/result/result/stage2/";
    r.check(res.str(s2 + "described") == "true" && res.str(s2 + "stored/run") == "false" &&
                contains(res.str(s2 + "stored/reason"), "unavailable"),
            "E48-103", "US2 stored arm not run without the recorded corpus: " + res.str(s2 + "stored/reason"));
    r.check(res.integer(s2 + "mock_planted/contradicted") == 24 * 5 && res.integer(s2 + "mock_faithful/contradicted") == 0 &&
                res.str(s2 + "mock_faithful/label") == "mock",
            "E48-105", "US2-1 planted mock contradicted, faithful mock none");
    r.check(res.str(s2 + "critic/run") == "true" && res.integer(s2 + "critic/supported") == 24, "E48-107",
            "critic text arm counted");
    const std::string cons = "/result/result/consistency/";
    r.check(res.count(cons + "totals") == 3 && res.integer(cons + "totals/unchanged") == 960 &&
                res.integer(cons + "totals/flips") == 48 && res.num(cons + "totals/rate") == 0.05 &&
                res.integer(cons + "repeat_identical/k") == 24,
            "E48-109", "US3-1 consistency totals over songs: " + res.str(cons + "totals/unchanged"));
}

void plantedBlock(mgh::Report& r, const r7e::Entry& e) {
    Envelope res = e.run("contradiction-blind");  // US1-2
    r.check(res.str("/result/result/outcome") == "contrary" && res.integer("/result/result/primary/recall/k") == 50 &&
                res.str("/result/result/stage2/described") == "false",
            "E48-113", "US1-2 blind to contradictions: contrary, stage 2 withheld: " + res.str("/result/result/reason"));
    res = e.run("over-flagging");  // US1-3: the first 6 supported statements (3% of 200) flagged
    r.check(res.str("/result/result/outcome") == "contrary" && res.integer("/result/result/primary/false_flag/k") == 6,
            "E48-117", "US1-3 over-flagging 3%: contrary: " + res.str("/result/result/reason"));
    res = e.run("no-commands");
    r.check(res.str("/result/result/outcome") == "not_estimable" && r7e::Entry::listing(res.run).size() == 1,
            "E48-120", "missing commands -> not_estimable: " + res.str("/result/result/reason"));
    // A manifest mismatch: the set read from a planted root whose README.md was edited.
    const auto run = e.build("perfect", "manifest");
    const std::filesystem::path root = e.args().work / "manifest-root";
    for (const char* rel : {"tests/r6/critique/validation_set/manifest.json",
                            "tests/r6/critique/validation_set/statements.jsonl",
                            "tests/r6/critique/validation_set/facts.json", "tests/r6/critique/validation_set/README.md",
                            "scripts/experiments/critique_templates.json"})
        mgh::writeBytes(root / rel, mgh::readBytes(e.args().src / rel));
    mgh::writeBytes(root / "tests/r6/critique/validation_set/README.md", "edited\n");
    auto steps = r7e::parse(mgh::readBytes(run / "steps.json"));
    r7e::set(steps, "/root", r7e::jstr(root.generic_string()));
    mgh::writeBytes(run / "steps.json", r7e::dump(steps));
    res = e.analyzeCase("perfect", run);
    r.check(res.str("/result/result/outcome") == "not_estimable" && contains(res.str("/result/result/reason"), "manifest"),
            "E48-131", "unverified set: " + res.brief());
    res = e.run("limit-12");
    r.check(res.exit == 0 && res.integer("/result/result/primary/recall/n") == 5 &&
                res.integer("/result/result/primary/false_flag/n") == 2,
            "E48-P01", "LIMIT = 12 analyses the first 12 statements: " + res.brief());
}

void storedBlock(mgh::Report& r, const r7e::Entry& e) {
    // D3 stored facts conversion: the texts step on the stand-in run (two items with the first stored item's facts).
    const auto run = e.build("stored-stand-in");
    Envelope t = e.evidence({"entry", "step", "--entry", "E48", "--step", "texts", "--run", run.string(), "--mode", "dry"});
    std::optional<mgh::JsonValue> facts;
    try {
        facts = r7e::parse(t.str("/result/result/stored/0/facts"));
    } catch (const std::exception&) {
    }
    std::string f3metric, f3value;
    std::vector<std::string> ids;
    if (facts)
        for (const auto& f : facts->find("facts")->items) {
            ids.push_back(r7e::text(f.find("id")));
            if (ids.back() == "F3") f3metric = r7e::text(f.find("metric")), f3value = r7e::text(f.find("value"));
        }
    const Envelope res = e.analyzeCase("stored-stand-in", run);
    const std::string st = "/result/result/stage2/stored/";
    r.check(t.exit == 0 && f3metric == "arrangement.register_collisions" && f3value == "0.478" &&
                r7e::join(res.strings(st + "facts_left_out/stand-in-1")) == "F1,F2" &&
                r7e::join(ids) == "F3,F4,F5,F6,F7,F8",
            "E48-138", "D3 stored facts converted, two left out: " + r7e::join(ids) + " " + f3metric + " " + f3value);
    r.check(res.exit == 0 && res.integer(st + "statements") == 4 && res.integer(st + "rate/k") == 2 &&
                res.integer(st + "rate/n") == 4 && res.num(st + "rate/rate") == 0.5 &&
                res.integer(st + "splitter_recall/n") == 2 && res.integer(st + "splitter_recall/k") == 2 &&
                res.count(st + "models") >= 1,
            "E48-145", "stored arm on a stand-in: counts, rate with n, splitter recall, model label: " + res.brief());
    // D3 item text in key order: a planted object whose keys are written out of order.
    auto steps = r7e::parse(mgh::readBytes(run / "steps.json"));
    r7e::set(steps, "/stored/items/0/object", r7e::jstr("@OBJ@"));
    std::string bytes = r7e::dump(steps);
    const auto at = bytes.find("\"@OBJ@\"");
    if (at != std::string::npos) bytes.replace(at, 7, "{\"b\": \"second\", \"a\": \"first.\"}");
    mgh::writeBytes(run / "steps.json", bytes);
    t = e.evidence({"entry", "step", "--entry", "E48", "--step", "texts", "--run", run.string(), "--mode", "dry"});
    r.equal(t.str("/result/result/stored/0/text"), std::string("first. second."), "E48-148");
}

void conditionBlocks(mgh::Report& r, const r7e::Entry& e) {
    // Condition 10: the catalog's `commands` is required (call 1).
    e.missingKey(r, "limit-12", 1, "{\"ok\": true, \"result\": {}}", "E48-K01");
    // Condition 5: a raising analysis ends as the old not_run did (exit 1 entry.analysis_error naming the type).
    const Envelope res = e.analyze(e.build("limit-12", "raise"), {"--mode", "dry"},
                                   std::string("{\"LIMIT\":12,\"__raise\":\"TypeError\"}"));
    r.check(res.exit == 1 && res.errorCode() == "entry.analysis_error" && res.errorMessage().rfind("TypeError", 0) == 0,
            "E48-R01", "a planted raise is exit 1 entry.analysis_error TypeError: " + res.brief());
    const Envelope reg = e.analyze(e.build("limit-12", "registered"), {"--mode", "registered"},
                                   std::string("{\"LIMIT\":12}"));
    r.check(reg.exit == 7, "E48-R02", "test overrides are refused in registered mode: " + reg.brief());
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_e48, int argc, char** argv) {
    const r7e::Args a = r7e::parseArgs(argc, argv, "e48");
    mgh::Report r("r6_e48");
    if (!r.check(a.error.empty(), "E48-ARGS", a.error)) return r.finish();
    r7e::Work work(a.work);
    const r7e::Entry e(a, "E48");
    e.verifyFixtures(r, "E48-F");
    settingsBlock(r, e);
    perfectBlock(r, e);
    plantedBlock(r, e);
    storedBlock(r, e);
    e.o10(r, "limit-12", "E48-O10");
    conditionBlocks(r, e);
    std::printf("retired old sites (fake studio removed): %zu\n", sizeof kRetired / sizeof kRetired[0]);
    // Block 8 (MG-979 T029): the experiment registration is unchanged: `mg_evidence freeze check` verifies the sha256
    // pins of scripts/experiments/frozen.json on the repository (no write; a changed pinned file fails).
    {
        const auto fz = e.evidence({"freeze", "check", "--root", a.src.string()});
        r.check(fz.exit == 0, "E48-FRZ", "freeze check: " + fz.brief());
    }
    return r.finish();
}
