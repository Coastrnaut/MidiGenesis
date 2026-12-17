// MG-3663: per-song listening notes from the MG-3659 record. A pinned delivered song, byte-stable rewrites, a song
// without measured facts, a person's listen event (and the refused tool, agent, empty, long, file and secret ones), a
// held song with an override, a tampered record, an unfinished song, missing and hand-edited notes, and the quality
// phrases (refused in tool text, kept in a person's words). Synthetic data in a scratch folder; no model, no network.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/factory_notes.h"
#include "midigenesis/orchestration/factory_record.h"

using namespace mg;
using namespace mg::factory;
namespace fs = std::filesystem;

namespace {

#define CHECK(x) do { if (!(x)) { std::printf("factory_notes_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

const std::string kHash(64, 'a');
const std::string kHash2(64, 'b');

Json header() {
    Json h = Json::object();
    h["schema"] = kSongSchema;
    h["run_id"] = "run-notes";
    h["cell"] = 3;
    h["purpose"] = "dev";
    h["mock"] = false;
    h["build"] = JsonObject{{"version", "0.0.0-test"}, {"commit", "0000000"}};
    h["brief"] = JsonObject{{"sha256", kHash}, {"seed", "7"}, {"title", "Test Groove"}};
    h["prompt"] = JsonObject{{"schema", "mg.factory.prompt/1"}, {"sha256", kHash2},
                             {"variant", Json(JsonObject{{"id", "v2"}, {"sha256", kHash}, {"rule", "mod 4"}})}};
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

std::string readText(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

Json scoresData(const std::string& remark) {
    Json d = Json::object();
    d["name"] = "scores";
    d["input_sha256"] = kHash;
    d["output_sha256"] = kHash2;
    d["facts"] = JsonObject{{"bars", 64}, {"seconds", 125}, {"bpm", 112}, {"metre", "4/4"}, {"feel", "swing 56"}, {"lanes_used", 9}, {"lanes_total", 27}};
    d["listen_for"] = JsonArray{Json(JsonObject{{"what", "the stop"}, {"where", "bar 33"}})};
    d["remarks"] = JsonArray{Json(remark)};
    d["likeness"] = JsonArray{Json("no likeness remark")};
    d["readback"] = JsonArray{Json("tempo 112 asked, 112 written")};
    return d;
}

// header, send, ok result, chart step, optional scores step, then a state event (delivered or held)
fs::path song(const fs::path& root, const std::string& name, bool scores, const std::string& state,
              const std::string& remark = "bar 12 repeats bar 11") {
    const fs::path d = root / name;
    fs::remove_all(d);
    writeHeader(d.string(), header());
    auto s = ev("send");
    s.data = JsonObject{{"attempt", "first"}, {"user_sha256", kHash}, {"system_sha256", kHash2}};
    appendEvent(d.string(), s);
    put(d / "reply.txt", "BEGIN CHART\nEND CHART\n");
    auto r = ev("result", {"reply.txt"});
    r.data = JsonObject{{"outcome", "ok"}, {"reply_sha256", sha256Hex(std::string("BEGIN CHART\nEND CHART\n"))}};
    appendEvent(d.string(), r);
    if (scores) {
        auto st = ev("step");
        st.data = scoresData(remark);
        appendEvent(d.string(), st);
    }
    if (state == "held") {
        auto o = ev("override");
        o.authorKind = "person";
        o.author = "Ann";
        o.reason = "short on purpose";
        o.utc = "2026-12-17T21:00:00Z";
        o.data = JsonObject{{"rule", "length"}};
        appendEvent(d.string(), o);
    }
    if (!state.empty()) {
        auto z = ev("state");
        z.data = JsonObject{{"value", state}, {"reasons", state == "held" ? JsonArray{Json("length 80 s"), Json("two holes")} : JsonArray{}}};
        appendEvent(d.string(), z);
    }
    return d;
}

EventInput listen(const std::string& text) {
    EventInput e = ev("listen");
    e.authorKind = "person";
    e.author = "Ann";
    e.authorVersion.clear();
    e.reason = "listened";
    e.utc = "2026-12-17T21:30:00Z";
    e.data = JsonObject{{"text", text}, {"where", "bar 33"}};
    return e;
}

std::string code(const Result<std::string>& r) { return r ? std::string("ok") : r.error().code; }
std::string code(const Status& s) { return s ? std::string("ok") : s.error().code; }

int run() {
    const fs::path root = fs::current_path() / "factory_notes_scratch";
    fs::remove_all(root);

    // US1: the pinned delivered song
    const auto a = song(root, "a", true, "delivered");
    const auto head = checkRecord(a.string()).head;
    const std::string expected =
        "Song 3 of run run-notes: Test Groove\n"
        "Made by: cli x funk-chart3@1 (cli, model test-model, effort default) on 2026-12-17\n"
        "Purpose: dev\n"
        "Listening: not listened to yet.\n"
        "Facts (measured; guards, not quality): 64 bars, length 2:05, tempo 112 bpm, metre 4/4, feel swing 56, lanes used 9 of 27.\n"
        "Listen for:\n  - the stop: bar 33\n"
        "Twist: v2 (rule mod 4)\n"
        "Check remarks:\n  - bar 12 repeats bar 11\n"
        "Likeness remarks:\n  - no likeness remark\n"
        "Read-back of the brief:\n  - tempo 112 asked, 112 written\n"
        "Record head: " + head + "\n";
    const auto r1 = renderNotes(a.string());
    if (!r1) std::printf("%s\n", r1.error().message.c_str());
    CHECK(r1 && r1.value() == expected);
    CHECK(code(checkNotes(a.string())) == "factory.notes_missing");
    const auto w1 = writeNotes(a.string()), w2 = writeNotes(a.string());
    CHECK(w1 && w2 && w1.value() == w2.value() && w1.value() == sha256Hex(expected));
    CHECK(readText(a / kNotesFile) == expected && code(checkNotes(a.string())) == "ok");
    CHECK(checkRecord(a.string()).problems.empty());  // notes.txt is derived; the record stays clean

    // no measured facts yet
    const auto b = song(root, "b", false, "delivered");
    const auto rb = renderNotes(b.string());
    CHECK(rb && rb.value().find("Facts: none recorded yet.\n") != std::string::npos && rb.value().find("Listen for:") == std::string::npos &&
          rb.value().find("Check remarks:") == std::string::npos);

    // US2: a person's listening is an event; others are refused
    CHECK(appendEvent(a.string(), listen("great hook, bass a bit loud")));
    CHECK(code(checkNotes(a.string())) == "factory.notes_stale");
    const auto r2 = renderNotes(a.string());
    CHECK(r2 && r2.value().find("not listened to yet") == std::string::npos &&
          r2.value().find("Listening notes:\n  - 2026-12-17 16:30 EST Ann: great hook, bass a bit loud (at bar 33)\n") != std::string::npos);
    CHECK(writeNotes(a.string()) && code(checkNotes(a.string())) == "ok");
    auto bad = listen("x");
    bad.authorKind = "tool";
    bad.authorVersion = "1";
    auto refused = [&](EventInput e, const std::string& want) {
        const auto r = appendEvent(b.string(), e);
        std::printf("factory_notes_check: listen refused -> %s\n", r ? "appended" : r.error().code.c_str());
        return !r && r.error().code == want;
    };
    CHECK(refused(bad, "factory.record_schema"));
    bad = listen("x");
    bad.authorKind = "agent";
    bad.session = "s1";
    CHECK(refused(bad, "factory.record_schema"));
    CHECK(refused(listen(""), "factory.record_schema"));
    CHECK(refused(listen(std::string(2001, 'x')), "factory.record_schema"));
    bad = listen("x");
    bad.data["where"] = std::string(201, 'w');
    CHECK(refused(bad, "factory.record_schema"));
    put(b / "take.wav.txt", "x");
    bad = listen("x");
    bad.files = {"take.wav.txt"};
    CHECK(refused(bad, "factory.record_schema"));
    fs::remove(b / "take.wav.txt");
    CHECK(refused(listen("my key is sk-ant-abc"), "factory.record_secret"));
    CHECK(checkRecord(b.string()).problems.empty());

    // US3: held, tampered, unfinished, hand edit
    const auto h = song(root, "h", true, "held");
    const auto rh = renderNotes(h.string());
    CHECK(rh && rh.value().rfind("HELD BACK: length 80 s; two holes\nSong 3 of run run-notes", 0) == 0 &&
          rh.value().find("Overrides:\n  - length: short on purpose (Ann, 2026-12-17 16:00 EST)\n") != std::string::npos);
    put(h / "reply.txt", "BEGIN CHART\nchanged\nEND CHART\n");
    CHECK(code(renderNotes(h.string())) == "factory.notes_record");
    CHECK(code(writeNotes(h.string())) == "factory.notes_record" && !fs::exists(h / kNotesFile));
    const auto u = song(root, "u", true, "");
    CHECK(code(renderNotes(u.string())) == "factory.notes_state");
    put(a / kNotesFile, readText(a / kNotesFile) + "my own line\n");
    CHECK(code(checkNotes(a.string())) == "factory.notes_stale");

    // US4: quality phrases in tool text are refused; a person's words are kept; near words are not matched
    for (const char* q : {"sounds good", "sounds great", "great", "excellent", "amazing", "beautiful", "catchy", "masterpiece", "perfect",
                          "best", "brilliant", "stunning", "awesome", "fantastic"}) {
        const auto qd = song(root, "q", true, "delivered", std::string("chorus is ") + q + " here");
        const auto rq = renderNotes(qd.string());
        if (rq || rq.error().code != "factory.notes_quality") std::printf("factory_notes_check: phrase %s not refused\n", q);
        CHECK(!rq && rq.error().code == "factory.notes_quality" && rq.error().message.find("remarks") != std::string::npos);
    }
    CHECK(qualityPhrase("the GREATEST hits, bestow, perfectly") == "");
    CHECK(qualityPhrase("Sounds Good.") == "sounds good" && qualityPhrase("best") == "best");

    fs::remove_all(root);
    std::printf("factory_notes_check: OK\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN(factory_notes_check) { return run(); }
