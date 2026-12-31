// MG-3846 core.export.request_keeps_fields: the stored song request keeps the end tempo, each section's declared tension
// and the chord snap of every role that carries it, so a replay from the stored request is the same song.
// Contract: specs/3846-mg-3846-song-request-keeps-all-fields/contracts/stored-request.md.
//   1. round trip: all three fields read back equal, and the recomposed song has the same MIDI bytes; the reproducibility
//      manifest reproduces "identical canonical MIDI";
//   2. planted drops: removing tempoEnd, every tension, or chordSnap from the stored request is caught (field missing and
//      a different MIDI hash);
//   3. old text: a request with none of the fields is stored exactly as the earlier code wrote it, reads back without
//      them; partial tensions, chord snap 0 and a wrong-typed tempoEnd behave as the contract says;
//   4. MG-5329: a song that cannot be made again gets the true reason (specs/5329-*/contracts/reproduce-answers.md).
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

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

// Settings as an export writes them, with these engine names on the tracks "Part 1", "Part 2" and so on. `atExport`: the
// export already knew that these engines were missing.
Json settingsWith(const std::vector<std::string>& engines, const std::vector<std::string>& atExport) {
    const auto r = fullRequest();
    const auto song = gen::composeSong(r);
    if (!song) return Json::object();
    Json m = exporter::reproducibilityManifest(song.value(), &r);
    Json names = m["engines"], missing = Json::array();
    for (std::size_t i = 0; i < engines.size(); ++i) names["Part " + std::to_string(i + 1)] = engines[i];
    for (const auto& name : atExport) missing.push(name);
    m["engines"] = names;
    m["missingAssets"] = missing;
    m["deterministic"] = atExport.empty();
    return m;
}

void stepReasons() {
    const std::string ai = "neural/LLM or mock engines are nondeterministic; exact reproduction is not expected";
    const std::string end = " in this program's engine list, so the song cannot be made again exactly";
    const auto expectReason = [](const Json& m, const std::string& reason, const std::string& what) {
        const auto r = exporter::reproduce(m, m["midiSha256"].asString());
        check(!r.identical && r.reason == reason, what + ": " + r.reason);
    };
    // A missing engine is named: as the export marks it, and when only this program lacks it.
    expectReason(settingsWith({"planted_engine"}, {"planted_engine"}), "engine missing: 'planted_engine' is not" + end, "missing at the export");
    expectReason(settingsWith({"planted_engine"}, {}), "engine missing: 'planted_engine' is not" + end, "missing only here");
    expectReason(settingsWith({"planted_b", "planted_a", "planted_b"}, {"planted_b", "planted_a", "planted_b"}),
                 "engines missing: 'planted_a', 'planted_b' are not" + end, "two missing engines on three tracks");
    const std::vector<std::string> seven = {"p1", "p2", "p3", "p4", "p5", "p6", "p7"};
    expectReason(settingsWith(seven, seven), "engines missing: 'p1', 'p2', 'p3', 'p4', 'p5' and 2 more are not" + end, "seven missing engines");
    const std::string longName = "two\nlines" + std::string(200, 'x');
    expectReason(settingsWith({longName}, {longName}), "engine missing: 'two lines" + std::string(71, 'x') + "' is not" + end, "a long name with a line break");
    const std::string nameless = "a track names no engine, so the song cannot be made again exactly";
    expectReason(settingsWith({""}, {""}), nameless, "a track without an engine name");
    expectReason(settingsWith({"", "planted_engine"}, {"", "planted_engine"}), "engine missing: 'planted_engine' is not" + end, "no name beside a missing engine");
    // Listed as missing at the export, but this program has it: the song is made again and compared.
    const Json known = settingsWith({"bass_octave"}, {"bass_octave"});
    const auto again = exporter::reproduce(known, known["midiSha256"].asString());
    check(again.identical && again.missingAssets.empty(), "an engine that this program has: " + again.reason);
    const Json imported = settingsWith({"import"}, {});
    check(exporter::reproduce(imported, imported["midiSha256"].asString()).identical, "an imported track is no missing engine");
    // AI and mock engines keep their sentence, whatever else is true.
    for (const std::string name : {"llm:planted-model", "neural:planted", "mock", "planted-mock"}) {
        Json m = settingsWith({name}, {});
        expectReason(m, ai, name + ", not marked");
        m["deterministic"] = false;
        expectReason(m, ai, name);
        expectReason(without(m, "request"), ai, name + " without a request");
    }
    expectReason(settingsWith({"llm:planted-model", "planted_engine"}, {"planted_engine"}), ai, "an AI engine and a missing engine");
    // No request: that is the reason, whatever the engines are called.
    Json noRequest = without(settingsWith({}, {}), "request");
    noRequest["deterministic"] = false;
    expectReason(noRequest, "no compose request recorded", "no request");
    expectReason(without(settingsWith({"mgchart"}, {"mgchart"}), "request"), "no compose request recorded", "no request, engine not in the list");
    // Marked "not deterministic" and none of these reasons: the sentence of before.
    Json marked = settingsWith({}, {});
    marked["deterministic"] = false;
    expectReason(marked, ai, "the mark alone");
}
}  // namespace

MG_TEST_MAIN(request_fields_check) {
    stepRoundTrip();
    stepPlanted();
    stepOldText();
    stepReasons();
    if (failures) {
        std::printf("request_fields_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("request_fields_check: OK\n");
    return 0;
}
