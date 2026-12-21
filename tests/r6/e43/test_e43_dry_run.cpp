// research.r6_e43_dry_run: the runner refuses the sealed entry E43, even with an unsealed stand-in holdout.
// NO TEST RUNS E43 OR E63 END TO END ANY MORE. Both entries are sealed in mg_evidence itself (MG-2084 amendment 001), so
// this test expects the refusal and no outcome (research ruling, 2026-12-21). If the owner ever unseals an entry, the
// full bounded dry runs of both entries must be restored and must pass before any registered run. They are in Git at
// 33cdfd01a0: tests/r6/e43/test_e43_dry_run.cpp, tests/r6/e63/test_e63_dry_run.cpp and the S part of
// tests/r6/e63/test_e63_entry.py.
//
// A planted root (tests/harness/entry_root.h) holds the real E43 entry, its recorded frozen hash, the committed sealed
// list, the MG-717 level-set manifest and frozen hash, two plan item 004 main songs and the planted test overrides
// (constructs repetition and density, two songs, one seed, 200 resamples). Its holdout folder is a synthetic stand-in (two
// development songs renamed song-01/song-02) unsealed in the MG-776 layout: a git repository with the rendered
// sealed.sha256, an evidence-build record naming the first commit, the copied files and an unseal record committed after
// it. The checks: the root is frozen and the four bounds apply; the repository's runner answers exit 7,
// evidence.refused.sealed, and writes no output folder; an entry that is not sealed passes the guard in the same root.
// Registered only where midigenesis_ws exists (the Qt-free core build has no studio CLI). Never the real holdout.
//   mg_core_tests r6_e43_dry_run --repo DIR --python EXE --dev-bin DIR --git EXE --work DIR [--mutate NAME]
// Both mutations must make the test fail: e43_dry_run-inv-1 plants MAX_SONGS 1 instead of 2 (E43D-01), and
// e43_dry_run-inv-2 runs an entry that is not sealed where the refusal is expected (E43D-S2).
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

}  // namespace

MG_TEST_MAIN_ARGS(r6_e43_dry_run, int argc, char** argv) {
    EntryRoot::Tools t{option(argc, argv, "--python"), option(argc, argv, "--repo"), option(argc, argv, "--dev-bin")};
    const fs::path work = option(argc, argv, "--work");
    const std::string gitExe = option(argc, argv, "--git");
    if (t.python.empty() || t.repo.empty() || t.devBin.empty() || work.empty() || gitExe.empty()) {
        std::fprintf(stderr, "usage: r6_e43_dry_run --repo DIR --python EXE --dev-bin DIR --git EXE --work DIR\n");
        return 2;
    }
    const bool mutate = option(argc, argv, "--mutate") == "e43_dry_run-inv-1";
    const bool letThrough = option(argc, argv, "--mutate") == "e43_dry_run-inv-2";
    mgh::Report c("r6_e43_dry_run");
    try {
        // Old line 208: the old test bounded the planted analysis copy by four line edits (CONSTRUCTS, MAX_SONGS, SEEDS,
        // RESAMPLES); the step list takes the same four bounds from the planted test overrides.
        const std::string ov = std::string("{\"CONSTRUCTS\":[\"repetition\",\"density\"],\"MAX_SONGS\":") + (mutate ? "1" : "2") +
                               ",\"SEEDS\":[20261203],\"RESAMPLES\":200}";
        const fs::path main = t.repo / "tests/fixtures/r6/main/songs";
        std::map<std::string, std::string> standin;
        for (int i = 1; i <= 2; ++i) {
            char from[32], to[32];
            std::snprintf(from, sizeof from, "main-%02d.mgl", i + 2);
            std::snprintf(to, sizeof to, "songs/song-%02d.mgl", i);
            standin[to] = mgh::readBytes(main / from);
        }
        EntryRoot root(t, work / "e43", "E43",
                       {{"scripts/experiments/e43/test-overrides.json", ov},
                        {"scripts/experiments/validated_methods.json", EntryRoot::kCopy},
                        {"tests/r6/metamorphic/levels/manifest.json", EntryRoot::kCopy},
                        {"tests/r6/metamorphic/levels/frozen.json", EntryRoot::kCopy},
                        {"tests/fixtures/r6/main/songs/main-01.mgl", EntryRoot::kCopy},
                        {"tests/fixtures/r6/main/songs/main-02.mgl", EntryRoot::kCopy}},
                       true);
        const Evidence dsc = runEvidence(exe(t.devBin, "mg_evidence"), {"entry", "describe", "--entry", "E43", "--test-overrides",
                                                                    (root.root() / "scripts/experiments/e43/test-overrides.json").string()});
        c.check(root.frozen() && dsc.code() == 0 && same(at(dsc.doc, "result.constants.MAX_SONGS.value"), "2") &&
                    same(at(dsc.doc, "result.constants.SEEDS.value"), "[20261203]") &&
                    same(at(dsc.doc, "result.constants.RESAMPLES.value"), "200") &&
                    same(at(dsc.doc, "result.constants.CONSTRUCTS.value"), "[\"repetition\",\"density\"]"),
                "E43D-01", "bounded dry run: the planted root is frozen and the four bounds apply: " + root.freezeMessage() + " " +
                               dsc.brief());
        plantUnsealed(gitExe, root.root(), standin);
        // Neither the unsealed stand-in nor the runner lets the entry through: the exact refusal, and nothing written.
        const Evidence r = root.answer(letThrough ? "E01" : "E43");
        c.check(root.holdsCommittedSealedList(), "E43D-S1", "the planted root holds the committed sealed list");
        c.check(EntryRoot::refusedAsSealed(r), "E43D-S2", "refused with exit 7 and evidence.refused.sealed: " + r.brief());
        c.check(!fs::exists(root.out()) && !fs::exists(root.root() / "out"), "E43D-S3",
                "nothing written: no E-43 output folder and no out folder");
        // Control: E01 is not sealed. In the same root it passes the guard and stops at the next step (this root holds no
        // E01 entry), so the refusal above comes from the seal and the check above fails for an entry that gets through.
        const Evidence allowed = root.answer("E01");
        c.check(!EntryRoot::refusedAsSealed(allowed) && allowed.code() == 2 && allowed.errorCode() == "evidence.usage.entry",
                "E43D-S4", "an entry that is not sealed passes the guard in the same root: " + allowed.brief());
    } catch (const std::exception& ex) {
        c.check(false, "E43D-EXC", std::string("exception: ") + ex.what());
    }
    return c.finish();
}
