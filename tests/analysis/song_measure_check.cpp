// Wave-1 group G023 read-only song measures on planted songs (480 ticks to the quarter):
//  expectancy (MG-1647 backlog.cap_0233.ac01_expectation_explanation_only_model_inputs): the explanation names exactly the
//  model's inputs; planted changes to everything the model does not read leave its bytes unchanged.
#include "mg_test_main.h"

#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/analysis/expectancy_explain.h"

using namespace mg;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    std::printf("FAIL %s\n", what.c_str());
    ++failures;
}

Note note(StableId id, Tick start, Tick duration, int pitch, int velocity = 90) {
    Note n;
    n.id = id;
    n.start = start;
    n.duration = duration;
    n.pitch = pitch;
    n.velocity = velocity;
    return n;
}

// A lead line of eight quarter notes with a bass under it.
Composition expectancySong() {
    Composition c;
    Track lead;
    lead.id = 1;
    lead.name = "Lead";
    lead.role = TrackRole::Lead;
    lead.channel = 0;
    lead.program = 73;
    const int pitches[8] = {60, 62, 64, 72, 71, 69, 67, 60};
    for (int i = 0; i < 8; ++i) lead.notes.push_back(note(10 + i, i * 480, 480, pitches[i]));
    lead.notes.push_back(note(30, 0, 480, 55));  // a lower note at the same start: not the melody
    Track bass;
    bass.id = 2;
    bass.name = "Bass";
    bass.role = TrackRole::Bass;
    bass.channel = 1;
    for (int i = 0; i < 4; ++i) bass.notes.push_back(note(40 + i, i * 960, 960, 36));
    c.tracks = {bass, lead};
    return c;
}

std::string explained(const Composition& c) {
    auto e = analysis::explainExpectancy(c);
    if (!e.ok()) return "error " + e.error().message;
    return analysis::expectancyExplanationJson(c, e.value()).dump();
}

int expectancy() {
    const Composition base = expectancySong();
    auto e = analysis::explainExpectancy(base);
    check(e.ok(), "the planted song is explained");
    if (!e.ok()) return 1;
    check(e->track == 1, "the lead track is chosen");
    check(e->melodyNotes == 8 && e->notes.size() == 7, "eight melody notes, seven scored (the higher note at a shared start)");
    const Json j = analysis::expectancyExplanationJson(base, e.value());
    std::set<std::string> model;
    for (const char* n : gen::expect::kExpectancyInputNames) model.insert(n);
    std::set<std::string> listed;
    for (const auto& n : j["model_inputs"].asArray()) listed.insert(n.asString());
    check(listed == model && j["model_inputs"].asArray().size() == 3, "model_inputs is the model's own list");
    for (const auto& n : j["notes"].asArray()) {
        std::set<std::string> keys;
        for (const auto& [k, v] : n["inputs"].asObject()) keys.insert(k);
        check(keys == model, "a note names exactly the model's inputs");
    }
    // The second melody note has no pitch before the previous one; its total is the proximity part.
    const Json& second = j["notes"].asArray()[0];
    check(second["inputs"]["pitch_before_previous"].isNull(), "the absent input is null");
    check(second["total"].asDouble() == second["parts"]["proximity"].asDouble(), "without the earlier pitch the total is the proximity");
    // Every value comes from the model itself.
    for (const auto& n : e->notes)
        check(n.parts.total == gen::expect::expectancy(n.inputs.pitchBeforePrevious, n.inputs.previousPitch, n.inputs.pitch),
              "the explained total is the model's score");

    // Planted extra inputs: none of them changes a byte.
    const std::string reference = explained(base);
    auto plant = [&](const char* what, auto change) {
        Composition c = base;
        change(c);
        check(explained(c) == reference, std::string("planted ") + what + " leaves the explanation unchanged");
    };
    plant("loudness", [](Composition& c) { for (auto& n : c.tracks[1].notes) n.velocity = 20 + static_cast<int>(n.id % 90); });
    plant("length", [](Composition& c) { for (auto& n : c.tracks[1].notes) n.duration = 60 + static_cast<Tick>(n.id * 7); });
    plant("instrument", [](Composition& c) { c.tracks[1].program = 30; });
    plant("channel", [](Composition& c) { c.tracks[1].channel = 5; });
    plant("extra track", [](Composition& c) {
        Track pad;
        pad.id = 3;
        pad.name = "Pad";
        pad.role = TrackRole::Pad;
        pad.channel = 2;
        pad.notes.push_back(note(90, 0, 3840, 48));
        c.tracks.push_back(pad);
    });

    // A pitch the model reads changes the explanation of that note and the next two.
    Composition moved = base;
    for (auto& n : moved.tracks[1].notes)
        if (n.id == 13) n.pitch = 65;
    auto m = analysis::explainExpectancy(moved);
    check(m.ok() && explained(moved) != reference, "a changed melody pitch changes the explanation");
    if (m.ok())
        for (std::size_t i = 0; i < m->notes.size(); ++i) {
            const bool touched = m->notes[i].index >= 3 && m->notes[i].index <= 5;
            const bool same = m->notes[i].inputs.pitch == e->notes[i].inputs.pitch &&
                              m->notes[i].inputs.previousPitch == e->notes[i].inputs.previousPitch &&
                              m->notes[i].inputs.pitchBeforePrevious == e->notes[i].inputs.pitchBeforePrevious;
            check(touched != same, "only the moved note and the next two read the moved pitch");
        }

    // Edge cases: one note, no pitched track, a track that does not exist.
    Composition one;
    Track solo;
    solo.role = TrackRole::Lead;
    solo.notes.push_back(note(1, 0, 480, 60));
    one.tracks.push_back(solo);
    auto o = analysis::explainExpectancy(one);
    check(o.ok() && o->notes.empty() && analysis::expectancyExplanationJson(one, o.value())["outcome"].asString() == "too_short",
          "a one-note melody is too short");
    Composition drumsOnly;
    Track d;
    d.role = TrackRole::Drums;
    d.channel = kPercussionChannel;
    d.notes.push_back(note(1, 0, 120, 36));
    drumsOnly.tracks.push_back(d);
    check(!analysis::explainExpectancy(drumsOnly).ok(), "a song without a pitched track is refused");
    check(!analysis::explainExpectancy(base, 7).ok(), "a track that does not exist is refused");
    check(analysis::explainExpectancy(base, 0).ok(), "the bass may be chosen on request");
    return failures;
}

}  // namespace

MG_TEST_MAIN_ARGS(song_measure_check, int argc, char** argv) {
    const std::string wanted = argc > 1 ? argv[1] : "";
    int failed = 2;
    if (wanted == "expectancy") failed = expectancy();
    if (failed == 0) std::printf("song_measure_check %s: OK\n", wanted.c_str());
    else std::printf("song_measure_check %s: %d failures\n", wanted.c_str(), failed);
    return failed == 0 ? 0 : 1;
}
