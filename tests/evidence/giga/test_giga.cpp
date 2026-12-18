// MG-3709: evidence.giga_select, evidence.giga_hash, evidence.giga_dedup, evidence.giga_refusals and
// evidence.giga_determinism. Builds a synthetic GigaMIDI-shaped folder (a small metadata CSV, a genre map, SMF files
// written by the product writer) and a synthetic Lakh folder (CD2C/CD2 lists, corpus and rest lists) in a temporary
// folder outside every repository, and checks the selection, every drop reason and the counts-only record. Never reads
// either real dataset.
// Usage: mg_evidence_giga_test CASE
#include "cli.h"
#include "files.h"
#include "giga.h"
#include "lakh.h"

#include "../../support/mg_temp_dir.h"

#include "midigenesis/core/json.h"
#include "midigenesis/midi/smf.h"

#include <algorithm>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

using namespace mgevidence;

namespace {

int failures = 0;

void check(bool good, const std::string& what) {
    if (good) return;
    ++failures;
    std::cout << "FAIL: " << what << "\n";
}

std::string md5(int n) {
    std::string s = std::to_string(n);
    return std::string(32 - s.size(), '0') + s;
}

// A synthetic song: `pitched` tracks with two notes each (pitch base+i, then base+i+12), a drum track, a conductor
// track (metre, optional tempo). Times are at 480 PPQ and scaled to `division`.
struct Song {
    int base = 50;
    double seconds = 120.0;
    int pitched = 3;
    bool drums = true;
    double share44 = 1.0;
    int division = 480;
    bool reverse = false;     // reversed track order
    int velocity = 90;
    bool tempo = false;       // 100 qpm instead of the default 120
    std::string prefix = "P";  // track names
    int pitchShift = 0;       // added to the first note's pitch
    int onsetShift = 0;       // ticks (480 PPQ) added to the first track's second note
    int durationShift = 0;    // ticks (480 PPQ) added to the first note's end
    int drumChannel = 9;
};

std::vector<std::uint8_t> smfBytes(const Song& s) {
    using mg::midi::RawEvent;
    const double scale = s.division / 480.0;
    auto t = [&](double ticks480) { return static_cast<std::int64_t>(ticks480 * scale + 0.5); };
    auto meta = [](std::int64_t tick, std::uint8_t type, std::vector<std::uint8_t> data) {
        RawEvent e;
        e.tick = tick;
        e.status = 0xFF;
        e.metaType = type;
        e.data = std::move(data);
        return e;
    };
    auto note = [&](mg::midi::RawTrack& tr, int channel, int pitch, std::int64_t on, std::int64_t off) {
        RawEvent a;
        a.tick = on;
        a.status = static_cast<std::uint8_t>(0x90 | channel);
        a.data = {static_cast<std::uint8_t>(pitch), static_cast<std::uint8_t>(s.velocity)};
        RawEvent b = a;
        b.tick = off;
        b.status = static_cast<std::uint8_t>(0x80 | channel);
        b.data[1] = 0;
        tr.events.push_back(a);
        tr.events.push_back(b);
    };
    mg::midi::SmfFile f;
    f.format = 1;
    f.division = s.division;
    const double end = s.seconds * 960.0;
    mg::midi::RawTrack conductor;
    if (s.share44 < 1.0) {
        conductor.events.push_back(meta(0, 0x58, {3, 2, 24, 8}));
        conductor.events.push_back(meta(t(end * (1.0 - s.share44)), 0x58, {4, 2, 24, 8}));
    } else {
        conductor.events.push_back(meta(0, 0x58, {4, 2, 24, 8}));
    }
    if (s.tempo) conductor.events.push_back(meta(0, 0x51, {0x09, 0x27, 0xC0}));  // 600,000 us
    std::vector<mg::midi::RawTrack> parts;
    for (int i = 0; i < s.pitched; ++i) {
        mg::midi::RawTrack tr;
        const std::string name = s.prefix + std::to_string(i);
        tr.events.push_back(meta(0, 0x03, std::vector<std::uint8_t>(name.begin(), name.end())));
        note(tr, i, s.base + i + (i == 0 ? s.pitchShift : 0), 0, t(end / 2 + (i == 0 ? s.durationShift : 0)));
        note(tr, i, s.base + i + 12, t(end / 2 + (i == 0 ? s.onsetShift : 0)), t(end));
        parts.push_back(tr);
    }
    if (s.drums) {
        mg::midi::RawTrack tr;
        note(tr, s.drumChannel, 36, 0, t(480));
        note(tr, s.drumChannel, 38, t(960), t(end));
        parts.push_back(tr);
    }
    if (s.reverse) std::reverse(parts.begin(), parts.end());
    f.tracks.push_back(conductor);
    for (auto& p : parts) f.tracks.push_back(p);
    return mg::midi::writeSmf(f);
}

std::string smf(const Song& s) {
    const auto b = smfBytes(s);
    return std::string(b.begin(), b.end());
}

std::string hashOf(const Song& s) {
    auto r = mg::midi::readSmf(smfBytes(s));
    return r ? lakh::noteContentHash(r.value()) : std::string("unreadable");
}

void put(const fs::path& p, const std::string& data) {
    fs::create_directories(p.parent_path());
    writeBytes(p, data);
}

std::string read(const fs::path& p) {
    auto b = readBytes(p);
    return b ? *b : std::string();
}

std::string q(const std::string& s) {  // RFC 4180 quoting
    std::string out = "\"";
    for (char c : s) out += c == '"' ? std::string("\"\"") : std::string(1, c);
    return out + "\"";
}

struct Fixture {
    fs::path root, csv, map, rules, lakh, corpus, rest, keys, lastfm, unz;
};

// One CSV row. The metadata columns the selection never reads (Type, instrument_category) hold values that would
// mislead it if it did.
struct RowSpec {
    int n;
    std::string curated, tagtraum, artist = "Band A", title = "Song", sid = "SID", score = "0.9";
    std::string md5Override;
};

const char* kHeader =
    "file_path,NOMML,Type,instrument_category: drums-only: 0,md5,music_styles_curated,music_style_scraped,"
    "music_style_audio_text_Discogs,music_style_audio_text_Lastfm,music_style_audio_text_Tagtraum,title,artist,"
    "audio_text_matches_score,audio_text_matches_sid\n";

std::string csvRow(const RowSpec& r) {
    const std::string m = r.md5Override.empty() ? md5(r.n) : r.md5Override;
    return q("./Final_GigaMIDI_V1.1_Final/test-V1.1-10%/all/0/" + m + ".mid") + ",1,drums-only,0," + m + "," + q(r.curated) +
           ",\"funk,rock\"," + (r.n == 19 ? std::string("Industrial Metal") : std::string("Rock")) + ",rock," + q(r.tagtraum) + "," + q(r.title) + "," + q(r.artist) + "," + r.score + "," + r.sid + "\n";
}

// The synthetic folders. Kept: 1 (Rock G1), 10 (RnB G2), 17 (Metal G3), 19 (Metal G2), 20 (Pop G1, quoted title).
// Every other row leaves under one reason.
Fixture plant(const fs::path& root, bool repeatMd5 = false) {
    Fixture x;
    x.root = root;
    x.unz = root / "unz";
    x.lakh = root / "lakh";
    const fs::path gdir = x.unz / "test-V1.1-10%" / "all" / "0";
    auto mid = [&](int n, const std::string& bytes) { put(gdir / (md5(n) + ".mid"), bytes); };

    // Lakh: L1 (track TR1, CD2C Rock, artist "the band a"), L2 (track TR2, CD2 Metal, artist "band c"); rest holds one
    // md5. MSD-wide labels: TR3 (not in the corpus) is CD2C Metal by "band c", so band c has 4 Metal labels with 21, 22.
    const std::string lmd1 = std::string(31, 'f') + "1", lmd2 = std::string(31, 'f') + "2", lrest = std::string(31, 'e') + "1";
    Song l1;
    l1.base = 40;
    Song l2;
    l2.base = 41;
    const fs::path p1 = x.lakh / "lmd_full" / "f" / (lmd1 + ".mid"), p2 = x.lakh / "lmd_full" / "f" / (lmd2 + ".mid");
    put(p1, smf(l1));
    put(p2, smf(l2));
    put(x.lakh / "msd_tagtraum_cd2c.cls", "# cd2c\nTR1\tRock\nTR3\tMetal\n");
    put(x.lakh / "tagtraum-cd2" / "msd_tagtraum_cd2.cls", "# cd2\nTR2\tMetal\tRock\n");
    x.corpus = root / "lakh-select" / "corpus.tsv";
    x.rest = root / "lakh-select" / "rest.tsv";
    const std::string lmd3 = std::string(31, 'f') + "3";
    const fs::path p3 = x.lakh / "lmd_full" / "f" / (lmd3 + ".mid");
    Song l3;
    l3.base = 43;
    put(p3, smf(l3));
    put(x.corpus, "# path\tmd5\ttrack\tscore\tfold\tartist_key\tlead_track\tlead_median_pitch\tlead_name\n" + pathToUtf8(p1) + "\t" + lmd1 +
                      "\tTR1\t0.8\t0\tthe band a\t\t\t\n" + pathToUtf8(p2) + "\t" + lmd2 + "\tTR2\t0.8\t0\tband c\t\t\t\n" +
                      pathToUtf8(p3) + "\t" + lmd3 + "\tTR5\t0.8\t0\tthe examples\t\t\t\n");
    put(x.rest, "# path\tmd5\n/elsewhere/" + lrest + ".mid\t" + lrest + "\n");
    x.keys = root / "lakh-select" / "artist_keys.tsv";
    // Last.fm (rule 2.3): TR1 industrial; TR2 both funk and industrial (excluded); TR5 two tags only.
    x.lastfm = root / "lakh-select" / "lastfm_tags.tsv";
    put(x.lastfm, "TR1\tIndustrial\t100\nTR1\trock\t90\nTR1\tmetal\t10\nTR2\tfunk\t100\nTR2\tindustrial\t100\nTR2\trock\t50\n"
                  "TR5\tindustrial\t100\nTR5\trock\t100\nTR9\tindustrial\t100\n");
    put(x.keys, "track\tartist_key\nTR1\tthe band a\nTR2\tband c\nTR3\tband c\nTR4\tnobody\n");

    std::vector<RowSpec> rows = {
        {1, "rock", ""},
        {2, "rock", "", "Band A", "Song", ""},                       // no_spotify_match (Rock)
        {3, "rock", "", "Band A", "Song", "SID", "0.4"},             // match_score_below_0_5
        {4, "rock", "", "", "Song"},                                 // no_artist_or_title (Rock)
        {5, "classical", "", "Band G"},                              // released_no_genre: (none)
        {6, "rock", "", "Band A", "Song", "SID", "0.9", lrest},      // dup_md5_lakh
        {7, "rock", ""},                                             // missing_file
        {8, "rock", ""},                                             // parse
        {9, "rock", ""},                                             // dup_content_lakh (a re-saved L1)
        {10, "", "RANDB", "Band B"},                                 // kept, RnB G2
        {11, "", "RANDB", "Band B"},                                 // dup_content_giga (same notes as 10)
        {12, "rock", ""},                                            // length_below_60s
        {13, "rock", ""},                                            // length_above_600s
        {14, "rock", ""},                                            // pitched_tracks_below_3
        {15, "rock", ""},                                            // no_drum_track
        {16, "rock", ""},                                            // metre_4_4_below_90pct
        {17, "", "", "Band C"},                                      // kept, Metal G3 (21, 22 and Lakh L2)
        {18, "", "", "Band D"},                                      // released_no_genre: Band D has 1 label
        {19, "rock, metal", "HEAVY_METAL", "Band E"},                // kept, Metal G2 (mixed curated gives no G1)
        {20, "pop", "", "Band F", "Song, \"x\"\nline"},              // kept, Pop G1
        {21, "metal", "", "  band c ", "Song", ""},                  // no_spotify_match (Metal)
        {22, "metal", "", "BAND C", "Song", ""},                     // no_spotify_match (Metal)
        {23, "pop", "", "Band D", "Song", ""},                       // no_spotify_match (Pop)
        {24, "rock", "", "Band A", "Song", "SID", "abc"},            // match_score_below_0_5 (not a number)
        {25, "rock", "", "Examples"},                                 // kept, Rock G1; one variant group with Lakh's
        {26, "rock", "", "examples!"},                                // "the examples" (amendment 12)
    };
    std::string csv = kHeader;
    for (const auto& r : rows) csv += csvRow(r);
    if (repeatMd5) csv += csvRow(rows[0]);
    x.csv = root / "meta.csv";
    put(x.csv, csv);

    Song s;
    mid(1, smf(s));
    mid(8, "MThd garbage");
    Song lakhCopy = l1;  // same notes as L1, saved differently
    lakhCopy.velocity = 64;
    lakhCopy.tempo = true;
    lakhCopy.reverse = true;
    lakhCopy.prefix = "Q";
    lakhCopy.division = 960;
    mid(9, smf(lakhCopy));
    Song b;
    b.base = 52;
    mid(10, smf(b));
    b.velocity = 100;
    mid(11, smf(b));
    for (int n : {12, 13, 14, 15, 16, 17, 18, 19, 20, 25, 26}) {
        Song v;
        v.base = 60 + n;
        if (n == 12) v.seconds = 50;
        if (n == 13) v.seconds = 700;
        if (n == 14) v.pitched = 2;
        if (n == 15) v.drums = false;
        if (n == 16) v.share44 = 0.5;
        mid(n, smf(v));
    }
    for (int n : {2, 3, 4, 5, 6, 21, 22, 23, 24}) mid(n, smf(Song{}));  // never read: dropped before reading

    x.map = root / "map.tsv";
    put(x.map, "field\tvalue\tgenre\nmusic_styles_curated\trock\tRock\nmusic_styles_curated\tmetal\tMetal\n"
               "music_styles_curated\tpop\tPop\nmusic_styles_curated\tclassical\t(none)\n"
               "music_style_audio_text_Tagtraum\trandb\tRnB\nmusic_style_audio_text_Tagtraum\theavy_metal\tMetal\n"
               "music_style_audio_text_Tagtraum\tindustrial\t(descriptive:industrial)\n");
    x.rules = root / "rules.md";
    put(x.rules, "synthetic rules\n");
    return x;
}

struct Run {
    int exit = 0;
    std::string out, err;
};

Run select(const Fixture& x, const fs::path& out, std::vector<std::string> extra = {}, bool pins = true) {
    std::vector<std::string> w = {"giga-select", "--csv", pathToUtf8(x.csv), "--midi-root", pathToUtf8(x.unz), "--map", pathToUtf8(x.map),
                                  "--rules", pathToUtf8(x.rules), "--lakh-root", pathToUtf8(x.lakh), "--lakh-corpus",
                                  pathToUtf8(x.corpus), "--lakh-rest", pathToUtf8(x.rest), "--lakh-artist-keys", pathToUtf8(x.keys), "--lakh-lastfm", pathToUtf8(x.lastfm), "--out-dir", pathToUtf8(out)};
    if (pins)
        for (auto [opt, p] : {std::pair{"--expect-csv-sha256", x.csv}, std::pair{"--expect-map-sha256", x.map},
                              std::pair{"--expect-rules-sha256", x.rules}}) {
            w.push_back(opt);
            w.push_back(*fileSha256(p));
        }
    for (auto& e : extra) w.push_back(e);
    Run r;
    r.exit = runCli(w, r.out, r.err);
    return r;
}

std::vector<std::vector<std::string>> table(const std::string& text) {
    std::vector<std::vector<std::string>> out;
    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::vector<std::string> c;
        std::size_t start = 0;
        for (;;) {
            const std::size_t t = line.find('\t', start);
            c.push_back(line.substr(start, t == std::string::npos ? std::string::npos : t - start));
            if (t == std::string::npos) break;
            start = t + 1;
        }
        out.push_back(c);
    }
    return out;
}

void rulesUnits() {
    giga::GenreMap m;
    std::string error;
    check(giga::parseGenreMap("field\tvalue\tgenre\nmusic_styles_curated\trock\tRock\nmusic_styles_curated\tpunk\tPunk\n"
                              "music_style_audio_text_Tagtraum\tRANDB\tRnB\nmusic_styles_curated\tgame\t(none)\n",
                              m, error),
          "map parses: " + error);
    check(giga::fieldLabel("rock", m.curated) == "Rock" && giga::fieldLabel("['rock', 'ROCK']", m.curated) == "Rock",
          "G1: one value or several mapping to one genre");
    check(giga::fieldLabel("rock,punk", m.curated).empty() && giga::fieldLabel("rock,game", m.curated).empty() &&
              giga::fieldLabel("rock,jazzfunk", m.curated).empty() && giga::fieldLabel("", m.curated).empty(),
          "G1: mixed, (none) or unmapped values give no label");
    check(giga::fieldLabel("randb", m.tagtraum) == "RnB", "tagtraum values match case-insensitively");
    giga::GenreMap bad;
    check(!giga::parseGenreMap("a\tb\tc\n", bad, error), "a wrong map header is refused");
    double s = 0;
    check(giga::matchScore("0.7", s) && s == 0.7 && giga::matchScore("[0.6, 0.8]", s) && s == 0.8 && !giga::matchScore("x", s) &&
              !giga::matchScore("", s),
          "match score: number, list maximum, refusals");
    std::map<std::string, std::map<std::string, int>> counts = {
        {"a", {{"Rock", 3}}}, {"b", {{"Rock", 7}, {"Pop", 3}}}, {"c", {{"Rock", 2}}}, {"d", {{"Rock", 6}, {"Pop", 4}}}};
    const auto maj = giga::artistMajorities(counts);
    check(maj.size() == 2 && maj.at("a") == "Rock" && maj.at("b") == "Rock", "G3: at least 3 labelled files and 70%");
    check(lakh::artistVariant("the examples") == "examples" && lakh::artistVariant("examples!") == "examples" &&
              lakh::artistVariant("simon & garfunkel") == "simonandgarfunkel" && lakh::artistVariant("ac/dc") == "acdc" &&
              lakh::artistVariant("theband") == "theband" && lakh::artistVariant("sigur r\xC3\xB3s") == "sigurr\xC3\xB3s" &&
              lakh::artistVariant("m\xC3\xB6tley cr\xC3\xBC" "e\xE2\x80\xA6") == "m\xC3\xB6tleycr\xC3\xBC" "e" && lakh::artistVariant("!!!").empty(),
          "variant form (amendment 12 rule 1)");
    {
        const std::string table = lakh::variantSeparatorTable();
        check(table.rfind("0080-00BF\n00D7-00D7\n", 0) == 0 && table.find("1F000-1FAFF\nE0000-E007F\n") != std::string::npos &&
                  std::count(table.begin(), table.end(), '\n') == 17,
              "separator table text: 17 blocks");
    }
    check(lakh::lastfmSet({{100, "Industrial"}, {90, "rock"}, {10, "x"}}) == "industrial" &&
              lakh::lastfmSet({{100, "funk"}, {100, "industrial"}, {50, "rock"}}).empty() &&
              lakh::lastfmSet({{100, "industrial"}, {100, "rock"}}).empty() &&
              lakh::lastfmSet({{100, "rock"}, {90, "pop"}, {80, "jazz"}, {79, "industrial"}}).empty() &&
              lakh::lastfmSet({{100, "rock"}, {40, "industrial rock"}, {30, "pop"}}).empty() &&
              lakh::lastfmSet({{100, "rock"}, {60, "p-funk"}, {30, "pop"}}) == "funk" &&
              lakh::lastfmSet({{100, "x"}, {60, "a"}, {60, "b"}, {60, "c"}, {60, "industrial"}}).empty() &&
              lakh::lastfmSet({{100, "x"}, {60, "industrial"}, {60, "b"}, {60, "c"}}).empty() &&
              lakh::lastfmSet({{100, "x"}, {80, "y"}, {80, "industrial"}, {10, "z"}}) == "industrial",
          "Last.fm rule 2.3: top 3, >= 0.5 x strongest, >= 3 tags, conflicts excluded");
    check(giga::industrialTag(giga::Row{"", "INDUSTRIAL", "", "", "", "", "", ""}) &&
              giga::industrialTag(giga::Row{"", "", "", "", "", "", "Industrial Metal", ""}) &&
              !giga::industrialTag(giga::Row{"industrial", "", "", "", "", "", "rock", "metal"}),
          "GigaMIDI industrial tag: Discogs, Last.fm or tagtraum, case-insensitive; not curated");
    check(lakh::artistGroup("!!!") == "!!!" && lakh::artistGroup("The Examples") != "examples", "group: variant, or the key when empty");
    {
        const auto vf = lakh::variantFolds({"the examples", "examples", "examples!", "solo", "!!!"});
        check(vf.at("the examples") == lakh::artistFold("examples") && vf.at("examples!") == lakh::artistFold("examples") &&
                  vf.at("solo") == lakh::artistFold("solo") && vf.at("!!!") == lakh::artistFold("!!!"),
              "variant folds: the byte-smallest key's fold; ungrouped keys keep theirs");
    }
    check(giga::relativeMidiPath("./Final_GigaMIDI_V1.1_Final/x/y.mid") == "x/y.mid" && giga::relativeMidiPath("x/y.mid").empty() &&
              giga::relativeMidiPath("./Final_GigaMIDI_V1.1_Final/../y.mid").empty(),
          "CSV paths: prefix removed, other forms refused");
    std::istringstream in("a,\"b,c\",\"d\"\"e\"\r\n\"multi\nline\",x\n\nlast");
    giga::CsvReader r(in);
    std::vector<std::string> f;
    check(r.next(f) && f.size() == 3 && f[1] == "b,c" && f[2] == "d\"e", "CSV: quoted comma and quote");
    check(r.next(f) && f.size() == 2 && f[0] == "multi\nline", "CSV: quoted line break");
    check(r.next(f) && f.size() == 1 && f[0].empty(), "CSV: blank line");
    check(r.next(f) && f.size() == 1 && f[0] == "last" && !r.next(f) && !r.malformed(), "CSV: last record without a line end");
    // The isolated decision.
    giga::GenreMap gm;
    gm.curated = {{"rock", "Rock"}};
    auto e = giga::eligibility(giga::Row{"rock", "", "Band", "T", "", "0.9"}, gm, {});
    check(e.reason == "no_spotify_match" && e.genre == "Rock", "no match; genre still counted");
    e = giga::eligibility(giga::Row{"", "", "Band", "T", "S", "0.9"}, gm, {{"band", "Jazz"}});
    check(e.reason.empty() && e.genre == "Jazz" && e.tier == "G3", "G3 from the artist majority");
    e = giga::eligibility(giga::Row{"rock", "", "Band", " ", "S", "0.9"}, gm, {});
    check(e.reason == "no_artist_or_title", "a blank title is no title");
    e = giga::eligibility(giga::Row{"", "", "Band", "T", "S", "0.5"}, gm, {});
    check(e.reason == "released_no_genre" && e.score == 0.5, "0.5 is enough; no genre");
}

void selectCase(const fs::path& tmp) {
    rulesUnits();
    const Fixture x = plant(tmp / "in");
    const Run r = select(x, tmp / "out");
    check(r.exit == 0, "giga-select passes: " + r.err + r.out);
    auto sel = mg::Json::parse(read(tmp / "out" / "selection.json"));
    check(sel.ok(), "selection.json parses");
    if (!sel) return;
    const mg::Json& s = sel.value();
    const std::map<std::string, std::int64_t> expect = {
        {"no_spotify_match", 4}, {"match_score_below_0_5", 2}, {"no_artist_or_title", 1}, {"released_no_genre", 2},
        {"dup_md5_lakh", 1},     {"missing_file", 1},          {"parse", 1},              {"dup_content_lakh", 1},
        {"dup_content_giga", 1}, {"length_below_60s", 1},      {"length_above_600s", 1},  {"pitched_tracks_below_3", 1},
        {"no_drum_track", 1},    {"metre_4_4_below_90pct", 1}};
    for (const char* reason : giga::kReasons) {
        const auto want = expect.at(reason);
        const auto got = s["removed"][reason].asInt(-1);
        check(got == want, std::string("removed ") + reason + " = " + std::to_string(want) + " (got " + std::to_string(got) + ")");
    }
    check(s["rows"].asInt() == 26 && s["kept"].asInt() == 7 && s["removed_total"].asInt() == 19, "26 rows = 19 dropped + 7 kept");
    check(s["removed_by_genre"]["no_spotify_match"]["Metal"].asInt() == 2 && s["removed_by_genre"]["no_spotify_match"]["Rock"].asInt() == 1 &&
              s["removed_by_genre"]["no_artist_or_title"]["Rock"].asInt() == 1 &&
              s["removed_by_genre"]["released_no_genre"]["(none)"].asInt() == 2,
          "drops are counted per genre");
    check(s["kept_by_genre"]["Metal"]["G2"].asInt() == 1 && s["kept_by_genre"]["Metal"]["G3"].asInt() == 1 &&
              s["kept_by_genre"]["RnB"]["G2"].asInt() == 1 && s["kept_by_genre"]["Rock"]["G1"].asInt() == 3 &&
              s["kept_by_genre"]["Pop"]["G1"].asInt() == 1,
          "kept per genre and tier");
    check(s["dedup"]["md5_lakh"].asInt() == 1 && s["dedup"]["content_lakh"].asInt() == 1 && s["dedup"]["content_giga"].asInt() == 1,
          "dedup counts");
    check(s["research_pins"].isBool() && !s["research_pins"].asBool(), "test pins are recorded as not research's");
    check(s["set"].asString() == "known released songs", "wording");
    check(s["lakh"]["msd_labelled_t1_t2"].asInt() == 3, "MSD-wide T1/T2 labels counted for G3");
    const auto& av = s["artist_variants"];
    check(av["groups"].asInt() == 2 && av["keys_in_groups"].asInt() == 5 && av["groups_split_across_folds_after"].asInt() == 0,
          "variant groups: {the band a, band a} and {the examples, examples, examples!}; none split after");
    check(av["non_ascii_groups"].asInt() == 0 && av["separator_table_sha256"].asString() == sha256(lakh::variantSeparatorTable()),
          "non-ASCII group count and the separator table sha256 are recorded");
    check(s["combined_rows"].asInt() == 10, "combined corpus: 3 Lakh + 7 Giga rows");
    check(s["industrial_tag"]["lakh_files"].asInt() == 1 && s["industrial_tag"]["giga_files"].asInt() == 1 &&
              s["industrial_tag"]["artists"].asInt() == 2,
          "industrial tag: Lakh TR1 (Last.fm rule) and Giga row 19 (Discogs), two artists");
    check(s["kept_by_genre"]["Metal"]["G2"].asInt() == 1, "the industrial tag changes no genre");
    // Amendment 12: one fold for the Examples group across both sources.
    {
        const auto comb = table(read(tmp / "out" / "combined_corpus.tsv"));
        std::set<std::string> examplesFolds, sources;
        std::int64_t lakhRows = 0;
        for (const auto& c : comb) {
            check(c.size() == 15, "combined rows have 15 cells");
            if (c.size() != 15) continue;
            check(c[14] == lakh::artistGroup(c[5]), "artist_group is the amendment-12 group id");
            check(c[13] == ((c[2] == "TR1" || c[1] == md5(19)) ? "1" : "0"), "industrial_tag of " + c[1]);
            if (c[9] == "lakh") ++lakhRows;
            if (c[5] == "the examples" || c[5] == "examples" || c[5] == "examples!") {
                examplesFolds.insert(c[4]);
                check(c[14] == "examples", "one group id for the Examples variants");
                sources.insert(c[9]);
            }
        }
        check(comb.size() == 10 && lakhRows == 3, "combined_corpus.tsv: 10 rows, 3 from Lakh");
        check(examplesFolds.size() == 1 && *examplesFolds.begin() == std::to_string(lakh::artistFold("examples")) && sources.size() == 2,
              "'The Examples' (Lakh), 'Examples' and 'examples!' (Giga) share the fold of 'examples'");
        check(s["combined_corpus_sha256"].asString() == sha256(read(tmp / "out" / "combined_corpus.tsv")), "combined corpus sha256");
    }
    check(s["corpus_sha256"].asString() == sha256(read(tmp / "out" / "corpus.tsv")), "the corpus sha256 is recorded");

    const auto rows = table(read(tmp / "out" / "corpus.tsv"));
    check(rows.size() == 7, "7 corpus rows");
    const std::vector<std::pair<int, std::string>> want = {{1, "Rock G1"},  {10, "RnB G2"}, {17, "Metal G3"}, {19, "Metal G2"},
                                                           {20, "Pop G1"}, {25, "Rock G1"}, {26, "Rock G1"}};
    for (std::size_t i = 0; i < rows.size() && i < want.size(); ++i) {
        const auto& c = rows[i];
        check(c.size() == 13, "13 cells");
        if (c.size() != 13) continue;
        check(c[12] == sha256(read(pathFromUtf8(c[0]))), "file_sha256 is the file's sha256");
        check(c[1] == md5(want[i].first) && c[10] + " " + c[11] == want[i].second && c[9] == "giga" && c[2].empty() && c[3] == "0.9",
              "row " + std::to_string(i) + " is " + md5(want[i].first) + " " + want[i].second);
        check(c[4] == std::to_string(lakh::artistFold(lakh::artistVariant(c[5]) == "examples" ? "examples" : c[5])),
              "the fold is the artist key's fold, or its variant group's");
    }
    check(rows.size() > 2 && rows[2][5] == "band c", "artist key casefolded");

    // FR-013: counts only.
    const std::string doc = read(tmp / "out" / "selection.json");
    for (const std::string& leak : {md5(1), md5(17), std::string("Band"), std::string("band c"), std::string("Song"), pathToUtf8(tmp)})
        check(doc.find(leak) == std::string::npos, "selection.json holds no '" + leak + "'");
}

void hashCase() {
    Song base;
    const std::string h = hashOf(base);
    check(h.size() == 64, "a hash of 64 hex digits");
    auto same = [&](Song s, const char* what) { check(hashOf(s) == h, std::string("same hash: ") + what); };
    auto differ = [&](Song s, const char* what) { check(hashOf(s) != h, std::string("different hash: ") + what); };
    Song v = base;
    v.velocity = 30;
    same(v, "velocity");
    v = base;
    v.tempo = true;
    same(v, "tempo");
    v = base;
    v.prefix = "Other";
    same(v, "track names");
    v = base;
    v.reverse = true;
    same(v, "track order");
    v = base;
    v.division = 960;
    same(v, "division 960 with the same beats");
    v = base;
    v.onsetShift = 3;  // 3 ticks at 480 PPQ: under half a 1/48 step (5 ticks)
    same(v, "an onset inside the same 1/48 step");
    v = base;
    v.pitchShift = 1;
    differ(v, "one pitch");
    v = base;
    v.onsetShift = 10;  // one 1/48 step
    differ(v, "one onset step");
    v = base;
    v.durationShift = 10;
    differ(v, "one duration step");
    v = base;
    v.drumChannel = 8;
    differ(v, "drums moved off channel 10");
    mg::midi::SmfFile empty;
    empty.division = 480;
    check(lakh::noteContentHash(empty).empty(), "no notes: no hash");
    empty.division = -25;
    check(lakh::noteContentHash(empty).empty(), "SMPTE division: no hash");
    // Unclosed notes end at their chunk's last event.
    mg::midi::SmfFile open;
    open.division = 480;
    mg::midi::RawTrack t;
    mg::midi::RawEvent on;
    on.tick = 0;
    on.status = 0x90;
    on.data = {60, 90};
    t.events.push_back(on);
    mg::midi::RawEvent other = on;
    other.tick = 960;
    other.status = 0x91;
    other.data = {62, 90};
    t.events.push_back(other);
    mg::midi::RawEvent off = other;
    off.tick = 1920;
    off.status = 0x81;
    t.events.push_back(off);
    open.tracks.push_back(t);
    mg::midi::SmfFile closed = open;
    mg::midi::RawEvent close = on;
    close.tick = 1920;
    close.status = 0x80;
    closed.tracks[0].events.push_back(close);
    check(lakh::noteContentHash(open) == lakh::noteContentHash(closed), "an unclosed note ends at the chunk's last event");
}

void dedupCase(const fs::path& tmp) {
    // Lakh first even when the Lakh copy has the higher md5; among Giga copies the lowest md5.
    const Fixture x = plant(tmp / "in");
    const Run r = select(x, tmp / "out");
    check(r.exit == 0, "giga-select passes: " + r.err);
    const auto rows = table(read(tmp / "out" / "corpus.tsv"));
    bool has9 = false, has10 = false, has11 = false;
    for (const auto& c : rows) {
        if (c.size() < 2) continue;
        has9 = has9 || c[1] == md5(9);
        has10 = has10 || c[1] == md5(10);
        has11 = has11 || c[1] == md5(11);
    }
    check(!has9, "a re-saved copy of a Lakh corpus file is dropped (Lakh first)");
    check(has10 && !has11, "of two Giga copies the lowest md5 is kept");
    check(lakh::fileFactsAndHash(smfBytes(Song{})).facts.parsed && !lakh::fileFactsAndHash({1, 2, 3}).facts.parsed,
          "one parse gives the facts and the hash");
}

void refusalsCase(const fs::path& tmp) {
    const Fixture x = plant(tmp / "in");
    // Research's pins (no --expect-*) do not match synthetic inputs: refused, nothing written.
    Run r = select(x, tmp / "out1", {}, false);
    check(r.exit == 5 && !fs::exists(tmp / "out1"), "inputs differing from the pins are refused before any output");
    r = select(x, tmp / "out2", {"--expect-map-sha256", std::string(64, '0')});
    check(r.exit == 5 && !fs::exists(tmp / "out2"), "a wrong map sha256 is refused");
    const Fixture y = plant(tmp / "rep", true);
    r = select(y, tmp / "out3");
    check(r.exit == 5 && (r.err + r.out).find("repeats an md5") != std::string::npos, "a repeated md5 is refused: " + r.err + r.out);
    fs::create_directories(tmp / "repo" / ".git");
    r = select(x, tmp / "repo" / "out");
    check(r.exit == 5 && !fs::exists(tmp / "repo" / "out"), "an output folder inside a Git working tree is refused");
    r = select(x, tmp / "out4");
    check(r.exit == 0, "first run writes");
    r = select(x, tmp / "out4");
    check(r.exit == 7, "existing outputs are refused without --overwrite");
    r = select(x, tmp / "out4", {"--overwrite"});
    check(r.exit == 0, "--overwrite replaces them");
    r = select(x, tmp / "out5", {"--jobs", "0"});
    check(r.exit == 2, "--jobs 0 is a usage error");
}

void determinismCase(const fs::path& tmp) {
    const Fixture x = plant(tmp / "in");
    const Run a = select(x, tmp / "j1", {"--jobs", "1"});
    const Run b = select(x, tmp / "j4", {"--jobs", "4"});
    check(a.exit == 0 && b.exit == 0, "both runs pass");
    for (const char* f : {"corpus.tsv", "lead_map.tsv", "selection.json"})
        check(!read(tmp / "j1" / f).empty() && read(tmp / "j1" / f) == read(tmp / "j4" / f), std::string(f) + " is identical for 1 and 4 workers");
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    const std::string name = argv[1];
    mgtest::ScopedTempDir tmp("mg_giga_" + name + "_");
    if (tmp.path().empty()) return 2;
    if (name == "select") selectCase(tmp.path());
    else if (name == "hash") hashCase();
    else if (name == "dedup") dedupCase(tmp.path());
    else if (name == "refusals") refusalsCase(tmp.path());
    else if (name == "determinism") determinismCase(tmp.path());
    else return 2;
    if (failures == 0) std::cout << "giga " << name << ": OK\n";
    return failures == 0 ? 0 : 1;
}
