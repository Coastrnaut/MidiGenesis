// MG-2724: the pickup part of the adherence report (midigenesis.adherence_instrument/1). Every case sets a song against a plan with
// PICKUP 1/4 and compares the whole part with written values: sounding, on_downbeat (the pickup bar is silent), drum_pickup, no_notes,
// no_pickup_bar (a song that starts with a full bar), other_ppq, one_bar, shorter_bar and longer_bar (the metre changes at bar 1), no_pickup (a plan without PICKUP: today's bytes), failed_unchanged,
// baseline, and mcp (evaluate.adherence gives the same part). Usage: adherence_pickup_check; prints "adherence_pickup_check: OK".
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <string>

#include "../support/mcp_workspace_fixture.h"
#include "midigenesis/analysis/brief_adherence.h"

#define CHECK(x)                                                                         \
    do {                                                                                 \
        if (!(x)) {                                                                      \
            std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); \
            return 1;                                                                    \
        }                                                                                \
    } while (0)

namespace {
using namespace mg;

const std::string kBody = "KEY C_MAJOR\nSECTION A 2 BARS\nHARMONY h { C | G }\n"
                          "THEME T { MOTIF E4 D4 C4; RHYTHM 1/2 1/2 1/1 }\nTRACK L { ROLE LEAD; THEME T }\n";
// The upbeat G4 of one quarter before bar 1.
const std::string kPlan = "MGL 1\nPICKUP 1/4\n" + kBody + "PATCH TRACK L BAR 0 { NOTE G4 AT BAR 0 BEAT 4 LENGTH 1/4 }\n";

std::string part(const analysis::InstrumentPlan& plan, const Composition& song) {
    const auto r = analysis::adherenceInstrumentJson(nullptr, plan, song);
    if (!r.ok()) return "error: " + r.error().message;
    const std::string text = r.value()["pickup"].dump();
    std::printf("%s\n", text.c_str());
    return text;
}

// The part as JSON text, whatever the order of the keys.
std::string expected(const char* ticks, const char* downbeat, const char* first, const char* margin, const char* before) {
    return Json::parse(std::string("{\"requested\":{\"length\":\"1/4\",\"ticks\":") + ticks + "},\"realised_ticks\":" + ticks + ",\"downbeat_tick\":" +
                       downbeat + ",\"first_note_tick\":" + first + ",\"margin_ticks\":" + margin + ",\"sounds_before_downbeat\":" + before + "}")
        .value()
        .dump();
}

int run() {
    const auto loaded = analysis::instrumentPlanFromMgl(kPlan);
    if (!loaded.ok()) std::fprintf(stderr, "%s\n", loaded.error().message.c_str());
    CHECK(loaded.ok());
    const analysis::InstrumentPlan& plan = loaded.value();
    const Composition& song = plan.realised;
    CHECK(song.timeMap.ppq() == 480 && song.tracks.size() == 1);

    // sounding
    CHECK(part(plan, song) == expected("480", "480", "0", "480", "true"));

    // on_downbeat: the same song without the note of the pickup bar.
    Composition silent = song;
    auto& notes = silent.tracks[0].notes;
    notes.erase(std::remove_if(notes.begin(), notes.end(), [](const auto& n) { return n.start < 480; }), notes.end());
    CHECK(!notes.empty() && notes.size() < song.tracks[0].notes.size());
    CHECK(part(plan, silent) == expected("480", "480", "480", "0", "false"));

    // drum_pickup: only a drum plays in the pickup bar, and its track isn't the first one.
    Composition drums = silent;
    Track kit;
    kit.name = "Kit";
    kit.role = TrackRole::Drums;
    auto hit = drums.tracks[0].notes.front();
    hit.start = 240;
    hit.duration = 120;
    hit.pitch = 38;
    kit.notes = {hit};
    drums.tracks.push_back(kit);
    CHECK(part(plan, drums) == expected("480", "480", "240", "240", "true"));

    // no_notes
    Composition empty = song;
    for (auto& t : empty.tracks) t.notes.clear();
    CHECK(part(plan, empty) == expected("480", "480", "null", "null", "false"));

    // no_pickup_bar: full bars from the start and a note at tick 0, which is the first downbeat.
    const auto full = analysis::instrumentPlanFromMgl("MGL 1\n" + kBody);
    CHECK(full.ok());
    CHECK(part(plan, full.value().realised) == expected("480", "0", "0", "0", "false"));

    // other_ppq: the song counts 96 ticks per quarter; the plan 480.
    Composition coarse;
    coarse.timeMap = TimeMap(96);
    coarse.timeMap.setMeter(0, 1, 4);
    coarse.timeMap.setMeter(1, 4, 4);
    coarse.tracks.resize(1);
    auto up = hit;
    up.start = 48;
    up.duration = 48;
    coarse.tracks[0].notes = {up};
    CHECK(part(plan, coarse) == expected("96", "96", "48", "48", "true"));

    // one_bar: a song of one 4/4 bar has no pickup bar. shorter_bar: 4/4, then 3/4. longer_bar: 3/4, then 4/4, which can't be told
    // from a pickup of three quarters.
    Composition oneBar;
    oneBar.timeMap = TimeMap(96);
    oneBar.timeMap.setMeter(0, 4, 4);
    oneBar.tracks.resize(1);
    auto first = up;
    first.start = 0;
    oneBar.tracks[0].notes = {first};
    CHECK(part(plan, oneBar) == expected("96", "0", "0", "0", "false"));
    Composition shorterBar = oneBar, longerBar = oneBar;
    shorterBar.timeMap.setMeter(1, 3, 4);
    CHECK(part(plan, shorterBar) == expected("96", "0", "0", "0", "false"));
    longerBar.timeMap.setMeter(0, 3, 4);
    longerBar.timeMap.setMeter(1, 4, 4);
    CHECK(part(plan, longerBar) == expected("96", "288", "0", "288", "true"));

    // no_pickup: no part, and the bytes of the report without it.
    const auto none = analysis::adherenceInstrumentJson(nullptr, full.value(), full.value().realised);
    CHECK(none.ok() && !none.value().contains("pickup"));
    analysis::InstrumentPlan bare = plan;
    bare.pickup.reset();
    const auto with = analysis::adherenceInstrumentJson(nullptr, plan, silent), without = analysis::adherenceInstrumentJson(nullptr, bare, silent);
    CHECK(with.ok() && without.ok() && !without.value().contains("pickup"));
    Json cut = with.value();
    cut.mutObject().erase("pickup");
    CHECK(cut.dump() == without.value().dump());
    CHECK(with.value()["schema"].asString() == "midigenesis.adherence_instrument/1");

    // failed_unchanged and baseline: a pickup that doesn't sound fails nothing.
    CHECK(with.value()["failed_fields"].dump() == without.value()["failed_fields"].dump());
    CHECK(with.value()["outcome"].asString() == without.value()["outcome"].asString());
    CHECK(analysis::adherenceBaselineJson(with.value()).dump() == analysis::adherenceBaselineJson(without.value()).dump());

    // mcp
    mgtest::McpWorkspaceFixture f({{"song.mgl", kPlan}});
    const auto o = f.open("song.mgl");
    Json a = mgtest::args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}});
    a["plan"] = Json(kPlan);
    const auto r = f.call("evaluate.adherence", a);
    CHECK(!r.isError);
    CHECK(r.structured["instrument"]["pickup"].dump() == expected("480", "480", "0", "480", "true"));
    std::printf("adherence_pickup_check: OK\n");
    return 0;
}
}  // namespace

MG_TEST_MAIN(adherence_pickup_check) { return run(); }
