// MG-295 MIDI production export tests (written before the implementation): articulation mapping, controller lanes,
// per-track stems, stem metadata, DAW import checklist, negatives, determinism and the historical byte identity.
#include "mg_test_main.h"
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <set>
#include <tuple>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/production_midi.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/midi/smf.h"

using namespace mg;
using namespace mg::exporter;
namespace fs = std::filesystem;

namespace {
Note note(StableId id, Tick start, int pitch, Articulation a, Tick dur = 240) {
    Note n;
    n.id = id; n.start = start; n.duration = dur; n.pitch = pitch; n.velocity = 90; n.articulation = a;
    return n;
}
Track track(StableId id, const std::string& name, TrackRole role, int ch, int program) {
    Track t; t.id = id; t.name = name; t.role = role; t.channel = ch; t.program = program;
    return t;
}
// Lead exercises tick-0 clamp, change-only emission, a mixed chord and a same-pitch overlap clamp.
Composition fixture() {
    Composition c;
    c.title = "Production fixture";
    c.timeMap = TimeMap(480);
    c.timeMap.setTempo(0, 120);
    c.timeMap.setMeter(0, 4, 4);
    c.sections.push_back({"a", "verse", 0, 4, 0.5, 0.5, false});
    using A = Articulation;
    Track lead = track(10, "Lead", TrackRole::Lead, 0, 81);
    lead.notes = {note(1, 0, 60, A::Staccato), note(2, 480, 62, A::Staccato), note(3, 960, 64, A::Legato),
                  note(4, 1440, 67, A::Accent), note(5, 1440, 72, A::Normal), note(6, 1920, 60, A::Staccato),
                  note(7, 1925, 62, A::Legato), note(8, 1930, 64, A::Staccato)};
    Track bass = track(11, "Bass", TrackRole::Bass, 1, 33);
    bass.notes = {note(20, 0, 36, A::Normal, 480), note(21, 960, 38, A::Normal, 480)};
    Track drums = track(12, "Drums", TrackRole::Drums, kPercussionChannel, 0);
    drums.notes = {note(30, 0, 36, A::Staccato, 120), note(31, 480, 38, A::Accent, 120)};
    Track empty = track(13, "Empty", TrackRole::Other, 2, 0);
    Track pad = track(14, "Muted pad", TrackRole::Pad, 3, 89);
    pad.muted = true;
    pad.notes = {note(40, 0, 48, A::Legato, 1920)};
    c.tracks = {lead, bass, drums, empty, pad};
    c.nextId = 100;
    return c;
}
std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}
std::string fixtureText(const char* name) { return readFile(fs::path(MG_FIXTURE_DIR) / "production" / name); }
// (on tick, off tick, pitch) of notes whose pitch is in [lo, hi] in a written track.
std::vector<std::tuple<Tick, Tick, int>> notesIn(const midi::RawTrack& t, int lo, int hi) {
    std::vector<std::tuple<Tick, Tick, int>> out;
    std::map<int, Tick> open;
    for (const auto& e : t.events) {
        if (e.isMeta() || e.isSysEx()) continue;
        if (e.kind() != 0x90 && e.kind() != 0x80) continue;
        int p = e.data[0];
        if (p < lo || p > hi) continue;
        bool on = e.kind() == 0x90 && e.data[1] > 0;
        if (on) open[p] = e.tick;
        else { out.emplace_back(open[p], e.tick, p); open.erase(p); }
    }
    std::sort(out.begin(), out.end());
    return out;
}
midi::SmfFile reread(const midi::SmfFile& f) { return midi::readSmf(midi::writeSmf(f)).value(); }
ProductionOptions withMap(const std::string& profile) {
    ProductionOptions o;
    o.articulation = builtinArticulationMap(profile, 480).value();
    return o;
}
// Independent expectation of a linear lane value (exact rational, round half away from zero).
int linearValue(Tick t0, int v0, Tick t1, int v1, Tick t) {
    std::int64_t num = static_cast<std::int64_t>(v1 - v0) * (t - t0), den = t1 - t0;
    std::int64_t q = num / den, r = num % den;
    if (2 * (r < 0 ? -r : r) >= den) q += num < 0 ? -1 : 1;
    return v0 + static_cast<int>(q);
}
}  // namespace

class TestProductionMidi : public QObject {
    Q_OBJECT
private slots:
    void defaultsAreByteIdenticalToHistoricalWriter() {
        auto c = fixture();
        auto p = buildProductionSmf(c, {});
        QVERIFY(p.ok());
        QVERIFY(midi::writeSmf(p.value().song) == midi::writeSmf(midi::compositionToSmf(c)));
        gen::ComposeRequest r; r.preset = "synthwave"; r.seed = 295; r.form = "intro:4,verse:8,chorus:8,outro:4";
        auto song = gen::composeSong(r).value();
        auto ps = buildProductionSmf(song, ProductionOptions{});
        QVERIFY(ps.ok());
        QVERIFY(midi::writeSmf(ps.value().song) == midi::writeSmf(midi::compositionToSmf(song)));
    }
    void keyswitchesOnlyAtChangesWithClamps() {
        auto c = fixture();
        auto p = buildProductionSmf(c, withMap("keyswitch-basic"));
        QVERIFY2(p.ok(), p.ok() ? "" : p.error().message.c_str());
        auto song = reread(p.value().song);
        using K = std::tuple<Tick, Tick, int>;
        std::vector<K> lead = {K{0, 30, 25}, K{930, 960, 26}, K{1410, 1440, 27}, K{1890, 1920, 25}, K{1895, 1925, 26}, K{1920, 1930, 25}};
        std::sort(lead.begin(), lead.end());
        QCOMPARE(notesIn(song.tracks[1], 24, 29), lead);
        const auto& s = p.value().stems[0];
        QCOMPARE(s.keyswitchCount, 6);
        QCOMPARE(s.keyswitchClamped, 2);
        QCOMPARE(s.mixedChords, 1);
        QCOMPARE(s.noteCount, 8);
        QCOMPARE(s.pitchMin, 60);
        QCOMPARE(s.pitchMax, 72);
        QCOMPARE(s.articulation, std::string("applied"));
        QCOMPARE(notesIn(song.tracks[2], 24, 29), (std::vector<K>{K{0, 30, 24}}));  // bass: normal once
        QVERIFY(notesIn(song.tracks[3], 0, 35).empty());                          // drums: never mapped
        QCOMPARE(p.value().stems[2].articulation, std::string("skipped_percussion"));
        // The keyswitch note-on at a note's tick precedes the note-on in the written order.
        const auto& ev = song.tracks[1].events;
        auto ks = std::find_if(ev.begin(), ev.end(), [](auto& e) { return e.kind() == 0x90 && e.data[0] == 25 && !e.isMeta(); });
        auto n60 = std::find_if(ev.begin(), ev.end(), [](auto& e) { return e.kind() == 0x90 && e.data[0] == 60 && !e.isMeta(); });
        QVERIFY(ks < n60);
        QCOMPARE(p.value().keyswitches, 6 + 1 + 1);  // lead + bass + muted pad (legato)
    }
    void controllerArticulationProfile() {
        auto c = fixture();
        auto p = buildProductionSmf(c, withMap("cc-basic"));
        QVERIFY(p.ok());
        auto song = reread(p.value().song);
        std::vector<std::pair<Tick, int>> got;
        for (const auto& e : song.tracks[1].events)
            if (!e.isMeta() && e.kind() == 0xB0 && e.data[0] == 20) got.emplace_back(e.tick, e.data[1]);
        std::vector<std::pair<Tick, int>> want = {{0, 20}, {960, 40}, {1440, 60}, {1920, 20}, {1925, 40}, {1930, 20}};
        QCOMPARE(got, want);
        QCOMPARE(p.value().stems[0].articulationEvents, 6);
        QVERIFY(notesIn(song.tracks[1], 24, 29).empty());
    }
    void userMapAndBuiltinNegatives() {
        auto m = parseArticulationMap(fixtureText("artmap_valid.json"), 480);
        QVERIFY2(m.ok(), m.ok() ? "" : m.error().message.c_str());
        QCOMPARE(m.value().id, std::string("fixture-low-keys"));
        QCOMPARE(m.value().leadTicks, Tick(20));
        QCOMPARE(m.value().lengthTicks, Tick(10));
        QCOMPARE(m.value().at(Articulation::Accent).controller, 21);
        QVERIFY(m.value().at(Articulation::Tenuto).mode == ArticulationMode::None);
        QVERIFY(m.value().at(Articulation::Marcato).mode == ArticulationMode::None);
        QCOMPARE(parseArticulationMap(fixtureText("artmap_bad_version.json"), 480).error().code, std::string("artmap.version"));
        QCOMPARE(parseArticulationMap(fixtureText("artmap_bad_pitch.json"), 480).error().code, std::string("artmap.range"));
        QCOMPARE(parseArticulationMap(fixtureText("artmap_reserved_cc.json"), 480).error().code, std::string("artmap.reserved_controller"));
        QCOMPARE(parseArticulationMap("not json", 480).error().code, std::string("artmap.parse"));
        QCOMPARE(parseArticulationMap(R"({"format":"mg.articulation_map","version":1,"id":"x","articulations":{"pizzicato":{"mode":"none"}}})", 480).error().code,
                 std::string("artmap.unknown_articulation"));
        QCOMPARE(parseArticulationMap(R"({"format":"mg.articulation_map","version":1,"id":"x","articulations":{"legato":{"mode":"sysex"}}})", 480).error().code,
                 std::string("artmap.bad_mode"));
        QCOMPARE(parseArticulationMap(R"({"format":"mg.articulation_map","version":1,"id":"x","articulations":{"legato":{"mode":"keyswitch","pitch":3},"staccato":{"mode":"keyswitch","pitch":3}}})", 480).error().code,
                 std::string("artmap.duplicate_pitch"));
        QCOMPARE(parseArticulationMap(std::string(kMaxProductionJsonBytes + 1, ' '), 480).error().code, std::string("artmap.too_large"));
        QCOMPARE(builtinArticulationMap("vendor-x", 480).error().code, std::string("artmap.unknown_profile"));
        QVERIFY(builtinArticulationMap("none", 480).value().isNone());
        auto ks = builtinArticulationMap("keyswitch-basic", 96).value();
        QCOMPARE(ks.leadTicks, Tick(6));
        QCOMPARE(ks.lengthTicks, Tick(6));
        QCOMPARE(builtinArticulationMap("keyswitch-basic", 8).value().leadTicks, Tick(1));
        for (int r : {0, 32, 6, 38, 96, 97, 98, 99, 100, 101, 120, 127}) QVERIFY(isReservedController(r));
        for (int ok : {1, 7, 11, 20, 64, 119}) QVERIFY(!isReservedController(ok));
    }
    void keyswitchCollisionRefused() {
        auto c = fixture();
        c.tracks[0].notes.push_back(note(9, 2400, 25, Articulation::Staccato));  // plays the staccato keyswitch key
        auto p = buildProductionSmf(c, withMap("keyswitch-basic"));
        QVERIFY(!p.ok());
        QCOMPARE(p.error().code, std::string("articulation.keyswitch_collision"));
        QVERIFY(p.error().message.find("Lead") != std::string::npos);
        QVERIFY(p.error().message.find("25") != std::string::npos);
    }
    void lanesRenderExactValues() {
        auto c = fixture();
        auto lanes = parseControllerLanes(fixtureText("lanes_expression.json"), c);
        QVERIFY2(lanes.ok(), lanes.ok() ? "" : lanes.error().message.c_str());
        QCOMPARE(lanes.value().size(), std::size_t(3));
        ProductionOptions o;
        o.lanes = lanes.value();
        auto p = buildProductionSmf(c, o);
        QVERIFY2(p.ok(), p.ok() ? "" : p.error().message.c_str());
        auto song = reread(p.value().song);
        std::vector<std::pair<Tick, int>> want;
        auto push = [&](Tick t, int v) { if (want.empty() || want.back().second != v) want.emplace_back(t, v); };
        for (Tick t = 0; t < 1920; t += 60) push(t, linearValue(0, 0, 1920, 127, t));
        for (Tick t = 1920; t < 3840; t += 60) push(t, linearValue(1920, 127, 3840, 64, t));
        push(3840, 64);
        std::vector<std::pair<Tick, int>> got;
        for (const auto& e : song.tracks[1].events) if (!e.isMeta() && e.kind() == 0xB0 && e.data[0] == 11) got.emplace_back(e.tick, e.data[1]);
        QCOMPARE(got, want);
        QCOMPARE(got.back(), (std::pair<Tick, int>{3840, 64}));
        std::vector<std::pair<Tick, int>> bend;
        for (const auto& e : song.tracks[2].events) if (!e.isMeta() && e.kind() == 0xE0) bend.emplace_back(e.tick, ((e.data[1] << 7) | e.data[0]) - 8192);
        QCOMPARE(bend, (std::vector<std::pair<Tick, int>>{{0, 0}, {960, 4096}, {1440, -8192}, {1920, 0}}));
        std::vector<std::pair<Tick, int>> press, wantPress;
        for (const auto& e : song.tracks[2].events) if (!e.isMeta() && e.kind() == 0xD0) press.emplace_back(e.tick, e.data[0]);
        for (Tick t = 0; t < 1000; t += 120) { int v = linearValue(0, 10, 1000, 20, t); if (wantPress.empty() || wantPress.back().second != v) wantPress.emplace_back(t, v); }
        if (wantPress.back().second != 20) wantPress.emplace_back(1000, 20);
        QCOMPARE(press, wantPress);
        QCOMPARE(p.value().laneEvents, static_cast<int>(want.size() + bend.size() + wantPress.size()));
        QCOMPARE(p.value().stems[0].laneEvents.size(), std::size_t(1));
        QCOMPARE(p.value().stems[0].laneEvents[0].first, std::string("cc:11"));
    }
    void laneNegatives() {
        auto c = fixture();
        QCOMPARE(parseControllerLanes(fixtureText("lanes_reserved.json"), c).error().code, std::string("lanes.reserved_controller"));
        QCOMPARE(parseControllerLanes(fixtureText("lanes_unknown_track.json"), c).error().code, std::string("lanes.unknown_track"));
        QCOMPARE(parseControllerLanes(fixtureText("lanes_order.json"), c).error().code, std::string("lanes.order"));
        QCOMPARE(parseControllerLanes(fixtureText("lanes_range.json"), c).error().code, std::string("lanes.range"));
        QCOMPARE(parseControllerLanes("[1,2", c).error().code, std::string("lanes.parse"));
        QCOMPARE(parseControllerLanes(R"({"format":"mg.controller_lanes","version":3,"lanes":[]})", c).error().code, std::string("lanes.version"));
        QCOMPARE(parseControllerLanes(R"({"format":"other","version":1,"lanes":[]})", c).error().code, std::string("lanes.format"));
        QCOMPARE(parseControllerLanes(R"({"format":"mg.controller_lanes","version":1,"lanes":[{"track":1,"target":"volume","points":[{"tick":0,"value":1}]}]})", c).error().code,
                 std::string("lanes.bad_target"));
        QCOMPARE(parseControllerLanes(R"({"format":"mg.controller_lanes","version":1,"lanes":[{"track":1,"target":"cc:1","interpolation":"cubic","points":[{"tick":0,"value":1}]}]})", c).error().code,
                 std::string("lanes.bad_interpolation"));
        QCOMPARE(parseControllerLanes(R"({"format":"mg.controller_lanes","version":1,"lanes":[{"track":1,"target":"cc:1","resolution_ticks":0,"points":[{"tick":0,"value":1}]}]})", c).error().code,
                 std::string("lanes.bad_resolution"));
        QCOMPARE(parseControllerLanes(R"({"format":"mg.controller_lanes","version":1,"lanes":[{"track":1,"target":"cc:1","points":[]}]})", c).error().code,
                 std::string("lanes.no_points"));
        QCOMPARE(parseControllerLanes(R"({"format":"mg.controller_lanes","version":1,"lanes":[{"track":1,"target":"cc:1","points":[{"tick":99999,"value":1}]}]})", c).error().code,
                 std::string("lanes.range"));  // beyond the song end
        QCOMPARE(parseControllerLanes(R"({"format":"mg.controller_lanes","version":1,"lanes":[{"track":6,"target":"cc:1","points":[{"tick":0,"value":1}]}]})", c).error().code,
                 std::string("lanes.unknown_track"));
        auto dup = c;
        dup.tracks[1].name = "Lead";
        QCOMPARE(parseControllerLanes(R"({"format":"mg.controller_lanes","version":1,"lanes":[{"track":"Lead","target":"cc:1","points":[{"tick":0,"value":1}]}]})", dup).error().code,
                 std::string("lanes.ambiguous_track"));
        QCOMPARE(parseControllerLanes(std::string(kMaxProductionJsonBytes + 1, ' '), c).error().code, std::string("lanes.too_large"));
        std::string many = R"({"format":"mg.controller_lanes","version":1,"lanes":[)";
        for (std::size_t i = 0; i <= kMaxLanes; ++i) many += std::string(i ? "," : "") + R"({"track":1,"target":"cc:1","points":[{"tick":)" + std::to_string(i) + R"(,"value":1}]})";
        QCOMPARE(parseControllerLanes(many + "]}", c).error().code, std::string("lanes.too_many"));
        auto longSong = c;
        longSong.sections = {{"long", "verse", 0, 400, 0.5, 0.5, false}};
        QCOMPARE(parseControllerLanes(R"({"format":"mg.controller_lanes","version":1,"lanes":[{"track":1,"target":"cc:1","interpolation":"linear","resolution_ticks":1,"points":[{"tick":0,"value":0},{"bar":400,"value":127}]}]})", longSong).error().code,
                 std::string("lanes.too_many_events"));
    }
    void laneConflictsAndReplace() {
        auto c = fixture();
        c.tracks[0].controls.push_back({100, ControlType::ControlChange, 11, 50});
        auto lanes = parseControllerLanes(fixtureText("lanes_expression.json"), c).value();
        ProductionOptions o;
        o.lanes = {lanes[0]};
        auto p = buildProductionSmf(c, o);
        QVERIFY(!p.ok());
        QCOMPARE(p.error().code, std::string("lanes.conflict"));
        o.lanes[0].replace = true;
        auto q = buildProductionSmf(c, o);
        QVERIFY(q.ok());
        auto song = reread(q.value().song);
        for (const auto& e : song.tracks[1].events) QVERIFY(!(e.tick == 100 && !e.isMeta() && e.kind() == 0xB0 && e.data[0] == 11 && e.data[1] == 50));
        // Two lanes, same track and target, overlapping.
        ProductionOptions twice;
        twice.lanes = {lanes[0], lanes[0]};
        QCOMPARE(buildProductionSmf(fixture(), twice).error().code, std::string("lanes.duplicate_target"));
        // cc-basic articulation controller 20 vs a lane on controller 20.
        auto cc20 = parseControllerLanes(R"({"format":"mg.controller_lanes","version":1,"lanes":[{"track":1,"target":"cc:20","points":[{"tick":0,"value":1}]}]})", fixture()).value();
        auto ccOpt = withMap("cc-basic");
        ccOpt.lanes = cc20;
        QCOMPARE(buildProductionSmf(fixture(), ccOpt).error().code, std::string("lanes.conflict"));
    }
    void exportFolderMetadataAndChecklist() {
        QTemporaryDir tmp;
        auto c = fixture();
        const auto before = toJson(c).dump();
        auto o = withMap("keyswitch-basic");
        o.lanes = parseControllerLanes(fixtureText("lanes_expression.json"), c).value();
        o.name = "Fixture song";
        auto r = exportProductionMidi(c, tmp.path().toStdString(), o);
        QVERIFY2(r.ok(), r.ok() ? "" : r.error().message.c_str());
        QCOMPARE(toJson(c).dump(), before);  // project unchanged
        fs::path dir = pathFromUtf8(r.value().directory);
        QCOMPARE(pathToUtf8(dir.filename()), std::string("Fixture song"));
        std::vector<std::string> want = {"Fixture song.mid", "stems/01-Lead.mid", "stems/02-Bass.mid", "stems/03-Drums.mid",
                                         "stems/05-Muted pad.mid", "stems.json", "daw_import_checklist.md"};
        QCOMPARE(r.value().files, want);
        QCOMPARE(r.value().stems, 4);
        QCOMPARE(r.value().excluded, 1);
        for (auto& f : want) QVERIFY(fs::exists(dir / pathFromUtf8(f)));
        int entries = 0;
        for ([[maybe_unused]] const auto& e : fs::directory_iterator(dir.parent_path())) ++entries;
        QCOMPARE(entries, 1);  // no staging folder left behind
        auto meta = Json::parse(readFile(dir / "stems.json")).value();
        QCOMPARE(meta["format"].asString(), std::string("mg.stems"));
        QCOMPARE(meta["version"].asInt(), std::int64_t(3));  // 2: SMF export version 2 (owner 2026-12-01: "Fix both, versioned"); 3: MG-1040 clips array
        QCOMPARE(meta["ppq"].asInt(), std::int64_t(480));
        QCOMPARE(meta["end_tick"].asInt(), std::int64_t(7680));
        QCOMPARE(meta["bars"].asInt(), std::int64_t(4));
        QCOMPARE(meta["options"]["articulation_map"]["id"].asString(), std::string("keyswitch-basic"));
        const auto& stems = meta["stems"].asArray();
        QCOMPARE(stems.size(), std::size_t(5));
        QCOMPARE(stems[0]["file"].asString(), std::string("stems/01-Lead.mid"));
        QCOMPARE(stems[0]["channel"].asInt(), std::int64_t(1));
        QCOMPARE(stems[0]["gm_name"].asString(), std::string("Lead 2 (sawtooth)"));
        QCOMPARE(stems[0]["note_count"].asInt(), std::int64_t(8));
        QCOMPARE(stems[0]["keyswitch_count"].asInt(), std::int64_t(6));
        QCOMPARE(stems[3]["excluded"].asString(), std::string("empty"));
        QVERIFY(stems[3]["file"].isNull());
        auto stemBytes = readFile(dir / "stems" / "01-Lead.mid");
        QCOMPARE(stems[0]["sha256"].asString(), sha256Hex(stemBytes));
        QCOMPARE(meta["song"]["sha256"].asString(), r.value().songSha256);
        // Stems share the song's conductor track and end; version 2 names the stem's conductor after its part.
        const std::string songBytes = readFile(dir / "Fixture song.mid");
        auto songFile = midi::readSmf(std::vector<std::uint8_t>(songBytes.begin(), songBytes.end())).value();
        auto stem = midi::readSmf(std::vector<std::uint8_t>(stemBytes.begin(), stemBytes.end())).value();
        QCOMPARE(stem.tracks.size(), std::size_t(2));
        auto songConductor = midi::SmfFile{1, 480, {songFile.tracks[0], stem.tracks[1]}};
        midi::namePartFile(songConductor);
        QCOMPARE(midi::writeSmf(midi::SmfFile{1, 480, {stem.tracks[0]}}), midi::writeSmf(midi::SmfFile{1, 480, {songConductor.tracks[0]}}));
        QCOMPARE(stem.tracks[1].events.back().tick, songFile.tracks[0].events.back().tick);
        auto checklist = readFile(dir / "daw_import_checklist.md");
        QVERIFY(checklist.find("120") != std::string::npos);
        QVERIFY(checklist.find("4/4") != std::string::npos);
        QVERIFY(checklist.find("01-Lead.mid") != std::string::npos);
        QVERIFY(checklist.find("C#1") != std::string::npos);   // keyswitch 25, middle C = C4
        QVERIFY(checklist.find("C#0") != std::string::npos);   // same key, Ableton naming
        QVERIFY(checklist.find("cc:11") != std::string::npos);
        QVERIFY(checklist.find("pending") != std::string::npos);
        QCOMPARE(checklist, dawImportChecklist(meta));
        // Existing destination refused, never overwritten.
        auto again = exportProductionMidi(c, tmp.path().toStdString(), o);
        QVERIFY(!again.ok());
        QCOMPARE(again.error().code, std::string("production.exists"));
    }
    void deterministicExcludeMutedAndNoPartialOutput() {
        QTemporaryDir a, b;
        auto c = fixture();
        auto o = withMap("keyswitch-basic");
        o.name = "same";
        auto ra = exportProductionMidi(c, a.path().toStdString(), o);
        auto rb = exportProductionMidi(c, b.path().toStdString(), o);
        QVERIFY(ra.ok() && rb.ok());
        for (const auto& f : ra.value().files)
            QCOMPARE(readFile(pathFromUtf8(ra.value().directory) / pathFromUtf8(f)), readFile(pathFromUtf8(rb.value().directory) / pathFromUtf8(f)));
        QTemporaryDir m;
        o.excludeMuted = true;
        auto rm = exportProductionMidi(c, m.path().toStdString(), o);
        QVERIFY(rm.ok());
        QCOMPARE(rm.value().stems, 3);
        QCOMPARE(rm.value().excluded, 2);
        auto meta = rm.value().metadata;
        QCOMPARE(meta["stems"].asArray()[4]["excluded"].asString(), std::string("muted"));
        // MG-1390: the song file leaves the muted track out too (it kept every track before, 6 with the conductor track).
        QCOMPARE(meta["song"]["tracks"].asInt(), std::int64_t(5));
        QCOMPARE(meta["stems"].asArray()[3]["excluded"].asString(), std::string("empty"));
        auto song = [](const ProductionResult& r) {
            const std::string b = readFile(pathFromUtf8(r.directory) / "same.mid");
            return midi::readSmf(std::vector<std::uint8_t>(b.begin(), b.end()));
        };
        const auto all = song(ra.value());
        const auto kept = song(rm.value());
        QVERIFY(all.ok() && kept.ok());
        QCOMPARE(all.value().tracks.size(), std::size_t(6));
        QCOMPARE(kept.value().tracks.size(), std::size_t(5));
        for (std::size_t i = 0; i < 5; ++i) {  // the muted pad is the last track: the others keep their events and end
            QCOMPARE(kept.value().tracks[i].events.size(), all.value().tracks[i].events.size());
            QCOMPARE(kept.value().tracks[i].events.back().tick, all.value().tracks[i].events.back().tick);
        }
        // A muted track without music carries the reason "muted" with the option and "empty" without it.
        auto quiet = fixture();
        quiet.tracks[3].muted = true;
        const auto on = buildProductionSmf(quiet, o);
        QVERIFY(on.ok());
        QCOMPARE(on.value().stems[3].excluded, std::string("muted"));
        QCOMPARE(songFileSmf(on.value(), o).tracks.size(), std::size_t(4));
        auto off = o;
        off.excludeMuted = false;
        const auto plain = buildProductionSmf(quiet, off);
        QVERIFY(plain.ok());
        QCOMPARE(plain.value().stems[3].excluded, std::string("empty"));
        QCOMPARE(songFileSmf(plain.value(), off).tracks.size(), std::size_t(6));
        // Every track with music muted: refused, nothing is written.
        QTemporaryDir silent;
        auto hush = fixture();
        for (auto& t : hush.tracks) t.muted = !t.notes.empty();
        QCOMPARE(exportProductionMidi(hush, silent.path().toStdString(), o).error().code, std::string("production.empty"));
        QVERIFY(fs::is_empty(pathFromUtf8(silent.path().toStdString())));
        // Failure leaves nothing behind.
        QTemporaryDir f;
        auto bad = fixture();
        bad.tracks[0].notes.push_back(note(9, 2400, 25, Articulation::Staccato));
        auto rf = exportProductionMidi(bad, f.path().toStdString(), withMap("keyswitch-basic"));
        QVERIFY(!rf.ok());
        QVERIFY(fs::is_empty(pathFromUtf8(f.path().toStdString())));
        QCOMPARE(exportProductionMidi(c, (fs::path(pathFromUtf8(f.path().toStdString())) / "missing").string(), {}).error().code, std::string("production.no_parent"));
        // MG-1520: with createFolders a failed write removes the folders it made and no other one.
        const fs::path base = pathFromUtf8(f.path().toStdString());
        fs::create_directory(base / "mine");
        ProductionOptions make;
        make.createFolders = true;
        make.failAfterFile = "stems.json";
        QCOMPARE(exportProductionMidi(c, (base / "mine" / "a" / "b").string(), make).error().code, std::string("production.io"));
        QVERIFY(fs::exists(base / "mine"));
        QVERIFY(fs::is_empty(base / "mine"));
        make.failAfterFile.clear();
        QVERIFY(exportProductionMidi(c, (base / "mine" / "a" / "b").string(), make).ok());
        QVERIFY(fs::exists(base / "mine" / "a" / "b"));
        fs::remove_all(base / "mine");
        // A made folder that something else has put a file into meanwhile stays, with the file: the file comes after the
        // folders were made and before the export fails and clears up.
        const fs::path shared = base / "shared";
        make.failAfterFile = "stems.json";
        make.beforeFailure = [&] { std::ofstream(shared / "other.txt") << "mine"; };
        const auto failed = exportProductionMidi(c, (shared / "b").string(), make);
        QVERIFY(!failed.ok());
        QCOMPARE(failed.error().code, std::string("production.io"));
        QVERIFY(fs::exists(shared / "other.txt"));
        QVERIFY(!fs::exists(shared / "b"));
        fs::remove_all(shared);
        Composition none;
        QCOMPARE(exportProductionMidi(none, f.path().toStdString(), {}).error().code, std::string("production.empty"));
    }
    // Reference export of the articulation fixture for the independent oracle (oracle.production_midi_fixture).
    // MG-3555: the clips of all sections, the text of --clips, and the clip files named before the export.
    void sectionClipsAndClipText() {
        auto c = fixture();
        c.sections = {{"chorus", "chorus", 0, 1, 0.5, 0.5, false}, {"Chorus", "chorus", 1, 1, 0.5, 0.5, false},
                      {"", "custom", 2, 1, 0.5, 0.5, false}, {"chorus 2", "custom", 3, 1, 0.5, 0.5, false}, {"gap", "custom", 4, 0, 0.5, 0.5, false}};
        const auto all = sectionClips(c);
        QCOMPARE(all.size(), std::size_t(4));  // the section of zero bars gives none
        QCOMPARE(all[0].name, std::string("chorus"));
        QCOMPARE(all[1].name, std::string("Chorus 3"));  // capital letters give the same folder; "chorus 2" is another section's name
        QCOMPARE(all[2].name, std::string("section"));
        QCOMPARE(all[3].name, std::string("chorus 2"));
        QCOMPARE(all[1].startBar, 2);
        QCOMPARE(all[1].bars, 1);
        // The text of --clips.
        auto parsed = parseClips(" chorus 2 , hook=2-3", c);
        QVERIFY(parsed.ok());
        QCOMPARE(parsed->size(), std::size_t(2));
        QCOMPARE(parsed->at(0).startBar, 4);
        QCOMPARE(parsed->at(1).name, std::string("hook"));
        QCOMPARE(parsed->at(1).startBar, 2);
        QCOMPARE(parsed->at(1).bars, 2);
        QCOMPARE(parseClips("all", c)->size(), std::size_t(4));
        for (const char* empty : {"", " ", "chorus,", ",chorus", "chorus,,hook=1-2"})
            QCOMPARE(parseClips(empty, c).error().code, std::string("production.clip_text"));
        const auto unknown = parseClips("bridge", c);
        QCOMPARE(unknown.error().code, std::string("production.clip_range"));
        QVERIFY(unknown.error().message.find("chorus, Chorus 3, section, chorus 2") != std::string::npos);
        for (const char* bad : {"hook=3-2", "hook=0-2", "=1-2", "hook=a-2", "hook=1"})
            QCOMPARE(parseClips(bad, c).error().code, std::string("production.clip_range"));
        Composition none = fixture();
        none.sections.clear();
        QCOMPARE(parseClips("all", none).error().code, std::string("production.clip_range"));
        QCOMPARE(parseClips("hook=1-2", none)->size(), std::size_t(1));
        c.sections.push_back({"a=1-2", "custom", 5, 1, 0.5, 0.5, false});  // a name that reads like a range: the section is meant
        QCOMPARE(parseClips("a=1-2", c)->at(0).startBar, 6);
        // A range after the last bar, and the same clip twice, are refused by the export and by the list of files alike.
        ProductionOptions o;
        o.clips = parseClips("chorus,chorus", c).value();
        const auto built = buildProductionSmf(c, o).value();
        QCOMPARE(productionClips(c, built, o).error().code, std::string("production.clip_range"));
        o.clips = parseClips("late=6-99", c).value();
        QCOMPARE(productionClips(c, built, o).error().code, std::string("production.clip_range"));
        QTemporaryDir d;
        QCOMPARE(exportProductionMidi(c, d.path().toStdString(), o).error().code, std::string("production.clip_range"));
        QVERIFY(fs::is_empty(pathFromUtf8(d.path().toStdString())));
        // The files named before the export are the files written.
        o.clips = parseClips("all", c).value();
        o.name = "named";
        const auto listed = productionClips(c, built, o);
        QVERIFY(listed.ok());
        auto r = exportProductionMidi(c, d.path().toStdString(), o);
        QVERIFY2(r.ok(), r.ok() ? "" : r.error().message.c_str());
        QCOMPARE(listed->size(), r->clips.size());
        for (std::size_t i = 0; i < listed->size(); ++i) {
            QVERIFY(listed->at(i).files == r->clips[i].files);
            QVERIFY(listed->at(i).empty == r->clips[i].empty);
        }
        QVERIFY(!r->clips.front().files.empty());
        const auto preview = clipPreview(c, o);
        QVERIFY(preview.ok() && preview->find("clip \"Chorus 3\" bars=2-2") != std::string::npos);
        ProductionOptions plain;
        QCOMPARE(clipPreview(c, plain).value(), std::string());  // nothing without clips
    }
    void writeReferenceExportForOracle() {
        fs::path ref = fs::path(pathFromUtf8(MG_ARTIFACT_DIR)) / "production_ref";
        std::error_code ec;
        fs::remove_all(ref, ec);
        fs::create_directories(ref, ec);
        QVERIFY(!ec);
        auto c = fixture();
        QVERIFY(saveProject(pathToUtf8(ref / "fixture.mgproj"), c).ok());
        auto o = withMap("keyswitch-basic");
        o.lanes = parseControllerLanes(fixtureText("lanes_expression.json"), c).value();
        o.name = "fixture";
        auto r = exportProductionMidi(c, pathToUtf8(ref), o);
        QVERIFY2(r.ok(), r.ok() ? "" : r.error().message.c_str());
    }
    void controllerArticulationConflict() {
        auto c = fixture();
        c.tracks[0].controls.push_back({0, ControlType::ControlChange, 20, 5});  // the lead already uses controller 20
        auto p = buildProductionSmf(c, withMap("cc-basic"));
        QVERIFY(!p.ok());
        QCOMPARE(p.error().code, std::string("articulation.controller_conflict"));
        QVERIFY(p.error().message.find("Lead") != std::string::npos);
    }
    void stemNamesUniqueAndSafe() {
        QTemporaryDir tmp;
        auto c = fixture();
        c.tracks[0].name = "Dup";
        c.tracks[1].name = "Dup";
        c.tracks[2].name = "";               // falls back to the role name
        c.tracks[4].name = "..\\evil/../x:*";  // unsafe characters and traversal
        c.tracks[4].muted = false;
        auto r = exportProductionMidi(c, tmp.path().toStdString(), {});
        QVERIFY2(r.ok(), r.ok() ? "" : r.error().message.c_str());
        std::set<std::string> names;
        for (const auto& f : r.value().files) {
            QVERIFY(names.insert(f).second);
            QVERIFY(f.find("..") == std::string::npos);
            if (f.rfind("stems/", 0) == 0) {
                const auto leaf = f.substr(6);
                QVERIFY(leaf.find_first_of("\\/:*?\"<>|") == std::string::npos);
                QVERIFY(fs::exists(pathFromUtf8(r.value().directory) / "stems" / pathFromUtf8(leaf)));
            }
        }
        QVERIFY(names.count("stems/01-Dup.mid") && names.count("stems/02-Dup.mid"));
        QVERIFY(names.count("stems/03-drums.mid"));
        int stemFiles = 0;
        for ([[maybe_unused]] const auto& e : fs::directory_iterator(pathFromUtf8(r.value().directory) / "stems")) ++stemFiles;
        QCOMPARE(stemFiles, 4);
    }
    void namesTables() {
        QCOMPARE(gmProgramName(0), std::string("Acoustic Grand Piano"));
        QCOMPARE(gmProgramName(33), std::string("Electric Bass (finger)"));
        QCOMPARE(gmProgramName(127), std::string("Gunshot"));
        QCOMPARE(gmProgramName(128), std::string("unknown"));
        QCOMPARE(keyName(60, 4), std::string("C4"));
        QCOMPARE(keyName(60, 3), std::string("C3"));
        QCOMPARE(keyName(24, 4), std::string("C1"));
        QCOMPARE(keyName(0, 4), std::string("C-1"));
        QCOMPARE(keyName(0, 3), std::string("C-2"));
        QCOMPARE(keyName(127, 4), std::string("G9"));
    }
};

MG_QTEST_GUILESS_MAIN(test_production_midi, TestProductionMidi)
#include "test_production_midi.moc"
