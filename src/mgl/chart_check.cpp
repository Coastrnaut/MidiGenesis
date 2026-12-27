// MG-3593 (design v2 F1): chart_check over MG Chart text, the lane manifest hook and the corpus check table.
#include "midigenesis/mgl/chart_check.h"

#include <algorithm>
#include <cstdlib>
#include <map>
#include <set>
#include <utility>

#include "midigenesis/core/lanes.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/lane_export.h"
#include "midigenesis/mgl/chart_text.h"

namespace mg::chart {

const LaneCapability* LaneManifest::find(std::string_view lane) const {
    for (const auto& l : lanes)
        if (l.lane == lane) return &l;
    return nullptr;
}

namespace {

Diagnostic finding(const ChartDocument& doc, int line, Phase phase, std::string code, Severity severity, std::string message) {
    Diagnostic d;
    d.phase = phase;
    d.code = std::move(code);
    d.severity = severity;
    d.message = std::move(message);
    if (line > 0 && static_cast<std::size_t>(line) <= doc.lines.size()) {
        d.span = statementSpan(doc, line);
        d.excerpt = py::firstChars(py::strip(doc.lines[static_cast<std::size_t>(line - 1)]), 90);
    } else {
        d.songLevel = true;
    }
    return d;
}

// "line N: Kind: message" -> N; 0 when the fatal text carries no line.
int fatalLine(const std::string& fatal) {
    if (fatal.rfind("line ", 0) != 0) return 0;
    int n = 0;
    for (std::size_t i = 5; i < fatal.size() && fatal[i] >= '0' && fatal[i] <= '9'; ++i) n = n * 10 + (fatal[i] - '0');
    return n;
}

// The written event of a built note's event id "<pattern>#<n>".
const WrittenEvent* writtenEvent(const ChartDocument& doc, const std::string& eventId) {
    const auto hash = eventId.rfind('#');
    if (hash == std::string::npos) return nullptr;
    const Pattern* p = doc.pattern(std::string_view(eventId).substr(0, hash));
    if (!p) return nullptr;
    for (const auto& e : p->events)
        if (e.id == eventId) return &e;
    return nullptr;
}

std::string pitchName(int p) {
    static const char* n[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    return std::string(n[((p % 12) + 12) % 12]) + std::to_string(p / 12 - 1);
}

struct Cap {
    std::optional<int> low, high;
    std::optional<std::vector<std::string>> articulations;
};

void rangeAndArticulation(const ChartDocument& doc, const BuiltSong& song, const std::map<std::size_t, Cap>& caps, ChartCheck& out) {
    int lanesUsed = 0, lanesKnown = 0, lanesHalf = 0;  // known: both bounds; half: one bound (only that side is checked)
    for (std::size_t li = 0; li < song.lanes.size(); ++li) {
        const auto& lane = song.lanes[li];
        if (lane.notes.empty()) continue;
        ++lanesUsed;
        const auto it = caps.find(li);
        if (it == caps.end() || (!it->second.low && !it->second.high)) continue;
        ++(it->second.low && it->second.high ? lanesKnown : lanesHalf);
        const Cap& cap = it->second;
        std::set<std::pair<int, int>> seen;  // (line, pitch): one finding per written line and pitch
        for (const auto& n : lane.notes) {
            const bool low = cap.low && n.pitch < *cap.low, high = cap.high && n.pitch > *cap.high;
            if (!low && !high) continue;
            const WrittenEvent* w = n.eventId.empty() ? nullptr : writtenEvent(doc, n.eventId);
            const int line = w ? w->line : 0;
            if (!seen.insert({line, n.pitch}).second) continue;
            std::string why = "lane " + lane.info.code + " plays " + pitchName(n.pitch) + ", " +
                              (low ? "below its lowest playable " + pitchName(*cap.low) : "above its highest playable " + pitchName(*cap.high));
            if (!w) why += " (derived or layered note)";
            out.findings.push_back(finding(doc, line, Phase::Check, "chart.lane.out_of_range", Severity::Error, why));
        }
    }
    const DialectInfo& info = dialectInfo(doc.dialect);
    for (const auto& p : doc.patterns) {
        if (p.kind == "drums" || p.kind == "anvil") continue;
        const int li = info.laneIndex(p.part);
        const auto it = li < 0 ? caps.end() : caps.find(static_cast<std::size_t>(li));
        if (it == caps.end() || !it->second.articulations) continue;
        const auto& arts = *it->second.articulations;
        std::set<std::pair<int, std::string>> seen;
        for (const auto& e : p.events) {
            if (std::find(arts.begin(), arts.end(), e.voice) != arts.end()) continue;
            if (!seen.insert({e.line, e.voice}).second) continue;
            out.findings.push_back(finding(doc, e.line, Phase::Check, "chart.lane.articulation", Severity::Error,
                                           "lane " + p.part + " has no '" + e.voice + "' articulation in kit " + out.kitRevision));
        }
    }
    out.range = lanesUsed == 0 || lanesKnown + lanesHalf == 0 ? "unassessed" : lanesKnown == lanesUsed ? "assessed" : "partial";
}

// FR-004: the lane hook. Capabilities from the manifest (by lane reference) and from the layout (through the lane
// export's part-to-lane rule); for a lane both name, the manifest wins for each field it names. Only proven violations are errors.
void laneChecks(const ChartDocument& doc, const BuiltSong& song, const CheckOptions& o, ChartCheck& out) {
    const Composition score = toComposition(song, doc);
    const DialectInfo& info = dialectInfo(doc.dialect);
    std::map<std::size_t, Cap> caps;
    if (o.layout) {
        auto ls = exporter::buildLaneSong(score, *o.layout);
        if (!ls.ok()) {
            out.findings.push_back(finding(doc, 0, Phase::Check, "chart.lane.layout", Severity::Warning,
                                           "the lane layout cannot place this chart: " + ls.error().code + ": " + ls.error().message));
        } else {
            for (const auto& part : ls.value().parts) {
                if (part.number == 0 || part.number > song.lanes.size() || part.lanes.size() != 1) continue;  // one lane, or unknown
                for (const auto& t : ls.value().lanes)
                    if (t.number == part.lanes[0].first && t.range && !t.extra)
                        caps[part.number - 1] = Cap{t.range->first, t.range->second, std::nullopt};
            }
        }
        out.laneManifestVersion = std::string(exporter::kLayoutSchema) + "/" + std::to_string(exporter::kLayoutVersion);
        out.kitRevision = o.layout->name;
    }
    if (o.lanes) {
        for (const auto& c : o.lanes->lanes) {
            int li = info.laneIndex(c.lane);
            if (li < 0) {
                auto r = findLane(score, c.lane);
                if (!r.ok()) {
                    out.findings.push_back(finding(doc, 0, Phase::Check, "chart.lane.unresolved", Severity::Warning,
                                                   "lane manifest: " + r.error().code + ": " + r.error().message));
                    continue;
                }
                li = static_cast<int>(r.value());
            }
            Cap& cap = caps[static_cast<std::size_t>(li)];  // the manifest wins only for the fields it names (a layout range stays)
            if (c.low) cap.low = c.low;
            if (c.high) cap.high = c.high;
            if (c.articulations) cap.articulations = c.articulations;
        }
        out.laneManifestVersion = o.lanes->version;
        out.kitRevision = o.lanes->kitRevision;
    }
    rangeAndArticulation(doc, song, caps, out);
}

}  // namespace

std::vector<std::string> bassLanes(Dialect d) {
    if (d == Dialect::Funk) return {"BASS", "SYNB"};
    return {"BASS", "SUB", "SEQ"};
}

namespace {

constexpr int kStep = 120;  // the builder's ticks per sixteenth

struct Bar {
    int start = 0, length = 0, num = 4, section = 0, inSection = 0;
};
// Every bar of the song in order, in the builder's ticks (480 to a quarter).
std::vector<Bar> barsOf(const ChartDocument& doc) {
    std::vector<Bar> bars;
    int t = 0;
    for (std::size_t si = 0; si < doc.sections.size(); ++si) {
        const auto& s = doc.sections[si];
        for (int i = 0; i < s.bars; ++i) {
            const Metre& m = s.metres[static_cast<std::size_t>(i)];
            const int len = stepsIn(m) * kStep;
            bars.push_back({t, len, m.num, static_cast<int>(si), i});
            t += len;
        }
    }
    return bars;
}

// MG-3599 (design v2 F4): per section and bass lane, the notes on a strong beat (bar start, and the middle of a
// four-beat bar: the harmony metrics' rule) under a declared chord, and how many are chord tones. Observations only
// (severity note): never an error, never a gate. A note within half a sixteenth plus the lane's looseness of the beat
// counts as on it, so the seed does not change the result.
void chordFit(const ChartDocument& doc, const BuiltSong& song, ChartCheck& out) {
    constexpr int kPpq = 480;  // the builder's ticks per quarter
    for (const auto& s : doc.sections)
        if (!s.chords.empty()) ++out.summary.sectionsWithChords;
    const std::vector<Bar> bars = barsOf(doc);
    if (bars.empty()) return;
    for (const auto& code : bassLanes(doc.dialect)) {
        const BuiltLane* lane = nullptr;
        for (const auto& l : song.lanes)
            if (l.info.code == code) lane = &l;
        if (!lane) continue;
        const int tolerance = kStep / 2 + lane->info.loose;
        struct Acc {
            int strong = 0, tones = 0;
            std::vector<std::string> misses;
        };
        std::map<int, Acc> bySection;
        for (const auto& n : lane->notes) {
            // the bar whose start is at or before the note (allowing a note slightly early for the next bar)
            auto it = std::upper_bound(bars.begin(), bars.end(), n.start + tolerance, [](int x, const Bar& b) { return x < b.start; });
            if (it == bars.begin()) continue;
            const Bar& b = *(it - 1);
            const int off = n.start - b.start;
            const bool first = std::abs(off) <= tolerance;
            const bool middle = b.num == 4 && 2 * kPpq < b.length && std::abs(off - 2 * kPpq) <= tolerance;
            if (!first && !middle) continue;
            const auto& sec = doc.sections[static_cast<std::size_t>(b.section)];
            const DeclaredChord* chord = nullptr;
            for (const auto& c : sec.chords)
                if (c.a <= b.inSection && b.inSection <= c.b) chord = &c;
            if (!chord) continue;
            Acc& a = bySection[b.section];
            ++a.strong;
            if (chord->tone(n.pitch)) ++a.tones;
            else
                a.misses.push_back("bar " + std::to_string(b.inSection + 1) + (first ? " beat 1 " : " beat 3 ") + pitchName(n.pitch) + " under " +
                                   chord->symbol);
        }
        for (const auto& [si, a] : bySection) {
            const auto& sec = doc.sections[static_cast<std::size_t>(si)];
            std::string msg = "chord fit (observation): section \"" + sec.name + "\" lane " + code + ": " + std::to_string(a.strong) +
                              " strong-beat notes, " + std::to_string(a.tones) + " on chord tones";
            if (!a.misses.empty()) {
                msg += "; not on a chord tone: ";
                for (std::size_t i = 0; i < a.misses.size() && i < 8; ++i) msg += (i ? ", " : "") + a.misses[i];
                if (a.misses.size() > 8) msg += " and " + std::to_string(a.misses.size() - 8) + " more";
            }
            out.findings.push_back(finding(doc, sec.line, Phase::Check, "chart.check.chord_fit", Severity::Note, msg));
            ++out.summary.chordFitObserved;
        }
    }
}

// "7", "7 and 8", "7, 8 and 9"
std::string andList(const std::vector<int>& v) {
    std::string out;
    for (std::size_t i = 0; i < v.size(); ++i) out += (i == 0 ? "" : i + 1 == v.size() ? " and " : ", ") + std::to_string(v[i]);
    return out;
}

// MG-4221: one note for each drum, louder lost line(s) and staying line, with every step where the softer hit is in the MIDI of
// the chart's SEED and the louder one is not. Notes only, last in the list; docs/mgl/chart.md names the line that prevents
// it, this text doesn't (the owner has approved no text that asks for it).
void louderHitNotes(const ChartDocument& doc, const BuiltSong& song, ChartCheck& out) {
    const std::vector<Bar> bars = barsOf(doc);
    if (bars.empty() || doc.ppq != 480) return;  // another PPQ holds TAKE notes only, which always stay
    struct Group {
        const LouderHitLost* first;
        std::vector<int> lines;
        std::string steps;
        int count = 0, section = -1;
    };
    const std::vector<LouderHitLost> all = louderHitsLost(song, doc.dialect);
    std::vector<Group> groups;
    for (const auto& l : all) {
        std::vector<int> lines, loud;
        for (const auto& h : l.lost) {
            if (std::find(lines.begin(), lines.end(), h.line) == lines.end()) lines.push_back(h.line);
            loud.push_back(h.loud);
        }
        std::sort(lines.begin(), lines.end());
        auto g = std::find_if(groups.begin(), groups.end(), [&](const Group& x) {
            return x.first->lane == l.lane && x.first->pitch == l.pitch && x.first->take == l.take && x.first->stays.line == l.stays.line && x.lines == lines;
        });
        if (g == groups.end()) g = groups.insert(groups.end(), Group{&l, lines, {}, 0, -1});
        const double at = l.lost.front().written;
        auto it = std::upper_bound(bars.begin(), bars.end(), at, [](double x, const Bar& b) { return x < b.start; });
        const Bar& b = it == bars.begin() ? bars.front() : *(it - 1);
        g->steps += g->count++ ? ", " : "";
        if (g->section != b.section) g->steps += "section \"" + doc.sections[static_cast<std::size_t>(b.section)].name + "\" ";
        g->section = b.section;
        g->steps += "bar " + std::to_string(b.inSection + 1) + " step " + py::formatG((at - b.start) / kStep + 1) + " (" + andList(loud) + " lost, " +
                    std::to_string(l.stays.loud) + " stays)";
    }
    for (const auto& g : groups) {
        const LouderHitLost& l = *g.first;
        std::string drum = "pitch " + std::to_string(l.pitch);
        for (const auto& [name, pitch] : dialectInfo(doc.dialect).drums)
            if (pitch == l.pitch) {
                drum = name;
                break;
            }
        const bool one = g.lines.size() == 1;
        std::string msg = "lane " + l.lane + ", " + drum + ": the hit" + (one ? " of line " : "s of lines ") + andList(g.lines) +
                          (one ? " is" : " are") + " not in the MIDI because the softer " + (l.take ? "TAKE note" : "hit") + " of line " +
                          std::to_string(l.stays.line) + " at the same place stays, at " + std::to_string(g.count) + " step(s): " + g.steps + ". ";
        msg += l.take ? "A TAKE note always stays."
                      : "The small random timing shift of SEED decides which one stays. To keep the louder one, leave the softer one out there.";
        out.findings.push_back(finding(doc, g.lines.front(), Phase::Check, "chart.note.louder_hit_lost", Severity::Note, msg));
    }
}

}  // namespace

const std::vector<CheckRulesVersion>& checkRulesVersions() {
    static const std::vector<CheckRulesVersion> v = {
        {"mgchart-check/3", 1, false, false, false}, {"mgchart-check/4", 2, false, false, false}, {"mgchart-check/6", 3, false, false, false},
        {"mgchart-check/7", 1, true, false, false},  {"mgchart-check/8", 2, true, false, false},  {"mgchart-check/9", 3, true, false, false},
        {"mgchart-check/10", 1, false, true, false}, {"mgchart-check/11", 2, false, true, false}, {"mgchart-check/12", 3, false, true, false},
        {"mgchart-check/13", 1, true, true, false},  {"mgchart-check/14", 2, true, true, false},  {"mgchart-check/15", 3, true, true, false},
        {kCheckRules, 1, false, true, true},         {kCheckRulesV2, 2, false, true, true},       {kCheckRulesV3, 3, false, true, true},
        {kCheckRulesFilled, 1, true, true, true},    {kCheckRulesFilledV2, 2, true, true, true},  {kCheckRulesFilledV3, 3, true, true, true}};
    return v;
}

const CheckRulesVersion* findCheckRules(std::string_view id) {
    for (const auto& r : checkRulesVersions())
        if (id == r.id) return &r;
    return nullptr;
}

bool rulesFillDrumRows(std::string_view rules) {
    const CheckRulesVersion* r = findCheckRules(rules);
    return r && r->fillsDrumRows;
}

const char* ChartCheck::rules() const {
    const int v = version >= 3 ? 3 : version == 2 ? 2 : 1;
    for (const auto& r : checkRulesVersions())
        if (r.chartVersion == v && r.fillsDrumRows == newDrumRule && r.marks == marks && r.hits == hits) return r.id;
    return kCheckRules;  // not reached: checkChart sets hits only with marks, and the table has every other combination
}

namespace {

// MG-4188: the lines a chart.velocity.not_carried finding lists ("line(s) 8, 9 and 12 play at 100"); its own line when
// the wording is not found.
std::vector<int> listedLines(const Diagnostic& d) {
    std::vector<int> out;
    const auto a = d.message.find("line(s) ");
    const auto b = d.message.find(" play at 100");
    if (a != std::string::npos && b != std::string::npos && b > a) {
        int value = -1;
        for (std::size_t i = a + 8; i <= b; ++i) {
            const char ch = i < b ? d.message[i] : ' ';
            if (ch >= '0' && ch <= '9') value = (value < 0 ? 0 : value * 10) + (ch - '0');
            else if (value >= 0) out.push_back(value), value = -1;
        }
    }
    if (out.empty()) out.push_back(d.span.line);
    return out;
}

bool controlUnit(const std::string& code) {
    return code == "chart.control.outside" || code == "chart.control.ramp_past_end" || code == "chart.velocity.rest_only";
}

// MG-4188 (reader V 4188-5): on a G line, the names after the colon that carry one of `marks`; a single name stands for every
// hit of the line. The reader keeps no marks on guitar mute hits (x and X), so the events cannot tell. Not a G line: none.
std::optional<int> markedGridNames(const ChartDocument& doc, int line, const std::string& marks, int hits) {
    if (line < 1 || static_cast<std::size_t>(line) > doc.lines.size()) return std::nullopt;
    const std::string text = py::strip(py::cutComment(doc.lines[static_cast<std::size_t>(line - 1)]));
    if (text.rfind("G ", 0) != 0) return std::nullopt;
    const auto parts = py::partition(std::string_view(text).substr(2), ":");
    if (parts.sep.empty()) return std::nullopt;
    std::vector<std::string> names;
    try {
        names = py::tokens(py::expandRepeats(py::replaceAll(parts.tail, "|", " ")));
    } catch (const py::PyError&) {
        return std::nullopt;
    }
    int marked = 0;
    for (const auto& n : names)
        if (py::partition(n, "*").head.find_first_of(marks) != std::string::npos) ++marked;
    return names.size() == 1 ? marked * hits : marked;
}

// The written notes a remark on `line` concerns: for a mark code the notes on the line that carry the mark, else every
// note written on the line; a line with no notes (a PAT line) counts the notes of the pattern defined there.
int notesOn(const ChartDocument& doc, int line, const std::string& code) {
    const std::string marks = code == "chart.mark.short_ignored" ? "'" : code == "chart.mark.exact_ignored" ? "!'" : "";
    int onLine = 0, marked = 0;
    for (const auto& p : doc.patterns)
        for (const auto& e : p.events) {
            // a copy (PAT b = a) takes over its base's events with their lines: count each written note once, in its base
            if (e.line != line || e.line < p.line) continue;
            ++onLine;
            if (!marks.empty() && e.marks.find_first_of(marks) != std::string::npos) ++marked;
        }
    if (!marks.empty())
        if (const auto grid = markedGridNames(doc, line, marks, onLine); grid && *grid > 0) return *grid;
    if (!marks.empty() && marked > 0) return marked;
    if (onLine > 0) return onLine;
    for (const auto& p : doc.patterns)
        if (p.line == line) return static_cast<int>(p.events.size());
    return 0;
}

std::vector<UnplayedCount> unplayedCounts(const ChartDocument& doc, const std::vector<Diagnostic>& findings) {
    std::vector<UnplayedCount> out;
    for (const auto& f : findings) {
        if (!isUnplayedControlCode(f.code)) continue;
        auto it = std::find_if(out.begin(), out.end(), [&](const UnplayedCount& u) { return u.code == f.code; });
        if (it == out.end()) {
            out.push_back({f.code, {}, 0, controlUnit(f.code) ? "controls" : "notes"});
            it = out.end() - 1;
        }
        const std::vector<int> lines = f.code == "chart.velocity.not_carried" ? listedLines(f) : std::vector<int>{f.span.line};
        for (const int l : lines) {
            it->count += it->unit == "controls" ? 1 : notesOn(doc, l, f.code);
            if (std::find(it->lines.begin(), it->lines.end(), l) == it->lines.end()) it->lines.push_back(l);
        }
    }
    for (auto& u : out) std::sort(u.lines.begin(), u.lines.end());
    return out;
}

}  // namespace

std::string UnplayedCount::message() const {
    std::string where;
    for (std::size_t i = 0; i < lines.size(); ++i) where += (i ? ", " : "") + std::to_string(lines[i]);
    return std::to_string(count) + " " + unit + " on line(s) " + where;
}

ChartCheck checkChart(std::string_view text, Dialect dialect, const CheckOptions& options) {
    ChartCheck out;
    out.dialect = dialect;
    out.hits = options.marks && options.hits;  // MG-4221: every version with it has MG-4187's notes too
    ChartDocument doc = readChart(text, dialect, {options.wholeDrumRows, out.hits});
    out.filledRows = doc.filledRows;
    out.newDrumRule = doc.newDrumRule;
    out.marks = options.marks;
    std::optional<BuiltSong> song;
    if (!doc.fatal.empty()) {
        out.findings = doc.problems;
        out.findings.push_back(finding(doc, fatalLine(doc.fatal), Phase::Read, "chart.fatal", Severity::Error,
                                       "the builder stops while reading: " + doc.fatal));
    } else {
        auto built = expandChart(doc, {});
        out.findings = doc.problems;  // reading, then the expansion's remarks
        if (built.ok()) song = std::move(built).take();
        // MG-3620: an unknown CHART version is already reported once, at its line (chart.version.unknown)
        else if (built.error().code != "chart.expand.incompatible_reader")
            out.findings.push_back(finding(doc, 0, Phase::Expand, built.error().code, Severity::Error, built.error().message));
    }
    if (!options.marks)  // MG-4187: a check as before it leaves out the expander's two notes
        out.findings.erase(std::remove_if(out.findings.begin(), out.findings.end(), [](const Diagnostic& d) { return isMarksNoteCode(d.code); }),
                           out.findings.end());
    mergeReaderDiagnostics(readerDiagnostics(doc, options.marks), out.findings);  // MG-3620: empty after a fatal reading
    if (song && (options.lanes || options.layout)) laneChecks(doc, *song, options, out);
    out.version = doc.version;
    if (song && doc.version >= 2) chordFit(doc, *song, out);
    if (song && out.hits) louderHitNotes(doc, *song, out);
    for (const auto& f : out.findings) {
        if (f.severity == Severity::Error) ++out.errors;
        else if (f.severity == Severity::Warning) ++out.warnings;
        else ++out.notes;
    }
    out.accepted = out.errors == 0;
    out.summary.patterns = static_cast<int>(doc.patterns.size());
    out.summary.sections = static_cast<int>(doc.sections.size());
    for (const auto& s : doc.sections) out.summary.bars += s.bars;
    out.summary.finished = doc.finished;
    out.unplayed = unplayedCounts(doc, out.findings);  // MG-4188
    if (song)
        for (const auto& l : song->lanes)
            if (!l.notes.empty()) out.summary.lanesUsed.push_back(l.info.code);
    return out;
}

std::string firstErrorText(const ChartCheck& check) {
    for (const auto& f : check.findings)
        if (f.severity == Severity::Error) return f.code + "@" + std::to_string(f.songLevel ? 0 : f.span.line);
    return {};
}

Json checkJson(const ChartCheck& c) {
    Json j = Json::object();
    j["schema"] = kCheckSchema;
    j["rules"] = c.rules();
    j["timing"] = kTimingRules;
    j["dialect"] = dialectName(c.dialect);
    j["accepted"] = c.accepted;
    Json counts = Json::object();
    counts["error"] = c.errors;
    counts["warning"] = c.warnings;
    counts["note"] = c.notes;
    j["counts"] = std::move(counts);
    j["range"] = c.range;
    if (!c.laneManifestVersion.empty() || !c.kitRevision.empty()) {
        Json m = Json::object();
        m["version"] = c.laneManifestVersion;
        m["kit_revision"] = c.kitRevision;
        j["lane_manifest"] = std::move(m);
    }
    Json list = Json::array();
    for (std::size_t i = 0; i < c.findings.size() && i < kMaxListedFindings; ++i) {
        const auto& f = c.findings[i];
        Json o = Json::object();
        o["code"] = f.code;
        o["severity"] = severityName(f.severity);
        o["phase"] = phaseName(f.phase);
        o["line"] = f.songLevel ? 0 : f.span.line;
        o["col"] = f.songLevel ? 0 : f.span.col;
        o["end_col"] = f.songLevel ? 0 : f.span.endCol;
        o["message"] = f.message;
        o["excerpt"] = f.excerpt;
        list.push(std::move(o));
    }
    j["findings"] = std::move(list);
    j["findings_total"] = static_cast<std::int64_t>(c.findings.size());
    Json s = Json::object();
    s["patterns"] = c.summary.patterns;
    s["sections"] = c.summary.sections;
    s["bars"] = c.summary.bars;
    Json lanes = Json::array();
    for (const auto& l : c.summary.lanesUsed) lanes.push(Json(l));
    s["lanes_used"] = std::move(lanes);
    s["finished"] = c.summary.finished;
    if (c.version >= 2) {
        s["sections_with_chords"] = c.summary.sectionsWithChords;
        s["chord_fit_observed"] = c.summary.chordFitObserved;
        j["timing"] = c.version >= 3 ? kTimingRulesV3 : kTimingRules;
        j["dialect_version"] = c.version;
    }
    j["summary"] = std::move(s);
    return j;
}

Result<LaneManifest> laneManifestFromJson(const Json& j) {
    using R = Result<LaneManifest>;
    if (!j.isObject() || !j["lanes"].isArray()) return R::fail("chart.check.lanes", "a lane manifest is an object with a lanes array");
    LaneManifest m;
    m.version = j["version"].isString() ? j["version"].asString() : std::string("mg.lane-manifest/1");
    m.kitRevision = j["kit_revision"].asString();
    if (j["lanes"].size() > 64) return R::fail("chart.check.lanes", "at most 64 lanes");
    for (const auto& l : j["lanes"].asArray()) {
        if (!l.isObject() || !l["lane"].isString() || l["lane"].asString().empty())
            return R::fail("chart.check.lanes", "each lane names its lane (a lane code, a track name or id:<n>)");
        LaneCapability c;
        c.lane = l["lane"].asString();
        for (const char* k : {"low", "high"}) {
            if (!l.contains(k)) continue;
            if (!l[k].isInt() || l[k].asInt() < 0 || l[k].asInt() > 127) return R::fail("chart.check.lanes", std::string(k) + " is a MIDI pitch 0..127");
            (std::string(k) == "low" ? c.low : c.high) = static_cast<int>(l[k].asInt());
        }
        if (c.low && c.high && *c.low > *c.high) return R::fail("chart.check.lanes", "low is above high for lane " + c.lane);
        if (l.contains("articulations")) {
            if (!l["articulations"].isArray()) return R::fail("chart.check.lanes", "articulations is a list of voices");
            std::vector<std::string> a;
            for (const auto& x : l["articulations"].asArray()) a.push_back(x.asString());
            c.articulations = std::move(a);
        }
        m.lanes.push_back(std::move(c));
    }
    return m;
}

// ---------------- corpus ----------------

namespace {

CheckSide side(const std::string& path, Dialect d, std::string* bytes) {
    CheckSide s;
    auto text = readText(path, 64u * 1024u * 1024u);
    if (!text.ok()) {
        s.state = "missing";
        return s;
    }
    if (bytes) *bytes = text.value();
    const ChartCheck c = checkChart(text.value(), d);
    s.state = "checked";
    s.rules = c.rules();  // MG-4187 FR-014: the version this check used (CHART 2 and 3 name theirs)
    s.errors = c.errors;
    s.warnings = c.warnings;
    s.notes = c.notes;
    if (c.version == 1)  // MG-4187 (lead, 23 December): its notes and MG-4221's stay out of raw_notes and source_notes of a CHART 1 chart
        for (const auto& f : c.findings)
            if (f.severity == Severity::Note && isMarksNoteCode(f.code)) {
                --s.notes;
                ++s.marksNotes;
            }
    s.accepted = c.accepted;
    s.firstError = firstErrorText(c);
    std::set<std::string> codes;
    for (const auto& f : c.findings)
        if (f.severity == Severity::Error) codes.insert(f.code);
    s.codes.assign(codes.begin(), codes.end());
    return s;
}

std::string accepted(const CheckSide& s) { return s.state == "missing" ? "missing" : s.accepted ? "yes" : "no"; }

std::string joined(const std::vector<std::string>& v) {
    std::string out;
    for (const auto& x : v) out += (out.empty() ? "" : ",") + x;
    return out;
}

void add(CheckTotals& t, const CheckCorpusRow& r) {
    ++t.songs;
    if (r.raw.state == "checked") {
        ++t.rawChecked;
        if (r.raw.accepted) ++t.rawAccepted;
        for (const auto& c : r.raw.codes) ++t.rawCodes[c];
        t.rawMarksNotes += r.raw.marksNotes;
    }
    if (r.source.state == "checked") {
        ++t.sourceChecked;
        if (r.source.accepted) ++t.sourceAccepted;
        for (const auto& c : r.source.codes) ++t.sourceCodes[c];
        t.sourceMarksNotes += r.source.marksNotes;
    }
    if (r.rawEqualsSource) ++t.rawEqualsSource;
}

}  // namespace

CheckCorpusRow checkCorpusSong(const CorpusManifestRow& m) {
    CheckCorpusRow r;
    r.id = m.row.id;
    r.dialect = m.row.dialect;
    r.rawFrom = m.rawFrom;
    const auto d = dialectFromName(m.row.dialect);
    if (!d) {
        r.raw.state = r.source.state = "missing";
        r.group = m.row.dialect;
        return r;
    }
    if (*d == Dialect::Funk) {
        r.group = "funk";
    } else {
        int nnn = -1;
        if (r.id.size() >= 3) {
            const std::string t = r.id.substr(r.id.size() - 3);
            if (std::all_of(t.begin(), t.end(), [](char c) { return c >= '0' && c <= '9'; })) nnn = std::stoi(t);
        }
        r.group = nnn >= 1 && nnn <= 14 ? "industrial-001-014" : "industrial-015-200";
    }
    std::string rawBytes, srcBytes;
    r.raw = side(m.row.rawReply, *d, &rawBytes);
    r.source = side(m.row.effectiveSource, *d, &srcBytes);
    r.rawEqualsSource = r.raw.state == "checked" && r.source.state == "checked" && rawBytes == srcBytes;
    return r;
}

CheckCorpusRun runCheckCorpus(const std::vector<CorpusManifestRow>& rows) {
    CheckCorpusRun run;
    for (const char* k : {"industrial", "industrial-001-014", "industrial-015-200", "funk", "raw_from=source", "all"}) run.totals[k];
    for (const auto& m : rows) {
        run.rows.push_back(checkCorpusSong(m));
        const auto& r = run.rows.back();
        add(run.totals["all"], r);
        add(run.totals[r.group], r);
        if (r.dialect == "industrial") add(run.totals["industrial"], r);
        if (r.rawFrom == "source") add(run.totals["raw_from=source"], r);
    }
    return run;
}

std::string checkCorpusRowRules(const CheckCorpusRow& row) {
    const bool raw = row.raw.state == "checked", source = row.source.state == "checked";
    if (raw && source && !rulesFillDrumRows(row.raw.rules) && rulesFillDrumRows(row.source.rules)) return row.source.rules;
    if (raw) return row.raw.rules;
    if (source) return row.source.rules;
    return kCheckRules;
}

CheckCorpusRules checkCorpusRules(const CheckCorpusRun& run) {
    std::set<std::string> ids;
    for (const auto& r : run.rows) ids.insert(checkCorpusRowRules(r));
    CheckCorpusRules out;
    if (ids.size() <= 1) {
        out.rules = ids.empty() ? std::string(kCheckRules) : *ids.begin();
        return out;
    }
    std::set<int> versions;
    for (const auto& v : checkRulesVersions())
        if (ids.count(v.id)) versions.insert(v.chartVersion);
    if (versions.size() == 1) {  // plain and filled rows of one chart version: its filled id, as MG-4253 named them (today's bytes)
        for (const auto& v : checkRulesVersions())
            if (v.chartVersion == *versions.begin() && v.fillsDrumRows && v.marks) out.rules = v.id;
        return out;
    }
    out.rules = "mixed";
    for (const auto& v : checkRulesVersions())
        if (ids.count(v.id)) out.used.push_back(v.id);
    return out;
}

std::string checkCorpusTableText(const CheckCorpusRun& run) {
    std::string s =
        "id\tdialect\tgroup\traw_from\trules\traw_equals_source\t"
        "raw_accepted\traw_errors\traw_warnings\traw_notes\traw_first_error\traw_error_codes\t"
        "source_accepted\tsource_errors\tsource_warnings\tsource_notes\tsource_first_error\tsource_error_codes\n";
    for (const auto& r : run.rows) {
        s += r.id + "\t" + r.dialect + "\t" + r.group + "\t" + r.rawFrom + "\t" + checkCorpusRowRules(r) + "\t" + (r.rawEqualsSource ? "yes" : "no");
        for (const CheckSide* x : {&r.raw, &r.source})
            s += "\t" + accepted(*x) + "\t" + std::to_string(x->errors) + "\t" + std::to_string(x->warnings) + "\t" +
                 std::to_string(x->notes) + "\t" + x->firstError + "\t" + joined(x->codes);
        s += "\n";
    }
    return s;
}

Json checkCorpusTotalsJson(const CheckCorpusRun& run) {
    Json j = Json::object();
    for (const auto& [k, t] : run.totals) {
        Json o = Json::object();
        o["songs"] = t.songs;
        o["raw_checked"] = t.rawChecked;
        o["raw_accepted"] = t.rawAccepted;
        o["source_checked"] = t.sourceChecked;
        o["source_accepted"] = t.sourceAccepted;
        o["raw_equals_source"] = t.rawEqualsSource;
        Json rc = Json::object(), sc = Json::object();
        for (const auto& [c, n] : t.rawCodes) rc[c] = n;
        for (const auto& [c, n] : t.sourceCodes) sc[c] = n;
        o["raw_error_codes"] = std::move(rc);
        o["source_error_codes"] = std::move(sc);
        j[k] = std::move(o);
    }
    return j;
}

}  // namespace mg::chart
