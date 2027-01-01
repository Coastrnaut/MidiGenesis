// MGL plan directive realization (MG-637; section TENSION and harmony CADENCE: research mismatch item 14). Contract: specs/637-mg-637-plan-directive-realization/contracts/directives.md.
#include "midigenesis/mgl/directives.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <iterator>
#include <map>
#include <numeric>
#include <optional>
#include <set>
#include <string>

#include "midigenesis/mgl/theme_follow.h"
#include "midigenesis/theory/theory.h"
#include "plan_values.h"
#include "scale_steps.h"

namespace mg::mgl {

const char* const kMarkOnlyCode = "mgl.compile.mark_only";          // MG-4839, emitted by the compiler
const char* const kVoicingHeardCode = "mgl.compile.voicing_heard";  // MG-1518, emitted by the compiler

namespace {

std::string idx(const char* kind, std::size_t i) { return std::string("/") + kind + "/" + std::to_string(i); }

int foldMidi(int p) {
    while (p > 127) p -= 12;
    while (p < 0) p += 12;
    return p;
}

const std::vector<int>* scaleOf(const KeySignature& key, theory::Scale& holder) {
    auto s = theory::findScale(key.scale);
    if (!s.ok() || s.value().intervals.empty()) return nullptr;
    holder = s.value();
    return &holder.intervals;
}

const ChordEvent* chordAt(const std::vector<ChordEvent>& chords, Tick t) {
    const ChordEvent* cur = nullptr;
    for (const auto& c : chords)
        if (c.start <= t && t < c.start + c.duration) cur = &c;  // last match, as theme_follow.cpp
    return cur;
}

void warn(std::vector<Diagnostic>& ds, const std::string& message, const std::string& path, SourceLocation loc, const std::string& hint) {
    Diagnostic d;
    d.severity = Severity::Warning;
    d.code = kNoEffectCode;
    d.message = message;
    d.path = path;
    d.location = loc;
    d.hint = hint;
    ds.push_back(std::move(d));
}

std::string num(double v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%g", v);
    return buf;
}

}  // namespace

void applyEnergyRamp(std::vector<Note>& notes, Tick s0, Tick s1, double e0, double e1) {
    if (s1 <= s0 || e0 == e1) return;
    const auto gain = [](double e) { return 0.6 + 0.4 * std::clamp(e, 0.0, 1.0); };
    const double g0 = gain(e0);
    for (auto& n : notes) {
        const double frac = std::clamp(double(n.start - s0) / double(s1 - s0), 0.0, 1.0);
        const double e = e0 + (e1 - e0) * frac;
        const long v = std::lround(double(n.velocity) * gain(e) / g0);
        n.velocity = static_cast<int>(std::clamp<long>(v, 1, 127));
    }
}

void applySectionEnergy(std::vector<Note>& notes, Tick s0, Tick s1, double a, double b) {
    if (a == 0.5 && b == 0.5) return;  // factor 1: exact no-op
    // The MG-637 ramp's curve, relative to the neutral energy 0.5 (docs/mgl/grammar.md, SECTION; MG-894).
    const auto gain = [](double e) { return 0.6 + 0.4 * std::clamp(e, 0.0, 1.0); };
    const double g0 = gain(0.5);
    for (auto& n : notes) {
        const double t = s1 > s0 ? std::clamp(double(n.start - s0) / double(s1 - s0), 0.0, 1.0) : 0.0;
        const double e = a + (b - a) * t;
        const long v = std::lround(double(n.velocity) * gain(e) / g0);
        n.velocity = static_cast<int>(std::clamp<long>(v, 1, 127));
    }
}

void applyBarLevel(std::vector<Note>& notes, Tick b0, Tick b1, const BarLevel& level, bool drums) {
    const auto inBar = [&](const Note& n) { return n.start >= b0 && n.start < b1; };
    if (level.intensity) {
        std::vector<Note> mine;
        std::copy_if(notes.begin(), notes.end(), std::back_inserter(mine), inBar);
        applySectionEnergy(mine, b0, b1, *level.intensity, *level.intensity);
        auto next = mine.begin();
        for (auto& n : notes)
            if (inBar(n)) n.velocity = (next++)->velocity;
    }
    if (!level.polyphony || drums) return;
    const auto room = static_cast<std::size_t>(std::max(1, *level.polyphony));
    using Voices = std::multimap<int, std::size_t>;  // pitch -> note
    const auto leastNeeded = [](Voices& v) { return v.size() > 2 ? std::next(v.begin()) : v.begin(); };
    std::map<Tick, Voices> starts;
    for (std::size_t i = 0; i < notes.size(); ++i)
        if (inBar(notes[i])) starts[notes[i].start].emplace(notes[i].pitch, i);
    std::set<std::size_t> dropped;
    Voices sounding;
    for (auto& [at, entering] : starts) {
        std::erase_if(sounding, [&, now = at](const auto& v) { return notes[v.second].end() <= now; });
        while (entering.size() > room) {
            const auto it = leastNeeded(entering);
            dropped.insert(it->second);
            entering.erase(it);
        }
        while (!sounding.empty() && sounding.size() + entering.size() > room) {
            const auto it = leastNeeded(sounding);
            notes[it->second].duration = at - notes[it->second].start;
            sounding.erase(it);
        }
        sounding.insert(entering.begin(), entering.end());
    }
    for (auto it = dropped.rbegin(); it != dropped.rend(); ++it) notes.erase(notes.begin() + static_cast<std::ptrdiff_t>(*it));
}

std::vector<Diagnostic> trackPromiseDiagnostics(const Document& doc, const Composition& c, const MusicalTimeline& tl) {
    constexpr std::size_t kNamed = 20;
    std::vector<Diagnostic> out;
    for (std::size_t i = 0; i < doc.tracks.size() && i < c.tracks.size(); ++i) {
        const TrackStmt& t = doc.tracks[i];
        const auto barOf = [&](Tick start) {
            const auto at = tl.tickToPosition(start);
            return "bar " + (at.ok() ? std::to_string(at.value().bar) : std::string("?"));
        };
        const auto report = [&](const std::vector<std::string>& breaks, const char* code, const char* field, const std::string& hint) {
            const auto add = [&](const std::string& message) {
                Diagnostic d;
                d.severity = Severity::Warning;
                d.code = code;
                d.message = "track " + t.name + ": " + message;
                d.path = idx("tracks", i) + field;
                d.location = t.loc;
                d.hint = hint;
                out.push_back(std::move(d));
            };
            for (std::size_t k = 0; k < breaks.size() && k < kNamed; ++k) add(breaks[k]);
            if (breaks.size() > kNamed) add(std::to_string(breaks.size()) + " breaks in all, the first " + std::to_string(kNamed) + " are named");
        };
        if (!t.drumMap.empty()) {
            std::vector<std::pair<std::string, int>> found;  // "note 49 in bar 2" and how often it sounds there, in the order of the song
            for (const Note& n : c.tracks[i].notes) {
                if (std::find(t.drumMap.begin(), t.drumMap.end(), n.pitch) != t.drumMap.end()) continue;
                const std::string what = "note " + std::to_string(n.pitch) + " in " + barOf(n.start);
                const auto same = std::find_if(found.begin(), found.end(), [&](const auto& f) { return f.first == what; });
                if (same == found.end()) found.emplace_back(what, 1);
                else ++same->second;
            }
            std::vector<std::string> breaks;
            for (const auto& [what, times] : found)
                breaks.push_back(what + " is not in the DRUM_MAP" + (times > 1 ? " (" + std::to_string(times) + " times)" : std::string()));
            report(breaks, "mgl.compile.drum_map", "/drum_map", "choose a note of the kit, or add this one to DRUM_MAP if the kit has it");
        }
        if (t.maxLeap) {
            std::map<Tick, int> top;  // the highest note at each start
            for (const Note& n : c.tracks[i].notes) {
                const auto [it, first] = top.emplace(n.start, n.pitch);
                if (!first) it->second = std::max(it->second, n.pitch);
            }
            std::vector<std::string> breaks;
            for (auto it = top.begin(); it != top.end() && std::next(it) != top.end(); ++it) {
                const auto after = std::next(it);
                if (const int leap = std::abs(after->second - it->second); leap > *t.maxLeap)
                    breaks.push_back("the leap from " + pitchName(it->second) + " to " + pitchName(after->second) + " in " + barOf(after->first) + " is " +
                                     std::to_string(leap) + " semitones, more than MAX_LEAP " + std::to_string(*t.maxLeap));
            }
            report(breaks, "mgl.compile.max_leap", "/max_leap", "move one of the two notes by an octave, or allow a larger MAX_LEAP");
        }
    }
    return out;
}

std::vector<ControlEvent> controllerCurve(const ControllerCurve& curve, Tick s0, Tick s1, int ppq) {
    const Tick step = std::max<Tick>(1, ppq / 8);
    const Tick last = s1 > s0 ? (s1 - s0 - 1) / step : 0;  // the last step inside the section
    const int to = curve.to.value_or(curve.from);
    std::vector<ControlEvent> out;
    for (Tick i = 0; i <= last; ++i) {
        const int value = last == 0 ? to : static_cast<int>(std::lround(curve.from + double(to - curve.from) * double(i) / double(last)));
        if (out.empty() || out.back().b != value) out.push_back({s0 + i * step, ControlType::ControlChange, curve.controller, value});
    }
    return out;
}

namespace {
// MG-3759: the pitch of pitch class `pc` in low..high nearest `target` (ties: lower); none when no octave fits.
std::optional<int> pitchNear(int pc, int target, int low, int high) {
    std::optional<int> best;
    for (int p = std::max(0, low); p <= std::min(127, high); ++p)
        if (((p % 12) + 12) % 12 == pc && (!best || std::abs(p - target) < std::abs(*best - target))) best = p;
    return best;
}
}  // namespace

bool applyEndingHit(std::vector<Note>& notes, Tick barStart, Tick hit, Tick end, TrackRole role, const std::vector<ChordEvent>& chords, int low, int high) {
    if (notes.empty() || end <= hit) return false;
    int velocity = 0;
    const Note* last = nullptr;
    for (const auto& n : notes) {
        if (n.start >= barStart && n.start < hit) velocity = std::max(velocity, n.velocity);
        if (n.start < hit && (!last || n.start > last->start || (n.start == last->start && n.pitch > last->pitch))) last = &n;
    }
    if (!last)
        for (const auto& n : notes)
            if (!last || n.start > last->start || (n.start == last->start && n.pitch > last->pitch)) last = &n;
    const int lastPitch = last->pitch;
    Note proto = *last;  // keeps channel-free fields (articulation, motif id) of the cell's last note
    proto.motifId.clear();
    if (velocity == 0) velocity = 100;
    std::erase_if(notes, [&](const Note& n) { return n.start >= hit; });
    for (auto& n : notes)
        if (n.end() > hit) n.duration = hit - n.start;
    std::erase_if(notes, [](const Note& n) { return n.duration <= 0; });
    std::vector<int> pitches;
    const bool drums = role == TrackRole::Drums || role == TrackRole::Percussion;
    const ChordEvent* chord = nullptr;
    for (const auto& ch : chords)
        if (ch.start <= hit && hit < ch.start + ch.duration) chord = &ch;
    const int middle = (std::max(0, low) + std::min(127, high)) / 2;
    if (drums) pitches = {36, 49};
    else if (!chord || chord->pitchClasses.empty()) pitches = {lastPitch};
    else if (role == TrackRole::Bass) {
        if (auto p = pitchNear(chord->root, middle, low, high)) pitches = {*p};
    } else if (role == TrackRole::Piano || role == TrackRole::Pad || role == TrackRole::Strings || role == TrackRole::Guitar ||
               role == TrackRole::Chords || role == TrackRole::Brass) {
        std::set<int> chosen;  // distinct pitches, low to high
        for (int pc : chord->pitchClasses)
            if (auto p = pitchNear(pc, middle, low, high)) chosen.insert(*p);
        pitches.assign(chosen.begin(), chosen.end());
    } else {
        std::optional<int> best;
        for (int pc : chord->pitchClasses)
            if (auto p = pitchNear(pc, lastPitch, low, high); p && (!best || std::abs(*p - lastPitch) < std::abs(*best - lastPitch) ||
                                                                    (std::abs(*p - lastPitch) == std::abs(*best - lastPitch) && *p < *best)))
                best = p;
        pitches = {best.value_or(lastPitch)};
    }
    for (int p : pitches) {
        Note n = proto;
        n.id = 0;
        n.locked = false;
        n.start = hit;
        n.duration = end - hit;
        n.pitch = std::clamp(p, 0, 127);
        n.velocity = std::clamp(velocity, 1, 127);
        notes.push_back(n);
    }
    return true;
}

void applyEndingFade(std::vector<Note>& notes, Tick from, Tick end) {
    if (end <= from) return;
    for (auto& n : notes) {
        if (n.start < from || n.start >= end) continue;
        const double t = double(n.start - from) / double(end - from);
        n.velocity = std::clamp(static_cast<int>(std::lround(n.velocity * (1.0 - 0.8 * t))), 1, 127);
    }
}

void applyVelocityCurve(std::vector<Note>& notes, const MusicalTimeline& tl, int startBar, int bars, int from, int to) {
    std::map<int, std::vector<Note*>> inBar;  // bar of the section, from 0; -1 = before it
    for (auto& n : notes) {
        const auto at = tl.tickToPosition(n.start);
        if (at.ok()) inBar[std::clamp(at.value().bar - startBar, -1, bars - 1)].push_back(&n);
    }
    for (auto& [bar, group] : inBar) {
        const double target = bars > 1 && bar > 0 ? from + double(to - from) * bar / (bars - 1) : double(from);
        double mean = 0.0;
        for (const Note* n : group) mean += n->velocity;
        mean /= double(group.size());
        double scale = 1.0;  // of the distance of each note from the mean
        for (const Note* n : group) {
            const double away = n->velocity - mean;
            if (away > 0.0) scale = std::min(scale, (127.0 - target) / away);
            if (away < 0.0) scale = std::min(scale, (target - 1.0) / -away);
        }
        for (Note* n : group) n->velocity = std::clamp(static_cast<int>(std::lround(target + (n->velocity - mean) * scale)), 1, 127);
    }
}

void applyVariation(std::vector<Note>& notes, double amount, bool percussive, const std::vector<ChordEvent>& chords, const KeySignature& key, int low,
                    int high, RandomStream rng) {
    if (!(amount > 0.0) || notes.empty()) return;
    amount = std::min(amount, 1.0);
    if (percussive) {
        const int r = static_cast<int>(std::lround(20.0 * amount));
        if (r == 0) return;
        for (auto& n : notes) n.velocity = std::clamp(n.velocity + rng.range(-r, r), 1, 127);
        return;
    }
    const auto k = static_cast<std::size_t>(std::lround(0.5 * amount * double(notes.size())));
    if (k == 0) return;
    std::vector<std::size_t> order(notes.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    rng.shuffle(order);
    theory::Scale holder;
    const std::vector<int>* iv = scaleOf(key, holder);
    const int tonic = ((key.tonic % 12) + 12) % 12;
    for (std::size_t m = 0; m < k; ++m) {
        Note& n = notes[order[m]];
        const ChordEvent* c = chordAt(chords, n.start);
        const bool useChord = c && !c->pitchClasses.empty();
        const auto tone = [&](int q) {
            const int pc = ((q % 12) + 12) % 12;
            if (useChord) return std::find(c->pitchClasses.begin(), c->pitchClasses.end(), pc) != c->pitchClasses.end();
            if (!iv) return true;
            return std::find(iv->begin(), iv->end(), ((pc - tonic) % 12 + 12) % 12) != iv->end();
        };
        const auto taken = [&](int q) {
            return std::any_of(notes.begin(), notes.end(), [&](const Note& o) { return &o != &n && o.start == n.start && o.pitch == q; });
        };
        const int pref = rng.chance(0.5) ? 1 : -1;
        for (int d = 1; d <= 7; ++d) {
            bool done = false;
            for (int s : {pref, -pref}) {
                const int q = n.pitch + s * d;
                if (q < std::max(0, low) || q > std::min(127, high) || !tone(q) || taken(q)) continue;
                n.pitch = q;
                done = true;
                break;
            }
            if (done) break;
        }
    }
}

const MeterStmt* themeMeter(const Document& doc, const std::string& theme) {
    const std::string* name = &theme;
    for (std::size_t step = 0; step <= doc.themes.size(); ++step) {  // bounded: a FROM cycle is reported by the checks
        const auto t = std::find_if(doc.themes.begin(), doc.themes.end(), [&](const ThemeStmt& x) { return x.name == *name; });
        if (t == doc.themes.end()) return nullptr;
        if (t->meter) return &*t->meter;
        if (!t->from) return nullptr;
        name = &*t->from;
    }
    return nullptr;
}

std::optional<ThemeBars> themeBars(const Document& doc, const std::string& theme, const MusicalTimeline& tl, int startBar, int bars) {
    const MeterStmt* m = themeMeter(doc, theme);
    if (!m || m->denominator <= 0 || bars <= 0) return std::nullopt;
    const Rational written = Rational(m->numerator, m->denominator) * Rational(4LL * tl.ppq(), 1);
    if (written.den != 1 || written.num <= 0) return std::nullopt;
    ThemeBars out;
    out.written = written.num;
    bool other = false;
    for (int k = 0; k < bars; ++k) {
        const auto start = tl.barStart(startBar + k);
        const auto length = tl.ticksPerBar(startBar + k);
        if (!start.ok() || !length.ok()) return std::nullopt;
        if (k == 0) out.barStarts.push_back(start.value());
        out.barStarts.push_back(start.value() + length.value());
        other = other || length.value() != out.written;
    }
    if (!other) return std::nullopt;
    return out;
}

namespace {
// The items [from, to) of `items` get a total length of `target`.
void fitBar(std::vector<ThemeItem>& items, std::size_t from, std::size_t to, Tick target) {
    Tick sum = 0;
    for (std::size_t i = from; i < to; ++i) sum += items[i].second;
    while (sum > target) {
        std::size_t longest = from;
        for (std::size_t i = from; i < to; ++i)
            if (items[i].second >= items[longest].second) longest = i;
        Tick& length = items[longest].second;
        if (length <= 1) return;  // more items than ticks
        const Tick excess = sum - target;
        const Tick kept = std::max(length - excess, (length + 1) / 2);
        sum -= length - kept;
        length = kept;
    }
    items[to - 1].second += target - sum;
}
}  // namespace

std::vector<ThemeItem> regroupBars(const std::vector<ThemeItem>& items, const ThemeBars& bars, Tick at) {
    std::vector<ThemeItem> out = items;
    auto bar = static_cast<std::size_t>(std::lower_bound(bars.barStarts.begin(), bars.barStarts.end(), at) - bars.barStarts.begin());
    // The section bar `count` bars after bar b; behind the section the last bar length goes on.
    const auto barsLength = [&](std::size_t b, std::size_t count) {
        Tick sum = 0;
        for (std::size_t k = b; k < b + count; ++k) {
            const std::size_t last = std::min(k, bars.barStarts.size() - 2);
            sum += bars.barStarts[last + 1] - bars.barStarts[last];
        }
        return sum;
    };
    Tick position = 0;  // in the theme as written
    std::size_t from = 0;
    while (from < items.size()) {
        const Tick writtenBar = position / bars.written;
        std::size_t to = from;
        while (to < items.size() && position / bars.written == writtenBar) position += items[to++].second;
        // An item that sounds through whole written bars keeps them: the group covers every bar up to the next start.
        const Tick next = to < items.size() ? position / bars.written : (position + bars.written - 1) / bars.written;
        const auto count = static_cast<std::size_t>(std::max<Tick>(1, next - writtenBar));
        fitBar(out, from, to, barsLength(bar, count));
        bar += count;
        from = to;
    }
    return out;
}

Rational placedThemeLength(const Document& doc, const std::string& theme, const Rational& length, const Rational& bar) {
    const MeterStmt* m = themeMeter(doc, theme);
    if (!m || m->numerator <= 0 || m->denominator <= 0 || Rational(m->numerator, m->denominator) == bar) return length;
    const Rational bars = length / Rational(m->numerator, m->denominator);
    return Rational((bars.num + bars.den - 1) / bars.den, 1) * bar;
}

std::vector<ThemeItem> developStatement(const std::vector<ThemeItem>& items, std::string_view development, int statement, const KeySignature& key) {
    return developStatement(items, development, statement, key, nullptr);
}

std::vector<ThemeItem> developStatement(const std::vector<ThemeItem>& items, std::string_view development, int statement,
                                        const KeySignature& key, int* folded) {
    const auto fold = [folded](int p) {
        const int q = foldMidi(p);
        if (folded && q != p) ++*folded;
        return q;
    };
    if (items.empty() || statement < 0) return items;
    theory::Scale holder;
    const std::vector<int>* iv = scaleOf(key, holder);
    const int tonic = ((key.tonic % 12) + 12) % 12;
    const auto shift = [&](int p, int steps) {
        if (!iv) return fold(p + 2 * steps);
        return fold(moveBySteps(p, steps, tonic, *iv));
    };
    std::vector<ThemeItem> out = items;
    if (development == "sequential") {
        const int steps = statement % 3;
        if (steps == 0) return items;
        for (auto& [p, len] : out)
            if (p) p = shift(*p, steps);
        return out;
    }
    if (statement % 2 == 0) return items;
    const auto invert = [&]() {
        std::optional<int> axis;
        for (const auto& [p, len] : out)
            if (p) { axis = p; break; }
        if (!axis) return;
        for (auto& [p, len] : out) {
            if (!p) continue;
            if (!iv) { p = fold(2 * *axis - *p); continue; }
            const int da = absoluteDegree(*axis, tonic, *iv), dp = absoluteDegree(*p, tonic, *iv);
            const int chromatic = *p - degreePitch(dp, tonic, *iv);
            p = fold(degreePitch(2 * da - dp, tonic, *iv) - chromatic);
        }
    };
    if (development == "inversion") invert();
    else if (development == "retrograde") std::reverse(out.begin(), out.end());
    else if (development == "retrograde_inversion") {
        invert();
        std::reverse(out.begin(), out.end());
    } else if (development == "augmentation") {
        for (auto& [p, len] : out) len *= 2;
    } else if (development == "diminution") {
        for (auto& [p, len] : out) len = std::max<Tick>(1, len / 2);
    } else if (development == "fragmentation") {
        out.resize((out.size() + 1) / 2);
    } else {
        return items;  // none, or a value this version does not know
    }
    return out;
}

namespace {

int pcOf(int p) { return ((p % 12) + 12) % 12; }

bool has(const std::vector<int>& v, int x) { return std::find(v.begin(), v.end(), x) != v.end(); }

bool pitched(TrackRole r) { return r != TrackRole::Drums && r != TrackRole::Percussion; }

bool takenAt(const std::vector<Note>& notes, const Note& self, int q) {
    return std::any_of(notes.begin(), notes.end(), [&](const Note& o) { return &o != &self && o.start == self.start && o.pitch == q; });
}

// Nearest pitch to `from` (downward first on ties) whose pitch class is in `pcs`, inside [low, high] and not already
// starting at the note's tick; nullopt when none within an octave.
std::optional<int> nearestOf(const std::vector<Note>& notes, const Note& self, const std::vector<int>& pcs, int low, int high) {
    low = std::max(0, low);
    high = std::min(127, high);
    for (int d = 0; d <= 11; ++d)
        for (int q : {self.pitch - d, self.pitch + d}) {
            if (q < low || q > high || !has(pcs, pcOf(q))) continue;
            if (q != self.pitch && takenAt(notes, self, q)) continue;
            return q;
        }
    return std::nullopt;
}

void moveTo(std::vector<Note>& notes, Note& n, const std::vector<int>& pcs, int low, int high) {
    if (auto q = nearestOf(notes, n, pcs, low, high)) n.pitch = *q;
}

}  // namespace

// applyTension moved to src/generators/tension.cpp (gen::applyTension, shared with the song engine).

std::vector<CadencePoint> cadencePoints(const Document& doc, const std::vector<ChordSpan>& spans) {
    std::vector<CadencePoint> out;
    for (const auto& h : doc.harmonies) {
        if (h.cadences.empty()) continue;
        const int n = static_cast<int>(expandHarmonyBars(h).size());
        for (const auto& g : h.cadences) {
            const int bar = g.bar.value_or(n);
            if (bar < 1 || bar > n) continue;  // reported by checkHarmony
            for (std::size_t i = 0; i < spans.size(); ++i) {
                const ChordSpan& s = spans[i];
                if (s.harmony != h.name || s.harmonyBar != bar) continue;
                if (i + 1 < spans.size() && spans[i + 1].bar == s.bar) continue;  // not the last chord of the bar
                if (std::any_of(out.begin(), out.end(), [&](const CadencePoint& p) { return p.start == s.start; })) continue;  // first goal wins
                CadencePoint p;
                p.type = g.type;
                p.harmony = h.name;
                p.start = s.start;
                p.end = s.end;
                p.root = pcOf(s.root);
                p.pitchClasses = s.pitchClasses;
                if (i > 0 && spans[i - 1].end == s.start) {
                    p.prevStart = spans[i - 1].start;
                    p.prevRoot = pcOf(spans[i - 1].root);
                }
                out.push_back(std::move(p));
            }
        }
    }
    std::sort(out.begin(), out.end(), [](const CadencePoint& a, const CadencePoint& b) { return a.start < b.start; });
    return out;
}

namespace {
bool tonicArrivalOf(const CadencePoint& cp) {
    if (cp.type == "authentic" || cp.type == "plagal") return true;
    if (cp.type != "deceptive") return false;
    const int tonic = cp.prevRoot >= 0 ? pcOf(cp.prevRoot + 5) : -1;
    return tonic >= 0 && has(cp.pitchClasses, tonic);
}
}  // namespace

std::vector<int> cadenceTargets(const CadencePoint& cp) {
    std::vector<int> targets = {cp.root};
    if (cp.type == "half") targets.push_back(pcOf(cp.root + 7));
    else if (cp.type == "deceptive" && tonicArrivalOf(cp)) targets = {pcOf(cp.prevRoot + 5)};
    return targets;
}

void applyCadence(std::vector<Note>& notes, const CadencePoint& cp, TrackRole role, int low, int high) {
    if (notes.empty() || !pitched(role) || cp.end <= cp.start) return;
    const std::vector<int> targets = cadenceTargets(cp);
    const bool tonicArrival = tonicArrivalOf(cp);
    const bool stepApproach = tonicArrival && (cp.type == "authentic" || cp.type == "deceptive");
    const auto inChord = [&](const Note& n) { return n.start >= cp.start && n.start < cp.end; };
    if (role == TrackRole::Lead || role == TrackRole::Winds || role == TrackRole::Brass) {
        Note* last = nullptr;
        for (auto& n : notes)
            if (inChord(n) && (!last || n.start > last->start || (n.start == last->start && n.pitch > last->pitch))) last = &n;
        if (!last) return;
        moveTo(notes, *last, targets, low, high);
        if (last->end() < cp.end) last->duration = cp.end - last->start;
        if (!stepApproach) return;
        const Tick from = cp.prevStart >= 0 ? cp.prevStart : cp.start;
        Note* before = nullptr;
        for (auto& n : notes)
            if (n.start >= from && n.start < last->start && (!before || n.start > before->start || (n.start == before->start && n.pitch > before->pitch))) before = &n;
        if (!before) return;
        const int a = last->pitch;
        std::optional<int> best;
        for (int q : {a - 1, a + 2}) {
            if (q < std::max(0, low) || q > std::min(127, high) || (q != before->pitch && takenAt(notes, *before, q))) continue;
            if (!best || std::abs(q - before->pitch) < std::abs(*best - before->pitch)) best = q;
        }
        if (best) before->pitch = *best;
        return;
    }
    const auto firstIn = [&](Tick s0, Tick s1) {
        Note* f = nullptr;
        for (auto& n : notes)
            if (n.start >= s0 && n.start < s1 && (!f || n.start < f->start || (n.start == f->start && n.pitch < f->pitch))) f = &n;
        return f;
    };
    if (role == TrackRole::Bass) {
        if (Note* f = firstIn(cp.start, cp.end)) moveTo(notes, *f, {cp.root}, low, high);
        if (cp.type != "half" && cp.prevStart >= 0 && cp.prevRoot >= 0)
            if (Note* f = firstIn(cp.prevStart, cp.start)) moveTo(notes, *f, {cp.prevRoot}, low, high);
        return;
    }
    // chord, pad, piano and other pitched parts: the attack of the cadence chord, target on top and root at the bottom
    // MG-673: without a note at the chord onset, the first onset inside the cadence chord is shaped instead.
    Tick onset = -1;
    for (const auto& n : notes)
        if (n.start >= cp.start && n.start < cp.end && (onset < 0 || n.start < onset)) onset = n.start;
    if (onset < 0) return;
    std::vector<Note*> attack;
    for (auto& n : notes)
        if (n.start == onset) attack.push_back(&n);
    const auto byPitch = [](const Note* a, const Note* b) { return a->pitch < b->pitch; };
    Note* top = *std::max_element(attack.begin(), attack.end(), byPitch);
    moveTo(notes, *top, targets, low, high);
    if (attack.size() >= 2) {
        Note* bottom = *std::min_element(attack.begin(), attack.end(), byPitch);
        if (bottom != top) moveTo(notes, *bottom, {cp.root}, low, high);
    }
}

const Note* cadenceDecidingNote(const std::vector<Note>& notes, const CadencePoint& cp, TrackRole role) {  // MG-2639
    if (!pitched(role) || cp.end <= cp.start) return nullptr;
    const auto inChord = [&](const Note& n) { return n.start >= cp.start && n.start < cp.end; };
    if (role == TrackRole::Lead || role == TrackRole::Winds || role == TrackRole::Brass) {
        const Note* last = nullptr;
        for (const auto& n : notes)
            if (inChord(n) && (!last || n.start > last->start || (n.start == last->start && n.pitch > last->pitch))) last = &n;
        return last;
    }
    if (role == TrackRole::Bass) {
        const Note* first = nullptr;
        for (const auto& n : notes)
            if (inChord(n) && (!first || n.start < first->start || (n.start == first->start && n.pitch < first->pitch))) first = &n;
        return first;
    }
    Tick onset = -1;
    for (const auto& n : notes)
        if (inChord(n) && (onset < 0 || n.start < onset)) onset = n.start;
    if (onset < 0) return nullptr;
    const Note* top = nullptr;
    for (const auto& n : notes)
        if (n.start == onset && (!top || n.pitch > top->pitch)) top = &n;
    return top;
}

CadenceCheck cadenceMet(const std::vector<Note>& notes, const CadencePoint& cp, TrackRole role, Tick cellEnd) {
    if (!pitched(role) || cp.end <= cp.start) return CadenceCheck::Met;
    const std::vector<int> targets = cadenceTargets(cp);
    const Note* n = cadenceDecidingNote(notes, cp, role);  // MG-2639: the same note as before
    if (!n) return CadenceCheck::NoNote;
    if (role == TrackRole::Lead || role == TrackRole::Winds || role == TrackRole::Brass)
        return has(targets, pcOf(n->pitch)) && n->end() >= std::min(cp.end, cellEnd) ? CadenceCheck::Met : CadenceCheck::Missed;
    if (role == TrackRole::Bass) return pcOf(n->pitch) == cp.root ? CadenceCheck::Met : CadenceCheck::Missed;
    return has(targets, pcOf(n->pitch)) ? CadenceCheck::Met : CadenceCheck::Missed;
}

std::vector<Diagnostic> tensionRealisationDiagnostics(const Document& doc, const Arrangement& a) {
    std::vector<Diagnostic> ds;
    for (std::size_t i = 0; i < doc.sections.size(); ++i) {
        const SectionStmt& s = doc.sections[i];
        if (!s.tension || !std::isfinite(*s.tension) || *s.tension == 0.5) continue;
        std::optional<std::size_t> as;
        for (std::size_t k = 0; k < a.sections.size(); ++k)
            if (a.sections[k].name == s.name) as = k;
        if (!as) continue;
        bool pitchedEngine = false, percussiveEngine = false;
        for (const auto& c : a.cells) {
            if (c.section != *as || c.muted || c.engine.empty() || c.track >= a.tracks.size()) continue;
            (pitched(a.tracks[c.track].role) ? pitchedEngine : percussiveEngine) = true;
        }
        if (pitchedEngine) continue;
        const std::string p = idx("sections", i) + "/tension";
        if (percussiveEngine)
            warn(ds, "section " + s.name + ": TENSION " + num(*s.tension) +
                         " is realised as dynamics only (no pitched ENGINE track plays the section; density and register are not realised)",
                 p, s.loc, "give a pitched track an ENGINE in this section to realise TENSION in density and register as well");
        else
            warn(ds, "section " + s.name + ": TENSION " + num(*s.tension) +
                         " is declared but not realised (no unmuted ENGINE track plays the section; THEME material is played as written)",
                 p, s.loc, "play the section with an ENGINE track, or remove TENSION");
    }
    return ds;
}

bool followsVoicing(TrackRole role) {
    switch (role) {
        case TrackRole::Lead:
        case TrackRole::Winds:
        case TrackRole::Brass:
        case TrackRole::Bass:
        case TrackRole::Drums:
        case TrackRole::Percussion: return false;
        default: return true;
    }
}

namespace {

// The shape of `voices` (pitches from the top down), see applyVoicing.
std::vector<int> voicingShape(std::vector<int> voices, const std::string& voicing) {
    const int top = voices.front();
    for (auto& p : voices) p = top - (((top - p) % 12) + 12) % 12;
    std::sort(voices.begin(), voices.end(), std::greater<>());
    const std::size_t n = voices.size();
    if (voicing == "open") voices[n - 2] += 12;
    else if (voicing == "drop2") voices[1] -= 12;
    else if (voicing == "drop3" && n == 3) {
        // MG-2035 (version change): on three voices drop3 is drop 2 and 3 (second and third from the top an octave
        // down), so it differs from drop2 (second only) and spread (lowest only). Before, it gave the drop2 notes.
        voices[1] -= 12;
        voices[2] -= 12;
    } else if (voicing == "drop3") voices[2] -= 12;
    else if (voicing == "spread") voices[n - 1] -= 12;
    return voices;
}

}  // namespace

std::size_t applyVoicing(std::vector<Note>& notes, const std::string& voicing, int low, int high) {
    std::vector<std::size_t> order(notes.size());
    for (std::size_t i = 0; i < order.size(); ++i) order[i] = i;
    std::stable_sort(order.begin(), order.end(), [&](std::size_t x, std::size_t y) {
        return notes[x].start != notes[y].start ? notes[x].start < notes[y].start : notes[x].pitch > notes[y].pitch;
    });
    // Where each pitch is played (as the engine wrote it) and until when it sounds (after the moves so far).
    std::map<int, std::vector<Tick>> starts;
    for (const std::size_t i : order) starts[notes[i].pitch].push_back(notes[i].start);
    std::map<int, Tick> soundsUntil;
    std::size_t shaped = 0;
    for (std::size_t from = 0, to = 0; from < order.size(); from = to) {
        const Tick at = notes[order[from]].start;
        while (to < order.size() && notes[order[to]].start == at) ++to;
        std::vector<std::size_t> voices, doubles;  // note indexes, highest first
        for (std::size_t k = from; k < to; ++k) {
            const std::size_t i = order[k];
            const bool known = std::any_of(voices.begin(), voices.end(), [&](std::size_t v) { return (notes[v].pitch - notes[i].pitch) % 12 == 0; });
            (known ? doubles : voices).push_back(i);
        }
        if (voices.size() >= 3) {
            std::vector<int> pitches;
            for (const std::size_t i : voices) pitches.push_back(notes[i].pitch);
            const std::vector<int> shape = voicingShape(pitches, voicing);
            for (const int octave : {0, 12, -12}) {
                // the note that gets pitch p is the voice of the same pitch class
                std::vector<int> moved(voices.size());
                bool fits = true;
                for (std::size_t v = 0; v < voices.size() && fits; ++v) {
                    const Note& n = notes[voices[v]];
                    for (const int p : shape)
                        if ((p - n.pitch) % 12 == 0) moved[v] = p + octave;
                    const int p = moved[v];
                    fits = p >= low && p <= high;
                    fits = fits && std::none_of(doubles.begin(), doubles.end(), [&](std::size_t d) { return notes[d].pitch == p; });
                    if (const auto s = soundsUntil.find(p); fits && s != soundsUntil.end()) fits = s->second <= at;
                    if (const auto s = starts.find(p); fits && s != starts.end()) {
                        const auto next = std::upper_bound(s->second.begin(), s->second.end(), at);
                        fits = next == s->second.end() || *next >= n.end();
                    }
                }
                if (!fits) continue;
                for (std::size_t v = 0; v < voices.size(); ++v) notes[voices[v]].pitch = moved[v];
                ++shaped;
                break;
            }
        }
        for (std::size_t k = from; k < to; ++k) {
            const Note& n = notes[order[k]];
            auto& until = soundsUntil[n.pitch];
            until = std::max(until, n.end());
        }
    }
    return shaped;
}

// MG-1401: plan statements the compiler cannot realise are no-op constructs, warned like every other directive that changes no
// note (they were mgl.compile.unrealized notes in the compiler only). FOLLOW TRACK; FOLLOW HARMONY on a track with ENGINE material,
// unless it names the harmony of every section where the track plays an ENGINE (or no harmony), gives no SNAP/TRANSPOSE and the
// track plays no THEME (engines follow the section harmony; the theme follow is for engine-less tracks); a THEME beside an ENGINE
// in a track or an IN block; a PHRASE that no track plays. Contract: specs/1401-mg-1401-mgl-plan-and-diagnostics-musician-create-
// part-2-part-4/contracts/no-effect-constructs.md.
static void recordedOnlyDiagnostics(const Document& doc, const Arrangement& a, std::vector<Diagnostic>& ds) {
    for (std::size_t i = 0; i < doc.tracks.size(); ++i) {
        const TrackStmt& t = doc.tracks[i];
        const std::string p = idx("tracks", i);
        const SourceLocation at = tokenSpan(doc, p, t.loc);  // MG-881: a track-level report names the track
        if (t.follow && !followsHarmony(t)) {
            if (t.follow->kind == FollowKind::Track) {
                warn(ds, "track " + t.name + ": FOLLOW TRACK " + t.follow->target + " has no effect (the compiler does not realise FOLLOW TRACK)", p + "/follow", at,
                     "remove FOLLOW TRACK; shape the part with its ENGINE, PARAM or THEME instead");
            } else {
                bool engine = false, theme = false;
                std::string other;
                for (const auto& c : a.cells) {
                    if (c.track != i || c.muted || c.section >= a.sections.size()) continue;
                    if (c.engine.empty()) {
                        theme = theme || !c.theme.empty();
                        continue;
                    }
                    engine = true;
                    const std::string h = a.sections[c.section].harmony.value_or("main");
                    if (!t.follow->target.empty() && h != t.follow->target && other.empty()) other = a.sections[c.section].name;
                }
                std::string why;
                if (engine && t.follow->mode) why = "an ENGINE follows the section harmony; SNAP, TRANSPOSE and RELATIVE apply to THEME tracks only";
                else if (engine && !other.empty()) why = "section " + other + " plays another harmony, and its ENGINE follows that one";
                else if (engine && theme) why = "the THEME sections of a track with an ENGINE are played as written";
                if (!why.empty())
                    warn(ds, "track " + t.name + ": FOLLOW HARMONY has no effect (" + why + ")", p + "/follow", at,
                         "remove FOLLOW, or give the sections the harmony to follow; a THEME track without an ENGINE follows with SNAP, TRANSPOSE or RELATIVE");
            }
        }
        if (t.theme && t.engine)
            warn(ds, "track " + t.name + ": THEME " + *t.theme + " has no effect (the track plays its ENGINE)", p + "/theme", at,
                 "remove the THEME or the ENGINE; play the theme on an engine-less TRACK");
        for (std::size_t k = 0; k < t.overrides.size(); ++k) {
            const SectionOverride& o = t.overrides[k];
            if (o.theme && o.engine)  // MG-617: same rule as a track THEME with an ENGINE
                warn(ds, "track " + t.name + " in " + o.section + ": THEME " + *o.theme + " has no effect (the IN block plays its ENGINE)",
                     p + "/overrides/" + std::to_string(k) + "/theme", at, "remove the THEME or the ENGINE of the IN block");
        }
    }
    for (std::size_t i = 0; i < doc.phrases.size(); ++i)
        if (std::none_of(doc.tracks.begin(), doc.tracks.end(), [&](const TrackStmt& t) {  // MG-164; MG-617: or an IN block plays it
                return (!t.engine && t.theme && *t.theme == doc.phrases[i].name) ||
                       std::any_of(t.overrides.begin(), t.overrides.end(), [&](const SectionOverride& o) { return !o.engine && o.theme && *o.theme == doc.phrases[i].name; });
            }))
            warn(ds, "phrase " + doc.phrases[i].name + " has no effect (no track plays it)", idx("phrases", i), doc.phrases[i].loc,
                 "play it with THEME " + doc.phrases[i].name + " on an engine-less TRACK or IN block, or remove it");
}

std::vector<Diagnostic> directiveNoEffectDiagnostics(const Document& doc, const Arrangement& a, const MotifResolution& motifs, const MusicalTimeline& tl) {
    std::vector<Diagnostic> ds;
    // ENERGY a TO a
    for (std::size_t i = 0; i < doc.sections.size(); ++i) {
        const SectionStmt& s = doc.sections[i];
        if (s.energyTo && s.energy && *s.energyTo == *s.energy)
            warn(ds, "section " + s.name + ": ENERGY " + num(*s.energy) + " TO " + num(*s.energyTo) + " has no effect (the ramp starts and ends at the same energy)",
                 idx("sections", i) + "/energy_to", s.loc, "give a different end energy, or write ENERGY " + num(*s.energy) + " alone");
    }
    // VARIATION: realized on engine cells only
    const auto cellOf = [&](std::size_t track, const std::string& section) -> const ArrangementCell* {
        for (const auto& c : a.cells)
            if (c.track == track && c.section < a.sections.size() && a.sections[c.section].name == section) return &c;
        return nullptr;
    };
    const char* varHint = "VARIATION shapes ENGINE material only: give the track or IN block an ENGINE, use DEVELOPMENT or TRANSFORM on a theme, or remove VARIATION";
    for (std::size_t i = 0; i < doc.tracks.size(); ++i) {
        const TrackStmt& t = doc.tracks[i];
        const std::string p = idx("tracks", i);
        if (t.variation) {
            bool acts = false;
            for (const auto& c : a.cells) {
                if (c.track != i || c.muted || c.engine.empty() || c.section >= a.sections.size()) continue;
                const std::string& sec = a.sections[c.section].name;
                const bool overridden = std::any_of(t.overrides.begin(), t.overrides.end(), [&](const SectionOverride& o) { return o.section == sec && o.variation; });
                if (!overridden && *t.variation > 0.0) acts = true;
            }
            if (*t.variation <= 0.0)
                warn(ds, "track " + t.name + ": VARIATION 0 has no effect", p + "/variation", t.loc, "raise VARIATION (0..1) or remove it");
            else if (!acts)
                warn(ds, "track " + t.name + ": VARIATION has no effect (no section of the track plays ENGINE material with it)", p + "/variation", t.loc, varHint);
        }
        for (std::size_t k = 0; k < t.overrides.size(); ++k) {
            const SectionOverride& o = t.overrides[k];
            if (!o.variation) continue;
            const std::string op = p + "/overrides/" + std::to_string(k) + "/variation";
            const ArrangementCell* c = cellOf(i, o.section);
            if (*o.variation <= 0.0)
                warn(ds, "track " + t.name + " in " + o.section + ": VARIATION 0 has no effect", op, t.loc, "raise VARIATION (0..1) or remove it");
            else if (!c || c->muted || c->engine.empty())
                warn(ds, "track " + t.name + " in " + o.section + ": VARIATION has no effect (the section " +
                             (!c ? std::string("is not played by the track") : c->muted ? std::string("is muted") : std::string("plays a theme, not an ENGINE")) + ")",
                     op, t.loc, varHint);
        }
    }
    // MG-1403 (AC-5): DENSITY thins ENGINE material only (compiler: cell.density on the engine run of a cell), and the
    // track value acts only in cells without their own IN density. Section ENERGY needs something sounding in the section.
    const char* densityHint = "DENSITY thins ENGINE material only: give the track or IN block an ENGINE, or remove DENSITY";
    for (std::size_t i = 0; i < doc.tracks.size(); ++i) {
        const TrackStmt& t = doc.tracks[i];
        const std::string p = idx("tracks", i);
        const auto overridesDensity = [&](const std::string& sec) {
            return std::any_of(t.overrides.begin(), t.overrides.end(), [&](const SectionOverride& o) { return o.section == sec && o.density; });
        };
        if (t.density) {
            bool engine = false, acts = false;
            for (const auto& c : a.cells) {
                if (c.track != i || c.muted || c.engine.empty() || c.section >= a.sections.size()) continue;
                engine = true;
                if (!overridesDensity(a.sections[c.section].name)) acts = true;
            }
            if (!acts)
                warn(ds, "track " + t.name + ": DENSITY has no effect (" +
                             (engine ? std::string("every ENGINE section of the track sets its own DENSITY")
                                     : std::string("no section of the track plays ENGINE material with it")) + ")",
                     p + "/density", t.loc, engine ? std::string("remove the track DENSITY, or drop one IN DENSITY") : std::string(densityHint));
        }
        for (std::size_t k = 0; k < t.overrides.size(); ++k) {
            const SectionOverride& o = t.overrides[k];
            if (!o.density) continue;
            bool unmuted = false, engine = false;  // an unplayed section is already mgl.arr.inactive_section
            for (const auto& c : a.cells) {
                if (c.track != i || c.section >= a.sections.size() || a.sections[c.section].name != o.section) continue;
                if (c.muted) continue;
                unmuted = true;
                if (!c.engine.empty()) engine = true;
            }
            if (!engine)
                warn(ds, "track " + t.name + " in " + o.section + ": DENSITY has no effect (the section " +
                             (!unmuted ? std::string("is muted") : std::string("plays a theme, not an ENGINE")) + ")",
                     p + "/overrides/" + std::to_string(k) + "/density", t.loc, densityHint);
        }
    }
    for (std::size_t i = 0; i < doc.sections.size(); ++i) {
        const SectionStmt& s = doc.sections[i];
        if (!s.energy) continue;
        if (*s.energy == 0.5 && (!s.energyTo || *s.energyTo == 0.5)) continue;  // neutral: changes nothing by definition
        bool sounds = false, seen = false;
        for (std::size_t k = 0; k < a.sections.size() && !sounds; ++k) {
            const ArrangementSection& as = a.sections[k];
            if (as.name != s.name) continue;
            seen = true;
            for (const auto& c : a.cells)
                if (c.section == k && !c.muted) { sounds = true; break; }
            for (const auto& pt : doc.patches)
                if (pt.from <= as.startBar + as.bars - 1 && pt.to >= as.startBar) { sounds = true; break; }
        }
        if (seen && !sounds)
            warn(ds, "section " + s.name + ": ENERGY has no effect (no track plays the section and no PATCH note falls in it)", idx("sections", i) + "/energy", s.loc,
                 "let a track play the section (SECTIONS, or remove its MUTE), or remove ENERGY");
    }
    // DEVELOPMENT: realized on every second statement of a tiled theme
    for (std::size_t i = 0; i < doc.themes.size(); ++i) {
        const ThemeStmt& th = doc.themes[i];
        if (!th.development) continue;
        const std::string p = idx("themes", i) + "/development";
        if (*th.development == "none") {
            warn(ds, "theme " + th.name + ": DEVELOPMENT NONE has no effect (the theme is played as written)", p, th.loc, "remove DEVELOPMENT NONE, or choose a development");
            continue;
        }
        const auto m = motifs.motifs.find(th.name);
        if (m == motifs.motifs.end()) continue;  // unresolved themes are reported by motif resolution
        Rational whole{0, 1};
        for (const auto& mn : m->second.notes) whole = whole + mn.length;
        const Rational ticks = whole * Rational(4LL * tl.ppq(), 1);
        if (ticks.den != 1 || ticks.num <= 0) continue;  // inexact themes are compile errors
        bool played = false, developed = false;
        for (const auto& c : a.cells) {
            if (c.muted || !c.engine.empty() || c.theme != th.name || c.section >= a.sections.size()) continue;
            played = true;
            const auto& sec = a.sections[c.section];
            if (ticks.num < sec.endTick - sec.startTick) developed = true;
        }
        if (!played)
            warn(ds, "theme " + th.name + ": DEVELOPMENT has no effect (no theme track plays the theme)", p, th.loc,
                 "play the theme on an engine-less TRACK (THEME " + th.name + ") or remove DEVELOPMENT");
        else if (!developed)
            warn(ds, "theme " + th.name + ": DEVELOPMENT has no effect (every section that plays it holds only one statement)", p, th.loc,
                 "lengthen the section or shorten the theme so a second, developed statement fits");
    }
    // VOICING acts where a chord track plays the harmony (MG-1518); CADENCE where a pitched ENGINE cell plays a goal bar
    for (std::size_t i = 0; i < doc.harmonies.size(); ++i) {
        const HarmonyStmt& h = doc.harmonies[i];
        const std::string label = h.name.empty() ? std::string("harmony") : "harmony " + h.name;
        const bool voiced = std::any_of(a.cells.begin(), a.cells.end(), [&](const auto& c) {
            return !c.muted && !c.engine.empty() && c.section < a.sections.size() && c.track < a.tracks.size() && followsVoicing(a.tracks[c.track].role) &&
                   a.sections[c.section].harmony.value_or("main") == h.name;
        });
        if (h.voicing && !voiced)
            warn(ds, label + ": VOICING has no effect (no ENGINE track that plays chords uses the harmony)", idx("harmonies", i) + "/voicing", h.loc,
                 "remove VOICING, or add a chord or pad track with an ENGINE");
        if (h.cadences.empty()) continue;
        const int n = static_cast<int>(expandHarmonyBars(h).size());
        bool acts = false;
        for (const auto& c : a.cells) {
            if (acts) break;
            if (c.muted || c.engine.empty() || c.section >= a.sections.size() || c.track >= a.tracks.size()) continue;
            if (a.tracks[c.track].role == TrackRole::Drums || a.tracks[c.track].role == TrackRole::Percussion) continue;
            const ArrangementSection& sec = a.sections[c.section];
            if (sec.harmony.value_or("main") != h.name) continue;
            for (const auto& g : h.cadences) {
                const int bar = g.bar.value_or(n);
                if (bar >= 1 && bar <= n && bar <= sec.bars) acts = true;
            }
        }
        if (!acts)
            warn(ds, label + ": CADENCE has no effect on the notes (no section playing the harmony reaches the cadence bar with a pitched ENGINE track)",
                 idx("harmonies", i) + "/cadences", h.loc,
                 "play the harmony in a section at least as long as the cadence bar with an ENGINE track, or write the cadence notes in a THEME");
    }
    // MG-673 (R6-013): section TENSION that the arrangement cannot realise (declared but not realised, or dynamics only)
    for (auto& d : tensionRealisationDiagnostics(doc, a)) ds.push_back(std::move(d));
    recordedOnlyDiagnostics(doc, a, ds);  // MG-1401
    return ds;
}

}  // namespace mg::mgl
