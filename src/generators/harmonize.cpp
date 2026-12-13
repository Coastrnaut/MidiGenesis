// MG-1469 melody harmonizer (see harmonize.h). Original implementation.
#include "midigenesis/generators/harmonize.h"

#include <algorithm>
#include <limits>
#include <set>

#include "midigenesis/theory/theory.h"

namespace mg::gen {

namespace {
struct Candidate {
    std::string roman;
    std::vector<int> pcs;
    ChordEvent event;  // start and duration set per span
};
bool holds(const Candidate& c, int pitch) { return std::find(c.pcs.begin(), c.pcs.end(), theory::pc(pitch)) != c.pcs.end(); }
}  // namespace

bool isStrongBeat(const TimeMap& tm, Tick t) {
    const auto pos = tm.tickToBar(t);
    if (pos.tickInBar == 0) return true;
    const auto m = tm.meterAtBar(pos.bar);
    const Tick bar = tm.ticksPerBar(pos.bar);
    return m.numerator % 2 == 0 && bar % 2 == 0 && pos.tickInBar == bar / 2;
}

Result<std::vector<ChordEvent>> harmonizeMelody(const std::vector<Note>& melody, const TimeMap& tm, const KeySignature& key, int startBar, int bars,
                                                const HarmonizeOptions& options, HarmonizeReport* report) {
    using R = Result<std::vector<ChordEvent>>;
    if (startBar < 0 || bars < 1 || bars > 4096) return R::fail("harmonize.bad_span", "harmonize needs 1..4096 bars from bar 1 or later");
    auto scale = theory::findScale(key.scale);
    if (!scale) return R::fail("harmonize.bad_key", "unknown scale '" + key.scale + "'");
    static const std::set<std::string> kGrammars{"pop", "classical", "jazz", "trance", "ambient", "modal"};
    if (!kGrammars.count(options.grammar)) return R::fail("harmonize.bad_grammar", "unknown grammar '" + options.grammar + "'");
    const auto& iv = scale.value().intervals;
    const bool minor = std::find(iv.begin(), iv.end(), 3) != iv.end() && std::find(iv.begin(), iv.end(), 4) == iv.end();
    const theory::HarmonicGrammar g = theory::grammarFor(options.grammar, minor);
    // Vocabulary: every chord named in the grammar's rules, in first-seen order.
    std::vector<Candidate> vocab;
    auto add = [&](const std::string& roman) {
        if (std::any_of(vocab.begin(), vocab.end(), [&](const Candidate& c) { return c.roman == roman; })) return;
        auto ch = theory::romanToChord(roman, key);
        if (!ch) return;
        Candidate c;
        c.roman = roman;
        c.pcs = ch.value().pitchClasses();
        c.event.symbol = ch.value().symbol(theory::keyPrefersFlats(key.tonic, key.scale));
        c.event.roman = roman;
        c.event.root = ch.value().root;
        c.event.pitchClasses = c.pcs;
        vocab.push_back(std::move(c));
    };
    add(g.start);
    for (const auto& r : g.rules) {
        add(r.from);
        add(r.to);
    }
    add(g.final);
    if (vocab.empty()) return R::fail("harmonize.bad_grammar", "the grammar has no chord this key can spell");
    // Spans.
    struct Span { Tick a, b; std::vector<int> strong, weak; };
    std::vector<Span> spans;
    auto fill = [&](Span& s) {
        for (const auto& n : melody)
            if (n.start >= s.a && n.start < s.b) (isStrongBeat(tm, n.start) ? s.strong : s.weak).push_back(n.pitch);
    };
    for (int b = startBar; b < startBar + bars; ++b) {
        Span whole{tm.barToTick(b), tm.barToTick(b + 1), {}, {}};
        fill(whole);
        const Tick len = whole.b - whole.a;
        bool split = false;
        if (options.splitBars && whole.strong.size() >= 2 && tm.meterAtBar(b).numerator % 2 == 0 && len % 2 == 0) {
            std::size_t best = 0;
            for (const auto& c : vocab)
                best = std::max<std::size_t>(best, static_cast<std::size_t>(std::count_if(whole.strong.begin(), whole.strong.end(), [&](int p) { return holds(c, p); })));
            split = 5 * best < 4 * whole.strong.size();
        }
        if (!split) {
            spans.push_back(std::move(whole));
        } else {
            Span x{whole.a, whole.a + len / 2, {}, {}}, y{whole.a + len / 2, whole.b, {}, {}};
            fill(x);
            fill(y);
            spans.push_back(std::move(x));
            spans.push_back(std::move(y));
        }
    }
    // Best path (Viterbi).
    const std::size_t n = spans.size(), k = vocab.size();
    auto local = [&](std::size_t s, std::size_t c) {
        double v = 0;
        for (int p : spans[s].strong) v += holds(vocab[c], p) ? 10 : 0;
        for (int p : spans[s].weak) v += holds(vocab[c], p) ? 1 : 0;
        return v;
    };
    auto step = [&](std::size_t from, std::size_t to) {
        double w = -4;
        for (const auto& r : g.rules)
            if (r.from == vocab[from].roman && r.to == vocab[to].roman) w = r.weight;
        if (from == to) w = -3;
        return w;
    };
    std::vector<std::vector<double>> score(n, std::vector<double>(k, 0));
    std::vector<std::vector<std::size_t>> back(n, std::vector<std::size_t>(k, 0));
    for (std::size_t c = 0; c < k; ++c) score[0][c] = local(0, c) + (vocab[c].roman == g.start ? 1 : 0);
    for (std::size_t s = 1; s < n; ++s)
        for (std::size_t c = 0; c < k; ++c) {
            double best = -std::numeric_limits<double>::infinity();
            std::size_t arg = 0;
            for (std::size_t p = 0; p < k; ++p) {
                const double v = score[s - 1][p] + step(p, c);
                if (v > best) {
                    best = v;
                    arg = p;
                }
            }
            score[s][c] = best + local(s, c);
            back[s][c] = arg;
        }
    std::size_t last = 0;
    double bestEnd = -std::numeric_limits<double>::infinity();
    for (std::size_t c = 0; c < k; ++c) {
        const double v = score[n - 1][c] + (vocab[c].roman == g.final ? 3 : 0);
        if (v > bestEnd) {
            bestEnd = v;
            last = c;
        }
    }
    std::vector<std::size_t> path(n);
    path[n - 1] = last;
    for (std::size_t s = n - 1; s > 0; --s) path[s - 1] = back[s][path[s]];
    // Chords (adjacent equal spans merge) and the report.
    HarmonizeReport rep;
    rep.spans = static_cast<int>(n);
    std::vector<ChordEvent> out;
    std::set<std::string> distinct;
    for (std::size_t s = 0; s < n; ++s) {
        const Candidate& c = vocab[path[s]];
        rep.romans.push_back(c.roman);
        distinct.insert(c.roman);
        for (int p : spans[s].strong) {
            ++rep.strongNotes;
            rep.strongChordTones += holds(c, p) ? 1 : 0;
        }
        if (!out.empty() && out.back().roman == c.roman && out.back().start + out.back().duration == spans[s].a) {
            out.back().duration = spans[s].b - out.back().start;
            continue;
        }
        ChordEvent e = c.event;
        e.start = spans[s].a;
        e.duration = spans[s].b - spans[s].a;
        out.push_back(std::move(e));
    }
    rep.distinctChords = static_cast<int>(distinct.size());
    rep.strongShare = rep.strongNotes > 0 ? static_cast<double>(rep.strongChordTones) / rep.strongNotes : 1.0;
    if (report) *report = rep;
    return out;
}

std::vector<Note> chordTrackNotes(const std::vector<ChordEvent>& chords, int low, int high) {
    std::vector<Note> out;
    for (const auto& c : chords) {
        std::vector<int> pitches;
        int floor = low;
        for (int pc : c.pitchClasses) {
            int p = floor + ((theory::pc(pc) - theory::pc(floor)) + 12) % 12;
            while (p > high) p -= 12;
            if (p < low) continue;
            pitches.push_back(p);
            floor = p + 1;
            if (floor > high) floor = low;
        }
        std::sort(pitches.begin(), pitches.end());
        pitches.erase(std::unique(pitches.begin(), pitches.end()), pitches.end());
        for (int p : pitches) out.push_back(Note{0, c.start, c.duration, p, 72});
    }
    return out;
}

}  // namespace mg::gen
