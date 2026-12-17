// MG-3664: listen-first picks on a planted 30-song dev run plus a held, a failed, a tampered and a MIDI-less song.
// Pins the farthest-point/1 order, the file names, the READ ME sentences and the playlist; a second pick moves the
// first set into "earlier picks/1" with equal bytes and deletes nothing; refusals for the count, MidiGenesis-out and
// an empty run. Synthetic data in a scratch folder; no model, no network.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/factory_picks.h"
#include "midigenesis/orchestration/factory_record.h"

using namespace mg;
using namespace mg::factory;
namespace fs = std::filesystem;

namespace {

#define CHECK(x) do { if (!(x)) { std::printf("factory_picks_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

const std::string kHash(64, 'a');
const char* const kFamily[] = {"funk", "soul", "metal"};
const char* const kScale[] = {"dorian", "minor", "major", "mixolydian"};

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

std::string readText(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

std::size_t fileCount(const fs::path& root) {
    std::size_t n = 0;
    for (const auto& e : fs::recursive_directory_iterator(root))
        if (e.is_regular_file()) ++n;
    return n;
}

// kind: delivered | held | failed | tampered | nomidi
void song(const fs::path& run, int cell, const std::string& kind, const std::string& title) {
    char name[32];
    std::snprintf(name, sizeof name, "song-%04d", cell);
    const fs::path d = run / name;
    Json h = Json::object();
    h["schema"] = kSongSchema;
    h["run_id"] = "run-picks";
    h["cell"] = cell;
    h["purpose"] = "dev";
    h["mock"] = false;
    h["build"] = JsonObject{{"version", "0.0.0-test"}, {"commit", "0000000"}};
    h["brief"] = JsonObject{{"sha256", kHash}, {"seed", std::to_string(cell)}, {"title", title}, {"family", kFamily[cell % 3]}};
    h["prompt"] = JsonObject{{"schema", "mg.factory.prompt/1"}, {"sha256", kHash}};
    h["arm"] = JsonObject{{"label", "cli x funk-chart3@1"}, {"route", "cli"}, {"model", "test-model"}, {"effort", "default"}, {"tools", "none"}};
    h["cli"] = JsonObject{{"version", "0.0.0"}, {"flags", JsonArray{}}, {"argv_sha256", kHash}, {"auth_mode", "subscription"}};
    h["consent"] = "consent-test-1";
    h["created"] = JsonObject{{"utc", "2026-12-17T20:00:00Z"}, {"est", "2026-12-17T15:00:00-05:00"}};
    writeHeader(d.string(), h);
    auto s = ev("send");
    s.data = JsonObject{{"attempt", "first"}, {"user_sha256", kHash}, {"system_sha256", kHash}};
    appendEvent(d.string(), s);
    if (kind == "failed") {
        auto f = ev("result");
        f.data = JsonObject{{"outcome", "failed"}};
        appendEvent(d.string(), f);
        return;
    }
    put(d / "reply.txt", "BEGIN CHART\nEND CHART\n");
    auto r = ev("result", {"reply.txt"});
    r.data = JsonObject{{"outcome", "ok"}, {"reply_sha256", sha256Hex(std::string("BEGIN CHART\nEND CHART\n"))}};
    appendEvent(d.string(), r);
    if (kind != "nomidi") {
        put(d / "song.mid", "MThd planted " + std::to_string(cell));
        auto m = ev("step", {"song.mid"});
        m.data = JsonObject{{"name", "midi"}, {"input_sha256", kHash}, {"output_sha256", kHash}};
        appendEvent(d.string(), m);
    }
    auto st = ev("step");
    Json facts = Json::object();
    facts["bpm"] = 80 + (cell * 7) % 60;
    facts["metre"] = cell % 5 == 0 ? "3/4" : "4/4";
    facts["scale"] = kScale[(cell / 2) % 4];
    facts["feel"] = cell % 2 ? "swing 56" : "straight";
    st.data = JsonObject{{"name", "scores"}, {"input_sha256", kHash}, {"output_sha256", kHash}, {"facts", facts}};
    appendEvent(d.string(), st);
    auto z = ev("state");
    z.data = JsonObject{{"value", kind == "held" ? "held" : "delivered"}, {"reasons", JsonArray{}}};
    appendEvent(d.string(), z);
    if (kind == "tampered") put(d / "song.mid", "changed after the record");
}

std::string code(const Result<Json>& r) { return r ? std::string("ok") : r.error().code; }

int run() {
    const fs::path root = fs::current_path() / "factory_picks_scratch";
    fs::remove_all(root);
    const fs::path runDir = root / "run";
    for (int c = 1; c <= 30; ++c) song(runDir, c, "delivered", c == 30 ? "Night/Drive: Ünïcode" : "Groove " + std::to_string(c));
    song(runDir, 31, "held", "Held");
    song(runDir, 32, "failed", "Failed");
    song(runDir, 33, "tampered", "Tampered");
    song(runDir, 34, "nomidi", "No Midi");

    // Refusals come before anything is read or written.
    CHECK(code(pickPlayFirst(runDir.string(), 0)) == "factory.pick_count");
    CHECK(code(pickPlayFirst(runDir.string(), 201)) == "factory.pick_count");
    CHECK(code(pickPlayFirst((root / "MidiGenesis-out" / "run").string(), 5)) == "factory.pick_out_repo");
    CHECK(!fs::exists(root / "MidiGenesis-out"));
    song(root / "held-only", 1, "held", "Held");
    CHECK(code(pickPlayFirst((root / "held-only").string(), 5)) == "factory.pick_empty");
    CHECK(!fs::exists(root / "held-only" / kPlayFirstDir));

    // SC-001: the pinned farthest-point/1 order.
    const auto first = pickPlayFirst(runDir.string(), 5);
    CHECK(first.ok());
    const Json& doc = first.value();
    CHECK(doc["schema"].asString() == "mg.factory.picks/1" && doc["rule"].asString() == "farthest-point/1");
    CHECK(doc["picked"].asInt() == 5 && doc["candidates"].size() == 30);
    const int pinned[] = {1, 30, 2, 5, 24};
    for (int i = 0; i < 5; ++i) CHECK(doc["picks"].asArray()[i]["cell"].asInt() == pinned[i]);
    const fs::path out = runDir / kPlayFirstDir;
    CHECK(fs::exists(out / "01 - song 0001 - Groove 1.mid"));
    CHECK(doc["picks"].asArray()[1]["file"].asString() == "02 - song 0030 - Night_Drive_ __n__code.mid");
    CHECK(fs::exists(out / "02 - song 0030 - Night_Drive_ __n__code.mid"));
    CHECK(readText(out / "01 - song 0001 - Groove 1.mid") == "MThd planted 1");

    // SC-003: every planted bad song is skipped with its reason.
    std::string skips;
    for (const auto& s : doc["skipped"].asArray()) skips += s["dir"].asString() + "=" + s["reason"].asString() + ";";
    if (skips != "song-0031=state;song-0032=state;song-0033=record;song-0034=midi;") std::printf("skips: %s\n", skips.c_str());
    CHECK(skips == "song-0031=state;song-0032=state;song-0033=record;song-0034=midi;");

    // SC-004 and the playlist.
    const std::string readme = readText(out / "READ ME.txt");
    CHECK(readme.find("These songs were picked because they differ most from each other.") == 0);
    CHECK(readme.find("Nobody has listened to them yet.") != std::string::npos);
    CHECK(readme.find("The numbers below are guards recorded by the checks, not quality judgements.") != std::string::npos);
    CHECK(readme.find("01 song 0001 Groove 1: tempo 87, metre 4/4, family soul, scale dorian, feel swing 56") != std::string::npos);
    const std::string m3u = readText(out / "0 Play first.m3u8");
    CHECK(m3u.rfind("#EXTM3U\n01 - song 0001 - Groove 1.mid\n", 0) == 0);
    const std::string picksJson = readText(out / "picks.json");

    // SC-002: a second pick moves the first set aside, gives equal bytes and deletes nothing.
    const auto before = fileCount(runDir);
    CHECK(pickPlayFirst(runDir.string(), 5).ok());
    CHECK(readText(out / "earlier picks" / "1" / "picks.json") == picksJson);
    CHECK(readText(out / "picks.json") == picksJson);
    CHECK(fs::exists(out / "earlier picks" / "1" / "01 - song 0001 - Groove 1.mid"));
    CHECK(fileCount(runDir) == before + 8);
    CHECK(pickPlayFirst(runDir.string(), 2).ok());
    CHECK(fs::exists(out / "earlier picks" / "2" / "05 - song 0024 - Groove 24.mid"));
    CHECK(!fs::exists(out / "05 - song 0024 - Groove 24.mid"));

    // N larger than the eligible count picks them all.
    CHECK(pickPlayFirst(runDir.string(), 200).value()["picked"].asInt() == 30);

    // The file-name form of titles.
    CHECK(pickFileTitle("") == "untitled");
    CHECK(pickFileTitle("A-b_c 9") == "A-b_c 9");
    CHECK(pickFileTitle("x:y") == "x_y");
    CHECK(pickFileTitle(std::string(80, 'z')).size() == 60);

    fs::remove_all(root);
    std::printf("factory_picks_check: OK\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN(factory_picks_check) { return run(); }
