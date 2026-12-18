// MG-3704: evidence.lakh_select, evidence.lakh_refusals and evidence.lakh_summary. Builds a synthetic Lakh-shaped
// folder (match scores, track list, mismatch list, sha256 list and SMF files written by the product writer) in a
// temporary folder outside every repository (lakh-select refuses an output folder inside a Git working tree) and
// checks the selection, its drop counts and the counts-only summary. Never reads the real dataset.
// Usage: mg_evidence_lakh_test CASE
#include "cli.h"
#include "files.h"
#include "lakh.h"

#include "../../support/mg_temp_dir.h"

#include "midigenesis/analysis/lead_lane_rule.h"
#include "midigenesis/analysis/metrics_batch.h"
#include "midigenesis/midi/smf.h"

#include <iostream>
#include <sstream>
#include <map>
#include <regex>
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

// md5 of synthetic file number n (32 hex digits).
std::string md5(int n) {
    std::string s = std::to_string(n);
    return std::string(32 - s.size(), '0') + s;
}

struct Spec {
    double seconds = 120.0;
    int pitched = 3;
    bool drums = true;
    double share44 = 1.0;     // the rest is 3/4
    bool slowFirstHalf = false;  // 60 qpm in the first half (seconds then counts both tempi)
};

// Writes an SMF at 480 PPQ: `pitched` tracks with one long note each, a drum track, a conductor track with metre and
// tempo. Length is set by the notes' end (at 120 qpm 960 ticks per second).
std::string smf(const Spec& s) {
    using mg::midi::RawEvent;
    mg::midi::SmfFile f;
    f.format = 1;
    f.division = 480;
    const std::int64_t end = static_cast<std::int64_t>(s.seconds * 960.0);
    mg::midi::RawTrack conductor;
    auto meta = [](std::int64_t tick, std::uint8_t type, std::vector<std::uint8_t> data) {
        RawEvent e;
        e.tick = tick;
        e.status = 0xFF;
        e.metaType = type;
        e.data = std::move(data);
        return e;
    };
    if (s.share44 < 1.0) {
        conductor.events.push_back(meta(0, 0x58, {3, 2, 24, 8}));
        conductor.events.push_back(meta(static_cast<std::int64_t>(end * (1.0 - s.share44)), 0x58, {4, 2, 24, 8}));
    } else {
        conductor.events.push_back(meta(0, 0x58, {4, 2, 24, 8}));
    }
    if (s.slowFirstHalf) {
        conductor.events.push_back(meta(0, 0x51, {0x0F, 0x42, 0x40}));       // 1,000,000 us
        conductor.events.push_back(meta(end / 2, 0x51, {0x07, 0xA1, 0x20}));  // 500,000 us
    }
    f.tracks.push_back(conductor);
    auto noteTrack = [&](int channel, int pitch) {
        mg::midi::RawTrack t;
        const std::string name = channel == 9 ? "Drums" : "P" + std::to_string(channel);
        t.events.push_back(meta(0, 0x03, std::vector<std::uint8_t>(name.begin(), name.end())));
        RawEvent on;
        on.tick = 0;
        on.status = static_cast<std::uint8_t>(0x90 | channel);
        on.data = {static_cast<std::uint8_t>(pitch), 90};
        RawEvent off = on;
        off.tick = end;
        off.status = static_cast<std::uint8_t>(0x80 | channel);
        off.data = {static_cast<std::uint8_t>(pitch), 0};
        t.events.push_back(on);
        t.events.push_back(off);
        return t;
    };
    for (int i = 0; i < s.pitched; ++i) f.tracks.push_back(noteTrack(i, 60 + i));
    if (s.drums) f.tracks.push_back(noteTrack(9, 36));
    const auto bytes = mg::midi::writeSmf(f);
    return std::string(bytes.begin(), bytes.end());
}

// Format 0: one chunk, pitched channels 0, 1, 2 (pitches 60, 61, 62) and drums, 90 s; the lead is channel 2.
std::string formatZero() {
    mg::midi::SmfFile f0;
    f0.format = 0;
    f0.division = 480;
    mg::midi::RawTrack t;
    for (int ch : {0, 1, 2, 9}) {
        mg::midi::RawEvent on;
        on.tick = 0;
        on.status = static_cast<std::uint8_t>(0x90 | ch);
        on.data = {static_cast<std::uint8_t>(ch == 9 ? 36 : 60 + ch), 90};
        mg::midi::RawEvent off = on;
        off.tick = 960 * 90;
        off.status = static_cast<std::uint8_t>(0x80 | ch);
        off.data[1] = 0;
        t.events.push_back(on);
        t.events.push_back(off);
    }
    f0.tracks.push_back(t);
    const auto b = mg::midi::writeSmf(f0);
    return std::string(b.begin(), b.end());
}

struct Lakh {
    fs::path root;
    std::map<int, std::string> files;  // n -> bytes written under lmd_full
};

void put(const fs::path& p, const std::string& data) {
    fs::create_directories(p.parent_path());
    writeBytes(p, data);
}

void writeSums(const fs::path& root) {
    std::string sums;
    for (const char* rel : {"match_scores.json", "msd/unique_tracks.txt", "msd-mismatch/sid_mismatches.txt"})
        sums += *fileSha256(root / rel) + " *" + rel + "\n";
    put(root / "lmd_full.tar.gz.sha256", sums);
}

// The synthetic folder. Kept: 1, 2, 5, 15. Every other matched file leaves by one reason; 16 is in lmd_full only.
Lakh plant(const fs::path& root) {
    Lakh l;
    l.root = root;
    const std::string scores = "{"
        "\"TRA1\": {\"" + md5(1) + "\": 0.9}, \"TRA9\": {\"" + md5(1) + "\": 0.8, \"" + md5(9) + "\": 0.7},"
        "\"TRA2\": {\"" + md5(2) + "\": 0.75}, \"TRA3\": {\"" + md5(3) + "\": 0.4}, \"TRMM\": {\"" + md5(4) + "\": 0.9},"
        "\"TRA5\": {\"" + md5(5) + "\": 0.7, \"" + md5(6) + "\": 0.7}, \"TRNA\": {\"" + md5(7) + "\": 0.8},"
        "\"TRA8\": {\"" + md5(8) + "\": 0.8}, \"TRA10\": {\"" + md5(10) + "\": 0.8}, \"TRA11\": {\"" + md5(11) + "\": 0.8},"
        "\"TRA12\": {\"" + md5(12) + "\": 0.8}, \"TRA13\": {\"" + md5(13) + "\": 0.8}, \"TRA14\": {\"" + md5(14) + "\": 0.8},"
        "\"TRA15\": {\"" + md5(15) + "\": 1.0}, \"TRA17\": {\"" + md5(17) + "\": 0.8}}";
    put(root / "match_scores.json", scores);
    std::string tracks;
    for (const char* t : {"TRA9", "TRA3", "TRMM", "TRA5", "TRA8", "TRA10", "TRA11", "TRA12", "TRA13", "TRA14"})
        tracks += std::string(t) + "<SEP>SOX<SEP>Artist " + t + "<SEP>Title\n";
    tracks += "TRA1<SEP>SOX<SEP>The Band<SEP>Title\n";
    tracks += "TRA2<SEP>SOX<SEP>  THE BAND \t<SEP>Title\n";
    tracks += "TRA17<SEP>SOX<SEP>The Band<SEP>Title\n";
    tracks += "TRA15<SEP>SOX<SEP>\xC3\x80\xC3\x89 \xCE\xA9 \xD0\x94<SEP>Title\n";  // "AE Omega De" with accents
    put(root / "msd/unique_tracks.txt", tracks);
    put(root / "msd-mismatch/sid_mismatches.txt",
        "ERROR: <SOX1 TRMM> Someone  -  Song  !=  Other  -  Song\nnot a mismatch line\n");
    auto mid = [&](int n, const std::string& bytes) {
        l.files[n] = bytes;
        put(root / "lmd_full" / md5(n).substr(0, 1) / (md5(n) + ".mid"), bytes);
    };
    for (int n : {1, 2, 3, 4, 5, 6, 7}) mid(n, smf(Spec{}));
    // 8 is missing; 9 does not parse.
    mid(9, "MThd garbage");
    mid(10, smf(Spec{30.0}));
    mid(11, smf(Spec{700.0}));
    Spec two;
    two.pitched = 2;
    mid(12, smf(two));
    Spec noDrums;
    noDrums.drums = false;
    mid(13, smf(noDrums));
    Spec waltz;
    waltz.share44 = 0.5;
    mid(14, smf(waltz));
    Spec slow;
    slow.slowFirstHalf = true;
    slow.seconds = 50.0;  // 50 s at 120 qpm in ticks, the first half at 60 qpm: 25 s * 2 + 25 s = 75 s
    mid(15, smf(slow));
    mid(16, smf(Spec{}));
    mid(17, formatZero());
    writeSums(root);
    return l;
}

struct Run {
    int exit = 0;
    std::string out, err;
};
Run cli(std::vector<std::string> words) {
    Run r;
    r.exit = runCli(words, r.out, r.err);
    return r;
}
Run select(const fs::path& root, const fs::path& out, bool overwrite = false) {
    std::vector<std::string> w = {"lakh-select", "--root", pathToUtf8(root), "--out-dir", pathToUtf8(out)};
    if (overwrite) w.push_back("--overwrite");
    return cli(w);
}

std::string read(const fs::path& p) {
    auto b = readBytes(p);
    return b ? *b : std::string();
}

std::vector<std::string> rows(const std::string& text) {
    std::vector<std::string> out;
    std::size_t pos = text.find('\n');
    while (pos != std::string::npos && pos + 1 < text.size()) {
        const std::size_t nl = text.find('\n', pos + 1);
        out.push_back(text.substr(pos + 1, nl - pos - 1));
        pos = nl;
    }
    return out;
}

std::vector<std::string> cells(const std::string& row) {
    std::vector<std::string> out;
    std::size_t start = 0;
    for (;;) {
        const std::size_t t = row.find('\t', start);
        out.push_back(row.substr(start, t == std::string::npos ? std::string::npos : t - start));
        if (t == std::string::npos) break;
        start = t + 1;
    }
    return out;
}

// The shared lead-lane rule on planted compositions (FR-017).
void leadRuleCase() {
    mg::Composition song;  // 4/4 at 480 PPQ: 1920 ticks per bar, 10 bars
    auto track = [&](const char* name, mg::TrackRole role, std::vector<std::pair<int, int>> barsAndPitch) {
        mg::Track t;
        t.name = name;
        t.role = role;
        for (auto [bar, pitch] : barsAndPitch) {
            mg::Note n;
            n.start = bar * 1920;
            n.duration = 1920;
            n.pitch = pitch;
            n.velocity = 80;
            t.notes.push_back(n);
        }
        song.tracks.push_back(t);
    };
    track("high but sparse", mg::TrackRole::Lead, {{0, 90}, {9, 90}});           // 20% coverage
    std::vector<std::pair<int, int>> all, half;
    for (int b = 0; b < 10; ++b) all.push_back({b, b % 2 ? 66 : 62});              // median 64, 100%
    for (int b = 0; b < 5; ++b) half.push_back({b, 64});                           // median 64, 50%
    track("full", mg::TrackRole::Other, all);
    track("half", mg::TrackRole::Other, half);
    track("drums", mg::TrackRole::Drums, all);
    check(mg::analysis::trackBarCoverage(song, song.tracks[0]) == 0.2, "coverage 2 of 10 bars");
    check(mg::analysis::trackMedianPitch(song.tracks[1]) == 64.0, "even count median is the mean of the middle two");
    const auto c = mg::analysis::leadLaneByRule(song);
    check(c.track && *c.track == 1 && c.medianPitch && *c.medianPitch == 64.0, "highest median with 30% coverage; tie to the lower index");
    song.tracks.erase(song.tracks.begin() + 1, song.tracks.begin() + 3);
    check(!mg::analysis::leadLaneByRule(song).track, "no qualifying pitched track: no lead lane");
    check(std::string(mg::analysis::kLeadLaneRuleName) == "mg3706-highest-median-30pct-v1", "rule name");
}

void selectCase(const fs::path& tmp) {
    leadRuleCase();
    // Unit rules first.
    bool limited = true;
    check(lakh::artistKey("  The Band \t", limited) == "the band" && !limited, "artist key strips and folds ASCII");
    check(lakh::artistKey("\xC3\x80\xC3\x89 \xCE\xA9 \xD0\x94", limited) == "\xC3\xA0\xC3\xA9 \xCF\x89 \xD0\xB4" && !limited,
          "artist key folds Latin-1, Greek and Cyrillic capitals");
    lakh::artistKey("Stra\xC3\x9F" "e", limited);
    check(limited, "sharp s is reported as limited");
    check(lakh::escapeCell("a\tb\\c") == "a\\tb\\\\c", "cells are escaped");
    const auto facts = lakh::fileFacts([] {
        Spec s;
        s.slowFirstHalf = true;
        s.seconds = 50.0;
        const std::string b = smf(s);
        return std::vector<std::uint8_t>(b.begin(), b.end());
    }());
    check(facts.parsed && facts.seconds > 74.9 && facts.seconds < 75.1, "seconds follow the tempo map (75 s)");
    check(facts.pitchedTracks == 3 && facts.drumTrack && facts.share44 == 1.0, "track counts and 4/4 share");
    {
        // Format 0: one chunk with three pitched channels and drums counts three pitched parts.
        mg::midi::SmfFile f0;
        f0.format = 0;
        f0.division = 480;
        mg::midi::RawTrack t;
        for (int ch : {0, 1, 2, 9}) {
            mg::midi::RawEvent on;
            on.tick = 0;
            on.status = static_cast<std::uint8_t>(0x90 | ch);
            on.data = {static_cast<std::uint8_t>(60 + ch), 90};
            mg::midi::RawEvent off = on;
            off.tick = 960 * 90;
            off.status = static_cast<std::uint8_t>(0x80 | ch);
            off.data[1] = 0;
            t.events.push_back(on);
            t.events.push_back(off);
        }
        f0.tracks.push_back(t);
        const auto b0 = mg::midi::writeSmf(f0);
        const auto f0facts = lakh::fileFacts(b0);
        check(f0facts.pitchedTracks == 3 && f0facts.drumTrack && lakh::validityReason(f0facts).empty(),
              "a format 0 file counts its pitched channels as tracks");
    }

    const Lakh l = plant(tmp / "lakh");
    const Run r = select(l.root, tmp / "out");
    check(r.exit == 0, "lakh-select passes: " + r.err);
    auto sel = mg::Json::parse(read(tmp / "out" / "selection.json"));
    check(sel.ok(), "selection.json parses");
    if (!sel) return;
    const mg::Json& s = sel.value();
    const auto& removed = s["removed"];
    const std::map<std::string, std::int64_t> expect = {
        {"score_below_0_5", 1}, {"msd_mismatch", 1}, {"duplicate_per_track", 1}, {"no_artist", 1}, {"missing_file", 1},
        {"parse", 1}, {"length_below_60s", 1}, {"length_above_600s", 1}, {"pitched_tracks_below_3", 1},
        {"no_drum_track", 1}, {"metre_4_4_below_90pct", 1}};
    std::int64_t gone = 0;
    for (const auto& [k, v] : expect) {
        check(removed[k].asInt(-1) == v, "removed " + k + " = " + std::to_string(v) + " (got " + std::to_string(removed[k].asInt(-1)) + ")");
        gone += removed[k].asInt();
    }
    check(s["steps"].asArray().front()["kept"].asInt() == 16, "16 matched md5s");
    check(gone + s["stage1_rows"].asInt() == 16, "kept plus removed equals matched");
    check(s["stage1_rows"].asInt() == 5, "five files kept");
    check(s["mismatch_tracks"].asInt() == 1 && s["mismatch_lines_unparsed"].asInt() == 1, "mismatch list parsed");
    check(s["lmd_full_files"].asInt() == 16 && s["stage2_rows"].asInt() == 11, "stage 2 is every other lmd_full file");
    std::int64_t binSum = 0;
    for (const auto& b : s["score_bins"].asArray()) binSum += b.asInt();
    check(binSum == 16 && s["score_bins"].asArray()[19].asInt() == 1 &&
              s["score_bins"].asArray()[18].asInt() == 2, "20 score bins; 1.0 in the last, 0.9 twice in bin 18");
    check(s["artist_keys"].asInt() == 3, "three artist keys among the kept (the band, artist tra5, the accented one)");

    const auto corpus = rows(read(tmp / "out" / "corpus.tsv"));
    check(read(tmp / "out" / "corpus.tsv").rfind("# path\tmd5\ttrack\tscore\tfold\tartist_key\tlead_track\tlead_median_pitch\tlead_name\n", 0) == 0,
          "corpus header");
    std::vector<std::string> md5s;
    std::map<std::string, std::vector<std::string>> byMd5;
    for (const auto& row : corpus) {
        const auto c = cells(row);
        if (c.size() == 9) {
            md5s.push_back(c[1]);
            byMd5[c[1]] = c;
        }
    }
    check(md5s == std::vector<std::string>{md5(1), md5(2), md5(5), md5(15), md5(17)}, "the kept files in md5 order");
    if (byMd5.count(md5(1)) && byMd5.count(md5(2))) {
        check(byMd5[md5(1)][2] == "TRA1", "file 1 goes to its best track");
        check(byMd5[md5(1)][5] == "the band" && byMd5[md5(2)][5] == "the band", "same artist key");
        check(byMd5[md5(1)][4] == byMd5[md5(2)][4], "same artist, same fold");
        check(byMd5[md5(1)][4] == std::to_string(lakh::artistFold("the band")), "fold column is the artist fold");
    }
    if (byMd5.count(md5(5))) check(byMd5[md5(5)][2] == "TRA5", "equal scores keep the smaller md5");
    if (byMd5.count(md5(1))) {
        const auto& c = byMd5[md5(1)];
        check(!c[6].empty() && c[7].rfind("62", 0) == 0 && c[8] == "P2", "lead lane: the highest-median pitched track P2 (pitch 62)");
    }
    const std::string leadMap = read(tmp / "out" / "lead_map.tsv");
    check(leadMap.rfind("# lead rule mg3706-highest-median-30pct-v1\n", 0) == 0, "lead map names the rule");
    check(rows(leadMap).size() == 5, "every kept file with a lead is mapped");
    check(s["lead"]["rule"].asString() == "mg3706-highest-median-30pct-v1" && s["lead"]["mapped"].asInt() == 5, "lead counts");
    // The `#N` map line and the batch scorer pick the same track: format 1 (P2, pitch 62) and format 0 (channel 2).
    for (const auto& [n, pitch] : std::vector<std::pair<int, int>>{{1, 62}, {17, 62}}) {
        if (!byMd5.count(md5(n))) continue;
        const auto& c = byMd5[md5(n)];
        const std::string want = c[0] + "\t#" + c[6] + "\n";
        check(leadMap.find(want) != std::string::npos, "lead map line is path<TAB>#N for file " + std::to_string(n));
        std::ostringstream notes;
        auto song = mg::analysis::openSongForAnalysis(c[0], notes);
        check(song.ok(), "the batch loader opens file " + std::to_string(n));
        if (!song) continue;
        const mg::Track* t = mg::analysis::melodyTrackByIndex(song.value(), std::stoul(c[6]));
        check(t && !t->notes.empty() && t->notes.front().pitch == pitch, "batch #N selects the rule's track in file " + std::to_string(n));
        mg::analysis::BatchEntry entry{c[0], pathFromUtf8(c[0])};
        const auto row = mg::analysis::scoreBatchEntry(entry, "#" + c[6]);
        check(row.ok() && row.leadTrack == "#" + c[6], "a batch row scores under the #N lead for file " + std::to_string(n));
    }
    const std::string rest = read(tmp / "out" / "rest.tsv");
    check(rest.find(md5(16)) != std::string::npos && rest.find(md5(10)) != std::string::npos &&
              rest.find(md5(1) + "\n") == std::string::npos, "rest.tsv holds the others, not the corpus");
    const std::string keys = read(tmp / "out" / "artist_keys.tsv");
    check(keys.find("TRA2\tthe band\n") != std::string::npos && keys.find("TRA9\tartist tra9\n") != std::string::npos,
          "artist_keys.tsv covers every track line");
    check(rows(read(tmp / "out" / "sample1000.tsv")).size() == 5, "sample holds the first (up to 1,000) rows");

    // lakh-lead-map gives the same #N lines for the corpus list.
    const Run lm = cli({"lakh-lead-map", "--list", pathToUtf8(tmp / "out" / "corpus.tsv"), "--out", pathToUtf8(tmp / "lm.tsv")});
    check(lm.exit == 0 && read(tmp / "lm.tsv") == leadMap, "lakh-lead-map equals lead_map.tsv for the corpus list");
    // Determinism.
    check(select(l.root, tmp / "out2").exit == 0, "second run passes");
    for (const char* f : {"corpus.tsv", "artist_keys.tsv", "sample1000.tsv", "rest.tsv", "selection.json", "lead_map.tsv",
                          "sample1000_lead_map.tsv"})
        check(read(tmp / "out" / f) == read(tmp / "out2" / f), std::string("byte-identical ") + f);
    // The selection summary holds no md5, path or track id.
    const std::string selText = read(tmp / "out" / "selection.json");
    check(selText.find(md5(1)) == std::string::npos && selText.find("TRA") == std::string::npos &&
              selText.find("lmd_full/") == std::string::npos, "selection.json holds counts only");
}

void refusalsCase(const fs::path& tmp) {
    const Lakh l = plant(tmp / "lakh");
    check(select(l.root, tmp / "ok").exit == 0, "a clean run passes");
    check(select(l.root, tmp / "ok").exit == kExitRefused, "existing outputs are refused");
    check(select(l.root, tmp / "ok", true).exit == 0, "--overwrite replaces them");
    fs::create_directories(tmp / "repo" / ".git");
    check(select(l.root, tmp / "repo" / "out").exit == kExitValidation, "an out-dir inside a Git working tree is refused");
    check(!fs::exists(tmp / "repo" / "out" / "corpus.tsv"), "nothing written inside the repository");
    put(l.root / "msd-mismatch/sid_mismatches.txt", "changed\n");
    check(select(l.root, tmp / "changed").exit == kExitValidation, "a changed input is refused");
    check(!fs::exists(tmp / "changed" / "corpus.tsv"), "nothing written after a hash refusal");
    put(l.root / "match_scores.json", "{\"TRA1\": [1, 2]}");
    writeSums(l.root);
    check(select(l.root, tmp / "bad").exit == kExitValidation, "a malformed match-score file is refused");
    std::error_code ec;
    fs::remove(l.root / "lmd_full.tar.gz.sha256", ec);
    check(select(l.root, tmp / "nosums").exit == kExitIo, "a missing sha256 list is an I/O error");
}

void summaryCase(const fs::path& tmp) {
    const Lakh l = plant(tmp / "lakh");
    check(select(l.root, tmp / "sel").exit == 0, "selection passes");
    const std::string head = "file\tsha256\tscorer_sha256\tlead_track\trow_status\tm_a\tm_b\tstatus:m_a\tstatus:m_b\n";
    const std::string scorer = std::string(64, 'c');
    const std::string table = head +
        "/x/" + md5(1) + ".mid\t" + std::string(64, 'a') + "\t" + scorer + "\tP2\tok\t1.5\t\tknown\tno lead lane\n" +
        "/x/" + md5(2) + ".mid\t" + std::string(64, 'b') + "\t" + scorer + "\t\tok\t2\t3\tknown\tknown\n" +
        "/x/" + md5(5) + ".mid\t\t" + scorer + "\t\terror: parse: bad header\t\t\tnot scored\tnot scored\n";
    put(tmp / "t1.tsv", table);
    put(tmp / "t2.tsv", head + "/y/TRZZ.mid\t" + std::string(64, 'd') + "\t" + scorer + "\t\terror: io: gone\t\t\tnot scored\tnot scored\n");
    const Run r = cli({"lakh-summary", "--selection", pathToUtf8(tmp / "sel" / "selection.json"), "--table",
                       pathToUtf8(tmp / "t1.tsv"), "--rest-table", pathToUtf8(tmp / "t2.tsv"), "--out", pathToUtf8(tmp / "summary.json")});
    check(r.exit == 0, "lakh-summary passes: " + r.err);
    const std::string text = read(tmp / "summary.json");
    auto doc = mg::Json::parse(text);
    check(doc.ok(), "summary parses");
    if (!doc) return;
    const auto& s1 = doc.value()["stages"]["stage1"];
    check(s1["rows"].asInt() == 3 && s1["scored"].asInt() == 2 && s1["failed"].asInt() == 1, "stage 1 row counts");
    check(s1["failed_by_reason"]["parse"].asInt() == 1, "failed rows by reason");
    check(s1["metrics"]["m_a"]["known"].asInt() == 2 && s1["metrics"]["m_b"]["known"].asInt() == 1 &&
              s1["metrics"]["m_b"]["unknown"].asInt() == 1, "known and unknown per metric");
    check(doc.value()["stages"]["stage2"]["failed_by_reason"]["io"].asInt() == 1, "stage 2 counted on its own");
    check(s1["lead_mapped_rows"].asInt() == 1 && s1["lead_rule"].asString() == "mg3706-highest-median-30pct-v1",
          "stage 1 records the lead rule when lead tracks are mapped");
    check(!std::regex_search(text, std::regex("(^|[^0-9a-f])[0-9a-f]{32}([^0-9a-f]|$)")), "no 32-hex md5 in the summary");
    check(text.find("TRZZ") == std::string::npos, "no track id in the summary");
    check(text.find("/x/") == std::string::npos && text.find(".mid") == std::string::npos, "no path in the summary");
    check(text.find("S1261") != std::string::npos && text.find("S1264") != std::string::npos, "attribution recorded");

    put(tmp / "bad.tsv", "file\tsha256\n");
    check(cli({"lakh-summary", "--selection", pathToUtf8(tmp / "sel" / "selection.json"), "--table", pathToUtf8(tmp / "bad.tsv"),
               "--out", pathToUtf8(tmp / "s2.json")}).exit == kExitValidation, "a header not in the MG-3703 form is refused");
    put(tmp / "mixed.tsv", head + "/x/a.mid\t\t" + scorer + "\t\tok\t1\t1\tknown\tknown\n/x/b.mid\t\t" + std::string(64, 'e') +
                               "\t\tok\t1\t1\tknown\tknown\n");
    check(cli({"lakh-summary", "--selection", pathToUtf8(tmp / "sel" / "selection.json"), "--table", pathToUtf8(tmp / "mixed.tsv"),
               "--out", pathToUtf8(tmp / "s3.json")}).exit == kExitValidation, "differing scorer hashes are refused");
    check(cli({"lakh-summary", "--selection", pathToUtf8(tmp / "sel" / "selection.json"), "--table", pathToUtf8(tmp / "t1.tsv"),
               "--out", pathToUtf8(tmp / "summary.json")}).exit == kExitRefused, "an existing summary is refused");
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    const std::string name = argv[1];
    mgtest::ScopedTempDir tmp("mg_lakh_" + name + "_");
    if (tmp.path().empty()) return 2;
    if (name == "select") selectCase(tmp.path());
    else if (name == "refusals") refusalsCase(tmp.path());
    else if (name == "summary") summaryCase(tmp.path());
    else return 2;
    if (failures == 0) std::cout << "lakh " << name << ": OK\n";
    return failures == 0 ? 0 : 1;
}
