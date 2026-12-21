// MG-247 instrument idiom strategies (see instrument_idioms.h). Original implementation of general practice; the
// constraints are simplified defaults, not a playability guarantee beyond what is stated.
#include "midigenesis/generators/instrument_idioms.h"

#include <algorithm>
#include <cstdint>
#include <map>
#include <set>

#include "../strategy_support.h"

namespace mg::gen::ii {

Range instrumentRange(const std::string& id) {
    if (id == "ii_piano_hands") return {21, 108};
    if (id == "ii_string_divisi") return {55, 103};
    if (id == "ii_guitar_voicing") return {40, 76};
    return {0, 127};
}

namespace {
bool fingerFrom(const std::vector<int>& p, std::size_t i, int s0, int lo, int hi) {
    if (i == p.size()) return hi < 0 || hi - lo <= kFretSpan;
    for (int s = s0; s < 6; ++s) {
        int f = p[i] - kGuitarOpen[s];
        if (f < 0 || f > kMaxFret) continue;
        if (f > 0 ? fingerFrom(p, i + 1, s + 1, std::min(lo, f), std::max(hi, f)) : fingerFrom(p, i + 1, s + 1, lo, hi)) return true;
    }
    return false;
}
}  // namespace

bool fingerable(std::vector<int> pitches) {
    std::sort(pitches.begin(), pitches.end());
    if (pitches.empty() || pitches.size() > 6 || std::adjacent_find(pitches.begin(), pitches.end()) != pitches.end()) return false;
    return fingerFrom(pitches, 0, 0, kMaxFret + 1, -1);
}

namespace {

using RV = Result<std::vector<Note>>;

int pick(RandomStream& rng, std::size_t n) { return static_cast<int>(rng.below(static_cast<std::uint64_t>(n))); }
template <class T> const T& pickFrom(RandomStream& rng, const std::vector<T>& v) { return v[static_cast<std::size_t>(pick(rng, v.size()))]; }

struct Bar { Tick start; Tick length; Tick beat; Tick half; int beats; };
struct Setup { Range e; std::vector<int> sp; std::vector<Bar> bars; };

Note mk(Tick start, Tick duration, int pitch, int velocity) { return {0, start, duration, pitch, velocity}; }
std::vector<Note> sorted(std::vector<Note> v) {
    std::stable_sort(v.begin(), v.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
    return v;
}
// Scale pitches of E whose pitch class is a chord tone at t.
std::vector<int> chordTones(const StrategyInput& in, const Setup& s, Tick t) {
    auto pcs = detail::chordPcs(in, t);
    std::vector<int> v;
    for (int p : s.sp) if (detail::hasPc(pcs, p)) v.push_back(p);
    return v;
}

RV pianoHands(const StrategyInput& in, const Setup& s, RandomStream& rng) {
    std::vector<Note> out;
    for (const Bar& bar : s.bars)
        for (int j = 0; j < bar.beats; ++j) {
            Tick t = bar.start + j * bar.beat;
            auto ct = chordTones(in, s, t);
            if (ct.size() < 2) return RV::fail("idiom.infeasible", "ii_piano_hands needs at least two chord tones in the register");
            int root = detail::chordPcs(in, t).front(), bass = -1;
            for (int p : ct)
                if (theory::pc(p) == theory::pc(root) && p <= s.e.low + 11 && p < ct.back()) { bass = p; break; }
            if (bass < 0) bass = ct.front();  // exception: inversion (lowest chord tone)
            std::vector<int> lh = {bass};
            if (pick(rng, 2) == 1) {
                std::vector<int> second;
                for (int p : ct) if (p > bass && p <= bass + 12 && p < ct.back()) second.push_back(p);
                if (!second.empty()) lh.push_back(pickFrom(rng, second));
            }
            std::vector<int> above;
            for (int p : ct) if (p > lh.back()) above.push_back(p);
            std::size_t k = static_cast<std::size_t>(pick(rng, above.size()));
            std::vector<int> rh;
            for (std::size_t i = k; i < above.size() && rh.size() < 3 && above[i] <= above[k] + 12; ++i) rh.push_back(above[i]);
            for (int p : lh) out.push_back(mk(t, bar.beat, p, 70));
            for (int p : rh) out.push_back(mk(t, bar.beat, p, 88));
        }
    return sorted(out);
}

RV stringDivisi(const StrategyInput& in, const Setup& s, RandomStream& rng) {
    std::vector<int> tops;
    for (int p : s.sp) if (p >= s.e.low + 12) tops.push_back(p);
    if (tops.empty()) return RV::fail("idiom.infeasible", "ii_string_divisi needs a scale pitch at least 12 semitones above the register floor");
    int hi = static_cast<int>(tops.size()) - 1, c = pick(rng, tops.size());
    bool first = true;
    std::vector<Note> out;
    for (const Bar& bar : s.bars) {
        int k = 1 + pick(rng, 3);
        for (int j = 0; j < bar.beats; ++j) {
            Tick t = bar.start + j * bar.beat;
            if (!first) {
                int n = c + pick(rng, 3) - 1;
                c = std::clamp(n < 0 ? 1 : n > hi ? hi - 1 : n, 0, hi);
            }
            first = false;
            int above = tops[static_cast<std::size_t>(c)];
            out.push_back(mk(t, bar.beat, above, 84));
            auto pcs = detail::chordPcs(in, t);
            for (int part = 2; part <= k; ++part) {
                int lo = std::max(s.e.low + 6 * (k - part), above - 12), up = above - 3, best = -1, bestCt = -1;
                for (int p : s.sp) if (p >= lo && p <= up) { best = p; if (detail::hasPc(pcs, p)) bestCt = p; }
                if (best < 0) return RV::fail("idiom.infeasible", "ii_string_divisi found no pitch for a divisi part");
                above = bestCt >= 0 ? bestCt : best;
                out.push_back(mk(t, bar.beat, above, 84));
            }
        }
    }
    return sorted(out);
}

// All fingerable voicings (>= 3 notes, ascending in string order) of chord tones `ok` inside windows f0 = 1..9.
void voicingsFrom(const std::vector<std::vector<int>>& opts, std::size_t s, std::vector<int>& cur, std::set<std::vector<int>>& out) {
    if (s == 6) { if (cur.size() >= 3) out.insert(cur); return; }
    voicingsFrom(opts, s + 1, cur, out);  // skip the string
    for (int p : opts[s]) {
        if (!cur.empty() && p <= cur.back()) continue;
        cur.push_back(p);
        voicingsFrom(opts, s + 1, cur, out);
        cur.pop_back();
    }
}
std::vector<std::vector<int>> guitarVoicings(const std::vector<int>& tones) {
    std::set<int> ok(tones.begin(), tones.end());
    std::set<std::vector<int>> all;
    for (int f0 = 1; f0 + kFretSpan <= kMaxFret; ++f0) {
        std::vector<std::vector<int>> opts(6);
        for (int st = 0; st < 6; ++st) {
            if (ok.count(kGuitarOpen[st])) opts[static_cast<std::size_t>(st)].push_back(kGuitarOpen[st]);
            for (int f = f0; f <= f0 + kFretSpan; ++f) if (ok.count(kGuitarOpen[st] + f)) opts[static_cast<std::size_t>(st)].push_back(kGuitarOpen[st] + f);
        }
        std::vector<int> cur;
        voicingsFrom(opts, 0, cur, all);
    }
    return {all.begin(), all.end()};
}

RV guitarVoicing(const StrategyInput& in, const Setup& s, RandomStream& rng) {
    std::map<std::vector<int>, std::vector<std::vector<int>>> cache;
    std::vector<Note> out;
    for (const Bar& bar : s.bars)
        for (int j = 0; j < bar.beats; ++j) {
            Tick t = bar.start + j * bar.beat;
            auto ct = chordTones(in, s, t);
            auto it = cache.find(ct);
            if (it == cache.end()) it = cache.emplace(ct, guitarVoicings(ct)).first;
            if (it->second.empty()) return RV::fail("idiom.infeasible", "ii_guitar_voicing found no fingerable three-note voicing for a chord");
            for (int p : pickFrom(rng, it->second)) out.push_back(mk(t, bar.beat, p, 80));
        }
    return sorted(out);
}

RV windBreath(const StrategyInput&, const Setup& s, RandomStream& rng) {
    static const int lengths[5] = {8, 10, 12, 14, 16};
    Tick h = s.bars.front().half, t = s.bars.front().start, t1 = s.bars.back().start + s.bars.back().length;
    int P = static_cast<int>(s.sp.size()), c = pick(rng, s.sp.size());
    bool firstNote = true;
    std::vector<Note> out;
    while (t < t1) {
        Tick L = lengths[pick(rng, 5)] * h, end = t1 - t <= L ? t1 : t + L;
        bool breath = end < t1;
        while (t < end) {
            Tick d = pick(rng, 2) == 0 ? h : 2 * h;
            if (t + d > end) d = end - t;
            if (!firstNote) {
                std::vector<int> near;
                for (int r = 0; r < P; ++r) if (std::abs(s.sp[static_cast<std::size_t>(r)] - s.sp[static_cast<std::size_t>(c)]) <= 7) near.push_back(r);
                c = pickFrom(rng, near);
            }
            firstNote = false;
            out.push_back(mk(t, d, s.sp[static_cast<std::size_t>(c)], breath && t + d == end ? 72 : 84));
            t += d;
        }
        if (breath) t += h;
    }
    return out;
}

RV brassCallResponse(const StrategyInput& in, const Setup& s, RandomStream& rng) {
    for (const Bar& bar : s.bars)
        if (bar.length != s.bars.front().length || bar.beat != s.bars.front().beat)
            return RV::fail("idiom.infeasible", "ii_brass_call_response needs equal bar lengths to repeat call rhythms");
    int P = static_cast<int>(s.sp.size()), half = P / 2;
    std::vector<std::pair<Tick, Tick>> rhythm;  // offset, duration of the last call
    std::vector<Note> out;
    for (std::size_t b = 0; b < s.bars.size(); ++b) {
        const Bar& bar = s.bars[b];
        bool call = b % 2 == 0;
        if (call) {
            rhythm.clear();
            for (Tick o = 0; o < bar.length - bar.half;) {
                Tick d = pick(rng, 2) == 0 ? bar.half : 2 * bar.half;
                d = std::min(d, bar.length - bar.half - o);
                rhythm.push_back({o, d});
                o += d;
            }
        }
        int lo = call ? half : 0, hi = call ? P - 1 : half - 1;
        for (const auto& [o, d] : rhythm) {
            Tick t = bar.start + o;
            auto pcs = detail::chordPcs(in, t);
            std::vector<int> ct, all;
            for (int r = lo; r <= hi; ++r) {
                int p = s.sp[static_cast<std::size_t>(r)];
                all.push_back(p);
                if (detail::hasPc(pcs, p)) ct.push_back(p);
            }
            out.push_back(mk(t, d, pickFrom(rng, ct.empty() ? all : ct), call ? 100 : 80));
        }
    }
    return out;
}

}  // namespace

std::vector<std::vector<int>> guitarShapes(const std::vector<int>& tones) { return guitarVoicings(tones); }

Result<std::vector<Note>> instrumentIdiomStrategy(const std::string& id, const StrategyInput& in, RandomStream& rng) {
    static const char* ids[] = {"ii_piano_hands", "ii_string_divisi", "ii_guitar_voicing", "ii_wind_breath", "ii_brass_call_response"};
    if (std::find_if(std::begin(ids), std::end(ids), [&](const char* x) { return id == x; }) == std::end(ids))
        return RV::fail("idiom.unknown_strategy", "no instrument idiom strategy '" + id + "'");
    if (in.bars < 1) return RV::fail("idiom.infeasible", "instrument idioms need at least one bar");
    Setup s;
    Range r = instrumentRange(id);
    s.e = {std::max(in.low, r.low), std::min(in.high, r.high)};
    if (s.e.high - s.e.low < kMinSpan) return RV::fail("idiom.infeasible", "instrument idioms need an effective register of at least 12 semitones");
    Tick steps = 0;
    for (int b = in.startBar; b < in.startBar + in.bars; ++b) {
        Tick start = in.ctx.barTick(b), len = in.ctx.barTick(b + 1) - start, beat = in.ctx.timeMap.ticksPerBeat(b);
        if (beat < 2 || len / beat < 2) return RV::fail("idiom.infeasible", "instrument idioms need at least two beats per bar");
        steps += len / (beat / 2);
        if (steps > kMaxSteps) return RV::fail("idiom.budget", "instrument idioms render at most 8192 half-beat steps");
        s.bars.push_back({start, len, beat, beat / 2, static_cast<int>(len / beat)});
    }
    StrategyInput e = in;
    e.low = s.e.low;
    e.high = s.e.high;
    s.sp = detail::scalePitches(e);
    if (id == "ii_piano_hands") return pianoHands(in, s, rng);
    if (id == "ii_string_divisi") return stringDivisi(in, s, rng);
    if (id == "ii_guitar_voicing") return guitarVoicing(in, s, rng);
    if (id == "ii_wind_breath") return windBreath(in, s, rng);
    return brassCallResponse(in, s, rng);
}

void registerInstrumentIdiomStrategies(GeneratorRegistry& r) {
    using namespace mg::gen::detail;
    struct Def { const char* id; const char* name; TrackRole role; const char* desc; };
    const Def defs[] = {
        {"ii_piano_hands", "Piano hand allocation", TrackRole::Piano,
         "Beat blocks split into a left hand (bass plus optional chord tone) and a right hand of up to three chord tones, each within an octave, hands never crossing."},
        {"ii_string_divisi", "String section divisi", TrackRole::Strings,
         "A violin section in unison or divided into two or three parts per bar, parts 3-12 semitones apart under a stepwise top line."},
        {"ii_guitar_voicing", "Guitar-friendly voicing", TrackRole::Guitar,
         "Strummed chords of three to six notes, one per string in standard tuning, fretted notes inside a four-fret window, open strings allowed."},
        {"ii_wind_breath", "Wind breath rests", TrackRole::Winds,
         "A legato wind line in phrases of four to eight beats, each followed by a half-beat breath, leaps of at most a fifth."},
        {"ii_brass_call_response", "Brass call and response", TrackRole::Brass,
         "Bar-long calls in the upper register answered by the same rhythm in the lower register, each bar ending with a breath."},
    };
    for (const auto& d : defs) {
        std::string id = d.id;
        addStrategy(r, makeInfo(d.id, d.name, "idiom", {d.role}, d.desc,
                                "general instrumental practice (hand span, divisi, standard guitar tuning, breathing; cf. McAdams, Goodchild and Soden 2022); original implementation"),
                    [id](const StrategyInput& in, RandomStream& rng) -> Result<std::vector<Note>> { return instrumentIdiomStrategy(id, in, rng); });
    }
}

}  // namespace mg::gen::ii
