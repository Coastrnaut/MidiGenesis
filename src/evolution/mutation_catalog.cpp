// MG-277 mutation catalog: 66 named operators with exact postconditions (see docs/guides/engines.md).
// Operators run on a working copy; the result is audited (locks, region, locked sections), size-checked and
// validated before it replaces the input. All draws go through the caller's RandomStream.
#include "midigenesis/evolution/mutation_catalog.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <unordered_map>

#include "midigenesis/core/preview_sound.h"
#include "midigenesis/core/validate.h"
#include "midigenesis/theory/low_tuning.h"
#include "midigenesis/theory/theory.h"

namespace mg::evo {

namespace {

using theory::pc;

bool isPitchedRole(TrackRole r) { return r != TrackRole::Drums && r != TrackRole::Percussion; }

// A key of the song and the tick from which it holds (MG-1507).
struct LocalKey {
    Tick from = 0;
    KeySignature key;
    bool hasScale = false, hepta = false;
    theory::Scale scale;
};

struct Ctx {
    Composition& c;
    int ti = -1;
    Track* t = nullptr;
    Tick a = 0, b = 0;
    int barA = 0, barB = 0;                 // region bars [barA, barB)
    std::vector<std::size_t> e;             // editable note indices into t->notes, onset order
    std::vector<std::size_t> ch;            // editable chord indices, ascending
    std::vector<LocalKey> keys;             // the song's key and its key changes, in the order of their ticks
    int lo = 0, hi = 127;                   // allowed pitch range
    RandomStream& rng;
    int parameter = 0;
    std::string desc;
    std::vector<Note> added;                // ids assigned at commit
    std::set<std::size_t> removed;          // indices into t->notes
    std::map<StableId, Tick> lead;          // MG-5404: early first notes of the region, put on its first line while the operator runs
    Tick ppq() const { return c.timeMap.ppq(); }
    Note& n(std::size_t k) { return t->notes[e[k]]; }
    std::size_t size() const { return e.size(); }
};

Status fail(const char* code, const std::string& msg) { return Status::fail(code, msg); }
Status na(const std::string& msg) { return fail("mutation.not_applicable", msg); }
Status oor(const std::string& msg) { return fail("mutation.out_of_range", msg); }

bool inRange(const Ctx& x, int p) { return p >= x.lo && p <= x.hi; }
bool onsetOk(const Ctx& x, Tick s) { return s >= x.a && s < x.b && !inLockedSection(x.c, s); }
std::vector<LocalKey> localKeys(const Composition& c) {
    auto changes = c.keyChanges;
    std::stable_sort(changes.begin(), changes.end(), [](const KeyChange& p, const KeyChange& q) { return p.bar < q.bar; });
    std::vector<LocalKey> keys;
    auto add = [&](Tick from, const KeySignature& key) {
        LocalKey k;
        k.from = from;
        k.key = key;
        if (auto sc = theory::findScale(key.scale)) { k.hasScale = true; k.scale = sc.value(); k.hepta = k.scale.heptatonic(); }
        keys.push_back(std::move(k));
    };
    add(0, c.key);
    for (const auto& change : changes) add(c.timeMap.barToTick(change.bar), change.key);
    return keys;
}
// The key in force at a tick. Of two changes at the same bar the later entry counts.
const LocalKey& keyAt(const Ctx& x, Tick t) {
    const LocalKey* found = &x.keys.front();
    for (const auto& k : x.keys) if (k.from <= t) found = &k;
    return *found;
}
// True when `has` holds for every key in force somewhere in the region.
template <class F>
bool everyKey(const Ctx& x, F has) {
    if (!has(keyAt(x, x.a))) return false;
    for (const auto& k : x.keys) if (k.from > x.a && k.from < x.b && !has(keyAt(x, k.from))) return false;
    return true;
}
// Ticks of one beat in a bar (MG-1507): the note value below the line; three of them in 6/8, 9/8 and 12/8.
bool isCompound(const Ctx& x, int bar) {
    const MeterChange m = x.c.timeMap.meterAtBar(bar);
    return m.denominator == 8 && m.numerator > 3 && m.numerator % 3 == 0;
}
Tick beatTicks(const Ctx& x, int bar) { return x.c.timeMap.ticksPerBeat(bar) * (isCompound(x, bar) ? 3 : 1); }
bool onBeat(const Ctx& x, Tick t) {
    const BarPosition at = x.c.timeMap.tickToBar(t);
    return at.tickInBar % beatTicks(x, at.bar) == 0;
}
int snap(const LocalKey& k, int p) { return theory::snapToScale(p, k.key.tonic, k.scale); }
// n scale steps from an in-scale pitch
int step(const LocalKey& k, int p, int n) {
    int tonicPitch = p - pc(p - k.key.tonic);
    int d = theory::degreeOf(p, k.key.tonic, k.scale);
    return theory::degreeToPitch(d + n, tonicPitch, k.scale);
}
template <class T>
const T& pick(Ctx& x, const std::vector<T>& v) { return v[static_cast<std::size_t>(x.rng.below(v.size()))]; }
Status needHepta(const Ctx& x) { return everyKey(x, [](const LocalKey& k) { return k.hepta; }) ? okStatus() : na("requires a heptatonic key scale"); }
Status needScale(const Ctx& x) { return everyKey(x, [](const LocalKey& k) { return k.hasScale; }) ? okStatus() : na("requires a known key scale"); }
Tick nextOnsetAfter(const Track& t, Tick s) {
    Tick best = -1;
    for (const auto& n : t.notes) if (n.start > s && (best < 0 || n.start < best)) best = n.start;
    return best;
}
std::vector<int> pitches(Ctx& x) { std::vector<int> v; for (std::size_t k = 0; k < x.size(); ++k) v.push_back(x.n(k).pitch); return v; }
bool distinctAtLeastTwo(const std::vector<int>& v) { return std::set<int>(v.begin(), v.end()).size() >= 2; }
// assign pitches (all must be in range)
Status setPitches(Ctx& x, const std::vector<int>& p) {
    for (int q : p) if (!inRange(x, q)) return oor("result pitch " + std::to_string(q) + " outside " + std::to_string(x.lo) + ".." + std::to_string(x.hi));
    for (std::size_t k = 0; k < x.size(); ++k) x.n(k).pitch = p[k];
    return okStatus();
}
Note copyAs(const Note& src, Tick start, Tick dur, int pitch) {
    Note n = src;
    n.id = 0; n.start = start; n.duration = dur; n.pitch = pitch; n.locked = false;
    return n;
}

// ================= motif =================
Status transposeBy(Ctx& x, int k, bool diatonic) {
    for (int kk : {k, -k}) {
        std::vector<int> p;
        bool ok = true;
        for (std::size_t i = 0; i < x.size(); ++i) {
            const LocalKey& key = keyAt(x, x.n(i).start);
            int q = diatonic ? step(key, snap(key, x.n(i).pitch), kk) : x.n(i).pitch + kk;
            if (!inRange(x, q)) { ok = false; break; }
            p.push_back(q);
        }
        if (!ok) continue;
        x.parameter = kk;
        x.desc = (diatonic ? "transposed by " + std::to_string(kk) + " scale steps" : "transposed by " + std::to_string(kk) + " semitones");
        return setPitches(x, p);
    }
    return oor("transposition leaves the allowed range in both directions");
}
Status motifTransposeDiatonic(Ctx& x) {
    if (auto s = needHepta(x); !s) return s;
    // Two draws in one expression have no defined order in C++; the sign is drawn first, as MSVC evaluated it
    // (C53, see MAC-DET-001), so every compiler draws in the same order.
    const int sign = x.rng.chance(0.5) ? 1 : -1;
    int k = x.rng.range(1, 3) * sign;
    return transposeBy(x, k, true);
}
Status motifTransposeChromatic(Ctx& x) {
    // Sign drawn first, as MSVC evaluated it (C53).
    const int sign = x.rng.chance(0.5) ? 1 : -1;
    int k = x.rng.range(1, 5) * sign;
    return transposeBy(x, k, false);
}
Status motifInvert(Ctx& x) {
    auto p = pitches(x);
    if (!distinctAtLeastTwo(p)) return na("inversion needs at least two distinct pitches");
    int p0 = p[0];
    for (auto& q : p) q = 2 * p0 - q;
    x.parameter = p0; x.desc = "inverted around pitch " + std::to_string(p0);
    return setPitches(x, p);
}
Status motifRetrograde(Ctx& x) {
    auto p = pitches(x);
    auto r = p; std::reverse(r.begin(), r.end());
    if (r == p) return na("pitch sequence is a palindrome");
    x.desc = "retrograde of " + std::to_string(p.size()) + " pitches";
    return setPitches(x, r);
}
Status motifRetrogradeInversion(Ctx& x) {
    auto p = pitches(x);
    if (!distinctAtLeastTwo(p)) return na("inversion needs at least two distinct pitches");
    int p0 = p[0];
    std::vector<int> r;
    for (auto it = p.rbegin(); it != p.rend(); ++it) r.push_back(2 * p0 - *it);
    x.parameter = p0; x.desc = "retrograde inversion around pitch " + std::to_string(p0);
    return setPitches(x, r);
}
Status motifRotate(Ctx& x) {
    auto p = pitches(x);
    if (!distinctAtLeastTwo(p)) return na("rotation needs at least two distinct pitches");
    std::rotate(p.begin(), p.begin() + 1, p.end());
    x.desc = "rotated pitch sequence by one";
    return setPitches(x, p);
}
Status motifSwapAdjacent(Ctx& x) {
    std::vector<std::size_t> c;
    for (std::size_t i = 0; i + 1 < x.size(); ++i) if (x.n(i).pitch != x.n(i + 1).pitch) c.push_back(i);
    if (c.empty()) return na("no adjacent notes with different pitches");
    std::size_t i = pick(x, c);
    std::swap(x.n(i).pitch, x.n(i + 1).pitch);
    x.parameter = static_cast<int>(i); x.desc = "swapped pitches of notes " + std::to_string(i) + " and " + std::to_string(i + 1);
    return okStatus();
}
Status motifOctaveNote(Ctx& x) {
    std::vector<std::pair<std::size_t, int>> c;
    for (std::size_t i = 0; i < x.size(); ++i) for (int d : {12, -12}) if (inRange(x, x.n(i).pitch + d)) c.push_back({i, d});
    if (c.empty()) return oor("no note can move an octave inside the allowed range");
    auto [i, d] = pick(x, c);
    x.n(i).pitch += d;
    x.parameter = d; x.desc = "moved note " + std::to_string(i) + " by " + std::to_string(d);
    return okStatus();
}
Status motifOctaveRegion(Ctx& x) {
    int d = x.rng.chance(0.5) ? 12 : -12;
    for (int dd : {d, -d}) {
        bool ok = true;
        for (std::size_t i = 0; i < x.size(); ++i) if (!inRange(x, x.n(i).pitch + dd)) ok = false;
        if (!ok) continue;
        for (std::size_t i = 0; i < x.size(); ++i) x.n(i).pitch += dd;
        x.parameter = dd; x.desc = "moved region by " + std::to_string(dd);
        return okStatus();
    }
    return oor("octave shift leaves the allowed range in both directions");
}
Status contour(Ctx& x, bool expand) {
    if (auto s = needScale(x); !s) return s;
    auto p = pitches(x);
    int p0 = p[0];
    auto q = p;
    for (std::size_t i = 0; i < q.size(); ++i)
        q[i] = snap(keyAt(x, x.n(i).start), expand ? p0 + 2 * (q[i] - p0) : p0 + (q[i] - p0) / 2);
    if (q == p) return na("contour change leaves every pitch unchanged");
    x.parameter = p0; x.desc = std::string(expand ? "expanded" : "compressed") + " contour around " + std::to_string(p0);
    return setPitches(x, q);
}
Status motifContourExpand(Ctx& x) { return contour(x, true); }
Status motifContourCompress(Ctx& x) { return contour(x, false); }
Status motifStepOneNote(Ctx& x) {
    if (auto s = needHepta(x); !s) return s;
    std::vector<std::pair<std::size_t, int>> c;
    for (std::size_t i = 0; i < x.size(); ++i)
        for (int d : {1, -1}) { const LocalKey& key = keyAt(x, x.n(i).start); int q = step(key, snap(key, x.n(i).pitch), d); if (q != x.n(i).pitch && inRange(x, q)) c.push_back({i, q}); }
    if (c.empty()) return oor("no note can step inside the allowed range");
    auto [i, q] = pick(x, c);
    x.parameter = q - x.n(i).pitch;
    x.n(i).pitch = q;
    x.desc = "stepped note " + std::to_string(i) + " to " + std::to_string(q);
    return okStatus();
}
Status motifRepeatPrevious(Ctx& x) {
    std::vector<std::size_t> c;
    for (std::size_t i = 1; i < x.size(); ++i) if (x.n(i).pitch != x.n(i - 1).pitch) c.push_back(i);
    if (c.empty()) return na("every note already repeats its predecessor");
    std::size_t i = pick(x, c);
    x.n(i).pitch = x.n(i - 1).pitch;
    x.parameter = static_cast<int>(i); x.desc = "note " + std::to_string(i) + " repeats the previous pitch";
    return okStatus();
}
Status motifSnapToScale(Ctx& x) {
    if (auto s = needScale(x); !s) return s;
    auto p = pitches(x), q = p;
    for (std::size_t i = 0; i < q.size(); ++i) q[i] = snap(keyAt(x, x.n(i).start), q[i]);
    if (q == p) return na("every editable pitch is already in the key scale");
    x.desc = "snapped out-of-scale notes to the key scale";
    return setPitches(x, q);
}
const ChordEvent* chordAt(const Composition& c, Tick t) {
    const ChordEvent* best = nullptr;
    for (const auto& e : c.chords) if (e.start <= t && t < e.start + e.duration) best = &e;
    return best;
}
Status motifSnapToChordTone(Ctx& x) {
    if (x.c.chords.empty()) return na("composition has no chords");
    auto p = pitches(x), q = p;
    for (std::size_t i = 0; i < x.size(); ++i) {
        const ChordEvent* ch = chordAt(x.c, x.n(i).start);
        if (!ch || ch->pitchClasses.empty()) continue;
        auto isCt = [&](int v) { return std::find(ch->pitchClasses.begin(), ch->pitchClasses.end(), pc(v)) != ch->pitchClasses.end(); };
        if (isCt(p[i])) continue;
        for (int d = 1; d < 12; ++d) {
            if (isCt(p[i] - d)) { q[i] = p[i] - d; break; }
            if (isCt(p[i] + d)) { q[i] = p[i] + d; break; }
        }
    }
    if (q == p) return na("every editable note is already a chord tone");
    x.desc = "moved non-chord tones to the nearest chord tone";
    return setPitches(x, q);
}
Status motifPassingTone(Ctx& x) {
    if (auto s = needScale(x); !s) return s;
    struct C { std::size_t i; int pitch; };
    std::vector<C> c;
    for (std::size_t i = 0; i + 1 < x.size(); ++i) {
        const Note& m = x.n(i);
        int nx = x.n(i + 1).pitch, iv = std::abs(nx - m.pitch);
        if ((iv != 3 && iv != 4) || m.duration < 2 || !onsetOk(x, m.start + m.duration / 2)) continue;
        int lo = std::min(m.pitch, nx), hi = std::max(m.pitch, nx);
        const LocalKey& key = keyAt(x, m.start + m.duration / 2);  // where the new note starts
        for (int q = lo + 1; q < hi; ++q) if (theory::inScale(q, key.key.tonic, key.scale)) { c.push_back({i, q}); break; }
    }
    if (c.empty()) return na("no note followed by a third with room for a passing tone");
    auto [i, q] = pick(x, c);
    Note& m = x.n(i);
    Tick d = m.duration;
    m.duration = d / 2;
    x.added.push_back(copyAs(m, m.start + d / 2, d - d / 2, q));
    x.parameter = q; x.desc = "passing tone " + std::to_string(q) + " after note " + std::to_string(i);
    return okStatus();
}
Status motifNeighbor(Ctx& x) {
    if (auto s = needHepta(x); !s) return s;
    std::vector<std::pair<std::size_t, int>> c;
    for (std::size_t i = 0; i < x.size(); ++i) {
        const Note& m = x.n(i);
        const LocalKey& key = keyAt(x, m.start + m.duration / 2);  // where the new note starts
        int q = step(key, snap(key, m.pitch), 1);
        if (m.duration >= 2 && onsetOk(x, m.start + m.duration / 2) && inRange(x, q)) c.push_back({i, q});
    }
    if (c.empty()) return na("no note can carry an upper neighbour");
    auto [i, q] = pick(x, c);
    Note& m = x.n(i);
    Tick d = m.duration;
    m.duration = d / 2;
    x.added.push_back(copyAs(m, m.start + d / 2, d - d / 2, q));
    x.parameter = q; x.desc = "upper neighbour " + std::to_string(q) + " on note " + std::to_string(i);
    return okStatus();
}
Status motifFragmentRepeat(Ctx& x) {
    int nb = x.barB - x.barA;
    if (nb < 2 || nb % 2) return na("fragment repeat needs an even region of at least two bars");
    Tick mid = x.c.timeMap.barToTick(x.barA + nb / 2), shift = mid - x.a;
    bool first = false;
    for (std::size_t i = 0; i < x.size(); ++i) {
        const Note& m = x.n(i);
        if (m.start >= mid) { x.removed.insert(x.e[i]); continue; }
        first = true;
        if (onsetOk(x, m.start + shift)) x.added.push_back(copyAs(m, m.start + shift, m.duration, m.pitch));
    }
    if (!first) return na("first half of the region has no editable notes");
    x.parameter = nb / 2; x.desc = "repeated the first " + std::to_string(nb / 2) + " bars";
    return okStatus();
}
Status motifSequence(Ctx& x) {
    if (x.barB - x.barA < 2) return na("sequence needs a region of at least two bars");
    if (auto s = needHepta(x); !s) return s;
    Tick b1 = x.c.timeMap.barToTick(x.barA + 1), b2 = x.c.timeMap.barToTick(x.barA + 2), shift = b1 - x.a;
    bool any = false;
    for (std::size_t i = 0; i < x.size(); ++i) {
        const Note& m = x.n(i);
        if (m.start >= b1 && m.start < b2) x.removed.insert(x.e[i]);
        if (m.start < b1) {
            any = true;
            const LocalKey& key = keyAt(x, m.start + shift);  // the key of the bar the copy lands in
            int q = step(key, snap(key, m.pitch), 1);
            if (!inRange(x, q)) return oor("sequence copy leaves the allowed range");
            if (onsetOk(x, m.start + shift)) x.added.push_back(copyAs(m, m.start + shift, m.duration, q));
        }
    }
    if (!any) return na("first region bar has no editable notes");
    x.parameter = 1; x.desc = "sequenced the first bar one step higher";
    return okStatus();
}

// ================= rhythm =================
Status shiftOne(Ctx& x, Tick d) {
    std::vector<std::size_t> c;
    for (std::size_t i = 0; i < x.size(); ++i) if (onsetOk(x, x.n(i).start + d)) c.push_back(i);
    if (c.empty()) return na("no onset can move inside the region");
    std::size_t i = pick(x, c);
    x.n(i).start += d;
    x.parameter = static_cast<int>(d); x.desc = "moved onset of note " + std::to_string(i) + " by " + std::to_string(d) + " ticks";
    return okStatus();
}
Status rhythmShiftLater(Ctx& x) { return shiftOne(x, x.ppq() / 4); }
Status rhythmShiftEarlier(Ctx& x) { return shiftOne(x, -x.ppq() / 4); }
Status rhythmSplit(Ctx& x) {
    std::vector<std::size_t> c;
    for (std::size_t i = 0; i < x.size(); ++i) if (x.n(i).duration >= 2 && onsetOk(x, x.n(i).start + x.n(i).duration / 2)) c.push_back(i);
    if (c.empty()) return na("no note long enough to split");
    std::size_t i = pick(x, c);
    Note& m = x.n(i);
    Tick d = m.duration;
    m.duration = d / 2;
    x.added.push_back(copyAs(m, m.start + d / 2, d - d / 2, m.pitch));
    x.desc = "split note " + std::to_string(i);
    return okStatus();
}
Status rhythmMerge(Ctx& x) {
    std::vector<std::size_t> c;
    for (std::size_t i = 0; i + 1 < x.size(); ++i) if (x.n(i).pitch == x.n(i + 1).pitch && x.n(i).end() <= x.n(i + 1).start) c.push_back(i);
    if (c.empty()) return na("no consecutive repeated pitches to merge");
    std::size_t i = pick(x, c);
    x.n(i).duration = x.n(i + 1).end() - x.n(i).start;
    x.removed.insert(x.e[i + 1]);
    x.desc = "merged notes " + std::to_string(i) + " and " + std::to_string(i + 1);
    return okStatus();
}
Status rhythmDot(Ctx& x) {
    std::vector<std::pair<std::size_t, Tick>> c;
    for (std::size_t i = 0; i < x.size(); ++i) {
        const Note& m = x.n(i);
        Tick nx = nextOnsetAfter(*x.t, m.start), lim = nx < 0 ? x.b : std::min(nx, x.b);
        Tick nd = std::min<Tick>(m.duration * 3 / 2, lim - m.start);
        if (nd > m.duration) c.push_back({i, nd});
    }
    if (c.empty()) return na("no note can be dotted before the next onset");
    auto [i, nd] = pick(x, c);
    x.n(i).duration = nd;
    x.desc = "dotted note " + std::to_string(i);
    return okStatus();
}
Status rhythmHalve(Ctx& x) {
    bool any = false;
    for (std::size_t i = 0; i < x.size(); ++i) if (x.n(i).duration >= 2) { any = true; x.n(i).duration /= 2; }
    if (!any) return na("no duration can be halved");
    x.desc = "halved durations";
    return okStatus();
}
Status rhythmLegato(Ctx& x) {
    std::vector<Tick> nd(x.size());
    bool any = false;
    for (std::size_t i = 0; i < x.size(); ++i) {
        const Note& m = x.n(i);
        Tick nx = nextOnsetAfter(*x.t, m.start), lim = nx < 0 ? x.b : std::min(nx, x.b);
        nd[i] = std::max(m.duration, lim - m.start);
        any = any || nd[i] != m.duration;
    }
    if (!any) return na("every note already reaches the next onset");
    for (std::size_t i = 0; i < x.size(); ++i) x.n(i).duration = nd[i];
    x.desc = "extended durations to the next onset";
    return okStatus();
}
Status rhythmQuantize(Ctx& x) {
    Tick g = x.ppq() / 4;
    bool any = !x.lead.empty();  // MG-5404: an early first note stays on the line
    x.lead.clear();
    for (std::size_t i = 0; i < x.size(); ++i) {
        Note& m = x.n(i);
        Tick r = m.start % g;
        if (!r) continue;
        Tick s = 2 * r <= g ? m.start - r : m.start - r + g;
        if (s >= x.b) s = m.start - r;
        m.start = s; any = true;
    }
    if (!any) return na("every onset is already on the sixteenth grid");
    x.desc = "quantized onsets to sixteenths";
    return okStatus();
}
Status rhythmSwing(Ctx& x) {
    Tick q = x.ppq();
    bool any = false;
    for (std::size_t i = 0; i < x.size(); ++i) {
        Note& m = x.n(i);
        const BarPosition at = x.c.timeMap.tickToBar(m.start);
        if (x.c.timeMap.meterAtBar(at.bar).denominator > 4) continue;  // no off-beat eighths to swing
        if (at.tickInBar % q != q / 2) continue;
        m.start += q / 6;
        m.duration = std::min(m.duration, x.b - m.start);
        any = true;
    }
    if (!any) return na("no off-beat eighth onset to swing");
    x.parameter = static_cast<int>(q / 6); x.desc = "swung off-beat eighths";
    return okStatus();
}
Status rhythmSyncopate(Ctx& x) {
    // A third of the beat where the beat has three parts, half of it otherwise: an eighth in x/4 and in 6/8.
    auto part = [&](Tick t) {
        const int bar = x.c.timeMap.tickToBar(t).bar;
        return beatTicks(x, bar) / (isCompound(x, bar) ? 3 : 2);
    };
    std::vector<std::size_t> c;
    for (std::size_t i = 0; i < x.size(); ++i) {
        const Tick s = x.n(i).start;
        if (onBeat(x, s) && onsetOk(x, s - part(s))) c.push_back(i);
    }
    if (c.empty()) return na("no on-beat note can be anticipated");
    std::size_t i = pick(x, c);
    const Tick d = part(x.n(i).start);
    x.n(i).start -= d;
    x.n(i).duration += d;
    x.desc = "anticipated note " + std::to_string(i) + " by " + (d == x.ppq() / 2 ? "an eighth" : std::to_string(d) + " ticks");
    return okStatus();
}
Status rhythmRestInsert(Ctx& x) {
    std::vector<std::size_t> c(x.size());
    for (std::size_t i = 0; i < c.size(); ++i) c[i] = i;
    std::size_t i = pick(x, c);
    x.removed.insert(x.e[i]);
    x.desc = "replaced note " + std::to_string(i) + " by a rest";
    return okStatus();
}
Status rhythmFillGap(Ctx& x) {
    Tick best = -1;
    std::size_t bi = 0;
    for (std::size_t i = 0; i + 1 < x.size(); ++i) { Tick g = x.n(i + 1).start - x.n(i).end(); if (g > best) { best = g; bi = i; } }
    if (best < x.ppq() / 2) return na("no gap of at least an eighth between editable notes");
    const Note& m = x.n(bi);
    if (!onsetOk(x, m.end())) return na("the longest gap starts inside a locked section");
    x.added.push_back(copyAs(m, m.end(), std::min(best, x.ppq()), m.pitch));
    x.parameter = static_cast<int>(best); x.desc = "filled the gap after note " + std::to_string(bi);
    return okStatus();
}
Status rhythmRotateBar(Ctx& x) {
    std::vector<int> bars;
    for (std::size_t i = 0; i < x.size(); ++i) {
        int bar = x.c.timeMap.tickToBar(x.n(i).start).bar;
        if (bars.empty() || bars.back() != bar) bars.push_back(bar);
    }
    int bar = pick(x, bars);
    Tick b0 = x.c.timeMap.barToTick(bar), b1 = x.c.timeMap.barToTick(bar + 1), g = x.ppq() / 4;
    for (std::size_t i = 0; i < x.size(); ++i) {
        Note& m = x.n(i);
        if (m.start < b0 || m.start >= b1) continue;
        Tick s = b0 + (m.start - b0 + g) % (b1 - b0);
        m.start = s;
        m.duration = std::min(m.duration, b1 - s);
    }
    x.parameter = bar; x.desc = "rotated bar " + std::to_string(bar) + " by a sixteenth";
    return okStatus();
}
Status rhythmAugment(Ctx& x) {
    for (std::size_t i = 0; i < x.size(); ++i) {
        Note& m = x.n(i);
        Tick s = x.a + 2 * (m.start - x.a);
        if (s >= x.b) { x.removed.insert(x.e[i]); continue; }
        m.duration = std::min(2 * m.duration, x.b - s);
        m.start = s;
    }
    x.parameter = 2; x.desc = "augmented rhythm by 2";
    return okStatus();
}
Status rhythmDiminish(Ctx& x) {
    for (std::size_t i = 0; i < x.size(); ++i) {
        Note& m = x.n(i);
        m.start = x.a + (m.start - x.a) / 2;
        m.duration = std::max<Tick>(1, m.duration / 2);
    }
    x.parameter = 2; x.desc = "diminished rhythm by 2";
    return okStatus();
}

// ================= harmony =================
std::string qualityFor(int root, const std::set<int>& pcs) {
    std::set<int> rel;
    for (int p : pcs) rel.insert(pc(p - root));
    for (const auto& q : theory::chordQualities()) {
        if (std::any_of(q.intervals.begin(), q.intervals.end(), [](int iv) { return iv >= 12; })) continue;
        std::set<int> s(q.intervals.begin(), q.intervals.end());
        if (s == rel) return q.symbol;
    }
    return "?";
}
std::string romanFor(const LocalKey& k, int root, const std::string& suffix) {
    static const char* up[] = {"I", "II", "III", "IV", "V", "VI", "VII"};
    static const char* low[] = {"i", "ii", "iii", "iv", "v", "vi", "vii"};
    std::string acc;
    const int tonic = k.key.tonic;
    int d = k.hasScale ? theory::degreeOf(root, tonic, k.scale) : -1;
    if (d < 0 && k.hasScale) {
        int up1 = theory::degreeOf(root + 1, tonic, k.scale), dn1 = theory::degreeOf(root - 1, tonic, k.scale);
        if (up1 >= 0) { d = up1; acc = "b"; }
        else if (dn1 >= 0) { d = dn1; acc = "#"; }
    }
    if (d < 0 || d > 6) return "?";
    bool minor = (suffix.rfind("m", 0) == 0 && suffix.rfind("maj", 0) != 0) || suffix.rfind("dim", 0) == 0;
    std::string rest = suffix;
    if (minor && rest.rfind("m", 0) == 0 && rest.rfind("maj", 0) != 0) rest = rest.substr(1);
    if (rest.rfind("dim", 0) == 0) rest = "o" + rest.substr(3);
    return acc + (minor ? low[d] : up[d]) + rest;
}
std::string baseSymbol(const std::string& s) { auto p = s.find('/'); return p == std::string::npos ? s : s.substr(0, p); }
bool flats(const LocalKey& k) { return theory::keyPrefersFlats(k.key.tonic, k.key.scale); }
std::string withBass(const LocalKey& k, const std::string& base, int bass, int root) {
    return bass >= 0 && bass != root ? base + "/" + theory::spellPitchClass(bass, flats(k)) : base;
}
// sets root / quality content in the key at the chord's start; returns false when the quality is unknown
bool setChord(Ctx& x, ChordEvent& e, int root, const std::set<int>& pcs, int bass) {
    std::string q = qualityFor(root, pcs);
    if (q == "?") return false;
    auto ch = theory::makeChord(root, q);
    if (!ch) return false;
    e.root = root;
    e.pitchClasses = ch.value().pitchClasses();
    e.bass = bass;
    const LocalKey& key = keyAt(x, e.start);
    e.symbol = withBass(key, ch.value().symbol(flats(key)), bass, root);
    e.roman = romanFor(key, root, q);
    return true;
}
std::set<int> pcsOf(const ChordEvent& e) { return std::set<int>(e.pitchClasses.begin(), e.pitchClasses.end()); }
int scalePc(const LocalKey& k, int degree) { return pc(k.key.tonic + k.scale.intervals[static_cast<std::size_t>(((degree % 7) + 7) % 7)]); }

// tries candidates in seeded order; f returns true when it changed chord k
template <class F>
Status oneChordOp(Ctx& x, const std::string& what, F f) {
    auto c = x.ch;
    x.rng.shuffle(c);
    for (std::size_t k : c) {
        if (f(k)) { x.parameter = static_cast<int>(k); x.desc = what + " on chord " + std::to_string(k); return okStatus(); }
    }
    return na("no editable chord admits " + what);
}
Status harmonySubstitute(Ctx& x) {
    return oneChordOp(x, "substitution", [&](std::size_t k) {
        auto& e = x.c.chords[k];
        if (e.roman.empty()) return false;
        const LocalKey& key = keyAt(x, e.start);
        const std::string& scale = key.key.scale;
        const bool minor = scale == "minor" || scale == "aeolian" || scale == "dorian";
        std::vector<std::string> romans = {e.roman};
        theory::SubstitutionOptions opt; opt.probability = 1.0; opt.tritone = false;
        auto rec = theory::substitute(romans, {false}, minor, opt, x.rng);
        if (rec.empty() || romans[0] == e.roman) return false;
        auto chd = theory::romanToChord(romans[0], key.key);
        if (!chd) return false;
        e.roman = romans[0];
        e.root = chd.value().root;
        e.pitchClasses = chd.value().pitchClasses();
        e.bass = chd.value().bass >= 0 && chd.value().bass != chd.value().root ? chd.value().bass : -1;
        e.symbol = chd.value().symbol(flats(key));
        return true;
    });
}
Status harmonyTritone(Ctx& x) {
    return oneChordOp(x, "tritone substitution", [&](std::size_t k) {
        auto& e = x.c.chords[k];
        auto p = pcsOf(e);
        if (!p.count(pc(e.root + 4)) || !p.count(pc(e.root + 10))) return false;
        int r = pc(e.root + 6);
        return setChord(x, e, r, {r, pc(r + 4), pc(r + 7), pc(r + 10)}, -1);
    });
}
Status harmonyRelative(Ctx& x) {
    if (auto s = needHepta(x); !s) return s;
    return oneChordOp(x, "relative swap", [&](std::size_t k) {
        auto& e = x.c.chords[k];
        const LocalKey& key = keyAt(x, e.start);
        int d = theory::degreeOf(e.root, key.key.tonic, key.scale);
        if (d < 0) return false;
        int nd = (d + 5) % 7;
        return setChord(x, e, scalePc(key, nd), {scalePc(key, nd), scalePc(key, nd + 2), scalePc(key, nd + 4)}, -1);
    });
}
Status harmonyAddSeventh(Ctx& x) {
    if (auto s = needHepta(x); !s) return s;
    return oneChordOp(x, "added seventh", [&](std::size_t k) {
        auto& e = x.c.chords[k];
        const LocalKey& key = keyAt(x, e.start);
        int d = theory::degreeOf(e.root, key.key.tonic, key.scale);
        if (d < 0 || e.pitchClasses.size() != 3) return false;
        auto p = pcsOf(e);
        p.insert(scalePc(key, d + 6));
        if (p.size() != 4) return false;
        ChordEvent t = e;
        if (!setChord(x, t, e.root, p, e.bass)) return false;
        e = t;
        return true;
    });
}
Status harmonyReduce(Ctx& x) {
    return oneChordOp(x, "triad reduction", [&](std::size_t k) {
        auto& e = x.c.chords[k];
        if (e.pitchClasses.size() <= 3) return false;
        auto p = pcsOf(e);
        int r = e.root;
        int third = p.count(pc(r + 4)) ? pc(r + 4) : p.count(pc(r + 3)) ? pc(r + 3) : -1;
        int fifth = p.count(pc(r + 7)) ? pc(r + 7) : p.count(pc(r + 6)) ? pc(r + 6) : p.count(pc(r + 8)) ? pc(r + 8) : -1;
        if (third < 0 || fifth < 0) return false;
        int bass = (e.bass == third || e.bass == fifth) ? e.bass : -1;
        ChordEvent t = e;
        if (!setChord(x, t, r, {r, third, fifth}, bass)) return false;
        e = t;
        return true;
    });
}
Status harmonySus4(Ctx& x) {
    return oneChordOp(x, "sus4", [&](std::size_t k) {
        auto& e = x.c.chords[k];
        int r = e.root;
        auto p = pcsOf(e);
        bool maj = p == std::set<int>{r, pc(r + 4), pc(r + 7)}, mnr = p == std::set<int>{r, pc(r + 3), pc(r + 7)};
        if (e.pitchClasses.size() != 3 || (!maj && !mnr)) return false;
        int bass = e.bass == pc(r + 7) ? e.bass : -1;
        return setChord(x, e, r, {r, pc(r + 5), pc(r + 7)}, bass);
    });
}
Status setBass(Ctx& x, const std::string& what, int which) {
    return oneChordOp(x, what, [&](std::size_t k) {
        auto& e = x.c.chords[k];
        auto p = pcsOf(e);
        int r = e.root, nb = -1;
        if (which == 3) nb = p.count(pc(r + 4)) ? pc(r + 4) : p.count(pc(r + 3)) ? pc(r + 3) : -1;
        else if (which == 5) nb = p.count(pc(r + 7)) ? pc(r + 7) : p.count(pc(r + 6)) ? pc(r + 6) : p.count(pc(r + 8)) ? pc(r + 8) : -1;
        else { if (e.bass < 0 || e.bass == r) return false; e.bass = -1; e.symbol = baseSymbol(e.symbol); return true; }
        if (nb < 0 || nb == e.bass) return false;
        e.bass = nb;
        e.symbol = withBass(keyAt(x, e.start), baseSymbol(e.symbol), nb, r);
        return true;
    });
}
Status harmonyFirstInversion(Ctx& x) { return setBass(x, "first inversion", 3); }
Status harmonySecondInversion(Ctx& x) { return setBass(x, "second inversion", 5); }
Status harmonyRootPosition(Ctx& x) { return setBass(x, "root position", 1); }
bool sameContent(const ChordEvent& p, const ChordEvent& q) {
    return p.symbol == q.symbol && p.roman == q.roman && p.root == q.root && p.pitchClasses == q.pitchClasses && p.bass == q.bass;
}
void copyContent(ChordEvent& to, const ChordEvent& from) {
    to.symbol = from.symbol; to.roman = from.roman; to.root = from.root; to.pitchClasses = from.pitchClasses; to.bass = from.bass;
    to.estimated = from.estimated;  // MG-1602: a guess stays marked in its new place
}
// Copies a chord to another place. In another key its name and Roman numeral are written anew for that key.
void moveContent(Ctx& x, ChordEvent& to, const ChordEvent& from) {
    copyContent(to, from);
    if (keyAt(x, to.start).key == keyAt(x, from.start).key) return;
    if (!setChord(x, to, from.root, pcsOf(from), from.bass)) to.roman = "?";
}
Status harmonySwapAdjacent(Ctx& x) {
    std::vector<std::size_t> c;
    for (std::size_t i = 0; i + 1 < x.ch.size(); ++i)
        if (x.ch[i + 1] == x.ch[i] + 1 && !sameContent(x.c.chords[x.ch[i]], x.c.chords[x.ch[i] + 1])) c.push_back(x.ch[i]);
    if (c.empty()) return na("no adjacent editable chords with different content");
    std::size_t k = pick(x, c);
    ChordEvent tmp = x.c.chords[k];
    moveContent(x, x.c.chords[k], x.c.chords[k + 1]);
    moveContent(x, x.c.chords[k + 1], tmp);
    x.parameter = static_cast<int>(k); x.desc = "swapped chords " + std::to_string(k) + " and " + std::to_string(k + 1);
    return okStatus();
}
Status harmonyRepeatPrevious(Ctx& x) {
    std::vector<std::size_t> c;
    for (std::size_t k : x.ch) if (k >= 1 && !sameContent(x.c.chords[k], x.c.chords[k - 1])) c.push_back(k);
    if (c.empty()) return na("every editable chord already repeats its predecessor");
    std::size_t k = pick(x, c);
    moveContent(x, x.c.chords[k], x.c.chords[k - 1]);
    x.parameter = static_cast<int>(k); x.desc = "chord " + std::to_string(k) + " repeats the previous chord";
    return okStatus();
}

// ================= arrangement =================
Status arrThin(Ctx& x) {
    if (x.size() < 2) return na("thinning needs at least two editable notes");
    for (std::size_t i = 1; i < x.size(); i += 2) x.removed.insert(x.e[i]);
    x.desc = "removed every second note";
    return okStatus();
}
Status arrDropout(Ctx& x) {
    for (std::size_t i = 0; i < x.size(); ++i) x.removed.insert(x.e[i]);
    x.desc = "dropped out " + std::to_string(x.size()) + " notes";
    return okStatus();
}
Status arrOctaveDouble(Ctx& x) {
    for (std::size_t i = 0; i < x.size(); ++i) {
        const Note& m = x.n(i);
        int q = inRange(x, m.pitch + 12) ? m.pitch + 12 : inRange(x, m.pitch - 12) ? m.pitch - 12 : -1;
        if (q >= 0) x.added.push_back(copyAs(m, m.start, m.duration, q));
    }
    if (x.added.empty()) return oor("no octave doubling fits the allowed range");
    x.desc = "octave-doubled " + std::to_string(x.added.size()) + " notes";
    return okStatus();
}
Status arrHarmonizeThird(Ctx& x) {
    if (auto s = needHepta(x); !s) return s;
    for (std::size_t i = 0; i < x.size(); ++i) {
        const Note& m = x.n(i);
        const LocalKey& key = keyAt(x, m.start);
        int q = step(key, snap(key, m.pitch), 2);
        if (inRange(x, q)) x.added.push_back(copyAs(m, m.start, m.duration, q));
    }
    if (x.added.empty()) return oor("no diatonic third fits the allowed range");
    x.desc = "added diatonic thirds above " + std::to_string(x.added.size()) + " notes";
    return okStatus();
}
Status arrPedalTonic(Ctx& x) {
    int lowest = 127;
    long long sum = 0;
    for (const auto& m : x.t->notes) { lowest = std::min(lowest, m.pitch); sum += m.velocity; }
    int vel = std::clamp(static_cast<int>(std::llround(double(sum) / double(x.t->notes.size()))), 1, 127);
    int instLow = theory::roleRangeInSong(x.c, x.t->role, x.t->program).low;  // MG-3547
    auto tonicPitch = [&](int tonic) {
        int p = lowest - 1;
        while (p >= 0 && pc(p) != tonic) --p;
        if (p < instLow) { p = instLow; while (p <= 127 && pc(p) != tonic) ++p; }
        return p;
    };
    Note proto; proto.velocity = vel;
    for (int bar = x.barA; bar < x.barB; ++bar) {
        Tick s = x.c.timeMap.barToTick(bar);
        const int p = tonicPitch(keyAt(x, s).key.tonic);
        if (p < 0 || p > 127) return oor("no tonic pitch available");
        if (inLockedSection(x.c, s)) continue;
        x.added.push_back(copyAs(proto, s, x.c.timeMap.ticksPerBar(bar), p));
    }
    if (x.added.empty()) return fail("mutation.locked", "every region bar lies in a locked section");
    x.parameter = x.added.front().pitch;
    x.desc = "added a tonic pedal on pitch " + std::to_string(x.parameter);
    for (const Note& n : x.added)
        if (n.pitch != x.parameter) { x.desc += ", following the key changes"; break; }
    return okStatus();
}
Status arrCopyBar(Ctx& x) {
    if (x.barB - x.barA < 2) return na("copy needs a region of at least two bars");
    Tick s1 = x.c.timeMap.barToTick(x.barA + 1);
    std::vector<std::size_t> src;
    for (std::size_t i = 0; i < x.size(); ++i) if (x.n(i).start < s1) src.push_back(i);
    if (src.empty()) return na("first region bar has no editable notes");
    std::vector<int> dests;
    for (int bar = x.barA + 1; bar < x.barB; ++bar) if (!inLockedSection(x.c, x.c.timeMap.barToTick(bar))) dests.push_back(bar);
    if (dests.empty()) return na("no unlocked destination bar");
    int dest = pick(x, dests);
    Tick d0 = x.c.timeMap.barToTick(dest), d1 = x.c.timeMap.barToTick(dest + 1);
    for (std::size_t i = 0; i < x.size(); ++i) if (x.n(i).start >= d0 && x.n(i).start < d1) x.removed.insert(x.e[i]);
    for (std::size_t i : src) { const Note& m = x.n(i); x.added.push_back(copyAs(m, m.start - x.a + d0, m.duration, m.pitch)); }
    x.parameter = dest; x.desc = "copied bar " + std::to_string(x.barA) + " to bar " + std::to_string(dest);
    return okStatus();
}
Status arrChangeProgram(Ctx& x) {
    std::set<int> progs;
    for (const auto& p : theory::instruments()) if (p.role == x.t->role && p.program != x.t->program) progs.insert(p.program);
    if (progs.empty()) return na("no other program for this role");
    std::vector<int> v(progs.begin(), progs.end());
    int prev = x.t->program;
    chooseSound(x.c, *x.t, pick(x, v));
    x.parameter = x.t->program; x.desc = "program " + std::to_string(prev) + " -> " + std::to_string(x.t->program);
    return okStatus();
}

// ================= expression =================
template <class F>
Status velocities(Ctx& x, const std::string& what, F f) {
    bool any = false;
    for (std::size_t i = 0; i < x.size(); ++i) {
        Note& m = x.n(i);
        int v = std::clamp(f(m), 1, 127);
        any = any || v != m.velocity;
        m.velocity = v;
    }
    if (!any) return na(what + " changes no velocity");
    x.desc = what;
    return okStatus();
}
Status exVelUp(Ctx& x) { return velocities(x, "velocities x1.2", [](const Note& m) { return static_cast<int>(std::lround(1.2 * m.velocity)); }); }
Status exVelDown(Ctx& x) { return velocities(x, "velocities x0.8", [](const Note& m) { return static_cast<int>(std::lround(0.8 * m.velocity)); }); }
Status exCrescendo(Ctx& x) {
    return velocities(x, "crescendo", [&](const Note& m) { return m.velocity + static_cast<int>(std::lround(-12.0 + 24.0 * double(m.start - x.a) / double(x.b - x.a))); });
}
Status exDecrescendo(Ctx& x) {
    return velocities(x, "decrescendo", [&](const Note& m) { return m.velocity + static_cast<int>(std::lround(12.0 - 24.0 * double(m.start - x.a) / double(x.b - x.a))); });
}
Status exAccentDownbeats(Ctx& x) {
    return velocities(x, "accented downbeats", [&](const Note& m) { return x.c.timeMap.tickToBar(m.start).tickInBar == 0 ? m.velocity + 15 : m.velocity; });
}
Status exGhostOffbeats(Ctx& x) {
    return velocities(x, "ghosted off-beats", [&](const Note& m) { return !onBeat(x, m.start) ? (m.velocity + 1) / 2 : m.velocity; });
}
Status exHumanizeVelocity(Ctx& x) { return velocities(x, "humanized velocities", [&](const Note& m) { return m.velocity + x.rng.range(-6, 6); }); }
Status exHumanizeTiming(Ctx& x) {
    int j = static_cast<int>(x.ppq() / 48);
    bool any = false;
    for (std::size_t i = 0; i < x.size(); ++i) {
        Note& m = x.n(i);
        Tick s = std::clamp<Tick>(m.start + x.rng.range(-j, j), x.a, x.b - 1);
        if (inLockedSection(x.c, s)) s = m.start;
        any = any || s != m.start;
        m.start = s;
    }
    if (!any) return na("timing jitter changed no onset");
    x.parameter = j; x.desc = "humanized timing";
    return okStatus();
}
Status exFlatten(Ctx& x) {
    std::set<int> vs;
    long long sum = 0;
    for (std::size_t i = 0; i < x.size(); ++i) { vs.insert(x.n(i).velocity); sum += x.n(i).velocity; }
    if (vs.size() < 2) return na("velocities already equal");
    int m = static_cast<int>(std::llround(double(sum) / double(x.size())));
    return velocities(x, "flattened velocities", [m](const Note&) { return m; });
}
template <class F>
Status articulations(Ctx& x, const std::string& what, F f) {
    bool any = false;
    for (std::size_t i = 0; i < x.size(); ++i) {
        Note& m = x.n(i);
        Articulation a = f(m);
        any = any || a != m.articulation;
        m.articulation = a;
    }
    if (!any) return na(what + " changes no articulation");
    x.desc = what;
    return okStatus();
}
Status exStaccato(Ctx& x) { return articulations(x, "staccato", [](const Note&) { return Articulation::Staccato; }); }
Status exLegato(Ctx& x) { return articulations(x, "legato", [](const Note&) { return Articulation::Legato; }); }
Status exAccentBeats(Ctx& x) {
    return articulations(x, "accented beats", [&](const Note& m) { return onBeat(x, m.start) ? Articulation::Accent : m.articulation; });
}
template <class F>
Status controllers(Ctx& x, int cc, const std::string& what, F perBar) {
    auto before = x.t->controls;
    std::vector<ControlEvent> out;
    for (const auto& ev : x.t->controls) {
        bool inBar = ev.tick >= x.a && ev.tick < x.b && !inLockedSection(x.c, x.c.timeMap.barToTick(x.c.timeMap.tickToBar(ev.tick).bar));
        if (!(inBar && ev.type == ControlType::ControlChange && ev.a == cc)) out.push_back(ev);
    }
    for (int bar = x.barA; bar < x.barB; ++bar)
        if (!inLockedSection(x.c, x.c.timeMap.barToTick(bar))) perBar(bar, out);
    x.t->controls = std::move(out);
    x.t->sortEvents();
    if (x.t->controls == before) return na(what + " changes no controller event");
    x.parameter = cc; x.desc = what;
    return okStatus();
}
Status exSustain(Ctx& x) {
    return controllers(x, 64, "sustain pedal per bar", [&](int bar, std::vector<ControlEvent>& out) {
        Tick s = x.c.timeMap.barToTick(bar), e = x.c.timeMap.barToTick(bar + 1);
        out.push_back({s, ControlType::ControlChange, 64, 127});
        out.push_back({e - 1, ControlType::ControlChange, 64, 0});
    });
}
Status exSwell(Ctx& x) {
    return controllers(x, 11, "expression swell per bar", [&](int bar, std::vector<ControlEvent>& out) {
        Tick s = x.c.timeMap.barToTick(bar), beat = x.c.timeMap.ticksPerBeat(bar);
        int nb = static_cast<int>(x.c.timeMap.ticksPerBar(bar) / beat);
        for (int j = 0; j < nb; ++j) out.push_back({s + j * beat, ControlType::ControlChange, 11, nb > 1 ? 64 + static_cast<int>(std::lround(63.0 * j / (nb - 1))) : 127});
    });
}

// ================= catalog =================
using OpFn = Status (*)(Ctx&);
struct Entry { MutationOpInfo info; OpFn fn; };

const std::vector<Entry>& entries() {
    using F = MutationFamily;
    constexpr unsigned P = TouchPitch, O = TouchOnset, D = TouchDuration, V = TouchVelocity, A = TouchArticulation, ADD = TouchAddNotes,
                       REM = TouchRemoveNotes, CH = TouchChords, PR = TouchProgram, CC = TouchControls;
    const std::string pitchesOnly = "onsets, durations, velocities, articulations and identities of all notes; everything outside the editable notes";
    const std::string timingOnly = "pitches, velocities, articulations and identities of kept notes; everything outside the editable notes";
    const std::string chordTiming = "chord start and duration, every other chord, all notes and tracks";
    const std::string noteFields = "pitches, onsets and durations of all notes; everything outside the editable notes";
    auto E = [](const char* id, F f, const char* desc, const char* changes, std::string preserves, unsigned touches, bool pitched, OpFn fn) {
        return Entry{MutationOpInfo{id, f, 1, desc, changes, std::move(preserves), touches, pitched}, fn};
    };
    // MG-1507: these operators now follow the metre and the key at each place.
    auto V2 = [](Entry e) { e.info.version = 2; return e; };
    static const std::vector<Entry> v = {
        // motif (19)
        V2(E("motif.transpose_diatonic", F::Motif, "Diatonic transposition of the motif", "every editable pitch moves k scale steps (k in +-1..3; out-of-scale notes snapped first)", pitchesOnly, P, true, motifTransposeDiatonic)),
        E("motif.transpose_chromatic", F::Motif, "Chromatic transposition", "every editable pitch + k semitones (k in +-1..5)", pitchesOnly, P, true, motifTransposeChromatic),
        E("motif.invert", F::Motif, "Melodic inversion", "p' = 2*p0 - p around the first editable pitch", pitchesOnly, P, true, motifInvert),
        E("motif.retrograde", F::Motif, "Pitch retrograde", "pitch sequence reversed over the same onsets (pitch multiset preserved)", pitchesOnly, P, true, motifRetrograde),
        E("motif.retrograde_inversion", F::Motif, "Retrograde inversion", "inversion around the first pitch, then reversed", pitchesOnly, P, true, motifRetrogradeInversion),
        E("motif.rotate_pitches", F::Motif, "Pitch rotation", "pitch i takes pitch (i+1) mod n (multiset preserved)", pitchesOnly, P, true, motifRotate),
        E("motif.swap_adjacent", F::Motif, "Swap two adjacent pitches", "pitches of one adjacent pair with different pitches swapped", pitchesOnly, P, true, motifSwapAdjacent),
        E("motif.octave_note", F::Motif, "Octave displacement of one note", "one editable pitch +-12", pitchesOnly, P, true, motifOctaveNote),
        E("motif.octave_region", F::Motif, "Octave shift of the region", "every editable pitch +-12 in the same direction", pitchesOnly, P, true, motifOctaveRegion),
        V2(E("motif.contour_expand", F::Motif, "Contour expansion", "p' = snap(p0 + 2(p - p0))", pitchesOnly, P, true, motifContourExpand)),
        V2(E("motif.contour_compress", F::Motif, "Contour compression", "p' = snap(p0 + trunc((p - p0)/2))", pitchesOnly, P, true, motifContourCompress)),
        V2(E("motif.step_one_note", F::Motif, "Step one note", "one editable note moves one scale step up or down", pitchesOnly, P, true, motifStepOneNote)),
        E("motif.repeat_previous_pitch", F::Motif, "Repeat previous pitch", "one note i >= 1 takes the pitch of note i-1", pitchesOnly, P, true, motifRepeatPrevious),
        V2(E("motif.snap_to_scale", F::Motif, "Snap to key scale", "every out-of-scale editable pitch snapped to the nearest scale pitch (ties down)", pitchesOnly, P, true, motifSnapToScale)),
        E("motif.snap_to_chord_tone", F::Motif, "Snap to chord tones", "every non-chord tone moves to the nearest chord tone of the chord at its onset (ties down)", pitchesOnly, P, true, motifSnapToChordTone),
        V2(E("motif.passing_tone", F::Motif, "Passing tone", "one note followed by a third is halved; a new scale tone between them fills the second half", "pitches, onsets and velocities of existing notes; all other notes", D | ADD, true, motifPassingTone)),
        V2(E("motif.neighbor_embellish", F::Motif, "Upper neighbour embellishment", "one note is halved; a new note one scale step above fills the second half", "pitches, onsets and velocities of existing notes; all other notes", D | ADD, true, motifNeighbor)),
        E("motif.fragment_repeat", F::Motif, "Fragment repeat", "editable notes of the second half removed; first-half editable notes copied shifted by half the region", "first-half notes and all non-editable notes", ADD | REM, true, motifFragmentRepeat),
        V2(E("motif.sequence", F::Motif, "Sequence", "editable notes of the second region bar removed; first-bar editable notes copied one bar later, one scale step higher", "all other notes", ADD | REM, true, motifSequence)),
        // rhythm (15)
        E("rhythm.shift_later", F::Rhythm, "Delay one onset", "one onset + ppq/4, staying inside the region", timingOnly, O, false, rhythmShiftLater),
        E("rhythm.shift_earlier", F::Rhythm, "Anticipate one onset", "one onset - ppq/4, staying inside the region", timingOnly, O, false, rhythmShiftEarlier),
        E("rhythm.split_note", F::Rhythm, "Split note", "one note of duration d becomes d/2 plus a new note of d - d/2 (same pitch, velocity)", "pitches and onsets of existing notes", D | ADD, false, rhythmSplit),
        E("rhythm.merge_repeated", F::Rhythm, "Merge repeated notes", "two consecutive same-pitch notes become one spanning both", "pitches and onsets of kept notes", D | REM, false, rhythmMerge),
        E("rhythm.dot_note", F::Rhythm, "Dot one note", "one duration grows to floor(1.5 d), limited by the next onset and the region end", timingOnly, D, false, rhythmDot),
        E("rhythm.halve_durations", F::Rhythm, "Halve durations", "every editable duration d -> max(1, d/2)", timingOnly, D, false, rhythmHalve),
        E("rhythm.legato", F::Rhythm, "Legato durations", "every editable duration extends to the next later onset on the track (capped at the region end)", timingOnly, D, false, rhythmLegato),
        E("rhythm.quantize_sixteenth", F::Rhythm, "Quantize to sixteenths", "every onset rounds to the nearest multiple of ppq/4 (half rounds down, kept in the region)", timingOnly, O, false, rhythmQuantize),
        V2(E("rhythm.swing_eighths", F::Rhythm, "Swing eighths", "onsets on off-beat eighths of bars in x/4, x/2 or x/1 move later by ppq/6; durations clipped at the region end", timingOnly, O | D, false, rhythmSwing)),
        V2(E("rhythm.syncopate", F::Rhythm, "Syncopate", "one on-beat note moves half a beat (a third of it in 6/8, 9/8, 12/8) earlier keeping its end", timingOnly, O | D, false, rhythmSyncopate)),
        E("rhythm.rest_insert", F::Rhythm, "Insert rest", "one editable note removed", "all other notes", REM, false, rhythmRestInsert),
        E("rhythm.fill_gap", F::Rhythm, "Fill gap", "the longest gap (>= ppq/2) between consecutive editable notes gets a new note: start = gap start, duration min(gap, ppq), pitch and velocity of the preceding note", "all existing notes", ADD, false, rhythmFillGap),
        E("rhythm.rotate_bar", F::Rhythm, "Rotate bar", "in one region bar every editable onset rotates by ppq/4 (wrapping); durations clipped at the bar end", timingOnly, O | D, false, rhythmRotateBar),
        E("rhythm.augment", F::Rhythm, "Augmentation", "onset' = a + 2(onset - a), duration' = 2d clipped at the region end; notes pushed past the end are removed", "pitches and velocities of kept notes", O | D | REM, false, rhythmAugment),
        E("rhythm.diminish", F::Rhythm, "Diminution", "onset' = a + (onset - a)/2, duration' = max(1, d/2)", timingOnly, O | D, false, rhythmDiminish),
        // harmony (11)
        V2(E("harmony.substitute", F::Harmony, "Chord substitution", "one chord replaced by a diatonic or borrowed substitute (roman, root, symbol, pitch classes consistent)", chordTiming, CH, false, harmonySubstitute)),
        V2(E("harmony.tritone_substitute", F::Harmony, "Tritone substitution", "one dominant seventh chord gets root + 6, quality dominant seventh", chordTiming, CH, false, harmonyTritone)),
        V2(E("harmony.relative_swap", F::Harmony, "Relative swap", "one chord with a scale-degree root becomes the diatonic triad a third below", chordTiming, CH, false, harmonyRelative)),
        V2(E("harmony.add_seventh", F::Harmony, "Add seventh", "one triad gains its diatonic seventh", chordTiming, CH, false, harmonyAddSeventh)),
        V2(E("harmony.reduce_to_triad", F::Harmony, "Reduce to triad", "one chord with more than three pitch classes reduced to root, third and fifth", chordTiming, CH, false, harmonyReduce)),
        V2(E("harmony.sus4", F::Harmony, "Suspended fourth", "one major or minor triad: third replaced by the perfect fourth", chordTiming, CH, false, harmonySus4)),
        V2(E("harmony.first_inversion", F::Harmony, "First inversion", "one chord's bass becomes its third", chordTiming, CH, false, harmonyFirstInversion)),
        V2(E("harmony.second_inversion", F::Harmony, "Second inversion", "one chord's bass becomes its fifth", chordTiming, CH, false, harmonySecondInversion)),
        E("harmony.root_position", F::Harmony, "Root position", "one inverted chord's bass reset to the root", chordTiming, CH, false, harmonyRootPosition),
        V2(E("harmony.swap_adjacent", F::Harmony, "Swap adjacent chords", "content of two adjacent editable chords with different content swapped", chordTiming, CH, false, harmonySwapAdjacent)),
        V2(E("harmony.repeat_previous", F::Harmony, "Repeat previous chord", "one chord takes the content of the chord before it", chordTiming, CH, false, harmonyRepeatPrevious)),
        // arrangement (7)
        E("arrangement.thin_alternate", F::Arrangement, "Thin alternate notes", "editable notes at odd positions (1, 3, 5, ...) removed", "all kept notes unchanged", REM, false, arrThin),
        E("arrangement.dropout", F::Arrangement, "Dropout", "every editable note removed", "all non-editable notes", REM, false, arrDropout),
        E("arrangement.octave_double", F::Arrangement, "Octave doubling", "each editable note gains a copy 12 above (or 12 below when above is out of range)", "all existing notes", ADD, true, arrOctaveDouble),
        V2(E("arrangement.harmonize_third", F::Arrangement, "Harmonize in thirds", "each editable note gains a copy a diatonic third above (when in range)", "all existing notes", ADD, true, arrHarmonizeThird)),
        V2(E("arrangement.pedal_tonic", F::Arrangement, "Tonic pedal", "each region bar outside locked sections gains a whole-bar tonic note below the track's lowest note (else the lowest tonic in the role range), velocity = rounded mean track velocity", "all existing notes", ADD, true, arrPedalTonic)),
        E("arrangement.copy_bar", F::Arrangement, "Copy bar", "editable notes of one region bar replaced by copies of the first region bar's editable notes", "all other notes", ADD | REM, false, arrCopyBar),
        E("arrangement.change_program", F::Arrangement, "Change instrument program", "track program becomes another GM program of the same role", "all notes, controllers and other tracks", PR, true, arrChangeProgram),
        // expression (14)
        E("expression.velocity_up", F::Expression, "Louder", "v' = clamp(round(1.2 v), 1, 127)", noteFields, V, false, exVelUp),
        E("expression.velocity_down", F::Expression, "Softer", "v' = clamp(round(0.8 v), 1, 127)", noteFields, V, false, exVelDown),
        E("expression.crescendo", F::Expression, "Crescendo", "v' = clamp(v + round(-12 + 24 (onset - a)/(b - a)), 1, 127)", noteFields, V, false, exCrescendo),
        E("expression.decrescendo", F::Expression, "Decrescendo", "v' = clamp(v + round(12 - 24 (onset - a)/(b - a)), 1, 127)", noteFields, V, false, exDecrescendo),
        E("expression.accent_downbeats", F::Expression, "Accent downbeats", "notes on a bar start: v' = min(127, v + 15)", noteFields, V, false, exAccentDownbeats),
        V2(E("expression.ghost_offbeats", F::Expression, "Ghost off-beats", "notes off the beats of their bar: v' = max(1, round(v/2))", noteFields, V, false, exGhostOffbeats)),
        E("expression.humanize_velocity", F::Expression, "Humanize velocity", "v' = clamp(v + r), r uniform in -6..6 per note", noteFields, V, false, exHumanizeVelocity),
        E("expression.humanize_timing", F::Expression, "Humanize timing", "onset' = clamp(onset + r, a, b - 1), r uniform in -ppq/48..ppq/48 (unchanged when it would enter a locked section)", "pitches, durations, velocities", O, false, exHumanizeTiming),
        E("expression.flatten_velocity", F::Expression, "Flatten velocity", "every v' = round(mean v)", noteFields, V, false, exFlatten),
        E("expression.articulation_staccato", F::Expression, "Staccato articulation", "articulation := staccato", "all note timing, pitch and velocity", A, false, exStaccato),
        E("expression.articulation_legato", F::Expression, "Legato articulation", "articulation := legato", "all note timing, pitch and velocity", A, false, exLegato),
        V2(E("expression.articulation_accent_beats", F::Expression, "Accent beats", "notes on the beats of their bar: articulation := accent", "all note timing, pitch and velocity", A, false, exAccentBeats)),
        E("expression.sustain_pedal", F::Expression, "Sustain pedal", "controller 64 events in the region replaced by on (127) at each bar start and off (0) one tick before each bar end, locked-section bars skipped", "all notes and other controllers", CC, true, exSustain),
        E("expression.swell_cc11", F::Expression, "Expression swell", "controller 11 events in the region replaced by a linear ramp 64..127 at every beat of each bar, locked-section bars skipped", "all notes and other controllers", CC, true, exSwell),
    };
    return v;
}

const Entry* findEntry(const std::string& id) {
    for (const auto& e : entries()) if (e.info.id == id) return &e;
    return nullptr;
}

bool noteLevel(const MutationOpInfo& op) { return (op.touches & (TouchProgram | TouchControls)) == 0; }

}  // namespace

std::string mutationFamilyName(MutationFamily f) {
    switch (f) {
        case MutationFamily::Motif: return "motif";
        case MutationFamily::Rhythm: return "rhythm";
        case MutationFamily::Harmony: return "harmony";
        case MutationFamily::Arrangement: return "arrangement";
        default: return "expression";
    }
}

const std::vector<MutationOpInfo>& mutationCatalog() {
    static const std::vector<MutationOpInfo> v = [] {
        std::vector<MutationOpInfo> out;
        for (const auto& e : entries()) out.push_back(e.info);
        return out;
    }();
    return v;
}

std::size_t mutationCatalogSize() { return mutationCatalog().size(); }

const MutationOpInfo* findMutationOp(const std::string& id) {
    for (const auto& op : mutationCatalog()) if (op.id == id) return &op;
    return nullptr;
}

bool inLockedSection(const Composition& c, Tick onset) {
    for (const auto& s : c.sections)
        if (s.locked && onset >= c.timeMap.barToTick(s.startBar) && onset < c.timeMap.barToTick(s.startBar + s.bars)) return true;
    return false;
}

bool noteInLockedSection(const Composition& c, const Note& n, int earlyNotes) {
    if (inLockedSection(c, n.start)) return true;
    if (earlyNotes < kEarlyNotesRule) return false;
    const Tick line = c.timeMap.barToTick(c.timeMap.tickToBar(n.start).bar + 1);
    return startsEarlyFor(n.start, n.end(), line) && inLockedSection(c, line);
}

Result<std::pair<Tick, Tick>> resolveMutationRegion(const Composition& c, const MutationTarget& t) {
    using R = Result<std::pair<Tick, Tick>>;
    if (t.startBar < 0 || t.bars < 0) return R::fail("mutation.bad_target", "start bar and bar count must be >= 0");
    int pieceBars = std::max(1, c.totalBars());
    if (t.bars == 0) {
        if (t.startBar != 0) return R::fail("mutation.bad_target", "a whole-piece target starts at bar 0");
        return std::pair<Tick, Tick>{0, c.timeMap.barToTick(pieceBars)};
    }
    if (t.startBar + t.bars > pieceBars)
        return R::fail("mutation.bad_target", "region bars " + std::to_string(t.startBar) + ".." + std::to_string(t.startBar + t.bars) + " exceed the piece (" + std::to_string(pieceBars) + " bars)");
    return std::pair<Tick, Tick>{c.timeMap.barToTick(t.startBar), c.timeMap.barToTick(t.startBar + t.bars)};
}

Result<MutationReport> applyMutation(Composition& c, const std::string& opId, const MutationTarget& target, RandomStream& rng) {
    using R = Result<MutationReport>;
    const Entry* entry = findEntry(opId);
    if (!entry) return R::fail("mutation.unknown_op", "unknown mutation operator '" + opId + "'");
    const MutationOpInfo& op = entry->info;
    if (target.track < -1 || target.track >= static_cast<int>(c.tracks.size()))
        return R::fail("mutation.bad_target", "track index " + std::to_string(target.track) + " out of range");
    auto region = resolveMutationRegion(c, target);
    if (!region) return R::fail(region.error().code, region.error().message);
    const Tick a = region.value().first, b = region.value().second;

    Composition work = c;
    Ctx x{work, -1, nullptr, a, b, work.timeMap.tickToBar(a).bar, work.timeMap.tickToBar(b).bar, {}, {}, localKeys(work), 0, 127, rng, 0, {}, {}, {}, {}};
    const OwnedBars bars = ownedBars(c, a, b, target.earlyNotes);  // MG-5404
    auto editableIn = [&](const Track& t, const Note& n) { return !t.locked && !n.locked && bars.contains(n) && !noteInLockedSection(work, n, target.earlyNotes); };

    if (op.family == MutationFamily::Harmony) {
        bool any = false;
        for (std::size_t k = 0; k < work.chords.size(); ++k) {
            const auto& e = work.chords[k];
            if (e.start < a || e.start >= b) continue;
            any = true;
            if (!e.locked && !inLockedSection(work, e.start)) x.ch.push_back(k);
        }
        if (!any) return R::fail("mutation.no_material", "no chord starts in the region");
        if (x.ch.empty()) return R::fail("mutation.locked", "every chord in the region is locked");
    } else {
        auto hasNotes = [&](const Track& t) { return std::any_of(t.notes.begin(), t.notes.end(), [&](const Note& n) { return bars.contains(n); }); };
        auto candidate = [&](const Track& t) { return (!op.pitched || isPitchedRole(t.role)) && hasNotes(t); };
        auto eligible = [&](const Track& t) {
            if (t.locked) return false;
            if (op.id == "arrangement.change_program") {
                bool lockedNote = std::any_of(t.notes.begin(), t.notes.end(), [](const Note& n) { return n.locked; });
                bool lockedSec = std::any_of(work.sections.begin(), work.sections.end(), [](const Section& s) { return s.locked; });
                return !lockedNote && !lockedSec;
            }
            if (!noteLevel(op)) {
                for (int bar = x.barA; bar < x.barB; ++bar) if (!inLockedSection(work, work.timeMap.barToTick(bar))) return true;
                return false;
            }
            return std::any_of(t.notes.begin(), t.notes.end(), [&](const Note& n) { return editableIn(t, n); });
        };
        if (target.track >= 0) {
            const Track& t = work.tracks[static_cast<std::size_t>(target.track)];
            if (op.pitched && !isPitchedRole(t.role)) return R::fail("mutation.no_material", "operator needs a pitched track; '" + t.name + "' is " + roleName(t.role));
            if (!hasNotes(t)) return R::fail("mutation.no_material", "track '" + t.name + "' has no notes in the region");
            if (!eligible(t)) return R::fail("mutation.locked", "the target material of track '" + t.name + "' is locked");
            x.ti = target.track;
        } else {
            std::vector<int> cand, elig;
            for (std::size_t i = 0; i < work.tracks.size(); ++i)
                if (candidate(work.tracks[i])) { cand.push_back(static_cast<int>(i)); if (eligible(work.tracks[i])) elig.push_back(static_cast<int>(i)); }
            if (cand.empty()) return R::fail("mutation.no_material", "no track has eligible material in the region");
            if (elig.empty()) return R::fail("mutation.locked", "all eligible material in the region is locked");
            x.ti = elig[static_cast<std::size_t>(rng.below(elig.size()))];
        }
        x.t = &work.tracks[static_cast<std::size_t>(x.ti)];
        for (std::size_t i = 0; i < x.t->notes.size(); ++i) if (editableIn(*x.t, x.t->notes[i])) x.e.push_back(i);
        for (std::size_t i : x.e) {  // MG-5404: the operators count from the first line of the region
            Note& n = x.t->notes[i];
            if (!bars.earlyForFirst(n)) continue;
            x.lead[n.id] = a - n.start;
            n.duration = n.end() - a;
            n.start = a;
        }
        std::stable_sort(x.e.begin(), x.e.end(), [&](std::size_t p, std::size_t q) {
            const Note& np = x.t->notes[p]; const Note& nq = x.t->notes[q];
            return np.start != nq.start ? np.start < nq.start : np.pitch < nq.pitch;
        });
        if (noteLevel(op) && x.e.empty()) return R::fail("mutation.locked", "no editable note in the region");
        const auto& inst = theory::roleRangeInSong(x.c, x.t->role, x.t->program);
        x.lo = inst.low; x.hi = inst.high;
        for (std::size_t i : x.e) { x.lo = std::min(x.lo, x.t->notes[i].pitch); x.hi = std::max(x.hi, x.t->notes[i].pitch); }
        x.lo = std::max(0, x.lo); x.hi = std::min(127, x.hi);
    }

    if (auto st = entry->fn(x); !st) return R::fail(st.error().code, st.error().message);

    MutationReport rep;
    rep.opId = op.id; rep.track = x.ti; rep.regionStart = a; rep.regionEnd = b; rep.parameter = x.parameter;
    if (x.t) {
        if (x.t->notes.size() - x.removed.size() + x.added.size() > kMaxMutationTrackNotes)
            return R::fail("mutation.size_limit", "track would exceed " + std::to_string(kMaxMutationTrackNotes) + " notes");
        std::vector<Note> kept;
        kept.reserve(x.t->notes.size() + x.added.size());
        for (std::size_t i = 0; i < x.t->notes.size(); ++i) if (!x.removed.count(i)) kept.push_back(x.t->notes[i]);
        for (auto n : x.added) { n.id = work.allocateId(); kept.push_back(n); }
        x.t->notes = std::move(kept);
        const Track& orig = c.tracks[static_cast<std::size_t>(x.ti)];
        if (!x.lead.empty() || bars.endIsLine) {  // MG-5404: the leads come back; a note written new or moved makes room for a kept note of its pitch
            std::vector<Note> outside;
            std::unordered_map<StableId, const Note*> was;
            for (const auto& n : orig.notes) {
                was[n.id] = &n;
                if (!bars.contains(n)) outside.push_back(n);
            }
            for (auto& n : x.t->notes) {
                const auto lead = x.lead.find(n.id);
                if (lead != x.lead.end() && n.start == a) {
                    n.start -= lead->second;
                    n.duration += lead->second;
                }
                const auto o = was.find(n.id);
                if (o != was.end() && o->second->pitch == n.pitch && o->second->start == n.start && o->second->duration == n.duration) continue;
                std::vector<Note> one{n};
                fitBesideKept(one, outside, bars);
                n = one.front();
            }
        }
        x.t->sortEvents();
        // audit against the input: locked material identical, new or moved onsets inside the region and outside locked sections
        std::unordered_map<StableId, const Note*> now;
        for (const auto& n : x.t->notes) now[n.id] = &n;
        std::set<StableId> origIds;
        for (const auto& n : orig.notes) {
            origIds.insert(n.id);
            auto it = now.find(n.id);
            if (!editableIn(orig, n)) {
                if (it == now.end() || !(*it->second == n)) return R::fail("mutation.invalid_result", "internal: locked or out-of-region note " + std::to_string(n.id) + " changed");
                continue;
            }
            if (it == now.end()) { rep.removedNotes.push_back(n.id); continue; }
            const Note& m = *it->second;
            if (m == n) continue;
            if (m.start != n.start && !onsetOk(x, m.start)) return R::fail("mutation.not_applicable", "result would move an onset into a locked section or out of the region");
            rep.changedNotes.push_back(n.id);
        }
        for (const auto& n : x.t->notes)
            if (!origIds.count(n.id)) {
                if (!onsetOk(x, n.start)) return R::fail("mutation.not_applicable", "result would add a note in a locked section or out of the region");
                rep.addedNotes.push_back(n.id);
            }
        std::sort(rep.changedNotes.begin(), rep.changedNotes.end());
        std::sort(rep.addedNotes.begin(), rep.addedNotes.end());
        std::sort(rep.removedNotes.begin(), rep.removedNotes.end());
    }
    for (std::size_t k = 0; k < c.chords.size(); ++k)
        if (!(c.chords[k] == work.chords[k])) {
            if (std::find(x.ch.begin(), x.ch.end(), k) == x.ch.end()) return R::fail("mutation.invalid_result", "internal: non-editable chord changed");
            rep.changedChords.push_back(k);
        }
    bool trackLevel = x.t && (x.t->program != c.tracks[static_cast<std::size_t>(x.ti)].program || !(x.t->controls == c.tracks[static_cast<std::size_t>(x.ti)].controls));
    if (rep.changedNotes.empty() && rep.addedNotes.empty() && rep.removedNotes.empty() && rep.changedChords.empty() && !trackLevel)
        return R::fail("mutation.not_applicable", op.id + " changes nothing here");
    auto diags = validateComposition(work);
    if (hasErrors(diags)) return R::fail("mutation.invalid_result", "internal: result fails validation: " + formatDiagnostics(diags));
    std::string where = x.t ? "track '" + x.t->name + "'" : "chords";
    rep.description = op.id + " on " + where + " bars " + std::to_string(x.barA) + "-" + std::to_string(x.barB - 1) + ": " + x.desc;
    c = std::move(work);
    return rep;
}

}  // namespace mg::evo
