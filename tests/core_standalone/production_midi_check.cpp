// MG-295 production MIDI check (Qt-free, every preset including core-only). Written before the implementation.
// Exports a generated piece with the keyswitch profile and controller lanes, re-reads every file, checks the
// default byte identity, a negative map, and prints the export time of a 64-bar piece (plan bound: 1 s).
#include "mg_test_main.h"
#include "mg_temp_dir.h"
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <string>

#include "midigenesis/core/fs.h"
#include "midigenesis/export/production_midi.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/midi/smf.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::exporter;
namespace fs = std::filesystem;

MG_TEST_MAIN(production_midi_check) {
    gen::ComposeRequest r;
    r.preset = "synthwave";
    r.seed = 295;
    r.form = "intro:8,verse:16,chorus:16,bridge:8,chorus:16";  // 64 bars
    auto song = gen::composeSong(r);
    CHECK(song.ok());
    const Composition& c = song.value();
    CHECK(c.totalBars() == 64);

    auto def = buildProductionSmf(c, {});
    CHECK(def.ok());
    CHECK(midi::writeSmf(def.value().song) == midi::writeSmf(midi::compositionToSmf(c)));

    ProductionOptions o;
    auto map = parseArticulationMap(R"({"format":"mg.articulation_map","version":1,"id":"low","articulations":{"normal":{"mode":"keyswitch","pitch":0},"staccato":{"mode":"keyswitch","pitch":1},"legato":{"mode":"keyswitch","pitch":2},"accent":{"mode":"keyswitch","pitch":3}}})", c.timeMap.ppq());
    CHECK(map.ok());
    o.articulation = map.value();
    auto lanes = parseControllerLanes(R"({"format":"mg.controller_lanes","version":1,"lanes":[{"track":1,"target":"cc:11","interpolation":"linear","points":[{"bar":1,"value":20},{"bar":9,"value":110}]}]})", c);
    CHECK(lanes.ok());
    o.lanes = lanes.value();
    o.name = "core_check";

    fs::path work = fs::temp_directory_path() / "mg_production_midi_check";
    const mgtest::TempGuard tempGuard(work);  // chore C49: removed on every exit, MG_KEEP_TEMP=1 keeps it
    std::error_code ec;
    fs::remove_all(work, ec);
    fs::create_directories(work, ec);
    CHECK(!ec);
    auto t0 = std::chrono::steady_clock::now();
    auto res = exportProductionMidi(c, pathToUtf8(work), o);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
    if (!res) std::fprintf(stderr, "%s: %s\n", res.error().code.c_str(), res.error().message.c_str());
    CHECK(res.ok());
    int notes = 0;
    for (const auto& f : res.value().files) {
        if (f.size() < 4 || f.substr(f.size() - 4) != ".mid") continue;
        auto bytes = midi::readFileBytes(pathToUtf8(fs::path(pathFromUtf8(res.value().directory)) / pathFromUtf8(f)));
        CHECK(bytes.ok());
        auto smf = midi::readSmf(bytes.value());
        CHECK(smf.ok());
        CHECK(smf.value().tracks.size() >= 2);
        if (f.rfind("stems/", 0) == 0)
            for (const auto& e : smf.value().tracks[1].events) notes += (!e.isMeta() && e.kind() == 0x90 && e.data[1] > 0) ? 1 : 0;
    }
    int expected = 0;
    for (const auto& t : c.tracks) expected += static_cast<int>(t.notes.size());
    CHECK(notes == expected + res.value().keyswitches);
    CHECK(res.value().laneEvents > 0);
    auto bad = parseArticulationMap(R"({"format":"mg.articulation_map","version":1,"id":"x","articulations":{"legato":{"mode":"cc","controller":121,"value":1}}})", 480);
    CHECK(!bad.ok() && bad.error().code == "artmap.reserved_controller");
    fs::remove_all(work, ec);
    std::printf("production_midi_check: OK stems=%d keyswitches=%d lane_events=%d export_ms=%lld\n", res.value().stems,
                res.value().keyswitches, res.value().laneEvents, static_cast<long long>(ms));
    return 0;
}
