// MG-4292 (US2): the studio commands name each muted part in their reply (`muted_parts`, mg_studio_cli in process,
// Qt-free, offline). Song: Lead (2 notes), Pad (muted, 1 note).
//   export     `studio export --format mid|package|production`: result.muted_parts is the MIDI line with the hint to
//              --exclude-muted; with --exclude-muted the left-out line; --format musicxml the score line; --dry-run the
//              same field; song.mid equals compositionToSmf of the version and the song.mid of the same song unmuted;
//              no manifest names a muted part;
//   snapshot   `studio snapshot --out x.mid`: the line without the hint;
//   album      `studio album export`: "<track id>: <line>" for a track whose song has a muted part, never in the manifest;
//   unmuted    the same commands on the song with nothing muted: no muted_parts field.
// Planted fault "silent": C:/GIT/MidiGenesis-tmp/spec-handover/planted-4292-commands-silent.patch makes it fail.
// Prints "mg4292_muted_part_studio_check: OK".
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/workspace/commands.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/store.h"
#include "studio_core.h"

namespace fs = std::filesystem;
using mg::Json;
namespace st = mg::studio;
namespace ws = mg::ws;

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                                         \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            ++g_failures;                                                                          \
            std::fprintf(stderr, "FAIL %s (%s:%d)\n", std::string(what).c_str(), __FILE__, __LINE__); \
        }                                                                                          \
    } while (0)

const std::string kMidi = "track 2 'Pad' is muted in the song but is in the MIDI files with its 1 note, so it plays there";
const std::string kHint = " (--exclude-muted leaves it out)";
const std::string kLeft = "track 2 'Pad' is muted in the song and is left out of the MIDI files (1 note)";
const std::string kScore = "track 2 'Pad' is muted in the song but is in the score with its 1 note, so it plays there";
const std::string kAny = "is muted in the song";

const char* kTrio = R"(MGL 1
COMPOSITION "Trio study"
TEMPO 100
KEY A_MINOR
METER 4/4
SECTION A 4 BARS
SECTION B 4 BARS
HARMONY main { i | iv | V | i }
TRACK DRUMS { ROLE drums; ENGINE drums_rock }
TRACK BASS { ROLE bass; ENGINE bass_octave; FOLLOW HARMONY; REGISTER A1..A2 }
TRACK LEAD { ROLE lead; ENGINE contour_arch }
)";

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

mg::Composition twoParts(bool padMuted) {
    mg::Composition c;
    c.title = "Muted parts";
    c.timeMap.setTempo(0, 120);
    c.sections = {{"a", "verse", 0, 2, 0.5, 0.5, false}};
    mg::Track lead;
    lead.id = c.allocateId();
    lead.name = "Lead";
    lead.role = mg::TrackRole::Lead;
    lead.channel = 0;
    lead.notes.push_back({c.allocateId(), 0, 480, 60, 90});
    lead.notes.push_back({c.allocateId(), 480, 480, 62, 90});
    mg::Track pad;
    pad.id = c.allocateId();
    pad.name = "Pad";
    pad.role = mg::TrackRole::Pad;
    pad.channel = 1;
    pad.muted = padMuted;
    pad.notes.push_back({c.allocateId(), 0, 3840, 48, 80});
    c.tracks.push_back(lead);
    c.tracks.push_back(pad);
    return c;
}

struct RunOut {
    int code = -1;
    std::string out, err;
    Json env;
};

// One in-memory project whose main song is twoParts(muted).
struct Project {
    std::unique_ptr<ws::MemoryWorkspaceStore> store = std::make_unique<ws::MemoryWorkspaceStore>();
    fs::path dir;
    mg::Composition score;
    Project(const fs::path& work, const std::string& name, bool muted) : dir(work / name) {
        fs::create_directories(dir);
        auto svc = ws::WorkspaceService::create(*store, name).take();
        auto person = ws::DocumentBridge::attach(svc).take();
        EXPECT(person.edit(twoParts(muted), "seed").ok(), name + " seed");
        score = svc.snapshot("main").value().envelope.score;
    }
    st::Host host() {
        st::Host h;
        h.program = "mg4292_muted_part_studio_check";
        ws::MemoryWorkspaceStore* s = store.get();
        h.openProject = [s](const std::string&, bool, bool) -> mg::Result<st::ProjectAccess> {
            st::ProjectAccess a;
            a.store = std::shared_ptr<ws::WorkspaceStore>(std::shared_ptr<void>(), s);  // non-owning
            return a;
        };
        return h;
    }
    RunOut run(std::vector<std::string> words) {
        std::vector<std::string> args = {"studio"};
        args.insert(args.end(), words.begin(), words.end());
        args.push_back("--project");
        args.push_back(dir.generic_string());
        args.push_back("--json");
        std::ostringstream out, err;
        std::istringstream in;
        RunOut r;
        r.code = st::run(args, host(), out, err, in);
        r.out = out.str();
        r.err = err.str();
        auto j = Json::parse(r.out);
        if (j.ok()) r.env = j.value();
        return r;
    }
};

// The reply's muted_parts as strings ({} when the field is absent).
std::vector<std::string> mutedParts(const RunOut& r) {
    std::vector<std::string> v;
    const Json& m = r.env["result"]["muted_parts"];
    if (m.isArray())
        for (const auto& x : m.asArray()) v.push_back(x.asString());
    return v;
}
bool absent(const RunOut& r) { return !r.env["result"].contains("muted_parts"); }

// Every manifest file under `dir` (recursively) holds no muted part line.
bool manifestsClean(const fs::path& dir) {
    std::error_code ec;
    for (const auto& e : fs::recursive_directory_iterator(dir, ec))
        if (e.is_regular_file() && e.path().filename().string().find("manifest") != std::string::npos && readFile(e.path()).find(kAny) != std::string::npos)
            return false;
    return true;
}

int checkExport(const fs::path& work) {
    Project muted(work, "muted", true), plain(work, "plain", false);
    const auto want = mg::midi::writeSmf(mg::midi::compositionToSmf(muted.score));
    struct Case {
        std::string format;
        std::vector<std::string> more;
        std::string line;
    };
    const std::vector<Case> cases = {{"mid", {}, kMidi + kHint},           {"mid", {"--exclude-muted"}, kLeft},
                                     {"package", {}, kMidi + kHint},       {"production", {}, kMidi + kHint},
                                     {"musicxml", {}, kScore + kHint},     {"mid", {"--dry-run"}, kMidi + kHint}};
    int n = 0;
    for (const Case& k : cases) {
        const std::string tag = k.format + (k.more.empty() ? "" : " " + k.more.front());
        for (Project* p : {&muted, &plain}) {
            const fs::path out = work / ("out-" + std::to_string(n++));
            fs::create_directories(out);
            std::vector<std::string> words = {"export", "--format", k.format, "--out", out.generic_string()};
            words.insert(words.end(), k.more.begin(), k.more.end());
            const RunOut r = p->run(words);
            EXPECT(r.code == 0, tag + " exported: " + r.err + r.out.substr(0, 300));
            if (p == &muted) EXPECT(mutedParts(r) == std::vector<std::string>{k.line}, tag + " names the muted part: " + r.out.substr(0, 600));
            else EXPECT(absent(r), tag + " unmuted: no muted_parts field");
            EXPECT(manifestsClean(out), tag + " no manifest names a muted part");
            if (k.format == "mid" && k.more.empty()) {
                const std::string bytes = readFile(out / "song.mid");
                EXPECT(!bytes.empty() && (p != &muted || bytes == std::string(want.begin(), want.end())), tag + " song.mid is compositionToSmf of the version");
            }
        }
    }
    // The muted song's song.mid equals the plain song's (out-0 and out-1).
    EXPECT(readFile(work / "out-0" / "song.mid") == readFile(work / "out-1" / "song.mid"), "song.mid of the muted song equals the unmuted one");

    // studio snapshot --out
    const RunOut s1 = muted.run({"snapshot", "--out", (work / "snap-muted.mid").generic_string()});
    EXPECT(s1.code == 0 && mutedParts(s1) == std::vector<std::string>{kMidi}, "snapshot names the muted part without the hint: " + s1.out.substr(0, 600));
    const RunOut s2 = plain.run({"snapshot", "--out", (work / "snap-plain.mid").generic_string()});
    EXPECT(s2.code == 0 && absent(s2), "snapshot of the unmuted song: no field");
    EXPECT(readFile(work / "snap-muted.mid") == readFile(work / "snap-plain.mid"), "snapshot .mid bytes unchanged by the mute");
    const RunOut s3 = muted.run({"snapshot"});
    EXPECT(s3.code == 0 && absent(s3), "snapshot without --out writes nothing and names nothing");
    return 0;
}

int checkAlbum(const fs::path& work) {
    Project p(work, "album", false);
    const fs::path mgl = work / "trio.mgl";
    {
        std::ofstream f(mgl, std::ios::binary);
        f << kTrio;
    }
    const RunOut c = p.run({"album", "create", "--title", "Muted album", "--keys", "A_minor"});
    EXPECT(c.code == 0, "album create: " + c.err + c.out.substr(0, 300));
    const RunOut a = p.run({"album", "add-track", "--mgl", mgl.generic_string(), "--id", "one"});
    EXPECT(a.code == 0, "album add-track: " + a.err + a.out.substr(0, 300));
    const std::string branch = a.env["result"]["branch"].asString();

    const fs::path before = work / "album-before";
    fs::create_directories(before);
    const RunOut e0 = p.run({"album", "export", "--out", before.generic_string()});
    EXPECT(e0.code == 0 && absent(e0), "album export with nothing muted: no field: " + e0.out.substr(0, 300));

    // The person mutes BASS (track 2) on the album track's branch.
    auto svc = ws::WorkspaceService::open(*p.store).take();
    const ws::Snapshot head = svc.snapshot(branch).value();
    mg::Composition edited = head.envelope.score;
    std::size_t bassNotes = 0;
    for (auto& t : edited.tracks)
        if (t.name == "BASS") {
            t.muted = true;
            bassNotes = t.notes.size();
        }
    EXPECT(edited.tracks.size() >= 2 && edited.tracks[1].name == "BASS" && bassNotes > 1, "the album song has BASS as track 2 with notes");
    auto env = ws::applyManualEdit(head.envelope, edited, "mute BASS");
    EXPECT(env.ok(), "mute edit");
    if (!env.ok()) return 1;
    ws::ChangeRequest change;
    change.branch = branch;
    change.baseToken = head.token.str();
    change.proposed = env.value();
    change.reason = "mute BASS";
    EXPECT(svc.commit(change, ws::hostActor(ws::Host::Cli)).ok(), "mute committed");

    const fs::path out = work / "album-out";
    fs::create_directories(out);
    const RunOut e = p.run({"album", "export", "--out", out.generic_string()});
    EXPECT(e.code == 0, "album export: " + e.err + e.out.substr(0, 300));
    const std::string line = "one: track 2 'BASS' is muted in the song but is in the MIDI files with its " + std::to_string(bassNotes) + " notes, so it plays there";
    EXPECT(mutedParts(e) == std::vector<std::string>{line}, "album export names the muted part with the track id: " + e.out.substr(0, 800));
    EXPECT(!e.env["result"]["album"].dump().empty() && e.env["result"]["album"].dump().find(kAny) == std::string::npos, "not in the album object");
    EXPECT(manifestsClean(out), "the album manifest names no muted part");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg4292_muted_part_studio_check, int argc, char** argv) {
    if (argc != 2) {
        std::fprintf(stderr, "usage: mg4292_muted_part_studio_check SCRATCH\n");
        return 2;
    }
    try {
        const fs::path work = argv[1];
        std::error_code ec;
        fs::remove_all(work, ec);
        fs::create_directories(work);
        checkExport(work / "export");
        checkAlbum(work / "album");
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        return 1;
    }
    if (g_failures == 0) std::printf("mg4292_muted_part_studio_check: OK\n");
    return g_failures == 0 ? 0 : 1;
}
