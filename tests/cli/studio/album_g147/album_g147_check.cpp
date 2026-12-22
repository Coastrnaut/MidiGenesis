// R7-G147 album checks (in process on a memory workspace through mg_studio_cli, Qt-free, every preset, offline, 0 USD).
// Songs are synthetic MGL plans written by the test (no copied music).
// Modes:
//   album_g147_check boundaries <scratch>   cli.studio.album_boundaries (MG-1422 part 2; the excerpt only in <scratch>)
//   album_g147_check lowenergy <scratch>    cli.studio.album_low_energy_profile (MG-1423 AC-3)
// Each prints "album_g147_check: OK <mode>".
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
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

// ---------------- low energy (MG-1423 AC-3) ----------------
void writeEnergySong(const fs::path& f, const std::string& title, const char* energy) {
    std::ofstream(f, std::ios::binary) << "MGL 1\nCOMPOSITION \"" << title << "\"\nKEY C_MAJOR\nTEMPO 100\nMETER 4/4\n"
                                       << "SECTION ONLY 6 BARS { TYPE VERSE; ENERGY " << energy << " }\nHARMONY main { C | F | G | C }\n"
                                       << "THEME TUNE { MOTIF " << repeat(kMotif, 4) << "; RHYTHM " << repeat(kMotifRhythm, 4)
                                       << " }\nTRACK LEAD { ROLE LEAD; REGISTER C4..D6; THEME TUNE; PROGRAM 0 }\n";
}

std::vector<std::string> idsOf(const Json& arr) {
    std::vector<std::string> v;
    if (arr.isArray())
        for (const auto& x : arr.asArray()) v.push_back(x.asString());
    return v;
}

// Measured energies of the album's tracks, read independently of the command (album readings).
std::map<std::string, double> measuredEnergies(TestProject& p) {
    std::map<std::string, double> e;
    auto svc = ws::WorkspaceService::open(*p.store);
    if (!svc.ok()) return e;
    ws::AlbumService albums(svc.value());
    auto h = albums.head();
    if (!h.ok() || !h.value()) return e;
    auto rd = albums.readings(h.value()->album);
    if (!rd.ok()) return e;
    for (const auto& r : rd.value())
        if (r.measured) e[r.trackId] = r.energy;
    return e;
}

// The AC-3 rule on one sequence result: the low set is the lowest measured song (three songs: one song, zone = 1), its
// energy is the measured one, and the proposed order does not open with it. Returns the defects.
std::vector<std::string> lowEnergyDefects(const Json& result, const std::map<std::string, double>& energy) {
    std::vector<std::string> d;
    std::string lowest;
    for (const auto& [id, e] : energy)
        if (lowest.empty() || e < energy.at(lowest)) lowest = id;
    const Json& le = result["low_energy"];
    if (!le.isObject()) return {"no low_energy member"};
    const auto& low = le["low_set"].asArray();
    if (low.size() != 1 || low[0]["id"].asString() != lowest) d.push_back("the low set is not the lowest measured song " + lowest);
    else if (std::abs(low[0]["energy"].asDouble() - energy.at(lowest)) > 1e-9) d.push_back("the low set energy is not the measured energy");
    const auto chosen = idsOf(result["sequence"]["chosen"]["order"]);
    if (chosen.empty() || chosen.front() == lowest) d.push_back("the proposed order opens with the lowest-energy song");
    if (!le["keeps_away"].asBool(false) || le["breaks"].asInt(-1) != 0) d.push_back("keeps_away or breaks wrong");
    return d;
}

int modeLowEnergy(const fs::path& work) {
    const fs::path albumFile = work / "album.json";
    writeAlbum(albumFile, false);
    const fs::path e2 = work / "e2.mgl", e5 = work / "e5.mgl", e9 = work / "e9.mgl";
    writeEnergySong(e2, "Quiet", "0.2");
    writeEnergySong(e5, "Middle", "0.5");
    writeEnergySong(e9, "Loud", "0.9");

    // A: the current order opens with the quietest song.
    TestProject a;
    a.dir = work / "a";
    if (!makeAlbum(a, albumFile, {{"lo", e2}, {"hi", e9}, {"mid", e5}})) return 1;
    const std::string before = albumHead(a);
    const auto energyA = measuredEnergies(a);
    EXPECT(energyA.size() == 3 && energyA.at("lo") < energyA.at("mid") && energyA.at("mid") < energyA.at("hi"), "measured energies follow the plan");
    auto r = a.run({"album", "sequence", "--order-profile", "low-energy-v1"});
    const Json res = r.env["result"];
    EXPECT(r.code == 0 && res["outcome"].asString() == "sequenced" && res["sequence"]["profile"].asString() == "low-energy-v1",
           "low-energy profile accepted: " + r.err + r.out);
    for (const auto& x : lowEnergyDefects(res, energyA)) EXPECT(false, "A: " + x + " in " + res.dump());
    EXPECT(res["low_energy"]["opener_zone"].asArray().size() == 1 && res["low_energy"]["positions"].asArray().size() == 1 &&
               res["low_energy"]["positions"].asArray()[0]["position"].asInt() > 1,
           "zone and position: " + res["low_energy"].dump());
    auto again = a.run({"album", "sequence", "--order-profile", "low-energy-v1"});
    EXPECT(again.out == r.out, "byte-identical rerun");

    // Planted: an order that ignores the energies (the album order, opening with the quiet song) and a low set that
    // names another song.
    {
        Json planted = res;
        Json order = Json::array();
        for (const char* id : {"lo", "hi", "mid"}) order.push(Json(id));
        planted["sequence"].mutObject()["chosen"].mutObject()["order"] = order;
        EXPECT(!lowEnergyDefects(planted, energyA).empty(), "planted: the order ignoring the energies is rejected");
        Json wrong = res;
        Json low = Json::array();
        Json one = Json::object();
        one["id"] = "hi";
        one["energy"] = energyA.at("hi");
        low.push(one);
        wrong["low_energy"].mutObject()["low_set"] = low;
        EXPECT(!lowEnergyDefects(wrong, energyA).empty(), "planted: a low set that ignores the energies is rejected");
    }

    // Without the profile and with a catalogue profile: no low_energy member, the result as before.
    auto plain = a.run({"album", "sequence"});
    auto rise = a.run({"album", "sequence", "--order-profile", "rise-v1"});
    EXPECT(plain.code == 0 && !plain.env["result"].contains("low_energy") && rise.code == 0 && !rise.env["result"].contains("low_energy"),
           "other profiles unchanged: " + plain.out);
    auto bad = a.run({"album", "sequence", "--order-profile", "quiet-v9"});
    EXPECT(bad.code != 0 && bad.env["error"]["message"].asString().find("low-energy-v1") != std::string::npos, "offered in the message: " + bad.out);
    EXPECT(albumHead(a) == before, "the album is not reordered");

    // B: swapped energies; the low set and the proposal follow them.
    TestProject b;
    b.dir = work / "b";
    if (!makeAlbum(b, albumFile, {{"lo", e9}, {"hi", e2}, {"mid", e5}})) return 1;
    const auto energyB = measuredEnergies(b);
    auto rb = b.run({"album", "sequence", "--order-profile", "low-energy-v1"});
    const Json resB = rb.env["result"];
    for (const auto& x : lowEnergyDefects(resB, energyB)) EXPECT(false, "B: " + x + " in " + resB.dump());
    EXPECT(resB["low_energy"]["low_set"].asArray().size() == 1 && resB["low_energy"]["low_set"].asArray()[0]["id"].asString() == "hi",
           "B: the low set moved to the song that is now quietest");
    // The same planted order is fine for B's energies only when it does not open with B's quietest song.
    EXPECT(lowEnergyDefects(res, energyB).size() > 0, "A's result does not pass under B's energies");

    if (g_failures) return std::fprintf(stderr, "%d failure(s)\n", g_failures), 1;
    std::printf("album_g147_check: OK lowenergy\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(album_g147_check, int argc, char** argv) {
    if (argc != 3) {
        std::fprintf(stderr, "usage: album_g147_check boundaries|lowenergy SCRATCH\n");
        return 2;
    }
    const std::string mode = argv[1];
    try {
        std::error_code ec;
        fs::remove_all(argv[2], ec);
        fs::create_directories(argv[2]);
        if (mode == "boundaries") return modeBoundaries(argv[2]);
        if (mode == "lowenergy") return modeLowEnergy(argv[2]);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        return 1;
    }
    std::fprintf(stderr, "unknown mode\n");
    return 2;
}
