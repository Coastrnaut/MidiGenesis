// MG-3703 metrics_batch_check: compares a `studio metrics batch` table with `midigenesis analyze --all` outputs cell by
// cell (SC-001, SC-004), and unit-checks the Qt-free list and map parsing.
//   mg_core_tests metrics_batch_check units
//   mg_core_tests metrics_batch_check table <table.tsv> <expect.tsv>
//   mg_core_tests metrics_batch_check index <song.mid> [<track name>]   (lead `#N` = the named track's row; prints N)
//   MG-3708 drum-part mode:
//   mg_core_tests metrics_batch_check part-units                         (drum map, drum part, windows, failures)
//   mg_core_tests metrics_batch_check fixture <dir>                      (writes the synthetic songs kit.mgproj, bass.mgproj, short.mgproj)
//   mg_core_tests metrics_batch_check extract <song> <dir> [<map>] [<bars>]  (each part-mode extract saved as <dir>/<k>.mgproj;
//                                                                         prints "extracts K partial P dropped D")
//   MG-2998 coverage report:
//   mg_core_tests metrics_batch_check coverage-units <dir>    (five entries: three songs with chords, one without, one missing)
//   mg_core_tests metrics_batch_check coverage-planted <dir>  (four planted reports, each rejected by validateCoverage)
//   mg_core_tests metrics_batch_check coverage-time <dir>     (100 songs: the report under 5% of the batch time)
//   MG-3044 lead-lookup states:
//   mg_core_tests metrics_batch_check lead_states <dir>          (songs A-F: mapped, missing, no_match, invalid x3; counts)
//   mg_core_tests metrics_batch_check lead_states_planted <dir>  (the checker rejects PF-1 and PF-2)
// A part-mode table (header column 5 is `part`) is checked by `table` too; its expect lines may name the window:
// `<file cell><TAB><window><TAB><json>`.
// expect.tsv lines: `<file cell><TAB><analyze --all JSON path>` for a scored row, or `<file cell><TAB>error: <reason>` for a
// failed row (its row_status must start with that text). Rows must appear in the table in the expect order, and the table
// must hold no other row.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "mg_test_main.h"

#include "midigenesis/analysis/drum_descriptives.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/analysis/metrics_batch.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"

using namespace mg;

namespace {

int failures = 0;
void fail(const std::string& m) {
    ++failures;
    std::printf("FAIL %s\n", m.c_str());
}
#define EXPECT(c, m) \
    do {             \
        if (!(c)) fail(m); \
    } while (0)

std::string readFile(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    std::ostringstream o;
    o << f.rdbuf();
    return o.str();
}

std::vector<std::string> split(const std::string& s, char sep) {
    std::vector<std::string> out;
    std::size_t start = 0;
    for (;;) {
        const auto at = s.find(sep, start);
        out.push_back(s.substr(start, at == std::string::npos ? std::string::npos : at - start));
        if (at == std::string::npos) break;
        start = at + 1;
    }
    return out;
}

void units() {
    using namespace mg::analysis;
    auto l = parseBatchList("# comment\n\na.mid\r\nsub/b.mid\textra column\n  \nc.mid", "base");
    EXPECT(l.ok() && l.value().size() == 3, "list: comments, blank lines, CRLF and extra columns");
    if (l.ok() && l.value().size() == 3) {
        EXPECT(l.value()[0].text == "a.mid", "list: CR removed");
        EXPECT(l.value()[1].text == "sub/b.mid", "list: path is the text before the first tab");
        EXPECT(l.value()[1].path == std::filesystem::path("base") / "sub/b.mid", "list: relative to the list folder");
    }
    EXPECT(!parseBatchList("# only\n\n", "base").ok(), "list: empty refused");
    auto dup = parseBatchList("a.mid\nb.mid\na.mid\n", "base");
    EXPECT(!dup.ok() && dup.error().code == "metrics_batch.duplicate_entry", "list: duplicate refused");
    if (l.ok()) {
        auto m = parseLeadMap("# map\na.mid\tLEAD\nc.mid\tKeys 2\tignored\n", l.value());
        EXPECT(m.ok() && m.value().size() == 2 && m.value().at("c.mid") == "Keys 2", "map: entries and track names");
        auto code = [&](const char* text) {
            auto r = parseLeadMap(text, l.value());
            return r.ok() ? std::string("ok") : r.error().code;
        };
        EXPECT(code("x.mid\tLEAD\n") == "metrics_batch.map_unknown_entry", "map: entry not in the list");
        EXPECT(code("a.mid\tA\na.mid\tB\n") == "metrics_batch.map_duplicate", "map: entry twice");
        EXPECT(code("a.mid\n") == "metrics_batch.map_line", "map: line without a track");
    }
    // Table text: header layout, sanitised cells, failed rows.
    BatchRow ok;
    ok.file = "a\tb.mid";
    ok.sha256 = "00";
    ok.status = "ok";
    const std::size_t n = metricRegistry().size();
    ok.values.assign(n, std::optional<std::string>("0.5"));
    ok.statuses.assign(n, "known");
    ok.values[0] = std::nullopt;
    ok.statuses[0] = "unknown: two\nlines";
    const std::string t = metricsBatchTable({ok}, "sha");
    const auto lines = split(t, '\n');
    EXPECT(lines.size() == 3 && lines[2].empty(), "table: header, one row, final newline");
    if (lines.size() == 3) {
        const auto h = split(lines[0], '\t'), r = split(lines[1], '\t');
        EXPECT(h.size() == 5 + 2 * n && r.size() == h.size(), "table: 5 + 2 x metric columns in header and row");
        EXPECT(h[0] == "file" && h[4] == "row_status" && h[5] == metricRegistry()[0].id && h[5 + n] == "status:" + metricRegistry()[0].id,
               "table: column order");
        EXPECT(r[0] == "a b.mid" && r[5].empty() && r[5 + n] == "unknown: two lines", "table: tabs and newlines in cells become spaces");
    }
    EXPECT(metricsBatchScorerSha256().size() == 64 && metricsBatchScorerSha256() == metricsBatchScorerSha256(), "scorer digest: stable sha256");
    std::printf("units: done\n");
}

void table(const std::string& tablePath, const std::string& expectPath) {
    const auto& registry = analysis::metricRegistry();
    const std::size_t n = registry.size();
    auto lines = split(readFile(tablePath), '\n');
    EXPECT(!lines.empty() && lines.back().empty(), "table ends with a newline");
    if (!lines.empty() && lines.back().empty()) lines.pop_back();
    if (lines.empty()) return fail("table is empty");
    const auto header = split(lines[0], '\t');
    const bool partMode = header.size() > 4 && header[4] == "part";  // MG-3708
    const std::size_t lead = partMode ? 10 : 5, statusCol = lead - 1;
    EXPECT(header.size() == lead + 2 * n, "header has " + std::to_string(lead) + " + 2 x " + std::to_string(n) + " columns");
    if (partMode)
        EXPECT(header[4] == "part" && header[5] == "window" && header[6] == "window_start_bar" && header[7] == "notes" &&
                   header[8] == "dropped_notes" && header[9] == "row_status",
               "part-mode header columns");
    std::vector<std::pair<std::string, std::string>> expect;
    std::vector<std::string> windows;
    for (auto l : split(readFile(expectPath), '\n')) {
        while (!l.empty() && l.back() == '\r') l.pop_back();  // file(WRITE) writes CRLF on Windows
        if (!l.empty()) {
            const auto f = split(l, '\t');
            expect.push_back({f[0], f.size() > 2 ? f[2] : (f.size() > 1 ? f[1] : std::string())});
            windows.push_back(f.size() > 2 ? f[1] : std::string("-"));
        }
    }
    EXPECT(lines.size() == expect.size() + 1, "table has one row per expected entry");
    std::string scorer;
    std::size_t compared = 0, unknown = 0;
    for (std::size_t r = 0; r < expect.size() && r + 1 < lines.size(); ++r) {
        const auto cells = split(lines[r + 1], '\t');
        const std::string& name = expect[r].first;
        if (cells.size() != header.size()) {
            fail(name + ": " + std::to_string(cells.size()) + " cells");
            continue;
        }
        EXPECT(cells[0] == name, "row " + std::to_string(r + 1) + " is " + name + " (got " + cells[0] + ")");
        if (scorer.empty()) scorer = cells[2];
        EXPECT(cells[2] == scorer && scorer.size() == 64, name + ": one scorer_sha256 for the run");
        const std::string& want = expect[r].second;
        if (partMode) {
            EXPECT(cells[4] == "drums", name + ": part cell drums");
            if (windows[r] != "-") EXPECT(cells[5] == windows[r], name + ": window " + windows[r] + " (got '" + cells[5] + "')");
        }
        if (want.rfind("error: ", 0) == 0) {
            EXPECT(cells[statusCol].rfind(want, 0) == 0, name + ": row_status starts with '" + want + "' (got '" + cells[statusCol] + "')");
            for (std::size_t i = 0; i < n; ++i)
                EXPECT(cells[lead + i].empty() && cells[lead + n + i] == "not scored", name + ": failed row cell " + registry[i].id);
            if (partMode) EXPECT(cells[5].empty() && cells[6].empty() && cells[7].empty() && cells[8].empty(), name + ": failed row has empty part cells");
            continue;
        }
        EXPECT(cells[statusCol] == "ok", name + ": row_status ok (got '" + cells[statusCol] + "')");
        EXPECT(cells[1].size() == 64, name + ": sha256 column");
        auto doc = Json::parse(readFile(want));
        if (!doc.ok()) {
            fail(name + ": cannot parse " + want);
            continue;
        }
        const Json& m = doc.value()["metrics"];
        EXPECT(m.isObject() && m.size() == n, name + ": analyze --all reports every registered metric");
        for (std::size_t i = 0; i < n; ++i) {
            const std::string& id = registry[i].id;
            EXPECT(header[lead + i] == id && header[lead + n + i] == "status:" + id, "header names " + id);
            const Json& e = m[id];
            const bool isUnknown = e["unknown"].asBool();
            const std::string value = isUnknown ? std::string() : e["value"].dump();
            std::string status = isUnknown ? e["explanation"].asString() : std::string("known");
            for (auto& ch : status)
                if (ch == '\t' || ch == '\r' || ch == '\n') ch = ' ';
            EXPECT(cells[lead + i] == value, name + " " + id + ": value '" + cells[lead + i] + "' vs analyze '" + value + "'");
            EXPECT(cells[lead + n + i] == status, name + " " + id + ": status '" + cells[lead + n + i] + "' vs analyze '" + status + "'");
            EXPECT(!cells[lead + i].empty() || cells[lead + n + i] != "known", name + " " + id + ": an empty cell is explained");
            ++compared;
            unknown += isUnknown ? 1 : 0;
        }
    }
    std::printf("table: %zu rows, %zu cells compared with analyze --all (%zu unknown)\n", expect.size(), compared, unknown);
}

// Lead by index (`#N`): for every sounding pitched track with a unique name, the `#N` row equals the by-name row; an index
// out of range and a drums track are refused like --melody-track. With a name, prints `index <N>` of that track.
void index(const std::string& song, const std::string& wanted) {
    using namespace mg::analysis;
    std::ostringstream notes;
    auto c = openSongForAnalysis(song, notes);
    if (!c) return fail("cannot open " + song);
    const auto& tracks = c.value().tracks;
    const BatchEntry e{"song", song};
    EXPECT(leadTrackIndex("#0") == std::optional<std::size_t>(0) && leadTrackIndex("#12") == std::optional<std::size_t>(12), "#N parses");
    EXPECT(!leadTrackIndex("#") && !leadTrackIndex("#x") && !leadTrackIndex("LEAD") && !leadTrackIndex("#1234567"), "other values are names");
    std::size_t compared = 0;
    std::optional<std::size_t> found;
    for (std::size_t i = 0; i < tracks.size(); ++i) {
        const auto& t = tracks[i];
        if (t.name == wanted && melodyTrackByName(c.value(), wanted) == &t) found = i;
        const bool pitched = !t.notes.empty() && t.role != TrackRole::Drums && t.role != TrackRole::Percussion;
        const BatchRow byIndex = scoreBatchEntry(e, "#" + std::to_string(i));
        if (!pitched) {
            EXPECT(byIndex.status.rfind("error: melody-track: ", 0) == 0, "#" + std::to_string(i) + " (not pitched) refused");
            continue;
        }
        EXPECT(byIndex.ok(), "#" + std::to_string(i) + " scored");
        if (melodyTrackByName(c.value(), t.name) != &t) continue;  // empty or shared name: only the index reaches it
        const BatchRow byName = scoreBatchEntry(e, t.name);
        EXPECT(byIndex.values == byName.values && byIndex.statuses == byName.statuses, "#" + std::to_string(i) + " equals --melody-track " + t.name);
        ++compared;
    }
    const BatchRow out = scoreBatchEntry(e, "#" + std::to_string(tracks.size()));
    EXPECT(out.status.rfind("error: melody-track: ", 0) == 0, "an index past the last track is refused");
    EXPECT(compared > 0, "at least one track compared by index and by name");
    if (!wanted.empty()) {
        EXPECT(found.has_value(), "track " + wanted + " found");
        if (found) std::printf("index %zu\n", *found);
    }
    std::printf("index: %zu tracks, %zu compared by index and name\n", tracks.size(), compared);
}

// ---------------------------------------------------------------- MG-3708 drum-part mode

// The synthetic kit song: 9 bars (bars 0-5 in 4/4, 6-8 in 3/4; 100 qpm, 120 qpm from bar 3), a drum track (channel 10,
// role Drums: kick 36, snare 38, hats 42 on eighths, one 40 and one Roland edge hat 22 per bar) and a bass track.
Composition kitSong(int bars, bool drums, bool bass) {
    Composition c;
    c.title = "MG-3708 synthetic kit";
    c.timeMap = TimeMap(480);
    c.timeMap.setTempo(0, 100.0);
    if (bars > 6) c.timeMap.setMeter(6, 3, 4);
    if (bars > 3) c.timeMap.setTempo(c.timeMap.barToTick(3), 120.0);
    Track kit;
    kit.id = c.allocateId();
    kit.name = "Kit";
    kit.role = TrackRole::Drums;
    kit.channel = 9;
    Track b;
    b.id = c.allocateId();
    b.name = "Bass";
    b.role = TrackRole::Bass;
    b.channel = 1;
    b.program = 33;
    auto add = [&](Track& t, Tick start, Tick dur, int pitch, int vel) {
        Note n;
        n.id = c.allocateId();
        n.start = start;
        n.duration = dur;
        n.pitch = pitch;
        n.velocity = vel;
        t.notes.push_back(n);
    };
    for (int bar = 0; bar < bars; ++bar) {
        const Tick s = c.timeMap.barToTick(bar);
        const int beats = c.timeMap.meterAtBar(bar).numerator;
        for (int beat = 0; beat < beats; ++beat) {
            const Tick t = s + Tick(beat) * 480;
            add(kit, t, 120, beat % 2 == 0 ? 36 : 38, beat % 2 == 0 ? 110 : 100);
            add(kit, t, 60, 42, 80);
            add(kit, t + 240, 60, 42, 60);
            add(b, t, 400, 40 + beat, 90);
        }
        add(kit, s + 360, 60, 22, 50);  // a Roland edge hat (no GM equivalent)
        add(kit, s + 840, 60, 40, 40);  // a rim shot
    }
    for (auto* t : {&kit, &b}) t->sortEvents();
    if (drums) c.tracks.push_back(kit);
    if (bass) c.tracks.push_back(b);
    c.sections.push_back({"verse", "verse", 0, std::min(bars, 5), 0.5, 0.5, false});
    if (bars > 5) c.sections.push_back({"chorus", "chorus", 5, bars - 5, 0.7, 0.5, false});
    return c;
}

const char* kRolandMap = "# test map\n22\t\n26\t-\n40\t38\r\n";

void partUnits() {
    using namespace mg::analysis;
    auto m = parseDrumMap(kRolandMap);
    EXPECT(m.ok(), "drum map parses (empty and - targets, CRLF, comment)");
    if (m.ok()) {
        EXPECT(m.value().to.size() == 3 && !m.value().to.at(22) && !m.value().to.at(26) && m.value().to.at(40) == std::optional<int>(38), "drum map content");
        EXPECT(m.value().sha256.size() == 64, "drum map sha256");
    }
    for (const char* bad : {"36\n", "x\t36\n", "36\t128\n", "-1\t36\n", "36\t36\textra\n", "036x\t1\n"}) {
        auto r = parseDrumMap(bad);
        EXPECT(!r.ok() && r.error().code == "metrics_batch.drum_map_line", std::string("bad drum map line refused: ") + bad);
    }
    auto dup = parseDrumMap("36\t36\n# c\n36\t35\n");
    EXPECT(!dup.ok() && dup.error().code == "metrics_batch.drum_map_duplicate" && dup.error().message.find("line 3") != std::string::npos,
           "repeated FROM refused with its line");
    const Composition song = kitSong(9, true, true);
    const Composition part = drumPart(song);
    EXPECT(part.tracks.size() == 1 && part.tracks[0].name == "Kit" && part.sections == song.sections, "drum part keeps the kit and the sections");
    EXPECT(onsetBars(part) == 9, "onset bars 9");
    Composition mapped = part;
    const auto dropped = m.ok() ? applyDrumMap(mapped, m.value()) : 0;
    EXPECT(dropped == 9, "the map drops one edge hat per bar (9)");
    PartOptions o;
    o.drums = true;
    if (m.ok()) o.map = m.value();
    o.windowBars = 4;
    const auto ex = partExtracts(song, o);
    EXPECT(ex.failure.empty() && ex.extracts.size() == 2 && ex.partialWindowsSkipped == 1, "9 bars in 4-bar windows: 2 windows, 1 partial");
    if (ex.extracts.size() == 2) {
        const auto& w1 = ex.extracts[1];
        EXPECT(w1.window == std::optional<std::size_t>(1) && w1.windowStartBar == std::optional<int>(4) && w1.droppedNotes == 4, "window 1 starts at bar 4 and drops 4 notes");
        EXPECT(w1.song.timeMap.meterAtBar(0).numerator == 4 && w1.song.timeMap.meterAtBar(2).numerator == 3, "window 1 meter: 4/4, then 3/4 from its bar 2");
        EXPECT(w1.song.timeMap.tempos().front().tick == 0 && std::abs(w1.song.timeMap.tempos().front().bpm() - 120.0) < 1e-6, "window 1 starts at 120 qpm");
        EXPECT(w1.song.sections.size() == 2 && w1.song.sections[0].startBar == 0 && w1.song.sections[0].bars == 1 &&
                   w1.song.sections[1].startBar == 1 && w1.song.sections[1].bars == 3,
               "window 1 sections cut and shifted");
        bool inside = true, mappedOk = true;
        for (const auto& n : w1.song.tracks[0].notes) {
            inside = inside && n.start >= 0 && n.end() <= w1.song.timeMap.barToTick(4);
            mappedOk = mappedOk && n.pitch != 22 && n.pitch != 40;
        }
        EXPECT(inside && mappedOk, "window notes inside the window, mapped");
        EXPECT(ex.extracts[0].notes + ex.extracts[0].droppedNotes == 4 * (4 * 3 + 2), "window 0 counts every kit note once");
    }
    PartOptions whole;
    whole.drums = true;
    const auto all = partExtracts(song, whole);
    EXPECT(all.extracts.size() == 1 && !all.extracts[0].window && all.extracts[0].droppedNotes == 0, "without windows one extract");
    EXPECT(partExtracts(kitSong(9, false, true), whole).failure.rfind("error: drum-part: ", 0) == 0, "no drum notes: drum-part failure");
    auto onlyHat = kitSong(2, true, false);
    for (auto& n : onlyHat.tracks[0].notes) n.pitch = 22;
    PartOptions mapOnly;
    mapOnly.drums = true;
    if (m.ok()) mapOnly.map = m.value();
    EXPECT(partExtracts(onlyHat, mapOnly).failure.rfind("error: drum-part: ", 0) == 0, "every note dropped: drum-part failure");
    EXPECT(partExtracts(kitSong(2, true, true), o).failure.rfind("error: window: ", 0) == 0, "shorter than one window: window failure");
    std::printf("part-units: done\n");
}

void fixture(const std::string& dir) {
    std::filesystem::create_directories(dir);
    EXPECT(saveProject(dir + "/kit.mgproj", kitSong(9, true, true)).ok(), "write kit.mgproj");
    EXPECT(saveProject(dir + "/bass.mgproj", kitSong(9, false, true)).ok(), "write bass.mgproj");
    EXPECT(saveProject(dir + "/short.mgproj", kitSong(2, true, true)).ok(), "write short.mgproj");
    std::ofstream(dir + "/roland.map", std::ios::binary) << kRolandMap;
}

void extract(const std::string& song, const std::string& dir, const std::string& mapPath, const std::string& bars) {
    using namespace mg::analysis;
    std::ostringstream notes;
    auto c = openSongForAnalysis(song, notes);
    if (!c) return fail("cannot open " + song);
    PartOptions o;
    o.drums = true;
    if (!mapPath.empty() && mapPath != "-") {
        auto m = parseDrumMap(readFile(mapPath));
        if (!m) return fail("cannot parse " + mapPath);
        o.map = m.value();
    }
    if (!bars.empty()) o.windowBars = std::stoi(bars);
    const auto ex = partExtracts(c.value(), o);
    if (!ex.failure.empty()) return fail(ex.failure);
    std::filesystem::create_directories(dir);
    std::size_t dropped = 0;
    for (std::size_t k = 0; k < ex.extracts.size(); ++k) {
        EXPECT(saveProject(dir + "/" + std::to_string(k) + ".mgproj", ex.extracts[k].song).ok(), "save extract " + std::to_string(k));
        dropped += ex.extracts[k].droppedNotes;
    }
    std::printf("extracts %zu partial %zu dropped %zu\n", ex.extracts.size(), ex.partialWindowsSkipped, dropped);
}

// MG-3708 descriptives (research addendum): planted velocities and offsets (SC-006).
void descriptives() {
    using namespace mg::analysis;
    Composition c;
    c.timeMap = TimeMap(480);
    c.timeMap.setTempo(0, 125.0);  // 480000 us per quarter: one tick = 1 ms
    c.timeMap.setMeter(1, 3, 4);
    Track t;
    t.channel = 9;
    t.role = TrackRole::Drums;
    auto add = [&](Tick start, int pitch, int vel) {
        Note n;
        n.id = c.allocateId();
        n.start = start;
        n.duration = 30;
        n.pitch = pitch;
        n.velocity = vel;
        t.notes.push_back(n);
    };
    add(10, 36, 100);       // kick, position 0, +10 ms
    add(115, 36, 100);      // kick, position 1, -5 ms
    for (int i = 0; i < 4; ++i) add(480 * i, 38, i == 2 ? 30 : 100);  // snare 100, 100, 30, 100
    for (int i = 0; i < 4; ++i) add(240 + 480 * i, 42, 40 + 20 * i);  // hats 40, 60, 80, 100
    add(1920 + 480, 36, 90);  // a kick in the 3/4 bar: skipped
    c.tracks.push_back(t);
    const auto d = describeDrumWindow(c);
    EXPECT(d.ghostShare && std::abs(*d.ghostShare - 0.25) < 1e-12, "ghost share 0.25");
    EXPECT(d.velocityGap && std::abs(*d.velocityGap - 70.0) < 1e-12, "velocity gap 70");
    EXPECT(d.hatIqr && std::abs(*d.hatIqr - 30.0) < 1e-12, "hat IQR 30 (type 7)");
    EXPECT(d.non44Onsets == 1, "one onset outside 4/4 skipped");
    bool k0 = false, k1 = false;
    for (const auto& o : d.offsets) {
        if (o.group == DrumGroup::Kick && o.position == 0) k0 = std::abs(o.offsetMs - 10.0) < 1e-9;
        if (o.group == DrumGroup::Kick && o.position == 1) k1 = std::abs(o.offsetMs + 5.0) < 1e-9;
    }
    EXPECT(k0 && k1, "kick +10 ms at position 0 and -5 ms at position 1");
    Composition noGhost = c;
    for (auto& n : noGhost.tracks[0].notes)
        if (n.pitch == 38) n.velocity = 90;
    const auto d2 = describeDrumWindow(noGhost);
    EXPECT(d2.ghostShare == std::optional<double>(0.0) && !d2.velocityGap, "no ghosts: share 0, gap unknown");
    Composition empty = c;
    empty.tracks[0].notes.clear();
    const auto d3 = describeDrumWindow(empty);
    EXPECT(!d3.ghostShare && !d3.velocityGap && !d3.hatIqr && d3.offsets.empty(), "empty window: every value unknown");
    std::printf("descriptives: done\n");
}

// ---------------------------------------------------------------- MG-2998 coverage report

// A C-major song of four bars with a melody and a bass, and a chord map (C, F, G, C) when `chords`.
Composition coverageSong(bool chords) {
    Composition c;
    c.title = chords ? "MG-2998 with chords" : "MG-2998 without chords";
    c.timeMap = TimeMap(480);
    c.timeMap.setTempo(0, 100.0);
    Track mel;
    mel.id = c.allocateId();
    mel.name = "Melody";
    mel.role = TrackRole::Lead;
    Track bass;
    bass.id = c.allocateId();
    bass.name = "Bass";
    bass.role = TrackRole::Bass;
    bass.channel = 1;
    const int roots[] = {0, 5, 7, 0};
    const int mels[] = {64, 65, 67, 72, 69, 71, 74, 72};
    for (int bar = 0; bar < 4; ++bar) {
        for (int k = 0; k < 4; ++k) {
            Note n;
            n.id = c.allocateId();
            n.start = Tick(bar) * 1920 + Tick(k) * 480;
            n.duration = 480;
            n.pitch = mels[(bar * 4 + k) % 8];
            n.velocity = 90;
            mel.notes.push_back(n);
        }
        Note b;
        b.id = c.allocateId();
        b.start = Tick(bar) * 1920;
        b.duration = 1920;
        b.pitch = 36 + roots[bar];
        b.velocity = 80;
        bass.notes.push_back(b);
        if (chords) {
            ChordEvent ch;
            ch.start = Tick(bar) * 1920;
            ch.duration = 1920;
            ch.root = roots[bar];
            ch.pitchClasses = {roots[bar], (roots[bar] + 4) % 12, (roots[bar] + 7) % 12};
            ch.symbol = bar == 1 ? "F" : bar == 2 ? "G" : "C";
            c.chords.push_back(ch);
        }
    }
    c.tracks.push_back(mel);
    c.tracks.push_back(bass);
    return c;
}

std::vector<mg::analysis::BatchRow> coverageRows(const std::string& dir) {
    using namespace mg::analysis;
    std::filesystem::create_directories(dir);
    std::vector<BatchEntry> entries;
    for (int k = 1; k <= 3; ++k) {
        const std::string name = "with" + std::to_string(k) + ".mgproj";
        EXPECT(saveProject(dir + "/" + name, coverageSong(true)).ok(), "write " + name);
        entries.push_back({name, std::filesystem::path(dir) / name});
    }
    EXPECT(saveProject(dir + "/without.mgproj", coverageSong(false)).ok(), "write without.mgproj");
    entries.push_back({"without.mgproj", std::filesystem::path(dir) / "without.mgproj"});
    entries.push_back({"missing.mgproj", std::filesystem::path(dir) / "missing.mgproj"});
    std::vector<BatchRow> rows;
    for (const auto& e : entries) rows.push_back(scoreBatchEntry(e, ""));
    return rows;
}

std::vector<const mg::analysis::BatchRow*> pointers(const std::vector<mg::analysis::BatchRow>& rows) {
    std::vector<const mg::analysis::BatchRow*> out;
    for (const auto& r : rows) out.push_back(&r);
    return out;
}

void coverageUnits(const std::string& dir) {
    using namespace mg::analysis;
    const auto rows = coverageRows(dir);
    const auto ptrs = pointers(rows);
    EXPECT(rows.size() == 5 && !rows[4].ok(), "the missing file's row failed");
    const auto lines = metricsBatchCoverage(ptrs);
    const auto& registry = metricRegistry();
    EXPECT(lines.size() == registry.size(), "one line per registered metric");
    bool seen = false;
    for (std::size_t i = 0; i < lines.size() && i < registry.size(); ++i) {
        const auto& l = lines[i];
        EXPECT(l.metric == registry[i].id, "registry order at " + std::to_string(i));
        EXPECT(l.eligible + l.missing + l.notScored == 5, l.metric + ": the counts add up to 5");
        EXPECT(l.notScored == 1, l.metric + ": the missing file is not scored");
        EXPECT(!l.failureCondition.empty() && l.failureCondition == registry[i].unknownWhen, l.metric + ": failure condition verbatim");
        EXPECT((l.missing == 0) == (l.topReason.empty() && l.topReasonCount == 0), l.metric + ": top reason empty exactly when nothing is missing");
        if (l.metric == "harmony.chord_tone_duration") {
            seen = true;
            EXPECT(l.eligible == 3 && l.missing == 1 && l.notScored == 1,
                   "chord_tone_duration: eligible " + std::to_string(l.eligible) + " missing " + std::to_string(l.missing) + " not scored " +
                       std::to_string(l.notScored) + " (want 3 1 1)");
            EXPECT(l.failureCondition == "no chord map, or no pitched note overlaps a chord", "chord_tone_duration condition: " + l.failureCondition);
            EXPECT(l.topReason.find("no chord map") != std::string::npos && l.topReasonCount == 1, "chord_tone_duration reason: " + l.topReason);
        }
    }
    EXPECT(seen, "harmony.chord_tone_duration is registered");
    EXPECT(validateCoverage(lines, ptrs).ok(), "the real report is valid");
    const std::string text = metricsBatchCoverageText(lines, "abc", 5, "songs", "the table");
    EXPECT(text.rfind("# mg.metrics_batch.coverage/1\n# scorer_sha256 abc\n# rows 5 songs\n"
                      "# table_sha256 " + sha256Hex("the table") + "\n"
                      "metric\teligible\tmissing\tnot_scored\tfailure_condition\ttop_reason\ttop_reason_count\n", 0) == 0,
           "the report's header lines");
    std::size_t lineCount = 0;
    for (char ch : text) lineCount += ch == '\n';
    EXPECT(lineCount == 5 + registry.size(), "one text line per metric");
    std::printf("coverage-units: %zu metrics\n", lines.size());

    // Reasons that differ only in their numbers are one reason. Six songs with too few eighth pairs against three with one other
    // reason: counted as raw text, the three would win.
    const auto topOf = [&](const std::vector<std::string>& reasons) {
        std::vector<BatchRow> songs(reasons.size());
        for (std::size_t i = 0; i < reasons.size(); ++i) {
            songs[i].status = "ok";
            songs[i].statuses.assign(registry.size(), reasons[i]);
        }
        const auto all = metricsBatchCoverage(pointers(songs));
        return std::pair(all[0].topReason, all[0].topReasonCount);
    };
    const auto pairs = [](const char* n) { return std::string(n) + " eighth pair(s), at least 4 needed"; };
    const auto six = topOf({"no notes", pairs("3"), pairs("1"), pairs("0"), "no notes", pairs("1"), pairs("2"), pairs("0"), "no notes"});
    EXPECT(six.first == pairs("0") && six.second == 6, "six songs, one reason: '" + six.first + "' x" + std::to_string(six.second));
    const auto decimal = topOf({"covers 12.5 of 16 bars", "covers 3 of 128 bars"});
    EXPECT(decimal.first == "covers 12.5 of 16 bars" && decimal.second == 2, "decimals: '" + decimal.first + "' x" + std::to_string(decimal.second));
    const auto words = topOf({"3 bars", "3 beats", "2 beats"});  // the words still tell reasons apart
    EXPECT(words.first == "2 beats" && words.second == 2, "words: '" + words.first + "' x" + std::to_string(words.second));
    const auto tie = topOf({"9 beats", "8 bars", "9 bars", "7 beats"});
    EXPECT(tie.first == "7 beats" && tie.second == 2, "a tie goes to the smaller text: '" + tie.first + "'");
}

void coveragePlanted(const std::string& dir) {
    using namespace mg::analysis;
    const auto rows = coverageRows(dir);
    const auto ptrs = pointers(rows);
    const auto real = metricsBatchCoverage(ptrs);
    EXPECT(validateCoverage(real, ptrs).ok(), "the real report is valid");
    std::size_t target = 0;  // the chord-tone metric: eligible and missing differ there
    for (std::size_t i = 0; i < real.size(); ++i)
        if (real[i].metric == "harmony.chord_tone_duration") target = i;
    std::vector<std::vector<CoverageLine>> planted(4, real);
    planted[0][target].eligible += 1;                                            // a sum off by one
    std::swap(planted[1][target].eligible, planted[1][target].missing);          // counts disagree with the rows
    planted[2][target].failureCondition.clear();                                 // a blank failure condition
    planted[3].erase(planted[3].begin() + static_cast<std::ptrdiff_t>(target));  // a dropped metric line
    int rejected = 0;
    for (std::size_t k = 0; k < planted.size(); ++k) {
        const auto v = validateCoverage(planted[k], ptrs);
        if (!v.ok()) {
            ++rejected;
            std::printf("planted %zu rejected: %s\n", k + 1, v.error().code.c_str());
        } else {
            fail("planted report " + std::to_string(k + 1) + " was accepted");
        }
    }
    if (!failures) std::printf("metrics_batch_check: OK coverage-planted (%d rejected)\n", rejected);
}

// SC-003: on 100 songs the coverage report takes under 5% of the time that scoring them and writing the table takes.
void coverageTime(const std::string& dir) {
    using namespace mg::analysis;
    std::filesystem::create_directories(dir);
    std::vector<BatchEntry> entries;
    for (int k = 0; k < 100; ++k) {
        const std::string name = "song" + std::to_string(k) + ".mgproj";
        EXPECT(saveProject(dir + "/" + name, coverageSong(k % 4 != 3)).ok(), "write " + name);
        entries.push_back({name, std::filesystem::path(dir) / name});
    }
    auto ms = [](auto from) { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - from).count(); };
    const auto t0 = std::chrono::steady_clock::now();
    const auto rows = scoreBatch(entries, {}, 1);
    const std::string table = metricsBatchTable(rows, "abc");
    const double batch = ms(t0);
    EXPECT(rows.size() == 100 && !table.empty(), "100 rows");
    const auto ptrs = pointers(rows);
    double report = 1e9;
    std::string text;
    for (int round = 0; round < 5; ++round) {  // the fastest of five: load from other programs only adds time
        const auto t1 = std::chrono::steady_clock::now();
        text = metricsBatchCoverageText(metricsBatchCoverage(ptrs), "abc", ptrs.size(), "songs", table);
        report = std::min(report, ms(t1));
    }
    EXPECT(text.find("# rows 100 songs\n") != std::string::npos, "the report covers 100 songs");
    std::printf("coverage-time: 100 songs %.0f ms, the coverage report %.2f ms (%.2f%%)\n", batch, report, 100.0 * report / batch);
    EXPECT(report < 0.05 * batch, "the coverage report takes under 5% of the batch");
}

// ---------------------------------------------------------------- MG-3044 lead-lookup states

struct LeadCase {
    std::string file;
    std::vector<std::pair<std::string, TrackRole>> tracks;  // name, role; every track sounds
    std::string lead;                                       // the map value ("" = no map line)
};

const std::vector<LeadCase>& leadCases() {
    static const std::vector<LeadCase> cases = {
        {"A.mgproj", {{"Lead", TrackRole::Lead}, {"Bass", TrackRole::Bass}}, "Lead"},             // mapped
        {"B.mgproj", {{"Lead", TrackRole::Lead}, {"Bass", TrackRole::Bass}}, ""},                 // missing
        {"C.mgproj", {{"Lead", TrackRole::Lead}, {"Bass", TrackRole::Bass}}, "Vocal"},            // no_match
        {"D.mgproj", {{"Lead", TrackRole::Lead}, {"Drums", TrackRole::Drums}}, "Drums"},          // invalid (drums)
        {"E.mgproj", {{"Lead", TrackRole::Lead}, {"Bass", TrackRole::Bass}, {"Pad", TrackRole::Pad}}, "#9"},  // invalid (past the end)
        {"F.mgproj", {{"Lead", TrackRole::Lead}, {"Lead", TrackRole::Lead}}, "Lead"},             // invalid (two share it)
    };
    return cases;
}

Composition leadSong(const LeadCase& lc) {
    Composition c;
    c.title = "MG-3044 " + lc.file;
    c.timeMap = TimeMap(480);
    c.timeMap.setTempo(0, 100.0);
    int k = 0;
    for (const auto& [name, role] : lc.tracks) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        t.role = role;
        t.channel = role == TrackRole::Drums ? 9 : k;
        for (int i = 0; i < 16; ++i) {
            Note n;
            n.id = c.allocateId();
            n.start = Tick(i) * 480;
            n.duration = 480;
            n.pitch = role == TrackRole::Drums ? 36 + (i % 2) * 2 : 60 + ((i * 2 + k) % 12);
            n.velocity = 90;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
        ++k;
    }
    return c;
}

// The state the lookup should give, recomputed from the song and the map value alone.
std::string expectedLeadState(const Composition& c, const std::string& value) {
    if (value.empty()) return "";
    auto sounding = [](const Track& t) { return !t.notes.empty() && t.role != TrackRole::Drums && t.role != TrackRole::Percussion; };
    if (auto index = mg::analysis::leadTrackIndex(value)) return *index < c.tracks.size() && sounding(c.tracks[*index]) ? "mapped" : "invalid";
    std::size_t named = 0;
    const Track* one = nullptr;
    for (const auto& t : c.tracks)
        if (t.name == value) {
            ++named;
            one = &t;
        }
    if (named == 0) return "no_match";
    return named == 1 && sounding(*one) ? "mapped" : "invalid";
}

std::vector<mg::analysis::BatchRow> leadRows(const std::string& dir, std::vector<Composition>& songs) {
    std::filesystem::create_directories(dir);
    std::vector<mg::analysis::BatchRow> rows;
    for (const auto& lc : leadCases()) {
        songs.push_back(leadSong(lc));
        EXPECT(saveProject(dir + "/" + lc.file, songs.back()).ok(), "write " + lc.file);
        rows.push_back(mg::analysis::scoreBatchEntry({lc.file, std::filesystem::path(dir) / lc.file}, lc.lead));
    }
    return rows;
}

// The checker: every row's state and status agree with the recomputed state, and the counts agree with the rows.
int leadStateDefects(const std::vector<mg::analysis::BatchRow>& rows, const std::vector<Composition>& songs,
                     const std::map<std::string, std::uint64_t>& counts) {
    int defects = 0;
    std::map<std::string, std::uint64_t> want;
    for (std::size_t i = 0; i < rows.size() && i < songs.size(); ++i) {
        const std::string expected = expectedLeadState(songs[i], leadCases()[i].lead);
        const auto& r = rows[i];
        if (r.leadState != expected) {
            std::printf("  %s: state '%s', expected '%s'\n", r.file.c_str(), r.leadState.c_str(), expected.c_str());
            ++defects;
        }
        const bool failed = expected == "no_match" || expected == "invalid";
        if (failed != !r.ok() || (failed && r.status.rfind("error: melody-track: " + expected + ": ", 0) != 0)) {
            std::printf("  %s: status '%s'\n", r.file.c_str(), r.status.c_str());
            ++defects;
        }
        ++want[expected.empty() ? "missing" : expected];
    }
    for (const char* k : {"mapped", "missing", "no_match", "invalid", "not_looked_up"}) {
        const auto got = counts.count(k) ? counts.at(k) : 0;
        const auto exp = want.count(k) ? want.at(k) : 0;
        if (got != exp) {
            std::printf("  count %s: %llu, expected %llu\n", k, static_cast<unsigned long long>(got), static_cast<unsigned long long>(exp));
            ++defects;
        }
    }
    return defects;
}

void leadStates(const std::string& dir) {
    std::vector<Composition> songs;
    const auto rows = leadRows(dir, songs);
    const char* want[] = {"mapped", "", "no_match", "invalid", "invalid", "invalid"};
    for (std::size_t i = 0; i < rows.size(); ++i)
        EXPECT(rows[i].leadState == want[i], rows[i].file + ": state '" + rows[i].leadState + "', want '" + want[i] + "'");
    EXPECT(rows[2].status.rfind("error: melody-track: no_match: ", 0) == 0, "C's status: " + rows[2].status);
    EXPECT(rows[3].status.rfind("error: melody-track: invalid: ", 0) == 0, "D's status: " + rows[3].status);
    EXPECT(rows[1].ok() && rows[1].leadTrack.empty(), "B is scored with the default line and an empty lead column");
    // SC-001: the five songs A-E give 1 mapped, 1 missing, 1 no_match, 2 invalid.
    const std::vector<mg::analysis::BatchRow> five(rows.begin(), rows.begin() + 5);
    const auto counts = mg::analysis::leadStateCounts(five);
    EXPECT(counts.at("mapped") == 1 && counts.at("missing") == 1 && counts.at("no_match") == 1 && counts.at("invalid") == 2 &&
               counts.at("not_looked_up") == 0,
           "the counts of A-E are 1, 1, 1, 2, 0");
    EXPECT(leadStateDefects(rows, songs, mg::analysis::leadStateCounts(rows)) == 0, "the checker passes the real rows");
    // a missing file is not looked up, with or without a lead value
    const auto gone = mg::analysis::scoreBatchEntry({"gone.mgproj", std::filesystem::path(dir) / "gone.mgproj"}, "Lead");
    EXPECT(!gone.ok() && gone.leadState == "not_looked_up", "a missing file: not_looked_up");
    if (!failures) std::printf("metrics_batch_check lead_states: OK\n");
}

void leadStatesPlanted(const std::string& dir) {
    std::vector<Composition> songs;
    const auto rows = leadRows(dir, songs);
    const auto counts = mg::analysis::leadStateCounts(rows);
    EXPECT(leadStateDefects(rows, songs, counts) == 0, "the checker passes the real rows");
    int rejected = 0;
    auto pf1 = rows;  // PF-1: no match merged into invalid
    pf1[2].leadState = "invalid";
    pf1[2].status = "error: melody-track: invalid: " + pf1[2].status.substr(std::string("error: melody-track: no_match: ").size());
    if (leadStateDefects(pf1, songs, mg::analysis::leadStateCounts(pf1)) > 0) ++rejected;
    else fail("PF-1 (C shown as invalid) was accepted");
    auto pf2 = counts;  // PF-2: missing merged into mapped
    pf2["mapped"] += pf2["missing"];
    pf2["missing"] = 0;
    if (leadStateDefects(rows, songs, pf2) > 0) ++rejected;
    else fail("PF-2 (B counted as mapped) was accepted");
    if (!failures && rejected == 2) std::printf("metrics_batch_check lead_states_planted: OK\n");
}

}  // namespace

MG_TEST_MAIN_ARGS(metrics_batch_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "units") {
        units();
        partUnits();  // MG-3708
        descriptives();
    } else if (mode == "index" && (argc == 3 || argc == 4)) {
        index(argv[2], argc == 4 ? argv[3] : "");
    } else if (mode == "table" && argc == 4) {
        table(argv[2], argv[3]);
    } else if (mode == "part-units" && argc == 2) {
        partUnits();
    } else if (mode == "fixture" && argc == 3) {
        fixture(argv[2]);
    } else if (mode == "extract" && argc >= 4 && argc <= 6) {
        extract(argv[2], argv[3], argc > 4 ? argv[4] : "", argc > 5 ? argv[5] : "");
    } else if (mode == "lead_states" && argc == 3) {  // MG-3044
        leadStates(argv[2]);
    } else if (mode == "lead_states_planted" && argc == 3) {
        leadStatesPlanted(argv[2]);
    } else if (mode == "coverage-units" && argc == 3) {  // MG-2998
        coverageUnits(argv[2]);
        if (!failures) std::printf("metrics_batch_check: OK coverage-units\n");
    } else if (mode == "coverage-planted" && argc == 3) {
        coveragePlanted(argv[2]);
    } else if (mode == "coverage-time" && argc == 3) {
        coverageTime(argv[2]);
        if (!failures) std::printf("metrics_batch_check: OK coverage-time\n");
    } else {
        std::printf("usage: metrics_batch_check units | table <table.tsv> <expect.tsv> | index <song> [<track name>] | part-units |"
                    " fixture <dir> | extract <song> <dir> [<map>|-] [<bars>] | coverage-units <dir> | coverage-planted <dir> | coverage-time <dir> |"
                    " lead_states <dir> | lead_states_planted <dir>\n");
        return 2;
    }
    if (failures) {
        std::printf("metrics_batch_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("metrics_batch_check: OK\n");
    return 0;
}
