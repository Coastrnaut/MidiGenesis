// Qt-free check of the planned MIDI export (MG-3591, export/export_planned.h; contract
// specs/3591-mg-3591-lane-channel-wiring/contracts/export-planned.md). Links only mg_core.
//   SC-001  songs that fit their document channels are written byte-identically to compositionToSmf: composed songs of
//           several presets, and every MIDI fixture under the fixture folder that plans on one port (imported, so its
//           source routes are replayed). Holdout folders are never read.
//   rows    32 lanes on one port refused naming every lane left over, on three ports three files named -port1..3 with
//           ids, names and locks unchanged (FR-008), two ports allowed but one used keeps the plain name, invalid ports
//           and channels refused.
//   SC-002  no written file holds two incompatible lanes on one channel.
//   FR-005  import records source port (FF 21, else 0) and channel; replay gives the imported song's canonical hash
//           (synthetic two-port file, funk 002 and industrial 035 charts), shares of the source included (amendment A8).
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/core/lanes.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/score.h"
#include "midigenesis/export/channel_plan.h"
#include "midigenesis/export/export_planned.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/midi/smf.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::exporter;

namespace {

constexpr Tick kBar = 1920;

bool contains(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

std::vector<std::uint8_t> canonical(const Composition& c) { return midi::writeSmf(midi::compositionToSmf(c)); }

Note note(Composition& c, Tick start, Tick duration, int pitch) {
    Note n;
    n.id = c.allocateId();
    n.start = start;
    n.duration = duration;
    n.pitch = pitch;
    return n;
}

// MG-3584's 32 lanes: Kit, Bass, two Guitars, two Horns, lanes 6 and 20 empty, 31 melodic lanes with different instruments.
Composition lanes32() {
    Composition c;
    c.title = "lanes 32";
    std::vector<LaneSpec> specs;
    for (int k = 1; k <= 32; ++k) {
        std::string name = "Lane " + std::to_string(k);
        TrackRole role = TrackRole::Other;
        if (k == 1) { name = "Kit"; role = TrackRole::Drums; }
        if (k == 2) { name = "Bass"; role = TrackRole::Bass; }
        if (k == 3 || k == 4) name = "Guitar";
        if (k == 31 || k == 32) name = "Horn";
        specs.push_back({name, role, k == 1 ? 0 : k});
    }
    if (!declareLanes(c, specs).ok()) return c;
    for (std::size_t i = 0; i < c.tracks.size(); ++i) {
        if (i == 5 || i == 19) continue;
        c.tracks[i].notes.push_back(note(c, 0, kBar / 2, i == 0 ? 36 : 40 + static_cast<int>(i)));
    }
    c.tracks[1].locked = true;
    c.tracks[31].locked = true;
    return c;
}

// SC-002: within each written file no two lanes on one channel may change each other's sound.
int noIncompatibleSharing(const PlannedExport& e) {
    for (const auto& f : e.files) {
        std::map<int, std::vector<const Track*>> byChannel;
        for (const auto& t : f.song.tracks) byChannel[t.channel].push_back(&t);
        for (const auto& [ch, list] : byChannel)
            for (std::size_t i = 0; i < list.size(); ++i)
                for (std::size_t k = i + 1; k < list.size(); ++k) CHECK(lanesCompatible(*list[i], *list[k]));
    }
    return 0;
}

int composedSongsUnchanged() {
    int checked = 0;
    for (const char* preset : {"progressive_trance", "lofi_hiphop", "funk", "ambient", "metal", "jazz_ballad"}) {
        gen::ComposeRequest r;
        r.preset = preset;
        r.seed = 7;
        auto song = gen::composeSong(r);
        if (!song.ok()) continue;  // a preset this build does not ship
        auto planned = exportMidiPlanned(song.value(), "song.mid");
        CHECK(planned.ok());
        CHECK(planned.value().files.size() == 1 && planned.value().files[0].name == "song.mid");
        CHECK(planned.value().files[0].bytes == canonical(song.value()));
        CHECK(!planned.value().sourceRoutesKept);
        CHECK(noIncompatibleSharing(planned.value()) == 0);
        ++checked;
    }
    CHECK(checked >= 2);
    std::printf("export_planned_check: composed songs unchanged=%d\n", checked);
    return 0;
}

int fixturesUnchanged(const std::filesystem::path& root) {
    namespace fs = std::filesystem;
    int identical = 0, refused = 0, unreadable = 0;
    std::error_code ec;
    for (auto it = fs::recursive_directory_iterator(root, ec); it != fs::recursive_directory_iterator(); it.increment(ec)) {
        if (ec) break;
        std::string lower = it->path().generic_string();
        std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
        if (it->is_directory() && contains(lower, "holdout")) { it.disable_recursion_pending(); continue; }
        if (!it->is_regular_file() || (it->path().extension() != ".mid" && it->path().extension() != ".midi")) continue;
        auto bytes = midi::readFileBytes(it->path().string());
        if (!bytes.ok()) { ++unreadable; continue; }
        auto file = midi::readSmf(bytes.value());
        if (!file.ok()) { ++unreadable; continue; }
        midi::ImportReport report;
        auto song = midi::smfToComposition(file.value(), report);
        if (!song.ok()) { ++unreadable; continue; }
        auto planned = exportMidiPlanned(song.value(), "song.mid");
        if (!planned.ok()) {
            if (planned.error().code != "export.channels.needs_ports" && planned.error().code != "export.channels.invalid") {
                std::fprintf(stderr, "%s: %s\n", it->path().string().c_str(), planned.error().message.c_str());
                return 1;
            }
            ++refused;  // the source file itself puts incompatible tracks on one channel
            continue;
        }
        if (planned.value().files.size() != 1 || planned.value().files[0].bytes != canonical(song.value())) {
            std::fprintf(stderr, "changed by the plan: %s\n", it->path().string().c_str());
            return 1;
        }
        // SC-002 on the plan's own placement: with routes off nothing incompatible shares a channel
        auto placed = exportMidiPlanned(song.value(), "song.mid", {32, false});
        CHECK(placed.ok() && noIncompatibleSharing(placed.value()) == 0);
        ++identical;
    }
    CHECK(identical >= 10);
    std::printf("export_planned_check: fixtures identical=%d refused=%d unreadable=%d\n", identical, refused, unreadable);
    return 0;
}

int contractRows() {
    const Composition song = lanes32();
    CHECK(song.tracks.size() == 32);
    // one port: refused, every lane that did not fit named, nothing made
    auto one = exportMidiPlanned(song, "out/song.mid");
    CHECK(!one.ok() && one.error().code == "export.channels.needs_ports");
    CHECK(contains(one.error().message, "need 3 ports") && contains(one.error().message, "'Horn' (id "));
    auto two = exportMidiPlanned(song, "out/song.mid", {2, std::nullopt});
    CHECK(!two.ok() && two.error().code == "export.channels.needs_ports");
    // three ports: three files, ids, names, empty lanes and locks unchanged in song order
    auto three = exportMidiPlanned(song, "out/song.mid", {3, std::nullopt});
    CHECK(three.ok());
    const auto& e = three.value();
    CHECK(e.plan.ports == 3 && e.files.size() == 3 && e.portsAllowed == 3 && !e.sourceRoutesKept);
    CHECK(e.files[0].name == "out/song-port1.mid" && e.files[1].name == "out/song-port2.mid" && e.files[2].name == "out/song-port3.mid");
    std::vector<Track> joined;
    for (const auto& f : e.files) joined.insert(joined.end(), f.song.tracks.begin(), f.song.tracks.end());
    CHECK(joined.size() == 32);
    for (std::size_t i = 0; i < 32; ++i) {
        CHECK(joined[i].id == song.tracks[i].id && joined[i].name == song.tracks[i].name);
        CHECK(joined[i].locked == song.tracks[i].locked && joined[i].notes.size() == song.tracks[i].notes.size());
    }
    for (const auto& f : e.files) CHECK(f.bytes == canonical(f.song) && f.sha256 == sha256Hex(f.bytes));
    CHECK(noIncompatibleSharing(e) == 0);
    // the report names every lane's route and the files
    const auto lines = plannedExportReportLines(e);
    CHECK(lines.size() == 1 + 32 + e.plan.shares.size() + 3);
    CHECK(lines[0] == "channel_plan: ports_used=3 ports_allowed=3 source_routes=off");
    CHECK(contains(lines.back(), "port_file: 3 out/song-port3.mid"));
    const Json j = plannedExportReportJson(e);
    CHECK(j["schema"].asString() == "mg.planned_export" && j["ports_used"].asInt() == 3 && j["routes"].asArray().size() == 32);
    CHECK(j["routes"].asArray()[0]["channel"].asInt() == 10);  // the kit on the drum channel, counted from 1
    // two ports allowed, one used: the plain name
    Composition small;
    small.title = "small";
    CHECK(declareLanes(small, {{"Bass", TrackRole::Bass, 33}, {"Keys", TrackRole::Other, 4}}).ok());
    auto wide = exportMidiPlanned(small, "small.mid", {2, std::nullopt});
    CHECK(wide.ok() && wide.value().plan.ports == 1 && wide.value().files.size() == 1 && wide.value().files[0].name == "small.mid");
    // invalid ports and channels
    auto zero = exportMidiPlanned(small, "small.mid", {0, std::nullopt});
    CHECK(!zero.ok() && zero.error().code == "export.channels.invalid");
    Composition bad = small;
    bad.tracks[0].channel = 16;
    auto badChannel = exportMidiPlanned(bad, "small.mid");
    CHECK(!badChannel.ok() && badChannel.error().code == "export.channels.invalid");
    // names: ".midi" kept, no extension gets ".mid"
    CHECK(portFileName("a/b.MIDI", 0) == "a/b-port1.MIDI" && portFileName("plain", 1) == "plain-port2.mid");
    return 0;
}

// A format 1 file: track 1 tempo, track 2 (no port meta) channel 1 piano, track 3 port meta 1, channel 1 bass.
midi::RawEvent rawMeta(std::uint8_t type, std::vector<std::uint8_t> data) {
    midi::RawEvent e;
    e.status = 0xFF;
    e.metaType = type;
    e.data = std::move(data);
    return e;
}
midi::RawEvent rawChannel(Tick tick, std::uint8_t status, std::vector<std::uint8_t> data) {
    midi::RawEvent e;
    e.tick = tick;
    e.status = status;
    e.data = std::move(data);
    return e;
}

std::vector<std::uint8_t> twoPortFile() {
    midi::SmfFile f;
    f.format = 1;
    f.division = 480;
    midi::RawTrack conductor;
    conductor.events.push_back(rawMeta(0x51, {0x07, 0xA1, 0x20}));
    conductor.events.push_back(rawMeta(0x2F, {}));
    auto part = [](int port, int program, int pitch, const std::string& name) {
        midi::RawTrack t;
        t.events.push_back(rawMeta(0x03, std::vector<std::uint8_t>(name.begin(), name.end())));
        if (port >= 0) t.events.push_back(rawMeta(0x21, {static_cast<std::uint8_t>(port)}));
        t.events.push_back(rawChannel(0, 0xC0, {static_cast<std::uint8_t>(program)}));
        t.events.push_back(rawChannel(0, 0x90, {static_cast<std::uint8_t>(pitch), 100}));
        t.events.push_back(rawChannel(480, 0x80, {static_cast<std::uint8_t>(pitch), 0}));
        midi::RawEvent end = rawMeta(0x2F, {});
        end.tick = 480;
        t.events.push_back(end);
        return t;
    };
    f.tracks = {conductor, part(-1, 0, 60, "Piano"), part(1, 33, 40, "Bass")};
    return midi::writeSmf(f);
}

Composition importBytes(const std::vector<std::uint8_t>& bytes, bool& ok) {
    ok = false;
    auto file = midi::readSmf(bytes);
    if (!file.ok()) return {};
    midi::ImportReport report;
    auto song = midi::smfToComposition(file.value(), report);
    if (!song.ok()) return {};
    ok = true;
    return song.value();
}

int sourceRoutes(const std::filesystem::path& fixtures) {
    bool ok = false;
    const Composition two = importBytes(twoPortFile(), ok);
    CHECK(ok && two.tracks.size() == 2);
    CHECK(two.tracks[0].sourcePort == 0 && two.tracks[0].sourceChannel == 0);
    CHECK(two.tracks[1].sourcePort == 1 && two.tracks[1].sourceChannel == 0);
    // routes kept by default: one file per source port, each lane on its route
    auto kept = exportMidiPlanned(two, "two.mid", {2, std::nullopt});
    CHECK(kept.ok() && kept.value().sourceRoutesKept && kept.value().files.size() == 2);
    CHECK(kept.value().plan.routes[0].replayed && kept.value().plan.routes[1].replayed && kept.value().plan.routes[1].port == 1);
    CHECK(kept.value().files[1].song.tracks[0].channel == 0);
    // one port allowed: the route on port 2 does not fit
    auto onePort = exportMidiPlanned(two, "two.mid");
    CHECK(!onePort.ok() && onePort.error().code == "export.channels.needs_ports" && contains(onePort.error().message, "'Bass'"));
    // routes off: both on one port, the bass on its own channel
    auto off = exportMidiPlanned(two, "two.mid", {1, false});
    CHECK(off.ok() && !off.value().sourceRoutesKept && off.value().files.size() == 1);
    CHECK(off.value().plan.routes[1].channel != off.value().plan.routes[0].channel);
    // a replayed route that puts two different lanes on one channel, as the source file did: replayed exactly, the
    // share listed in the report (A8)
    Composition shared = two;
    shared.tracks[1].sourcePort = 0;
    auto sharedReplay = exportMidiPlanned(shared, "two.mid");
    CHECK(sharedReplay.ok() && sharedReplay.value().files.size() == 1 && sharedReplay.value().plan.shares.size() == 1);
    CHECK(sharedReplay.value().plan.routes[1].replayed && sharedReplay.value().plan.routes[1].shared);
    CHECK(sharedReplay.value().files[0].bytes == canonical(shared));
    // lead review M2: imported, then the person moves the bass to channel 6: the old route is not replayed, the lane
    // is planned like any other and keeps its new channel, so one port is enough
    Composition moved = two;
    moved.tracks[1].channel = 5;
    auto edited = exportMidiPlanned(moved, "two.mid");
    CHECK(edited.ok() && edited.value().files.size() == 1);
    CHECK(!edited.value().plan.routes[1].replayed && edited.value().plan.routes[1].port == 0 && edited.value().plan.routes[1].channel == 5);
    CHECK(edited.value().plan.routes[0].replayed && edited.value().plan.routes[0].channel == 0);
    CHECK(edited.value().files[0].song.tracks[1].channel == 5);
    Composition allMoved = moved;
    allMoved.tracks[0].channel = 2;
    CHECK(!hasSourceRoutes(allMoved));
    auto none = exportMidiPlanned(allMoved, "two.mid");
    CHECK(none.ok() && !none.value().sourceRoutesKept && none.value().plan.routes[0].channel == 2);
    // the two delivered charts: imported, then replayed, give the imported song's canonical hash
    int charts = 0;
    for (const auto& [file, dialect] : {std::pair{"funk-002.mgchart", chart::Dialect::Funk}, std::pair{"industrial-035.mgchart", chart::Dialect::Industrial}}) {
        auto text = midi::readFileBytes((fixtures / "chart" / file).string());
        CHECK(text.ok());
        auto compiled = chart::compileChart(std::string(text.value().begin(), text.value().end()), dialect);
        CHECK(compiled.ok());
        const Composition imported = importBytes(compiled.value().smf, ok);
        CHECK(ok && !imported.tracks.empty() && hasSourceRoutes(imported));
        for (const auto& t : imported.tracks) CHECK(t.sourcePort == 0 && t.sourceChannel == t.channel);
        auto replay = exportMidiPlanned(imported, "chart.mid");
        if (!replay.ok()) {
            std::fprintf(stderr, "%s: %s\n", file, replay.error().message.c_str());
            return 1;
        }
        CHECK(replay.value().sourceRoutesKept && replay.value().files.size() == 1);
        CHECK(replay.value().files[0].sha256 == sha256Hex(canonical(imported)));
        ++charts;
    }
    CHECK(charts == 2);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(export_planned_check, int argc, char** argv) {
    if (argc == 3 && std::string(argv[1]) == "--write-two-kits") {  // two drum lanes that play one key at once need two ports, with a routing too
        Composition kits;
        if (!declareLanes(kits, {{"Kit", TrackRole::Drums, 0}, {"Second kit", TrackRole::Drums, 0}}).ok()) return 1;
        for (auto& t : kits.tracks) t.notes.push_back(note(kits, 0, kBar / 2, 36));
        return saveProject(argv[2], kits).ok() ? 0 : 1;
    }
    if (argc == 3 && std::string(argv[1]) == "--write-lanes32") {  // the CLI test's input (cli.export_ports)
        const Composition song = lanes32();
        if (std::string(argv[2]).ends_with(".mid"))  // MG-4754: the same lanes as one MIDI file (cli.export_ports_keep)
            return midi::writeFileAtomic(argv[2], midi::writeSmf(midi::compositionToSmf(song))).ok() ? 0 : 1;
        return saveProject(argv[2], song).ok() ? 0 : 1;
    }
    if (argc < 2) {
        std::fprintf(stderr, "usage: export_planned_check <fixture dir> | --write-lanes32 <project> | --write-two-kits <project>\n");
        return 2;
    }
    const std::filesystem::path fixtures = argv[1];
    if (composedSongsUnchanged() != 0) return 1;
    if (fixturesUnchanged(fixtures) != 0) return 1;
    if (contractRows() != 0) return 1;
    if (sourceRoutes(fixtures) != 0) return 1;
    std::printf("export_planned_check: OK\n");
    return 0;
}
