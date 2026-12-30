// MG-664 (R6-220) governance.r6_corpus_census: the source census regenerated from the local recorded evidence equals
// docs/lab/engineering/rounds/round6/results/corpus-census.json byte for byte (CRLF-normalised); the X8 counts
// (accepted plans 54, 55, 46, 28; 183; read back from the X8 Inputs table), 0 hash mismatches, unique record identities
// and labels, the A4 statement, the output-cap section with its RT-C12-1 verdict, no MG-286 cell on P031..P040, the
// holdout hash and the sidecar pins; a changed evidence file of a temporary source copy makes --check differ; no record
// or census field carries a request id, idempotency key, reply text or prompt text.
// Converted to C++ by MG-974 (the platform plan HC; was test_corpus_census.py). Subject: `midigenesis_studio_core studio corpus
// census|read` (MG-913) as subprocesses. Skip rule computed by the test (corpus.py missing_local_sources): with any listed
// recorded source absent, the old skip line is printed byte for byte and the program exits 0 (CTest SKIP_REGULAR_EXPRESSION).
// Usage: mg_core_tests corpus_census_check STUDIO_EXE REPO_ROOT WORK_DIR
//        mg_core_tests corpus_census_check STUDIO_EXE planted WORK_DIR  (governance.r6_corpus_census_planted: made-up runs, so it
//        never skips: the census counts them right, is the same text twice, and a changed plan makes --check say what differs)
// Assertion map: specs/974-mg-974-convert-corpus-mgl-holdout/evidence/test_corpus_census.assertion-map.md
// MG-1119 (F43-D5): the X8 Inputs table is read from tests/fixtures/r6_corpus_census/x8-results.md, a byte-unchanged
// copy of f84b7340b:docs/lab/paper/exp/x8-results.md (sha256 kX8Sha256). The input checks (sha256 guard, CC-002, a
// planted count and CC-002b: no input path under docs/lab/paper/) run before the local-sources skip decision.
#include "corpus_fixture_tree.h"
#include "files.h"
#include "mg_test_main.h"
#include "r6_test_util.h"
#include "report.h"

#include <cctype>
#include <cstdio>
#include <exception>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace {

namespace fs = std::filesystem;
using mgh::JsonValue;
using r6t::at;
using r6t::contains;

const char* const kCensusFile = "docs/lab/engineering/rounds/round6/results/corpus-census.json";
const char* const kX8 = "tests/fixtures/r6_corpus_census/x8-results.md";
const char* const kX8Sha256 = "d98ac5e87318cb57dbdc282a801761ab4831a0822af3c92c61dda60881d5a355";
const char* const kTuningPrompts = "docs/lab/engineering/protocol/prompts/tuning.json";
const std::map<std::string, long long> kExpected = {
    {"claude-direct-mgl", 54}, {"claude-tools", 55}, {"local-llm", 46}, {"local-llm-tools", 28}};
// corpus.py REASONS, copied by hand.
const std::set<std::string> kReasons = {"plan_missing",   "mgl_sha256_mismatch", "a4_refinement_not_replayable", "no_result",
                                        "stage_refused",  "stage_unusable",      "stage_file_mismatch"};

long long numL(const JsonValue* v) { return static_cast<long long>(r6t::numOf(v, -1)); }

bool allDigits(const std::string& s) {
    if (s.empty()) {
        return false;
    }
    for (char ch : s) {
        if (!std::isdigit(static_cast<unsigned char>(ch))) {
            return false;
        }
    }
    return true;
}

// x8_plan_counts(): the "Plan sha256 = record" column of the first row per arm of the X8 Inputs table.
std::map<std::string, long long> x8PlanCounts(const fs::path& x8) {
    std::map<std::string, long long> out;
    std::istringstream in(r6t::readFile(x8));
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.rfind("| ", 0) != 0 || line.size() < 4 || line.compare(line.size() - 2, 2, " |") != 0) {
            continue;
        }
        std::vector<std::string> cells;
        std::size_t pos = 2;
        while (pos < line.size()) {
            const std::size_t bar = line.find(" | ", pos);
            if (bar == std::string::npos) {
                cells.push_back(line.substr(pos, line.size() - 2 - pos));
                break;
            }
            cells.push_back(line.substr(pos, bar - pos));
            pos = bar + 3;
        }
        if (cells.size() != 5 || kExpected.count(cells[0]) == 0 || out.count(cells[0])) {
            continue;
        }
        bool digits = true;
        for (std::size_t i = 1; i < 5; ++i) {
            digits = digits && allDigits(cells[i]);
        }
        if (digits) {
            out[cells[0]] = std::stoll(cells[4]);
        }
    }
    return out;
}

bool byArmIsExpected(const JsonValue* byArm) {
    if (byArm == nullptr || byArm->kind != JsonValue::Kind::Object || byArm->members.size() != kExpected.size()) {
        return false;
    }
    for (const auto& [k, v] : kExpected) {
        if (numL(at(byArm, k)) != v) {
            return false;
        }
    }
    return true;
}

bool isDate2026(const std::string& s) {
    return s.size() == 10 && s.rfind("2026-", 0) == 0 && std::isdigit(static_cast<unsigned char>(s[5])) &&
           std::isdigit(static_cast<unsigned char>(s[6])) && s[7] == '-' && std::isdigit(static_cast<unsigned char>(s[8])) &&
           std::isdigit(static_cast<unsigned char>(s[9]));
}

int body(const std::string& exe, const fs::path& repo, const fs::path& work) {
    mgh::Report c("corpus census");
    const fs::path out = r6t::freshDir(work, "regen");
    const r6t::Studio gen = r6t::studio(exe, {"corpus", "census", "--root", r6t::text(repo), "--out", r6t::text(out / "census.json")});
    const JsonValue* cen = gen.result();
    const r6t::Studio rd = r6t::studio(exe, {"corpus", "read", "--root", r6t::text(repo)});
    const JsonValue* records = at(rd.result(), "records");

    // test_committed_equals_regenerated
    c.check(gen.ok() && r6t::readFile(out / "census.json") == r6t::lf(r6t::readFile(repo / kCensusFile)), "CC-001",
            "census differs from the files on disk; run studio corpus census --check for the fields");

    // test_x8_counts: CC-002 runs in inputChecks() before the skip decision (MG-1119)
    c.check(byArmIsExpected(at(at(cen, "accepted_plans"), "by_arm")), "CC-003", "accepted plans by arm");
    c.equal(numL(at(at(cen, "accepted_plans"), "total")), 183LL, "CC-004");
    c.check(r6t::sameJson(at(cen, "hash_mismatches"), "[]"), "CC-005", "no hash mismatch");

    // test_unique_and_labelled
    std::set<std::string> ids;
    std::size_t n = 0;
    bool labels = true, dates = true, grades = true, reasons = true;
    if (records != nullptr) {
        for (const auto& r : records->items) {
            ids.insert(r6t::strOf(at(&r, "id")));
            ++n;
            const JsonValue* model = at(&r, "model");
            std::string token = r6t::strOf(model);
            if (token.empty()) {
                token = r6t::isStr(at(&r, "arm"), "offline") ? "offline" : "unrecorded-model";
            }
            labels = labels && r6t::isStr(at(&r, "label"), "recorded " + token + " " + (r6t::isNull(at(&r, "date")) ? std::string("None") : r6t::strOf(at(&r, "date"))));
            dates = dates && isDate2026(r6t::strOf(at(&r, "date")));
            const std::string g = r6t::strOf(at(&r, "grade"));
            grades = grades && (g == "bindable" || g == "unbindable");
            if (g == "unbindable") {
                const std::string why = r6t::strOf(at(&r, "reason"));
                reasons = reasons && (kReasons.count(why) == 1 || why.rfind("status_", 0) == 0);
            }
        }
    }
    c.check(records != nullptr && n == ids.size(), "CC-006", "record identities are unique");
    c.check(labels, "CC-007", "every record labelled recorded <model> <date>");
    c.check(dates, "CC-008", "every record dated 2026-MM-DD");
    c.check(grades, "CC-009", "every grade bindable or unbindable");
    c.check(reasons, "CC-010", "every unbindable reason known");

    // test_a4_outputcaps_prompts
    const JsonValue* a4 = at(cen, "a4");
    const JsonValue* notSharing = at(a4, "not_sharing");
    c.check(a4 != nullptr && notSharing != nullptr &&
                numL(at(a4, "cells")) == numL(at(a4, "sharing_mgl_sha256_with_claude_direct_mgl")) + static_cast<long long>(notSharing->items.size()),
            "CC-011", "A4 cells = sharing + not sharing");
    c.check(numL(at(a4, "cells")) > 0, "CC-012", "A4 cells present");
    bool verdicts = true, shares = true;
    for (const char* prov : {"claude", "local"}) {
        const JsonValue* oc = at(at(cen, "output_caps"), prov);
        const std::string v = r6t::strOf(at(oc, "verdict_rt_c12_1"));
        verdicts = verdicts && (v == "upheld" || v == "not_upheld" || v == "undetermined");
        shares = shares && oc != nullptr && r6t::numOf(at(oc, "share_lower"), 1e300) <= r6t::numOf(at(oc, "share_upper"), -1e300);
    }
    c.check(verdicts, "CC-013", "RT-C12-1 verdicts");
    c.check(shares, "CC-014", "share_lower <= share_upper");
    const JsonValue* pc = at(cen, "prompt_checks");
    c.check(r6t::sameJson(at(pc, "holdout_prompts_used_by_mg286"), "[]"), "CC-015", "no MG-286 cell on P031..P040");
    c.check(r6t::isTrue(at(pc, "holdout_hash_ok")), "CC-016", "holdout hash ok");
    c.check(pc != nullptr && !r6t::strOf(at(pc, "holdout_sha256_lf")).empty() &&
                r6t::strOf(at(pc, "holdout_sha256_lf")) == r6t::strOf(at(pc, "holdout_sha256_preregistered")),
            "CC-017", "holdout sha256 equals the preregistered one");
    c.check(r6t::isTrue(at(at(at(cen, "sidecars"), "prompt_attributes.json"), "pin_ok")), "CC-018", "tuning sidecar pin");
    c.check(r6t::isTrue(at(at(at(cen, "sidecars"), "holdout_attributes.json"), "pin_ok")), "CC-019", "holdout sidecar pin");

    // test_privacy
    std::string text = cen ? r6t::pyDumps(*cen, 1, false) : std::string();
    if (records != nullptr) {
        for (const auto& r : records->items) {
            text += r6t::pyDumps(r);
        }
    }
    c.check(!contains(text, "request_id"), "CC-020", "no request id");
    c.check(!contains(text, "\"key\""), "CC-021", "no key field");
    c.check(!contains(text, "req_011"), "CC-022", "no request id value");
    bool noPrompt = true;
    const auto prompts = r6t::parse(r6t::readFile(repo / kTuningPrompts));
    if (const JsonValue* ps = prompts ? at(&*prompts, "prompts") : nullptr) {
        for (const auto& p : ps->items) {
            noPrompt = noPrompt && !contains(text, r6t::strOf(at(&p, "text")));
        }
    } else {
        noPrompt = false;
    }
    c.check(noPrompt, "CC-023", "no prompt text");
    c.check(!contains(text, "MGL 1\\nCOMPOSITION"), "CC-024", "no plan text");

    // test_planted_evidence_change: one client_session source in a temporary copy
    const auto src = r6t::parse(r6t::readFile(repo / "scripts" / "experiments" / "corpus_sources.json"));
    const JsonValue* one = nullptr;
    if (const JsonValue* ss = src ? at(&*src, "sources") : nullptr) {
        for (const auto& s : ss->items) {
            if (r6t::isStr(at(&s, "kind"), "client_session")) {
                one = &s;
                break;
            }
        }
    }
    const fs::path tmp = r6t::freshDir(work, "planted");
    bool equal0 = false, differs = false, named = false;
    if (one != nullptr) {
        const std::string rel = r6t::strOf(at(one, "path"));
        r6t::writeFile(tmp / r6t::u8path(rel), r6t::readFile(repo / r6t::u8path(rel)));
        JsonValue mini = *src;
        mini.members["sources"].items = {*one};
        mini.members["scan_roots"] = r6t::J("[]");
        mini.members["prompt_sets"] = r6t::null();
        mini.members["frozen"] = r6t::J("{}");
        r6t::writeFile(tmp / "sources.json", r6t::pyDumps(mini));
        const std::vector<std::string> base = {"corpus", "census", "--root", r6t::text(tmp), "--sources", r6t::text(tmp / "sources.json")};
        std::vector<std::string> a = base;
        a.insert(a.end(), {"--out", r6t::text(tmp / "census.json")});
        r6t::studio(exe, a);
        a = base;
        a.insert(a.end(), {"--check", r6t::text(tmp / "census.json")});
        equal0 = r6t::isStr(at(r6t::studio(exe, a).result(), "outcome"), "equal");
        const fs::path p = tmp / r6t::u8path(rel);
        r6t::writeFile(p, r6t::replaceAll(r6t::readFile(p), "\"num_turns\": 8", "\"num_turns\": 9"));
        const r6t::Studio k = r6t::studio(exe, a);
        differs = r6t::isStr(at(k.result(), "outcome"), "differs");
        named = contains(r6t::pyDumps(at(k.result(), "differing_keys") ? *at(k.result(), "differing_keys") : r6t::null()), "sources");
    }
    c.check(equal0, "CC-025", "the copy's census checks equal");
    c.check(differs, "CC-026", "a changed evidence file makes the census differ");
    c.check(named, "CC-027", "the differing key is sources");
    return c.finish();
}

}  // namespace

// MG-1119: checks on committed inputs only, so they run even where the local recorded sources are absent.
int inputChecks(const fs::path& repo, const fs::path& work) {
    mgh::Report c("corpus census inputs");
    const std::string x8 = r6t::readFile(repo / kX8);
    c.check(mgh::sha256Hex(x8) == kX8Sha256, "CC-002a",
            std::string(kX8) + " sha256 differs from the pinned copy of f84b7340b:docs/lab/paper/exp/x8-results.md");
    c.check(x8PlanCounts(repo / kX8) == kExpected, "CC-002", "X8 Inputs table plan counts");
    std::string planted = x8;
    const std::string from = "| claude-tools |";
    const std::size_t at = planted.find(from);
    bool plantedDiffers = false;
    if (at != std::string::npos) {
        const std::size_t eol = planted.find('\n', at);
        std::string row = planted.substr(at, eol == std::string::npos ? std::string::npos : eol - at);
        const std::size_t last = row.rfind(" 55 |");
        if (last != std::string::npos) {
            row.replace(last, 5, " 56 |");
            planted.replace(at, row.size(), row);
            const fs::path copy = r6t::freshDir(work, "planted-x8") / "x8-results.md";
            r6t::writeFile(copy, planted);
            plantedDiffers = x8PlanCounts(copy) != kExpected;
        }
    }
    c.check(plantedDiffers, "CC-002p", "a planted claude-tools count 55 -> 56 must change the X8 plan counts");
    bool noPaperPath = true;
    for (const char* p : {kCensusFile, kX8, kTuningPrompts})
        noPaperPath = noPaperPath && std::string(p).rfind("docs/lab/paper/", 0) != 0;
    c.check(noPaperPath, "CC-002b", "no census input path under docs/lab/paper/");
    return c.finish();
}

// MG-664 FR-006, FR-011 on the made-up tree of corpus_fixture_tree: 2 accepted plans, 1 failed cell, 1 A4 cell, 3 calls.
int planted(const std::string& exe, const fs::path& work) {
    mgh::Report c("corpus census planted");
    const fs::path root = r6t::freshDir(work, "tree");
    ctree::makeTree(root);
    const auto census = [&](const std::string& option, const std::string& file) {
        return r6t::studio(exe, {"corpus", "census", "--root", r6t::text(root), "--sources", r6t::text(root / "sources.json"), option,
                                 r6t::text(root / file)});
    };
    const r6t::Studio first = census("--out", "census.json");
    const JsonValue* cen = first.result();
    const JsonValue* accepted = at(cen, "accepted_plans");
    c.check(first.ok() && numL(at(accepted, "total")) == 2 &&
                r6t::sameJson(at(accepted, "by_arm"), R"({"claude-direct-mgl": 1, "claude-tools": 1})"),
            "CP-001", "two accepted plans, one per arm: " + first.proc.err);
    c.check(r6t::sameJson(at(at(cen, "records"), "by_kind"), R"({"call": 3, "cell": 4})"), "CP-002", "four cells and three calls");
    c.check(r6t::sameJson(at(cen, "hash_mismatches"), "[]"), "CP-003", "no plan differs from its recorded hash");
    c.check(r6t::sameJson(at(at(cen, "a4"), "not_sharing"), "[]") && numL(at(at(cen, "a4"), "cells")) == 1, "CP-004",
            "the A4 cell shares its plan");
    census("--out", "again.json");
    const std::string text = r6t::readFile(root / "census.json");
    c.check(!text.empty() && text == r6t::readFile(root / "again.json"), "CP-005", "the same runs give the same text");
    c.check(!contains(text, "req_x") && !contains(text, "req_y") && !contains(text, "COMPOSITION"), "CP-006",
            "no request id and no plan text in the census");
    c.check(r6t::isStr(at(census("--check", "census.json").result(), "outcome"), "equal"), "CP-007", "unchanged runs check equal");

    ctree::plantHashMismatch(root);
    const r6t::Studio changed = census("--check", "census.json");
    const JsonValue* keys = at(changed.result(), "differing_keys");
    const std::string named = keys ? r6t::pyDumps(*keys) : std::string();
    c.check(r6t::isStr(at(changed.result(), "outcome"), "differs"), "CP-008", "a changed plan makes the census differ");
    c.check(contains(named, "\"accepted_plans") && contains(named, "\"hash_mismatches") && contains(named, "\"sources"), "CP-009",
            "what differs is named: " + named);
    return c.finish();
}

MG_TEST_MAIN_ARGS(corpus_census_check, int argc, char** argv) {
    if (argc != 4) {
        std::printf("usage: mg_core_tests corpus_census_check STUDIO_EXE REPO_ROOT WORK_DIR\n");
        return 2;
    }
    const fs::path repo = r6t::u8path(argv[2]);
    try {
        if (std::string(argv[2]) == "planted") {
            return planted(argv[1], r6t::u8path(argv[3]));
        }
        if (inputChecks(repo, r6t::u8path(argv[3])) != 0) {
            return 1;
        }
    } catch (const std::exception& e) {
        std::printf("FAIL: %s\n", e.what());
        return 1;
    }
    const auto missing = r6t::missingLocalSources(repo);
    if (!missing.empty()) {  // owner 2026-12-05: recorded evidence is local only (not in git)
        std::printf("corpus census: SKIPPED (local evidence not available: %d recorded source(s), first %s)\n",
                    static_cast<int>(missing.size()), missing[0].c_str());
        return 0;
    }
    try {
        const fs::path work = r6t::u8path(argv[3]);
        const int rc = body(argv[1], repo, work);
        if (rc == 0) {
            r6t::removeTree(work);
        }
        return rc;
    } catch (const std::exception& e) {
        std::printf("FAIL: %s\n", e.what());
        return 1;
    }
}
