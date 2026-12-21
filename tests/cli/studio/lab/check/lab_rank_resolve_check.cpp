// MG-2138 (CAP-0512 AC-1): each rank of a saved `studio lab rank` answer resolves to one validated candidate, and a rank
// whose candidate changed is marked stale.
//   lab_rank_resolve_check <repository folder> <work folder>
// In process, offline, on copies of development genre songs.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "studio_core.h"

namespace fs = std::filesystem;
using mg::Json;

namespace {

int g_failures = 0;
void expect(bool ok, const std::string& what) {
    if (ok) return;
    ++g_failures;
    std::printf("FAIL %s\n", what.c_str());
}

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}
void writeFile(const fs::path& p, const std::string& text) { std::ofstream(p, std::ios::binary) << text; }

struct Answer {
    int code = -1;
    Json envelope;
    std::string text;
    std::string error() const { return envelope["error"]["code"].asString(); }
    const Json& result() const { return envelope["result"]; }
};
Answer rank(std::vector<std::string> more) {
    std::vector<std::string> args{"studio", "lab", "rank", "--json"};
    args.insert(args.end(), more.begin(), more.end());
    mg::studio::Host host;
    host.program = "lab_rank_resolve_check";
    std::ostringstream out, err;
    std::istringstream in;
    Answer a;
    a.code = mg::studio::run(args, host, out, err, in, mg::studio::builtinRegistry());
    a.text = out.str();
    if (const auto j = Json::parse(a.text); j.ok()) a.envelope = j.value();
    return a;
}

// Candidate id -> "current" or the reason it is stale; also checks that each row has what its state promises.
std::map<std::string, std::string> states(const Answer& a) {
    std::map<std::string, std::string> out;
    for (const auto& row : a.result()["resolved"].asArray()) {
        const bool current = row["state"].asString() == "current";
        expect(out.emplace(row["id"].asString(), current ? "current" : row["reason"].asString()).second, "one row per candidate");
        expect(row.contains("sha256") == current && row.contains("file") == current, "a song is named for current ranks only");
    }
    return out;
}

int run(const fs::path& repo, const fs::path& work) {
    std::error_code ec;
    fs::remove_all(work, ec);
    const fs::path pool = work / "pool", saved = work / "saved.json";
    fs::create_directories(pool);
    for (const char* genre : {"pop", "rock", "trap", "rnb"})
        fs::copy_file(repo / "tests/fixtures/mgl/genres" / (std::string(genre) + ".mgl"), pool / (std::string(genre) + ".mgl"));
    const std::vector<std::string> base{"--pool", pool.string(), "--ranker", "composite"};
    const auto resolve = [&](const Json& doc, const char* ranker = "composite") {
        writeFile(saved, doc.dump());
        return rank({"--pool", pool.string(), "--ranker", ranker, "--resolve", saved.string()});
    };

    const Answer ranked = rank(base);
    expect(ranked.code == 0 && ranked.result()["ranking"]["order"].size() == 4, "the pool is ranked: " + ranked.text.substr(0, 400));
    if (g_failures > 0) return 1;

    // Unchanged pool: every rank gives one candidate, in the order of the saved ranking, with the hash of its song.
    const Answer same = resolve(ranked.envelope);
    expect(same.code == 0 && same.result()["stale"].asInt(-1) == 0 && same.result()["resolved"].size() == 4, "4 current ranks: " + same.text.substr(0, 400));
    const auto& order = ranked.result()["ranking"]["order"].asArray();
    for (std::size_t i = 0; i < order.size() && i < same.result()["resolved"].size(); ++i) {
        const Json& row = same.result()["resolved"].asArray()[i];
        expect(row["id"] == order[i]["id"] && row["rank"] == order[i]["rank"] && row["file"] == order[i]["id"], "rank " + std::to_string(i) + " gives its candidate");
        for (const auto& m : ranked.result()["pool"]["members"].asArray())
            if (m["id"] == row["id"]) expect(m["sha256"] == row["sha256"], "the song of rank " + std::to_string(i) + " is the ranked one");
    }
    expect(resolve(ranked.result()).code == 0, "the result without its envelope is read too");
    expect(rank(base).text == ranked.text, "the ranking itself is unchanged");

    // One song changed, one removed, one no longer compiles; the fourth stays current.
    writeFile(pool / "pop.mgl", readFile(pool / "pop.mgl") + "\n");
    fs::remove(pool / "rock.mgl");
    writeFile(pool / "trap.mgl", "this is not a plan\n");
    const Answer changed = resolve(ranked.envelope);
    const std::map<std::string, std::string> want{{"pop.mgl", "song_changed"}, {"rock.mgl", "not_in_pool"}, {"trap.mgl", "does_not_compile"}, {"rnb.mgl", "current"}};
    expect(changed.code == 0 && states(changed) == want && changed.result()["stale"].asInt() == 3, "3 stale ranks with their reasons: " + changed.text.substr(0, 900));
    const Answer seeded = rank({"--pool", pool.string(), "--ranker", "composite", "--compile-seed", "7", "--resolve", saved.string()});
    expect(states(seeded)["rnb.mgl"] == "seed_changed", "another compile seed makes the rank stale");

    // Saved answers that cannot be resolved are refused.
    const auto edited = [&](auto&& edit) {
        Json doc = Json::parse(ranked.text).value();
        edit(doc["result"]);
        return resolve(doc);
    };
    const auto refused = [&](const Answer& a, const std::string& what) {
        expect(a.code == 5 && a.error() == "studio.validation.lab.rank_result", what + " is refused: " + a.text.substr(0, 300));
    };
    refused(edited([](Json& r) { r["ranking"]["order"].mutArray()[1]["id"] = r["ranking"]["order"].asArray()[0]["id"]; }), "a candidate with two ranks");
    refused(edited([](Json& r) { r["ranking"]["order"].mutArray()[1]["rank"] = r["ranking"]["order"].asArray()[0]["rank"]; }), "a rank with two candidates");
    refused(edited([](Json& r) { r["ranking"]["order"].mutArray()[0]["id"] = "unknown.mgl"; }), "a rank without a pool entry");
    refused(edited([](Json& r) { r["ranking"] = Json::object(); }), "an answer without a ranking");
    refused(resolve(ranked.envelope, "chebyshev"), "another ranker");
    if (g_failures > 0) return 1;
    std::printf("lab_rank_resolve_check: OK, 4 ranks resolved, 4 stale reasons, 5 answers refused\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(lab_rank_resolve_check, int argc, char** argv) {
    if (argc != 3) {
        std::printf("usage: lab_rank_resolve_check <repository folder> <work folder>\n");
        return 2;
    }
    return run(argv[1], argv[2]);
}
