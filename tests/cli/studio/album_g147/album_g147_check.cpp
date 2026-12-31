// R7-G147 album checks (in process on a memory workspace through mg_studio_cli, Qt-free, every preset, offline, 0 USD).
// Songs are synthetic MGL plans written by the test (no copied music).
// Modes:
//   album_g147_check boundaries <scratch>   cli.studio.album_boundaries (MG-1422 part 2; the excerpt only in <scratch>)
//   album_g147_check lowenergy <scratch>    cli.studio.album_low_energy_profile (MG-1423 AC-3)
//   album_g147_check continuity <scratch>   cli.studio.album_continuity_percentile (MG-1880 AC-1)
//   album_g147_check seamwindow <scratch>   cli.studio.album_seam_onset_window (MG-1983 AC-1)
//   album_g147_check bibleguard <scratch>   backlog.cap_0417.ac01_guard_album_bible_one_repair_turn (MG-1984 AC-1)
//   album_g147_check biblecheck <scratch>   cli.studio.album_bible_check (MG-1984, read-only command)
// Each prints "album_g147_check: OK <mode>".
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <memory>
#include <numeric>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/analysis/album_relations.h"
#include "midigenesis/analysis/album_sequence.h"
#include "midigenesis/analysis/seam_onset_window.h"
#include "midigenesis/composer/album.h"
#include "midigenesis/composer/album_bible_guard.h"
#include "midigenesis/generators/generators.h"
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

Songs writeSongs(const fs::path& work) {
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

// ---------------- continuity (MG-1880 AC-1) ----------------
// Varied songs so the join measures differ between pairs.
std::vector<std::pair<std::string, fs::path>> writeContinuitySongs(const fs::path& work, int count) {
    const char* keys[] = {"C_MAJOR", "G_MAJOR", "F_MAJOR", "D_MINOR"};
    const char* motifs[] = {"C5 E5 G5 A5 G5", "D5 F5 A5 C6 A5", "E5 G5 B5 C6 B5", "G4 B4 D5 E5 D5"};
    const char* harmonies[] = {"C | F | G | C", "G | C | D | G", "F | Bb | C | F", "Dm | Gm | A | Dm"};
    std::vector<std::pair<std::string, fs::path>> v;
    for (int i = 0; i < count; ++i) {
        const fs::path f = work / ("c" + std::to_string(i) + ".mgl");
        writeSong(f, "Song " + std::to_string(i), keys[i % 4], 80 + 13 * i, 0, repeat(motifs[(i * 3 + 1) % 4], 4),
                  repeat(kMotifRhythm, 4), harmonies[i % 4]);
        v.push_back({"c" + std::to_string(i), f});
    }
    return v;
}

// Independent pair values of every join measure, read from the album's songs (measured tracks, album order).
struct PairTable {
    std::size_t n = 0;
    std::map<std::string, std::vector<std::optional<double>>> values;
};

PairTable pairTable(TestProject& p) {
    PairTable t;
    auto svc = ws::WorkspaceService::open(*p.store);
    ws::AlbumService albums(svc.value());
    auto h = albums.head();
    auto in = albums.exportInputs(h.value()->album);
    std::vector<const mg::Composition*> songs;
    for (const auto& x : in.value())
        if (x.score) songs.push_back(&*x.score);
    t.n = songs.size();
    const mg::album::PairRelation freeJoin;
    for (const auto& id : mg::album::albumSeamFieldIds()) t.values[id].assign(t.n * t.n, std::nullopt);
    for (std::size_t i = 0; i < t.n; ++i)
        for (std::size_t j = 0; j < t.n; ++j) {
            if (i == j) continue;
            const auto s = mg::analysis::measureSeam(freeJoin, *songs[i], *songs[j]);
            for (const auto& [id, m] : s.metrics) t.values[id][i * t.n + j] = m.value;
        }
    return t;
}

std::optional<double> meanOf(const std::vector<std::optional<double>>& v, std::size_t n, const std::vector<std::size_t>& order) {
    double sum = 0;
    int c = 0;
    for (std::size_t k = 0; k + 1 < order.size(); ++k)
        if (const auto& x = v[order[k] * n + order[k + 1]]) sum += *x, ++c;
    if (!c) return std::nullopt;
    return sum / c;
}

struct Expected {
    std::optional<double> value, percentile;
    std::size_t controls = 0;
};

// The rule of FR-004 over a given control set (the album order is the identity; ties exclude it once when it is a control).
std::map<std::string, Expected> expectedOver(const PairTable& t, const std::vector<std::vector<std::size_t>>& controls, bool selfIn) {
    std::map<std::string, Expected> e;
    std::vector<std::size_t> id(t.n);
    std::iota(id.begin(), id.end(), std::size_t{0});
    for (const auto& [metric, v] : t.values) {
        Expected x;
        x.value = meanOf(v, t.n, id);
        std::vector<double> vals;
        for (const auto& o : controls)
            if (auto m = meanOf(v, t.n, o)) vals.push_back(*m);
        x.controls = vals.size();
        if (x.value && vals.size() >= 2) {
            double lower = 0, equal = 0;
            for (double y : vals) {
                if (std::fabs(y - *x.value) <= 1e-9) ++equal;
                else if (y < *x.value) ++lower;
            }
            if (selfIn && equal > 0) equal -= 1;
            x.percentile = 100.0 * (lower + equal / 2) / static_cast<double>(vals.size());
        }
        e[metric] = x;
    }
    return e;
}

std::vector<std::vector<std::size_t>> allOrders(std::size_t n) {
    std::vector<std::vector<std::size_t>> v;
    std::vector<std::size_t> o(n);
    std::iota(o.begin(), o.end(), std::size_t{0});
    do v.push_back(o);
    while (std::next_permutation(o.begin(), o.end()));
    return v;
}

bool near(const Json& j, const std::optional<double>& x) {
    if (!x) return j.isNull();
    return !j.isNull() && std::fabs(j.asDouble() - *x) <= 2e-6;
}

std::vector<std::string> continuityDefects(const Json& c, const std::map<std::string, Expected>& e) {
    std::vector<std::string> d;
    if (!c.isObject() || c["schema"].asString() != "mg.album.continuity/1") return {"no continuity report"};
    const auto& rows = c["metrics"].asArray();
    if (rows.size() != e.size()) d.push_back("row count");
    for (const auto& r : rows) {
        const auto it = e.find(r["metric"].asString());
        if (it == e.end()) { d.push_back("unknown metric " + r["metric"].asString()); continue; }
        if (!near(r["value"], it->second.value)) d.push_back(it->first + " value");
        if (!near(r["percentile"], it->second.percentile)) d.push_back(it->first + " percentile");
        if (static_cast<std::size_t>(r["controls"].asInt()) != it->second.controls) d.push_back(it->first + " controls");
    }
    return d;
}

// MG-1880 FR-003: the orders that `album sequence` itself draws for this seed. It hands every order to its profile score:
// first the album's own order, then the drawn ones, at the end the chosen one.
std::vector<std::vector<std::size_t>> sequenceOrders(TestProject& p, std::uint64_t seed) {
    auto svc = ws::WorkspaceService::open(*p.store);
    ws::AlbumService albums(svc.value());
    auto h = albums.head();
    auto in = albums.exportInputs(h.value()->album);
    std::vector<mg::analysis::SeqTrack> tracks;
    for (const auto& x : in.value())
        if (x.score) tracks.push_back({"t" + std::to_string(tracks.size()), &*x.score, std::nullopt});
    std::vector<std::vector<std::size_t>> seen;
    const mg::analysis::ProfileScorer note = [&seen](const std::vector<std::size_t>& order) {
        seen.push_back(order);
        return std::optional<std::size_t>{0};
    };
    mg::analysis::SeqOptions options;
    options.seed = seed;
    const auto r = mg::analysis::albumSequence(tracks, mg::album::defaultRelationPlan(tracks.size()), &note, options);
    EXPECT(r.ok() && r.value().method == "sampled" && seen.size() == r.value().orders + 2, "the orders of album sequence are seen");
    if (seen.size() < 2) return {};
    seen.erase(seen.begin());
    seen.pop_back();
    return seen;
}

int modeContinuity(const fs::path& work) {
    const fs::path albumFile = work / "album.json";
    writeAlbum(albumFile, false);
    int percentiles = 0;
    for (int count : {3, 4}) {
        TestProject p;
        p.dir = work / ("p" + std::to_string(count));
        if (!makeAlbum(p, albumFile, writeContinuitySongs(work, count))) return 1;
        const std::string before = albumHead(p);
        auto r = p.run({"album", "sequence", "--continuity"});
        EXPECT(r.code == 0, "sequence --continuity: " + r.err + r.out);
        const Json c = r.env["result"]["continuity"];
        const PairTable t = pairTable(p);
        const auto all = allOrders(t.n);
        const auto exp = expectedOver(t, all, true);
        for (const auto& x : continuityDefects(c, exp)) EXPECT(false, std::to_string(count) + " tracks: " + x + " in " + c.dump());
        EXPECT(c["method"].asString() == "exhaustive" && static_cast<std::size_t>(c["orders"].asInt()) == all.size(),
               "exhaustive over every order: " + c.dump());
        for (const auto& [m, x] : exp) percentiles += x.percentile ? 1 : 0;

        // Planted: the album order ranked against one order only, and against a different control set (rotations).
        std::vector<std::vector<std::size_t>> rot;
        for (std::size_t k = 0; k < t.n; ++k) {
            std::vector<std::size_t> o(t.n);
            for (std::size_t i = 0; i < t.n; ++i) o[i] = (i + k) % t.n;
            rot.push_back(o);
        }
        EXPECT(!continuityDefects(c, expectedOver(t, {all.front()}, true)).empty(), "planted one-order report rejected");
        EXPECT(!continuityDefects(c, expectedOver(t, rot, true)).empty(), "planted rotation control set rejected");

        // Without the flag: no member, the result otherwise unchanged.
        auto plain = p.run({"album", "sequence"});
        Json stripped = r.env["result"];
        stripped.mutObject().erase("continuity");
        EXPECT(!plain.env["result"].contains("continuity") && plain.env["result"].dump() == stripped.dump(), "byte-identical without the flag");
        EXPECT(p.run({"album", "sequence", "--continuity"}).out == r.out, "byte-identical rerun");
        EXPECT(albumHead(p) == before, "the album is unchanged");
    }
    EXPECT(percentiles > 0, "some percentile is defined");

    // One measured song: nothing to place.
    {
        TestProject p;
        p.dir = work / "one";
        if (!makeAlbum(p, albumFile, writeContinuitySongs(work, 1))) return 1;
        auto r = p.run({"album", "sequence", "--continuity"});
        const Json c = r.env["result"]["continuity"];
        bool allNull = c["metrics"].asArray().size() == 9;
        for (const auto& row : c["metrics"].asArray()) allNull = allNull && row["percentile"].isNull() && row["value"].isNull();
        EXPECT(r.code == 0 && c["method"].asString() == "none" && allNull, "one song: method none, null values: " + c.dump());
    }

    // Above 8 tracks: sampled, reproducible for the seed.
    {
        TestProject p;
        p.dir = work / "nine";
        if (!makeAlbum(p, albumFile, writeContinuitySongs(work, 9))) return 1;
        auto a = p.run({"album", "sequence", "--continuity", "--seed", "7"});
        auto b = p.run({"album", "sequence", "--continuity", "--seed", "7"});
        const Json c = a.env["result"]["continuity"];
        EXPECT(a.code == 0 && c["method"].asString() == "sampled" && c["orders"].asInt() == 100000 && c["seed"].asInt() == 7,
               "sampled with the seed: " + a.err + c.dump());
        EXPECT(a.out == b.out, "sampled run reproducible for the seed");
        // MG-1880 FR-003: without a seed the orders come from seed 20261203; the seed does decide which orders are drawn.
        auto byDefault = p.run({"album", "sequence", "--continuity"});
        auto named = p.run({"album", "sequence", "--continuity", "--seed", "20261203"});
        const Json d = byDefault.env["result"]["continuity"], e = named.env["result"]["continuity"];
        EXPECT(byDefault.code == 0 && d["seed"].asInt() == 20261203 && d["orders"].asInt() == 100000 && d.dump() == e.dump(),
               "the default seed is 20261203: " + byDefault.err + d["seed"].dump());
        EXPECT(d["metrics"].dump() != c["metrics"].dump(), "another seed draws other orders");
        // The drawn orders are those of the sequence: the percentiles follow from them, and not from those of another seed.
        const PairTable t = pairTable(p);
        const auto bySeven = expectedOver(t, sequenceOrders(p, 7), false);
        for (const auto& x : continuityDefects(c, bySeven)) EXPECT(false, "9 tracks, the orders of the sequence: " + x + " in " + c.dump());
        EXPECT(!continuityDefects(d, bySeven).empty(), "the orders of another seed are rejected");
        bool inRange = true;
        for (const auto& row : c["metrics"].asArray())
            if (!row["percentile"].isNull()) inRange = inRange && row["percentile"].asDouble() >= 0 && row["percentile"].asDouble() <= 100;
        EXPECT(inRange, "percentiles within 0..100");
    }

    if (g_failures) return std::fprintf(stderr, "%d failure(s)\n", g_failures), 1;
    std::printf("album_g147_check: OK continuity\n");
    return 0;
}

// ---------------- seam window (MG-1983 AC-1) ----------------
mg::Composition trackSong(TestProject& p, std::size_t pos) {
    auto svc = ws::WorkspaceService::open(*p.store);
    ws::AlbumService albums(svc.value());
    auto h = albums.head();
    auto in = albums.exportInputs(h.value()->album);
    return *in.value()[pos].score;
}

std::string valuesOf(const Json& reading) {
    std::string out;
    for (const auto& b : reading["boundaries"].asArray()) out += b["values"].dump() + b["unknown"].dump() + b["cadence"].dump() + ";";
    return out;
}

int modeSeamWindow(const fs::path& work) {
    EXPECT(mg::analysis::kOnsetWindowDefault == mg::gen::HumanizeOptions{}.maxOffsetTicks, "default window = the humaniser's maximum onset shift");
    const fs::path song = work / "grid.mgl", flat = work / "flat.mgl";
    std::ofstream(song, std::ios::binary) << "MGL 1\nCOMPOSITION \"Grid\"\nKEY C_MAJOR\nTEMPO 100\nMETER 4/4\n"
                                             "SECTION A 4 BARS { TYPE VERSE }\nSECTION B 4 BARS { TYPE CHORUS }\n"
                                             "HARMONY main { C | F | G | C }\nTHEME TUNE { MOTIF C5 E5 G5 A5; RHYTHM 1/4 1/4 1/4 1/4 }\n"
                                             "TRACK LEAD { ROLE LEAD; REGISTER C4..D6; THEME TUNE; PROGRAM 0 }\n";
    writeSong(flat, "Flat", "C_MAJOR", 100, 0, repeat(kMotif, 4), repeat(kMotifRhythm, 4), "C | F | G | C");
    const fs::path albumFile = work / "album.json";
    writeAlbum(albumFile, false);
    TestProject p;
    p.dir = work / "project";
    if (!makeAlbum(p, albumFile, {{"t1", song}, {"t2", flat}})) return 1;
    const std::string before = albumHead(p);

    auto r = p.run({"album", "seam-window", "--track", "t1"});
    const Json reading = r.env["result"]["reading"];
    EXPECT(r.code == 0 && r.env["result"]["outcome"].asString() == "read" && reading["schema"].asString() == "mg.seam_onset_window/1" &&
               reading["window"].asInt() == 20 && reading["moved"].asInt() == 0 && reading["boundaries"].asArray().size() == 1,
           "grid song read at the default window: " + r.err + r.out);
    const mg::Composition grid = trackSong(p, 0);
    const auto plainGrid = mg::analysis::onsetWindowReading(grid, 0);
    EXPECT(valuesOf(reading) == valuesOf(mg::analysis::onsetWindowReadingJson(plainGrid.value())),
           "grid song: the windowed values equal the plain frozen reading");

    // Planted: the first note of section B moved 12 ticks before the boundary (a humanised onset that crossed it).
    const mg::Tick boundary = plainGrid.value().report.boundaries.empty() ? 0 : plainGrid.value().report.boundaries[0].tick;
    mg::Composition shifted = grid;
    int planted = 0;
    for (auto& t : shifted.tracks)
        for (auto& n : t.notes)
            if (n.start == boundary && boundary > 0) n.start -= 12, ++planted;
    for (auto& t : shifted.tracks)
        std::stable_sort(t.notes.begin(), t.notes.end(), [](const mg::Note& a, const mg::Note& b) { return a.start < b.start; });
    EXPECT(planted > 0, "a grid onset at the boundary was planted");
    const auto atDefault = mg::analysis::onsetWindowReading(shifted, mg::analysis::kOnsetWindowDefault);
    const auto atZero = mg::analysis::onsetWindowReading(shifted, 0);
    const Json jd = mg::analysis::onsetWindowReadingJson(atDefault.value()), jz = mg::analysis::onsetWindowReadingJson(atZero.value());
    EXPECT(valuesOf(jd) == valuesOf(reading) && jd["moved"].asInt() == planted, "default window: the shifted song reads like the grid song: " + jd.dump());
    EXPECT(valuesOf(jz) != valuesOf(reading) && jz["moved"].asInt() == 0, "window 0: the plain reading differs: " + jz.dump());
    const auto at11 = mg::analysis::onsetWindowReading(shifted, 11);
    EXPECT(valuesOf(mg::analysis::onsetWindowReadingJson(at11.value())) == valuesOf(jz), "a window smaller than the shift moves nothing");

    // Options and errors.
    auto w0 = p.run({"album", "seam-window", "--track", "t1", "--onset-window", "0"});
    EXPECT(w0.code == 0 && w0.env["result"]["reading"]["window"].asInt() == 0, "window 0 accepted: " + w0.out);
    for (const char* bad : {"481", "x"}) {
        auto b = p.run({"album", "seam-window", "--track", "t1", "--onset-window", bad});
        EXPECT(b.code != 0 && b.env["error"]["code"].asString() == "studio.usage.onset_window", std::string("window ") + bad + " refused: " + b.out);
    }
    EXPECT(!mg::analysis::onsetWindowReading(grid, -1).ok() && !mg::analysis::onsetWindowReading(grid, 481).ok() &&
               mg::analysis::onsetWindowReading(grid, 480).ok(), "core range 0..480");
    auto unknown = p.run({"album", "seam-window", "--track", "nope"});
    EXPECT(unknown.code != 0 && unknown.env["error"]["code"].asString() == "studio.usage.track", "unknown track refused: " + unknown.out);
    auto none = p.run({"album", "seam-window", "--track", "t2"});
    EXPECT(none.code == 0 && none.env["result"]["reading"]["boundaries"].asArray().empty() && none.env["result"]["reading"]["moved"].asInt() == 0,
           "one-section song: no boundaries, nothing moved: " + none.out);
    EXPECT(p.run({"album", "seam-window", "--track", "t1"}).out == r.out, "byte-identical rerun");
    EXPECT(albumHead(p) == before, "the album is unchanged");

    if (g_failures) return std::fprintf(stderr, "%d failure(s)\n", g_failures), 1;
    std::printf("album_g147_check: OK seamwindow\n");
    return 0;
}

// ---------------- bible guard (MG-1984 AC-1) ----------------
mg::album::BibleCandidate candidateOf(TestProject& p) {
    mg::album::BibleCandidate c;
    auto svc = ws::WorkspaceService::open(*p.store);
    ws::AlbumService albums(svc.value());
    auto h = albums.head();
    c.album = h.value()->album;
    auto in = albums.exportInputs(c.album);
    for (const auto& x : in.value()) c.songs.push_back(x.score ? std::optional<mg::Composition>(*x.score) : std::nullopt);
    return c;
}

std::string checksOf(const std::vector<mg::album::BibleFinding>& f) {
    std::string s;
    for (const auto& x : f) s += x.check + ":" + x.track + ":" + x.item + ";";
    return s;
}

int modeBibleGuard(const fs::path& work) {
    namespace al = mg::album;
    const fs::path albumFile = work / "album.json";
    writeAlbum(albumFile, true);
    const Songs songs = writeSongs(work);
    TestProject p;
    p.dir = work / "project";
    if (!makeAlbum(p, albumFile, {{"one", songs.one}, {"two", songs.two}})) return 1;
    const al::BibleCandidate clean = candidateOf(p);
    EXPECT(clean.songs.size() == 2 && clean.songs[0] && clean.songs[1], "both tracks have songs");

    int calls = 0;
    const al::BibleRepair never = [&](const al::BibleCandidate&, const std::vector<al::BibleFinding>&) -> std::optional<al::BibleCandidate> {
        ++calls;
        return std::nullopt;
    };
    // 1. Clean: passed, no repair call.
    auto r1 = al::guardBible(clean, never);
    EXPECT(r1.outcome == "passed" && r1.repairTurns == 0 && calls == 0 && r1.findings.empty(), "clean passed: " + checksOf(r1.findings));

    // 2. Wrong key, repaired by one call.
    al::BibleCandidate wrongKey = clean;
    wrongKey.album.tracks[0].key = "D major";
    calls = 0;
    const al::BibleRepair fixKey = [&](const al::BibleCandidate& c, const std::vector<al::BibleFinding>& f) -> std::optional<al::BibleCandidate> {
        ++calls;
        al::BibleCandidate x = c;
        for (const auto& y : f)
            if (y.check == "key") x.album.tracks[0].key = clean.album.tracks[0].key;
        return x;
    };
    auto r2 = al::guardBible(wrongKey, fixKey);
    EXPECT(r2.outcome == "repaired" && r2.repairTurns == 1 && calls == 1 && r2.findings.empty() && !r2.firstFindings.empty() &&
               r2.firstFindings[0].check == "key" && r2.candidate.album.tracks[0].key == clean.album.tracks[0].key,
           "wrong key repaired in one turn: " + checksOf(r2.firstFindings));

    // 3. Planted: a repair step that fixes only on its second call. One turn only: failed_after_repair, one call.
    calls = 0;
    const al::BibleRepair secondCall = [&](const al::BibleCandidate& c, const std::vector<al::BibleFinding>&) -> std::optional<al::BibleCandidate> {
        ++calls;
        if (calls < 2) return c;
        al::BibleCandidate x = c;
        x.album.tracks[0].key = clean.album.tracks[0].key;
        return x;
    };
    auto r3 = al::guardBible(wrongKey, secondCall);
    EXPECT(r3.outcome == "failed_after_repair" && r3.repairTurns == 1 && calls == 1 && !r3.findings.empty(),
           "fix-on-second-call step: failed after one repair turn, called once (calls " + std::to_string(calls) + ")");

    // 4. Planted: the only defect is a part name missing from the palette.
    al::BibleCandidate badName = clean;
    badName.songs[1]->tracks[0].name = "FIDDLE";
    const auto f4 = al::checkBible(badName);
    EXPECT(f4.size() == 1 && f4[0].check == "name" && f4[0].track == "two" && f4[0].item == "FIDDLE", "part name defect found: " + checksOf(f4));
    // Empty palette: part names are not checked.
    al::BibleCandidate noPalette = badName;
    noPalette.album.bible.palette.clear();
    EXPECT(al::checkBible(noPalette).empty(), "empty palette: no part-name check");

    // 5. Motif not in the bible: motif and name findings.
    al::BibleCandidate badMotif = clean;
    badMotif.album.tracks[1].motif = std::string("NOPE");
    EXPECT(checksOf(al::checkBible(badMotif)) == "motif:two:NOPE;name:two:NOPE;", "motif defect found: " + checksOf(al::checkBible(badMotif)));

    // 6. Register: a note far below the part's range.
    al::BibleCandidate low = clean;
    low.songs[0]->tracks[0].notes[0].pitch = 5;
    const auto f6 = al::checkBible(low);
    EXPECT(f6.size() == 1 && f6[0].check == "register" && f6[0].track == "one", "register defect found: " + checksOf(f6));

    // 7. A repair step that returns nothing: failed_after_repair with the first findings.
    calls = 0;
    auto r7 = al::guardBible(low, never);
    EXPECT(r7.outcome == "failed_after_repair" && calls == 1 && checksOf(r7.findings) == checksOf(r7.firstFindings), "no repair offered");

    // 8. A track without a song: only its plan is checked.
    al::BibleCandidate noSong = wrongKey;
    noSong.songs[0] = std::nullopt;
    EXPECT(checksOf(al::checkBible(noSong)) == "key:one:D major;", "track without a song: plan key only: " + checksOf(al::checkBible(noSong)));

    // 9. Keys compared as keys (review fix): "A# major" meets a "Bb major" bible key, "C ionian" meets "C major".
    {
        al::BibleCandidate enh = clean;
        enh.album.bible.keys = {"C major", "Bb major"};
        enh.album.tracks[1].key = "A# major";
        enh.songs[1] = std::nullopt;
        al::BibleCandidate ion = clean;
        ion.album.tracks[0].key = "C ionian";
        EXPECT(al::checkBible(enh).empty(), "A# major meets a Bb major bible key: " + checksOf(al::checkBible(enh)));
        EXPECT(al::checkBible(ion).empty(), "C ionian meets C major: " + checksOf(al::checkBible(ion)));
        // Planted: a text comparison reports both as findings.
        const auto textCompare = [](const al::BibleCandidate& c) {
            int n = 0;
            for (const auto& t : c.album.tracks) n += std::find(c.album.bible.keys.begin(), c.album.bible.keys.end(), t.key) == c.album.bible.keys.end();
            return n;
        };
        EXPECT(textCompare(enh) == 1 && textCompare(ion) == 1, "planted text comparison gives the false findings");
        al::BibleCandidate other = clean;
        other.album.tracks[0].key = "C minor";
        EXPECT(checksOf(al::checkBible(other)).rfind("key:one:C minor;", 0) == 0, "a different mode is still a finding: " + checksOf(al::checkBible(other)));
    }

    // 10. A repair is checked against the original bible and must keep the tracks (review fix).
    {
        const auto once = [&](std::function<void(al::BibleCandidate&)> change) {
            return al::BibleRepair([change](const al::BibleCandidate& c, const std::vector<al::BibleFinding>&) -> std::optional<al::BibleCandidate> {
                al::BibleCandidate x = c;
                change(x);
                return x;
            });
        };
        // Widening the bible to admit the wrong key: failed.
        auto widen = al::guardBible(wrongKey, once([](al::BibleCandidate& x) { x.album.bible.keys.push_back("D major"); }));
        EXPECT(widen.outcome == "failed_after_repair" && checksOf(widen.findings).find("key:one:D major") != std::string::npos &&
                   checksOf(widen.findings).find("repair::bible") != std::string::npos,
               "a repair that widens the bible fails: " + checksOf(widen.findings));
        // Dropping the defective track: failed.
        auto drop = al::guardBible(wrongKey, once([](al::BibleCandidate& x) {
            x.album.tracks.erase(x.album.tracks.begin());
            x.songs.erase(x.songs.begin());
        }));
        EXPECT(drop.outcome == "failed_after_repair" && checksOf(drop.findings).find("repair::tracks") != std::string::npos,
               "a repair that drops a track fails: " + checksOf(drop.findings));
        // Dropping the song with the register defect: failed.
        auto noSongRepair = al::guardBible(low, once([](al::BibleCandidate& x) { x.songs[0] = std::nullopt; }));
        EXPECT(noSongRepair.outcome == "failed_after_repair" && checksOf(noSongRepair.findings).find("repair:one:song") != std::string::npos,
               "a repair that drops a song fails: " + checksOf(noSongRepair.findings));
        // Planted: the earlier recheck against the repair's own bible passes the widened candidate.
        al::BibleCandidate widened = wrongKey;
        widened.album.bible.keys.push_back("D major");
        widened.songs[0] = std::nullopt;  // the song key would still differ
        EXPECT(al::checkBible(widened).empty(), "planted: checked against its own bible, the widened candidate passes");
        // A real repair still passes (case 2 again).
        EXPECT(al::guardBible(wrongKey, fixKey).outcome == "repaired", "an honest repair still passes");
    }

    // Ordering: findings of several tracks come in album order, then check.
    al::BibleCandidate many = badName;
    many.album.tracks[0].key = "D major";
    many.songs[0]->tracks[0].notes[0].pitch = 5;
    EXPECT(checksOf(al::checkBible(many)).rfind("key:one", 0) == 0 && checksOf(al::checkBible(many)).find("name:two:FIDDLE") != std::string::npos,
           "ordered by track then check: " + checksOf(al::checkBible(many)));
    const Json gj = al::bibleGuardJson(r3);
    EXPECT(gj["schema"].asString() == "mg.album.bible_guard/1" && gj["repair_turns"].asInt() == 1, "guard JSON");

    if (g_failures) return std::fprintf(stderr, "%d failure(s)\n", g_failures), 1;
    std::printf("album_g147_check: OK bibleguard\n");
    return 0;
}

int modeBibleCheck(const fs::path& work) {
    const fs::path albumFile = work / "album.json";
    writeAlbum(albumFile, true);
    const Songs songs = writeSongs(work);
    const fs::path fiddle = work / "fiddle.mgl";
    std::ofstream(fiddle, std::ios::binary) << "MGL 1\nCOMPOSITION \"Fiddle\"\nKEY C_MAJOR\nTEMPO 100\nMETER 4/4\nSECTION ONLY 6 BARS { TYPE VERSE }\n"
                                               "HARMONY main { C | F | G | C }\nTHEME TUNE { MOTIF " << repeat(kMotif, 4) << "; RHYTHM " << repeat(kMotifRhythm, 4)
                                            << " }\nTRACK FIDDLE { ROLE LEAD; REGISTER C4..D6; THEME TUNE; PROGRAM 0 }\n";
    TestProject p;
    p.dir = work / "project";
    if (!makeAlbum(p, albumFile, {{"one", songs.one}, {"two", fiddle}})) return 1;
    const std::string before = albumHead(p);
    auto r = p.run({"album", "bible-check"});
    const Json g = r.env["result"]["guard"];
    EXPECT(r.code == 0 && r.env["result"]["outcome"].asString() == "findings" && g["repair_turns"].asInt() == 0 &&
               g["findings"].asArray().size() == 1 && g["findings"].asArray()[0]["check"].asString() == "name" &&
               g["findings"].asArray()[0]["item"].asString() == "FIDDLE",
           "stored album: the part-name finding, no repair: " + r.err + r.out);
    EXPECT(p.run({"album", "bible-check"}).out == r.out, "byte-identical rerun");
    EXPECT(albumHead(p) == before, "the album is unchanged");

    TestProject q;
    q.dir = work / "clean";
    if (!makeAlbum(q, albumFile, {{"one", songs.one}})) return 1;
    auto c = q.run({"album", "bible-check"});
    EXPECT(c.code == 0 && c.env["result"]["outcome"].asString() == "passed" && c.env["result"]["guard"]["findings"].asArray().empty(),
           "clean album passed: " + c.out);

    if (g_failures) return std::fprintf(stderr, "%d failure(s)\n", g_failures), 1;
    std::printf("album_g147_check: OK biblecheck\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(album_g147_check, int argc, char** argv) {
    if (argc != 3) {
        std::fprintf(stderr, "usage: album_g147_check boundaries|lowenergy|continuity|seamwindow|bibleguard|biblecheck SCRATCH\n");
        return 2;
    }
    const std::string mode = argv[1];
    try {
        std::error_code ec;
        fs::remove_all(argv[2], ec);
        fs::create_directories(argv[2]);
        if (mode == "boundaries") return modeBoundaries(argv[2]);
        if (mode == "lowenergy") return modeLowEnergy(argv[2]);
        if (mode == "continuity") return modeContinuity(argv[2]);
        if (mode == "seamwindow") return modeSeamWindow(argv[2]);
        if (mode == "bibleguard") return modeBibleGuard(argv[2]);
        if (mode == "biblecheck") return modeBibleCheck(argv[2]);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        return 1;
    }
    std::fprintf(stderr, "unknown mode\n");
    return 2;
}
