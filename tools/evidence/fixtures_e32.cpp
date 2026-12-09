// `mg_evidence fixtures e32 [--root DIR] [--out DIR] [--check]` (chore C59, owner option A 2026-12-08; chore C59b, research
// ruling option ii): the generator of E32's two registered input fixtures (MG-792, R6-105), the route items of
// tools/evidence/entries/e32.cpp:
//   tests/fixtures/r6/album-reuse/songs/main-NN.reuse-1.mgl, -2.mgl: each original song plus exactly one PATCH statement
//     of the bible RIFF motif, at a track and start bar drawn from the song's track list and bar count;
//   tests/fixtures/r6/album-reuse/pairs.json (+ bible.json, none.json): 100 intended-reuse negatives per E04 fold
//     (derived songs, drawn without replacement) and 20 unrelated negatives per fold (original songs), both songs of a
//     pair in the same fold, never a related-by-construction pair;
//   tests/fixtures/r6/album-briefs/album-01.json .. album-24.json: the E31 arm-A album briefs (mg.auto.album_brief/1).
// plus tests/fixtures/r6/album-reuse/MANIFEST.json (sha256 and size of every generated file, the seeds and counts).
// Rules: tests/fixtures/r6/album-reuse/README.md. Reads the song identifiers, the songs' TRACK/SECTION/METER lines (the
// insertion draw), the song bytes (copied unchanged) and the KEY/TEMPO lines (briefs, as E31). Each derived song is
// parsed and compiled once per draw for success only (a refused draw is drawn again); nothing else of the compile is
// read, and no guard, screen, duplicate, metric or analysis output is read; no studio command runs. Deterministic:
// Python-compatible random.Random draws (mg::xstats::PyRandom), sorted JSON keys, json.dumps(indent=2,
// sort_keys=True) + LF bytes; two runs give byte-identical files. --check regenerates in memory and compares byte for
// byte with the files under --root (exit 5 naming each difference); without --check the files are written under
// --out (default --root). Portable standard C++ only.
#include "canonjson.h"
#include "cli.h"
#include "commands.h"
#include "files.h"

#include "midigenesis/analysis/experiment_stats.h"
#include "midigenesis/composer/album.h"
#include "midigenesis/composer/autonomous_album.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace mgevidence {

namespace {

using mg::Json;

constexpr const char* kSongDir = "tests/fixtures/r6/main/songs";
constexpr const char* kReuseDir = "tests/fixtures/r6/album-reuse";
constexpr const char* kBriefDir = "tests/fixtures/r6/album-briefs";
constexpr std::uint64_t kFoldSeed = 20261203;  // E04 / E32 FOLD_SEED: random.Random(20261203).shuffle(main-01..24)
constexpr std::uint64_t kPairSeed = 20261206;  // first 20261203-family seed not used by E32's other constants
constexpr std::uint64_t kSongSeed = 20261207;  // C59b (research ruling): the derived reuse songs' insertion draws
constexpr std::uint64_t kCompileSeed = 20261203;  // the lab compile seed of album add-track --song (parse check only)
constexpr std::size_t kSongs = 24;
constexpr std::size_t kFoldSize = 12;
constexpr std::size_t kReusePerFold = 100;    // the E32 entry: 200 intended-reuse negatives (100 per fold)
constexpr std::size_t kUnrelatedPerFold = 20;  // the entry names no count; the research.r6_e32 simulator's 20
constexpr std::size_t kAlbums = 24;            // E31 ALBUMS
constexpr std::size_t kTracks = 6;             // E31 TRACKS
// The POSITIVE_ALBUM bible of E32 (tests/r6/autonomy/album_duplicates/fixtures/album-dup.json), so positives and
// intended-reuse negatives are measured under the same declared bible; none.json declares no bible motif.
constexpr const char* kBibleMotifName = "RIFF";
constexpr const char* kBibleMotifMgl = "MOTIF G3 R G3 A3 B3 A3 G3 D3; RHYTHM 1/8 1/8 1/8 1/8 1/8 1/8 1/8 1/8";
const std::vector<std::pair<std::string, std::string>> kRelated = {{"main-02", "main-03"}, {"main-13", "main-15"}};

std::string songId(std::size_t n) {
    char buf[16];
    std::snprintf(buf, sizeof buf, "main-%02zu", n);
    return buf;
}

std::string songPath(const std::string& id) { return std::string(kSongDir) + "/" + id + ".mgl"; }

Json strArray(const std::vector<std::string>& v) {
    Json a = Json::array();
    for (const auto& s : v) a.push(Json(s));
    return a;
}

[[noreturn]] void fail(int exit, const std::string& code, const std::string& msg) {
    throw EvidenceError(exit, "evidence." + code, msg);
}

bool related(const std::string& a, const std::string& b) {
    for (const auto& [x, y] : kRelated)
        if ((a == x && b == y) || (a == y && b == x)) return true;
    return false;
}

struct Generated {
    std::map<std::string, std::string> files;  // root-relative path -> bytes
    Json counts = Json::object();
};

std::string text(const Json& v) { return dumps(v, Form::Pretty); }

// The song identifiers: every main-NN.mgl of the song folder must be present (the file list, never the content).
std::vector<std::string> songIds(const fs::path& root) {
    std::vector<std::string> ids;
    for (std::size_t n = 1; n <= kSongs; ++n) {
        const std::string id = songId(n);
        std::error_code ec;
        if (!fs::is_regular_file(root / pathFromUtf8(songPath(id)), ec))
            fail(kExitIo, "io.song", "song file missing: " + songPath(id));
        ids.push_back(id);
    }
    return ids;
}

// E04's folds: random.Random(20261203).shuffle(main-01..main-24), first 12 = fold A, each fold sorted.
std::map<std::string, std::vector<std::string>> folds(std::vector<std::string> ids) {
    mg::xstats::PyRandom rng(kFoldSeed);
    for (std::size_t i = ids.size(); i-- > 1;) std::swap(ids[i], ids[rng.randbelow(i + 1)]);
    std::vector<std::string> a(ids.begin(), ids.begin() + kFoldSize), b(ids.begin() + kFoldSize, ids.end());
    std::sort(a.begin(), a.end());
    std::sort(b.begin(), b.end());
    return {{"A", a}, {"B", b}};
}

Json albumFile(bool bible) {
    Json motifs = Json::array();
    if (bible) {
        Json m = Json::object();
        m["name"] = Json(kBibleMotifName);
        m["mgl"] = Json(kBibleMotifMgl);
        motifs.push(m);
    }
    Json band = Json::object();
    band["min"] = Json(std::int64_t{60});
    band["max"] = Json(std::int64_t{180});
    Json b = Json::object();
    b["motifs"] = motifs;
    b["harmonic_signature"] = Json("");
    b["palette"] = Json::array();
    b["tempo_band"] = band;
    b["keys"] = strArray({"C major", "G major"});
    Json a = Json::object();
    a["schema"] = Json("mg.album/1");
    a["title"] = Json(bible ? "E32 intended-reuse pair" : "E32 unrelated pair");
    a["concept"] = Json(bible ? "C59 E32 fixture: an intended-reuse negative pair under the declared bible of E32's "
                                "positive album (the RIFF motif of album-dup.json, masked where it occurs)"
                              : "C59 E32 fixture: an unrelated negative pair, no bible motif declared");
    a["bible"] = b;
    a["arc_template"] = Json("classic-v1");
    a["margin"] = Json(0.05);
    a["tracks"] = Json::array();
    const auto parsed = mg::album::albumFromJson(a);
    if (!parsed.ok()) fail(kExitValidation, "validation.album", "generated album does not parse: " + parsed.error().message);
    return a;
}

Json pairRecord(const std::string& id, const std::string& kind, const std::string& fold, const std::string& a,
                const std::string& b, const std::string& album) {
    Json p = Json::object();
    p["id"] = Json(id);
    p["kind"] = Json(kind);
    p["fold"] = Json(fold);
    p["a"] = Json(a);
    p["b"] = Json(b);
    p["album"] = Json(std::string(kReuseDir) + "/" + album);
    return p;
}

std::string num3(std::size_t j) {
    char buf[8];
    std::snprintf(buf, sizeof buf, "%03zu", j);
    return buf;
}

// ------------------------------------------------------------------ derived reuse songs (chore C59b, research option ii)
// The bible RIFF (kBibleMotifMgl) as eight eighth-note slots; slot 1 is the rest.
const std::vector<std::string> kRiffSlots = {"G3", "", "G3", "A3", "B3", "A3", "G3", "D3"};

struct SongStructure {
    std::vector<std::string> tracks;  // TRACK names in file order whose line has no ROLE DRUMS / ROLE PERCUSSION
    long long bars = 0;               // sum of SECTION <name> <n> BAR(S)
    long long num = 4, den = 4;       // the METER line (default 4/4)
};

std::vector<std::string> words(const std::string& line) {
    std::vector<std::string> w;
    std::string cur;
    for (char c : line) {
        if (c == ' ' || c == '\t' || c == '{' || c == ';' || c == '}') {
            if (!cur.empty()) w.push_back(cur), cur.clear();
        } else {
            cur += c;
        }
    }
    if (!cur.empty()) w.push_back(cur);
    return w;
}

// Reads only the structure lines: TRACK (name and ROLE), SECTION (bar count) and METER.
SongStructure structure(const std::string& text, const std::string& id) {
    SongStructure s;
    std::size_t pos = 0;
    while (pos < text.size()) {
        std::size_t end = text.find('\n', pos);
        if (end == std::string::npos) end = text.size();
        const std::string line = text.substr(pos, end - pos);
        pos = end + 1;
        const auto w = words(line);
        if (w.empty()) continue;
        if (w[0] == "TRACK" && w.size() >= 2) {
            bool drums = false;
            for (std::size_t i = 2; i + 1 < w.size(); ++i)
                if (w[i] == "ROLE" && (w[i + 1] == "DRUMS" || w[i + 1] == "PERCUSSION")) drums = true;
            if (!drums) s.tracks.push_back(w[1]);
        } else if (w[0] == "SECTION" && w.size() >= 4 && (w[3] == "BARS" || w[3] == "BAR")) {
            s.bars += std::stoll(w[2]);
        } else if (w[0] == "METER" && w.size() >= 2) {
            if (w.size() > 2) fail(kExitValidation, "validation.song", id + ": a METER change (AT BAR) is not supported");
            const auto slash = w[1].find('/');
            s.num = std::stoll(w[1].substr(0, slash));
            s.den = std::stoll(w[1].substr(slash + 1));
        } else if (w[0] == "PICKUP" || w[0] == "PATCH") {
            fail(kExitValidation, "validation.song", id + ": " + w[0] + " lines are not supported by the insertion rule");
        }
    }
    if (s.tracks.empty() || s.bars <= 0 || (s.num * 8) % s.den != 0)
        fail(kExitValidation, "validation.song", id + ": no pitched track, no bars or an unsupported meter");
    return s;
}

// The one inserted statement: PATCH TRACK <track> BARS s..e { NOTE <p> AT BAR <b> BEAT <beat> LENGTH 1/8; ... } with the
// RIFF's notes in eighths from the downbeat of bar s (beat unit = the meter's denominator note; e = the last bar the
// riff touches).
std::string riffStatement(const SongStructure& s, const std::string& track, long long start) {
    const long long perBar = s.num * 8 / s.den;  // eighths per bar
    const long long span = (static_cast<long long>(kRiffSlots.size()) + perBar - 1) / perBar;
    std::string ops;
    for (std::size_t k = 0; k < kRiffSlots.size(); ++k) {
        if (kRiffSlots[k].empty()) continue;
        const long long bar = start + static_cast<long long>(k) / perBar, r = static_cast<long long>(k) % perBar;
        // beat = 1 + r * den / 8, as a reduced fraction
        long long numr = 8 + r * s.den, denr = 8;
        for (long long d = 8; d > 1; --d)
            if (numr % d == 0 && denr % d == 0) numr /= d, denr /= d;
        const std::string beat = denr == 1 ? std::to_string(numr) : std::to_string(numr) + "/" + std::to_string(denr);
        ops += (ops.empty() ? "" : "; ") + std::string("NOTE ") + kRiffSlots[k] + " AT BAR " + std::to_string(bar) +
               " BEAT " + beat + " LENGTH 1/8";
    }
    return "PATCH TRACK " + track + " BARS " + std::to_string(start) + ".." + std::to_string(start + span - 1) + " { " +
           ops + " }\n";
}

bool compiles(const std::string& text) {  // parse and compile success only; nothing of the result is read
    const auto parsed = mg::mgl::parseText(text);
    if (!parsed.ok()) return false;
    mg::mgl::CompileOptions o;
    o.seed = kCompileSeed;
    return mg::mgl::compile(*parsed.document, o).ok();
}

std::string derivedPath(const std::string& id, int v) {
    return std::string(kReuseDir) + "/songs/" + id + ".reuse-" + std::to_string(v) + ".mgl";
}

// Per song in id order, versions 1 then 2, one rng = random.Random(20261207): track = rng.choice(tracks), start =
// rng.randrange(1, bars - span + 2); version 2 redraws while its start bar equals version 1's; a draw whose song does
// not compile is drawn again (counted). Writes the derived songs and returns the redraw counts.
Json derivedSongs(const fs::path& root, const std::vector<std::string>& ids, Generated& g) {
    mg::xstats::PyRandom rng(kSongSeed);
    Json rows = Json::array();
    long long compileRedraws = 0;
    for (const auto& id : ids) {
        const auto bytes = readBytes(root / pathFromUtf8(songPath(id)));
        if (!bytes) fail(kExitIo, "io.song", "cannot read " + songPath(id));
        if (bytes->empty() || bytes->back() != '\n') fail(kExitValidation, "validation.song", songPath(id) + " does not end with LF");
        const auto s = structure(*bytes, id);
        const long long perBar = s.num * 8 / s.den;
        const long long span = (static_cast<long long>(kRiffSlots.size()) + perBar - 1) / perBar;
        if (s.bars < span + 1) fail(kExitValidation, "validation.song", id + " is too short for two positions");
        long long firstStart = -1;
        for (int v = 1; v <= 2; ++v) {
            for (int attempt = 0;; ++attempt) {
                if (attempt >= 50) fail(kExitValidation, "validation.song", id + " v" + std::to_string(v) + ": no draw compiles");
                const std::string track = s.tracks[rng.randbelow(s.tracks.size())];
                const long long start = 1 + static_cast<long long>(rng.randbelow(static_cast<std::uint64_t>(s.bars - span + 1)));
                if (v == 2 && start == firstStart) continue;
                const std::string stmt = riffStatement(s, track, start);
                const std::string derived = *bytes + stmt;
                if (!compiles(derived)) {
                    ++compileRedraws;
                    continue;
                }
                if (v == 1) firstStart = start;
                g.files[derivedPath(id, v)] = derived;
                Json r = Json::object();
                r["song"] = Json(id);
                r["version"] = Json(static_cast<std::int64_t>(v));
                r["track"] = Json(track);
                r["start_bar"] = Json(static_cast<std::int64_t>(start));
                r["bars"] = Json(static_cast<std::int64_t>(span));
                r["statement"] = Json(stmt.substr(0, stmt.size() - 1));
                rows.push(r);
                break;
            }
        }
    }
    Json out = Json::object();
    out["insertions"] = rows;
    out["compile_redraws"] = Json(static_cast<std::int64_t>(compileRedraws));
    return out;
}

void reuseFixture(const fs::path& root, const std::vector<std::string>& ids, Generated& g) {
    const auto fs2 = folds(ids);
    const Json derived = derivedSongs(root, ids, g);
    mg::xstats::PyRandom rng(kPairSeed);
    Json pairs = Json::array();
    Json counts = Json::object();
    for (const auto& [fold, songs] : fs2) {  // A, then B (map order)
        std::vector<std::pair<std::string, std::string>> base;  // unordered within-fold pairs, x < y, not related
        for (std::size_t i = 0; i < songs.size(); ++i)
            for (std::size_t j = i + 1; j < songs.size(); ++j)
                if (!related(songs[i], songs[j])) base.emplace_back(songs[i], songs[j]);
        // candidates: base pair order, then version of x (1, 2), then version of y (1, 2)
        std::vector<std::pair<std::string, std::string>> cand;
        for (const auto& [x, y] : base)
            for (int vi = 1; vi <= 2; ++vi)
                for (int vj = 1; vj <= 2; ++vj) cand.emplace_back(derivedPath(x, vi), derivedPath(y, vj));
        if (cand.size() < kReusePerFold || base.size() < kUnrelatedPerFold)
            fail(kExitValidation, "validation.counts", "fold " + fold + " has " + std::to_string(base.size()) + " base pairs");
        auto reuse = rng.sampleIndices(cand.size(), kReusePerFold);  // random.sample(range(n), k): without replacement
        auto unrel = rng.sampleIndices(base.size(), kUnrelatedPerFold);
        std::sort(reuse.begin(), reuse.end());
        std::sort(unrel.begin(), unrel.end());
        std::set<std::string> songPairs;
        std::size_t j = 0;
        for (auto r : reuse) {
            pairs.push(pairRecord("reuse-" + fold + "-" + num3(j++), "reuse", fold, cand[r].first, cand[r].second, "bible.json"));
            songPairs.insert(cand[r].first.substr(0, cand[r].first.find(".reuse")) + "|" + cand[r].second.substr(0, cand[r].second.find(".reuse")));
        }
        std::size_t u = 0;
        for (auto r : unrel)
            pairs.push(pairRecord("unrel-" + fold + "-" + num3(u++), "unrelated", fold, songPath(base[r].first),
                                  songPath(base[r].second), "none.json"));
        Json c = Json::object();
        c["songs"] = Json(static_cast<std::int64_t>(songs.size()));
        c["distinct_song_pairs"] = Json(static_cast<std::int64_t>(base.size()));
        c["reuse_candidates"] = Json(static_cast<std::int64_t>(cand.size()));
        c["reuse"] = Json(static_cast<std::int64_t>(j));
        c["reuse_distinct_song_pairs"] = Json(static_cast<std::int64_t>(songPairs.size()));
        c["unrelated"] = Json(static_cast<std::int64_t>(u));
        counts[fold] = c;
    }
    Json foldsJson = Json::object();
    for (const auto& [f, s] : fs2) foldsJson[f] = strArray(s);
    Json seeds = Json::object();
    seeds["folds"] = Json(static_cast<std::int64_t>(kFoldSeed));
    seeds["pairs"] = Json(static_cast<std::int64_t>(kPairSeed));
    seeds["songs"] = Json(static_cast<std::int64_t>(kSongSeed));
    Json relatedJson = Json::array();
    for (const auto& [x, y] : kRelated) relatedJson.push(strArray({x, y}));
    Json doc = Json::object();
    doc["schema"] = Json("mg.r6.e32.reuse_pairs/2");
    doc["generator"] = Json("mg_evidence fixtures e32 (chores C59/C59b; rules in tests/fixtures/r6/album-reuse/README.md)");
    doc["seeds"] = seeds;
    doc["folds"] = foldsJson;
    doc["related_by_construction"] = relatedJson;
    doc["counts"] = counts;
    doc["derived_songs"] = derived;
    doc["pairs"] = pairs;
    g.files[std::string(kReuseDir) + "/pairs.json"] = text(doc);
    g.files[std::string(kReuseDir) + "/bible.json"] = text(albumFile(true));
    g.files[std::string(kReuseDir) + "/none.json"] = text(albumFile(false));
    g.counts["pairs"] = counts;
    g.counts["derived_songs"] = Json(static_cast<std::int64_t>(derived["insertions"].size()));
    g.counts["compile_redraws"] = derived["compile_redraws"];
}

// E31 song_fields(): KEY ^KEY\s+([A-G][#b]?)_(MAJOR|MINOR)\s*$ -> "<tonic> <mode>" (else "C major"), TEMPO ^TEMPO\s+(\d+)
// (else 120); the first matching line of each.
std::pair<std::string, std::int64_t> songFields(const std::string& t) {
    std::string key = "C major";
    std::int64_t tempo = 120;
    bool haveKey = false, haveTempo = false;
    std::size_t pos = 0;
    while (pos <= t.size() && !(haveKey && haveTempo)) {
        std::size_t end = t.find('\n', pos);
        if (end == std::string::npos) end = t.size();
        const std::string line = t.substr(pos, end - pos);
        pos = end + 1;
        auto ws = [](char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\f' || c == '\v'; };
        if (!haveKey && line.rfind("KEY", 0) == 0 && line.size() > 3 && ws(line[3])) {
            std::size_t i = 3;
            while (i < line.size() && ws(line[i])) ++i;
            std::size_t s = i;
            if (i < line.size() && line[i] >= 'A' && line[i] <= 'G') {
                ++i;
                if (i < line.size() && (line[i] == '#' || line[i] == 'b')) ++i;
                const std::string tonic = line.substr(s, i - s);
                for (const char* mode : {"MAJOR", "MINOR"}) {
                    const std::string m = std::string("_") + mode;
                    if (line.compare(i, m.size(), m) == 0) {
                        std::size_t k = i + m.size();
                        while (k < line.size() && ws(line[k])) ++k;
                        if (k == line.size()) {
                            key = tonic + (mode[1] == 'A' ? " major" : " minor");
                            haveKey = true;
                        }
                    }
                }
            }
        }
        if (!haveTempo && line.rfind("TEMPO", 0) == 0 && line.size() > 5 && ws(line[5])) {
            std::size_t i = 5;
            while (i < line.size() && ws(line[i])) ++i;
            std::size_t s = i;
            while (i < line.size() && line[i] >= '0' && line[i] <= '9') ++i;
            if (i > s) {
                tempo = std::stoll(line.substr(s, i - s));
                haveTempo = true;
            }
        }
        if (end == t.size()) break;
    }
    return {key, tempo};
}

void briefFixtures(const fs::path& root, const std::vector<std::string>& ids, Generated& g) {
    std::map<std::string, std::string> texts;
    for (const auto& id : ids) {
        const auto bytes = readBytes(root / pathFromUtf8(songPath(id)));
        if (!bytes) fail(kExitIo, "io.song", "cannot read " + songPath(id));
        if (bytes->find('\r') != std::string::npos) fail(kExitValidation, "validation.song", songPath(id) + " has a CR byte");
        texts[id] = *bytes;
    }
    for (std::size_t i = 0; i < kAlbums; ++i) {
        Json tracks = Json::array(), plans = Json::object();
        std::set<std::string> keys;
        for (std::size_t j = 0; j < kTracks; ++j) {
            const std::string s = ids[(i + j) % ids.size()];
            const auto [key, tempo] = songFields(texts[s]);
            const std::string tid = "t" + std::to_string(j + 1);
            Json t = Json::object();
            t["id"] = Json(tid);
            t["title"] = Json(s);
            t["key"] = Json(key);
            t["tempo"] = Json(tempo);
            t["energy"] = Json(0.5);
            tracks.push(t);
            plans[tid] = Json(texts[s]);
            keys.insert(key);
        }
        Json band = Json::object();
        band["min"] = Json(std::int64_t{60});
        band["max"] = Json(std::int64_t{180});
        Json bible = Json::object();
        bible["motifs"] = Json::array();
        bible["harmonic_signature"] = Json("");
        bible["palette"] = Json::array();
        bible["tempo_band"] = band;
        bible["keys"] = strArray({keys.begin(), keys.end()});
        char title[32];
        std::snprintf(title, sizeof title, "E31 album %02zu", i + 1);
        Json album = Json::object();
        album["schema"] = Json("mg.album/1");
        album["title"] = Json(title);
        album["concept"] = Json("E31 derived album brief");
        album["bible"] = bible;
        album["arc_template"] = Json("classic-v1");
        album["margin"] = Json(0.05);
        album["tracks"] = tracks;
        Json brief = Json::object();
        brief["schema"] = Json("mg.auto.album_brief/1");
        brief["album"] = album;
        brief["plans"] = plans;
        const auto parsed = mg::composer::albumRunOptionsFromBrief(brief);
        char name[32];
        std::snprintf(name, sizeof name, "album-%02zu.json", i + 1);
        if (!parsed.ok())
            fail(kExitValidation, "validation.brief", std::string(name) + " does not parse: " + parsed.error().message);
        g.files[std::string(kBriefDir) + "/" + name] = text(brief);
    }
    g.counts["briefs"] = Json(static_cast<std::int64_t>(kAlbums));
}

Generated generate(const fs::path& root) {
    Generated g;
    const auto ids = songIds(root);
    reuseFixture(root, ids, g);
    briefFixtures(root, ids, g);
    Json files = Json::array();
    for (const auto& [rel, bytes] : g.files) {
        Json f = Json::object();
        f["path"] = Json(rel);
        f["sha256"] = Json(sha256(bytes));
        f["bytes"] = Json(static_cast<std::int64_t>(bytes.size()));
        files.push(f);
    }
    Json seeds = Json::object();
    seeds["folds"] = Json(static_cast<std::int64_t>(kFoldSeed));
    seeds["pairs"] = Json(static_cast<std::int64_t>(kPairSeed));
    seeds["songs"] = Json(static_cast<std::int64_t>(kSongSeed));
    Json m = Json::object();
    m["schema"] = Json("mg.r6.e32.fixtures/1");
    m["chore"] = Json("C59 (owner option A 2026-12-08): E32 (MG-792, R6-105) registered input fixtures");
    m["generator"] = Json("mg_evidence fixtures e32 --root <repository root>");
    m["check"] = Json("mg_evidence fixtures e32 --root <repository root> --check (CTest research.r6_e32_fixtures)");
    m["seeds"] = seeds;
    m["counts"] = g.counts;
    m["files"] = files;
    g.files[std::string(kReuseDir) + "/MANIFEST.json"] = text(m);
    return g;
}

// Every *.json directly under the two fixture folders and every file of album-reuse/songs (the generated set must be
// exactly these).
std::vector<std::string> presentJson(const fs::path& root) {
    std::vector<std::string> out;
    for (const char* dir : {kReuseDir, kBriefDir}) {
        std::error_code ec;
        const fs::path d = root / pathFromUtf8(dir);
        if (!fs::is_directory(d, ec)) continue;
        for (const auto& e : fs::directory_iterator(d, ec)) {
            const std::string name = pathToUtf8(e.path().filename());
            if (name.size() > 5 && name.compare(name.size() - 5, 5, ".json") == 0) out.push_back(std::string(dir) + "/" + name);
        }
    }
    std::error_code ec;
    const fs::path songs = root / pathFromUtf8(std::string(kReuseDir) + "/songs");
    if (fs::is_directory(songs, ec))
        for (const auto& e : fs::directory_iterator(songs, ec))
            out.push_back(std::string(kReuseDir) + "/songs/" + pathToUtf8(e.path().filename()));
    std::sort(out.begin(), out.end());
    return out;
}

}  // namespace

Command fixturesE32Command() {
    Command c;
    c.name = "fixtures e32";
    c.summary = "generate (or --check byte for byte) E32's album-reuse pairs and album-brief fixtures (chore C59)";
    c.schema = "mg.evidence.fixtures_e32/1";
    c.usage = "[--root DIR] [--out DIR] [--check]";
    c.valueOptions = {"root", "out"};
    c.flagOptions = {"check"};
    c.run = [](const Args& a) {
        const fs::path root = pathFromUtf8(a.value("root").value_or("."));
        const Generated g = generate(root);
        Json result = Json::object();
        Json files = Json::array();
        for (const auto& [rel, bytes] : g.files) {
            Json f = Json::object();
            f["path"] = Json(rel);
            f["sha256"] = Json(sha256(bytes));
            f["bytes"] = Json(static_cast<std::int64_t>(bytes.size()));
            files.push(f);
        }
        result["files"] = files;
        result["counts"] = g.counts;
        if (a.flag("check")) {
            std::vector<std::string> problems;
            for (const auto& [rel, bytes] : g.files) {
                const auto have = readBytes(root / pathFromUtf8(rel));
                if (!have) problems.push_back("missing " + rel);
                else if (*have != bytes) problems.push_back("differs " + rel);
            }
            for (const auto& rel : presentJson(root))
                if (!g.files.count(rel)) problems.push_back("unexpected " + rel);
            if (!problems.empty()) {
                std::string msg;
                for (const auto& p : problems) msg += (msg.empty() ? "" : "; ") + p;
                throw EvidenceError(kExitValidation, "evidence.validation.fixtures_e32", "fixtures differ from their regeneration: " + msg);
            }
            result["check"] = Json("identical");
        } else {
            const fs::path out = pathFromUtf8(a.value("out").value_or(pathToUtf8(root)));
            for (const auto& [rel, bytes] : g.files) {
                const fs::path p = out / pathFromUtf8(rel);
                std::error_code ec;
                fs::create_directories(p.parent_path(), ec);
                if (!writeBytes(p, bytes)) throw EvidenceError(kExitIo, "evidence.io.write", "cannot write " + pathToUtf8(p));
            }
            result["written"] = Json(pathToUtf8(out));
        }
        return Outcome::ok(result);
    };
    return c;
}

}  // namespace mgevidence
