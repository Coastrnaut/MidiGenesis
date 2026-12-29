// MG-3846 core.export.request_keeps_fields: the stored song request keeps the end tempo, each section's declared tension
// and the chord snap of every role that carries it, so a replay from the stored request is the same song.
// Contract: specs/3846-mg-3846-song-request-keeps-all-fields/contracts/stored-request.md.
//   1. round trip: all three fields read back equal, and the recomposed song has the same MIDI bytes; the reproducibility
//      manifest reproduces "identical canonical MIDI";
//   2. planted drops: removing tempoEnd, every tension, or chordSnap from the stored request is caught (field missing and
//      a different MIDI hash);
//   3. old text: a request with none of the fields is stored exactly as the earlier code wrote it, reads back without
//      them; partial tensions, chord snap 0 and a wrong-typed tempoEnd behave as the contract says.
#include "mg_test_main.h"

#include <cstdio>
#include <string>

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/package.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/midi/smf.h"

using namespace mg;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

gen::ComposeRequest fullRequest() {
    gen::ComposeRequest r;
    r.title = "Stored request";
    r.seed = 7;
    r.tempo = 120.0;
    r.tempoEnd = 132.0;
    r.sections = {{"intro", "intro", 4, 0.4, 0.2}, {"verse1", "verse", 8, 0.6, 0.5}, {"chorus1", "chorus", 8, 0.9, 0.9}};
    r.roleParams[TrackRole::Lead]["chord_snap"] = 1.0;
    return r;
}

std::string midiHash(const gen::ComposeRequest& r) {
    auto c = gen::composeSong(r);
    if (!c) return "error:" + c.error().code;
    return sha256Hex(midi::writeSmf(midi::compositionToSmf(c.value())));
}

Json without(const Json& j, const std::string& key) {
    JsonObject o = j.asObject();
    o.erase(key);
    return Json(o);
}

double snapOf(const gen::ComposeRequest& r, TrackRole role) {
    auto it = r.roleParams.find(role);
    if (it == r.roleParams.end()) return -1.0;
    auto x = it->second.find("chord_snap");
    return x == it->second.end() ? -1.0 : x->second;
}

void stepRoundTrip() {
    const auto r = fullRequest();
    const Json j = exporter::requestToJson(r);
    const auto back = exporter::requestFromJson(Json::parse(j.dump()).value());
    check(back.tempoEnd && *back.tempoEnd == 132.0, "end tempo read back");
    bool tensions = back.sections.size() == 3;
    for (std::size_t i = 0; tensions && i < 3; ++i) tensions = back.sections[i].tension == r.sections[i].tension;
    check(tensions, "every section's tension read back");
    check(snapOf(back, TrackRole::Lead) == 1.0, "lead chord snap read back");
    const std::string original = midiHash(r);
    check(original.rfind("error:", 0) != 0, "the original song composes (" + original + ")");
    check(midiHash(back) == original, "replay from the stored request has byte-identical MIDI");
    auto song = gen::composeSong(r);
    if (song) {
        const Json m = exporter::reproducibilityManifest(song.value(), &r);
        const auto rc = exporter::reproduce(Json::parse(m.dump()).value(), m["midiSha256"].asString());
        check(rc.identical, "manifest reproduction: " + rc.reason);
    }
    std::printf("round trip: %s\n", j.dump().c_str());
}

void stepPlanted() {
    const auto r = fullRequest();
    const std::string original = midiHash(r);
    const Json j = Json::parse(exporter::requestToJson(r).dump()).value();
    {
        const Json d = without(j, "tempoEnd");
        const auto back = exporter::requestFromJson(d);
        check(!back.tempoEnd && midiHash(back) != original, "planted drop of the end tempo is caught");
    }
    {
        JsonArray secs;
        for (const auto& e : j["sections"].asArray()) secs.push_back(without(e, "tension"));
        Json d = j;
        d["sections"] = Json(secs);
        const auto back = exporter::requestFromJson(d);
        check(!back.sections.front().tension && midiHash(back) != original, "planted drop of the section tension is caught");
    }
    {
        const Json d = without(j, "chordSnap");
        const auto back = exporter::requestFromJson(d);
        // The lead of this request already lands on chord tones, so the snap may leave the notes as they are: the drop is caught
        // by the value, which is what the stored request must keep.
        check(snapOf(back, TrackRole::Lead) < 0, "planted drop of the chord snap is caught");
    }
    // The same drop, caught by the replay: a lead that repeats one motif upwards leaves the chords, so the snap moves its notes.
    int moved = 0;
    for (std::uint64_t seed = 1; seed <= 8; ++seed) {
        auto motif = fullRequest();
        motif.seed = seed;
        motif.strategyOverride[TrackRole::Lead] = "motif_sequence_up";
        const Json stored = Json::parse(exporter::requestToJson(motif).dump()).value();
        const std::string song = midiHash(motif);
        check(song.rfind("error:", 0) != 0 && midiHash(exporter::requestFromJson(stored)) == song, "a motif lead with chord snap replays, seed " + std::to_string(seed));
        moved += midiHash(exporter::requestFromJson(without(stored, "chordSnap"))) != song;
    }
    check(moved > 0, "the replay reports the planted drop of the chord snap");
}

void stepOldText() {
    gen::ComposeRequest r;
    r.title = "Old";
    r.seed = 3;
    r.tempo = 100.0;
    r.sections = {{"verse", "verse", 8, 0.5}};
    r.themeBelowEntryEnergy = true;  // MG-3844: only the new rule writes a key of its own (themeEntryEnergy)
    // The text the code before MG-3846 wrote for this request (sorted keys).
    const std::string before =
        R"({"form":"","humanize":true,"meter":[4,4],"preset":"progressive_trance","roles":[],"sections":[{"bars":8,"energy":0.5,"label":"verse","type":"verse"}],"seed":3,"strategyOverride":{},"tempo":100.0,"title":"Old"})";
    check(exporter::requestToJson(r).dump() == before, "a request without the fields is stored as before: " + exporter::requestToJson(r).dump());
    const auto back = exporter::requestFromJson(Json::parse(before).value());
    check(!back.tempoEnd && !back.sections.front().tension && back.roleParams.empty(), "old text reads back without the new fields");
    check(midiHash(back) == midiHash(r), "old text replays the same song");

    gen::ComposeRequest p = fullRequest();
    p.sections[1].tension.reset();
    p.roleParams[TrackRole::Lead]["chord_snap"] = 0.0;
    const auto pb = exporter::requestFromJson(Json::parse(exporter::requestToJson(p).dump()).value());
    check(pb.sections[0].tension && !pb.sections[1].tension && pb.sections[2].tension, "partial tensions: only the declared ones come back");
    check(snapOf(pb, TrackRole::Lead) == 0.0, "an explicit chord snap of 0 is kept");
    Json bad = exporter::requestToJson(p);
    bad["tempoEnd"] = "fast";
    check(!exporter::requestFromJson(bad).tempoEnd, "a wrong-typed end tempo reads as unset");
}
}  // namespace

MG_TEST_MAIN(request_fields_check) {
    stepRoundTrip();
    stepPlanted();
    stepOldText();
    if (failures) {
        std::printf("request_fields_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("request_fields_check: OK\n");
    return 0;
}
