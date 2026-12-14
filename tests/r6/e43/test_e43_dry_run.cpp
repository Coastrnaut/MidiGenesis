// MG-976 (Round 7 HD) research.r6_e43_dry_run: the bounded dry run of the real E43 entry that test_e43.py ran after its
// simulated cases (bounded_dry_run, old lines 202-240; assertion map specs/976-.../evidence/test_e43.assertion-map.md,
// rows E43D-*). A planted root (tests/harness/entry_root.h) holds the real E43 entry, its recorded frozen hash, the
// MG-717 level-set manifest and frozen hash, two plan item 004 main songs and the planted test overrides (constructs repetition
// and density, two songs, one seed, 200 resamples); its holdout folder is a synthetic stand-in (two development songs
// renamed song-01/song-02) unsealed in the MG-776 layout as tests/r6/holdout/standin.py plant_unsealed does it: a git
// repository with the rendered sealed.sha256, an evidence-build record naming the first commit, the copied files and an
// unseal record committed after it. The repository's runner runs it in dry mode with the slot's binaries (T4).
// Registered only where midigenesis_ws exists (the Qt-free core build has no studio CLI). Never the real holdout, never
// of record.
//   mg_core_tests r6_e43_dry_run --repo DIR --python EXE --dev-bin DIR --git EXE --work DIR [--mutate e43_dry_run-inv-1]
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

std::string tail(const std::string& s, std::size_t n) { return s.substr(s.size() > n ? s.size() - n : 0); }

}  // namespace

MG_TEST_MAIN_ARGS(r6_e43_dry_run, int argc, char** argv) {
    EntryRoot::Tools t{option(argc, argv, "--python"), option(argc, argv, "--repo"), option(argc, argv, "--dev-bin")};
    const fs::path work = option(argc, argv, "--work");
    const std::string gitExe = option(argc, argv, "--git");
    if (t.python.empty() || t.repo.empty() || t.devBin.empty() || work.empty() || gitExe.empty()) {
        std::fprintf(stderr, "usage: r6_e43_dry_run --repo DIR --python EXE --dev-bin DIR --git EXE --work DIR\n");
        return 2;
    }
    // Mutation run: `--mutate e43_dry_run-inv-1` bounds MAX_SONGS to 1 (the old test's mutated MAX_SONGS bound), so one
    // holdout song is analysed and the two-song check (E43D-03) fails as the old side does.
    const bool mutate = option(argc, argv, "--mutate") == "e43_dry_run-inv-1";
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
        std::string marker;  // the stand-in song's longest line (old: max(splitlines, key=len))
        {
            const std::string& s = standin["songs/song-01.mgl"];
            std::size_t p = 0;
            while (p <= s.size()) {
                std::size_t nl = s.find('\n', p);
                if (nl == std::string::npos) nl = s.size();
                std::string line = s.substr(p, nl - p);
                if (!line.empty() && line.back() == '\r') line.pop_back();
                if (line.size() > marker.size()) marker = line;
                p = nl + 1;
            }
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
        c.check(root.frozen() && dsc.code() == 0 && same(at(dsc.doc, "result.constants.MAX_SONGS.value"), mutate ? "1" : "2") &&
                    same(at(dsc.doc, "result.constants.SEEDS.value"), "[20261203]") &&
                    same(at(dsc.doc, "result.constants.RESAMPLES.value"), "200") &&
                    same(at(dsc.doc, "result.constants.CONSTRUCTS.value"), "[\"repetition\",\"density\"]"),
                "E43D-01", "bounded dry run: the planted root is frozen and the four bounds apply: " + root.freezeMessage() + " " +
                               dsc.brief());
        plantUnsealed(gitExe, root.root(), standin);
        std::optional<JsonValue> res;
        const mgh::RunResult r = root.run(res);
        const std::string outcome = res ? str(res->find("outcome")) : "(none)";
        const bool ok = res && (outcome == "support" || outcome == "null" || outcome == "contrary");
        c.check(ok, "E43D-02", "bounded dry run: an outcome on the stand-in holdout: " + outcome + " " +
                                   (res ? str(res->find("reason")) : "") + " " + tail(r.out, 400) + " " + tail(r.err, 600));
        std::printf("dry run (not of record): outcome %s\n", outcome.c_str());
        if (ok) {
            c.check(same(at(*res, "primary.n_units"), "2") &&
                        str(at(*res, "secondary.strata.M.status")) == "not_estimable: level_set_mismatch",
                    "E43D-03", "bounded dry run: two holdout songs; one seed cannot reproduce the 3-seed frozen M set: " +
                                   str(at(*res, "secondary.strata")) + " " + str(at(*res, "secondary.level_set")));
            JsonValue rows;
            try {
                rows = mgh::parseJson(mgh::readBytes(root.out() / "metrics.json"));
            } catch (const std::exception&) {
            }
            bool perMetric = false;
            for (const auto& x : rows.items)
                perMetric = perMetric || (str(x.find("construct")) == "repetition" && x.find("control") &&
                                          x.find("control")->kind == JsonValue::Kind::Bool && !x.find("control")->boolean);
            c.check(perMetric, "E43D-04", "bounded dry run: per-metric rows from the real command");
            std::string texts;
            for (const char* n : {"result.json", "songs.json", "metrics.json", "attempts.jsonl"}) {
                try {
                    texts += mgh::readBytes(root.out() / n);
                } catch (const std::exception&) {
                }
            }
            std::string tmpFwd = work.string(), tmpBack = work.string(), tmpEsc;
            for (char& ch : tmpFwd) ch = ch == '\\' ? '/' : ch;
            for (char& ch : tmpBack) ch = ch == '/' ? '\\' : ch;
            for (const char ch : tmpBack) tmpEsc += ch == '\\' ? std::string("\\\\") : std::string(1, ch);
            c.check(!marker.empty() && texts.find(marker) == std::string::npos && texts.find(tmpFwd) == std::string::npos &&
                        texts.find(tmpBack) == std::string::npos && texts.find(tmpEsc) == std::string::npos,
                    "E43D-05", "FR-009 no holdout content and no absolute path in the evidence");
            JsonValue man;
            try {
                man = mgh::parseJson(mgh::readBytes(root.out() / "manifest.json"));
            } catch (const std::exception&) {
            }
            c.check(str(man.find("mode")) == "dry", "E43D-06", "never of record: mode " + str(man.find("mode")));
            c.check(!fs::exists(root.out() / "raw.json") && !man.find("raw_tables"), "E43D-07",
                    "chore C20: the dry run writes no raw.json and lists no raw_tables");
        }
    } catch (const std::exception& ex) {
        c.check(false, "E43D-EXC", std::string("exception: ") + ex.what());
    }
    return c.finish();
}
