// MG-977 (Round 7 HD) research.r6_e63_dry_run: the bounded dry run of the real E63 entry that test_e63.py ran after its
// simulated cases (bounded_dry_run, old lines 211-247; assertion map specs/977-.../evidence/test_e63.assertion-map.md,
// rows E63D-*). A planted root (tests/harness/entry_root.h) holds the real E63 entry, its recorded frozen hash (E63 is
// recorded before the MG-708 margin rule and never re-judged), the prompt sets, sidecars and preregistration it reads and
// the planted test overrides (two prompts per set, one seed, 200 resamples, no E57 check); its holdout folder is a
// synthetic stand-in (briefs brief-01 and brief-02 with their sidecars, the old test's marker text) unsealed in the
// MG-776 layout as tests/r6/holdout/standin.py plant_unsealed does it: a git repository with the rendered sealed.sha256,
// an evidence-build record naming the first commit, the copied files and an unseal record committed after it. The
// repository's runner runs it in dry mode with the slot's binaries (T4). Registered only where midigenesis_ws exists
// (the Qt-free core build has no studio CLI). Never the real holdout, never of record.
//   mg_core_tests r6_e63_dry_run --repo DIR --python EXE --dev-bin DIR --git EXE --work DIR [--mutate e63_dry_run-inv-1]
#include "entry_root.h"
#include "files.h"
#include "mg_test_main.h"

#include <cstdio>
#include <map>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using namespace mgh::entry;
using mgh::JsonValue;

namespace {

const char* const kHashFile = "tests/fixtures/r6/holdout/sealed.sha256";
const char* const kStandIn = "tests/fixtures/r6/holdout";
const char* const kEvidenceBuild = "docs/lab/engineering/rounds/round6/evidence-build.json";
const char* const kMarker = "stand-in brief text";  // the old test's MARKER

// standin.py render_hash_file: "<sha256>  <rel>" per file in sorted order, then "set <sha256 of those lines>".
std::string renderHashFile(const std::map<std::string, std::string>& files) {
    std::string lines;
    for (const auto& [rel, data] : files) lines += (lines.empty() ? "" : "\n") + mgh::sha256Hex(data) + "  " + rel;
    return lines + "\nset " + mgh::sha256Hex(lines) + "\n";
}

std::string git(const std::string& gitExe, const fs::path& root, const std::vector<std::string>& args) {
    mgh::RunSpec s;
    s.program = gitExe;
    s.args = {"-C", root.string()};
    s.args.insert(s.args.end(), args.begin(), args.end());
    const mgh::RunResult r = mgh::run(s);
    if (r.exitCode != 0) throw std::runtime_error("git " + (args.empty() ? std::string() : args[0]) + ": " + r.err);
    std::string out = r.out;
    while (!out.empty() && (out.back() == '\n' || out.back() == '\r' || out.back() == ' ')) out.pop_back();
    return out;
}

// standin.py plant_unsealed (MG-800/MG-817 dry runs), synthetic stand-in files only.
void plantUnsealed(const std::string& gitExe, const fs::path& root, const std::map<std::string, std::string>& files) {
    const std::string hashFile = renderHashFile(files);
    mgh::writeBytes(root / kHashFile, hashFile);
    git(gitExe, root, {"init", "-q"});
    git(gitExe, root, {"config", "user.email", "standin@example.invalid"});
    git(gitExe, root, {"config", "user.name", "standin"});
    git(gitExe, root, {"config", "core.autocrlf", "false"});
    git(gitExe, root, {"add", "-A"});
    git(gitExe, root, {"commit", "-q", "-m", "planted root before the freeze"});
    const std::string source = git(gitExe, root, {"rev-parse", "HEAD"});
    mgh::writeBytes(root / kEvidenceBuild, "{\n \"schema\": \"midigenesis.r6.evidence_build.v1\",\n \"source_commit\": \"" + source + "\"\n}\n");
    for (const auto& [rel, data] : files) mgh::writeBytes(root / kStandIn / rel, data);
    const std::string set = hashFile.substr(hashFile.rfind("set ") + 4, 64);
    mgh::writeBytes(root / kStandIn / "unseal.json",
                    "{\n \"schema\": \"midigenesis.r6.holdout_unseal.v1\",\n \"feature\": \"MG-776\",\n \"files\": " +
                        std::to_string(files.size()) + ",\n \"set_sha256\": \"" + set + "\",\n \"evidence_source_commit\": \"" +
                        source + "\",\n \"excluded\": []\n}\n");
    git(gitExe, root, {"add", "-A"});
    git(gitExe, root, {"commit", "-q", "-m", "unseal the stand-in holdout"});
}

// test_e63.py brief_files for brief-01..N: the text states key and tempo 100 (briefs 1-3 are tempo-stated); the
// sidecar is json.dumps(sort_keys=True) with its trailing newline.
std::map<std::string, std::string> standinBriefs(int n) {
    std::map<std::string, std::string> files;
    for (int i = 1; i <= n; ++i) {
        char bid[16];
        std::snprintf(bid, sizeof bid, "brief-%02d", i);
        files[std::string("briefs/") + bid + ".md"] =
            std::string("A ") + kMarker + " " + std::to_string(i) + ": a short piece in D minor at 100 BPM.\n";
        files[std::string("sidecars/") + bid + ".targets.json"] =
            std::string("{\"brief_id\": \"") + bid + "\", \"key\": {\"stated_in_text\": true, \"value\": \"D minor\"}, "
            "\"schema\": \"midigenesis.r6.brief_targets.v1\", \"tempo_bpm\": {\"stated_in_text\": true, \"value\": 100}}\n";
    }
    return files;
}

std::string tail(const std::string& s, std::size_t n) { return s.substr(s.size() > n ? s.size() - n : 0); }

std::string readOr(const fs::path& p) {
    try {
        return mgh::readBytes(p);
    } catch (const std::exception&) {
        return "(missing " + p.filename().string() + ")";
    }
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_e63_dry_run, int argc, char** argv) {
    EntryRoot::Tools t{option(argc, argv, "--python"), option(argc, argv, "--repo"), option(argc, argv, "--dev-bin")};
    const fs::path work = option(argc, argv, "--work");
    const std::string gitExe = option(argc, argv, "--git");
    if (t.python.empty() || t.repo.empty() || t.devBin.empty() || work.empty() || gitExe.empty()) {
        std::fprintf(stderr, "usage: r6_e63_dry_run --repo DIR --python EXE --dev-bin DIR --git EXE --work DIR\n");
        return 2;
    }
    // Mutation run: `--mutate e63_dry_run-inv-1` bounds the run to three prompts per set (the old test's mutated
    // MAX_PROMPTS bound) with three stand-in briefs, so the 2 + 2 unit count fails as the old side does.
    const bool mutate = option(argc, argv, "--mutate") == "e63_dry_run-inv-1";
    mgh::Report c("r6_e63_dry_run");
    try {
        // Old line 216: the old test bounded the planted analysis copy by four line edits (MAX_PROMPTS, SEEDS,
        // RESAMPLES, E57_CHECK); the step list takes the same four bounds from the planted test overrides.
        const std::string ov = std::string("{\"MAX_PROMPTS\":") + (mutate ? "3" : "2") +
                               ",\"SEEDS\":[20261203],\"RESAMPLES\":200,\"E57_CHECK\":false}";
        EntryRoot root(t, work / "e63", "E63",
                       {{"scripts/experiments/e63/test-overrides.json", ov},
                        {"scripts/experiments/validated_methods.json", EntryRoot::kCopy},
                        {"docs/lab/engineering/protocol/prompts/holdout.json", EntryRoot::kCopy},
                        {"scripts/experiments/holdout_attributes.json", EntryRoot::kCopy},
                        {"docs/lab/engineering/protocol/prompts/tuning.json", EntryRoot::kCopy},
                        {"scripts/experiments/prompt_attributes.json", EntryRoot::kCopy},
                        {"docs/lab/engineering/protocol/preregistration-v1.json", EntryRoot::kCopy}},
                       true);
        const Evidence dsc = runEvidence(exe(t.devBin, "mg_evidence"), {"entry", "describe", "--entry", "E63", "--test-overrides",
                                                                    (root.root() / "scripts/experiments/e63/test-overrides.json").string()});
        c.check(root.frozen() && dsc.code() == 0 && same(at(dsc.doc, "result.constants.MAX_PROMPTS.value"), mutate ? "3" : "2") &&
                    same(at(dsc.doc, "result.constants.SEEDS.value"), "[20261203]") &&
                    same(at(dsc.doc, "result.constants.RESAMPLES.value"), "200") &&
                    same(at(dsc.doc, "result.constants.E57_CHECK.value"), "false"),
                "E63D-01", "bounded dry run: the planted root is frozen and the four bounds apply: " + root.freezeMessage() + " " +
                               dsc.brief());
        plantUnsealed(gitExe, root.root(), standinBriefs(mutate ? 3 : 2));
        std::optional<JsonValue> res;
        const mgh::RunResult r = root.run(res);
        const std::string outcome = res ? str(res->find("outcome")) : "(none)";
        const bool ok = res && (outcome == "support" || outcome == "null" || outcome == "contrary");
        c.check(ok, "E63D-02", "bounded dry run: an outcome on the stand-in holdout: " + outcome + " " +
                                   (res ? str(res->find("reason")) : "") + " " + tail(r.out, 400) + " " + tail(r.err, 600));
        std::printf("dry run (not of record): outcome %s\n", outcome.c_str());
        if (ok) {
            const JsonValue* grammar = at(*res, "primary.grammar");
            c.check(same(at(*res, "primary.n_units"), "4") && same(at(*res, "primary.n_tuning"), "2") && grammar &&
                        grammar->items.size() == 1 && str(&grammar->items[0]) == "current" &&
                        same(at(*res, "secondary.sources.sealed.n"), "2"),
                    "E63D-03", "bounded dry run: 2 committed + 2 stand-in briefs vs 2 tuning prompts, current grammar: " +
                                   str(at(*res, "primary")) + " " + str(at(*res, "secondary.sources")));
            std::string own;
            for (const char* n : {"result.json", "prompts.json", "derangement.json"}) own += readOr(root.out() / n);
            const std::string everything = own + readOr(root.out() / "attempts.jsonl");
            std::string tmpFwd = work.string(), tmpBack = work.string(), tmpEsc;
            for (char& ch : tmpFwd) ch = ch == '\\' ? '/' : ch;
            for (char& ch : tmpBack) ch = ch == '/' ? '\\' : ch;
            for (const char ch : tmpBack) tmpEsc += ch == '\\' ? std::string("\\\\") : std::string(1, ch);
            c.check(own.find("(missing") == std::string::npos && own.find(kMarker) == std::string::npos &&
                        everything.find(tmpFwd) == std::string::npos && everything.find(tmpBack) == std::string::npos &&
                        everything.find(tmpEsc) == std::string::npos,
                    "E63D-04", "FR-008 briefs by id only in the analysis' files; no absolute path in the evidence");
            JsonValue man;
            try {
                man = mgh::parseJson(mgh::readBytes(root.out() / "manifest.json"));
            } catch (const std::exception&) {
            }
            c.check(str(man.find("mode")) == "dry", "E63D-05", "never of record: mode " + str(man.find("mode")));
        }
    } catch (const std::exception& ex) {
        c.check(false, "E63D-EXC", std::string("exception: ") + ex.what());
    }
    return c.finish();
}
