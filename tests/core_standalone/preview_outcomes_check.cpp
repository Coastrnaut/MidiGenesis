// MG-3327 backlog.mg3327.<case>: several previews labelled against the first one that has notes, on songs built in memory
// (specs/3327-mg-3327-full-review-group-draft-05c/spec.md). The labels are read, never a score. Usage: preview_outcomes_check
// <case>; prints "preview_outcomes_check: OK <case>".
#include "mg_test_main.h"
#include <cstdio>
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/orchestration/preview_outcomes.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using Labels = std::vector<std::string>;
using Layers = std::vector<std::string>;

struct N {
    Tick start, length;
    int pitch, velocity;
};

Track part(const std::string& name, int channel, const std::vector<N>& notes, int program = 0) {
    Track t;
    t.name = name;
    t.channel = channel;
    t.program = program;
    for (const auto& n : notes) {
        Note x;
        x.start = n.start;
        x.duration = n.length;
        x.pitch = n.pitch;
        x.velocity = n.velocity;
        t.notes.push_back(x);
    }
    return t;
}

const std::vector<N> kTune{{0, 480, 60, 80}, {480, 480, 64, 90}, {960, 480, 67, 100}};

Composition song(std::vector<Track> tracks, int ppq = 480) {
    Composition c;
    c.timeMap = TimeMap(ppq);
    c.tracks = std::move(tracks);
    return c;
}
Composition tune() { return song({part("Lead", 0, kTune)}); }

orch::PreviewInput preview(Composition c) {
    orch::PreviewInput in;
    in.name = "x.mid";
    in.kind = "midi";
    in.song = std::move(c);
    return in;
}
orch::PreviewInput refused() {
    orch::PreviewInput in;
    in.name = "x.mgl";
    in.kind = "plan";
    in.refusal = Error{"ws.plan.invalid", "density must be from 0 to 1"};
    return in;
}

Labels labels(const orch::OutcomeReport& r) {
    Labels out;
    for (const auto& p : r.previews) out.push_back(p.label);
    return out;
}
// The second preview against the first.
orch::PreviewRow second(const Composition& a, const Composition& b) { return orch::labelPreviews({preview(a), preview(b)}, 1).previews[1]; }

int ac01_identical_and_metadata() {
    CHECK(second(tune(), tune()).label == "identical");
    CHECK(!second(tune(), tune()).metadataDiffers);
    Composition renamed = tune();
    renamed.tracks[0].name = "Melody";
    renamed.timeMap.setMeter(0, 3, 4);  // the time signature is seen, not heard
    const auto row = second(tune(), renamed);
    CHECK(row.label == "identical" && row.metadataDiffers && row.changedIn.empty());
    const auto r = orch::labelPreviews({preview(tune()), refused()}, 1);
    CHECK(r.previews[1].label == "unavailable" && r.previews[1].refusal && r.previews[1].refusal->code == "ws.plan.invalid");
    const Json j = orch::toJson(r);
    CHECK(j["previews"].asArray()[1]["notes"].isNull());  // not zero notes, and not "no change"
    // Two files that differ in a text event only.
    auto a = preview(tune()), b = preview(tune());
    a.file = orch::FileEvents{{"0/1 1 61"}, {}};
    b.file = orch::FileEvents{{"0/1 1 62"}, {}};
    const auto texts = orch::labelPreviews({a, b}, 1).previews[1];
    CHECK(texts.label == "identical" && texts.metadataDiffers);
    return 0;
}

// Research 2026-12-25: whatever track holds the notes; muted tracks and notes of velocity 0 are left out.
int notes_not_tracks() {
    const Composition merged = song({part("Both", 0, {{0, 480, 60, 80}, {0, 480, 48, 70}})});
    const Composition split = song({part("Bass", 0, {{0, 480, 48, 70}}), part("Lead", 0, {{0, 480, 60, 80}})});
    CHECK(second(merged, split).label == "identical");
    // The same note twice is not the same as once.
    CHECK(second(merged, song({part("Both", 0, {{0, 480, 60, 80}, {0, 480, 48, 70}, {0, 480, 48, 70}})})).label == "changed");
    Composition muted = tune();
    muted.tracks.push_back(part("Extra", 1, {{0, 480, 72, 80}}));
    CHECK(second(tune(), muted).label == "changed");
    muted.tracks[1].muted = true;
    CHECK(second(tune(), muted).label == "identical");
    Composition zero = tune();
    zero.tracks[0].notes.push_back(part("", 0, {{1440, 480, 72, 0}}).notes[0]);
    CHECK(second(tune(), zero).label == "identical");
    // Another channel is another sound.
    CHECK(second(tune(), song({part("Lead", 1, kTune)})).label == "changed");
    return 0;
}

int ac01_equal_scores() {
    auto notes = kTune;
    notes[1].pitch = 63;  // the count and the mean velocity stay
    const auto row = second(tune(), song({part("Lead", 0, notes)}));
    CHECK(row.label == "changed" && row.changedIn == Layers{"notes"} && row.notes == 3);
    auto swapped = kTune;  // the same count, pitches and mean velocity; two velocities change places
    std::swap(swapped[0].velocity, swapped[2].velocity);
    CHECK(second(tune(), song({part("Lead", 0, swapped)})).label == "changed");
    return 0;
}

// Research 2026-12-25: anything heard differs = changed, and changed_in names it.
int changed_in() {
    Composition faster = tune();
    faster.timeMap.setTempo(0, 90);
    auto row = second(tune(), faster);
    CHECK(row.label == "changed" && row.changedIn == Layers{"tempo"} && !row.metadataDiffers);
    Composition organ = tune();
    organ.tracks[0].program = 19;
    CHECK(second(tune(), organ).changedIn == Layers{"programs"});
    Composition pedal = tune();
    pedal.tracks[0].controls.push_back({0, ControlType::ControlChange, 64, 127});
    CHECK(second(tune(), pedal).changedIn == Layers{"controllers"});
    Composition all = faster;
    all.tracks[0].program = 19;
    all.tracks[0].controls = pedal.tracks[0].controls;
    all.tracks[0].notes.pop_back();
    CHECK((second(tune(), all).changedIn == Layers{"notes", "tempo", "programs", "controllers"}));
    auto a = preview(tune()), b = preview(tune());
    a.file = orch::FileEvents{};
    b.file = orch::FileEvents{{}, {"0/1 240 7e7f0901f7"}};
    CHECK(orch::labelPreviews({a, b}, 1).previews[1].changedIn == Layers{"controllers"});
    return 0;
}

// Written in another way and heard the same.
int same_sound_other_events() {
    Composition again = tune();
    again.timeMap.setTempoMicros(960, again.timeMap.tempos()[0].microsPerQuarter);  // the tempo that already holds
    again.tracks[0].controls.push_back({480, ControlType::ProgramChange, 0, 0});    // the program that already plays
    CHECK(second(tune(), again).label == "identical");
    Composition x = tune(), y = tune();
    x.tracks[0].controls = {{0, ControlType::ControlChange, 7, 100}, {0, ControlType::ControlChange, 10, 64}};
    y.tracks[0].controls = {{0, ControlType::ControlChange, 10, 64}, {0, ControlType::ControlChange, 7, 100}};
    CHECK(second(x, y).label == "identical");
    // One controller twice at one place: the last value stays, so the order is heard.
    x.tracks[0].controls = {{0, ControlType::ControlChange, 7, 100}, {0, ControlType::ControlChange, 7, 20}};
    y.tracks[0].controls = {{0, ControlType::ControlChange, 7, 20}, {0, ControlType::ControlChange, 7, 100}};
    CHECK(second(x, y).changedIn == Layers{"controllers"});
    // A data entry belongs to the parameter number chosen before it.
    x.tracks[0].controls = {{0, ControlType::ControlChange, 100, 0}, {0, ControlType::ControlChange, 6, 12}};
    y.tracks[0].controls = {{0, ControlType::ControlChange, 6, 12}, {0, ControlType::ControlChange, 100, 0}};
    CHECK(second(x, y).changedIn == Layers{"controllers"});
    // A program on a channel without notes is not heard.
    Composition empty = tune();
    empty.tracks.push_back(part("Empty", 5, {}, 40));
    CHECK(second(tune(), empty).label == "identical");
    return 0;
}

int ac02_all_failing() {
    const auto r = orch::labelPreviews({preview(tune()), refused(), refused(), refused()}, 1);
    CHECK((labels(r) == Labels{"reference", "unavailable", "unavailable", "unavailable"}));
    CHECK(r.insufficient && r.reference == std::size_t{0} && r.distinctOutputs == 1);
    const auto none = orch::labelPreviews({refused(), refused()}, 1);
    CHECK(none.insufficient && !none.reference && none.distinctOutputs == 0 && orch::toJson(none)["reference"].isNull());
    // A silent preview cannot be compared either.
    const auto silent = orch::labelPreviews({preview(song({part("Lead", 0, {})})), preview(tune())}, 1);
    CHECK((labels(silent) == Labels{"silent", "reference"}));
    CHECK(silent.insufficient && silent.reference == std::size_t{1});
    CHECK(!orch::labelPreviews({preview(tune()), preview(tune())}, 1).insufficient);
    return 0;
}

int ac02_twelve_same() {
    const auto r = orch::labelPreviews(std::vector<orch::PreviewInput>(12, preview(tune())), 1);
    int identical = 0;
    for (const auto& p : r.previews) identical += p.label == "identical";
    CHECK(identical == 11 && r.distinctOutputs == 1 && !r.insufficient);
    return 0;
}

int ac02_silent() {
    CHECK(second(tune(), song({part("Lead", 0, {})})).label == "silent");
    auto soft = kTune;
    for (auto& n : soft) n.velocity = 1;
    CHECK(second(tune(), song({part("Lead", 0, soft)})).label == "changed");
    CHECK(second(song({part("Lead", 0, soft)}), song({part("Lead", 0, soft)})).label == "identical");
    Composition muted = tune();
    muted.tracks[0].muted = true;
    CHECK(second(tune(), muted).label == "silent");
    return 0;
}

int reference_skip() {
    const auto r = orch::labelPreviews({refused(), preview(song({})), preview(tune()), preview(tune())}, 1);
    CHECK((labels(r) == Labels{"unavailable", "silent", "reference", "identical"}));
    CHECK(r.reference == std::size_t{2} && orch::toJson(r)["reference"].asInt() == 3);
    return 0;
}

int groups() {  // two previews that match each other and not the reference are one output
    auto high = kTune;
    high[0].pitch = 72;
    const Composition other = song({part("Lead", 0, high)});
    const auto r = orch::labelPreviews({preview(tune()), preview(other), preview(tune()), preview(other)}, 1);
    CHECK((labels(r) == Labels{"reference", "changed", "identical", "changed"}));
    CHECK(r.previews[1].group == 2 && r.previews[2].group == 1 && r.previews[3].group == 2 && r.distinctOutputs == 2);
    return 0;
}

int resolution() {
    // A quarter note of 96 ticks and one of 100 are the same; one tick is not, and rounding to 480 would hide that:
    // 1/96 and 1/100 of a quarter note are both 5 ticks of 480.
    const auto at = [](Tick start, int ppq) { return song({part("Lead", 0, {{start, ppq, 60, 80}})}, ppq); };
    CHECK(second(at(0, 96), at(0, 100)).label == "identical");
    CHECK(second(at(96, 96), at(100, 100)).label == "identical");
    CHECK(second(at(1, 96), at(1, 100)).label == "changed");
    // Resolutions whose common multiple is far above a 40-bit number are compared all the same.
    std::vector<orch::PreviewInput> many;
    for (const int ppq : {32749, 32719, 32717, 32713}) many.push_back(preview(at(ppq, ppq)));
    CHECK((labels(orch::labelPreviews(many, 1)) == Labels{"reference", "identical", "identical", "identical"}));
    return 0;
}

int ac04_engines() {
    auto a = preview(tune()), b = preview(tune());
    a.engines = {{"Lead", "melody_contour", {}}};
    gen::EngineSwap other{"Lead", "INTRO", 1, 1, "ra_reversible_palindrome", "melody_contour", "automata.infeasible", "one bar is too short"};
    gen::EngineSwap none = other;
    none.fromBar = none.toBar = 2;
    none.played.clear();
    b.engines = {{"Lead", "ra_reversible_palindrome", {other, none}}};
    const auto r = orch::labelPreviews({a, b}, 1);
    CHECK(r.previews[1].label == "identical" && r.distinctOutputs == 1);  // another declared engine is not another output
    const Json engine = orch::toJson(r)["previews"].asArray()[1]["engines"].asArray()[0];
    CHECK(engine["declared"].asString() == "ra_reversible_palindrome");
    const Json x = engine["swaps"].asArray()[0], y = engine["swaps"].asArray()[1];
    CHECK(x["played"].asString() == "melody_contour" && !x["silent"].asBool() && x["from_bar"].asInt() == 1 && x["to_bar"].asInt() == 1);
    CHECK(y["played"].isNull() && y["silent"].asBool() && y["from_bar"].asInt() == 2);
    CHECK(orch::toJson(r)["text"].asString().find("so it is silent") != std::string::npos);
    return 0;
}

int sc001_mixed() {
    auto high = kTune;
    high[0].pitch = 72;
    const std::vector<orch::PreviewInput> in{preview(tune()), preview(tune()), preview(song({part("Lead", 0, high)})), preview(song({})), refused()};
    const auto r = orch::labelPreviews(in, 7);
    CHECK((labels(r) == Labels{"reference", "identical", "changed", "silent", "unavailable"}));
    const Json j = orch::toJson(r);
    for (const char* label : {"reference", "identical", "changed", "silent", "unavailable"}) CHECK(j["summary"][label].asInt() == 1);
    CHECK(j["seed"].asInt() == 7 && j["summary"]["distinct_outputs"].asInt() == 2);
    CHECK(orch::toJson(orch::labelPreviews(in, 7)).dump() == j.dump());
    return 0;
}

const std::map<std::string, std::function<int()>> kCases{
    {"ac01_identical_and_metadata", ac01_identical_and_metadata}, {"ac01_equal_scores", ac01_equal_scores}, {"ac02_all_failing", ac02_all_failing},
    {"ac02_twelve_same", ac02_twelve_same}, {"ac02_silent", ac02_silent}, {"ac04_engines", ac04_engines}, {"changed_in", changed_in},
    {"groups", groups}, {"notes_not_tracks", notes_not_tracks}, {"reference_skip", reference_skip}, {"resolution", resolution},
    {"same_sound_other_events", same_sound_other_events}, {"sc001_mixed", sc001_mixed}};
}  // namespace

MG_TEST_MAIN_ARGS(preview_outcomes_check, int argc, char** argv) {
    const std::string name = argc > 1 ? argv[1] : "";
    const auto it = kCases.find(name);
    if (it == kCases.end()) {
        std::fprintf(stderr, "unknown case '%s'\n", name.c_str());
        return 2;
    }
    if (const int rc = it->second()) return rc;
    std::printf("preview_outcomes_check: OK %s\n", name.c_str());
    return 0;
}
