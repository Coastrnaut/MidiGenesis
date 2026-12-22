// MG-3524: an interrupted export leaves the MIDI and its export report from the same take.
//   export_take_check ac01|ac02 <song.mgl> <scratch dir>
// In process on a persistent-looking in-memory host (as r6_studio_album_export_check). The cut between the two saves is
// planted with the test-only export fault switches (Host::exportFaults), and the mixed pair by copying files; nothing
// is ever killed. ac01: the report names the MIDI's take, the MIDI bytes do not change with --export-report, the same
// version gives the same take, and the three cut points leave the old pair, a refused pair and the new pair. ac02:
// `studio export verify` refuses a planted mixed pair and an edited MIDI, and answers the cases with nothing to
// compare. Prints "export_take_check: OK <mode>". Offline, 0 USD.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/workspace/commands.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/legacy_import.h"
#include "midigenesis/workspace/store.h"
#include "studio_core.h"

namespace fs = std::filesystem;
using mg::Json;
namespace st = mg::studio;
namespace ws = mg::ws;
using mg::platform::SaveStep;

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                                         \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            ++g_failures;                                                                          \
            std::fprintf(stderr, "FAIL %s (%s:%d)\n", std::string(what).c_str(), __FILE__, __LINE__); \
        }                                                                                          \
    } while (0)

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}
void writeFile(const fs::path& p, const std::string& bytes) {
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    out << bytes;
}

struct RunOut {
    int code = -1;
    std::string out, err;
    Json env;
};

RunOut runStudio(const std::vector<std::string>& args, const st::Host& host) {
    std::ostringstream out, err;
    std::istringstream in;
    RunOut r;
    r.code = st::run(args, host, out, err, in);
    r.out = out.str();
    r.err = err.str();
    auto j = Json::parse(r.out);
    if (j.ok()) r.env = j.value();
    return r;
}
std::string errCode(const RunOut& r) { return r.env["error"]["code"].asString(); }
std::string errMessage(const RunOut& r) { return r.env["error"]["message"].asString(); }

struct TestProject {
    std::unique_ptr<ws::MemoryWorkspaceStore> store = std::make_unique<ws::MemoryWorkspaceStore>();
    fs::path dir;
    st::Host host() {
        st::Host h;
        h.program = "export_take_check";
        ws::MemoryWorkspaceStore* s = store.get();
        h.openProject = [s](const std::string&, bool, bool) -> mg::Result<st::ProjectAccess> {
            st::ProjectAccess a;
            a.store = std::shared_ptr<ws::WorkspaceStore>(std::shared_ptr<void>(), s);  // non-owning
            return a;
        };
        return h;
    }
};

// A project with one imported song on main.
bool makeProject(TestProject& proj, const std::string& song, const fs::path& work) {
    proj.dir = work / "project";
    fs::create_directories(proj.dir);
    auto created = ws::WorkspaceService::create(*proj.store, "export take check");
    if (!created.ok()) return std::fprintf(stderr, "create: %s\n", created.error().message.c_str()), false;
    ws::WorkspaceService svc = std::move(created).take();
    auto read = ws::readLegacy(song, ws::LegacyFormat::Mgl, 1);
    if (!read.ok()) return std::fprintf(stderr, "read: %s\n", read.error().message.c_str()), false;
    auto imported = ws::importLegacy(svc, read.value(), std::nullopt, ws::hostActor(ws::Host::Cli));
    if (!imported.ok()) return std::fprintf(stderr, "import: %s\n", imported.error().message.c_str()), false;
    return true;
}

// A second version on main: one note fewer (a manual edit).
bool editHead(TestProject& proj) {
    auto opened = ws::WorkspaceService::open(*proj.store);
    if (!opened.ok()) return false;
    ws::WorkspaceService svc = std::move(opened).take();
    const ws::Snapshot head = svc.snapshot("main").value();
    mg::Composition edited = head.envelope.score;
    bool dropped = false;
    for (auto& t : edited.tracks)
        if (!t.notes.empty() && !t.locked) {
            t.notes.pop_back();
            dropped = true;
            break;
        }
    auto env = ws::applyManualEdit(head.envelope, edited, "drop one note");
    if (!dropped || !env.ok()) return false;
    ws::ChangeRequest change;
    change.branch = "main";
    change.baseToken = head.token.str();
    change.proposed = env.value();
    change.reason = "drop one note";
    return svc.commit(change, ws::hostActor(ws::Host::Cli)).ok();
}

std::vector<std::string> exportCmd(const TestProject& proj, const fs::path& out, std::vector<std::string> extra) {
    std::vector<std::string> v = {"studio", "export", "--format", "mid", "--out", out.generic_string()};
    v.insert(v.end(), extra.begin(), extra.end());
    v.insert(v.end(), {"--project", proj.dir.generic_string(), "--json"});
    return v;
}

RunOut verify(const fs::path& midi, const st::Host& host) {
    return runStudio({"studio", "export", "verify", "--file", midi.generic_string(), "--json"}, host);
}

std::string reportTake(const fs::path& dir) {
    auto j = Json::parse(readFile(dir / "song.mid.export_report.json"));
    return j.ok() ? j.value()["take_sha256"].asString() : std::string();
}

// ---------------- ac01: the take in the report, byte identity, the three cut points ----------------
int modeAc01(const std::string& song, const fs::path& work) {
    TestProject proj;
    if (!makeProject(proj, song, work)) return 1;
    st::Host host = proj.host();
    const fs::path d1 = work / "d1", plain = work / "plain", again = work / "again", marks = work / "marks";
    for (const fs::path& d : {d1, plain, again, marks}) fs::create_directories(d);

    auto r = runStudio(exportCmd(proj, d1, {"--export-report"}), host);
    EXPECT(r.code == 0, "export with report: " + r.out + r.err);
    const std::string takeA = reportTake(d1);
    EXPECT(takeA.size() == 64 && takeA == mg::sha256Hex(readFile(d1 / "song.mid")), "the report names the MIDI's take: " + takeA);
    r = verify(d1 / "song.mid", host);
    EXPECT(r.code == 0 && r.env["result"]["pair"].asString() == "same_take" && r.env["result"]["midi_take"].asString() == takeA,
           "a fresh pair is the same take: " + r.out);

    r = runStudio(exportCmd(proj, plain, {}), host);
    EXPECT(r.code == 0 && readFile(plain / "song.mid") == readFile(d1 / "song.mid"), "the MIDI keeps its bytes with --export-report (MG-1532)");
    r = runStudio(exportCmd(proj, again, {"--export-report"}), host);
    EXPECT(r.code == 0 && reportTake(again) == takeA, "the same version and options give the same take");
    r = runStudio(exportCmd(proj, marks, {"--export-report", "--song-marks"}), host);
    EXPECT(r.code == 0 && reportTake(marks).size() == 64 && reportTake(marks) != takeA, "another option gives another take");

    // The cuts: d1 holds pair A; a new version B replaces it with --overwrite.
    EXPECT(editHead(proj), "second version committed");
    const std::string oldMidi = readFile(d1 / "song.mid"), oldReport = readFile(d1 / "song.mid.export_report.json");
    const auto overwrite = [&] { return runStudio(exportCmd(proj, d1, {"--export-report", "--overwrite"}), host); };

    host.exportFaults.outputSave = SaveStep::Write;  // cut 1: before the MIDI is replaced
    r = overwrite();
    EXPECT(r.code == 3 && errCode(r) == "studio.io.output", "cut 1 fails the export: " + r.out);
    EXPECT(readFile(d1 / "song.mid") == oldMidi && readFile(d1 / "song.mid.export_report.json") == oldReport, "cut 1 leaves both old files");
    r = verify(d1 / "song.mid", host);
    EXPECT(r.code == 0 && r.env["result"]["pair"].asString() == "same_take" && r.env["result"]["midi_take"].asString() == takeA,
           "cut 1: the old pair is accepted with the old take: " + r.out);

    host.exportFaults = {};
    host.exportFaults.reportSave = SaveStep::Write;  // cut 2: the new MIDI is in place, the report save fails
    r = overwrite();
    EXPECT(r.code == 3 && errCode(r) == "studio.io.output", "cut 2 fails the export: " + r.out);
    EXPECT(readFile(d1 / "song.mid") != oldMidi && readFile(d1 / "song.mid.export_report.json") == oldReport,
           "cut 2 leaves the new MIDI beside the old report");
    r = verify(d1 / "song.mid", host);
    EXPECT(r.code == 5 && errCode(r) == "studio.validation.export_pair_mixed", "cut 2: the mixed pair is refused: " + r.out);
    EXPECT(errMessage(r).find(takeA) != std::string::npos && errMessage(r).find("take_differs") != std::string::npos,
           "the refusal names the report's take and the reason: " + errMessage(r));

    host.exportFaults = {};  // cut 3: after both saves
    r = overwrite();
    EXPECT(r.code == 0, "the export completes: " + r.out + r.err);
    const std::string takeB = reportTake(d1);
    r = verify(d1 / "song.mid", host);
    EXPECT(r.code == 0 && r.env["result"]["pair"].asString() == "same_take" && takeB != takeA && r.env["result"]["midi_take"].asString() == takeB,
           "cut 3: the new pair is accepted with the new take: " + r.out);
    if (g_failures) return 1;
    std::printf("export_take_check: OK ac01\n");
    return 0;
}

// ---------------- ac02: planted mixed pairs found when opened ----------------
int modeAc02(const std::string& song, const fs::path& work) {
    TestProject proj;
    if (!makeProject(proj, song, work)) return 1;
    st::Host host = proj.host();
    const fs::path e1 = work / "e1", e2 = work / "e2";
    for (const fs::path& d : {e1, e2}) fs::create_directories(d);
    auto r = runStudio(exportCmd(proj, e1, {"--export-report"}), host);
    EXPECT(r.code == 0, "export A: " + r.out);
    EXPECT(editHead(proj), "second version committed");
    r = runStudio(exportCmd(proj, e2, {"--export-report"}), host);
    EXPECT(r.code == 0, "export B: " + r.out);
    const std::string midiB = readFile(e2 / "song.mid"), reportA = readFile(e1 / "song.mid.export_report.json");

    const auto place = [&](const char* name, const std::string& midi, const std::string* report) {
        const fs::path d = work / name;
        fs::create_directories(d);
        writeFile(d / "song.mid", midi);
        if (report) writeFile(d / "song.mid.export_report.json", *report);
        return d / "song.mid";
    };
    // An older report copied beside a newer MIDI.
    r = verify(place("mixed", midiB, &reportA), host);
    EXPECT(r.code == 5 && errCode(r) == "studio.validation.export_pair_mixed" && errMessage(r).find("take_differs") != std::string::npos,
           "old report beside a new MIDI refused: " + r.out);
    // A MIDI changed after export (one note's velocity), its own report beside it.
    {
        auto smf = mg::midi::readSmf(std::vector<std::uint8_t>(midiB.begin(), midiB.end()));
        bool changed = false;
        if (smf.ok())
            for (auto& t : smf.value().tracks)
                for (auto& e : t.events)
                    if (!changed && e.kind() == 0x90 && e.data.size() == 2 && e.data[1] > 0) {
                        e.data[1] = static_cast<std::uint8_t>(e.data[1] == 100 ? 101 : 100);
                        changed = true;
                    }
        EXPECT(changed, "a note to change");
        const auto bytes = mg::midi::writeSmf(smf.value());
        const std::string reportB = readFile(e2 / "song.mid.export_report.json");
        r = verify(place("edited", std::string(bytes.begin(), bytes.end()), &reportB), host);
        EXPECT(r.code == 5 && errCode(r) == "studio.validation.export_pair_mixed", "a MIDI edited after export refused: " + r.out);
    }
    // Nothing to compare: no report; a report from before takes were recorded.
    r = verify(place("alone", midiB, nullptr), host);
    EXPECT(r.code == 0 && r.env["result"]["pair"].asString() == "no_report" && r.env["result"]["report_take"].isNull(), "no report: " + r.out);
    {
        auto doc = Json::parse(readFile(e2 / "song.mid.export_report.json")).value();
        Json old = Json::object();
        for (const auto& [k, v] : doc.asObject())
            if (k != "take_sha256") old[k] = v;
        const std::string text = old.dump(1) + "\n";
        r = verify(place("unmarked", midiB, &text), host);
        EXPECT(r.code == 0 && r.env["result"]["pair"].asString() == "unmarked_report", "a report without a take: " + r.out);
    }
    {
        const std::string notJson = "not json";
        r = verify(place("badreport", midiB, &notJson), host);
        EXPECT(r.code == 4 && errCode(r) == "studio.parse.export_report", "a report that is not JSON: " + r.out);
        r = verify(place("notmidi", "not a MIDI file", nullptr), host);
        EXPECT(r.code == 4 && errCode(r) == "studio.parse.midi", "a file that is not MIDI: " + r.out);
    }
    r = runStudio({"studio", "export", "verify", "--json"}, host);
    EXPECT(r.code == 2, "--file is required: " + r.out);
    r = verify(work / "missing.mid", host);
    EXPECT(r.code == 3 && errCode(r) == "studio.io.file", "a missing file: " + r.out);
    EXPECT(readFile(e2 / "song.mid") == midiB, "verify writes nothing");
    if (g_failures) return 1;
    std::printf("export_take_check: OK ac02\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(export_take_check, int argc, char** argv) {
    if (argc != 4) {
        std::fprintf(stderr, "usage: export_take_check ac01|ac02 SONG.mgl SCRATCH\n");
        return 2;
    }
    const std::string mode = argv[1];
    try {
        std::error_code ec;
        fs::remove_all(argv[3], ec);
        fs::create_directories(argv[3]);
        if (mode == "ac01") return modeAc01(argv[2], argv[3]);
        if (mode == "ac02") return modeAc02(argv[2], argv[3]);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        return 1;
    }
    std::fprintf(stderr, "unknown mode\n");
    return 2;
}
