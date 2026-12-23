// MG-4140 mcp.lanes_pressure: a song with key pressure, exported to lanes by the command `midigenesis lanes export` and by the
// MCP tool export.lanes with a layout whose kick lane maps 36 to 24 and whose guitar lane has a range and a key switch. Both
// files are equal; read back, the kick track presses key 24 and never 36. Without a map, and for the song without pressure,
// the file has the bytes of the base build fb5dd0b012 (FR-003).
//   mg_core_tests mcp_lanes_pressure_check <midigenesis> <scratch folder> <tests/fixtures/lanes/pressure-kick.mgl>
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

// SHA-256 of `lanes export` by the base build fb5dd0b012 (the batch P gate binary, copied out of the gate folder), on the
// projects this test writes: the fixture to industrial-26 without a map, and the fixture without its pressure with the map
// layout. Recorded by tasks.md T010; empty until then, and the test says so.
const char* kBaseNoMap = "";
const char* kBaseNoPressureMapped = "";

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
std::string readText(const std::filesystem::path& p) {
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
    std::filesystem::remove_all(work);
    std::filesystem::create_directories(work);
    const std::string text = readText(argv[3]);
    CHECK(!text.empty());

    mgtest::McpWorkspaceFixture f({{"song.mgl", text}});
    f.setExportAllowed(true);
    const auto o = f.open("song.mgl");
    mcp::Session* s = f.ws()->session(o.session);
    CHECK(s);
    const Composition song = s->open.at(o.project).project.score;
    const std::string in = (work / "song.mgproj").string();
    CHECK(saveProject(in, song).ok());

    // The kick lane (the one that plays KIT's key 36) and the guitar lane, found from the plain export.
    const auto plain = exporter::shippedLayout("industrial-26").value();
    const auto before = exporter::buildLaneSong(song, plain);
    CHECK(before.ok());
    int kickLane = 0, guitarLane = 0;
    for (const auto& l : before.value().lanes) {
        if (l.track < 0) continue;
        const Track& t = before.value().song.tracks[static_cast<std::size_t>(l.track)];
        for (const auto& n : t.notes)
            if (n.pitch == 36) kickLane = l.number;
        for (const auto& n : t.notes)
            if (n.pitch == 52) guitarLane = l.number;
    }
    CHECK(kickLane > 0 && guitarLane > 0 && kickLane != guitarLane);

    auto layout = plain;
    layout.lanes[static_cast<std::size_t>(kickLane) - 1].noteMap = {{36, 24}};
    layout.lanes[static_cast<std::size_t>(guitarLane) - 1].range = std::pair{28, 76};
    layout.lanes[static_cast<std::size_t>(guitarLane) - 1].keySwitches = {{14, "Open", Articulation::Normal, ""}};
    const std::string layoutPath = (work / "my.json").string();
    { std::ofstream(layoutPath, std::ios::binary) << exporter::layoutText(layout); }

    const auto exportByCommand = [&](const std::string& songPath, const std::string& layoutArg, const std::string& name) {
        const std::string out = (work / name).string();
        auto run = platform::runCommand(exe, {"lanes", "export", songPath, "--layout", layoutArg, "--out", out});
        if (run.exitCode != 0) std::fprintf(stderr, "lanes export: %s%s\n", run.out.c_str(), run.err.c_str());
        const auto bytes = midi::readFileBytes(out);
        return run.exitCode == 0 && bytes.ok() ? bytes.value() : std::vector<std::uint8_t>{};
    };

    // AC-2: the command and the tool write the same file.
    const auto cli = exportByCommand(in, layoutPath, "cli.mid");
    CHECK(!cli.empty());
    const auto tool = f.call("export.lanes", args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}, {"layout", Json(exporter::layoutText(layout))}}));
    CHECK(!tool.isError);
    const auto mcpBytes = fromBase64(tool.structured["base64"].asString());
    CHECK(mcpBytes == cli);

    // AC-1 read back: pressure on the moved key; the key switch is written; the low D is counted out of range.
    const auto tracks = readTracks(cli);
    CHECK(kickPressureFollows(tracks));
    int switches = 0;
    for (const auto& t : tracks) switches += t.notes.count(14) ? t.notes.at(14) : 0;
    CHECK(switches >= 1);
    int outOfRange = -1;
    for (const auto& l : tool.structured["lane_report"]["lanes"].asArray())
        if (l["lane"].asInt() == guitarLane) outOfRange = static_cast<int>(l["out_of_range"].asInt(-1));
    CHECK(outOfRange == 1);

    // PF-2: the same file with the kick's pressure put back on key 36 (today's order) is rejected.
    auto planted = cli;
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

    // AC-3 / FR-003: without a map, and for the song without pressure, the bytes are those of the base build.
    const auto noMap = exportByCommand(in, "industrial-26", "plain.mid");
    CHECK(!noMap.empty());
    Composition quiet = song;
    for (auto& t : quiet.tracks)
        std::erase_if(t.controls, [](const ControlEvent& e) { return e.type == ControlType::PolyPressure || e.type == ControlType::ChannelPressure; });
    const std::string quietPath = (work / "quiet.mgproj").string();
    CHECK(saveProject(quietPath, quiet).ok());
    const auto quietMapped = exportByCommand(quietPath, layoutPath, "quiet.mid");
    CHECK(!quietMapped.empty());
    std::printf("no map: %s\nno pressure, mapped: %s\n", sha256Hex(noMap).c_str(), sha256Hex(quietMapped).c_str());
    if (std::string(kBaseNoMap).empty() || std::string(kBaseNoPressureMapped).empty()) {
        std::fprintf(stderr, "the base SHA-256 values are not recorded yet (tasks.md T010)\n");
        return 1;
    }
    CHECK(sha256Hex(noMap) == kBaseNoMap);
    CHECK(sha256Hex(quietMapped) == kBaseNoPressureMapped);
    // PF-3: one changed byte is caught by the same comparison.
    auto flipped = noMap;
    flipped[flipped.size() / 2] ^= 0x01;
    CHECK(sha256Hex(flipped) != kBaseNoMap);

    std::printf("mcp_lanes_pressure_check: OK\n");
    return 0;
}
