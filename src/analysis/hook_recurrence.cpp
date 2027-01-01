// MG-3831: see hook_recurrence.h.
#include "midigenesis/analysis/hook_recurrence.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <map>
#include <set>
#include <tuple>
#include <utility>

#include "midigenesis/analysis/expectancy_explain.h"
#include "midigenesis/core/time.h"
#include "midigenesis/theory/theory.h"

namespace mg::analysis {

namespace {

using Line = std::vector<Note>;  // the melody line of a part, by start

bool readable(const Track& t) {
    return t.role != TrackRole::Drums && t.role != TrackRole::Percussion && t.channel != kPercussionChannel;
}

// ---- pitch ----

// Scale steps of a key, octaves counted, as the plan compiler records them in MotifDef::degrees; semitones when the scale
// is unknown.
class Steps {
public:
    explicit Steps(const KeySignature& key) : tonic_(key.tonic) {
        if (auto scale = theory::findScale(key.scale); scale.ok()) degrees_ = scale.value().intervals;
    }
    int size() const { return static_cast<int>(degrees_.size()); }
    int stepOf(int pitch) const {
        if (degrees_.empty()) return pitch;
        const int octave = floorDiv(pitch - tonic_, 12);
        const int rest = pitch - tonic_ - octave * 12;
        int index = 0;
        for (int i = 0; i < size(); ++i)
            if (degrees_[static_cast<std::size_t>(i)] <= rest) index = i;
        return octave * size() + index;
    }
    int semitonesOf(int step) const {
        if (degrees_.empty()) return step;
        const int octave = floorDiv(step, size());
        return octave * 12 + degrees_[static_cast<std::size_t>(step - octave * size())];
    }

private:
    static int floorDiv(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }
    int tonic_;
    std::vector<int> degrees_;
};

KeySignature keyAt(const Composition& c, int bar) {
    KeySignature key = c.key;
    int from = -1;
    for (const auto& change : c.keyChanges)
        if (change.bar <= bar && change.bar >= from) {
            key = change.key;
            from = change.bar;
        }
    return key;
}

// ---- what is looked for ----

struct Shape {
    std::vector<std::vector<int>> semitones;  // offsets from the first note; any one of them matches
    std::vector<int> steps;                   // offsets in scale steps from the first note
    std::vector<Tick> gaps;                   // distance from each note to the next; 0 = not known
    bool restsKnown = false;                  // false: a recorded theme, whose rests are not recorded
    std::size_t notes() const { return steps.size(); }
};

Shape shapeOfTheme(const Composition& c, const MotifDef& motif) {
    Shape s;
    for (int d : motif.degrees) s.steps.push_back(d - motif.degrees.front());
    // The step the theme starts on is not recorded, so every start step gives one pattern of semitones.
    const Steps key(c.key);
    for (int first = 0; first < std::max(1, key.size()); ++first) {
        std::vector<int> pattern;
        for (int step : s.steps) pattern.push_back(key.semitonesOf(first + step) - key.semitonesOf(first));
        if (std::find(s.semitones.begin(), s.semitones.end(), pattern) == s.semitones.end()) s.semitones.push_back(std::move(pattern));
    }
    for (std::size_t i = 0; i + 1 < s.notes(); ++i) s.gaps.push_back(i < motif.durations.size() ? motif.durations[i] : 0);
    return s;
}

Shape shapeOfNotes(const Composition& c, const Line& notes) {
    Shape s;
    s.restsKnown = true;
    const Steps key(keyAt(c, c.timeMap.tickToBar(notes.front().start).bar));
    std::vector<int> pattern;
    for (std::size_t i = 0; i < notes.size(); ++i) {
        pattern.push_back(notes[i].pitch - notes.front().pitch);
        s.steps.push_back(key.stepOf(notes[i].pitch) - key.stepOf(notes.front().pitch));
        if (i > 0) s.gaps.push_back(notes[i].start - notes[i - 1].start);
    }
    s.semitones.push_back(std::move(pattern));
    return s;
}

// ---- matching ----

// Each distance between starts keeps the shape's, at one speed for all, within a sixteenth of a quarter note. A longer
// distance is a rest when the shape does not know its rests, the note before stops in time and the rest is at most a
// whole note.
bool rhythmFits(const Composition& c, const Line& line, std::size_t at, const Shape& shape) {
    const Tick quarter = c.timeMap.ppq();
    const Tick tolerance = quarter / 16;
    constexpr std::array<std::pair<Tick, Tick>, 3> speeds{{{1, 1}, {1, 2}, {2, 1}}};
    for (const auto& [times, divided] : speeds) {
        bool fits = true;
        for (std::size_t i = 0; fits && i < shape.gaps.size(); ++i) {
            if (shape.gaps[i] <= 0) continue;
            const Tick wanted = shape.gaps[i] * times / divided;
            const Tick more = line[at + i + 1].start - line[at + i].start - wanted;
            if (std::llabs(more) <= tolerance) continue;
            fits = !shape.restsKnown && more > 0 && more <= 4 * quarter && line[at + i].duration <= wanted + tolerance;
        }
        if (fits) return true;
    }
    return false;
}

bool stepsFit(const Line& line, std::size_t at, const Shape& shape, const Steps& key) {
    for (std::size_t i = 1; i < shape.notes(); ++i)
        if (key.stepOf(line[at + i].pitch) - key.stepOf(line[at].pitch) != shape.steps[i]) return false;
    return true;
}

bool semitonesFit(const Line& line, std::size_t at, const std::vector<int>& pattern) {
    for (std::size_t i = 1; i < pattern.size(); ++i)
        if (line[at + i].pitch - line[at].pitch != pattern[i]) return false;
    return true;
}

bool playsShape(const Composition& c, const Line& line, std::size_t at, const Shape& shape) {
    if (at + shape.notes() > line.size()) return false;
    const bool exact = std::any_of(shape.semitones.begin(), shape.semitones.end(), [&](const auto& p) { return semitonesFit(line, at, p); });
    if (!exact && !stepsFit(line, at, shape, Steps(c.key)) &&
        (c.keyChanges.empty() || !stepsFit(line, at, shape, Steps(keyAt(c, c.timeMap.tickToBar(line[at].start).bar)))))
        return false;
    return rhythmFits(c, line, at, shape);
}

int sectionAt(const Composition& c, Tick tick) {
    for (std::size_t i = 0; i < c.sections.size(); ++i) {
        const Section& s = c.sections[i];
        if (s.bars > 0 && tick >= c.timeMap.barToTick(s.startBar) && tick < c.timeMap.barToTick(s.startBar + s.bars)) return static_cast<int>(i);
    }
    return -1;
}

// `tag`: the theme's name; empty: any tag counts.
HookPlace placeAt(const Composition& c, int track, const Line& line, std::size_t at, std::size_t notes, const std::string& tag) {
    HookPlace p;
    p.track = track;
    p.start = line[at].start;
    p.section = sectionAt(c, p.start);
    p.tagged = true;
    for (std::size_t i = at; i < at + notes; ++i) {
        p.end = std::max(p.end, line[i].start + line[i].duration);
        p.noteIds.push_back(line[i].id);
        if (tag.empty() ? line[i].motifId.empty() : line[i].motifId != tag) p.tagged = false;
    }
    return p;
}

// The constant shift of a place from the reference notes, when there is one.
std::optional<int> shiftFrom(const Line& reference, const Line& line, std::size_t at) {
    const int shift = line[at].pitch - reference.front().pitch;
    for (std::size_t i = 0; i < reference.size(); ++i)
        if (line[at + i].pitch - reference[i].pitch != shift) return std::nullopt;
    return shift;
}

// MG-3047: what changed from the reference notes to a place's notes (same count). The speed is the one whose
// scaled reference gaps are closest to the place's gaps. Quarter and four times speed are possible because rhythmFits takes places
// at half to double the recorded speed, and the reference is such a place, not the recorded theme.
// A length can lie between two ticks at the scaled speed (481 ticks at double speed: 240.5). Both ticks beside it count as equal, so
// nothing is rounded: place and reference are compared after multiplying out the speed.
std::vector<std::string> recallChanges(const Line& reference, const Line& place, std::optional<int> semitones) {
    std::vector<std::string> changes;
    if (semitones && *semitones != 0) changes.push_back("transposed");
    if (!semitones) changes.push_back("moved_in_scale");
    constexpr std::array<std::pair<Tick, Tick>, 5> speeds{{{1, 1}, {2, 1}, {1, 2}, {4, 1}, {1, 4}}};  // same, half, double, quarter, four times
    std::pair<Tick, Tick> speed = speeds[0];
    // How far a length of the place is from the reference's at speed s, in parts of a tick: s.second parts are one tick.
    const auto apart = [](Tick played, Tick wanted, const std::pair<Tick, Tick>& s) { return std::llabs(played * s.second - wanted * s.first); };
    const auto differs = [&](Tick played, Tick wanted) { return apart(played, wanted, speed) >= speed.second; };
    Tick best = -1;  // in quarters of a tick, so that the sums of all speeds compare
    for (const auto& s : speeds) {
        Tick off = 0;
        for (std::size_t i = 1; i < reference.size() && i < place.size(); ++i)
            off += apart(place[i].start - place[i - 1].start, reference[i].start - reference[i - 1].start, s) * (4 / s.second);
        if (best < 0 || off < best) {
            best = off;
            speed = s;
        }
    }
    if (speed.first == 4) changes.push_back("quarter_speed");
    if (speed.first == 2) changes.push_back("half_speed");
    if (speed.second == 2) changes.push_back("double_speed");
    if (speed.second == 4) changes.push_back("four_times_speed");
    bool timing = false, durations = false;
    for (std::size_t i = 0; i < reference.size() && i < place.size(); ++i) {
        if (i > 0 && differs(place[i].start - place[i - 1].start, reference[i].start - reference[i - 1].start)) timing = true;
        if (differs(place[i].duration, reference[i].duration)) durations = true;
    }
    if (timing) changes.push_back("timing_shifted");
    if (durations) changes.push_back("durations_changed");
    return changes;
}

void labelPlace(HookPlace& p, const Line& reference, const Line& line, std::size_t at, bool isReference) {
    const Line notes(line.begin() + static_cast<std::ptrdiff_t>(at), line.begin() + static_cast<std::ptrdiff_t>(at + reference.size()));
    p.reference = isReference;
    p.changes = isReference ? std::vector<std::string>{} : recallChanges(reference, notes, p.semitones);
    p.recall = p.changes.empty() ? "exact" : "transformed";
}

struct Found {
    std::vector<HookPlace> places;
    Line reference;                            // the marked notes, else the first place
    std::vector<std::vector<bool>> inPlace;  // per part and note of its line
};

// Every whole statement in every part, left to right without overlap. A mark is its own first place.
Found findPlaces(const Composition& c, const std::vector<Line>& lines, const Shape& shape, const std::string& tag,
                 std::optional<std::pair<int, std::size_t>> marked) {
    Found out;
    const std::size_t n = shape.notes();
    std::vector<std::pair<int, std::size_t>> at;
    for (std::size_t t = 0; t < lines.size(); ++t) {
        out.inPlace.emplace_back(lines[t].size(), false);
        auto& taken = out.inPlace.back();
        auto take = [&](std::size_t i) {
            std::fill_n(taken.begin() + static_cast<std::ptrdiff_t>(i), n, true);
            at.emplace_back(static_cast<int>(t), i);
        };
        if (marked && marked->first == static_cast<int>(t)) take(marked->second);
        for (std::size_t i = 0; i + n <= lines[t].size();) {
            const auto from = taken.begin() + static_cast<std::ptrdiff_t>(i);
            if (std::find(from, from + static_cast<std::ptrdiff_t>(n), true) == from + static_cast<std::ptrdiff_t>(n) && playsShape(c, lines[t], i, shape)) {
                take(i);
                i += n;
            } else {
                ++i;
            }
        }
    }
    auto startOf = [&](const auto& p) { return lines[static_cast<std::size_t>(p.first)][p.second].start; };
    std::sort(at.begin(), at.end(), [&](const auto& a, const auto& b) { return std::tuple(startOf(a), a.first, a.second) < std::tuple(startOf(b), b.first, b.second); });
    if (at.empty()) return out;
    const auto first = marked ? *marked : at.front();
    const Line& home = lines[static_cast<std::size_t>(first.first)];
    out.reference.assign(home.begin() + static_cast<std::ptrdiff_t>(first.second), home.begin() + static_cast<std::ptrdiff_t>(first.second + n));
    for (const auto& [track, i] : at) {
        const Line& line = lines[static_cast<std::size_t>(track)];
        out.places.push_back(placeAt(c, track, line, i, n, tag));
        out.places.back().semitones = shiftFrom(out.reference, line, i);
        labelPlace(out.places.back(), out.reference, line, i, std::pair(track, i) == first);  // MG-3047
    }
    return out;
}

int sectionsOf(const std::vector<HookPlace>& places) {
    std::set<int> sections;
    for (const auto& p : places)
        if (p.section >= 0) sections.insert(p.section);
    return static_cast<int>(sections.size());
}

std::optional<double> shareOfSections(const Composition& c, int sections) {
    if (c.sections.empty()) return std::nullopt;
    return static_cast<double>(sections) / static_cast<double>(c.sections.size());
}

// Share of the reference intervals a window of the line plays, at best over the windows that start in [from, to) and
// touch no note marked in `skip`; empty when there is no such window.
std::optional<double> bestMatch(const Line& reference, const Line& line, Tick from, Tick to, const std::vector<bool>* skip) {
    std::optional<double> best;
    const std::size_t n = reference.size();
    for (std::size_t i = 0; i + n <= line.size(); ++i) {
        if (line[i].start < from || line[i].start >= to) continue;
        bool free = true;
        int same = 0;
        for (std::size_t k = 0; free && k < n; ++k) {
            if (skip && (*skip)[i + k]) free = false;
            if (k > 0 && line[i + k].pitch - line[i + k - 1].pitch == reference[k].pitch - reference[k - 1].pitch) ++same;
        }
        if (free) best = std::max(best.value_or(0.0), static_cast<double>(same) / static_cast<double>(n - 1));
    }
    return best;
}

void measureHook(const Composition& c, const std::vector<Line>& lines, Found found, DeclaredHook& hook) {
    hook.places = std::move(found.places);
    if (hook.places.empty()) {
        hook.state = HookState::NotPlayed;
        return;
    }
    hook.state = HookState::Measured;
    hook.sectionsWithHook = sectionsOf(hook.places);
    hook.recurrence = shareOfSections(c, hook.sectionsWithHook);
    const auto home = std::find_if(hook.places.begin(), hook.places.end(), [&](const HookPlace& p) { return p.noteIds.front() == found.reference.front().id; });
    const std::size_t part = static_cast<std::size_t>(home == hook.places.end() ? hook.places.front().track : home->track);
    const Line& line = lines[part];
    if (const auto rest = bestMatch(found.reference, line, 0, c.endTick() + 1, &found.inPlace[part])) hook.distinctiveness = 1.0 - *rest;
    const int homeSection = home == hook.places.end() ? -1 : home->section;
    if (homeSection < 0) return;
    const Section& first = c.sections[static_cast<std::size_t>(homeSection)];
    double sum = 0.0;
    int later = 0;
    for (const Section& s : c.sections) {
        if (s.bars <= 0 || s.startBar <= first.startBar || s.type != first.type) continue;
        sum += bestMatch(found.reference, line, c.timeMap.barToTick(s.startBar), c.timeMap.barToTick(s.startBar + s.bars), nullptr).value_or(0.0);
        ++later;
    }
    if (later > 0) hook.returnMatch = sum / later;
}

// ---- the declared hook ----

struct MarkedNotes {
    int track = -1;
    std::size_t first = 0;
    Line notes;
};

MarkedNotes notesOfMark(const Composition& c, const std::vector<Line>& lines, const HookMark& mark) {
    MarkedNotes out;
    if (mark.startBar < 0 || mark.endBar <= mark.startBar) return out;
    const Tick from = c.timeMap.barToTick(mark.startBar), to = c.timeMap.barToTick(mark.endBar);
    for (std::size_t t = 0; t < c.tracks.size(); ++t) {
        if (c.tracks[t].id != mark.track) continue;
        out.track = static_cast<int>(t);
        for (std::size_t i = 0; i < lines[t].size(); ++i) {
            if (lines[t][i].start < from || lines[t][i].start >= to) continue;
            if (out.notes.empty()) out.first = i;
            out.notes.push_back(lines[t][i]);
        }
        break;
    }
    return out;
}

bool namedHook(const std::string& name) {
    std::string low;
    for (unsigned char ch : name) low += static_cast<char>(std::tolower(ch));
    return low.find("hook") != std::string::npos;
}

DeclaredHook declaredHook(const Composition& c, const std::vector<Line>& lines) {
    DeclaredHook hook;
    if (const auto mark = hookMarkOf(c)) {
        hook.source = HookSource::Marked;
        hook.mark = mark;
        const MarkedNotes marked = notesOfMark(c, lines, *mark);
        if (marked.notes.size() < static_cast<std::size_t>(kHookMarkMinNotes)) {
            hook.state = HookState::MarkEmpty;
            return hook;
        }
        measureHook(c, lines, findPlaces(c, lines, shapeOfNotes(c, marked.notes), {}, std::pair(marked.track, marked.first)), hook);
        return hook;
    }
    const MotifDef* theme = nullptr;
    for (const auto& m : c.motifs) {
        if (m.degrees.size() < 2) continue;
        if (!theme) theme = &m;
        if (!namedHook(m.id)) continue;
        theme = &m;
        break;
    }
    if (!theme) return hook;
    hook.source = namedHook(theme->id) ? HookSource::ThemeNamedHook : HookSource::FirstTheme;
    hook.theme = theme->id;
    measureHook(c, lines, findPlaces(c, lines, shapeOfTheme(c, *theme), theme->id, std::nullopt), hook);
    return hook;
}

// ---- figures nobody named ----

// Intervals and distances of `notes` notes from `at`, distances in sixteenths of a quarter note; empty when the notes hold
// fewer than two different intervals (a repeated pitch or a run in equal steps is no figure).
std::vector<Tick> figureKey(const Line& line, std::size_t at, std::size_t notes, Tick unit) {
    std::vector<Tick> key;
    std::set<int> intervals;
    for (std::size_t i = at + 1; i < at + notes; ++i) {
        const int interval = line[i].pitch - line[i - 1].pitch;
        intervals.insert(interval);
        key.push_back(interval);
        key.push_back((line[i].start - line[i - 1].start + unit / 2) / unit);
    }
    if (intervals.size() < 2) key.clear();
    return key;
}

void findFigures(const Composition& c, const std::vector<Line>& lines, HookRecurrenceReport& report) {
    const Tick unit = std::max(1, c.timeMap.ppq() / 16);
    bool enough = false;
    for (std::size_t t = 0; t < lines.size(); ++t) {
        const Line& line = lines[t];
        if (line.size() < 2 * static_cast<std::size_t>(kFigureMinNotes)) continue;
        enough = true;
        std::vector<bool> counted(line.size(), false);
        auto free = [&](std::size_t at, std::size_t n) {
            for (std::size_t i = at; i < at + n; ++i)
                if (counted[i]) return false;
            return true;
        };
        for (std::size_t n = kFigureMaxNotes; n >= static_cast<std::size_t>(kFigureMinNotes); --n) {
            std::map<std::vector<Tick>, std::vector<std::size_t>> starts;
            for (std::size_t i = 0; i + n <= line.size(); ++i) {
                if (!free(i, n)) continue;
                auto key = figureKey(line, i, n, unit);
                if (key.empty()) continue;
                auto& at = starts[std::move(key)];
                if (at.empty() || i >= at.back() + n) at.push_back(i);
            }
            std::vector<std::vector<std::size_t>> groups;
            for (auto& [key, at] : starts)
                if (at.size() > 1) groups.push_back(std::move(at));
            std::sort(groups.begin(), groups.end());
            for (const auto& group : groups) {
                std::vector<std::size_t> at;
                std::copy_if(group.begin(), group.end(), std::back_inserter(at), [&](std::size_t i) { return free(i, n); });
                if (at.size() < 2) continue;
                ++report.figuresTotal;
                RepeatedFigure figure;
                figure.track = static_cast<int>(t);
                figure.notes = static_cast<int>(n);
                const Line reference(line.begin() + static_cast<std::ptrdiff_t>(at.front()), line.begin() + static_cast<std::ptrdiff_t>(at.front() + n));
                for (std::size_t i : at) {
                    for (std::size_t k = i; k < i + n; ++k) counted[k] = true;
                    figure.places.push_back(placeAt(c, figure.track, line, i, n, {}));
                    figure.places.back().semitones = shiftFrom(reference, line, i);
                    labelPlace(figure.places.back(), reference, line, i, i == at.front());  // MG-3047
                }
                if (report.figures.size() < kFiguresShown) report.figures.push_back(std::move(figure));
            }
        }
    }
    if (report.figuresTotal > 0) report.outcome = FigureOutcome::Repeated;
    else if (enough) report.outcome = FigureOutcome::NotRepeated;
    else report.reason = "no part has the " + std::to_string(2 * kFigureMinNotes) + " notes that two figures need";
}

std::vector<Line> linesOf(const Composition& c) {
    std::vector<Line> lines;
    for (const auto& t : c.tracks) lines.push_back(readable(t) ? melodyLine(t) : Line{});
    return lines;
}

Json placesJson(const Composition& c, const std::vector<HookPlace>& places, bool recall = false) {
    Json out = Json::array();
    for (const auto& p : places) {
        Json j = Json::object();
        j["track"] = Json(p.track);
        j["track_name"] = c.tracks[static_cast<std::size_t>(p.track)].name;
        j["bar"] = Json(c.timeMap.tickToBar(p.start).bar + 1);
        j["position"] = formatPosition(c.timeMap.positionAt(p.start));
        j["start"] = Json(p.start);
        j["end"] = Json(p.end);
        j["section"] = p.section >= 0 ? Json(p.section) : Json();
        j["semitones"] = p.semitones ? Json(*p.semitones) : Json();
        j["moved_in_scale"] = Json(!p.semitones);
        j["tagged"] = Json(p.tagged);
        Json ids = Json::array();
        for (StableId id : p.noteIds) ids.push(Json(id));
        j["note_ids"] = ids;
        if (recall) {  // MG-3047
            j["recall"] = p.recall;
            Json changes = Json::array();
            for (const auto& ch : p.changes) changes.push(Json(ch));
            j["changes"] = changes;
            j["reference"] = Json(p.reference);
        }
        out.push(j);
    }
    return out;
}

const char* nameOf(HookSource s) {
    switch (s) {
        case HookSource::Marked: return "marked";
        case HookSource::ThemeNamedHook: return "theme_named_hook";
        case HookSource::FirstTheme: return "first_theme";
        case HookSource::None: break;
    }
    return "none";
}

const char* nameOf(HookState s) {
    switch (s) {
        case HookState::Measured: return "measured";
        case HookState::MarkEmpty: return "mark_empty";
        case HookState::NotPlayed: return "not_played";
        case HookState::NotDeclared: break;
    }
    return "not_declared";
}

const char* nameOf(FigureOutcome o) {
    switch (o) {
        case FigureOutcome::Repeated: return "repeated";
        case FigureOutcome::NotRepeated: return "not_repeated";
        case FigureOutcome::Unknown: break;
    }
    return "unknown";
}

}  // namespace

HookRecurrenceReport hookRecurrence(const Composition& c) {
    HookRecurrenceReport report;
    report.sectionCount = static_cast<int>(c.sections.size());
    const std::vector<Line> lines = linesOf(c);
    for (const auto& motif : c.motifs) {
        ThemeRecurrence r;
        r.theme = motif.id;
        r.themeNotes = static_cast<int>(motif.degrees.size());
        r.checkable = motif.degrees.size() >= 2;
        if (!r.checkable) {
            r.reason = "a theme of fewer than two notes has no interval";
        } else {
            r.places = findPlaces(c, lines, shapeOfTheme(c, motif), motif.id, std::nullopt).places;
            r.sectionsWithTheme = sectionsOf(r.places);
            r.realisedIntervalRecurrence = shareOfSections(c, r.sectionsWithTheme);
        }
        report.themes.push_back(std::move(r));
    }
    report.hook = declaredHook(c, lines);
    findFigures(c, lines, report);
    return report;
}

// ---------------- MG-3323 return entries ----------------
namespace {
std::string barRanges(const std::vector<int>& bars) {
    std::string out;
    for (std::size_t i = 0; i < bars.size();) {
        std::size_t j = i;
        while (j + 1 < bars.size() && bars[j + 1] == bars[j] + 1) ++j;
        out += (out.empty() ? "" : ", ") + std::to_string(bars[i]) + (j > i ? "-" + std::to_string(bars[j]) : std::string());
        i = j + 1;
    }
    return out;
}

ReturnEntry returnEntry(const Composition& c, const std::string& name, const std::string& kind, const std::vector<HookPlace>& places,
                        const std::vector<std::string>& searched) {
    ReturnEntry e;
    e.name = name;
    e.kind = kind;
    e.searched = searched;
    const HookPlace* first = nullptr;
    for (const auto& p : places)
        if (!first || p.start < first->start || (p.start == first->start && p.track < first->track)) first = &p;
    if (first) {
        const auto lastBarOf = [&](const HookPlace& p) { return c.timeMap.tickToBar(std::max<Tick>(p.start, p.end - 1)).bar; };
        const int firstLast = lastBarOf(*first);
        std::vector<int> bars;
        for (const auto& p : places) {
            const int from = c.timeMap.tickToBar(p.start).bar;
            if (from <= firstLast) continue;
            for (int b = from; b <= lastBarOf(p); ++b) bars.push_back(b + 1);
        }
        std::stable_sort(bars.begin(), bars.end());  // ints: the order is total either way (unspecified-order guard)
        bars.erase(std::unique(bars.begin(), bars.end()), bars.end());
        e.bars = bars;
    }
    e.found = !e.bars.empty();
    if (e.found) e.summary = "found in bars " + barRanges(e.bars);
    else if (searched.empty()) e.summary = "not found; searched the whole song";
    else {
        e.summary = "not found; searched ";
        for (std::size_t i = 0; i < searched.size(); ++i) e.summary += (i ? ", " : "") + searched[i];
    }
    return e;
}
}  // namespace

std::vector<ReturnEntry> planReturns(const Composition& c, const HookRecurrenceReport& report) {
    std::vector<std::string> searched;
    for (const auto& s : c.sections)
        if (std::find(searched.begin(), searched.end(), s.type) == searched.end()) searched.push_back(s.type);
    std::vector<ReturnEntry> out;
    for (const auto& t : report.themes) {
        if (!t.checkable) {
            ReturnEntry e;
            e.name = t.theme;
            e.kind = "theme";
            e.searched = searched;
            e.summary = "not checked: " + t.reason;
            out.push_back(e);
            continue;
        }
        out.push_back(returnEntry(c, t.theme, "theme", t.places, searched));
    }
    if (report.hook.state == HookState::Measured) out.push_back(returnEntry(c, "hook", "hook", report.hook.places, searched));
    return out;
}

Json hookRecurrenceJson(const Composition& c, const HookRecurrenceReport& report) { return hookRecurrenceJson(c, report, false); }

namespace {
// MG-3047
Json recallCounts(const std::vector<HookPlace>& places) {
    std::int64_t exact = 0;
    for (const auto& p : places) exact += p.recall == "exact" ? 1 : 0;
    Json o = Json::object();
    o["exact"] = Json(exact);
    o["transformed"] = Json(static_cast<std::int64_t>(places.size()) - exact);
    return o;
}
}  // namespace

Json hookRecurrenceJson(const Composition& c, const HookRecurrenceReport& report, bool recall) {
    auto number = [](const std::optional<double>& v) { return v ? Json(*v) : Json(); };
    Json j = Json::object();
    j["schema"] = kHookRecurrenceSchema;
    j["sections"] = Json(report.sectionCount);
    Json themes = Json::array();
    for (const auto& t : report.themes) {
        Json o = Json::object();
        o["theme"] = t.theme;
        o["theme_notes"] = Json(t.themeNotes);
        o["checkable"] = Json(t.checkable);
        if (!t.reason.empty()) o["reason"] = t.reason;
        o["places"] = placesJson(c, t.places, recall);
        if (recall && t.checkable) o["recall_counts"] = recallCounts(t.places);
        o["sections_with_theme"] = Json(t.sectionsWithTheme);
        o["realised_interval_recurrence"] = number(t.realisedIntervalRecurrence);
        themes.push(o);
    }
    j["themes"] = themes;
    Json hook = Json::object();
    hook["source"] = nameOf(report.hook.source);
    hook["state"] = nameOf(report.hook.state);
    if (!report.hook.theme.empty()) hook["theme"] = report.hook.theme;
    if (const auto& mark = report.hook.mark) {
        Json m = Json::object();
        m["track"] = Json(mark->track);
        const Track* part = nullptr;
        for (const auto& t : c.tracks)
            if (t.id == mark->track) part = &t;
        m["track_name"] = part ? Json(part->name) : Json();
        m["first_bar"] = Json(mark->startBar + 1);
        m["last_bar"] = Json(mark->endBar);
        hook["mark"] = m;
    }
    hook["places"] = placesJson(c, report.hook.places, recall);
    if (recall) hook["recall_counts"] = recallCounts(report.hook.places);
    hook["sections_with_hook"] = Json(report.hook.sectionsWithHook);
    hook["recurrence"] = number(report.hook.recurrence);
    hook["return_match"] = number(report.hook.returnMatch);
    hook["distinctiveness"] = number(report.hook.distinctiveness);
    j["declared_hook"] = hook;
    Json returns = Json::array();  // MG-3323: added after declared_hook; every other field is unchanged
    for (const auto& e : planReturns(c, report)) {
        Json o = Json::object();
        o["name"] = e.name;
        o["kind"] = e.kind;
        o["found"] = Json(e.found);
        Json bars = Json::array();
        for (int b : e.bars) bars.push(Json(b));
        o["bars"] = bars;
        Json searched = Json::array();
        for (const auto& t : e.searched) searched.push(Json(t));
        o["searched"] = searched;
        o["summary"] = e.summary;
        returns.push(o);
    }
    j["returns"] = returns;
    j["outcome"] = nameOf(report.outcome);
    if (!report.reason.empty()) j["reason"] = report.reason;
    Json figures = Json::array();
    for (const auto& f : report.figures) {
        Json o = Json::object();
        o["track"] = Json(f.track);
        o["track_name"] = c.tracks[static_cast<std::size_t>(f.track)].name;
        o["notes"] = Json(f.notes);
        o["places"] = placesJson(c, f.places, recall);
        if (recall) o["recall_counts"] = recallCounts(f.places);
        figures.push(o);
    }
    j["figures"] = figures;
    j["figures_total"] = Json(report.figuresTotal);
    j["note"] = "read from the played notes, tags are only named; not a quality judgement";
    return j;
}

// MG-3047
Status validateRecallLabels(const Composition& c, const Json& report) {
    const std::vector<Line> lines = linesOf(c);
    auto mismatch = [](const std::string& what) { return Status::fail("recurrence.recall_mismatch", what); };
    auto notesOf = [&](const Json& place, Line& out) {
        const std::int64_t track = place["track"].asInt(-1);
        if (track < 0 || static_cast<std::size_t>(track) >= lines.size()) return false;
        for (const auto& id : place["note_ids"].asArray()) {
            const Line& line = lines[static_cast<std::size_t>(track)];
            const auto it = std::find_if(line.begin(), line.end(), [&](const Note& n) { return static_cast<std::int64_t>(n.id) == id.asInt(); });
            if (it == line.end()) return false;
            out.push_back(*it);
        }
        return !out.empty();
    };
    auto group = [&](const Json& g, const std::string& name, bool counted) -> Status {
        const auto& places = g["places"].asArray();
        if (places.empty() && !g.contains("recall_counts")) return okStatus();
        const Json* ref = nullptr;
        for (const auto& p : places)
            if (p["reference"].asBool()) {
                if (ref) return mismatch(name + ": two reference places");
                ref = &p;
            }
        Line reference;
        if (!places.empty() && (!ref || !notesOf(*ref, reference))) return mismatch(name + ": no reference place");
        std::int64_t exact = 0;
        for (const auto& p : places) {
            Line notes;
            if (!notesOf(p, notes) || notes.size() != reference.size()) return mismatch(name + ": a place's notes are not found");
            std::optional<int> shift = notes.front().pitch - reference.front().pitch;
            for (std::size_t i = 0; i < notes.size(); ++i)
                if (notes[i].pitch - reference[i].pitch != *shift) shift.reset();
            const auto want = &p == ref ? std::vector<std::string>{} : recallChanges(reference, notes, shift);
            std::vector<std::string> got;
            for (const auto& ch : p["changes"].asArray()) got.push_back(ch.asString());
            const std::string label = want.empty() ? "exact" : "transformed";
            if (got != want || p["recall"].asString() != label)
                return mismatch(name + ": the place at bar " + std::to_string(p["bar"].asInt()) + " is " + label);
            exact += want.empty() ? 1 : 0;
        }
        if (counted || g.contains("recall_counts")) {
            const Json& counts = g["recall_counts"];
            if (counts["exact"].asInt(-1) != exact || counts["transformed"].asInt(-1) != static_cast<std::int64_t>(places.size()) - exact)
                return mismatch(name + ": recall_counts are not the labels");
        }
        return okStatus();
    };
    for (const auto& t : report["themes"].asArray())
        if (auto s = group(t, "theme " + t["theme"].asString(), t["checkable"].asBool()); !s.ok()) return s;
    if (auto s = group(report["declared_hook"], "declared hook", true); !s.ok()) return s;
    for (const auto& f : report["figures"].asArray())
        if (auto s = group(f, "figure", true); !s.ok()) return s;
    return okStatus();
}

std::optional<HookMark> hookMarkOf(const Composition& c) {
    const auto it = c.metadata.find(kHookMarkMetadata);
    if (it == c.metadata.end()) return std::nullopt;
    unsigned long long track = 0;
    HookMark mark;
    char extra = 0;
    if (std::sscanf(it->second.c_str(), "%llu:%d:%d%c", &track, &mark.startBar, &mark.endBar, &extra) != 3) return std::nullopt;
    mark.track = static_cast<StableId>(track);
    return mark;
}

Status markHook(Composition& c, StableId track, int startBar, int endBar) {
    const Track* part = c.findTrack(track);
    if (!part) return Status::fail("hook.mark_track", "there is no part with id " + std::to_string(track));
    if (!readable(*part)) return Status::fail("hook.mark_track", "'" + part->name + "' is a drum part; a hook is marked in a pitched part");
    const int bars = c.totalBars();
    if (startBar < 0 || endBar <= startBar || endBar > bars)
        return Status::fail("hook.mark_range", "the bars must be inside the song (" + std::to_string(bars) + " bars) and hold at least one bar");
    const HookMark mark{track, startBar, endBar};
    const std::size_t notes = notesOfMark(c, linesOf(c), mark).notes.size();
    if (notes < static_cast<std::size_t>(kHookMarkMinNotes))
        return Status::fail("hook.mark_notes", "'" + part->name + "' starts " + std::to_string(notes) + " notes in these bars; a hook needs at least " +
                                                   std::to_string(kHookMarkMinNotes));
    c.metadata[kHookMarkMetadata] = std::to_string(track) + ":" + std::to_string(startBar) + ":" + std::to_string(endBar);
    return okStatus();
}

void clearHookMark(Composition& c) { c.metadata.erase(kHookMarkMetadata); }

}  // namespace mg::analysis
