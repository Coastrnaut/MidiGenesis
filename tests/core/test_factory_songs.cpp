// MG-3661: the song records of a factory run folder and its play-first picks (Qt-free helper of the studio panel).
// Planted songs at depths 1..4 (depth 4 ignored), a record in the run folder itself, a non-song record.json, a tampered song, sorted rows, the files the
// events name, and picks read in order with their missing and malformed codes. Synthetic data; no model, no network.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/factory_record.h"
#include "midigenesis/orchestration/factory_songs.h"

using namespace mg;
using namespace mg::factory;
namespace fs = std::filesystem;

namespace {

#define CHECK(x) do { if (!(x)) { std::printf("factory_songs_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

const std::string kHash(64, 'a');
const std::string kHash2(64, 'b');

Json header(const std::string& title) {
    Json h = Json::object();
    h["schema"] = kSongSchema;
    h["run_id"] = "run-songs";
    h["cell"] = 1;
    h["purpose"] = "dev";
    h["mock"] = false;
    h["build"] = JsonObject{{"version", "0.0.0-test"}, {"commit", "0000000"}};
    h["brief"] = JsonObject{{"sha256", kHash}, {"seed", "7"}, {"title", title}};
    h["prompt"] = JsonObject{{"schema", "mg.factory.prompt/1"}, {"sha256", kHash2}};
    h["arm"] = JsonObject{{"label", "cli x funk-chart3@1"}, {"route", "cli"}, {"model", "test-model"}, {"effort", "default"}, {"tools", "none"}};
    h["cli"] = JsonObject{{"version", "0.0.0"}, {"flags", JsonArray{}}, {"argv_sha256", kHash}, {"auth_mode", "subscription"}};
    h["consent"] = "consent-test-1";
    h["created"] = JsonObject{{"utc", "2026-12-17T20:00:00Z"}, {"est", "2026-12-17T15:00:00-05:00"}};
    return h;
}

EventInput ev(const std::string& kind, std::vector<std::string> files = {}) {
    EventInput e;
    e.kind = kind;
    e.authorKind = "tool";
    e.author = "test";
    e.authorVersion = "1";
    e.reason = "test";
    e.files = std::move(files);
    e.utc = "2026-12-17T20:01:00Z";
    return e;
}

void put(const fs::path& p, const std::string& text) {
    fs::create_directories(p.parent_path());
    std::ofstream(p, std::ios::binary) << text;
}

// state "" = planned (header only); else send, result with reply.txt, then a state event.
void song(const fs::path& d, const std::string& title, const std::string& state, bool several = false) {
    fs::create_directories(d);
    writeHeader(d.string(), header(title));
    if (state.empty()) return;
    auto s = ev("send");
    s.data = JsonObject{{"attempt", "first"}, {"user_sha256", kHash}, {"system_sha256", kHash2}};
    appendEvent(d.string(), s);
    const std::string reply = "BEGIN CHART\nEND CHART\n";
    put(d / "reply.txt", reply);
    auto r = ev("result", {"reply.txt"});
    r.data = JsonObject{{"outcome", "ok"}, {"reply_sha256", sha256Hex(reply)}};
    if (several) r.data["joined_reply"] = true;
    appendEvent(d.string(), r);
    auto z = ev("state");
    z.data = JsonObject{{"value", state}, {"reasons", state == "held" ? JsonArray{Json("length 80 s")} : JsonArray{}}};
    appendEvent(d.string(), z);
}

int run() {
    const fs::path root = fs::current_path() / "factory_songs_check";
    fs::remove_all(root);
    fs::create_directories(root);

    CHECK(listSongs((root / "missing").string()).empty());
    CHECK(listSongs(root.string()).empty());

    song(root / "cells" / "002", "Second", "held");
    song(root / "cells" / "001", "First", "delivered");
    song(root / "a" / "b" / "c", "Deep", "");
    song(root / "x" / "y" / "z" / "w", "Too deep", "delivered");  // depth 4: ignored
    put(root / "other" / "record.json", "{\"schema\":\"mg.factory.cell/1\"}");  // not a song record
    put(root / "broken" / "record.json", "not json");
    song(root / "tampered", "Tampered", "delivered");
    put(root / "tampered" / "reply.txt", "changed\n");

    const auto rows = listSongs(root.string());
    for (const auto& r : rows)
        for (const auto& p : r.problems) std::printf("factory_songs_check: %s %s %s %s\n", r.rel.c_str(), r.state.c_str(), p.code.c_str(), p.detail.c_str());
    CHECK(rows.size() == 4);
    CHECK(rows[0].rel == "a/b/c" && rows[0].state == "planned" && rows[0].title == "Deep" && rows[0].problems.empty());
    CHECK(rows[1].rel == "cells/001" && rows[1].state == "delivered" && rows[1].title == "First" && rows[1].events == 3);
    CHECK(rows[1].files == std::vector<std::string>{"reply.txt"});
    CHECK(rows[2].rel == "cells/002" && rows[2].state == "held");
    CHECK(rows[3].rel == "tampered" && !rows[3].problems.empty());

    // A record in the run folder itself is listed as ".".
    const fs::path solo = root / "solo";
    song(solo, "Solo", "delivered");
    const auto one = listSongs(solo.string());
    CHECK(one.size() == 1 && one[0].rel == ".");

    // MG-3912 T021: a song from several replies has its mark in the list, the others have none.
    const fs::path mixed = root / "mixed";
    song(mixed / "1", "One reply", "delivered");
    song(mixed / "2", "Two replies", "delivered", true);
    const auto marked = listSongs(mixed.string());
    CHECK(marked.size() == 2 && !marked[0].severalReplies && marked[1].severalReplies && marked[1].problems.empty());

    // Picks.
    auto none = readPicks(root.string());
    CHECK(!none && none.error().code == "factory.picks_missing");
    put(root / "picks.json", "{\"schema\":\"other/1\",\"picks\":[]}");
    auto bad = readPicks(root.string());
    CHECK(!bad && bad.error().code == "factory.picks_schema");
    put(root / "0 Play first" / "picks.json",
        "{\"schema\":\"mg.factory.picks/1\",\"picks\":[{\"order\":2,\"cell\":7,\"file\":\"02 - song 0007 - B.mid\",\"sha256\":\"" + kHash +
            "\"},{\"order\":1,\"cell\":3,\"file\":\"01 - song 0003 - A.mid\",\"sha256\":\"" + kHash2 + "\"}]}");
    auto picks = readPicks(root.string());
    CHECK(picks && picks.value().size() == 2);
    CHECK(picks.value()[0].order == 1 && picks.value()[0].cell == 3 && picks.value()[0].file == "01 - song 0003 - A.mid");
    CHECK(picks.value()[1].cell == 7 && picks.value()[1].sha256 == kHash);

    fs::remove_all(root);
    std::printf("factory_songs_check: OK\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN(factory_songs_check) { return run(); }
