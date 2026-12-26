// MG-3571: MG Chart expansion. A port of the building half of the pipeline builders (Builder.build, write_bends,
// control, ornament, gesture, inside, diatonic, funk swung) and of kit.Part.note/cc/bend, kit.Song.section/tempo.
// Ticks stay doubles until the builder's own int() (truncation), so every tick lands where the builder put it.
// Rules version: kTimingRules ("mgchart-timing/1"). Qt-free, no I/O. See specs/3571-*/research.md.
#include <algorithm>
#include <cmath>
#include <iterator>
#include <map>
#include <optional>
#include <set>

#include "midigenesis/core/py_random.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/mgl/chart_text.h"
#include "midigenesis/midi/smf.h"

namespace mg::chart {

namespace {

constexpr int kStep = 120;  // ticks per sixteenth (kit.STEP)
constexpr int kPpq = 480;

int pyInt(double v) { return static_cast<int>(std::trunc(v)); }  // Python int() of a float
int clampInt(int v, int lo, int hi) { return std::max(lo, std::min(hi, v)); }

struct Placed {  // [lane, tick, length, pitches, vel, voice, marks] of the builder's `placed`
    std::string lane;
    double at = 0;
    double length = 0;  // sixteenths
    std::vector<int> pitches;
    int vel = 0;
    std::string marks;
    std::string eventId, useId;
    NoteTrace trace;  // MG-3595: key without the part
    // MG-4037: ticks the note sounds ahead of its written step by its own negative late (0 otherwise), and its pattern
    double early = 0;
    std::string pattern;
    // MG-4221: the place of a hit (HitPlace) before rounding
    double place = 0, written = 0;
    int loud = 0, line = 0;
};

struct BendSource {  // MG-4575: the BEND line a gesture came from
    const Pattern* pattern = nullptr;
    const Control* control = nullptr;
    double base = 0;    // tick of the pattern's first step in this pass
    double length = 0;  // of the ramp as played, in sixteenths
    std::string use;
};
struct Gesture {
    std::vector<std::pair<double, double>> points;  // (tick, half steps)
    double back = 0;
    std::optional<BendSource> source{};
};

// funk swung(): the second sixteenth of every eighth moves later
double swung(double pos, double sw) {
    if (sw == 50) return pos;
    const double pair = 2.0 * std::trunc(py::floorDiv(pos, 2) + 1e-9);
    const double f = pos - pair, a = sw / 50;
    return pair + (f <= 1 ? f * a : a + (f - 1) * (2 - a));
}

// ANVIL layers (industrial lanes.py): lane, pitch, loudness, length in sixteenths
struct AnvilLayer {
    const char* lane;
    int pitch, vel, length;
};
const std::vector<AnvilLayer>& anvilLayers(const std::string& voice) {
    static const std::vector<AnvilLayer> small = {{"METAL", 38, 120, 2}, {"METAL", 49, 100, 2}};
    static const std::vector<AnvilLayer> large = {{"IMPACT", 40, 100, 3}, {"METAL", 30, 124, 3}, {"METAL", 37, 112, 2}};
    static const std::vector<AnvilLayer> far = {{"METAL", 30, 84, 3}, {"METAL", 37, 60, 2}};
    return voice == "large" ? large : voice == "small" ? small : far;
}

class Builder {
public:
    Builder(ChartDocument& doc, const ExpandOptions& opt)
        : d_(doc), info_(dialectInfo(doc.dialect)), rng_(static_cast<std::uint64_t>(doc.seed < 0 ? -doc.seed : doc.seed)) {
        song_.title = doc.title;
        grid_ = opt.writtenGrid;
        song_.credit = !opt.credit.empty() ? opt.credit : creditText(info_, opt.model, opt.buildDate);
        song_.ppq = doc.ppq;
        if (doc.declaredKey && !opt.legacyKeylessSmf && !doc.exactMap) {
            midi::RawTrack conductor;
            midi::appendKeySignature(conductor, 0, *doc.declaredKey);
            for (auto& e : conductor.events) song_.meta.push_back({0, e.metaType, std::move(e.data)});
        }
        std::set<int> applied;  // MG-3747: SOUND lines whose program is written
        for (const auto& l : info_.lanes) {
            BuiltLane bl;
            bl.info = l;
            if (auto m = doc.laneMidi.find(l.code); m != doc.laneMidi.end()) {  // MG-3714: LANE line
                bl.info.channel = m->second.channel;
                bl.program = m->second.program;
                if (bl.program) bl.programSource = "lane";
                if (!m->second.name.empty()) bl.info.trackName = m->second.name;  // MG-3729
            }
            if (opt.soundPrograms && !bl.program) {  // MG-3747: own SOUND line, then SOUND KIT for drum lanes
                const bool drum = std::find(info_.drumLanes.begin(), info_.drumLanes.end(), l.code) != info_.drumLanes.end();
                auto s = doc.soundPrograms.find(l.code);
                const char* source = "sound";
                if (s == doc.soundPrograms.end() && drum) s = doc.soundPrograms.find("KIT"), source = "kit";
                if (s != doc.soundPrograms.end()) {
                    bl.program = s->second.first;
                    bl.programSource = source;
                    applied.insert(s->second.second);
                }
            }
            song_.lanes.push_back(std::move(bl));
        }
        // MG-3747: a SOUND line whose program is written no longer "writes nothing" (CHART 3 warning dropped).
        if (!applied.empty())
            doc.problems.erase(std::remove_if(doc.problems.begin(), doc.problems.end(),
                                              [&](const Diagnostic& p) {
                                                  return !p.songLevel && applied.count(p.span.line) &&
                                                         p.message.rfind("warning: SOUND writes nothing", 0) == 0;
                                              }),
                               doc.problems.end());
        // MG-4283: with the option on, a line still not used lost its place to another line.
        if (opt.soundPrograms)
            for (auto& p : doc.problems)
                if (!p.songLevel && p.message.rfind("warning: SOUND writes nothing into the MIDI unless", 0) == 0)
                    p.message = "warning: SOUND writes nothing into the MIDI here (another LANE or SOUND line gives this track's program)";
        begins_.resize(song_.lanes.size());
        gestures_.resize(song_.lanes.size());
        if (doc.exactMap) {  // MG-3714: the MAP events are the whole tempo, metre and key map
            for (const auto& e : doc.map) song_.meta.push_back({e.tick, e.kind, e.data});
        } else {
            tempo(0, doc.tempo);
        }
    }
    BuiltSong build();

private:
    ChartDocument& d_;
    const DialectInfo& info_;
    pyrandom::PyRandom rng_;
    bool grid_ = false;  // MG-3671: the written grid (no swing, no late=, no looseness)
    BuiltSong song_;
    std::optional<Metre> metre_;
    std::vector<std::pair<std::int64_t, int>> takeEnds_;  // MG-3729: MAP charts: (TAKE note end, line)
    std::vector<std::vector<std::pair<double, int>>> begins_;  // per lane: (written start, real start)
    std::vector<std::vector<Gesture>> gestures_;

    int randint(int a, int b) { return a + static_cast<int>(rng_.randbelow(static_cast<std::uint64_t>(b - a + 1))); }
    int lane(const std::string& code) const {
        const int i = info_.laneIndex(code);
        if (i < 0) py::raise("KeyError", "'" + code + "'");
        return i;
    }
    void say(int n, const std::string& what) {
        Diagnostic g;
        g.span = statementSpan(d_, n);
        g.message = what;
        g.excerpt = n ? py::firstChars(py::strip(d_.lines[static_cast<std::size_t>(n - 1)]), 90) : "";
        g.phase = Phase::Expand;
        classifyDiagnostic(g);
        d_.problems.push_back(std::move(g));
    }
    void remark(const std::string& what) {
        Diagnostic g;
        g.songLevel = true;
        g.message = what;
        g.phase = Phase::Expand;
        classifyDiagnostic(g);
        d_.problems.push_back(std::move(g));
    }

    // kit.Song
    void tempo(double t, double bpm) {
        const auto v = static_cast<std::uint32_t>(std::trunc(60e6 / bpm));
        song_.meta.push_back({pyInt(t), 0x51, {static_cast<std::uint8_t>(v >> 16), static_cast<std::uint8_t>(v >> 8), static_cast<std::uint8_t>(v)}});
    }
    std::vector<int> section(const std::string& name, int bars, const Metre& m) {
        if (!metre_ || !(*metre_ == m)) {
            static const std::map<int, int> denCode = {{2, 1}, {4, 2}, {8, 3}, {16, 4}};
            if (m.num < 0 || m.num > 255) py::raise("ValueError", "bytes must be in range(0, 256)");
            if (!d_.exactMap) song_.meta.push_back({song_.now, 0x58, {static_cast<std::uint8_t>(m.num), static_cast<std::uint8_t>(denCode.at(m.den)), 24, 8}});
            metre_ = m;
        }
        if (!name.empty()) song_.meta.push_back({song_.now, 6, std::vector<std::uint8_t>(name.begin(), name.end())});
        const std::int64_t whole = static_cast<std::int64_t>(m.num) * 4 * d_.ppq;
        if (d_.ppq != kPpq && whole % m.den != 0) py::raise("ValueError", "a bar of this metre is not a whole number of ticks at this PPQ");
        const int size = static_cast<int>(py::floorDivInt(whole, m.den));
        std::vector<int> out;
        for (int i = 0; i < bars; ++i) out.push_back(song_.now + i * size);
        song_.now += bars * size;
        return out;
    }
    // kit.Part
    void note(int li, double t, double steps, const std::vector<int>& ps, int vel, const Placed& src) {
        BuiltLane& l = song_.lanes[static_cast<std::size_t>(li)];
        const int dt = l.info.loose && !grid_ ? randint(-l.info.loose, l.info.loose) : 0;
        for (std::size_t pi = 0; pi < ps.size(); ++pi) {
            const int p = ps[pi];
            const int v = clampInt(vel + (l.info.spread ? randint(-l.info.spread, l.info.spread) : 0), 1, 127);
            NoteTrace tr = src.trace;
            tr.part = static_cast<int>(pi);
            tr.key += "/p" + std::to_string(pi);
            l.notes.push_back({std::max(0, pyInt(t + dt)), std::max(20, pyInt(steps * kStep)), p, v, src.eventId, src.useId, std::move(tr), false,
                               {std::max(0, pyInt(src.place)), clampInt(src.loud, 1, 127), src.line, src.written}});
        }
    }
    void cc(int li, double t, int number, double value, const std::string& placement = {}, int repeat = -1) {
        BuiltLane& l = song_.lanes[static_cast<std::size_t>(li)];
        l.events.push_back({pyInt(t), {static_cast<std::uint8_t>(0xB0 | l.info.channel), static_cast<std::uint8_t>(number),
                                       static_cast<std::uint8_t>(clampInt(pyInt(value), 0, 127))}, placement, repeat});
    }
    void bend(int li, double t, double semis) {
        BuiltLane& l = song_.lanes[static_cast<std::size_t>(li)];
        const int v = clampInt(pyInt(8192 + semis * 4096), 0, 16383);
        l.events.push_back({pyInt(t), {static_cast<std::uint8_t>(0xE0 | l.info.channel), static_cast<std::uint8_t>(v & 127),
                                       static_cast<std::uint8_t>(v >> 7)}});
    }

    void gesture(int li, std::vector<std::pair<double, double>> points, double hold = 0) {
        const double back = points.back().first + hold;
        gestures_[static_cast<std::size_t>(li)].push_back({std::move(points), back});
    }
    void control(const std::vector<int>& voices, double t, const std::string& kind, const std::vector<double>& v,
                 const std::string& placement, int repeat) {
        for (int li : voices) {
            if (kind == "DIP") {
                std::vector<std::pair<double, double>> pts;
                for (int k = 0; k < 9; ++k) pts.emplace_back(t + k * v[1] * kStep / 8, v[0] * (1 - std::abs(k - 4) / 4.0));
                gesture(li, std::move(pts));
            } else if (kind == "BEND") {
                const double a = v[0], b = v[1], n = v[2];
                std::vector<std::pair<double, double>> pts;
                for (int k = 0; k < 17; ++k) pts.emplace_back(t + k * n * kStep / 16, a + (b - a) * k / 16);
                gesture(li, std::move(pts), 30);
            } else {
                std::vector<double> w = v;
                if (kind == "SWELL") w.insert(w.begin(), 11.0);
                const double a = w[1], b = w[2], n = w[3];
                for (int k = 0; k < 17; ++k) cc(li, t + k * n * kStep / 16, pyInt(w[0]), a + (b - a) * k / 16, placement, repeat);
            }
        }
    }
    void ornament(int li, double at, double length, const std::string& marks) {
        const double n = std::min(length, 2.0);
        if (marks.find('/') != std::string::npos) {
            std::vector<std::pair<double, double>> pts;
            for (int k = 0; k < 9; ++k) pts.emplace_back(at + k * n * kStep / 16, -2 * (1 - k / 8.0));
            gesture(li, std::move(pts));
        }
        if (marks.find('\\') != std::string::npos) {
            std::vector<std::pair<double, double>> pts;
            for (int k = 0; k < 9; ++k) pts.emplace_back(at + (length - n + k * n / 8) * kStep, -2.0 * k / 8);
            gesture(li, std::move(pts), 40);
        }
        if (marks.find('~') != std::string::npos) {
            cc(li, at + length * kStep * .4, 1, 70);
            cc(li, at + length * kStep, 1, 0);
        }
    }
    static bool inside(double at, const Use& u, const std::vector<int>& starts, const std::vector<int>& ends) {
        for (int i = u.a; i <= u.b; ++i)
            if (starts[static_cast<std::size_t>(i)] - 1 <= at && at < ends[static_cast<std::size_t>(i)] - 1)
                return starts[static_cast<std::size_t>(i)] + u.st * kStep - 1 <= at && at < starts[static_cast<std::size_t>(i)] + u.en * kStep - 1;
        return false;
    }
    int diatonic(int p, int steps) const {
        if (!d_.scale || d_.scale->empty()) py::raise("TypeError", "'NoneType' object is not iterable");
        std::vector<int> ladder;
        for (int o = 0; o < 11; ++o)
            for (int x : *d_.scale) ladder.push_back(o * 12 + x);
        int i = 0;
        if (p >= ladder[0])
            for (int k = 0; k < static_cast<int>(ladder.size()); ++k)
                if (ladder[static_cast<std::size_t>(k)] <= p) i = k;
        return ladder[static_cast<std::size_t>(clampInt(i + steps, 0, static_cast<int>(ladder.size()) - 1))];
    }
    std::vector<int> coverLanes(const std::string& part) const {
        std::vector<int> out;
        for (const auto& c : info_.covers(part)) out.push_back(lane(c));
        return out;
    }
    // MG-4187, MG-4575: a note taken by a word that covers several lanes (KIT, ANVIL) though its own pattern is not one of that part
    bool ofAnotherPart(const Placed& x, const std::string& part) const {
        const Pattern* from = d_.pattern(x.pattern);
        return from && from->part != part;
    }
    void writeBends();
    void bendFalls(std::size_t li, const std::vector<Gesture>& ready, const std::map<int, double>& bends);
    void keepLouderHits();
    void doSection(std::size_t si, std::set<std::string>& used);
};

void Builder::doSection(std::size_t si, std::set<std::string>& used) {
    const Section& sec = d_.sections[si];
    std::map<std::string, std::size_t> beforeTake;
    for (const auto& entry : sec.takes)
        beforeTake[entry.first] = song_.lanes[static_cast<std::size_t>(lane(entry.first))].notes.size();
    std::vector<int> starts;
    for (std::size_t i = 0; i < sec.metres.size(); ++i) {
        const auto s = section(i == 0 ? sec.name : std::string(), 1, sec.metres[i]);
        starts.insert(starts.end(), s.begin(), s.end());
    }
    std::vector<int> ends(starts.begin() + 1, starts.end());
    ends.push_back(song_.now);
    const auto S = [&](int i) { return starts[static_cast<std::size_t>(i)]; };
    const auto E = [&](int i) { return ends[static_cast<std::size_t>(i)]; };
    for (const auto& tc : sec.tempo) {
        if (tc.values.size() == 1) {
            tempo(S(tc.a), tc.values[0]);
        } else {
            const int n = std::max(1, static_cast<int>(py::floorDivInt(E(tc.b) - S(tc.a), kStep * 2)));
            for (int k = 0; k <= n; ++k)
                tempo(S(tc.a) + k * kStep * 2 - (k == n ? 1 : 0), tc.values[0] + (tc.values[1] - tc.values[0]) * k / n);
        }
    }
    std::vector<Placed> placed;
    for (const Use& u : sec.uses) {
        const Pattern* pp = d_.pattern(u.pattern);
        if (!pp) py::raise("KeyError", "'" + u.pattern + "'");
        const Pattern& p = *pp;
        used.insert(p.name);
        const auto cov = info_.covers(p.part);
        if (u.over) {
            // MG-4187: a KIT `over` also clears the lanes of drum patterns of their own placed above it (CONGA, PERC, ...);
            // the note names them and their removed notes. The notes go exactly as before.
            std::map<std::pair<std::string, std::string>, int> lost;  // (pattern, lane) -> notes removed
            std::vector<std::pair<std::string, std::string>> lostOrder;
            std::erase_if(placed, [&](const Placed& x) {
                const bool gone = std::find(cov.begin(), cov.end(), x.lane) != cov.end() && inside(x.at, u, starts, ends);
                if (gone && p.part == "KIT" && ofAnotherPart(x, "KIT") && lost[{x.pattern, x.lane}]++ == 0)
                    lostOrder.emplace_back(x.pattern, x.lane);
                return gone;
            });
            if (!lostOrder.empty()) {
                std::string what;
                for (std::size_t k = 0; k < lostOrder.size(); ++k)
                    what += std::string(k == 0 ? "" : k + 1 == lostOrder.size() ? " and " : ", ") + std::to_string(lost[lostOrder[k]]) +
                            " note(s) of pattern " + lostOrder[k].first + " on " + lostOrder[k].second;
                const std::string where = u.a == u.b ? "bar " + std::to_string(u.a + 1)
                                                     : "bars " + std::to_string(u.a + 1) + "-" + std::to_string(u.b + 1);
                say(u.line, "note: KIT over removes " + what + " in " + where +
                                ": over clears every drum lane, and these patterns stand above the KIT use in this section, so they do not "
                                "play there. Write them after the KIT use to keep them.");
            }
        } else if (p.kind != "drums" && p.kind != "anvil" &&
                   std::any_of(placed.begin(), placed.end(), [&](const Placed& x) { return x.lane == p.part && inside(x.at, u, starts, ends); })) {
            say(u.line, "note: " + p.part + " already plays here, both sound together (write 'over' to replace)");
        }
        const int size = p.size();
        const int total = p.bars * size;
        struct Span3 {
            int t, b;
            int rep;  // MG-3595: the pattern pass inside the placement
        };
        std::vector<Span3> spans;
        if (u.loop) {
            const auto reps = py::floorDivInt(E(u.b) - S(u.a), static_cast<std::int64_t>(total) * kStep);
            for (std::int64_t k = 0; k < reps + 1; ++k)
                for (int b = 0; b < p.bars; ++b)
                    spans.push_back({static_cast<int>(S(u.a) + k * total * kStep) + b * size * kStep, b, static_cast<int>(k)});
        } else {
            for (int i = u.a; i <= u.b; ++i) {
                if (u.once && i - u.a + u.start >= p.bars) continue;
                spans.push_back({S(i), static_cast<int>(((i - u.a + u.start) % p.bars + p.bars) % p.bars),
                                 static_cast<int>(py::floorDivInt(i - u.a + u.start, p.bars))});
            }
            bool narrower = false;
            for (int i = u.a; i <= u.b; ++i)
                if (!(sec.metres[static_cast<std::size_t>(i)] == p.metre) && stepsIn(sec.metres[static_cast<std::size_t>(i)]) < size) narrower = true;
            if (narrower && stepsIn(sec.metres[static_cast<std::size_t>(u.a)]) != size)
                say(u.line, "pattern " + p.name + " has bars of " + py::formatG(size) + " sixteenths, the section " +
                                py::formatG(stepsIn(sec.metres[static_cast<std::size_t>(u.a)])));
        }
        const int lo = S(u.a), hi = E(u.b);
        double sw = 50.0;
        if (info_.funk() || d_.version >= 3) {  // MG-3620 step 2: CHART 3 reads swing in both dialects
            sw = p.swing ? *p.swing : sec.swing ? *sec.swing : d_.swing;
            if ((p.unit != 0.5 && p.unit != 1 && p.unit != 2) || (p.metre.den == 8 && p.metre.num % 3 == 0)) sw = 50.0;
        }
        int lastPass = -1;  // MG-4575
        for (const auto& sp : spans) {
            int bar = -1;
            for (std::size_t i = 0; i < starts.size(); ++i)
                if (starts[i] <= sp.t && sp.t < ends[i]) {
                    bar = static_cast<int>(i);
                    break;
                }
            if (bar < 0 || u.skip.count(bar)) continue;
            const int stop = u.loop ? hi : E(bar);
            if (sp.t < stop && sp.rep != lastPass) song_.plays[p.name].push_back(sp.t);  // a loop's last pass can start after the use
            lastPass = sp.rep;
            for (const auto& e : p.events) {
                if (e.bar != sp.b) continue;
                double at = sp.t + e.step * kStep;
                if (at >= stop - 1 || !inside(at, u, starts, ends)) continue;
                const double writtenAt = at;  // MG-4221: the step, the place and the loudness there, on the written grid too
                const double place = info_.funk() || d_.version >= 3 ? sp.t + swung(e.step, sw) * kStep + p.late * kStep / 100 : at;
                if (!grid_) at = place;
                const auto fadeAt = [&](double x) { return (u.fade0 + (u.fade1 - u.fade0) * (x - lo) / std::max(1, hi - lo)) / 100; };
                const double f = fadeAt(at);
                std::vector<int> ps = e.pitches;
                if (p.kind != "drums" && p.kind != "anvil")
                    for (int& x : ps) x += u.up;
                if (std::any_of(ps.begin(), ps.end(), [](int x) { return x < 0 || x > 127; })) continue;
                const int v = clampInt(pyInt((e.vel + u.vel) * f), 1, 127);
                const int loud = grid_ ? clampInt(pyInt((e.vel + u.vel) * fadeAt(place)), 1, 127) : v;
                NoteTrace tr;
                tr.event = e.id;
                tr.placement = u.id;
                tr.repeat = sp.rep;
                tr.key = e.id + "@" + u.id + "/r" + std::to_string(sp.rep);
                // MG-4037: the part of the push that is the note's own negative late (swing only delays)
                const double early = (info_.funk() || d_.version >= 3) && !grid_ && p.late < 0 ? -(p.late * kStep / 100.0) : 0.0;
                const std::size_t firstPlaced = placed.size();
                const auto voiced = [&tr](std::size_t j) {
                    NoteTrace t = tr;
                    t.key += ".v" + std::to_string(j);
                    return t;
                };
                if (p.kind == "anvil") {
                    std::size_t j = 0;
                    for (const auto& layer : anvilLayers(e.voice)) {
                        placed.push_back({layer.lane, at, static_cast<double>(layer.length), {layer.pitch}, pyInt(layer.vel * v / 100.0), "", e.id, u.id, voiced(j++)});
                        placed.back().loud = pyInt(layer.vel * loud / 100.0);
                    }
                } else if (p.kind == "drums") {
                    for (std::size_t j = 0; j < ps.size(); ++j) {
                        const int q = ps[j];
                        std::string ln = p.part;
                        if (p.part == "KIT") {
                            ln = info_.drumLaneOfPitch(q);
                            if (ln.empty()) py::raise("UnknownDrum", "pitch " + std::to_string(q) + " in KIT pattern " + p.name + " is no drum");
                        }
                        placed.push_back({ln, at, e.length, {q}, v, "", e.id, u.id, voiced(j)});
                    }
                } else {
                    placed.push_back({p.part, at, e.length, ps, v, e.marks, e.id, u.id, tr});
                }
                for (std::size_t k = firstPlaced; k < placed.size(); ++k) {
                    placed[k].early = early;
                    placed[k].pattern = p.name;
                    placed[k].place = place;
                    placed[k].written = writtenAt;
                    placed[k].line = e.line;
                    if (p.kind != "anvil") placed[k].loud = loud;
                }
            }
            for (const auto& c : p.controls)
                if (c.bar == sp.b && sp.t + c.step * kStep < stop) {
                    std::vector<double> v = c.values;
                    // MG-3620 step 2 (owner decision 126): in CHART 3 a ramp stops at the end of its pattern.
                    const double room = static_cast<double>(p.bars) * size - (static_cast<double>(c.bar) * size + c.step);
                    if (d_.version >= 3 && !v.empty() && v.back() > room) v.back() = room;
                    control(coverLanes(p.part), sp.t + c.step * kStep, c.kind, v, u.id, sp.rep);
                    if (c.kind == "BEND" && v[1] != 0)  // MG-4575: checked in bendFalls once every note and bend is known
                        for (int li : coverLanes(p.part))
                            gestures_[static_cast<std::size_t>(li)].back().source =
                                BendSource{&p, &c, sp.t - static_cast<double>(c.bar) * size * kStep, v[2], u.id};
                }
            if (p.pump) {
                const double pump = *p.pump;
                const int beats = static_cast<int>(py::floorDivInt(stop - sp.t, kStep));
                const double vals[4] = {pump, pump + (127 - pump) * .3, pump + (127 - pump) * .8, 127};
                for (int beat = 0; beat < beats; beat += 4)
                    for (int k = 0; k < 4; ++k)
                        for (int li : coverLanes(p.part)) cc(li, sp.t + (beat + k) * kStep, 11, vals[k], u.id, sp.rep);
            }
        }
    }
    // MG-4037: an early note before the section's first tick is found by its written time (derived lanes, mutes); every
    // other note keeps its sounding time, as before.
    const auto written = [&](const Placed& x) { return x.early > 0 && x.at < starts.front() ? x.at + x.early : x.at; };
    // derived lanes and layers
    std::set<std::string> own;
    for (const auto& x : placed) own.insert(x.lane);
    struct Job {
        int a, b;
        const Derive* d;
        bool go;
        std::string label;  // MG-3595 derivation: "s<section>.d<line>" or "L<layer>"
    };
    std::vector<Job> jobs;
    for (std::size_t j = 0; j < sec.derived.size(); ++j)
        jobs.push_back({sec.derived[j].a, sec.derived[j].b, &sec.derived[j].derive, true, "s" + std::to_string(si) + ".d" + std::to_string(j)});
    for (std::size_t j = 0; j < d_.layers.size(); ++j) {
        const auto& l = d_.layers[j];
        if (!l.sections || std::find(l.sections->begin(), l.sections->end(), sec.name) != l.sections->end()) {
            jobs.push_back({0, sec.bars - 1, &l.derive, !own.count(l.derive.to), "L" + std::to_string(j)});
            // MG-4187: name the LAYER this section leaves out, and the use that cancels it (MG-4268); only when its source lane
            // plays in the section, since otherwise nothing is lost
            const bool sourcePlays = std::any_of(placed.begin(), placed.end(), [&](const Placed& x) { return x.lane == l.derive.from; });
            if (!jobs.back().go && sourcePlays) {
                std::string who, where;
                for (const auto& x : placed)
                    if (x.lane == l.derive.to) {
                        who = x.pattern;
                        for (const Use& u : sec.uses)
                            if (u.id == x.useId && u.line > 0)
                                where = " (its use on line " + std::to_string(u.line) + ", bar" +
                                        (u.a == u.b ? " " + std::to_string(u.a + 1) : "s " + std::to_string(u.a + 1) + "-" + std::to_string(u.b + 1)) + ")";
                        break;
                    }
                say(l.line, "note: LAYER into " + l.derive.to + " on line " + std::to_string(l.line) + " is left out of section \"" + sec.name +
                                "\": pattern " + who + where + " already plays on " + l.derive.to +
                                " there, and one use on the lane leaves the layer out of the whole section. To hear both, write the derived line in the section (" +
                                l.derive.to + " from " + l.derive.from + ") or move that pattern to another lane.");
            }
        }
    }
    std::map<std::string, int> children;  // MG-3595: children made so far per parent key in this section
    for (const auto& job : jobs) {
        if (!job.go) continue;
        const Derive& o = *job.d;
        std::vector<Placed> from;
        for (const auto& x : placed)
            if (x.lane == o.from && S(job.a) - 1 <= written(x) && written(x) < E(job.b) - 1) from.push_back(x);
        for (const auto& x : from) {
            if (!(o.get("min", 0) - .2 <= x.length + .2) || x.length > o.get("max", 999)) continue;
            std::vector<int> ps = x.pitches;
            if (o.get("top", 0) != 0) ps = {*std::max_element(ps.begin(), ps.end())};
            if (o.has("steps"))
                for (int& q : ps) q = diatonic(q, pyInt(o.get("steps", 0)));
            for (int& q : ps) q += pyInt(o.get("up", 0));
            if (o.to == "SUB") {
                ps.resize(std::min<std::size_t>(ps.size(), 1));
                for (int& q : ps) q += 12 * std::max<int>(0, static_cast<int>(-py::floorDivInt(-(23 - q), 12)));
            }
            const double at = x.at + o.get("later", 0) * kStep;
            if (at < E(job.b) - 1 && std::all_of(ps.begin(), ps.end(), [](int q) { return 0 <= q && q <= 127; })) {
                NoteTrace tr = x.trace;
                tr.parent = x.trace.key;
                tr.derivation = job.label;
                tr.child = children[x.trace.key]++;
                tr.key = x.trace.key + ">" + job.label + ".c" + std::to_string(tr.child);
                placed.push_back({o.to, at, o.has("len") ? o.get("len", 0) : x.length, ps, clampInt(pyInt(x.vel + o.get("vel", 0)), 1, 127), x.marks, "", "", std::move(tr)});
                // MG-4037: the parent's push, less any later shift; an earlier shift is not the note's own late
                placed.back().early = o.get("later", 0) >= 0 ? std::max(0.0, x.early - o.get("later", 0) * kStep) : x.early;
                placed.back().pattern = x.pattern;
                placed.back().place = x.place + o.get("later", 0) * kStep;  // MG-4221
                placed.back().written = x.written + o.get("later", 0) * kStep;
                placed.back().loud = clampInt(pyInt(x.loud + o.get("vel", 0)), 1, 127);
                placed.back().line = x.line;
            }
        }
    }
    // mutes
    for (const auto& m : sec.mutes) {
        std::set<std::string> who;
        for (const auto& x : m.who) {
            if (!info_.kindOf(x).empty())
                for (const auto& y : info_.covers(x)) who.insert(y);
            else who.insert(x);
        }
        const bool all = who.count("ALL") != 0, ring = who.count("ring") != 0;
        // MG-4575: a lane that the line does not name, silenced though its pattern is not one of the part that the line names
        std::map<std::string, int> took;
        double tookAt = 0;
        const auto unnamed = [&](const Placed& x) {
            return !all && !sec.takes.count(x.lane) && std::none_of(m.who.begin(), m.who.end(), [&](const std::string& w) {
                if (w == x.lane) return true;
                const auto cov = info_.covers(w);
                return std::find(cov.begin(), cov.end(), x.lane) != cov.end() && !ofAnotherPart(x, w);
            });
        };
        for (int i = m.a; i <= m.b; ++i) {
            const double x0 = S(i) + m.st * kStep;
            const double x1 = std::min<double>(E(i), S(i) + m.en * kStep);
            std::vector<Placed> keep;
            for (auto& x : placed) {
                if (all || who.count(x.lane)) {
                    if (x0 - 1 <= written(x) && written(x) < x1 - 1) {
                        if (unnamed(x)) {
                            tookAt = took.empty() ? x.written : std::min(tookAt, x.written);
                            took[x.lane] += static_cast<int>(x.pitches.size());
                        }
                        continue;
                    }
                    if (x.at < x0 && x0 < x.at + x.length * kStep && !ring) x.length = (x0 - x.at) / kStep;
                }
                keep.push_back(x);
            }
            placed = std::move(keep);
        }
        if (!took.empty()) {
            MuteTook t{static_cast<int>(si), m.line, tookAt, m.who, {}};
            for (const auto& l : info_.lanes)
                if (took.count(l.code)) t.lanes.emplace_back(l.code, took[l.code]);
            song_.muteTook.push_back(std::move(t));
        }
    }
    for (const auto& x : placed) {
        const int li = lane(x.lane);
        auto& notes = song_.lanes[static_cast<std::size_t>(li)].notes;
        const std::size_t n = notes.size();
        note(li, x.at, x.length, x.pitches, x.vel, x);
        if (n >= notes.size()) py::raise("IndexError", "list index out of range");
        begins_[static_cast<std::size_t>(li)].emplace_back(x.at, notes[n].start);
        ornament(li, x.at, x.length, x.marks);
    }
    std::set<int> barsUsed;
    // Consume the original random stream first, even for an overridden lane.
    // The section owns its placements, including attacks nudged across a bar line.
    int literalCount = 0;
    for (const auto& [code, take] : sec.takes) {
        auto& targetLane=song_.lanes[static_cast<std::size_t>(lane(code))];
        if (!take.wireOrder.empty()) {
            if (!targetLane.wireOrder.empty()) py::raise("ValueError","Duplicate TAKE wire order for lane");
            targetLane.wireOrder=take.wireOrder;
        }
        auto& notes = targetLane.notes;
        const auto first = notes.begin() + static_cast<std::ptrdiff_t>(beforeTake.at(code));
        // A humanized attack may belong to this placement even when it sounds in the previous section.
        if (take.preserveEdges) {
            notes.erase(std::remove_if(first, notes.end(), [&](const BuiltNote& n) {
                return n.start >= starts.front() && n.start + n.length <= song_.now;
            }), notes.end());
        } else notes.resize(beforeTake.at(code));
        const auto placement = "s" + std::to_string(si + 1) + ".take." + code;
        int index = 0;
        // MG-3729: in a chart with MAP lines (an imported song) a TAKE note may ring past its section's end, into
        // later sections (a note crossing a marker's bar line stays in the earlier section); build() bounds it at four
        // quarter notes past the song's end, inside the export's end-of-track tail. Other charts keep this check.
        for (const auto& n : take.notes) {
            if (!d_.exactMap && n.start + n.duration > song_.now - starts.front())
                py::raise("ValueError", "TAKE exceeds section at line " + std::to_string(take.line));
            if (d_.exactMap) takeEnds_.push_back({starts.front() + n.start + n.duration, take.line});
            const int at = starts.front() + n.start;
            NoteTrace trace;
            trace.event = "take:" + code + "#" + std::to_string(++index);
            trace.placement = placement;
            trace.key = trace.event + "@" + placement + "/r0/p0";
            notes.push_back({at, n.duration, n.pitch, n.velocity, trace.event, placement, trace, true,
                             {at, n.velocity, take.line, static_cast<double>(at)}});
            barsUsed.insert(static_cast<int>(std::upper_bound(starts.begin(), starts.end(), at) - starts.begin()) - 1);
            ++literalCount;
        }
        // MG-3620: a kept edge note that a TAKE note restates (same start and pitch) is replaced by it. chart-extract
        // lists such a note as editable when the next section's same-pitch note trims it inside this section, so an
        // unchanged extract and write must not sound it twice.
        if (take.preserveEdges) {
            const auto from = notes.begin() + static_cast<std::ptrdiff_t>(beforeTake.at(code));
            std::set<std::pair<int, int>> restated;
            for (auto it = from; it != notes.end(); ++it)
                if (it->literal) restated.insert({it->start, it->pitch});
            notes.erase(std::remove_if(from, notes.end(), [&](const BuiltNote& n) {
                return !n.literal && restated.count({n.start, n.pitch}) != 0;
            }), notes.end());
        }
    }
    std::erase_if(placed, [&](const Placed& x) { return sec.takes.count(x.lane) != 0; });
    std::set<std::string> clampedLanes;  // MG-4037: lanes with an early note moved to the song's start
    for (const auto& x : placed) {
        int bar = -1;
        for (std::size_t i = 0; i < starts.size(); ++i)
            if (starts[i] <= x.at && x.at < ends[i]) {
                bar = static_cast<int>(i);
                break;
            }
        // MG-4037: a note pushed ahead of the section's first beat by its own late belongs to the section's first bar
        // and sounds early, in the previous section (in the song's first section, at tick 0).
        if (bar < 0 && x.early > 0 && x.at < starts.front() && starts.front() <= x.at + x.early + 1e-9) {
            bar = 0;
            if (x.at < 0 && clampedLanes.insert(x.lane).second)
                remark("section \"" + sec.name + "\": a note of lane " + x.lane + " in bar 1 is pushed before the song's start by late=" +
                       py::formatG(-x.early * 100 / kStep) + "; it starts at the song's start");
        }
        if (bar < 0)
            py::raise("StopIteration", "a note of lane " + x.lane + " (pattern " + (x.pattern.empty() ? std::string("none") : x.pattern) +
                                           ") in section \"" + sec.name + "\" starts at tick " + std::to_string(static_cast<long long>(std::floor(x.at))) +
                                           ", outside its bars 1.." + std::to_string(sec.bars));
        barsUsed.insert(bar);
    }
    std::string empty;
    for (int i = 0; i < sec.bars; ++i)
        if (!barsUsed.count(i)) empty += (empty.empty() ? "" : " ") + std::to_string(i + 1);
    if (!empty.empty()) remark("section \"" + sec.name + "\": no notes start in bar " + empty + " (fine if meant)");
    SectionRow row{sec.name, sec.bars, static_cast<int>(placed.size()) + literalCount, {}};
    for (const auto& l : info_.lanes)
        if (sec.takes.count(l.code) || std::any_of(placed.begin(), placed.end(), [&](const Placed& x) { return x.lane == l.code; }))
            row.lanes.push_back(l.code);
    song_.table.push_back(std::move(row));
}

void Builder::writeBends() {
    for (std::size_t li = 0; li < gestures_.size(); ++li) {
        if (gestures_[li].empty()) continue;
        auto begins = begins_[li];
        std::sort(begins.begin(), begins.end());
        std::vector<Gesture> ready;
        for (const auto& g : gestures_[li]) {
            auto points = g.points;
            double back = g.back;
            const double first = points.front().first, end = points.back().first;
            if (points.back().second == 0) {
                points.pop_back();
                back = end;
            }
            std::vector<int> early;
            for (const auto& [at, real] : begins)
                if (std::fabs(at - first) < 1) early.push_back(real);
            if (!early.empty() && !points.empty())
                points.front().first = std::min(first, static_cast<double>(*std::min_element(early.begin(), early.end())));
            for (const auto& [at, real] : begins)
                if (at >= end - 1) back = std::min(back, static_cast<double>(real));
            if (!points.empty()) {
                std::vector<std::pair<double, double>> kept;
                for (const auto& x : points)
                    if (x.first < back) kept.push_back(x);
                ready.push_back({kept, back, g.source});
            }
        }
        std::erase_if(ready, [](const Gesture& g) { return g.points.empty(); });
        std::stable_sort(ready.begin(), ready.end(), [](const Gesture& a, const Gesture& b) { return a.points[0].first < b.points[0].first; });
        std::map<int, double> bends;
        for (std::size_t i = 0; i < ready.size(); ++i) {
            const auto& points = ready[i].points;
            const double back = ready[i].back;
            std::vector<std::pair<double, double>> later;
            for (std::size_t j = i + 1; j < ready.size(); ++j)
                if (ready[j].points[0].first > points[0].first) later.emplace_back(ready[j].points[0].first, ready[j].back);
            auto all = points;
            all.emplace_back(back, 0.0);
            for (const auto& [t, v] : all) {
                bool covered = false;
                for (const auto& [a, b] : later)
                    if ((a <= t && t < b) || (a <= t && v == 0 && t == back && t <= b)) covered = true;
                if (!covered) bends[pyInt(t)] = v;
            }
        }
        for (const auto& [t, v] : bends) bend(static_cast<int>(li), t, v);
        bendFalls(li, ready, bends);
    }
}

// MG-4575: names each bend after which the lane really goes back to 0 (no other bend, dip or slide takes over) while a note of the
// same use rings on for half a step or more, up to the lane's next note. Times are those before the random shift. Reads only.
void Builder::bendFalls(std::size_t li, const std::vector<Gesture>& ready, const std::map<int, double>& bends) {
    constexpr double kHeard = kStep / 2.0;
    const BuiltLane& l = song_.lanes[li];
    std::set<int> starts;
    for (const auto& n : l.notes) starts.insert(n.hit.tick);
    for (const auto& g : ready) {
        if (!g.source) continue;
        const auto fall = bends.find(pyInt(g.back));
        if (fall == bends.end() || fall->second != 0) continue;
        if (const auto next = std::next(fall); next != bends.end() && next->second != 0 && next->first < g.back + kHeard) continue;
        const Control& c = *g.source->control;
        const double from = static_cast<double>(c.bar) * g.source->pattern->size() + c.step + g.source->length;
        const double ramp = g.source->base + from * kStep;  // its end; the note that begins here ends the bend (writeBends)
        const BuiltNote* longest = nullptr;
        double end = 0;
        for (const auto& n : l.notes) {
            if (n.literal || n.trace.placement != g.source->use || n.hit.tick >= ramp - 1) continue;
            double e = n.hit.tick + n.length;
            if (const auto next = starts.upper_bound(n.hit.tick); next != starts.end()) e = std::min<double>(e, *next);
            if (!longest || e > end) longest = &n, end = e;
        }
        if (!longest || end - g.back < kHeard) continue;
        song_.bendFalls.push_back({l.info.code, g.source->pattern->name, c.line, ramp, c.bar, from,
                                   (end - g.source->base) / kStep, c.values[1], longest->pitch});
    }
}

// MG-4221: `HITS louder`. Of the hits of one drum of a drum lane that meet at one place (after swing and late=, before the
// random shift) the one with the highest written loudness stays, of equal ones the first placed; a TAKE note always stays.
// Runs after every random draw, so every other note keeps its time and loudness.
void Builder::keepLouderHits() {
    for (const auto& code : info_.drumLanes) {
        auto& notes = song_.lanes[static_cast<std::size_t>(lane(code))].notes;
        std::map<std::pair<int, int>, std::vector<std::size_t>> places;  // (tick, pitch) -> its notes in placing order
        for (std::size_t i = 0; i < notes.size(); ++i) places[{notes[i].hit.tick, notes[i].pitch}].push_back(i);
        std::vector<bool> gone(notes.size(), false);
        for (const auto& [at, group] : places) {
            if (group.size() < 2) continue;
            std::size_t stays = group.front();
            for (const std::size_t i : group) {
                const BuiltNote &a = notes[i], &b = notes[stays];
                if (a.literal != b.literal ? a.literal : a.hit.loud > b.hit.loud) stays = i;
            }
            LouderHitLost lost{code, at.second, {}, notes[stays].hit, notes[stays].literal};
            for (const std::size_t i : group) {
                if (i == stays || notes[i].literal) continue;
                gone[i] = true;
                if (notes[i].hit.loud > lost.stays.loud) lost.lost.push_back(notes[i].hit);
            }
            if (!lost.lost.empty()) song_.takeWins.push_back(std::move(lost));
        }
        std::vector<BuiltNote> kept;
        for (std::size_t i = 0; i < notes.size(); ++i)
            if (!gone[i]) kept.push_back(std::move(notes[i]));
        notes = std::move(kept);
    }
}

BuiltSong Builder::build() {
    std::set<std::string> used;
    for (std::size_t si = 0; si < d_.sections.size(); ++si) doSection(si, used);
    if (d_.hitsLouder) keepLouderHits();  // before the check of overlapping TAKE notes below
    for (const auto& [end, line] : takeEnds_)  // MG-3729: MAP charts bound TAKE notes at the song end + 4 quarters
        if (end > static_cast<std::int64_t>(song_.now) + 4LL * d_.ppq)
            py::raise("ValueError", "TAKE exceeds section at line " + std::to_string(line));
    for (const auto& p : d_.patterns)
        if (!used.count(p.name)) remark("pattern " + p.name + " is never used");
    for (const auto& l : d_.layers) {
        if (!l.sections) continue;
        for (const auto& x : *l.sections)
            if (std::none_of(d_.sections.begin(), d_.sections.end(), [&](const Section& s) { return s.name == x; }))
                remark("LAYER names a section \"" + x + "\" that does not exist");
    }
    for (const auto& l : song_.lanes) {
        if (std::none_of(l.notes.begin(), l.notes.end(), [](const BuiltNote& n) { return n.literal; })) continue;
        std::vector<const BuiltNote*> ordered;
        for (const auto& n : l.notes) ordered.push_back(&n);
        std::stable_sort(ordered.begin(), ordered.end(), [](const auto* a, const auto* b) { return a->start < b->start; });
        std::map<int, int> literalEnds;
        for (const auto* n : ordered) {
            // A TAKE note must not be cut: no same-pitch note may start inside it, and it may not start inside an earlier
            // TAKE note. An earlier non-literal neighbour that still rings is cut at the TAKE note by the SMF writer's
            // same-pitch trim, exactly as the pattern note it replaces cut it (MG-3620: a no-op extract and write of
            // 107 BASS 6 was refused here); chart-write's readback refuses an edit that changes such a neighbour.
            if (literalEnds[n->pitch] > n->start)
                py::raise("ValueError", "TAKE overlaps a same-pitch note in a neighbouring section");
            if (n->literal) literalEnds[n->pitch] = n->start + n->length;
        }
    }
    for (const auto& l : song_.lanes) {  // MG-3726 (research P2): a zero-length verbatim note is written, never silently
        int count = 0, first = 0;
        for (const auto& n : l.notes)
            if (n.literal && n.length == 0) {
                if (count == 0 || n.start < first) first = n.start;
                ++count;
            }
        if (count)
            remark("lane " + l.info.code + ": " + std::to_string(count) +
                   " zero-length notes written (note-on and note-off on the same tick), first at tick " + std::to_string(first));
    }
    for (const auto& e : d_.map)  // MG-3714: nothing may follow the end of track
        if (e.tick > song_.now + 4 * d_.ppq)
            py::raise("ValueError", "the MAP event of line " + std::to_string(e.line) + " lies after the end of the song");
    song_.written = std::any_of(song_.lanes.begin(), song_.lanes.end(), [](const BuiltLane& l) { return !l.notes.empty(); });
    if (song_.written) writeBends();
    return std::move(song_);
}

}  // namespace

Result<BuiltSong> expandChart(ChartDocument& doc, const ExpandOptions& options) {
    if (!doc.fatal.empty()) return Error{"chart.expand.reader_stopped", "the builder stops while reading: " + doc.fatal};
    // MG-3620 (F13): a chart for a newer reader (an unknown CHART version) is never built, so nothing is delivered.
    for (const auto& p : doc.problems)
        if (p.code == "chart.version.unknown")
            return Error{"chart.expand.incompatible_reader", "line " + std::to_string(p.span.line) + ": " + p.message};
    try {
        Builder b(doc, options);
        BuiltSong built = b.build();
        if (doc.version >= 3) built.timingRules = kTimingRulesV3;
        return built;
    } catch (const py::PyError& e) {
        if (e.kind == "UnknownDrum") return Error{"chart.expand.unknown_drum_pitch", e.message};
        return Error{"chart.expand.builder_stopped", e.kind + ": " + e.message};
    }
}

}  // namespace mg::chart
