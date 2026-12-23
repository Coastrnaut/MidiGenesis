// MG-4221: of two hits of one drum that meet at one place the louder one stays when the chart holds `HITS louder`; without
// the line nothing changes, and the chart check names each louder hit that is lost. Made-up charts (tests/fixtures/chart_hits),
// SEED 1 to 20. Modes (research's ruling of 2026-12-23, five tests):
//   louder  1. a loud and a soft hit, both row orders, 20 SEEDs, two dialects, three chart versions: the loud one stays, and
//              every other note is as without the line; at equal loudness the hit placed first stays for every SEED;
//   flam    2. late=20 on one row: both sound, and the line changes no byte;
//   take    3. a soft TAKE note against a loud pattern hit: the TAKE note stays exactly as written, for every SEED;
//   bytes   4. without the line: the MIDI hashes written by the program before MG-4221 (midi-golden.tsv);
//   counts  4. without the line: accepted, errors and warnings of every chart fixture are those of the check before MG-4221,
//              and check-corpus counts for a CHART 1 chart the notes of the check before MG-4187, the new ones apart;
//   note    5. the note lists exactly the loud hits missing in the MIDI of the chart's own SEED;
//   line    where the line is read, what else is refused, and what it leaves alone.
// The planted faults are patches outside the repository (specs/4221-*/tasks.md, T025).
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/mgl/chart_check.h"
#include "midigenesis/midi/note_events.h"

namespace fs = std::filesystem;
using namespace mg;
using namespace mg::chart;

#define CK(x) do { if (!(x)) { std::printf("chart_louder_hit_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

constexpr int kSnare = 38, kSeeds = 20;
const std::string kNote = "chart.note.louder_hit_lost";

std::string slurp(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

std::string replaced(std::string text, const std::string& from, const std::string& to) {
    const auto at = text.find(from);
    return at == std::string::npos ? std::string() : text.replace(at, from.size(), to);  // "" fails the test at its next step
}
std::string withSeed(const std::string& text, int seed) { return replaced(text, "SEED 1", "SEED " + std::to_string(seed)); }
std::string withLine(const std::string& text) { return replaced(text, "\nTEMPO", "\nHITS louder\nTEMPO"); }

ExpandOptions exportOptions() {
    ExpandOptions o;
    o.credit = "MG Chart";  // as midi-export
    return o;
}

// The bytes of the chart, empty when it makes no MIDI.
std::vector<std::uint8_t> midiOf(const std::string& text, Dialect d) {
    auto r = compileChart(text, d, exportOptions());
    if (!r.ok()) return {};
    for (const auto& p : r.value().doc.problems)
        if (p.severity == Severity::Error) return {};
    return r.value().smf;
}

struct Hit {
    int start, length, pitch, vel;
    std::string track;
    bool operator==(const Hit&) const = default;
};
std::vector<Hit> hitsOf(const std::vector<std::uint8_t>& smf, bool snare) {
    std::vector<Hit> out;
    auto r = midi::noteEvents(smf);
    if (!r.ok()) return out;
    for (const auto& n : r.value())
        if ((n.pitch == kSnare) == snare)
            out.push_back({static_cast<int>(n.onset), static_cast<int>(n.end - n.onset), n.pitch, n.velocity, n.trackName});
    std::stable_sort(out.begin(), out.end(), [](const Hit& a, const Hit& b) { return a.start < b.start; });
    return out;
}

struct Place {
    int tick, loud;
};
// Exactly one snare hit per place, near it, with the written loudness within the lane's spread of 3.
bool playsExactly(const std::vector<Hit>& hits, const std::vector<Place>& places) {
    if (hits.size() != places.size()) return false;
    for (std::size_t i = 0; i < hits.size(); ++i)
        if (std::abs(hits[i].start - places[i].tick) > 3 || std::abs(hits[i].vel - places[i].loud) > 3) return false;
    return true;
}
const std::vector<Place> kVerse = {{480, 120}, {1440, 120}, {2400, 120}, {3360, 120}};
std::vector<Place> kitPlaces() {
    std::vector<Place> out;
    for (int bar = 0; bar < 3; ++bar)
        for (const Place& p : {Place{480, 120}, Place{840, 40}, Place{1440, 120}, Place{1800, 40}}) out.push_back({bar * 1920 + p.tick, p.loud});
    return out;
}

const Diagnostic* findCode(const std::vector<Diagnostic>& fs, const std::string& code) {
    for (const auto& d : fs)
        if (d.code == code) return &d;
    return nullptr;
}
bool contains(const Diagnostic* d, const std::string& part) { return d && d->message.find(part) != std::string::npos; }

// The steps a note lists: "SECTION bar B step S (L lost, K stays)" as "SECTION/B/S".
std::set<std::string> listedSteps(const std::vector<Diagnostic>& findings, int& notes) {
    std::set<std::string> out;
    notes = 0;
    for (const auto& d : findings) {
        if (d.code != kNote) continue;
        ++notes;
        std::istringstream in(d.message);
        std::string word, section, bar;
        while (in >> word) {
            if (word == "section") in >> section;
            else if (word == "bar") in >> bar;
            else if (word == "step") {
                in >> word;
                out.insert(section + "/" + bar + "/" + word);
            }
        }
    }
    return out;
}

int louderMode(const fs::path& dir) {
    for (const auto d : {Dialect::Funk, Dialect::Industrial})
        for (const std::string head : {"", "CHART 2\n", "CHART 3\n"})
            for (const char* file : {"funk.loud_first.mgchart", "funk.soft_first.mgchart"})
                for (int seed = 1; seed <= kSeeds; ++seed) {
                    const std::string text = withSeed(head + slurp(dir / file), seed);
                    const auto hits = hitsOf(midiOf(withLine(text), d), true);
                    if (!playsExactly(hits, kVerse)) std::printf("%s seed %d %s: %d snare hits\n", file, seed, head.c_str(), static_cast<int>(hits.size()));
                    CK(playsExactly(hits, kVerse));
                }
    // the loudness that counts is the written one after vel= and fade=: here the accent is the softer hit
    const std::vector<std::pair<std::string, std::vector<Place>>> uses = {
        {"1-2 accent vel=-100, ghost", {{480, 40}, {1440, 40}, {2400, 40}, {3360, 40}}},
        {"1-2 accent fade=20>20, ghost", {{480, 40}, {1440, 40}, {2400, 40}, {3360, 40}}},
        {"1-2 accent, ghost vel=85", {{480, 125}, {1440, 125}, {2400, 125}, {3360, 125}}}};
    for (const auto& [use, places] : uses)
        for (int seed = 1; seed <= kSeeds; ++seed) {
            const std::string text = withSeed(replaced(slurp(dir / "funk.loud_first.mgchart"), "1-2 accent, ghost", use), seed);
            CK(playsExactly(hitsOf(midiOf(withLine(text), Dialect::Funk), true), places));
        }
    int changed = 0;
    for (int seed = 1; seed <= kSeeds; ++seed) {
        const std::string text = withSeed(slurp(dir / "industrial.kit.mgchart"), seed);
        const auto with = midiOf(withLine(text), Dialect::Industrial), without = midiOf(text, Dialect::Industrial);
        CK(playsExactly(hitsOf(with, true), kitPlaces()));
        CK(!hitsOf(with, false).empty() && hitsOf(with, false) == hitsOf(without, false));  // kick and hats: every draw as before
        changed += with != without;
    }
    CK(changed > 0);
    // equal loudness: the hit placed first stays with its own length, whatever SEED draws; the softer third never does
    const std::vector<std::pair<std::string, int>> orders = {{"1-2 long, short, soft", 240}, {"1-2 short, long, soft", 120}, {"1-2 soft, short, long", 120}};
    for (const auto& [order, length] : orders)
        for (int seed = 1; seed <= kSeeds; ++seed) {
            const auto hits = hitsOf(midiOf(withLine(withSeed(replaced(slurp(dir / "funk.equal.mgchart"), "1-2 long, short, soft", order), seed)), Dialect::Funk), true);
            CK(playsExactly(hits, {{480, 90}, {1440, 90}, {2400, 90}, {3360, 90}}));
            for (const auto& h : hits) CK(h.length == length);
        }
    return 0;
}

int flamMode(const fs::path& dir) {
    const std::vector<Place> both = {{480, 120}, {504, 40}, {1440, 120}, {1464, 40}, {2400, 120}, {2424, 40}, {3360, 120}, {3384, 40}};
    const std::vector<std::pair<std::string, Dialect>> readings = {{"", Dialect::Funk}, {"CHART 3\n", Dialect::Funk}, {"CHART 3\n", Dialect::Industrial}};
    for (const auto& [head, d] : readings)
        for (int seed = 1; seed <= kSeeds; ++seed) {
            const std::string text = withSeed(head + slurp(dir / "funk.flam.mgchart"), seed);
            const auto with = midiOf(withLine(text), d);
            CK(playsExactly(hitsOf(with, true), both));
            CK(with == midiOf(text, d));
            CK(!findCode(checkChart(text, d).findings, kNote) && !findCode(checkChart(withLine(text), d).findings, kNote));
        }
    // on the written grid (unison pairs, reports) the two rows are no meeting either
    ExpandOptions grid = exportOptions();
    grid.writtenGrid = true;
    auto g = compileChart(withLine(slurp(dir / "funk.flam.mgchart")), Dialect::Funk, grid);
    CK(g.ok());
    std::size_t snares = 0;
    for (const auto& l : g.value().song.lanes)
        if (l.info.code == "SNARE") snares = l.notes.size();
    CK(snares == 8);
    return 0;
}

int takeMode(const fs::path& dir) {
    for (int seed = 1; seed <= kSeeds; ++seed) {
        const std::string text = withLine(withSeed(slurp(dir / "funk.take.mgchart"), seed));
        const auto hits = hitsOf(midiOf(text, Dialect::Funk), true);
        CK(hits.size() == 1 && hits[0].start == 1860 && hits[0].length == 60 && hits[0].vel == 50);
        const ChartCheck c = checkChart(text, Dialect::Funk);  // the line HITS moves every line down by one
        int notes = 0;
        CK(c.accepted && listedSteps(c.findings, notes) == std::set<std::string>{"\"Two\"/1/1"} && notes == 1);
        const Diagnostic* d = findCode(c.findings, kNote);
        CK(d->severity == Severity::Note && d->span.line == 8);
        CK(contains(d, "the hit of line 8 is") && contains(d, "TAKE note of line 13") && contains(d, "(120 lost, 50 stays)") &&
           contains(d, "A TAKE note always stays."));
    }
    // a softer pattern hit gives way without a note
    const std::string soft = withLine(replaced(slurp(dir / "funk.take.mgchart"), "snare X...", "snare g..."));
    CK(hitsOf(midiOf(soft, Dialect::Funk), true).size() == 1 && !findCode(checkChart(soft, Dialect::Funk).findings, kNote));
    return 0;
}

int bytesMode(const fs::path& dir) {
    std::istringstream in(slurp(dir / "midi-golden.tsv"));
    std::string line;
    int rows = 0, refused = 0, bad = 0;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        std::istringstream cells(line);
        std::string file, dialect, seed, sha;
        cells >> file >> dialect >> seed >> sha;
        const auto d = dialectFromName(dialect);
        CK(d && !sha.empty());
        const auto smf = midiOf(withSeed(slurp(dir / file), std::atoi(seed.c_str())), *d);
        const std::string got = smf.empty() ? "refused" : sha256Hex(smf);
        if (got != sha) {
            ++bad;
            std::printf("%s seed %s: %s, before MG-4221 %s\n", file.c_str(), seed.c_str(), got.c_str(), sha.c_str());
        }
        ++rows;
        refused += sha == "refused";
    }
    CK(bad == 0);
    CK(rows == 140 && refused > 0 && refused < 20);
    return 0;
}

int countsMode(const fs::path& root) {
    std::vector<fs::path> files;
    for (const auto& e : fs::recursive_directory_iterator(root))
        if (e.is_regular_file() && e.path().extension() == ".mgchart") files.push_back(e.path());
    std::sort(files.begin(), files.end());
    int charts = 0, added = 0, bad = 0, apart = 0;
    for (const auto& f : files)
        for (const auto d : {Dialect::Funk, Dialect::Industrial}) {
            const std::string text = slurp(f);
            CheckOptions before;
            before.hits = false;
            const ChartCheck a = checkChart(text, d, before), b = checkChart(text, d);
            bool same = a.accepted == b.accepted && a.errors == b.errors && a.warnings == b.warnings && firstErrorText(a) == firstErrorText(b);
            std::vector<std::string> x, y;  // every older finding stays, in its place
            for (const auto& g : a.findings) x.push_back(g.code + g.text());
            for (const auto& g : b.findings) {
                if (g.code != kNote) {
                    y.push_back(g.code + g.text());
                    continue;
                }
                ++added;
                same = same && g.severity == Severity::Note;
            }
            same = same && x == y && !findCode(a.findings, kNote);
            // check-corpus: a CHART 1 chart keeps the note count it had before MG-4187 and MG-4221; the new notes stand apart
            CheckOptions older;
            older.marks = false;
            const int today = b.version == 1 ? checkChart(text, d, older).notes : b.notes;
            CorpusManifestRow row;
            row.row.id = "funk-101";
            row.row.dialect = dialectName(d);
            row.row.rawReply = row.row.effectiveSource = pathToUtf8(f);
            row.rawFrom = "source";
            const CheckCorpusRow counted = checkCorpusSong(row);
            for (const CheckSide* s : {&counted.raw, &counted.source}) same = same && s->notes == today && s->marksNotes == b.notes - today;
            if (b.version == 1 && findCode(b.findings, kNote)) ++apart;
            if (!same) {
                ++bad;
                std::printf("%s (%s): the check's result differs\n", f.generic_string().c_str(), dialectName(d));
            }
            ++charts;
        }
    std::printf("chart_louder_hit_check counts: %d charts, %d notes added\n", charts, added);
    CK(bad == 0);
    CK(charts >= 100 && added > 0 && apart > 0);
    return 0;
}

int noteMode(const fs::path& dir) {
    int withLoss = 0, withoutLoss = 0;
    const auto missing = [](const std::vector<Hit>& hits, const std::vector<Place>& places) {
        std::set<std::string> out;
        for (const auto& p : places) {
            if (p.loud < 80) continue;
            for (const auto& h : hits)
                if (std::abs(h.start - p.tick) <= 3 && h.vel < 80) {
                    const int bar = p.tick / 1920, step = p.tick % 1920 / 120 + 1;
                    out.insert((bar == 2 ? "\"Chorus\"/1/" : "\"Verse\"/" + std::to_string(bar + 1) + "/") + std::to_string(step));
                }
        }
        return out;
    };
    struct Case {
        const char* file;
        Dialect dialect;
        std::vector<Place> places;
        int loudLine, softLine;
    };
    for (const Case& k : {Case{"funk.loud_first.mgchart", Dialect::Funk, kVerse, 7, 9}, Case{"funk.soft_first.mgchart", Dialect::Funk, kVerse, 7, 9},
                          Case{"industrial.kit.mgchart", Dialect::Industrial, kitPlaces(), 8, 11}})
        for (int seed = 1; seed <= kSeeds; ++seed) {
            const std::string text = withSeed(slurp(dir / k.file), seed);
            const auto lost = missing(hitsOf(midiOf(text, k.dialect), true), k.places);
            const ChartCheck c = checkChart(text, k.dialect);
            int notes = 0;
            const auto listed = listedSteps(c.findings, notes);
            if (listed != lost) std::printf("%s seed %d: %d listed, %d missing\n", k.file, seed, static_cast<int>(listed.size()), static_cast<int>(lost.size()));
            CK(listed == lost && c.accepted && notes == (lost.empty() ? 0 : 1));
            ++(lost.empty() ? withoutLoss : withLoss);
            const Diagnostic* d = findCode(c.findings, kNote);
            if (d) {
                CK(d->severity == Severity::Note && d->phase == Phase::Check && d->span.line == k.loudLine && d == &c.findings.back());
                CK(contains(d, "lane SNARE, snare: the hit of line " + std::to_string(k.loudLine) + " is not in the MIDI") &&
                   contains(d, "softer hit of line " + std::to_string(k.softLine)) && contains(d, "at " + std::to_string(lost.size()) + " step(s)") &&
                   contains(d, "(120 lost, 40 stays)") && !contains(d, "HITS"));  // no text asks for the line (FR-009)
            }
            CK(!findCode(checkChart(withLine(text), k.dialect).findings, kNote));
        }
    CK(withLoss > 0 && withoutLoss > 0);
    // more than two hits: every louder lost hit is named by its line
    int three = 0;
    for (int seed = 1; seed <= kSeeds; ++seed) {
        const std::string text = withSeed(slurp(dir / "funk.equal.mgchart"), seed);
        const auto hits = hitsOf(midiOf(text, Dialect::Funk), true);
        const bool soft = std::any_of(hits.begin(), hits.end(), [](const Hit& h) { return h.vel < 80; });
        const ChartCheck c = checkChart(text, Dialect::Funk);
        const Diagnostic* d = findCode(c.findings, kNote);
        CK((d != nullptr) == soft);
        if (d) CK(contains(d, "the hits of lines 7 and 9 are not") && contains(d, "softer hit of line 11") && contains(d, "(90 and 90 lost, 70 stays)"));
        three += soft;
    }
    CK(three > 0);
    // a TAKE note that stays today
    const ChartCheck t = checkChart(slurp(dir / "funk.take.mgchart"), Dialect::Funk);
    CK(t.accepted && contains(findCode(t.findings, kNote), "TAKE note of line 12"));
    // the rules version of the check, and the check from before
    CheckOptions before;
    before.hits = false;
    const std::string text = slurp(dir / "funk.loud_first.mgchart");
    CK(findCode(checkChart(text, Dialect::Funk).findings, kNote) && !findCode(checkChart(text, Dialect::Funk, before).findings, kNote));
    CK(std::string(checkChart(text, Dialect::Funk).rules()) == "mgchart-check/16" && std::string(checkChart(text, Dialect::Funk, before).rules()) == "mgchart-check/10");
    return 0;
}

int lineMode(const fs::path& dir) {
    const std::string base = slurp(dir / "funk.loud_first.mgchart");
    const auto codeAt = [](const std::string& text, int at, bool hits) {
        CheckOptions o;
        o.hits = hits;
        for (const auto& f : checkChart(text, Dialect::Funk, o).findings)
            if (!f.songLevel && f.span.line == at && f.severity == Severity::Error) return f.code;
        return std::string();
    };
    for (const auto d : {Dialect::Funk, Dialect::Industrial})
        for (const std::string head : {"", "CHART 2\n", "CHART 3\n"}) {
            const ChartDocument doc = readChart(head + withLine(base), d);
            CK(doc.hitsLouder && std::none_of(doc.problems.begin(), doc.problems.end(), [](const Diagnostic& p) { return p.severity == Severity::Error; }));
            CK(!readChart(head + base, d).hitsLouder);
            CK(!readChart(head + withLine(base), d, {.hitsLine = false}).hitsLouder);
        }
    const auto once = midiOf(withLine(base), Dialect::Funk);
    CK(!once.empty() && once != midiOf(base, Dialect::Funk));
    CK(midiOf(withLine(withLine(base)), Dialect::Funk) == once);
    CK(midiOf(replaced(base, "\nTEMPO", "\nHITS   louder  # the accent stays\nTEMPO"), Dialect::Funk) == once);
    CK(midiOf("HITS louder\n" + base, Dialect::Funk) == once);
    // another word, no word, more words: an error that names the known one, and no MIDI
    for (const char* wrong : {"HITS softer", "HITS", "HITS louder now", "HITS Louder"}) {
        const std::string text = replaced(base, "\nTEMPO", std::string("\n") + wrong + "\nTEMPO");
        const ChartCheck c = checkChart(text, Dialect::Funk);
        CK(!c.accepted && codeAt(text, 2, true) == "chart.syntax.option" && contains(findCode(c.findings, "chart.syntax.option"), "known: louder"));
        CK(midiOf(text, Dialect::Funk).empty());
    }
    // inside a pattern or section it is the unknown line it was
    for (const char* place : {"\nsnare ....g", "\n1-2 accent"}) {
        const std::string text = replaced(base, place, std::string("\nHITS louder") + place);
        const int at = place[1] == 's' ? 9 : 11;
        CK(!readChart(text, Dialect::Funk).hitsLouder && !codeAt(text, at, true).empty() && codeAt(text, at, true) == codeAt(text, at, false));
    }
    // a record from before the feature is read as it was: the line belongs to no pattern
    CK(codeAt(withLine(base), 2, false) == "chart.syntax.outside" && codeAt(withLine(base), 2, true).empty());
    ExpandOptions older = exportOptions();
    older.hitsLine = false;
    auto o = compileChart(withLine(base), Dialect::Funk, older);
    CK(!o.ok() || std::any_of(o.value().doc.problems.begin(), o.value().doc.problems.end(), [](const Diagnostic& p) { return p.severity == Severity::Error; }));
    // melody lanes stay as they are
    for (int seed = 1; seed <= kSeeds; ++seed) {
        const std::string text = withSeed(slurp(dir / "funk.melody.mgchart"), seed);
        CK(!midiOf(text, Dialect::Funk).empty() && midiOf(withLine(text), Dialect::Funk) == midiOf(text, Dialect::Funk));
        CK(!findCode(checkChart(text, Dialect::Funk).findings, kNote));
    }
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(chart_louder_hit_check, int argc, char** argv) {
    CK(argc >= 3);
    const std::string mode = argv[1];
    const fs::path root = argv[2], dir = root / "chart_hits";
    int rc = 1;
    if (mode == "louder") rc = louderMode(dir);
    else if (mode == "flam") rc = flamMode(dir);
    else if (mode == "take") rc = takeMode(dir);
    else if (mode == "bytes") rc = bytesMode(dir);
    else if (mode == "counts") rc = countsMode(root);
    else if (mode == "note") rc = noteMode(dir);
    else if (mode == "line") rc = lineMode(dir);
    else std::printf("chart_louder_hit_check: unknown mode %s\n", mode.c_str());
    if (rc == 0) std::printf("chart_louder_hit_check %s: OK\n", mode.c_str());
    return rc;
}
