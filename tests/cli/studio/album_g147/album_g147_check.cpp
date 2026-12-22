// R7-G147 album checks (in process on a memory workspace through mg_studio_cli, Qt-free, every preset, offline, 0 USD).
// Songs are synthetic MGL plans written by the test (no copied music).
// Modes:
//   album_g147_check boundaries <scratch>   cli.studio.album_boundaries (MG-1422 part 2; the excerpt only in <scratch>)
// Each prints "album_g147_check: OK <mode>".
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <numeric>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/composer/album.h"
#include "midigenesis/composer/album_metrics.h"
#include "midigenesis/core/json.h"
#include "midigenesis/workspace/album_store.h"
#include "midigenesis/workspace/commands.h"
#include "midigenesis/workspace/store.h"
#include "studio_core.h"

namespace fs = std::filesystem;
using mg::Json;
namespace st = mg::studio;
namespace ws = mg::ws;

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                                             \
    do {                                                                                               \
        if (!(cond)) {                                                                                 \
            ++g_failures;                                                                              \
            std::fprintf(stderr, "FAIL %s (%s:%d)\n", std::string(what).c_str(), __FILE__, __LINE__); \
        }                                                                                              \
    } while (0)

struct RunOut {
    int code = -1;
    std::string out, err;
    Json env;
};

struct TestProject {
    std::unique_ptr<ws::MemoryWorkspaceStore> store = std::make_unique<ws::MemoryWorkspaceStore>();
    fs::path dir;
    st::Host host() {
        st::Host h;
        h.program = "album_g147_check";
        ws::MemoryWorkspaceStore* s = store.get();
        h.openProject = [s](const std::string&, bool, bool) -> mg::Result<st::ProjectAccess> {
            st::ProjectAccess a;
            a.store = std::shared_ptr<ws::WorkspaceStore>(std::shared_ptr<void>(), s);  // non-owning
            return a;
        };
        return h;
    }
    RunOut run(std::initializer_list<std::string> words) {
        std::vector<std::string> v = {"studio"};
        v.insert(v.end(), words);
        v.push_back("--project");
        v.push_back(dir.generic_string());
        v.push_back("--json");
        std::ostringstream out, err;
        std::istringstream in;
        RunOut r;
        r.code = st::run(v, host(), out, err, in);
        r.out = out.str();
        r.err = err.str();
        auto j = Json::parse(r.out);
        if (j.ok()) r.env = j.value();
        return r;
    }
};

const char* kMotif = "C5 E5 G5 A5 G5";
const char* kMotifRhythm = "1/4 1/4 1/4 1/4 1/2";

std::string repeat(const std::string& s, int n) {
    std::string out;
    for (int i = 0; i < n; ++i) out += (i ? " " : "") + s;
    return out;
}

void writeSong(const fs::path& f, const std::string& title, const std::string& key, int tempo, int program,
               const std::string& motif, const std::string& rhythm, const std::string& harmony, const std::string& extra = "") {
    std::ofstream(f, std::ios::binary) << "MGL 1\nCOMPOSITION \"" << title << "\"\nKEY " << key << "\nTEMPO " << tempo
                                       << "\nMETER 4/4\nSECTION ONLY 6 BARS { TYPE VERSE }\nHARMONY main { " << harmony
                                       << " }\nTHEME TUNE { MOTIF " << motif << "; RHYTHM " << rhythm
                                       << " }\nTRACK LEAD { ROLE LEAD; REGISTER C4..D6; THEME TUNE; PROGRAM " << program << " }\n" << extra;
}

struct Songs {
    fs::path one, two, three;
};

[[maybe_unused]] Songs writeSongs(const fs::path& work) {
    Songs s{work / "one.mgl", work / "two.mgl", work / "three.mgl"};
    writeSong(s.one, "One", "C_MAJOR", 100, 0, repeat(kMotif, 4), repeat(kMotifRhythm, 4), "C | F | G | C");
    writeSong(s.two, "Two", "C_MAJOR", 110, 81, repeat("D5 C5 B4 C5 D5 D5 D5 R", 3), repeat("1/4 1/4 1/4 1/4 1/4 1/4 1/2 1/2", 3),
              "Am | Dm | G | C");
    writeSong(s.three, "Three", "F_MAJOR", 120, 0, repeat("F5 A5 C6 D6 C6", 4), repeat(kMotifRhythm, 4), "Dm | Bb | C | F");
    return s;
}

void writeAlbum(const fs::path& f, bool withMotif) {
    mg::album::Album a;
    a.title = "G147 album";
    a.bible.keys = {"C major", "F major"};
    a.bible.palette = {{"lead", 0}};
    if (withMotif) a.bible.motifs = {{"M", std::string("MOTIF ") + kMotif + "; RHYTHM " + kMotifRhythm}};
    std::ofstream(f, std::ios::binary) << mg::album::albumToJson(a).dump(1);
}

bool makeAlbum(TestProject& p, const fs::path& albumFile, const std::vector<std::pair<std::string, fs::path>>& tracks) {
    fs::create_directories(p.dir);
    if (!ws::WorkspaceService::create(*p.store, "g147").ok()) return false;
    auto c = p.run({"album", "create", "--file", albumFile.generic_string()});
    EXPECT(c.code == 0, "album create: " + c.err + c.out);
    for (const auto& [id, mgl] : tracks) {
        auto a = p.run({"album", "add-track", "--mgl", mgl.generic_string(), "--id", id});
        EXPECT(a.code == 0, "add-track " + id + ": " + a.err + a.out);
    }
    return c.code == 0;
}

std::string albumHead(TestProject& p) {
    auto svc = ws::WorkspaceService::open(*p.store);
    ws::AlbumService albums(svc.value());
    auto h = albums.head();
    return h.ok() && h.value() ? h.value()->hash : std::string();
}


// ---------------- boundaries (MG-1422 part 2) ----------------
int modeBoundaries(const fs::path& work) {
    const fs::path song = work / "two_sections.mgl";
    std::ofstream(song, std::ios::binary) << "MGL 1\nCOMPOSITION \"Two\"\nKEY C_MAJOR\nTEMPO 100\nMETER 4/4\n"
                                             "SECTION A 4 BARS { TYPE VERSE }\nSECTION B 4 BARS { TYPE CHORUS }\n"
                                             "HARMONY main { C | F | G | C }\nTHEME TUNE { MOTIF " << kMotif << "; RHYTHM " << kMotifRhythm
                                          << " }\nTRACK LEAD { ROLE LEAD; REGISTER C4..D6; THEME TUNE; PROGRAM 0 }\n";
    const fs::path albumFile = work / "album.json";
    writeAlbum(albumFile, false);
    TestProject p;
    p.dir = work / "project";
    if (!makeAlbum(p, albumFile, {{"t1", song}})) return 1;
    const std::string before = albumHead(p);

    auto r = p.run({"album", "boundaries", "--track", "t1"});
    const Json res = r.env["result"];
    EXPECT(r.code == 0 && res["outcome"].asString() == "reported", "reported: " + r.err + r.out);
    const Json rep = res["report"];
    EXPECT(rep["schema"].asString() == "mg.boundary_report/1" && rep["declared"].asInt() == 1, "one declared boundary: " + r.out);
    const Json b1 = rep["boundaries"].isArray() && !rep["boundaries"].asArray().empty() ? rep["boundaries"].asArray()[0] : Json();
    EXPECT(b1["kind"].asString() == "declared" && b1["bar"].asInt() == 5 && b1["section_before"].asString() == "A" &&
               b1["section_after"].asString() == "B" && b1["measures"].isObject(),
           "declared boundary at bar 5 with its measures: " + r.out);
    EXPECT(res["selection"].isNull() && res["excerpt"].isNull(), "no selection without --select");
    auto again = p.run({"album", "boundaries", "--track", "t1"});
    EXPECT(again.out == r.out, "byte-identical rerun");

    auto s = p.run({"album", "boundaries", "--track", "t1", "--select", "1"});
    const Json sel = s.env["result"]["selection"];
    EXPECT(s.code == 0 && s.env["result"]["outcome"].asString() == "selected" && sel["first_bar"].asInt() == 3 &&
               sel["last_bar"].asInt() == 6 && sel["start_tick"].asInt() > 0 && !sel["clamped"].asBool(true),
           "selection plays bars 3-6, not from bar 1: " + s.out);
    EXPECT(s.env["result"]["excerpt"].isNull(), "no file without --out");

    const fs::path outDir = work / "excerpts";
    fs::create_directories(outDir);
    auto o = p.run({"album", "boundaries", "--track", "t1", "--select", "1", "--out", outDir.generic_string()});
    EXPECT(o.code == 0 && o.env["result"]["excerpt"]["file"].asString() == "boundary-1-bar-5.mid", "excerpt written: " + o.err + o.out);
    const fs::path mid = outDir / "boundary-1-bar-5.mid";
    std::ifstream in(mid, std::ios::binary);
    const std::string bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    EXPECT(bytes.size() > 14 && bytes.compare(0, 4, "MThd") == 0, "the excerpt is a MIDI file");
    EXPECT(o.env["result"]["excerpt"]["sha256"].asString() == mg::sha256Hex(bytes), "excerpt hash");
    auto twice = p.run({"album", "boundaries", "--track", "t1", "--select", "1", "--out", outDir.generic_string()});
    EXPECT(twice.code != 0 && twice.env["error"]["code"].asString() == "studio.output.exists", "existing excerpt refused: " + twice.out);

    auto bad = p.run({"album", "boundaries", "--track", "nope"});
    EXPECT(bad.code != 0 && bad.env["error"]["code"].asString() == "studio.usage.track", "unknown track refused: " + bad.out);
    auto far = p.run({"album", "boundaries", "--track", "t1", "--select", "1", "--around", "9"});
    EXPECT(far.code != 0, "around 9 refused: " + far.out);
    auto none = p.run({"album", "boundaries", "--track", "t1", "--select", "7"});
    EXPECT(none.code != 0 && none.env["error"]["code"].asString() == "analysis.boundary.select", "select 7 refused: " + none.out);
    auto noSel = p.run({"album", "boundaries", "--track", "t1", "--out", outDir.generic_string()});
    EXPECT(noSel.code != 0 && noSel.env["error"]["code"].asString() == "studio.usage.select", "--out without --select refused: " + noSel.out);
    EXPECT(albumHead(p) == before, "the album is unchanged");

    if (g_failures) return std::fprintf(stderr, "%d failure(s)\n", g_failures), 1;
    std::printf("album_g147_check: OK boundaries\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(album_g147_check, int argc, char** argv) {
    if (argc != 3) {
        std::fprintf(stderr, "usage: album_g147_check boundaries SCRATCH\n");
        return 2;
    }
    const std::string mode = argv[1];
    try {
        std::error_code ec;
        fs::remove_all(argv[2], ec);
        fs::create_directories(argv[2]);
        if (mode == "boundaries") return modeBoundaries(argv[2]);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        return 1;
    }
    std::fprintf(stderr, "unknown mode\n");
    return 2;
}
