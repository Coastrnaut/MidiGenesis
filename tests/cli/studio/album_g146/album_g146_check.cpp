// R7-G146 album checks (in process on a memory workspace through mg_studio_cli, Qt-free, every preset, offline, 0 USD).
// Songs are synthetic MGL plans written by the test (no copied music):
//   one   - C major, lead PROGRAM 0, the bible motif M (C5 E5 G5 A5 G5) four times;
//   two   - C major, lead PROGRAM 81 (off the palette), an unrelated tune;
//   three - F major, lead PROGRAM 0, M transposed +5 four times over other chords (re-harmonised, not followed).
// Modes:
//   album_g146_check findings <scratch>   cli.studio.album_finding_located (MG-1419 AC-2)
//   album_g146_check tie <scratch>        cli.studio.album_arc_identical_tie (MG-1419 AC-3)
// Each prints "album_g146_check: OK <mode>".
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
        h.program = "album_g146_check";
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
               const std::string& motif, const std::string& rhythm, const std::string& harmony) {
    std::ofstream(f, std::ios::binary) << "MGL 1\nCOMPOSITION \"" << title << "\"\nKEY " << key << "\nTEMPO " << tempo
                                       << "\nMETER 4/4\nSECTION ONLY 6 BARS { TYPE VERSE }\nHARMONY main { " << harmony
                                       << " }\nTHEME TUNE { MOTIF " << motif << "; RHYTHM " << rhythm
                                       << " }\nTRACK LEAD { ROLE LEAD; REGISTER C4..D6; THEME TUNE; PROGRAM " << program << " }\n";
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
    a.title = "G146 album";
    a.bible.keys = {"C major", "F major"};
    a.bible.palette = {{"lead", 0}};
    if (withMotif) a.bible.motifs = {{"M", std::string("MOTIF ") + kMotif + "; RHYTHM " + kMotifRhythm}};
    std::ofstream(f, std::ios::binary) << mg::album::albumToJson(a).dump(1);
}

bool makeAlbum(TestProject& p, const fs::path& albumFile, const std::vector<std::pair<std::string, fs::path>>& tracks) {
    fs::create_directories(p.dir);
    if (!ws::WorkspaceService::create(*p.store, "g146").ok()) return false;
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

// The AC-2 rule on one findings document: every finding names its track, position and seam (or the one-track note) and
// its subject. Returns the defects (empty: valid).
std::vector<std::string> findingDefects(const Json& doc, std::size_t tracks) {
    std::vector<std::string> d;
    if (doc["schema"].asString() != "mg.album.findings/1") d.push_back("schema");
    for (const auto& f : doc["findings"].asArray()) {
        const std::string kind = f["kind"].asString();
        if (f["track"].asString().empty() || f["position"].asInt(0) < 1) d.push_back(kind + ": no track");
        if (tracks >= 2) {
            if (!f["seam"].isObject() || f["seam"]["from"].asString().empty() || f["seam"]["to"].asString().empty() ||
                f["seam"]["join"].asInt(0) < 1)
                d.push_back(kind + ": no seam");
        } else if (!f["seam"].isNull() || f["seam_note"].asString() != "no seam (one track)") {
            d.push_back(kind + ": one-track album without the seam note");
        }
        if (kind == "palette") {
            if (f["part"].asString().empty() || !f["program"].isNumber() || f["rule"]["field"].asString() != "palette")
                d.push_back("palette: no part, program or rule");
        } else if (kind == "reprise") {
            const Json& o = f["occurrence"];
            if (o["motif"].asString().empty() || o["part"].asString().empty() || o["voice"].asString().empty() ||
                o["bar"].asInt(0) < 1 || o["form"].asString().empty() || o["type"].asString().empty() || !o["semitones"].isNumber() ||
                !f["left_to_author"].asBool(false))
                d.push_back("reprise: occurrence incomplete");
        } else if (kind == "near_duplicate") {
            if (f["other_track"].asString().empty() || f["representation"].asString().empty() || f["flag"].asString().empty())
                d.push_back("near_duplicate: no pair");
        } else {
            d.push_back("unknown kind " + kind);
        }
    }
    return d;
}

std::size_t countKind(const Json& doc, const std::string& kind) {
    std::size_t n = 0;
    for (const auto& f : doc["findings"].asArray()) n += f["kind"].asString() == kind;
    return n;
}

// ---------------- findings (MG-1419 AC-2) ----------------
int modeFindings(const fs::path& work) {
    const Songs s = writeSongs(work);
    const fs::path withMotif = work / "album_motif.json", noMotif = work / "album_plain.json";
    writeAlbum(withMotif, true);
    writeAlbum(noMotif, false);

    TestProject p;
    p.dir = work / "project";
    if (!makeAlbum(p, withMotif, {{"t1", s.one}, {"t2", s.two}, {"t3", s.three}})) return 1;
    const std::string before = albumHead(p);
    auto r = p.run({"album", "findings"});
    EXPECT(r.code == 0 && r.env["result"]["outcome"].asString() == "listed", "findings listed: " + r.err + r.out);
    const Json doc = r.env["result"]["findings"];
    auto defects = findingDefects(doc, 3);
    for (const auto& x : defects) EXPECT(false, "defect: " + x);
    EXPECT(doc["findings"].size() > 0, "findings are listed, not only counts");
    // Reprises: only in t3, from t1, with the seam t2 -> t3, transposed +5.
    std::size_t reprises = 0;
    for (const auto& f : doc["findings"].asArray()) {
        if (f["kind"].asString() != "reprise") continue;
        ++reprises;
        EXPECT(f["track"].asString() == "t3" && f["position"].asInt() == 3, "a reprise is in t3");
        EXPECT(f["seam"]["from"].asString() == "t2" && f["seam"]["to"].asString() == "t3" && f["seam"]["join"].asInt() == 2,
               "the reprise names the seam t2 -> t3");
        EXPECT(f["first_track"].asString() == "t1", "the motif was first heard in t1");
        EXPECT(f["occurrence"]["motif"].asString() == "M" && f["occurrence"]["semitones"].asInt() == 5 &&
                   f["occurrence"]["form"].asString() == "prime",
               "the reprise is M, prime, +5 semitones, got " + f["occurrence"].dump());
        EXPECT(f["statement"].asString().find("left to the author") != std::string::npos, "the reprise is left to the author");
    }
    EXPECT(reprises >= 1 && static_cast<long long>(reprises) == doc["counts"]["reprise"].asInt(-1), "reprises found and counted: " + std::to_string(reprises));
    EXPECT(countKind(doc, "near_duplicate") == 0, "a reprise is never a near-duplicate: " + doc.dump());
    // Palette: t2's lead (program 81), seam t1 -> t2.
    EXPECT(countKind(doc, "palette") == 1, "one palette finding");
    for (const auto& f : doc["findings"].asArray())
        if (f["kind"].asString() == "palette")
            EXPECT(f["track"].asString() == "t2" && f["program"].asInt() == 81 && f["seam"]["from"].asString() == "t1" &&
                       f["rule"]["programs"].size() == 1 && f["rule"]["programs"].asArray()[0].asInt() == 0,
                   "palette finding names t2, program 81, seam t1 -> t2 and the palette, got " + f.dump());
    // Read-only and deterministic.
    auto r2 = p.run({"album", "findings"});
    EXPECT(r2.out == r.out, "a second run is byte-identical");
    EXPECT(albumHead(p) == before, "the album is unchanged");

    // Planted faults: (a) a finding that keeps only a count, (b) the reprise relabelled near_duplicate.
    {
        Json bad = doc;
        Json list = Json::array();
        bool cut = false;
        for (const auto& f : doc["findings"].asArray()) {
            Json g = f;
            if (!cut) {
                g = Json::object();
                g["kind"] = f["kind"];
                g["count"] = 1;
                cut = true;
            }
            list.push(g);
        }
        bad["findings"] = list;
        EXPECT(!findingDefects(bad, 3).empty(), "planted (a): a count-only finding is rejected");
    }
    {
        Json bad = doc;
        Json list = Json::array();
        for (const auto& f : doc["findings"].asArray()) {
            Json g = f;
            if (f["kind"].asString() == "reprise") g["kind"] = "near_duplicate";
            list.push(g);
        }
        bad["findings"] = list;
        EXPECT(!findingDefects(bad, 3).empty() && countKind(bad, "near_duplicate") > 0, "planted (b): a reprise labelled near_duplicate is rejected");
    }

    // The guard is live: the same material without a bible motif is a near-duplicate of t1, owned by t3.
    TestProject q;
    q.dir = work / "project_plain";
    if (!makeAlbum(q, noMotif, {{"t1", s.one}, {"t2", s.two}, {"t3", s.three}})) return 1;
    auto u = q.run({"album", "findings"});
    const Json udoc = u.env["result"]["findings"];
    EXPECT(u.code == 0 && findingDefects(udoc, 3).empty(), "undeclared album findings valid: " + u.err);
    EXPECT(countKind(udoc, "reprise") == 0, "no bible motif, no reprise");
    bool dupT3 = false;
    for (const auto& f : udoc["findings"].asArray())
        if (f["kind"].asString() == "near_duplicate" && f["track"].asString() == "t3" && f["other_track"].asString() == "t1" &&
            f["seam"]["to"].asString() == "t3")
            dupT3 = true;
    EXPECT(dupT3, "the undeclared copy is a near-duplicate finding of t3 against t1: " + udoc.dump());

    // A one-track album: no seam, and it says so.
    TestProject o;
    o.dir = work / "project_one";
    if (!makeAlbum(o, withMotif, {{"solo", s.two}})) return 1;
    auto one = o.run({"album", "findings"});
    const Json odoc = one.env["result"]["findings"];
    EXPECT(one.code == 0 && countKind(odoc, "palette") == 1 && findingDefects(odoc, 1).empty(), "one-track album: palette finding without a seam");

    if (g_failures) return std::fprintf(stderr, "%d failure(s)\n", g_failures), 1;
    std::printf("album_g146_check: OK findings\n");
    return 0;
}

// ---------------- tie (MG-1419 AC-3) ----------------
// Planted rank: the album order's position when the orders are sorted by score and then by their track-id sequence (an
// input-order tie break). It is the fault the AC names: it moves when two identical tracks swap.
std::size_t plantedRank(const mg::album::Album& a, const std::vector<mg::album::TrackReadings>& rd, const std::string& profile) {
    std::vector<std::size_t> perm(rd.size());
    std::iota(perm.begin(), perm.end(), std::size_t{0});
    std::vector<std::pair<std::size_t, std::vector<std::string>>> all;
    do {
        std::vector<mg::album::TrackReadings> o;
        std::vector<std::string> ids;
        for (auto i : perm) {
            o.push_back(rd[i]);
            ids.push_back(a.tracks[i].id);
        }
        all.push_back({mg::album::orderProfileScore(profile, o, a.margin).value_or(0), ids});
    } while (std::next_permutation(perm.begin(), perm.end()));
    std::sort(all.begin(), all.end());
    std::vector<std::string> albumIds;
    for (const auto& t : a.tracks) albumIds.push_back(t.id);
    for (std::size_t k = 0; k < all.size(); ++k)
        if (all[k].second == albumIds) return k + 1;
    return 0;
}

int modeTie(const fs::path& work) {
    const Songs s = writeSongs(work);
    const fs::path albumFile = work / "album.json";
    writeAlbum(albumFile, true);
    TestProject p;
    p.dir = work / "project";
    // a and b are the same song (identical readings); c and d differ.
    if (!makeAlbum(p, albumFile, {{"a", s.one}, {"c", s.two}, {"b", s.one}, {"d", s.three}})) return 1;
    const char* profiles[] = {"classic-v1", "rise-v1", "arch-v1"};
    std::map<std::string, Json> first;
    std::map<std::string, std::size_t> plantedFirst;
    for (int pass = 0; pass < 2; ++pass) {
        auto svc = ws::WorkspaceService::open(*p.store);
        ws::AlbumService albums(svc.value());
        const auto head = albums.head().value().value();
        auto readings = albums.readings(head.album).value();
        for (const char* prof : profiles) {
            auto r = p.run({"album", "arc", "--order-profile", prof, "--rank"});
            auto plain = p.run({"album", "arc", "--order-profile", prof});
            EXPECT(!plain.env["result"]["arc"].contains("rank") && !plain.env["result"]["arc"].contains("ties"), std::string("without --rank the MG-702 result is unchanged ") + prof);
            EXPECT(r.code == 0 && r.env["result"]["outcome"].asString() == "scored", std::string("arc scored ") + prof + ": " + r.err);
            const Json& arc = r.env["result"]["arc"];
            EXPECT(arc["orders"].asInt() == 24 && arc["method"].asString() == "exhaustive", std::string("all 24 orders compared ") + prof);
            auto direct = mg::album::arcBaseline(head.album, readings, std::string(prof));
            EXPECT(direct.ok() && arc["observed_score"].asInt() == static_cast<long long>(direct->observedScore) &&
                       arc["distribution"].dump() == mg::album::arcBaselineToJson(direct.value())["distribution"].dump(),
                   std::string("pre-existing arc fields equal the core call ") + prof);
            std::size_t better = 0, equal = 0;
            for (const auto& [score, count] : direct->distribution) {
                if (score < direct->observedScore) better += count;
                if (score == direct->observedScore) equal += count;
            }
            EXPECT(arc["rank"].asInt() == static_cast<long long>(better + 1), std::string("rank = 1 + better orders ") + prof);
            EXPECT(arc["ties"].asInt() == static_cast<long long>(equal - 1) && arc["ties"].asInt() >= 1,
                   std::string("the identical-track swap is among the ties ") + prof);
            EXPECT(arc["tie_statement"].asString().rfind("tie: ", 0) == 0, std::string("the tie is stated ") + prof);
            const std::size_t planted = plantedRank(head.album, readings, prof);
            if (pass == 0) {
                first[prof] = arc;
                plantedFirst[prof] = planted;
            } else {
                for (const char* k : {"rank", "ties", "percentile", "observed_score", "tie_statement"})
                    EXPECT(arc[k].dump() == first[prof][k].dump(), std::string("swapping identical tracks keeps ") + k + " under " + prof);
            }
            if (pass == 1)
                EXPECT(planted != plantedFirst[prof],
                       std::string("planted (c): an input-order rank changes with the swap under ") + prof);
        }
        if (pass == 0) {  // swap a and b (positions 1 and 3) and store it as a new album revision
            mg::album::Album next = head.album;
            std::swap(next.tracks[0], next.tracks[2]);
            auto c = albums.commit(next, head.token(), "swap identical tracks", ws::hostActor(ws::Host::Cli));
            EXPECT(c.ok(), "swap committed");
        }
    }
    if (g_failures) return std::fprintf(stderr, "%d failure(s)\n", g_failures), 1;
    std::printf("album_g146_check: OK tie\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(album_g146_check, int argc, char** argv) {
    if (argc != 3) {
        std::fprintf(stderr, "usage: album_g146_check findings|tie SCRATCH\n");
        return 2;
    }
    const std::string mode = argv[1];
    try {
        std::error_code ec;
        fs::remove_all(argv[2], ec);
        fs::create_directories(argv[2]);
        if (mode == "findings") return modeFindings(argv[2]);
        if (mode == "tie") return modeTie(argv[2]);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        return 1;
    }
    std::fprintf(stderr, "unknown mode\n");
    return 2;
}
