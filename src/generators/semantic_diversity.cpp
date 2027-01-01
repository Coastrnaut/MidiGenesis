// MG-253 semantic descriptor and set distances (see semantic_diversity.h). MG-2400: within-voice interval reference.
#include "midigenesis/generators/semantic_diversity.h"

#include <algorithm>
#include <cstdlib>
#include <numeric>

namespace mg::gen {

namespace {
struct Event {
    Tick t = 0;
    int mask = 0;      // sounding pitch classes relative to the tonic
    int top = 0;       // highest attacked pitch
    int velocity = 0;  // of the top note
    Tick duration = 0; // of the top note
};
std::uint64_t mix(std::uint64_t h, std::uint64_t v) {
    h ^= v + 0x9E3779B97F4A7C15ull + (h << 6) + (h >> 2);
    h *= 0xBF58476D1CE4E5B9ull;
    return h ^ (h >> 31);
}

// Sounding notes (duration > 0) by onset, then pitch; one event per onset (MG-253).
struct Events {
    std::vector<Note> notes;
    std::vector<Event> ev;
};
Events onsetEvents(const std::vector<Note>& input, const Context& ctx) {
    Events out;
    auto& notes = out.notes;
    auto& ev = out.ev;
    for (const auto& n : input) if (n.duration > 0) notes.push_back(n);
    // MG-3466: stable, so of notes with one onset and pitch the last in the input (the last written) gives velocity and
    // duration on every platform.
    std::stable_sort(notes.begin(), notes.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
    for (const auto& n : notes) {
        if (!ev.empty() && ev.back().t == n.start) {
            if (n.pitch >= ev.back().top) { ev.back().top = n.pitch; ev.back().velocity = n.velocity; ev.back().duration = n.duration; }
        } else {
            ev.push_back({n.start, 0, n.pitch, n.velocity, n.duration});
        }
    }
    // Sounding pitch classes at each onset: notes attacked at or before it that are still sounding.
    for (auto& e : ev)
        for (const auto& n : notes) {
            if (n.start > e.t) break;
            if (n.end() > e.t) e.mask |= 1 << (((n.pitch - ctx.key.tonic) % 12 + 12) % 12);
        }
    return out;
}

// Unclamped step of each event's top note from the earlier note it is measured from (0 for the first).
std::vector<int> topSteps(const Events& e, IntervalReference reference) {
    std::vector<int> steps(e.ev.size(), 0);
    if (reference == IntervalReference::EventStream) {
        for (std::size_t i = 1; i < e.ev.size(); ++i) steps[i] = e.ev[i].top - e.ev[i - 1].top;
        return steps;
    }
    // MG-2400 voice rule (spec Clarifications): within one onset, highest pitch first (ties in input order); a note joins
    // the nearest open voice within 7 semitones that has no note at this onset, ties to the voice started first.
    struct Voice { int last; Tick onset; };
    std::vector<Voice> voices;
    const auto place = [&voices](const Note& n) {
        std::size_t best = voices.size();
        int bestDistance = 8;
        for (std::size_t v = 0; v < voices.size(); ++v) {
            if (voices[v].onset == n.start) continue;  // one note per voice per onset
            const int dist = std::abs(n.pitch - voices[v].last);
            if (dist < bestDistance) { bestDistance = dist; best = v; }
        }
        if (best == voices.size()) { voices.push_back({n.pitch, n.start}); return 0; }
        const int step = n.pitch - voices[best].last;
        voices[best] = {n.pitch, n.start};
        return step;
    };
    // The notes of one onset are sorted by pitch ascending (ties in input order): walk the runs of one pitch from the
    // highest down, each run front to back.
    std::size_t i = 0;
    for (std::size_t ei = 0; ei < e.ev.size(); ++ei) {
        const std::size_t first = i;
        while (i < e.notes.size() && e.notes[i].start == e.ev[ei].t) ++i;
        bool top = true;
        for (std::size_t runEnd = i; runEnd > first;) {
            std::size_t runStart = runEnd - 1;
            while (runStart > first && e.notes[runStart - 1].pitch == e.notes[runEnd - 1].pitch) --runStart;
            for (std::size_t k = runStart; k < runEnd; ++k) {
                const int step = place(e.notes[k]);
                if (top) { steps[ei] = step; top = false; }  // the top note
            }
            runEnd = runStart;
        }
    }
    return steps;
}
}  // namespace

std::vector<int> semanticIntervals(const std::vector<Note>& notes, const Context& ctx, IntervalReference reference) {
    const Events e = onsetEvents(notes, ctx);
    std::vector<int> out;
    for (int s : topSteps(e, reference)) out.push_back(std::clamp(s, -12, 12));
    return out;
}

SemanticDescriptor semanticDescriptor(const std::vector<Note>& input, const Context& ctx) {
    return semanticDescriptor(input, ctx, IntervalReference::EventStream);
}

SemanticDescriptor semanticDescriptor(const std::vector<Note>& input, const Context& ctx, IntervalReference reference) {
    SemanticDescriptor d;
    const Events events = onsetEvents(input, ctx);
    const auto& ev = events.ev;
    d.events = ev.size();
    if (ev.empty()) return d;
    const std::vector<int> steps = topSteps(events, reference);
    const Tick six = std::max<Tick>(1, ctx.timeMap.ppq() / 4);
    // Accent relative to the median top-note velocity: ghost (<= -12), normal, accent (>= +12). Small humanising
    // velocity jitter does not change the class; an accent pattern does.
    std::vector<int> vels;
    for (const auto& e : ev) vels.push_back(e.velocity);
    std::nth_element(vels.begin(), vels.begin() + static_cast<std::ptrdiff_t>(vels.size() / 2), vels.end());
    const int median = vels[vels.size() / 2];
    std::vector<std::uint64_t> tokens;
    tokens.reserve(ev.size());
    for (std::size_t i = 0; i < ev.size(); ++i) {
        Tick inBar = ctx.timeMap.tickToBar(ev[i].t).tickInBar;
        std::uint64_t pos = static_cast<std::uint64_t>(inBar / six);
        std::uint64_t micro = static_cast<std::uint64_t>((inBar % six) * 6 / six);
        int rel = ev[i].velocity - median;
        std::uint64_t accent = rel >= 12 ? 2u : rel <= -12 ? 0u : 1u;
        std::uint64_t dur = static_cast<std::uint64_t>(std::min<Tick>(16, (ev[i].duration + six / 2) / six));
        std::uint64_t ioi = i + 1 < ev.size() ? static_cast<std::uint64_t>(std::min<Tick>(32, (ev[i + 1].t - ev[i].t + six / 2) / six)) : 0;
        std::uint64_t iv = static_cast<std::uint64_t>(std::clamp(steps[i], -12, 12) + 12);
        std::uint64_t h = 0x84222325CBF29CE4ull;
        for (std::uint64_t v : {static_cast<std::uint64_t>(ev[i].mask), pos, micro, accent, dur, ioi, iv}) h = mix(h, v);
        tokens.push_back(h);
    }
    const std::size_t k = std::min<std::size_t>(3, tokens.size());
    for (std::size_t i = 0; i + k <= tokens.size(); ++i) {
        std::uint64_t h = 0x9AE16A3B2F90404Full ^ k;
        for (std::size_t j = 0; j < k; ++j) h = mix(h, tokens[i + j]);
        d.shingles.push_back(h);
    }
    std::sort(d.shingles.begin(), d.shingles.end());
    d.shingles.erase(std::unique(d.shingles.begin(), d.shingles.end()), d.shingles.end());
    return d;
}

double semanticDistance(const SemanticDescriptor& a, const SemanticDescriptor& b) {
    if (a.shingles.empty() && b.shingles.empty()) return 0.0;
    std::size_t i = 0, j = 0, inter = 0;
    while (i < a.shingles.size() && j < b.shingles.size()) {
        if (a.shingles[i] == b.shingles[j]) { ++inter; ++i; ++j; }
        else if (a.shingles[i] < b.shingles[j]) ++i;
        else ++j;
    }
    std::size_t uni = a.shingles.size() + b.shingles.size() - inter;
    return 1.0 - static_cast<double>(inter) / static_cast<double>(uni);
}

double seedSetDistance(const std::vector<SemanticDescriptor>& a, const std::vector<SemanticDescriptor>& b) {
    if (a.empty() || b.empty()) return 1.0;
    std::vector<double> ab(a.size(), 1.0), ba(b.size(), 1.0);
    for (std::size_t i = 0; i < a.size(); ++i)
        for (std::size_t j = 0; j < b.size(); ++j) {
            double d = semanticDistance(a[i], b[j]);
            ab[i] = std::min(ab[i], d);
            ba[j] = std::min(ba[j], d);
        }
    double sum = std::accumulate(ab.begin(), ab.end(), 0.0) + std::accumulate(ba.begin(), ba.end(), 0.0);
    return sum / static_cast<double>(a.size() + b.size());
}

int semanticClasses(const std::vector<SemanticDescriptor>& ds, double mergeBelow) {
    std::vector<std::size_t> parent(ds.size());
    std::iota(parent.begin(), parent.end(), std::size_t{0});
    auto root = [&](std::size_t x) { while (parent[x] != x) x = parent[x] = parent[parent[x]]; return x; };
    for (std::size_t i = 0; i < ds.size(); ++i)
        for (std::size_t j = i + 1; j < ds.size(); ++j)
            if (semanticDistance(ds[i], ds[j]) < mergeBelow) parent[root(j)] = root(i);
    int classes = 0;
    for (std::size_t i = 0; i < ds.size(); ++i) classes += root(i) == i ? 1 : 0;
    return classes;
}

}  // namespace mg::gen
