// MG-025 voice leading, MG-029 counterpoint, MG-030 instrument knowledge.
#include <algorithm>
#include <cstdlib>
#include <functional>
#include <limits>
#include <map>
#include <tuple>
#include <string>
#include <set>

#include "midigenesis/theory/low_tuning.h"
#include "midigenesis/theory/theory.h"

namespace mg::theory {

// ---------------- MG-025 ----------------
int movementCost(const std::vector<int>& a, const std::vector<int>& b) {
    int cost = 0;
    for (std::size_t i = 0; i < std::min(a.size(), b.size()); ++i) cost += std::abs(a[i] - b[i]);
    return cost;
}

std::vector<std::vector<int>> candidateVoicings(const Chord& c, const VoiceLeadingOptions& opt) {
    std::vector<int> pcs = c.pitchClasses();
    std::size_t n = opt.voices.size();
    std::vector<std::vector<int>> perVoice(n);
    for (std::size_t v = 0; v < n; ++v)
        for (int p = opt.voices[v].low; p <= opt.voices[v].high; ++p)
            if (std::find(pcs.begin(), pcs.end(), pc(p)) != pcs.end()) perVoice[v].push_back(p);
    std::vector<std::vector<int>> out;
    std::vector<int> cur;
    std::function<void(std::size_t)> rec = [&](std::size_t v) {
        if (v == n) {
            if (c.bass >= 0 && pc(cur.front()) != c.bass) return;
            std::vector<int> present;
            for (int p : cur) present.push_back(pc(p));
            auto has = [&](int x) { return std::find(present.begin(), present.end(), x) != present.end(); };
            if (opt.requireRoot && !has(c.root)) return;
            if (n >= pcs.size()) {
                for (int x : pcs) if (!has(x)) return;
            } else if (pcs.size() > 1 && !has(pcs[1])) {
                return;  // keep the third (second chord member) when voices are scarce
            }
            out.push_back(cur);
            return;
        }
        for (int p : perVoice[v]) {
            if (!cur.empty()) {
                if (opt.forbidCrossing && p <= cur.back()) continue;
                if (v >= 2 && p - cur.back() > opt.maxSpacing) continue;
            }
            cur.push_back(p);
            rec(v + 1);
            cur.pop_back();
        }
    };
    rec(0);
    return out;
}

Result<std::vector<std::vector<int>>> voiceLead(const std::vector<Chord>& chords, const VoiceLeadingOptions& opt) {
    using R = Result<std::vector<std::vector<int>>>;
    if (chords.empty()) return std::vector<std::vector<int>>{};
    std::vector<std::vector<std::vector<int>>> cands;
    for (std::size_t i = 0; i < chords.size(); ++i) {
        cands.push_back(candidateVoicings(chords[i], opt));
        if (cands.back().empty()) return R::fail("voicelead.infeasible", "no voicing satisfies ranges/spacing for chord " + std::to_string(i) + " (" + chords[i].symbol() + ")");
    }
    // Viterbi: minimal total movement; first candidate wins ties (deterministic).
    std::vector<std::vector<int>> cost(chords.size()), back(chords.size());
    cost[0].assign(cands[0].size(), 0);
    back[0].assign(cands[0].size(), -1);
    for (std::size_t i = 1; i < chords.size(); ++i) {
        cost[i].assign(cands[i].size(), std::numeric_limits<int>::max());
        back[i].assign(cands[i].size(), -1);
        for (std::size_t b = 0; b < cands[i].size(); ++b)
            for (std::size_t a = 0; a < cands[i - 1].size(); ++a) {
                int c = cost[i - 1][a] + movementCost(cands[i - 1][a], cands[i][b]);
                if (c < cost[i][b]) { cost[i][b] = c; back[i][b] = static_cast<int>(a); }
            }
    }
    std::size_t last = chords.size() - 1;
    std::size_t best = static_cast<std::size_t>(std::min_element(cost[last].begin(), cost[last].end()) - cost[last].begin());
    std::vector<std::vector<int>> out(chords.size());
    for (std::size_t i = chords.size(); i-- > 0;) {
        out[i] = cands[i][best];
        if (i) best = static_cast<std::size_t>(back[i][best]);
    }
    return out;
}

// ---------------- MG-029 ----------------
bool isConsonant(int interval) {
    int i = std::abs(interval) % 12;
    return i == 0 || i == 3 || i == 4 || i == 7 || i == 8 || i == 9;
}

namespace {
bool isPerfect(int interval) { int i = std::abs(interval) % 12; return i == 0 || i == 7; }
}

std::vector<CounterpointViolation> checkFirstSpecies(const std::vector<int>& cf, const std::vector<int>& cp, const CounterpointOptions& opt) {
    std::vector<CounterpointViolation> v;
    if (cf.size() != cp.size() || cf.empty()) { v.push_back({0, "length"}); return v; }
    for (std::size_t i = 0; i < cf.size(); ++i) {
        int iv = cp[i] - cf[i];
        if (opt.above > 0 && iv < 0) v.push_back({i, "voice-crossing"});
        if (!isConsonant(iv)) v.push_back({i, "dissonance"});
        if (cp[i] < opt.lowLimit || cp[i] > opt.highLimit) v.push_back({i, "range"});
        if (i && std::abs(cp[i] - cp[i - 1]) > 12) v.push_back({i, "leap"});
        if (opt.strict && i) {
            int prev = cp[i - 1] - cf[i - 1];
            bool moved = cp[i] != cp[i - 1] || cf[i] != cf[i - 1];
            int dirA = (cp[i] > cp[i - 1]) - (cp[i] < cp[i - 1]);
            int dirB = (cf[i] > cf[i - 1]) - (cf[i] < cf[i - 1]);
            if (moved && isPerfect(iv) && isPerfect(prev) && std::abs(iv) % 12 == std::abs(prev) % 12 && dirA == dirB && dirA != 0)
                v.push_back({i, "parallel-perfect"});
        }
    }
    if (opt.strict) {
        if (!isPerfect(cp.front() - cf.front())) v.push_back({0, "perfect-start"});
        if (!isPerfect(cp.back() - cf.back())) v.push_back({cp.size() - 1, "perfect-end"});
    }
    return v;
}

namespace {

// MG-1541: distinct rejections (position, pitch, previous, rule), at most 256 kept, all counted. Records only; it draws
// nothing, so the search below takes the same random draws with and without a trace.
struct RejectSink {
    CounterpointTrace* trace = nullptr;
    std::set<std::tuple<std::size_t, int, int, std::string>> seen;
    void add(std::size_t i, int pitch, int previous, const std::string& rule) {
        if (!trace || !seen.insert({i, pitch, previous, rule}).second) return;
        ++trace->totalRejected;
        if (trace->rejected.size() < kCounterpointTraceLimit) trace->rejected.push_back({i, pitch, previous, rule});
    }
};

// The MG-029 search; `trace` may be null (generateFirstSpecies).
Result<std::vector<int>> firstSpeciesSearch(const std::vector<int>& cf, const KeySignature& key, const CounterpointOptions& opt, RandomStream& rng,
                                            CounterpointTrace* trace) {
    RejectSink sink{trace, {}};
    using R = Result<std::vector<int>>;
    if (cf.empty()) return R::fail("counterpoint.empty", "empty cantus firmus");
    auto scaleR = findScale(key.scale);
    Scale scale = scaleR ? scaleR.value() : findScale("major").value();
    std::vector<int> out(cf.size());
    long budget = 200000;
    std::function<bool(std::size_t)> rec = [&](std::size_t i) -> bool {
        if (i == cf.size()) return true;
        if (--budget < 0) return false;
        std::vector<int> cands;
        std::vector<double> weights;
        for (int p = std::max(opt.lowLimit, cf[i]); p <= std::min(opt.highLimit, cf[i] + 19); ++p) {
            int iv = p - cf[i];
            const int previous = i ? out[i - 1] : -1;
            if (!inScale(p, key.tonic, scale) || !isConsonant(iv)) {
                sink.add(i, p, previous, !inScale(p, key.tonic, scale) ? "out-of-scale" : "dissonance");
                continue;
            }
            bool edge = i == 0 || i + 1 == cf.size();
            if (opt.strict && edge && !isPerfect(iv)) {
                sink.add(i, p, previous, i == 0 ? "perfect-start" : "perfect-end");
                continue;
            }
            if (i) {
                if (std::abs(p - out[i - 1]) > 12) {
                    sink.add(i, p, previous, "leap");
                    continue;
                }
                std::vector<int> a = {cf[i - 1], cf[i]}, b = {out[i - 1], p};
                CounterpointOptions o = opt;
                auto viol = checkFirstSpecies(a, b, CounterpointOptions{opt.strict, opt.above, opt.lowLimit, opt.highLimit});
                bool bad = std::any_of(viol.begin(), viol.end(), [](const CounterpointViolation& x) { return x.index == 1 && x.rule != "perfect-start" && x.rule != "perfect-end"; });
                if (bad) {
                    if (trace) {
                        auto first = std::find_if(viol.begin(), viol.end(), [](const CounterpointViolation& x) {
                            return x.index == 1 && x.rule != "perfect-start" && x.rule != "perfect-end";
                        });
                        sink.add(i, p, previous, first->rule);
                    }
                    continue;
                }
                (void)o;
            }
            int motion = i ? std::abs(p - out[i - 1]) : 0;
            double w = 1.0 / (1.0 + motion);
            if (i && ((p - out[i - 1]) * (cf[i] - cf[i - 1]) < 0)) w *= 2.0;  // prefer contrary motion
            if (!isPerfect(iv)) w *= 1.5;                                      // prefer imperfect consonances mid-phrase
            cands.push_back(p);
            weights.push_back(w);
        }
        while (!cands.empty()) {
            int k = rng.weighted(weights);
            if (k < 0) break;
            out[i] = cands[static_cast<std::size_t>(k)];
            if (rec(i + 1)) return true;
            sink.add(i, out[i], i ? out[i - 1] : -1, "dead-end");
            weights[static_cast<std::size_t>(k)] = 0.0;
        }
        return false;
    };
    if (!rec(0)) return R::fail("counterpoint.infeasible", "no first-species counterpoint satisfies the rules for this cantus");
    return out;
}

}  // namespace

Result<std::vector<int>> generateFirstSpecies(const std::vector<int>& cf, const KeySignature& key, const CounterpointOptions& opt, RandomStream& rng) {
    return firstSpeciesSearch(cf, key, opt, rng, nullptr);
}

Result<CounterpointTrace> generateFirstSpeciesTraced(const std::vector<int>& cf, const KeySignature& key, const CounterpointOptions& opt,
                                                     RandomStream& rng) {
    CounterpointTrace t;
    auto line = firstSpeciesSearch(cf, key, opt, rng, &t);
    if (!line) return line.error();
    t.chosen = std::move(line).value();
    return t;
}

CounterpointRuleReport counterpointRules(const std::vector<int>& cf, const std::vector<int>& cp, const KeySignature& key,
                                         const CounterpointOptions& opt) {
    CounterpointRuleReport r;
    const std::vector<std::string> hardRules{"out-of-scale", "dissonance", "voice-crossing", "range", "leap",
                                             "parallel-perfect", "perfect-start", "perfect-end", "length"};
    std::map<std::string, int> count;
    for (const auto& v : checkFirstSpecies(cf, cp, opt)) ++count[v.rule];
    auto scaleR = findScale(key.scale);
    const Scale scale = scaleR ? scaleR.value() : findScale("major").value();
    for (int p : cp)
        if (!inScale(p, key.tonic, scale)) ++count["out-of-scale"];
    for (const auto& h : hardRules) {
        r.hard.push_back({h, count[h]});
        if (count[h] > 0) r.hardOk = false;
    }
    int big = 0, repeated = 0, parallel = 0;
    int run = 0;
    for (std::size_t i = 1; i < cp.size(); ++i) {
        const int leap = std::abs(cp[i] - cp[i - 1]);
        if (leap > 5 && leap <= 12) ++big;
        if (i >= 2 && cp[i] == cp[i - 1] && cp[i - 1] == cp[i - 2]) ++repeated;
        if (i < cf.size()) {
            const int a = std::abs(cp[i - 1] - cf[i - 1]) % 12, b = std::abs(cp[i] - cf[i]) % 12;
            const bool imperfect = (a == 3 || a == 4 || a == 8 || a == 9) && (b == 3 || b == 4 || b == 8 || b == 9);
            const int da = (cp[i] > cp[i - 1]) - (cp[i] < cp[i - 1]), db = (cf[i] > cf[i - 1]) - (cf[i] < cf[i - 1]);
            run = imperfect && da == db && da != 0 ? run + 1 : 0;
            if (run == 3) ++parallel;  // a fourth consecutive parallel imperfect interval
        }
    }
    r.soft = {{"big-leap", big}, {"repeated-note", repeated}, {"parallel-imperfect-run", parallel}};
    r.softViolations = big + repeated + parallel;
    return r;
}

std::vector<std::string> counterpointTraceLines(const CounterpointTrace& t) {
    std::vector<std::string> lines;
    std::string chosen = "chosen:";
    for (int p : t.chosen) chosen += " " + std::to_string(p);
    lines.push_back(chosen);
    lines.push_back("rejected: " + std::to_string(t.totalRejected) + " (showing " + std::to_string(t.rejected.size()) + ")");
    for (const auto& r : t.rejected)
        lines.push_back("position " + std::to_string(r.index) + ": pitch " + std::to_string(r.pitch) + " after " +
                        (r.previous < 0 ? std::string("-") : std::to_string(r.previous)) + ": " + r.rule);
    return lines;
}

// ---------------- MG-030 ----------------
const std::vector<InstrumentProfile>& instruments() {
    using A = Articulation;
    const std::vector<A> all = {A::Normal, A::Staccato, A::Legato, A::Accent, A::Tenuto, A::Marcato};
    const std::vector<A> sustained = {A::Normal, A::Legato, A::Accent, A::Tenuto};
    static const std::vector<InstrumentProfile> list = {
        {"acoustic_piano", TrackRole::Piano, 0, 21, 108, 0, 10, all},
        {"electric_piano", TrackRole::Piano, 4, 28, 103, 0, 10, all},
        {"synth_lead", TrackRole::Lead, 81, 36, 96, 0, 2, all},
        {"square_lead", TrackRole::Lead, 80, 36, 96, 0, 1, all},
        {"synth_pad", TrackRole::Pad, 89, 36, 96, 0, 8, sustained},
        {"strings", TrackRole::Strings, 48, 28, 103, 0, 8, all},
        {"violin", TrackRole::Strings, 40, 55, 103, 0, 2, all},
        {"cello", TrackRole::Strings, 42, 36, 76, 0, 2, all},
        {"synth_bass", TrackRole::Bass, 38, 28, 67, 0, 1, all},
        {"electric_bass", TrackRole::Bass, 33, 28, 67, 0, 1, all},
        {"arp_synth", TrackRole::Arpeggio, 81, 48, 96, 0, 1, {A::Normal, A::Staccato, A::Accent}},
        {"nylon_guitar", TrackRole::Guitar, 24, 40, 83, 0, 6, all},
        {"clean_guitar", TrackRole::Guitar, 27, 40, 86, 0, 6, all},
        {"flute", TrackRole::Winds, 73, 60, 96, 0, 1, all},
        {"clarinet", TrackRole::Winds, 71, 50, 91, 2, 1, all},
        {"trumpet", TrackRole::Brass, 56, 54, 82, 2, 1, all},
        {"french_horn", TrackRole::Brass, 60, 34, 77, 7, 1, sustained},
        {"brass_section", TrackRole::Brass, 61, 34, 84, 0, 6, all},
        {"drum_kit", TrackRole::Drums, 0, 27, 87, 0, 8, {A::Normal, A::Accent}},
        {"choir", TrackRole::Other, 52, 48, 81, 0, 8, sustained},
    };
    return list;
}

// MG-3712: the other General MIDI guitar (0-based 24..31) and bass (32..39) programs, for range checks and lookups only:
// they are not offered by generation, mutations or the editor (instruments() is unchanged). Ranges from standard tunings
// and fret counts, cited in specs/3712-mg-3712-catalogue-bass-guitar-ranges/research.md; none is tuned to any song.
const std::vector<InstrumentProfile>& gmRangeInstruments() {
    using A = Articulation;
    const std::vector<A> all = {A::Normal, A::Staccato, A::Legato, A::Accent, A::Tenuto, A::Marcato};
    static const std::vector<InstrumentProfile> list = {
        {"steel_guitar", TrackRole::Guitar, 25, 40, 84, 0, 6, all},       // E2..C6, 20 frets
        {"jazz_guitar", TrackRole::Guitar, 26, 40, 86, 0, 6, all},        // E2..D6, 22 frets
        {"muted_guitar", TrackRole::Guitar, 28, 40, 88, 0, 6, all},       // E2..E6, 24 frets
        {"overdriven_guitar", TrackRole::Guitar, 29, 40, 88, 0, 6, all},  // E2..E6, 24 frets
        {"distortion_guitar", TrackRole::Guitar, 30, 40, 88, 0, 6, all},  // E2..E6, 24 frets
        {"guitar_harmonics", TrackRole::Guitar, 31, 40, 88, 0, 6, all},   // E2..E6, 24 frets
        {"acoustic_bass", TrackRole::Bass, 32, 28, 67, 0, 1, all},        // E1..G4, double bass
        {"picked_bass", TrackRole::Bass, 34, 23, 67, 0, 1, all},          // B0..G4, 5-string, 24 frets
        {"fretless_bass", TrackRole::Bass, 35, 28, 67, 0, 1, all},        // E1..G4, 4-string
        {"slap_bass_1", TrackRole::Bass, 36, 28, 67, 0, 1, all},          // E1..G4, 4-string
        {"slap_bass_2", TrackRole::Bass, 37, 28, 67, 0, 1, all},          // E1..G4, 4-string
        {"synth_bass_2", TrackRole::Bass, 39, 28, 67, 0, 1, all},         // E1..G4, as synth_bass
    };
    return list;
}

Result<InstrumentProfile> findInstrument(const std::string& name) {
    for (const auto& i : instruments())
        if (i.name == name) return i;
    for (const auto& i : gmRangeInstruments())  // MG-3712
        if (i.name == name) return i;
    if (const LowTuning* t = tuningOfInstrument(name)) return t->bass.name == name ? t->bass : t->guitar;  // MG-3538
    return Result<InstrumentProfile>::fail("theory.unknown_instrument", "unknown instrument '" + name + "'");
}

const InstrumentProfile& defaultInstrumentFor(TrackRole r) {
    static const std::map<TrackRole, std::string> m = {
        {TrackRole::Drums, "drum_kit"}, {TrackRole::Percussion, "drum_kit"}, {TrackRole::Bass, "synth_bass"}, {TrackRole::Piano, "acoustic_piano"},
        {TrackRole::Lead, "synth_lead"}, {TrackRole::Pad, "synth_pad"}, {TrackRole::Strings, "strings"}, {TrackRole::Arpeggio, "arp_synth"},
        {TrackRole::Guitar, "nylon_guitar"}, {TrackRole::Winds, "flute"}, {TrackRole::Brass, "brass_section"}, {TrackRole::Chords, "electric_piano"},
        {TrackRole::Other, "choir"}};
    const std::string& name = m.at(r);
    for (const auto& i : instruments())
        if (i.name == name) return i;
    return instruments().front();
}

ResolvedInstrument instrumentForTrack(TrackRole role, int program) {
    for (const auto& i : instruments())
        if (i.role == role && i.program == program) return {&i, RangeSource::Program};
    for (const auto& i : gmRangeInstruments())  // MG-3712
        if (i.role == role && i.program == program) return {&i, RangeSource::Program};
    return {&defaultInstrumentFor(role), RangeSource::RoleDefault};
}

const InstrumentProfile* catalogueInstrumentForProgram(int program) {  // MG-4139
    for (const auto* list : {&instruments(), &gmRangeInstruments()})
        for (const auto& i : *list)
            if (i.program == program && i.role != TrackRole::Drums && i.role != TrackRole::Percussion) return &i;
    return nullptr;
}

std::string midiPitchName(int pitch) { return spellPitchClass(((pitch % 12) + 12) % 12, false) + std::to_string(pitch / 12 - 1); }

std::vector<InstrumentIssue> checkInstrument(const Track& t, const InstrumentProfile& p) {
    std::vector<InstrumentIssue> out;
    for (const auto& n : t.notes) {
        if (n.pitch < p.low || n.pitch > p.high) out.push_back({n.id, "range"});
        if (std::find(p.articulations.begin(), p.articulations.end(), n.articulation) == p.articulations.end()) out.push_back({n.id, "articulation"});
    }
    // polyphony sweep: count simultaneously sounding notes at each onset
    std::vector<const Note*> sorted;
    for (const auto& n : t.notes) sorted.push_back(&n);
    std::stable_sort(sorted.begin(), sorted.end(), [](const Note* a, const Note* b) { return a->start < b->start; });
    for (std::size_t i = 0; i < sorted.size(); ++i) {
        int sounding = 0;
        for (std::size_t j = 0; j <= i; ++j)
            if (sorted[j]->start <= sorted[i]->start && sorted[j]->end() > sorted[i]->start) ++sounding;
        if (sounding > p.maxPolyphony) out.push_back({sorted[i]->id, "polyphony"});
    }
    return out;
}

int fitToRange(Track& t, const InstrumentProfile& p) {
    int changed = 0;
    if (p.high - p.low < 11) return 0;
    for (auto& n : t.notes) {
        if (n.locked || (n.pitch >= p.low && n.pitch <= p.high)) continue;
        int x = n.pitch;
        while (x < p.low) x += 12;
        while (x > p.high) x -= 12;
        n.pitch = x;
        ++changed;
    }
    return changed;
}

}  // namespace mg::theory
