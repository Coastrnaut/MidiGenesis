// R7-G146 album checks (in process on a memory workspace through mg_studio_cli, Qt-free, every preset, offline, 0 USD).
// Songs are synthetic MGL plans written by the test (no copied music):
//   one   - C major, lead PROGRAM 0, the bible motif M (C5 E5 G5 A5 G5) four times;
//   two   - C major, lead PROGRAM 81 (off the palette), an unrelated tune;
//   three - F major, lead PROGRAM 0, M transposed +5 four times over other chords (re-harmonised, not followed).
// Modes:
//   album_g146_check findings <scratch>   cli.studio.album_finding_located (MG-1419 AC-2)
//   album_g146_check tie <scratch>        cli.studio.album_arc_identical_tie (MG-1419 AC-3)
//   album_g146_check motif <scratch>      cli.studio.album_motif_transposed (MG-1415 AC-4)
//   album_g146_check cues <scratch>       cli.studio.album_cue_cumulative (MG-3107; audio only in <scratch>)
//   album_g146_check deciding <scratch>   cli.studio.album_arc_deciding_pair (MG-1421 AC-4)
// Each prints "album_g146_check: OK <mode>".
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


// ---------------- motif (MG-1415 AC-4) ----------------
const Json* cellOf(const Json& map, const std::string& song) {
    for (const auto& c : map["motifs"].asArray()[0]["cells"].asArray())
        if (c["song"].asString() == song) return &c;
    return nullptr;
}

std::vector<int> leadPitches(TestProject& p, const std::string& trackId) {
    auto svc = ws::WorkspaceService::open(*p.store);
    ws::AlbumService albums(svc.value());
    const auto head = albums.head().value().value();
    auto src = albums.trackSources(head.album).value();
    std::vector<int> out;
    for (std::size_t i = 0; i < head.album.tracks.size(); ++i)
        if (head.album.tracks[i].id == trackId && src[i].snapshot)
            for (const auto& t : src[i].snapshot->envelope.score.tracks)
                if (t.name == "LEAD")
                    for (const auto& n : t.notes) out.push_back(n.pitch);
    return out;
}

bool containsRun(const std::vector<int>& hay, const std::vector<int>& needle) {
    if (needle.empty() || hay.size() < needle.size()) return false;
    return std::search(hay.begin(), hay.end(), needle.begin(), needle.end()) != hay.end();
}

int modeMotif(const fs::path& work) {
    const Songs s = writeSongs(work);
    const fs::path rh = work / "three_rh.mgl", broken = work / "three_broken.mgl";
    // t3: M five semitones higher in F major over other chords, voiced by a KEYS part (re-harmonised).
    writeSong(rh, "Three again", "F_MAJOR", 120, 0, repeat("F5 A5 C6 D6 C6", 4), repeat(kMotifRhythm, 4), "Dm | Gm | Bb | C",
              "TRACK KEYS { ENGINE comp_block; ROLE PIANO; REGISTER C3..C5; PROGRAM 0 }\n");
    // Planted: one interval of M changed (+4 +3 +4 -4 instead of +4 +3 +2 -2).
    writeSong(broken, "Three broken", "F_MAJOR", 120, 0, repeat("F5 A5 C6 E6 C6", 4), repeat(kMotifRhythm, 4), "Dm | Gm | Bb | C",
              "TRACK KEYS { ENGINE comp_block; ROLE PIANO; REGISTER C3..C5; PROGRAM 0 }\n");
    const fs::path albumFile = work / "album.json";
    writeAlbum(albumFile, true);

    TestProject p;
    p.dir = work / "project";
    if (!makeAlbum(p, albumFile, {{"t1", s.one}, {"t2", s.two}, {"t3", rh}})) return 1;
    const std::string before = albumHead(p);
    auto plain = p.run({"album", "motif-map"});
    auto linked = p.run({"album", "motif-map", "--order-links"});
    auto again = p.run({"album", "motif-map", "--order-links"});
    EXPECT(plain.code == 0 && linked.code == 0 && plain.env["result"]["outcome"].asString() == "mapped", "motif-map runs: " + linked.err);
    const Json& map = linked.env["result"]["map"];
    // Found by interval pattern in t3: every whole use is +5; none in t2; t1 at 0.
    const Json* c1 = cellOf(map, "t1");
    const Json* c2 = cellOf(map, "t2");
    const Json* c3 = cellOf(map, "t3");
    EXPECT(c1 && c2 && c3, "three cells");
    if (c1 && c2 && c3) {
        std::size_t whole3 = 0;
        for (const auto& o : (*c3)["occurrences"].asArray())
            if (o["type"].asString() != "fragmented") {
                ++whole3;
                EXPECT(o["semitones"].asInt() == 5 && o["track"].asString() == "LEAD", "t3 use is +5 in LEAD, got " + o.dump());
            }
        EXPECT(whole3 >= 1 && (*c3)["whole_uses"].asInt() == static_cast<long long>(whole3),
               "the transposed, re-harmonised motif is found in t3: " + std::to_string(whole3));
        EXPECT((*c2)["whole_uses"].asInt(-1) == 0, "no use in t2");
        EXPECT((*c1)["whole_uses"].asInt() >= 1, "t1 states the motif");
    }
    // Planted fault 1: an absolute-pitch matcher (t1's first five lead pitches searched in t3's lead) misses it.
    {
        const auto p1 = leadPitches(p, "t1"), p3 = leadPitches(p, "t3");
        const std::vector<int> motifPitches(p1.begin(), p1.begin() + std::min<std::size_t>(5, p1.size()));
        EXPECT(motifPitches.size() == 5 && containsRun(p1, motifPitches), "the motif pitches are in t1");
        EXPECT(!containsRun(p3, motifPitches), "planted: an exact-pitch search misses the transposed motif in t3");
    }
    // The map member is unchanged by the option, and without it there is no order_links member.
    EXPECT(plain.env["result"]["map"].dump() == map.dump(), "the map is byte-identical with and without --order-links");
    EXPECT(!plain.env["result"].contains("order_links"), "no order_links without the option");
    EXPECT(again.out == linked.out, "same seed, byte-identical output");
    // Links: album order t1 t2 t3 has 2 pairs, 0 links; the shuffled order differs and its links follow the cells.
    const Json& ol = linked.env["result"]["order_links"];
    EXPECT(ol["schema"].asString() == "mg.album.motif_order_links/1" && ol["seed"].asInt() == 20261203, "order links schema and seed");
    const Json& m0 = ol["motifs"].asArray()[0];
    EXPECT(m0["album"]["pairs"].size() == 2 && m0["album"]["linked"].asInt(-1) == 0, "album order: 2 pairs, 0 links: " + m0.dump());
    std::vector<std::string> sh;
    for (const auto& id : ol["shuffled"]["order"].asArray()) sh.push_back(id.asString());
    EXPECT(sh.size() == 3 && sh != std::vector<std::string>({"t1", "t2", "t3"}), "the shuffled order differs from the album order");
    std::vector<std::string> sorted = sh;
    std::sort(sorted.begin(), sorted.end());
    EXPECT(sorted == std::vector<std::string>({"t1", "t2", "t3"}), "the shuffled order holds the same tracks");
    {
        const std::map<std::string, bool> carries = {{"t1", true}, {"t2", false}, {"t3", true}};
        long long want = 0;
        for (std::size_t i = 0; i + 1 < sh.size(); ++i) want += carries.at(sh[i]) && carries.at(sh[i + 1]);
        EXPECT(m0["shuffled"]["linked"].asInt(-1) == want, "shuffled links recomputed from the cells: want " + std::to_string(want));
        std::size_t i = 0;
        for (const auto& pr : m0["shuffled"]["pairs"].asArray()) {
            EXPECT(i + 1 < sh.size() && pr["from"].asString() == sh[i] && pr["to"].asString() == sh[i + 1], "shuffled pairs follow its order");
            ++i;
        }
    }
    auto seeded = p.run({"album", "motif-map", "--order-links", "--seed", "7"});
    EXPECT(seeded.code == 0 && seeded.env["result"]["order_links"]["seed"].asInt() == 7, "--seed names the shuffle");
    EXPECT(albumHead(p) == before, "the album is unchanged");

    // Planted fault 2: a line that breaks the interval pattern has no whole use.
    TestProject b;
    b.dir = work / "project_broken";
    if (!makeAlbum(b, albumFile, {{"t1", s.one}, {"t2", s.two}, {"t3", broken}})) return 1;
    auto br = b.run({"album", "motif-map", "--order-links"});
    const Json* cb = cellOf(br.env["result"]["map"], "t3");
    EXPECT(br.code == 0 && cb && (*cb)["whole_uses"].asInt(-1) == 0, "planted: the broken pattern is not a use");

    // MG-5339: beside M a motif of two notes, which is not searched: its status and no pairs. M's own entry is the same as without it.
    {
        mg::album::Album a;
        a.title = "G146 album";
        a.bible.keys = {"C major", "F major"};
        a.bible.palette = {{"lead", 0}};
        a.bible.motifs = {{"M", std::string("MOTIF ") + kMotif + "; RHYTHM " + kMotifRhythm}, {"TINY", "MOTIF C5 E5; RHYTHM 1/4 1/4"}};
        const fs::path two = work / "album_two.json";
        std::ofstream(two, std::ios::binary) << mg::album::albumToJson(a).dump(1);
        TestProject t;
        t.dir = work / "project_two";
        if (!makeAlbum(t, two, {{"t1", s.one}, {"t2", s.two}, {"t3", rh}})) return 1;
        auto tr = t.run({"album", "motif-map", "--order-links"});
        const Json& list = tr.env["result"]["order_links"]["motifs"];
        EXPECT(tr.code == 0 && list.size() == 2, "both motifs are listed: " + tr.err);
        if (list.size() == 2) {
            const Json& tiny = list.asArray()[1];
            EXPECT(tiny["status"].asString() == "not_searchable" && tiny["album"]["pairs"].size() == 0 && tiny["shuffled"]["pairs"].size() == 0 &&
                       tiny["album"]["linked"].asInt(-1) == 0 && tiny["shuffled"]["linked"].asInt(-1) == 0,
                   "a motif that was not searched has no pairs: " + tiny.dump());
            EXPECT(list.asArray()[0].dump() == m0.dump(), "the searched motif's links are unchanged");
        }
    }

    // One track: no other order.
    TestProject o;
    o.dir = work / "project_one";
    if (!makeAlbum(o, albumFile, {{"solo", s.one}})) return 1;
    auto one = o.run({"album", "motif-map", "--order-links"});
    const Json& ool = one.env["result"]["order_links"];
    EXPECT(one.code == 0 && ool["shuffled"].isNull() && ool["shuffled_note"].asString() == "no other order (one track)" &&
               ool["motifs"].asArray()[0]["album"]["pairs"].size() == 0,
           "one track: no pair and no shuffled order");

    if (g_failures) return std::fprintf(stderr, "%d failure(s)\n", g_failures), 1;
    std::printf("album_g146_check: OK motif\n");
    return 0;
}

// ---------------- cues (MG-3107) ----------------
std::string slurp(const fs::path& f) {
    std::ifstream in(f, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

// Independent length: the latest note end through the song's own time map, as exact microseconds, to the millisecond.
std::vector<std::pair<std::string, long long>> independentLengths(TestProject& p) {
    auto svc = ws::WorkspaceService::open(*p.store);
    ws::AlbumService albums(svc.value());
    const auto head = albums.head().value().value();
    auto src = albums.trackSources(head.album).value();
    std::vector<std::pair<std::string, long long>> out;
    for (std::size_t i = 0; i < head.album.tracks.size(); ++i) {
        long long ms = -1;
        if (src[i].snapshot) {
            const auto& score = src[i].snapshot->envelope.score;
            mg::Tick end = 0;
            for (const auto& t : score.tracks)
                for (const auto& n : t.notes) end = std::max(end, n.end());
            ms = std::llround(score.timeMap.tickToMicros(end).toDouble() / 1000.0);
        }
        out.emplace_back(head.album.tracks[i].id, ms);
    }
    return out;
}

struct PreviewSeen {
    std::string stem;
    Json report;
    bool mid = false, wav = false;
};

long long msOf(const Json& seconds) { return std::llround(seconds.asDouble() * 1000.0); }

std::vector<std::string> cueDefects(const Json& sheet, const std::string& csv, const std::vector<std::pair<std::string, long long>>& lengths,
                                    const std::vector<PreviewSeen>& previews) {
    std::vector<std::string> d;
    const auto& rows = sheet["rows"].asArray();
    if (rows.size() != lengths.size()) d.push_back("rows " + std::to_string(rows.size()) + " for " + std::to_string(lengths.size()) + " songs");
    const long long csvRows = static_cast<long long>(std::count(csv.begin(), csv.end(), '\n')) - 1;
    if (csvRows != static_cast<long long>(lengths.size())) d.push_back("csv has " + std::to_string(csvRows) + " song lines");
    long long cum = 0;
    for (std::size_t k = 0; k < rows.size() && k < lengths.size(); ++k) {
        const Json& r = rows[k];
        const std::string at = "row " + std::to_string(k + 1);
        if (r["position"].asInt() != static_cast<long long>(k + 1) || r["id"].asString() != lengths[k].first) d.push_back(at + ": not in album order");
        if (msOf(r["length_seconds"]) != lengths[k].second)
            d.push_back(at + ": length " + std::to_string(msOf(r["length_seconds"])) + " ms, measured " + std::to_string(lengths[k].second));
        if (msOf(r["start_seconds"]) != cum) d.push_back(at + ": start " + std::to_string(msOf(r["start_seconds"])) + " ms, cumulative " + std::to_string(cum));
        if (msOf(r["gap_seconds"]) != 0) d.push_back(at + ": gap not 0");
        cum += lengths[k].second;
    }
    if (msOf(sheet["total_seconds"]) != cum) d.push_back("total " + std::to_string(msOf(sheet["total_seconds"])) + " ms, sum " + std::to_string(cum));
    const std::size_t joins = lengths.empty() ? 0 : lengths.size() - 1;
    if (previews.size() != joins) d.push_back(std::to_string(previews.size()) + " previews for " + std::to_string(joins) + " joins");
    for (std::size_t k = 0; k < previews.size(); ++k) {
        const auto& pv = previews[k];
        char want[32];
        std::snprintf(want, sizeof want, "transition-%02u-%02u", static_cast<unsigned>(k + 1), static_cast<unsigned>(k + 2));
        if (pv.stem != want) d.push_back("preview " + pv.stem + " where " + want + " belongs");
        if (!pv.mid || !pv.wav) d.push_back(pv.stem + ": missing MIDI or audio");
        const Json& f = pv.report["from"];
        const Json& t = pv.report["to"];
        if (k + 1 < lengths.size() &&
            (f["position"].asInt() != static_cast<long long>(k + 1) || t["position"].asInt() != static_cast<long long>(k + 2) ||
             f["id"].asString() != lengths[k].first || t["id"].asString() != lengths[k + 1].first))
            d.push_back(pv.stem + ": names the wrong songs");
        if (f["notes"].asInt() <= 0 || t["notes"].asInt() <= 0) d.push_back(pv.stem + ": a side has no notes");
    }
    return d;
}

bool isWav(const std::string& b) { return b.size() > 44 && b.compare(0, 4, "RIFF") == 0 && b.compare(8, 4, "WAVE") == 0; }

struct CueRun {
    Json sheet;
    std::string csv;
    std::vector<PreviewSeen> previews;
    std::map<std::string, std::string> files;  // name -> bytes
    bool ok = true;
};

CueRun writeCues(TestProject& p, const fs::path& out) {
    CueRun r;
    fs::remove_all(out);  // a rerun of the test starts clean (the scratch folder is under the build tree)
    fs::create_directories(out);
    auto cue = p.run({"album", "cue-sheet", "--out", out.generic_string(), "--gap", "0"});
    EXPECT(cue.code == 0 && cue.env["result"]["outcome"].asString() == "exported", "cue-sheet runs: " + cue.err + cue.out.substr(0, 400));
    for (const char* from : {"1", "2"}) {
        auto tr = p.run({"album", "transition", "--from", from, "--out", out.generic_string(), "--wav"});
        EXPECT(tr.code == 0, std::string("transition --from ") + from + ": " + tr.err + tr.out.substr(0, 400));
    }
    auto third = p.run({"album", "transition", "--from", "3", "--out", out.generic_string()});
    EXPECT(third.code != 0 && third.out.find("studio.usage.from") != std::string::npos, "no transition after the last song");
    for (const auto& e : fs::directory_iterator(out)) r.files[e.path().filename().generic_string()] = slurp(e.path());
    auto sj = Json::parse(r.files["album.cues.json"]);
    r.ok = sj.ok();
    if (sj.ok()) r.sheet = sj.value();
    r.csv = r.files["album.cues.csv"];
    for (const auto& [name, bytes] : r.files) {
        if (name.rfind("transition-", 0) != 0 || name.size() < 6 || name.compare(name.size() - 5, 5, ".json") != 0 ||
            name.find("manifest") != std::string::npos)
            continue;
        PreviewSeen pv;
        pv.stem = name.substr(0, name.size() - 5);
        auto rj = Json::parse(bytes);
        if (rj.ok()) pv.report = rj.value();
        pv.mid = r.files.count(pv.stem + ".mid") && r.files[pv.stem + ".mid"].compare(0, 4, "MThd") == 0;
        pv.wav = r.files.count(pv.stem + ".wav") && isWav(r.files[pv.stem + ".wav"]);
        r.previews.push_back(std::move(pv));
    }
    return r;
}

int modeCues(const fs::path& work) {
    const Songs s = writeSongs(work);
    const fs::path albumFile = work / "album.json";
    writeAlbum(albumFile, true);
    TestProject p;
    p.dir = work / "project";
    if (!makeAlbum(p, albumFile, {{"t1", s.one}, {"t2", s.two}, {"t3", s.three}})) return 1;
    const std::string before = albumHead(p);
    const auto lengths = independentLengths(p);
    EXPECT(lengths.size() == 3 && lengths[0].second > 0 && lengths[1].second > 0 && lengths[2].second > 0, "three measured songs");

    CueRun a = writeCues(p, work / "out_a");
    EXPECT(a.ok, "the cue sheet JSON parses");
    const auto defects = cueDefects(a.sheet, a.csv, lengths, a.previews);
    for (const auto& d : defects) std::fprintf(stderr, "defect: %s\n", d.c_str());
    EXPECT(defects.empty(), "the real run is accepted");
    EXPECT(a.previews.size() == 2, "two transition previews");

    // Planted 1: row 2 starts 1 ms late.
    {
        Json bad = a.sheet;
        Json rows = bad["rows"];
        Json r2 = rows.asArray()[1];
        r2["start_seconds"] = (msOf(r2["start_seconds"]) + 1) / 1000.0;
        Json nr = Json::array();
        for (std::size_t i = 0; i < rows.size(); ++i) nr.push(i == 1 ? r2 : rows.asArray()[i]);
        bad["rows"] = nr;
        EXPECT(!cueDefects(bad, a.csv, lengths, a.previews).empty(), "planted: a start shifted by 1 ms is rejected");
    }
    // Planted 2: rows 1 and 2 swapped.
    {
        Json bad = a.sheet;
        const auto& rows = a.sheet["rows"].asArray();
        Json nr = Json::array();
        nr.push(rows[1]);
        nr.push(rows[0]);
        nr.push(rows[2]);
        bad["rows"] = nr;
        EXPECT(!cueDefects(bad, a.csv, lengths, a.previews).empty(), "planted: swapped rows are rejected");
    }
    // Planted 3: the second preview is missing.
    {
        auto fewer = a.previews;
        if (!fewer.empty()) fewer.pop_back();
        EXPECT(!cueDefects(a.sheet, a.csv, lengths, fewer).empty(), "planted: a missing preview is rejected");
    }
    // Determinism and no change to the album.
    CueRun b = writeCues(p, work / "out_b");
    EXPECT(a.files == b.files && !a.files.empty(), "a second run writes byte-identical files");
    EXPECT(albumHead(p) == before, "the album is unchanged");

    if (g_failures) return std::fprintf(stderr, "%d failure(s)\n", g_failures), 1;
    std::printf("album_g146_check: OK cues\n");
    return 0;
}

}  // namespace
// ---------------- MG-1421 deciding pair ----------------
// Three songs with the same notes, key and tempo and planned ENERGY 0.2 (lo), 0.9 (hi) and 0.5 (mid), so their energy
// order is known to the test without reading the product's energy.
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

// The AC-4 rule for a rise-v1 report: the deciding pair names a rule and two tracks; the two are adjacent (from, to) in
// the next best order and fall there (planned energy), and the chosen order does not have that fall.
std::vector<std::string> decidingDefects(const Json& d, const std::map<std::string, double>& planned) {
    std::vector<std::string> out;
    if (!d.isObject()) return {"no deciding_pair"};
    if (!d["chosen_score"].isInt() || !d["next_score"].isInt()) out.push_back("both scores are given");
    if (!d["rule"].isString() || d["rule"].asString().empty()) out.push_back("no rule named");
    if (!d["pair"].isObject() || !d["pair"]["from"].isString() || !d["pair"]["to"].isString()) {
        out.push_back("no adjacent pair named");
        return out;
    }
    const std::string from = d["pair"]["from"].asString(), to = d["pair"]["to"].asString();
    auto adjacent = [&](const std::vector<std::string>& order) {
        for (std::size_t i = 0; i + 1 < order.size(); ++i)
            if (order[i] == from && order[i + 1] == to) return true;
        return false;
    };
    const auto next = idsOf(d["next_order"]), chosen = idsOf(d["chosen_order"]);
    if (!adjacent(next)) out.push_back("the pair is not adjacent in the next best order");
    if (!planned.count(from) || !planned.count(to) || !(planned.at(from) > planned.at(to) + 0.05))
        out.push_back("the pair does not fall in energy (the rule is not failed there)");
    else if (adjacent(chosen)) out.push_back("the chosen order fails the same rule at the same pair");
    if (d["statement"].asString().find(from + " -> " + to) == std::string::npos) out.push_back("the statement does not name the pair");
    if (d["next_score"].isInt() && d["chosen_score"].isInt() && !(d["next_score"].asInt() > d["chosen_score"].asInt()))
        out.push_back("the next best order does not score above the chosen order");
    return out;
}

int modeDeciding(const fs::path& work) {
    const fs::path lo = work / "lo.mgl", hi = work / "hi.mgl", mid = work / "mid.mgl";
    writeEnergySong(lo, "Low", "0.2");
    writeEnergySong(hi, "High", "0.9");
    writeEnergySong(mid, "Middle", "0.5");
    const std::map<std::string, double> planned = {{"lo", 0.2}, {"hi", 0.9}, {"mid", 0.5}};
    const fs::path albumFile = work / "album.json";
    writeAlbum(albumFile, false);
    TestProject p;
    p.dir = work / "project";
    if (!makeAlbum(p, albumFile, {{"lo", lo}, {"hi", hi}, {"mid", mid}})) return 1;
    const std::string before = albumHead(p);

    auto r = p.run({"album", "arc", "--order-profile", "rise-v1", "--deciding-pair"});
    EXPECT(r.code == 0 && r.env["result"]["outcome"].asString() == "scored", "arc scored: " + r.err + r.out);
    const Json d = r.env["result"]["deciding_pair"];
    for (const auto& x : decidingDefects(d, planned)) EXPECT(false, "defect: " + x + " in " + d.dump());
    EXPECT(d["rule"].asString() == "rise_fall", "the rise-v1 rule is named: " + d.dump());
    EXPECT(idsOf(d["chosen_order"]) == (std::vector<std::string>{"lo", "mid", "hi"}) && !d["chosen_is_album"].asBool() &&
               d["chosen_score"].asInt() == 0,
           "the chosen order is the rising advisory order: " + d.dump());
    EXPECT(idsOf(d["next_order"]) == (std::vector<std::string>{"lo", "hi", "mid"}) && d["next_score"].asInt() == 1,
           "the next best order is the album order (score 1): " + d.dump());
    EXPECT(d["pair"]["from"].asString() == "hi" && d["pair"]["to"].asString() == "mid", "the deciding pair is hi -> mid");

    // Without the option the MG-702 result is unchanged (byte-identical apart from the new member).
    auto plain = p.run({"album", "arc", "--order-profile", "rise-v1"});
    Json stripped = r.env["result"];
    stripped.mutObject().erase("deciding_pair");
    EXPECT(!plain.env["result"].contains("deciding_pair") && plain.env["result"].dump() == stripped.dump(),
           "without --deciding-pair the result is unchanged");
    auto noProfile = p.run({"album", "arc", "--deciding-pair"});
    EXPECT(noProfile.code == 0 && noProfile.env["result"]["outcome"].asString() == "no_profile_chosen" &&
               !noProfile.env["result"].contains("deciding_pair"),
           "without a profile nothing is scored: " + noProfile.out);
    auto again = p.run({"album", "arc", "--order-profile", "rise-v1", "--deciding-pair"});
    EXPECT(again.out == r.out, "a second run is byte-identical");

    // Every profile: a deciding pair whose scores differ, and, for every order, sites = score.
    {
        auto svc = ws::WorkspaceService::open(*p.store);
        ws::AlbumService albums(svc.value());
        const auto head = albums.head().value().value();
        auto readings = albums.readings(head.album).value();
        for (const char* prof : {"classic-v1", "rise-v1", "arch-v1"}) {
            auto rp = p.run({"album", "arc", "--order-profile", prof, "--deciding-pair"});
            const Json& dp = rp.env["result"]["deciding_pair"];
            EXPECT(rp.code == 0 && dp.isObject() && dp["statement"].isString(), std::string("a deciding pair is reported under ") + prof);
            if (dp["next_score"].isInt()) {
                EXPECT(dp["pair"].isObject() && dp["rule"].isString() && dp["next_score"].asInt() > dp["chosen_score"].asInt(),
                       std::string("a rule and pair separate the orders under ") + prof + ": " + dp.dump());
                const auto next = idsOf(dp["next_order"]);
                bool adj = false;
                for (std::size_t i = 0; i + 1 < next.size(); ++i)
                    adj = adj || (next[i] == dp["pair"]["from"].asString() && next[i + 1] == dp["pair"]["to"].asString());
                EXPECT(adj, std::string("the pair is adjacent in the next best order under ") + prof);
            }
            std::vector<std::size_t> perm(readings.size());
            std::iota(perm.begin(), perm.end(), std::size_t{0});
            do {
                std::vector<mg::album::TrackReadings> o;
                for (auto i : perm) o.push_back(readings[i]);
                const auto sites = mg::album::orderFailureSites(prof, o, head.album.margin);
                const auto score = mg::album::orderProfileScore(prof, o, head.album.margin);
                EXPECT(sites && score && sites->size() == *score, std::string("sites = score under ") + prof);
                for (const auto& site : sites.value_or(std::vector<mg::album::OrderFailureSite>{}))
                    EXPECT(site.to == site.from + 1 && site.to < o.size(), std::string("a site names an adjacent pair under ") + prof);
            } while (std::next_permutation(perm.begin(), perm.end()));
        }
    }
    EXPECT(albumHead(p) == before, "the album is never re-ordered or changed");

    // Planted reports: (a) only the two scores, (b) the pair reversed, (c) a pair that does not fail the rule.
    Json a = Json::object();
    a["chosen_score"] = d["chosen_score"];
    a["next_score"] = d["next_score"];
    EXPECT(!decidingDefects(a, planned).empty(), "planted (a): a report with only the two scores is rejected");
    Json b = d;
    b["pair"]["from"] = "mid";
    b["pair"]["to"] = "hi";
    EXPECT(!decidingDefects(b, planned).empty(), "planted (b): a reversed pair is rejected");
    Json c = d;
    c["pair"]["from"] = "lo";
    c["pair"]["to"] = "hi";
    c["statement"] = "the next best order fails rise_fall at lo -> hi";
    EXPECT(!decidingDefects(c, planned).empty(), "planted (c): a pair that does not fail the rule is rejected");

    // One track: every order scores the same; no deciding pair.
    TestProject one;
    one.dir = work / "one";
    if (!makeAlbum(one, albumFile, {{"lo", lo}})) return 1;
    auto r1 = one.run({"album", "arc", "--order-profile", "rise-v1", "--deciding-pair"});
    const Json d1 = r1.env["result"]["deciding_pair"];
    EXPECT(r1.code == 0 && d1.isObject() && d1["next_order"].isNull() && d1["pair"].isNull() &&
               d1["statement"].asString().find("no deciding pair") != std::string::npos,
           "one track: no next best order and no pair: " + r1.out);

    if (g_failures) return std::fprintf(stderr, "%d failure(s)\n", g_failures), 1;
    std::printf("album_g146_check: OK deciding\n");
    return 0;
}


MG_TEST_MAIN_ARGS(album_g146_check, int argc, char** argv) {
    if (argc != 3) {
        std::fprintf(stderr, "usage: album_g146_check findings|tie|motif|cues|deciding SCRATCH\n");
        return 2;
    }
    const std::string mode = argv[1];
    try {
        std::error_code ec;
        fs::remove_all(argv[2], ec);
        fs::create_directories(argv[2]);
        if (mode == "findings") return modeFindings(argv[2]);
        if (mode == "tie") return modeTie(argv[2]);
        if (mode == "motif") return modeMotif(argv[2]);
        if (mode == "cues") return modeCues(argv[2]);
        if (mode == "deciding") return modeDeciding(argv[2]);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        return 1;
    }
    std::fprintf(stderr, "unknown mode\n");
    return 2;
}
