// MG-664 (R6-220) governance.r6_corpus_loader: the recorded-plan corpus loader on a fixture tree shaped like the MG-286
// cell, plan, wire and result schemas (corpus_fixture_tree), with planted defects: an identical duplicate (collapsed and
// counted), a conflicting duplicate (refused, nothing yielded), a plan file whose bytes differ from the cell's
// mgl_sha256 (graded mgl_sha256_mismatch, listed in the census), an unknown source kind and a missing source path
// (refused, nothing yielded); record labels and grades; the frozen prompt attribute sidecars (counts, regeneration by
// the rule and sha256 pins, a planted hand edit, the holdout prompt hash against preregistration v1); and the
// single-reader rule with a planted violation.
// Converted to C++ by MG-974 (the platform plan HC; was test_corpus_loader.py, which imported corpus.py in process). Subjects
// (subprocesses): `midigenesis_studio_core studio corpus read|census|attributes` (MG-913, the loader after G6) and the
// single-reader scan behind governance.r7_corpus_single_reader (tests/governance/portability/corpus_single_reader_test.cmake, run
// with cmake -P on the repository and on the planted root). The holdout prompt hash is recomputed with the test-only
// sha256 (LF-normalised text against preregistration-v1.json holdout_sha256). Prints "corpus loader: OK" only when
// every check passes.
// Usage: mg_core_tests corpus_loader_check STUDIO_EXE CMAKE_EXE REPO_ROOT WORK_DIR
// Assertion map: specs/974-mg-974-convert-corpus-mgl-holdout/evidence/test_corpus_loader.assertion-map.md
#include "corpus_fixture_tree.h"
#include "files.h"
#include "mg_test_main.h"
#include "r6_test_util.h"
#include "report.h"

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

const char* const kTuningSidecar = "scripts/experiments/prompt_attributes.json";
const char* const kHoldoutSidecar = "scripts/experiments/holdout_attributes.json";
const char* const kSourcesFile = "scripts/experiments/corpus_sources.json";
const char* const kTuningPrompts = "docs/lab/engineering/protocol/prompts/tuning.json";
const char* const kHoldoutPrompts = "docs/lab/engineering/protocol/prompts/holdout.json";
const char* const kPrereg = "docs/lab/engineering/protocol/preregistration-v1.json";

struct Ctx {
    std::string studio;
    std::string cmake;
    fs::path repo;
    fs::path work;
};

std::vector<std::string> rootArgs(const fs::path& root) {
    return {"--root", r6t::text(root), "--sources", r6t::text(root / "sources.json")};
}

r6t::Studio corpusCmd(const Ctx& x, const std::string& cmd, const fs::path& root) {
    std::vector<std::string> a = {"corpus", cmd};
    for (const auto& s : rootArgs(root)) {
        a.push_back(s);
    }
    return r6t::studio(x.studio, a);
}

std::map<std::string, const JsonValue*> byId(const JsonValue* records, const std::string& kind = std::string()) {
    std::map<std::string, const JsonValue*> m;
    if (records == nullptr || records->kind != JsonValue::Kind::Array) {
        return m;
    }
    for (const auto& r : records->items) {
        if (kind.empty() || r6t::isStr(at(&r, "kind"), kind)) {
            m[r6t::strOf(at(&r, "id"))] = &r;
        }
    }
    return m;
}

int countId(const JsonValue* records, const std::string& id) {
    int n = 0;
    if (records != nullptr && records->kind == JsonValue::Kind::Array) {
        for (const auto& r : records->items) {
            n += r6t::isStr(at(&r, "id"), id) ? 1 : 0;
        }
    }
    return n;
}

long long numL(const JsonValue* v) { return static_cast<long long>(r6t::numOf(v, -1)); }

// The FAIL lines of the single-reader scan run on root: the repository-relative files that break the rule.
std::vector<std::string> singleReader(const Ctx& x, const fs::path& root, const fs::path& work, int* exitCode) {
    const r6t::Proc p = r6t::run(x.cmake, {"-DROOT=" + r6t::text(root), "-DWORK=" + r6t::text(work), "-P",
                                           r6t::text(x.repo / "tests/governance/portability/corpus_single_reader_test.cmake")});
    if (exitCode != nullptr) {
        *exitCode = p.code;
    }
    std::vector<std::string> out;
    std::istringstream in(p.out + "\n" + p.err);
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        const std::string tail = " names the recorded corpus sources";
        if (line.rfind("FAIL ", 0) == 0 && contains(line, tail)) {
            out.push_back(line.substr(5, line.find(tail) - 5));
        }
    }
    return out;
}

// corpus.py holdout_hash_ok, recomputed: sha256 of the LF-normalised holdout prompts equals the preregistered hash.
bool holdoutHashOk(const fs::path& root) {
    const auto pre = r6t::parse(r6t::readFile(root / kPrereg));
    return pre && r6t::isStr(at(&*pre, "holdout_sha256"), mgh::sha256Hex(r6t::lf(r6t::readFile(root / kHoldoutPrompts))));
}

int body(const Ctx& x) {
    mgh::Report c("corpus loader");

    {  // FixtureTree.test_clean_tree
        const fs::path tmp = r6t::freshDir(x.work, "clean");
        ctree::makeTree(tmp);
        const r6t::Studio rd = corpusCmd(x, "read", tmp);
        const JsonValue* records = at(rd.result(), "records");
        std::set<std::string> ids;
        std::size_t n = 0;
        if (records != nullptr) {
            for (const auto& r : records->items) {
                ids.insert(r6t::strOf(at(&r, "id")));
                ++n;
            }
        }
        c.check(rd.ok() && n == ids.size() && n > 0, "LD-001", "record identities are unique: " + rd.proc.err);
        auto cells = byId(records, "cell");
        c.equal(cells.size(), std::size_t{4}, "LD-002");
        const JsonValue* ok = cells["cell:MG-286:claude-direct-mgl:P001:2026"];
        c.check(r6t::isStr(at(ok, "grade"), "bindable") && r6t::isNull(at(ok, "reason")) && r6t::isTrue(at(ok, "plan_sha256_ok")),
                "LD-003", "accepted cell graded bindable");
        c.check(r6t::isStr(at(ok, "label"), "recorded claude-opus-5-5 2026-12-01"), "LD-004", "cell label");
        c.check(r6t::isStr(at(cells["cell:MG-286:claude-tools:P002:2026"], "reason"), "status_failed"), "LD-005", "failed cell reason");
        const JsonValue* a4 = cells["cell:MG-286:A4:P001:2026"];
        c.check(r6t::isStr(at(a4, "reason"), "a4_refinement_not_replayable"), "LD-006", "A4 reason");
        c.check(r6t::isStr(at(a4, "shares_plan_with"), "cell:MG-286:claude-direct-mgl:P001:2026"), "LD-007", "A4 plan sharing");
        auto calls = byId(records, "call");
        c.equal(calls.size(), std::size_t{3}, "LD-008");
        c.check(r6t::isStr(at(calls["call:T/claude#3@2026-12-01T21:02:00.000Z"], "reason"), "no_result"), "LD-009", "call without result");
        c.check(r6t::isStr(at(calls["call:T/claude#1@2026-12-01T21:00:00.000Z"], "label"), "recorded claude-opus-5-5 2026-12-01"),
                "LD-010", "call label");
        const r6t::Studio cs = corpusCmd(x, "census", tmp);
        const JsonValue* cen = cs.result();
        c.check(r6t::sameJson(at(at(cen, "accepted_plans"), "by_arm"), R"({"claude-direct-mgl": 1, "claude-tools": 1})"), "LD-011",
                "accepted plans by arm");
        c.check(r6t::sameJson(at(cen, "hash_mismatches"), "[]"), "LD-012", "no hash mismatch");
        c.equal(numL(at(at(at(cen, "sources"), "fx-claude"), "duplicates_collapsed")), 1LL, "LD-013");
        c.equal(numL(at(at(cen, "a4"), "sharing_mgl_sha256_with_claude_direct_mgl")), 1LL, "LD-014");
        const JsonValue* oc = at(at(cen, "output_caps"), "claude");
        c.check(numL(at(oc, "cap_stops")) == 2 && numL(at(oc, "at_or_above_default")) == 1 &&
                    numL(at(oc, "censored_below_default")) == 1 && numL(at(oc, "calls_with_result")) == 2,
                "LD-015", "output caps");
        c.check(r6t::isStr(at(oc, "verdict_rt_c12_1"), "upheld"), "LD-016", "RT-C12-1 verdict");
        bool minimised = records != nullptr;
        if (records != nullptr) {
            for (const auto& r : records->items) {
                minimised = minimised && at(&r, "request_id") == nullptr;
            }
        }
        c.check(minimised, "LD-017", "FR-012: no record carries a request id");
    }

    {  // test_planted_identical_duplicate
        const fs::path tmp = r6t::freshDir(x.work, "identical");
        ctree::makeTree(tmp);
        ctree::plantIdenticalDuplicate(tmp);
        const r6t::Studio rd = corpusCmd(x, "read", tmp);
        c.equal(countId(at(rd.result(), "records"), "cell:MG-286:claude-direct-mgl:P001:2026"), 1, "LD-018");
        const r6t::Studio cs = corpusCmd(x, "census", tmp);
        c.equal(numL(at(at(at(cs.result(), "sources"), "fx-claude"), "duplicates_collapsed")), 2LL, "LD-019");
    }

    {  // test_planted_conflicting_duplicate
        const fs::path tmp = r6t::freshDir(x.work, "conflict");
        ctree::makeTree(tmp);
        ctree::plantConflictingDuplicate(tmp);
        const r6t::Studio rd = corpusCmd(x, "read", tmp);
        c.check(!rd.ok(), "LD-020", "a conflicting duplicate is refused");
        c.check(contains(rd.errorMessage(), "call:T/claude#1@"), "LD-021", "the refusal names the record: " + rd.errorMessage());
        c.check(rd.proc.code != 0, "LD-022", "refused with a non-zero exit: " + std::to_string(rd.proc.code));
        c.check(rd.result() == nullptr, "LD-023", "nothing yielded");
        c.check(rd.errorCode().rfind("studio.validation.corpus", 0) == 0, "LD-024", "refusal code: " + rd.errorCode());
    }

    {  // test_planted_hash_mismatch
        const fs::path tmp = r6t::freshDir(x.work, "mismatch");
        ctree::makeTree(tmp);
        ctree::plantHashMismatch(tmp);
        const r6t::Studio rd = corpusCmd(x, "read", tmp);
        const JsonValue* records = at(rd.result(), "records");
        const JsonValue* r = byId(records)["cell:MG-286:claude-direct-mgl:P001:2026"];
        c.check(r6t::isStr(at(r, "grade"), "unbindable") && r6t::isStr(at(r, "reason"), "mgl_sha256_mismatch") &&
                    r6t::isFalse(at(r, "plan_sha256_ok")),
                "LD-025", "a changed plan is graded mgl_sha256_mismatch");
        const r6t::Studio cs = corpusCmd(x, "census", tmp);
        c.check(r6t::sameJson(at(cs.result(), "hash_mismatches"),
                              std::string("[\"") + ctree::kRun + "/mgl/claude-direct-mgl_P001_2026.mgl\"]"),
                "LD-026", "the census lists the mismatched plan");
        c.check(r6t::sameJson(at(at(cs.result(), "accepted_plans"), "by_arm"), R"({"claude-tools": 1})"), "LD-027", "accepted by arm");
        c.equal(countId(records, "cell:MG-286:claude-direct-mgl:P001:2026"), 1, "LD-028");
    }

    {  // test_planted_unknown_source
        const fs::path tmp = r6t::freshDir(x.work, "unknown");
        ctree::makeTree(tmp);
        ctree::plantUnknownSource(tmp);
        const r6t::Studio rd = corpusCmd(x, "read", tmp);
        c.check(!rd.ok(), "LD-029", "an unknown source kind is refused");
        c.check(contains(rd.errorMessage(), "mystery"), "LD-030", "the refusal names the source: " + rd.errorMessage());
        c.check(rd.proc.code != 0 && rd.result() == nullptr, "LD-031", "refused, nothing yielded: " + std::to_string(rd.proc.code));
        c.check(contains(rd.proc.err, "mystery"), "LD-032", "stderr names the source");
    }

    {  // test_missing_source_path
        const fs::path tmp = r6t::freshDir(x.work, "missing");
        ctree::makeTree(tmp);
        ctree::plantMissingSourcePath(tmp);
        const r6t::Studio rd = corpusCmd(x, "read", tmp);
        c.check(!rd.ok() && rd.result() == nullptr, "LD-033", "a missing source path is refused");
    }

    {  // test_unlisted_real_dir
        const fs::path tmp = r6t::freshDir(x.work, "unlisted");
        ctree::makeTree(tmp);
        ctree::plantUnlistedDir(tmp);
        const r6t::Studio cs = corpusCmd(x, "census", tmp);
        c.check(r6t::sameJson(at(cs.result(), "unlisted_recorded_dirs"), R"(["ev/MG-286/real-other"])"), "LD-034",
                "the unlisted recorded folder is named");
    }

    {  // Sidecars.test_counts: the committed sidecars read directly
        const auto tun = r6t::parse(r6t::readFile(x.repo / kTuningSidecar));
        const auto hol = r6t::parse(r6t::readFile(x.repo / kHoldoutSidecar));
        const JsonValue* tp = tun ? at(&*tun, "prompts") : nullptr;
        const JsonValue* hp = hol ? at(&*hol, "prompts") : nullptr;
        const auto ids = [](const JsonValue* ps) {
            std::vector<std::string> v;
            if (ps != nullptr) {
                for (const auto& p : ps->items) {
                    v.push_back(r6t::strOf(at(&p, "id")));
                }
            }
            return v;
        };
        const auto range = [](int a, int b) {
            std::vector<std::string> v;
            for (int i = a; i <= b; ++i) {
                char buf[8];
                std::snprintf(buf, sizeof buf, "P%03d", i);
                v.push_back(buf);
            }
            return v;
        };
        const auto keyed = [](const JsonValue* ps) {
            int n = 0;
            if (ps != nullptr) {
                for (const auto& p : ps->items) {
                    const JsonValue* k = at(&p, "key_tonic");
                    n += (k != nullptr && !r6t::isNull(k)) ? 1 : 0;  // a JSON object (truthy) when present
                }
            }
            return n;
        };
        c.check(ids(tp) == range(1, 30), "LD-035", "tuning sidecar ids P001..P030");
        c.check(ids(hp) == range(31, 40), "LD-036", "holdout sidecar ids P031..P040");
        c.equal(keyed(tp), 30, "LD-037");
        std::map<std::string, std::string> metres;
        if (tp != nullptr) {
            for (const auto& p : tp->items) {
                const JsonValue* m = at(&p, "metre");
                if (m != nullptr && !r6t::isNull(m)) {
                    metres[r6t::strOf(at(&p, "id"))] = r6t::strOf(at(m, "value"));
                }
            }
        }
        c.check(metres == std::map<std::string, std::string>{{"P021", "6/8"}, {"P028", "7/8"}}, "LD-038", "metres");
        c.equal(keyed(hp), 10, "LD-039");
        bool sourcesOk = true, tonicText = true;
        for (const JsonValue* ps : {tp, hp}) {
            if (ps == nullptr) {
                sourcesOk = tonicText = false;
                continue;
            }
            for (const auto& p : ps->items) {
                for (const char* k : {"tempo", "key_tonic", "mode", "metre", "genre"}) {
                    const JsonValue* v = at(&p, k);
                    if (v != nullptr && !r6t::isNull(v)) {
                        const std::string src = r6t::strOf(at(v, "source"));
                        sourcesOk = sourcesOk && (src == "text" || src == "hint");
                    }
                }
                tonicText = tonicText && r6t::isStr(at(at(&p, "key_tonic"), "source"), "text");
            }
        }
        c.check(sourcesOk, "LD-040", "every attribute comes from the text or a hint");
        c.check(tonicText, "LD-041", "every key tonic comes from the text");
        c.check(hol && r6t::isTrue(at(&*hol, "holdout_hash_ok")), "LD-042", "holdout sidecar holdout_hash_ok");
    }

    {  // Sidecars.test_regenerates_and_pins
        const r6t::Studio a = r6t::studio(x.studio, {"corpus", "attributes", "--root", r6t::text(x.repo), "--tuning-prompts",
                                                     r6t::text(x.repo / kTuningPrompts), "--holdout-prompts",
                                                     r6t::text(x.repo / kHoldoutPrompts), "--preregistration",
                                                     r6t::text(x.repo / kPrereg)});
        c.check(a.ok() && a.proc.code == 0 && r6t::isStr(at(a.result(), "outcome"), "equal"), "LD-043",
                "attributes regenerate and match the pins: " + a.proc.out + a.proc.err);
    }

    {  // Sidecars.test_planted_hand_edit
        const fs::path tmp = r6t::freshDir(x.work, "side");
        for (const char* rel : {kTuningSidecar, kHoldoutSidecar, kSourcesFile, kTuningPrompts, kHoldoutPrompts, kPrereg}) {
            r6t::writeFile(tmp / rel, r6t::readFile(x.repo / rel));
        }
        const fs::path p = tmp / kTuningSidecar;
        r6t::writeFile(p, r6t::replaceAll(r6t::lf(r6t::readFile(p)), "\"6/8\"", "\"3/4\""));
        const r6t::Studio a = r6t::studio(x.studio, {"corpus", "attributes", "--root", r6t::text(tmp), "--tuning-prompts",
                                                     r6t::text(tmp / kTuningPrompts), "--holdout-prompts",
                                                     r6t::text(tmp / kHoldoutPrompts), "--preregistration",
                                                     r6t::text(tmp / kPrereg)});
        c.check(r6t::isStr(at(a.result(), "outcome"), "differs"), "LD-044", "a hand edit is reported: " + a.proc.out + a.proc.err);
        c.check(contains(a.proc.out + a.proc.err, "prompt_attributes.json"), "LD-045", "the edited sidecar is named");
    }

    {  // Sidecars.test_holdout_hash_mismatch_detected
        c.check(holdoutHashOk(x.repo), "LD-046", "repository holdout prompt hash equals preregistration v1");
        const fs::path tmp = r6t::freshDir(x.work, "hold");
        for (const char* rel : {kHoldoutPrompts, kPrereg}) {
            r6t::writeFile(tmp / rel, r6t::readFile(x.repo / rel));
        }
        const fs::path h = tmp / kHoldoutPrompts;
        r6t::writeFile(h, r6t::replaceAll(r6t::readFile(h), "nocturne", "nocturno"));
        c.check(!holdoutHashOk(tmp), "LD-047", "a changed holdout prompt is detected");
    }

    {  // SingleReader.test_repository
        int rc = -1;
        const auto bad = singleReader(x, x.repo, x.work / "scan-repo", &rc);
        std::string list;
        for (const auto& b : bad) {
            list += b + " ";
        }
        c.check(bad.empty() && rc == 0, "LD-048", "repository: one reader of the recorded data: " + list);
    }

    {  // SingleReader.test_planted_reader
        const fs::path tmp = r6t::freshDir(x.work, "scan");
        r6t::writeFile(tmp / "scripts/experiments/corpus.py", r6t::readFile(x.repo / "scripts/experiments/corpus.py"));
        r6t::writeFile(tmp / "scripts/experiments/e13/mine.py",
                       "open(\"C:/GIT/MidiGenesis/.autonomy/evidence/MG-286/x/cells.jsonl\")\n");
        r6t::writeFile(tmp / "scripts/experiments/e02/split.py", "p = os.path.join(root, \".autonomy\", \"evidence\")\n");
        r6t::writeFile(tmp / "scripts/experiments/e07/ok.py", "import corpus\n");
        const auto bad = singleReader(x, tmp, x.work / "scan-plant", nullptr);
        c.check(bad == std::vector<std::string>{"scripts/experiments/e02/split.py", "scripts/experiments/e13/mine.py"}, "LD-049",
                "planted second readers are found");
    }
    return c.finish();
}

}  // namespace

MG_TEST_MAIN_ARGS(corpus_loader_check, int argc, char** argv) {
    if (argc != 5) {
        std::printf("usage: mg_core_tests corpus_loader_check STUDIO_EXE CMAKE_EXE REPO_ROOT WORK_DIR\n");
        return 2;
    }
    Ctx x{argv[1], argv[2], r6t::u8path(argv[3]), r6t::u8path(argv[4])};
    try {
        const int rc = body(x);
        if (rc == 0) {
            r6t::removeTree(x.work);
        }
        return rc;
    } catch (const std::exception& e) {
        std::printf("FAIL: %s\n", e.what());
        return 1;
    }
}
