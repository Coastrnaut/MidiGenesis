// MG-913 core.r7_corpus and core.r7_corpus_taxonomy: the corpus module of mg_core (midigenesis/analysis/corpus.h)
// against the outputs of scripts/experiments/corpus.py, run once on the planted roots of tests/fixtures/r7/corpus by
// the scratch oracle recorded in specs/913-mg-913-studio-corpus-census-and-read/equivalence.md (planted and synthetic
// inputs only; never recorded LLM data, never the sealed holdout).
//   corpus:   C1 the census text of planted/ equals expected/census.txt byte for byte; C2 every record equals the
//             matching line of expected/records.jsonl (same identities, same order); C3 conflict/ and badsource/
//             refuse with corpus.py's messages; C4 the holdout guard refuses a root naming the sealed folder or its
//             backup before any read; H1..H12 holdout-verify on a synthetic stand-in in WORK with a fake GitQuery
//             gives corpus.py's verdicts (expected/holdout.json) plus the not-descending case; A1 the repository
//             sidecars regenerate byte-identically; A2 a planted sidecar edit gives both corpus.py reasons.
//   taxonomy: T1 the taxonomy JSON and markdown of planted/ equal expected/taxonomy.json and taxonomy.md bytes; T2 with
//             --p1 none it equals expected/taxonomy_nop1.json; T3 the canary root refuses naming record and field
//             only (the message holds no canary text).
// Usage: r7_corpus_check corpus <fixtures dir> <repo root> <work dir>
//        r7_corpus_check taxonomy <fixtures dir>
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/analysis/corpus.h"
#include "midigenesis/analysis/py_json.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"

namespace {
using namespace mg;
namespace co = mg::analysis::corpus;
namespace fs = std::filesystem;

int failures = 0;
void fail(const std::string& what) {
    if (failures < 80) std::printf("FAIL %s\n", what.c_str());
    ++failures;
}
#define EXPECT(cond, what) do { if (!(cond)) fail(what); } while (0)

std::string slurp(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream t;
    t << f.rdbuf();
    return t.str();
}
void put(const fs::path& p, const std::string& bytes) {
    fs::create_directories(p.parent_path());
    std::ofstream f(p, std::ios::binary | std::ios::trunc);
    f << bytes;
}
std::string u8(const fs::path& p) { return pathToUtf8(p); }

bool same(const Json& a, const Json& b) {
    if (a.isNumber() && b.isNumber()) return a.asDouble() == b.asDouble() && a.isInt() == b.isInt();
    if (a.type() != b.type()) return false;
    if (a.isArray()) {
        if (a.size() != b.size()) return false;
        for (std::size_t i = 0; i < a.size(); ++i)
            if (!same(a.asArray()[i], b.asArray()[i])) return false;
        return true;
    }
    if (a.isObject()) {
        if (a.size() != b.size()) return false;
        for (const auto& [k, v] : a.asObject())
            if (!b.contains(k) || !same(v, b[k])) return false;
        return true;
    }
    return a == b;
}

// The message corpus.py printed on stderr, without its "<tool>: refused: " prefix and the newline.
std::string oracleMessage(const Json& runs, const char* name) {
    std::string s = runs[name]["stderr"].asString();
    const auto colon = s.find(": refused: ");
    if (colon != std::string::npos) s = s.substr(colon + 11);
    while (!s.empty() && (s.back() == '\n' || s.back() == '\r')) s.pop_back();
    return s;
}

// ---------------------------------------------------------------- census and records
void runCensus(const fs::path& fix) {
    const Json runs = Json::parse(slurp(fix / "expected/oracle_runs.json")).value();
    auto c = co::load(u8(fix / "planted"));
    EXPECT(c.ok(), "C1 planted root loads: " + (c.ok() ? std::string() : c.error().code + " " + c.error().message));
    if (!c.ok()) return;
    const std::string text = co::fileText(co::census(c.value()));
    EXPECT(text == slurp(fix / "expected/census.txt"), "C1 census text equals corpus.py's census.txt byte for byte");
    EXPECT(runs["census"]["stdout"].asString().find("(23 records)") != std::string::npos && c->records.size() == 23, "C1 23 records as corpus.py");
    std::vector<Json> want;
    std::istringstream lines(slurp(fix / "expected/records.jsonl"));
    for (std::string line; std::getline(lines, line);)
        if (!line.empty()) want.push_back(Json::parse(line).value());
    EXPECT(want.size() == c->records.size(), "C2 record count equals records.jsonl");
    for (std::size_t i = 0; i < want.size() && i < c->records.size(); ++i)
        EXPECT(same(c->records[i], want[i]), "C2 record " + want[i]["id"].asString() + " equals corpus.py's (got " + c->records[i].dump() + ")");
    for (const char* name : {"conflict", "badsource"}) {
        auto bad = co::load(u8(fix / name));
        EXPECT(!bad.ok(), std::string("C3 ") + name + " refuses");
        if (bad.ok()) continue;
        EXPECT(bad.error().code == (std::string(name) == "conflict" ? "corpus.conflict" : "corpus.source"), std::string("C3 ") + name + " code " + bad.error().code);
        EXPECT(bad.error().message == oracleMessage(runs, name), std::string("C3 ") + name + " message equals corpus.py's: " + bad.error().message);
    }
    // C4: the names are assembled here, never spelled; nothing at these paths is created or read.
    const std::string sealedName = std::string("out/") + "r6-" + "holdout";
    const std::string backupName = std::string("MidiGenesis-") + "holdout-" + "backup";
    for (const std::string& p : {u8(fix / "planted") + "/" + sealedName, std::string("C:/GIT/") + backupName + "/x", "./" + sealedName + "/briefs"}) {
        auto g = co::holdoutGuard(p);
        EXPECT(!g.ok() && g.error().code == "corpus.holdout_path", "C4 guard refuses a path naming the holdout");
        auto l = co::load(p);
        EXPECT(!l.ok() && l.error().code == "corpus.holdout_path", "C4 load refuses a root naming the holdout before any read");
        auto a = co::checkAttributes(p, co::AttributeInputs{p + "/t.json", p + "/h.json", p + "/r.json"});
        EXPECT(!a.ok() && a.error().code == "corpus.holdout_path", "C4 attributes refuse it");
        auto t = co::taxonomy(p, "", "", "none");
        EXPECT(!t.ok() && t.error().code == "corpus.holdout_path", "C4 taxonomy refuses it");
    }
    EXPECT(co::holdoutGuard(u8(fix / "planted")).ok(), "C4 guard passes the planted root");
}

// ---------------------------------------------------------------- holdout verify on a synthetic stand-in
struct FakeGit : co::GitQuery {
    std::vector<std::string> added;
    std::string status;
    bool ancestor = true;
    int calls = 0;
    Result<std::vector<std::string>> addedCommits(const std::string&) override { ++calls; return added; }
    Result<std::string> statusPorcelain(const std::string&) override { ++calls; return status; }
    Result<bool> isAncestor(const std::string&, const std::string&) override { ++calls; return ancestor; }
};

void runHoldout(const fs::path& fix, const fs::path& work) {
    const Json want = Json::parse(slurp(fix / "expected/holdout.json")).value();
    const fs::path root = work / "holdout-root";
    std::error_code ec;
    fs::remove_all(root, ec);
    const fs::path h = root / "tests/fixtures/r6/holdout";
    const fs::path eb = root / "docs/lab/engineering/rounds/round6/evidence-build.json";
    const std::string hashfile = slurp(fix / "standin/sealed.sha256");
    put(h / "sealed.sha256", hashfile);
    std::vector<std::string> rels;
    for (const auto& e : fs::recursive_directory_iterator(fix / "standin/sealed"))
        if (e.is_regular_file()) rels.push_back(fs::path(e.path().lexically_relative(fix / "standin/sealed").generic_u8string()).string());
    const std::string src(40, 'a'), unsealCommit(40, 'b');
    FakeGit git;
    auto verify = [&](const char* state) {
        auto r = co::holdoutVerify(u8(root), u8(eb), git);
        const Json& w = want[state];
        if (w["rc"].asInt() != 0) {
            const std::string code = w["rc"].asInt() == 3 ? "corpus.io" : "corpus.holdout_record";
            EXPECT(!r.ok() && r.error().code == code, std::string("H ") + state + " refuses with " + code + (r.ok() ? " (got a result)" : " (got " + r.error().code + ")"));
            return;
        }
        EXPECT(r.ok(), std::string("H ") + state + " verifies: " + (r.ok() ? std::string() : r.error().message));
        if (!r.ok()) return;
        for (const char* k : {"outcome", "problems", "files", "set_sha256", "not_estimable"})
            EXPECT(same(r.value()[k], w[k]), std::string("H ") + state + " key " + k + " equals corpus.py's (got " + r.value()[k].dump() + ")");
        EXPECT(r.value()["schema"].asString() == "midigenesis.r6.holdout_check.v1", std::string("H ") + state + " schema");
    };
    verify("sealed");
    put(h / "extra.txt", "x");
    verify("unexpected_sealed");
    fs::remove(h / "extra.txt");
    put(eb, "{\"source_commit\": \"" + src + "\"}\n");
    for (const auto& rel : rels) put(h / rel, slurp(fix / "standin/sealed" / rel));
    const auto lines = hashfile.substr(0, hashfile.rfind("set "));
    const std::string setHash = hashfile.substr(hashfile.rfind("set ") + 4, 64);
    put(h / "unseal.json", "{\"evidence_source_commit\": \"" + src + "\", \"excluded\": [], \"schema\": \"midigenesis.r6.holdout_unseal.v1\", \"set_sha256\": \"" +
                               setHash + "\"}\n");
    git.added = {};
    verify("not_committed");
    git.added = {unsealCommit};
    git.status = "";
    verify("verified");
    {
        auto r = co::holdoutVerify(u8(root), u8(eb), git);
        EXPECT(r.ok() && r.value()["unseal_commit"].asString() == unsealCommit && r.value()["evidence_source_commit"].asString() == src &&
                   r.value()["excluded"].isArray(),
               "H verified carries unseal_commit, evidence_source_commit and excluded");
    }
    git.status = " M tests/fixtures/r6/holdout/unseal.json\n";
    {
        auto r = co::holdoutVerify(u8(root), u8(eb), git);
        EXPECT(r.ok() && r.value()["outcome"].asString() == "unseal_not_committed", "H a modified unseal record is not committed");
    }
    git.status = "";
    git.ancestor = false;
    {
        auto r = co::holdoutVerify(u8(root), u8(eb), git);
        EXPECT(r.ok() && r.value()["outcome"].asString() == "unseal_not_after_freeze" && r.value()["problems"].size() == 1 &&
                   r.value()["problems"].asArray()[0].asString() == "unseal commit bbbbbbbbbb does not descend from aaaaaaaaaa",
               "H an unseal commit that does not descend from the freeze gives corpus.py's problem text");
    }
    git.ancestor = true;
    const std::string song = slurp(h / "songs/song-02.mgl");
    fs::remove(h / "songs/song-02.mgl");
    verify("missing");
    put(h / "songs/song-02.mgl", "changed\n");
    verify("mismatch");
    put(h / "songs/song-02.mgl", song);
    put(h / "extra.txt", "x");
    verify("unexpected_unsealed");
    fs::remove(h / "extra.txt");
    put(eb, "{\"source_commit\": \"" + std::string(40, '0') + "\"}\n");
    verify("not_after_freeze");
    put(eb, "{\"source_commit\": \"" + src + "\"}\n");
    const std::string unseal = slurp(h / "unseal.json");
    put(h / "unseal.json", "{not json");
    verify("malformed_unseal");
    put(h / "unseal.json", unseal);
    std::string crlf;
    for (char ch : hashfile) crlf += ch == '\n' ? std::string("\r\n") : std::string(1, ch);
    put(h / "sealed.sha256", crlf);
    verify("malformed_cr");
    put(h / "sealed.sha256", hashfile.substr(0, hashfile.size() - 70) + "\n");
    verify("malformed_set");
    fs::remove(h / "sealed.sha256");
    verify("unreadable");
    (void)lines;
}

// ---------------------------------------------------------------- attribute sidecars
// MG-1022: the research inputs are given; this test names them at their historical locations under a root.
co::AttributeInputs inputsUnder(const fs::path& root) {
    return {u8(root / "docs/lab/engineering/protocol/prompts/tuning.json"), u8(root / "docs/lab/engineering/protocol/prompts/holdout.json"),
            u8(root / "docs/lab/engineering/protocol/preregistration-v1.json")};
}

void runAttributes(const fs::path& repo, const fs::path& work) {
    auto a = co::checkAttributes(u8(repo), inputsUnder(repo));
    EXPECT(a.ok(), "A1 the repository sidecars regenerate: " + (a.ok() ? std::string() : a.error().message));
    if (a.ok()) {
        EXPECT(a->equal && a->reasons.empty(), "A1 the repository sidecars equal their regeneration and pins");
        EXPECT(a->sidecars.size() == 2 && a->sidecars.asArray()[0]["rows"].asInt() == 30 && a->sidecars.asArray()[1]["rows"].asInt() == 10,
               "A1 30 tuning rows and 10 holdout rows");
    }
    const fs::path root = work / "attributes-root";
    std::error_code ec;
    fs::remove_all(root, ec);
    for (const char* rel : {"docs/lab/engineering/protocol/prompts/tuning.json", "docs/lab/engineering/protocol/prompts/holdout.json",
                            "docs/lab/engineering/protocol/preregistration-v1.json", "scripts/experiments/prompt_attributes.json",
                            "scripts/experiments/holdout_attributes.json", "scripts/experiments/corpus_sources.json"})
        put(root / rel, slurp(repo / rel));
    auto same0 = co::checkAttributes(u8(root), inputsUnder(root));
    EXPECT(same0.ok() && same0->equal, "A2 a copy of the repository files checks equal");
    put(root / "scripts/experiments/prompt_attributes.json", slurp(root / "scripts/experiments/prompt_attributes.json") + " ");
    auto edited = co::checkAttributes(u8(root), inputsUnder(root));
    EXPECT(edited.ok() && !edited->equal && edited->reasons.size() == 2 &&
               edited->reasons[0] == "scripts/experiments/prompt_attributes.json differs from its regeneration by rule r6-attr-1" &&
               edited->reasons[1] == "scripts/experiments/prompt_attributes.json sha256 differs from its pin in corpus_sources.json",
           "A2 a planted sidecar edit gives corpus.py's two reasons");
}

// ---------------------------------------------------------------- taxonomy
void runTaxonomy(const fs::path& fix) {
    const Json runs = Json::parse(slurp(fix / "expected/oracle_runs.json")).value();
    const fs::path p = fix / "planted";
    auto doc = co::taxonomy(u8(p), u8(p / "scripts/experiments/corpus_sources.json"), u8(p / "registry.json"), u8(p / "RESULTS.md"));
    EXPECT(doc.ok(), "T1 the planted taxonomy builds: " + (doc.ok() ? std::string() : doc.error().code + " " + doc.error().message));
    if (doc.ok()) {
        EXPECT(co::fileText(doc.value()) == slurp(fix / "expected/taxonomy.json"), "T1 taxonomy JSON equals corpus.py's bytes");
        EXPECT(co::taxonomyMarkdown(doc.value()) == slurp(fix / "expected/taxonomy.md"), "T1 taxonomy markdown equals corpus.py's bytes");
        EXPECT(doc.value()["records"]["total"].asInt() == 25 && doc.value()["codes"].size() == 3 && doc.value()["unregistered"].size() == 1,
               "T1 25 records, 3 registered codes, 1 unregistered as corpus.py printed");
    }
    auto nop1 = co::taxonomy(u8(p), u8(p / "scripts/experiments/corpus_sources.json"), u8(p / "registry.json"), "none");
    EXPECT(nop1.ok() && co::fileText(nop1.value()) == slurp(fix / "expected/taxonomy_nop1.json"), "T2 --p1 none equals corpus.py's bytes");
    const fs::path c = fix / "canary";
    auto canary = co::taxonomy(u8(c), u8(c / "scripts/experiments/corpus_sources.json"), u8(c / "registry.json"), "none");
    EXPECT(!canary.ok() && canary.error().code == "corpus.unredacted", "T3 the canary root refuses with corpus.unredacted");
    if (!canary.ok()) {
        EXPECT(canary.error().message == oracleMessage(runs, "canary"), "T3 refusal message equals corpus.py's: " + canary.error().message);
        EXPECT(canary.error().message.find(std::string("MG739-CANARY-") + "UNREDACTED") == std::string::npos, "T3 the message holds no canary text");
    }
}

}  // namespace

MG_TEST_MAIN_ARGS(r7_corpus_check, int argc, char** argv) {
    if (argc < 3) {
        std::printf("usage: r7_corpus_check corpus <fixtures> <repo> <work> | taxonomy <fixtures>\n");
        return 2;
    }
    const std::string mode = argv[1];
    const fs::path fix = pathFromUtf8(argv[2]);
    if (mode == "corpus" && argc >= 5) {
        runCensus(fix);
        runHoldout(fix, pathFromUtf8(argv[4]));
        runAttributes(pathFromUtf8(argv[3]), pathFromUtf8(argv[4]));
    } else if (mode == "taxonomy") {
        runTaxonomy(fix);
    } else {
        std::printf("unknown mode %s\n", mode.c_str());
        return 2;
    }
    if (failures) {
        std::printf("r7_corpus_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r7_corpus_check: OK (%s)\n", mode.c_str());
    return 0;
}
