// MG-4140 mcp.lanes_pressure: a song with key pressure, exported to lanes by the command `midigenesis lanes export` and by the
// MCP tool export.lanes with a layout whose kick lane maps 36 to 24 and whose guitar lane has a range and a key switch. Both
// files are equal; read back, the kick track presses key 24 and never 36. Without a map, and for the song without pressure,
// the file has the bytes of the base build fb5dd0b012 (FR-003).
//   mg_core_tests mcp_lanes_pressure_check <midigenesis> <scratch folder> <tests/fixtures/lanes>
#include "mcp_workspace_fixture.h"
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/lane_export.h"
#include "midigenesis/midi/smf.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using mgtest::args;

// SHA-256 of `lanes export` by the base build fb5dd0b012 (the batch P gate programs in MidiGenesis-tmp/studio-fb5dd0b012/bin,
// run once on 2026-12-22 with the same commands as below): pressure-kick.mgl to industrial-26 without a map, and
// pressure-kick-quiet.mgl (the same song without pressure) to the layout with the map, the range and the key switch. The
// base build's export of pressure-kick.mgl to that layout (pressure left on key 36) had kBaseMappedWrong.
const char* kBaseNoMap = "e9a42fe61a02dde46aec707d5f7ef07d32619077569878f6b9aeb08873ff3b0c";
const char* kBaseNoPressureMapped = "ad2e5a799f2427ff3a3d645b820eb7640050b8b83d23f78f1b365ffb9068d0d8";
const char* kBaseMappedWrong = "45e000e358f381c95a820b3740d0bf662a79ddca2659d0aded83fa314f10b836";

std::vector<std::uint8_t> fromBase64(const std::string& s) {
    std::vector<std::uint8_t> out;
    int bits = 0, value = 0;
    for (const char ch : s) {
        int v = -1;
        if (ch >= 'A' && ch <= 'Z') v = ch - 'A';
        else if (ch >= 'a' && ch <= 'z') v = ch - 'a' + 26;
        else if (ch >= '0' && ch <= '9') v = ch - '0' + 52;
        else if (ch == '+') v = 62;
        else if (ch == '/') v = 63;
        if (v < 0) continue;  // '=' and line ends
        value = (value << 6) | v;
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            out.push_back(static_cast<std::uint8_t>((value >> bits) & 0xFF));
        }
    }
    return out;
}

// What one track of the written file holds: key pressure per key (values in order) and the keys of its notes.
struct TrackRead {
    std::map<int, std::vector<int>> pressure;
    std::map<int, int> notes;
};
std::vector<TrackRead> readTracks(const std::vector<std::uint8_t>& bytes) {
    std::vector<TrackRead> out;
    const auto smf = midi::readSmf(bytes);
    if (!smf.ok()) return out;
    for (const auto& t : smf.value().tracks) {
        TrackRead r;
        for (const auto& e : t.events) {
            if (e.isMeta() || e.isSysEx() || e.data.size() < 2) continue;
            if (e.kind() == 0xA0) r.pressure[e.data[0]].push_back(e.data[1]);
            if (e.kind() == 0x90 && e.data[1] > 0) ++r.notes[e.data[0]];
        }
        out.push_back(std::move(r));
    }
    return out;
}
// FR-001 read back: the track that plays the moved kick (key 24) has the pressure of key 36 (40, 90) on 24, none on 36, and
// the pressure of key 38 (70) on 38.
bool kickPressureFollows(const std::vector<TrackRead>& tracks) {
    int found = 0;
    for (const auto& t : tracks) {
        if (!t.notes.count(24)) continue;
        ++found;
        const auto on = [&](int key) { const auto i = t.pressure.find(key); return i == t.pressure.end() ? std::vector<int>{} : i->second; };
        if (t.notes.count(36) || on(24) != std::vector<int>{40, 90} || !on(36).empty() || on(38) != std::vector<int>{70}) return false;
    }
    return found == 1;
}
std::string fileText(const std::filesystem::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}
}  // namespace

MG_TEST_MAIN_ARGS(mcp_lanes_pressure_check, int argc, char** argv) {
    CHECK(argc == 4);
    const std::string exe = argv[1];
    const std::filesystem::path work = argv[2];
    const std::filesystem::path fixtures = argv[3];
    std::filesystem::remove_all(work);
    std::filesystem::create_directories(work);
    const auto cli = [&](const std::vector<std::string>& a) {
        auto run = platform::runCommand(exe, a);
        if (run.exitCode != 0) std::fprintf(stderr, "midigenesis %s: %s%s\n", a[0].c_str(), run.out.c_str(), run.err.c_str());
        return run.exitCode == 0;
    };
    const auto path = [&](const char* name) { return (work / name).string(); };
    const auto bytesOf = [&](const char* name) {
        const auto b = midi::readFileBytes(path(name));
        return b.ok() ? b.value() : std::vector<std::uint8_t>{};
    };

    // The person's way: compile the two songs, copy the shipped layout and set the kick's map, the guitar's range and a key switch.
    const std::string song = (fixtures / "pressure-kick.mgl").string(), quiet = (fixtures / "pressure-kick-quiet.mgl").string();
    CHECK(cli({"mgl", "compile", song, "--out", path("k.mid"), "--project", path("k.mgproj")}));
    CHECK(cli({"mgl", "compile", quiet, "--out", path("q.mid"), "--project", path("q.mgproj")}));
    CHECK(cli({"lanes", "copy", "industrial-26", "--out", path("my.json"), "--name", "pressure-test"}));
    CHECK(cli({"lanes", "set", path("my.json"), "--lane", "1", "--map", "36=24"}));
    CHECK(cli({"lanes", "set", path("my.json"), "--lane", "12", "--range", "E1-E5", "--switches", "14:normal:Open:"}));

    // Lane 1 (Kick) takes KIT and lane 12 (Guitar left chug) takes GTR in this layout.
    const auto project = loadProject(path("k.mgproj"));
    CHECK(project.ok());
    const auto plain = exporter::buildLaneSong(project.value(), exporter::shippedLayout("industrial-26").value());
    CHECK(plain.ok());
    const auto& lanes = plain.value().lanes;
    CHECK(lanes[0].track >= 0 && lanes[0].parts == std::vector<std::size_t>{1} && lanes[11].track >= 0 && lanes[11].parts == std::vector<std::size_t>{2});

    // AC-2: the command and the tool write the same file.
    CHECK(cli({"lanes", "export", path("k.mgproj"), "--layout", path("my.json"), "--out", path("cli.mid")}));
    const auto written = bytesOf("cli.mid");
    CHECK(!written.empty());
    mgtest::McpWorkspaceFixture f({{"song.mgl", fileText(song)}});
    f.setExportAllowed(true);
    const auto o = f.open("song.mgl");
    const auto tool = f.call("export.lanes", args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}, {"layout", Json(fileText(work / "my.json"))}}));
    CHECK(!tool.isError);
    CHECK(fromBase64(tool.structured["base64"].asString()) == written);

    // AC-1 read back: pressure on the moved key; the key switch is written; the low D is counted out of range.
    const auto tracks = readTracks(written);
    CHECK(kickPressureFollows(tracks));
    int switches = 0;
    for (const auto& t : tracks) switches += t.notes.count(14) ? t.notes.at(14) : 0;
    CHECK(switches == 1);
    int outOfRange = -1;
    for (const auto& l : tool.structured["lane_report"]["lanes"].asArray())
        if (l["lane"].asInt() == 12) outOfRange = static_cast<int>(l["out_of_range"].asInt(-1));
    CHECK(outOfRange == 1);
    CHECK(sha256Hex(written) != kBaseMappedWrong);  // the base build left the pressure on key 36

    // PF-2: the same file with the kick's pressure put back on key 36 (today's order) is rejected.
    auto planted = written;
    {
        const auto smf = midi::readSmf(planted);
        CHECK(smf.ok());
        auto file = smf.value();
        for (auto& t : file.tracks) {
            bool kick = false;
            for (const auto& e : t.events) kick = kick || (!e.isMeta() && !e.isSysEx() && e.kind() == 0x90 && e.data.size() > 1 && e.data[0] == 24);
            if (!kick) continue;
            for (auto& e : t.events)
                if (!e.isMeta() && !e.isSysEx() && e.kind() == 0xA0 && e.data[0] == 24) e.data[0] = 36;
        }
        planted = midi::writeSmf(file);
    }
    CHECK(!kickPressureFollows(readTracks(planted)));

    // AC-3 / FR-003: without a map, and for the song without pressure with the map, the bytes are those of the base build.
    CHECK(cli({"lanes", "export", path("k.mgproj"), "--layout", "industrial-26", "--out", path("plain.mid")}));
    CHECK(cli({"lanes", "export", path("q.mgproj"), "--layout", path("my.json"), "--out", path("quiet.mid")}));
    const auto noMap = bytesOf("plain.mid"), quietMapped = bytesOf("quiet.mid");
    CHECK(!noMap.empty() && !quietMapped.empty());
    std::printf("no map: %s\nno pressure, mapped: %s\n", sha256Hex(noMap).c_str(), sha256Hex(quietMapped).c_str());
    CHECK(sha256Hex(noMap) == kBaseNoMap);
    CHECK(sha256Hex(quietMapped) == kBaseNoPressureMapped);
    // PF-3: one changed byte is caught by the same comparison.
    auto flipped = noMap;
    flipped[flipped.size() / 2] ^= 0x01;
    CHECK(sha256Hex(flipped) != kBaseNoMap);

    std::printf("mcp_lanes_pressure_check: OK\n");
    return 0;
}
