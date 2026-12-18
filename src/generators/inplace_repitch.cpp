// MG-3645 in-place re-pitch mode (see inplace_repitch.h and specs/3645-mg-3645-chart-morph-inplace-repitch).
// Qt-free, deterministic; ordered containers and stable sorts only.
#include "midigenesis/generators/inplace_repitch.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iterator>
#include <map>
#include <set>

#include "midigenesis/theory/theory.h"

namespace mg::gen {

const std::vector<std::string>& repitchIds() {
    static const std::vector<std::string> ids{
        "expect_controlled_surprise", "expect_implication_realization", "expect_leap_compensation", "expect_phrase_arch",
        "expect_repetition_avoidance", "motif_fragmentation", "motif_interpolation", "motif_interval_contraction",
        "motif_interval_expansion", "motif_inversion_answer", "motif_pitch_rotation", "motif_recombination", "motif_repetition",
        "motif_retrograde_answer", "motif_sequence_down", "motif_sequence_up", "search_bidirectional_phrase",
        "search_cadence_target", "search_dp_smooth", "search_exact_endpoint", "search_forward_check", "search_interval_budget",
        "search_rhythm_conditioned", "vl_assignment_motion", "vl_common_tone", "vl_contrary_outer", "vl_register_aware",
        "vl_shortest_path", "vl_spacing_targets"};
    return ids;
}

bool repitchEditor(const std::string& id) {
    const auto& ids = repitchIds();
    return std::binary_search(ids.begin(), ids.end(), id);
}

namespace {
using Events = std::vector<Note>;
using R = Result<Events>;

R refuse(const std::string& id, const std::string& why) { return R::fail("edit.repitch", id + ": " + why); }

// Nearest scale pitch to p inside [lo, hi] (ties lower); p itself when it is in the scale.
int snap(int p, int lo, int hi, const Context& ctx) {
    const auto s = ctx.scale();
    auto ok = [&](int x) { return x >= lo && x <= hi && x >= 0 && x <= 127 && theory::inScale(x, ctx.key.tonic, s); };
    if (ok(p)) return p;
    for (int d = 1; d <= 127; ++d) {
        if (ok(p - d)) return p - d;
        if (ok(p + d)) return p + d;
    }
    return std::clamp(p, 0, 127);
}

struct Guide {
    std::map<Tick, std::vector<int>> byOnset;  // onset -> sorted pitches
    Events notes;
};

// Guide pitches for onset t: sounding at t, else the latest earlier onset, else the first later onset.
// Harmony for the guide when the context has no chord in the section (a chart without chord events): one diatonic
// triad per bar, rooted on the scale pitch class nearest the bar's lowest note (the key's tonic for an empty bar).
std::vector<ChordEvent> barHarmony(const Events& notes, const StrategyInput& in) {
    std::vector<ChordEvent> out;
    const auto s = in.ctx.scale();
    const int n = static_cast<int>(s.intervals.size());
    if (n == 0) return out;
    const int tonic = in.ctx.key.tonic;
    for (int bar = in.startBar; bar < in.startBar + in.bars; ++bar) {
        const Tick b0 = in.ctx.barTick(bar), b1 = in.ctx.barTick(bar + 1);
        int low = -1;
        for (const auto& x : notes)
            if (x.start >= b0 && x.start < b1 && (low < 0 || x.pitch < low)) low = x.pitch;
        int degree = 0;
        if (low >= 0) {
            const int pc = ((low - tonic) % 12 + 12) % 12;
            int best = 99;
            for (int d = 0; d < n; ++d) {
                const int diff = std::min((pc - s.intervals[d] + 12) % 12, (s.intervals[d] - pc + 12) % 12);
                if (diff < best) { best = diff; degree = d; }
            }
        }
        ChordEvent c;
        c.start = b0;
        c.duration = b1 - b0;
        c.root = (tonic + s.intervals[degree]) % 12;
        for (int k : {0, 2, 4}) c.pitchClasses.push_back((tonic + s.intervals[(degree + k) % n]) % 12);
        c.estimated = true;
        out.push_back(c);
    }
    return out;
}

std::vector<int> guideAt(const Guide& g, Tick t) {
    std::vector<int> v;
    for (const auto& n : g.notes)
        if (n.start <= t && t < n.end()) v.push_back(n.pitch);
    if (v.empty()) {
        auto it = g.byOnset.upper_bound(t);
        if (it != g.byOnset.begin()) v = std::prev(it)->second;
        else if (it != g.byOnset.end()) v = it->second;
    }
    std::stable_sort(v.begin(), v.end());
    return v;
}
}  // namespace

R repitchInPlace(const GeneratorRegistry& registry, const std::string& id, const Events& notes, StrategyInput input, RandomStream& rng) {
    if (!repitchEditor(id)) return refuse(id, "not an in-place re-pitch op");
    if (notes.empty()) return refuse(id, "no notes in the section");
    const auto info = registry.info(id);
    if (!info) return refuse(id, "unknown op");
    int lo = 127, hi = 0;
    for (const auto& n : notes) { lo = std::min(lo, n.pitch); hi = std::max(hi, n.pitch); }
    const int centre2 = lo + hi;  // twice the centre of the notes' register
    if (hi - lo < 12) {
        const int extra = 12 - (hi - lo);
        lo -= extra / 2;
        hi += extra - extra / 2;
    }
    lo = std::max(0, lo);
    hi = std::min(127, hi);
    input.role = info->roles.empty() ? TrackRole::Lead : info->roles.front();
    {
        const Tick t0 = input.ctx.barTick(input.startBar), t1 = input.ctx.barTick(input.startBar + input.bars);
        bool harmony = false;
        for (const auto& c : input.ctx.chords) harmony = harmony || (c.start < t1 && c.start + c.duration > t0 && !c.pitchClasses.empty());
        if (!harmony) input.ctx.chords = barHarmony(notes, input);
    }
    // The guide: the op on the section in the notes' register, then 24 semitones, then the op's catalogue register moved
    // by whole octaves towards the notes (first that yields notes).
    Guide g;
    std::string why = "produced no notes in the section";
    for (int attempt = 0; attempt < 3 && g.notes.empty(); ++attempt) {
        auto in = input;
        int shift = 0;
        if (attempt == 0) { in.low = lo; in.high = hi; }
        else if (attempt == 1) { in.low = std::max(0, (centre2 - 24) / 2); in.high = std::min(127, in.low + 24); }
        else {
            const auto cat = catalogFixtureInput(info.value());
            in.low = cat.low;
            in.high = cat.high;
            shift = 12 * static_cast<int>(std::lround((centre2 / 2.0 - (cat.low + cat.high) / 2.0) / 12.0));
        }
        auto run = registry.run(id, in, rng);
        if (!run) { why = "refused the section (" + run.error().message + ")"; continue; }
        for (auto n : run.value()) {
            n.pitch = std::clamp(n.pitch + shift, 0, 127);
            g.notes.push_back(n);
        }
    }
    if (g.notes.empty()) return refuse(id, why);
    for (const auto& n : g.notes) g.byOnset[n.start].push_back(n.pitch);
    for (auto& [t, v] : g.byOnset) std::stable_sort(v.begin(), v.end());

    Events out = notes;
    std::vector<bool> fixed(notes.size());
    for (std::size_t i = 0; i < notes.size(); ++i) fixed[i] = notes[i].locked;
    // Onset groups, each ordered by pitch then input order.
    std::map<Tick, std::vector<std::size_t>> groups;
    for (std::size_t i = 0; i < notes.size(); ++i) groups[notes[i].start].push_back(i);
    for (auto& [t, idx] : groups) {
        std::stable_sort(idx.begin(), idx.end(), [&](std::size_t a, std::size_t b) { return notes[a].pitch < notes[b].pitch; });
        const auto guide = guideAt(g, t);
        std::set<int> used;
        for (auto i : idx) if (fixed[i]) used.insert(notes[i].pitch);
        std::vector<std::size_t> free;
        for (auto i : idx) if (!fixed[i]) free.push_back(i);
        const std::size_t k = free.size(), m = guide.size();
        for (std::size_t r = 0; r < k; ++r) {
            const auto i = free[r];
            int p;
            if (k == 1) {
                p = guide.front();
                for (int x : guide)
                    if (std::abs(x - notes[i].pitch) < std::abs(p - notes[i].pitch)) p = x;
            } else {
                p = guide[static_cast<std::size_t>(std::lround(double(r) * double(m - 1) / double(k - 1)))];
            }
            p = snap(p, lo, hi, input.ctx);
            if (used.count(p)) {
                const auto s = input.ctx.scale();
                int found = -1;
                for (int d = 1; d <= 127 && found < 0; ++d)
                    for (int x : {p + d, p - d})
                        if (found < 0 && x >= lo && x <= hi && theory::inScale(x, input.ctx.key.tonic, s) && !used.count(x)) found = x;
                if (found < 0) return refuse(id, "no free scale pitch for the notes at tick " + std::to_string(t));
                p = found;
            }
            used.insert(p);
            out[i].pitch = p;
        }
    }
    // Same-pitch overlaps across onsets: trim an editable earlier note to the later onset; otherwise the later note
    // returns to its original pitch and duration. Repeat until none remain (bounded).
    for (int pass = 0; pass < 64; ++pass) {
        std::vector<std::size_t> order(out.size());
        for (std::size_t i = 0; i < order.size(); ++i) order[i] = i;
        std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
            return out[a].pitch != out[b].pitch ? out[a].pitch < out[b].pitch : out[a].start < out[b].start;
        });
        bool changed = false;
        for (std::size_t j = 1; j < order.size(); ++j) {
            auto& a = out[order[j - 1]];
            auto& b = out[order[j]];
            if (a.pitch != b.pitch || b.start >= a.end()) continue;
            const auto ia = order[j - 1], ib = order[j];
            if (!fixed[ia] && a.start < b.start) a.duration = b.start - a.start;
            else if (b.pitch != notes[ib].pitch) b = notes[ib];
            else if (a.pitch != notes[ia].pitch) a = notes[ia];
            else continue;
            changed = true;
        }
        if (!changed) break;
    }
    return out;
}

}  // namespace mg::gen
