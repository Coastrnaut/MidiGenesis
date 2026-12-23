// MG-742 (R6-216) located voice-leading checkers: definitions reading, adapters and JSON form. Written from the frozen
// theory definitions (docs/lab/engineering/rounds/round6/contracts/theory-definitions.md, sections 2-10 and 15), the
// MG-728 contract contracts/reference-cli.md and the product reading decisions of the MG-742 plan only (independence
// rule B5). The metric reading lives in src/analysis/metric_voice_findings.cpp.
#include "midigenesis/theory/checkers.h"

#include <algorithm>
#include <cstdlib>
#include <set>
#include <tuple>

#include "midigenesis/theory/low_tuning.h"
#include "midigenesis/theory/preprocess_v2.h"
#include "midigenesis/theory/theory.h"

namespace mg::theory {
namespace {

constexpr Tick kBeat = 480;   // definitions section 2 (4/4, PPQ 480)
constexpr Tick kGrid = 40;    // FR-016: common grid of sixteenths and triplet eighths at PPQ 480
constexpr Tick kMinGap = 120;  // FR-016: a shorter rest inside a voice is an articulation gap

const std::vector<std::string> kRules = {"vl.parallel_fifths", "vl.parallel_octaves_unisons", "vl.hidden_outer",
                                         "vl.voice_crossing",  "vl.spacing_upper",            "vl.range",
                                         "vl.unresolved_leading_tone", "vl.unresolved_seventh"};
// MG-877 (V11): version 2 adds one located rule after the eight version 1 rules.
const std::vector<std::string> kRulesV2 = {"vl.parallel_fifths", "vl.parallel_octaves_unisons", "vl.hidden_outer",
                                           "vl.voice_crossing",  "vl.spacing_upper",            "vl.range",
                                           "vl.unresolved_leading_tone", "vl.unresolved_seventh", "vl.dim_to_perfect_fifth"};

const std::set<std::string> kMajorVocab = {"I", "ii", "iii", "IV", "V", "vi", "viio", "V7", "ii7", "viio7", "viih7"};
const std::set<std::string> kMinorVocab = {"i", "iio", "III", "iv", "V", "VI", "viio", "V7", "iih7", "viio7"};
const std::set<std::string> kDominant = {"V", "V7", "viio", "viio7", "viih7"};

int pcOf(int p) { return ((p % 12) + 12) % 12; }

// ---------------- voice helpers ----------------

const VoiceNote* soundingAt(const PassageVoice& v, Tick t) {
    for (const auto& n : v.notes) {
        if (n.onset > t) break;
        if (t < n.end()) return &n;
    }
    return nullptr;
}

// True when the voice sounds at every tick of [a, b) (a < b).
bool soundsThroughout(const PassageVoice& v, Tick a, Tick b) {
    if (a >= b) return true;
    Tick t = a;
    for (const auto& n : v.notes) {
        if (n.end() <= t) continue;
        if (n.onset > t) return false;
        t = n.end();
        if (t >= b) return true;
    }
    return false;
}

// Pair onsets E(i, j): sorted onsets of either voice at which both sound.
std::vector<Tick> pairOnsets(const PassageVoice& a, const PassageVoice& b) {
    std::set<Tick> on;
    for (const auto& n : a.notes) on.insert(n.onset);
    for (const auto& n : b.notes) on.insert(n.onset);
    std::vector<Tick> out;
    for (Tick t : on)
        if (soundingAt(a, t) && soundingAt(b, t)) out.push_back(t);
    return out;
}

struct Located {
    int bar;
    double beat;
};

Located locate(const VoicedPassage& p, Tick t) {
    if (p.timeMap) {
        const auto bp = p.timeMap->tickToBar(t);
        const Tick perBeat = p.timeMap->ticksPerBeat(bp.bar);
        return {bp.bar + 1, 1.0 + double(bp.tickInBar) / double(perBeat > 0 ? perBeat : kBeat)};
    }
    return {int(t / (4 * kBeat)) + 1, 1.0 + double(t % (4 * kBeat)) / double(kBeat)};
}

Json pitchesJson(std::initializer_list<int> ps) {
    JsonArray a;
    for (int x : ps) a.push_back(Json(x));
    return Json(std::move(a));
}

Json keyJson(const PassageKey& k) {
    JsonObject o;
    o["mode"] = k.minor ? "minor" : "major";
    o["tonic_pc"] = k.tonic;
    return Json(std::move(o));
}

struct Ctx {
    const VoicedPassage& p;
    std::vector<Finding> findings;
    std::vector<NotApplicable> na;
    std::set<std::string> rules;
    bool pop = false;
    // MG-877 version 2 state: per voice of `p` the index of its source voice before sep/1 and whether it is a
    // separated line; pre1 = pre/1 was applied.
    int version = 1;
    std::vector<int> base;
    std::vector<bool> separated;
    bool pre1 = false;

    bool on(const std::string& r) const { return rules.count(r) > 0; }

    void add(const std::string& rule, std::optional<std::string> subtype, std::vector<int> voiceIdx, Tick tick,
             const std::string& severity, JsonObject ev) {
        if (version == 2) return addV2(rule, std::move(subtype), std::move(voiceIdx), tick, severity, std::move(ev));
        Finding f;
        f.ruleId = rule;
        f.subtype = std::move(subtype);
        for (int i : voiceIdx) {
            f.tracks.push_back(p.voices[static_cast<std::size_t>(i)].track);
            f.voices.push_back(p.voices[static_cast<std::size_t>(i)].name);
        }
        f.tick = tick;
        const auto loc = locate(p, tick);
        f.bar = loc.bar;
        f.beat = loc.beat;
        f.severity = severity;
        const bool convention = pop && (rule == "vl.spacing_upper" || rule == "vl.voice_crossing" || rule == "vl.unresolved_leading_tone");
        ev["reading"] = "definitions";
        ev["preprocess"] = "none";
        ev["scope"] = convention ? "convention" : "sourced";
        ev["kind"] = convention ? "observation" : "verdict";
        f.evidence = Json(std::move(ev));
        findings.push_back(std::move(f));
    }

    // Version 2 (V7): pop scope by source voice (melody = source voice 0, C1 = source voice 1), sep/1 mark, pre/1 record.
    void addV2(const std::string& rule, std::optional<std::string> subtype, std::vector<int> voiceIdx, Tick tick,
               std::string severity, JsonObject ev) {
        Finding f;
        f.ruleId = rule;
        f.subtype = std::move(subtype);
        f.definitionsVersion = 2;
        std::vector<int> src;
        bool onLine = false;
        for (int i : voiceIdx) {
            const auto k = static_cast<std::size_t>(i);
            f.tracks.push_back(p.voices[k].track);
            f.voices.push_back(p.voices[k].name);
            src.push_back(base[k]);
            onLine = onLine || separated[k];
        }
        f.tick = tick;
        const auto loc = locate(p, tick);
        f.bar = loc.bar;
        f.beat = loc.beat;
        bool info = false;
        if (pop) {
            if ((rule == "vl.spacing_upper" || rule == "vl.voice_crossing") && src == std::vector<int>{0, 1}) info = true;
            if (rule == "vl.unresolved_leading_tone" && src == std::vector<int>{0}) info = true;
        }
        f.severity = info ? "info" : severity;
        ev["reading"] = "definitions";
        ev["preprocess"] = pre1 ? kPreprocessingPre1 : "none";
        ev["scope"] = info ? "convention" : "sourced";
        ev["kind"] = info ? "observation" : "verdict";
        if (onLine) ev["separation"] = kSeparationSep1;
        f.evidence = Json(std::move(ev));
        findings.push_back(std::move(f));
    }
};

// ---------------- input scope (FR-016) ----------------

std::string outOfScopeCause(const VoicedPassage& p, bool gridChecks = true) {
    for (const auto& m : p.meter)
        if (m.numerator != 4 || m.denominator != 4) return "meter";
    if (p.ppq != 480) return "ppq";
    if (!gridChecks) return {};  // MG-877 (V13): pre/1 replaces the grid and short-gap causes
    for (const auto& v : p.voices)
        for (const auto& n : v.notes)
            if (n.onset % kGrid != 0 || n.end() % kGrid != 0) return "off_grid";
    for (const auto& v : p.voices)
        for (std::size_t i = 1; i < v.notes.size(); ++i) {
            const Tick gap = v.notes[i].onset - v.notes[i - 1].end();
            if (gap > 0 && gap < kMinGap) return "short_gap";
        }
    return {};
}

// ---------------- pair rules (sections 3-7) ----------------

void pairTransitions(Ctx& x, int i, int j, bool outer) {
    const auto& U = x.p.voices[static_cast<std::size_t>(i)];
    const auto& L = x.p.voices[static_cast<std::size_t>(j)];
    const auto E = pairOnsets(U, L);
    for (std::size_t k = 1; k < E.size(); ++k) {
        const Tick t1 = E[k - 1], t2 = E[k];
        if (!soundsThroughout(U, t1, t2) || !soundsThroughout(L, t1, t2)) continue;  // D5
        const int u1 = soundingAt(U, t1)->pitch, l1 = soundingAt(L, t1)->pitch;
        const int u2 = soundingAt(U, t2)->pitch, l2 = soundingAt(L, t2)->pitch;
        const int du = u2 - u1, dl = l2 - l1;
        const int h1 = std::abs(u1 - l1), h2 = std::abs(u2 - l2);
        const int c1 = h1 % 12, c2 = h2 % 12;
        // Parallel perfect intervals: the first-species parallel test, filtered by rule (plan).
        if (x.on("vl.parallel_fifths") || x.on("vl.parallel_octaves_unisons")) {
            const auto viol = checkFirstSpecies({l1, l2}, {u1, u2}, CounterpointOptions{true, 0, 0, 127});
            const bool parallel = std::any_of(viol.begin(), viol.end(), [](const CounterpointViolation& v) {
                return v.index == 1 && v.rule == "parallel-perfect";
            });
            const bool octaveShift = du % 12 == 0 && dl % 12 == 0;
            if (parallel && !octaveShift) {
                const std::string rule = c2 == 7 ? "vl.parallel_fifths" : "vl.parallel_octaves_unisons";
                if (x.on(rule)) {
                    JsonObject ev;
                    ev["from"] = Json(JsonObject{{"pitches", pitchesJson({u1, l1})}, {"tick", Json(t1)}});
                    ev["to"] = Json(JsonObject{{"pitches", pitchesJson({u2, l2})}, {"tick", Json(t2)}});
                    ev["intervals_semitones"] = pitchesJson({h1, h2});
                    ev["motion"] = "parallel";
                    x.add(rule, std::nullopt, {i, j}, t2, "warning", std::move(ev));
                }
            }
        }
        // MG-877 (V11): diminished to perfect fifth in similar motion, every pair (version 2 only).
        if (x.version == 2 && x.on("vl.dim_to_perfect_fifth")) {
            const bool similar = du != 0 && dl != 0 && (du > 0) == (dl > 0) && c1 != c2;
            if (similar && c1 == 6 && c2 == 7) {
                JsonObject ev;
                ev["from"] = Json(JsonObject{{"pitches", pitchesJson({u1, l1})}, {"tick", Json(t1)}});
                ev["to"] = Json(JsonObject{{"pitches", pitchesJson({u2, l2})}, {"tick", Json(t2)}});
                ev["intervals_semitones"] = pitchesJson({h1, h2});
                ev["motion"] = "similar";
                x.add("vl.dim_to_perfect_fifth", std::nullopt, {i, j}, t2, "warning", std::move(ev));
            }
        }
        // Hidden fifths and octaves in the outer pair (section 5, D2).
        if (outer && x.on("vl.hidden_outer")) {
            const bool similar = du != 0 && dl != 0 && (du > 0) == (dl > 0);
            const bool step = std::abs(du) <= 2 || std::abs(dl) <= 2;
            if (similar && (c2 == 0 || c2 == 7) && c1 != c2 && !step) {
                JsonObject ev;
                ev["from"] = Json(JsonObject{{"pitches", pitchesJson({u1, l1})}, {"tick", Json(t1)}});
                ev["to"] = Json(JsonObject{{"pitches", pitchesJson({u2, l2})}, {"tick", Json(t2)}});
                ev["intervals_semitones"] = pitchesJson({h1, h2});
                ev["motion"] = "similar";
                ev["motions"] = pitchesJson({du, dl});
                x.add("vl.hidden_outer", std::string(c2 == 0 ? "octave" : "fifth"), {i, j}, t2, c2 == 0 ? "warning" : "info",
                      std::move(ev));
            }
        }
    }
}

// Runs of consecutive elements of E(i, j) where `pred(h)` holds; one finding per run of at least `minRun`.
template <class Pred>
void runs(Ctx& x, const std::string& rule, int i, int j, std::size_t minRun, Pred pred) {
    const auto& U = x.p.voices[static_cast<std::size_t>(i)];
    const auto& L = x.p.voices[static_cast<std::size_t>(j)];
    const auto E = pairOnsets(U, L);
    std::size_t k = 0;
    while (k < E.size()) {
        auto hAt = [&](Tick t) { return soundingAt(U, t)->pitch - soundingAt(L, t)->pitch; };
        if (!pred(hAt(E[k]))) { ++k; continue; }
        std::size_t e = k;
        while (e + 1 < E.size() && pred(hAt(E[e + 1]))) ++e;
        if (e - k + 1 >= minRun) {
            JsonObject ev;
            JsonArray run{Json(E[k]), Json(E[e])};
            ev["run"] = Json(std::move(run));
            ev["pitches_first"] = pitchesJson({soundingAt(U, E[k])->pitch, soundingAt(L, E[k])->pitch});
            ev["pitches_last"] = pitchesJson({soundingAt(U, E[e])->pitch, soundingAt(L, E[e])->pitch});
            if (rule == "vl.voice_crossing") ev["reading_d1"] = "onset_count";
            x.add(rule, std::nullopt, {i, j}, E[k], "warning", std::move(ev));
        }
        k = e + 1;
    }
}

// MG-877 (V6, amendment A1.1): ticks from `start` to the first later onset or note end of either voice at which the pair
// is not inverted or either voice is silent; 0 when the pair stays inverted to the end.
Tick persistence(const PassageVoice& U, const PassageVoice& L, Tick start) {
    std::set<Tick> times;
    for (const auto* v : {&U, &L})
        for (const auto& n : v->notes)
            for (Tick t : {n.onset, n.end()})
                if (t > start) times.insert(t);
    for (Tick t : times) {
        const auto* u = soundingAt(U, t);
        const auto* l = soundingAt(L, t);
        if (!u || !l || u->pitch >= l->pitch) return t - start;
    }
    return 0;
}

// Version 2 crossing: a maximal inverted run is a finding with two inverted onsets or one beat of persistence.
void crossingV2(Ctx& x, int i, int j) {
    const auto& U = x.p.voices[static_cast<std::size_t>(i)];
    const auto& L = x.p.voices[static_cast<std::size_t>(j)];
    const Tick beat = x.p.ppq > 0 ? x.p.ppq : kBeat;
    const auto E = pairOnsets(U, L);
    auto hAt = [&](Tick t) { return soundingAt(U, t)->pitch - soundingAt(L, t)->pitch; };
    std::size_t k = 0;
    while (k < E.size()) {
        if (hAt(E[k]) >= 0) { ++k; continue; }
        std::size_t e = k;
        while (e + 1 < E.size() && hAt(E[e + 1]) < 0) ++e;
        const Tick lasting = persistence(U, L, E[k]);
        if (e > k || lasting >= beat) {
            JsonObject ev;
            ev["run"] = Json(JsonArray{Json(E[k]), Json(E[e])});
            ev["pitches_first"] = pitchesJson({soundingAt(U, E[k])->pitch, soundingAt(L, E[k])->pitch});
            ev["pitches_last"] = pitchesJson({soundingAt(U, E[e])->pitch, soundingAt(L, E[e])->pitch});
            ev["reading_d1"] = "v6_onsets_or_beat";
            ev["persistence_ticks"] = Json(lasting);
            x.add("vl.voice_crossing", std::nullopt, {i, j}, E[k], "warning", std::move(ev));
        }
        k = e + 1;
    }
}

// ---------------- range (section 8) ----------------

void rangeRule(Ctx& x) {
    for (std::size_t vi = 0; vi < x.p.voices.size(); ++vi) {
        const auto& v = x.p.voices[vi];
        Track t;
        for (std::size_t k = 0; k < v.notes.size(); ++k) {
            Note n;
            n.id = static_cast<StableId>(k + 1);  // unique while checking
            n.start = v.notes[k].onset;
            n.duration = v.notes[k].duration;
            n.pitch = v.notes[k].pitch;
            t.notes.push_back(n);
        }
        InstrumentProfile prof{"voice", TrackRole::Other, 0, v.low, v.high, 0, 1,
                               {Articulation::Normal, Articulation::Staccato, Articulation::Legato, Articulation::Accent,
                                Articulation::Tenuto, Articulation::Marcato}};
        for (const auto& issue : checkInstrument(t, prof)) {
            if (issue.rule != "range") continue;
            const auto& n = v.notes[static_cast<std::size_t>(issue.noteId - 1)];
            JsonObject ev;
            ev["pitch"] = n.pitch;
            ev["low"] = v.low;
            ev["high"] = v.high;
            x.add("vl.range", std::string(n.pitch < v.low ? "below" : "above"), {static_cast<int>(vi)}, n.onset, "warning",
                  std::move(ev));
        }
    }
}

// ---------------- tendency tones (sections 9-10) ----------------

struct Span {
    Tick tick, end;
    bool known;
    std::string roman;
    int rootPc;
    std::vector<int> pcs;
    std::optional<int> seventh;
};

std::optional<PassageKey> keyAt(const VoicedPassage& p, Tick t) {
    std::optional<PassageKey> k;
    bool any = false;
    for (const auto& ka : p.keys)
        if (ka.tick <= t) { k = ka.key; any = true; }
    if (!any) return std::nullopt;
    return k;
}

// Merged spans with gaps as unknown spans (section 2).
std::vector<Span> mergedSpans(const VoicedPassage& p) {
    std::vector<Span> out;
    for (const auto& c : p.chords) {
        const auto key = keyAt(p, c.tick);
        bool known = !c.roman.empty();
        if (known && key) known = key->minor ? kMinorVocab.count(c.roman) > 0 : kMajorVocab.count(c.roman) > 0;
        if (!out.empty() && out.back().end < c.tick) out.push_back({out.back().end, c.tick, false, "", 0, {}, std::nullopt});
        std::vector<int> pcs = c.pcs;
        std::sort(pcs.begin(), pcs.end());
        if (!out.empty() && out.back().known && known && out.back().end == c.tick && out.back().roman == c.roman &&
            out.back().pcs == pcs) {
            out.back().end = c.end();
            continue;
        }
        out.push_back({c.tick, c.end(), known, c.roman, c.rootPc, pcs, c.seventhPc});
    }
    return out;
}

const VoiceNote* lastOnsetIn(const PassageVoice& v, Tick a, Tick b) {
    const VoiceNote* n = nullptr;
    for (const auto& x : v.notes)
        if (x.onset >= a && x.onset < b) n = &x;
    return n;
}

// Steps 2 and 3 of section 9: nullopt = the line ends (no finding); else the resolution pitch (or -1 for none).
std::optional<int> resolution(const PassageVoice& v, const VoiceNote& n, Tick tc) {
    const VoiceNote* r = nullptr;
    for (const auto& x : v.notes)
        if (x.onset >= tc && x.onset <= tc + kBeat && x.pitch != n.pitch) { r = &x; break; }
    if (r) {
        if (!soundsThroughout(v, tc, r->onset)) return std::nullopt;
        return r->pitch;
    }
    if (!soundsThroughout(v, tc, tc + kBeat + 1)) return std::nullopt;  // closed window [tc, tc + 480]
    return -1;
}

// MG-877 V5 and V8 item 2: the voice's note sounding at tc - 1 when it has the tendency pitch class (whatever its
// onset); else the voice's last note of that class with onset in [ta, tc) (left inside the ending span); none when the
// voice rests at tc - 1.
const VoiceNote* tendencyNoteV2(const PassageVoice& v, Tick ta, Tick tc, int pc) {
    const VoiceNote* held = soundingAt(v, tc - 1);
    if (!held) return nullptr;
    if (pcOf(held->pitch) == pc) return held;
    const VoiceNote* left = nullptr;
    for (const auto& x : v.notes)
        if (x.onset >= ta && x.onset < tc && pcOf(x.pitch) == pc) left = &x;
    return left;
}

bool chordToneAt(const std::vector<Span>& spans, const VoiceNote& n) {
    for (const auto& s : spans)
        if (s.tick <= n.onset && n.onset < s.end && std::find(s.pcs.begin(), s.pcs.end(), pcOf(n.pitch)) != s.pcs.end())
            return true;
    return false;
}

struct ResolutionV2 {
    bool resolved = false;
    int pitch = -1;  // the reported resolution pitch, -1 = none
};

// MG-877 V8 item 1: resolved when the line ends (TD 9 step 2), or the voice reaches a target pitch by an onset in
// [tc, tc + 480] with at most one note between n and it, that note a non-chord tone. Notes between are the voice's
// notes after n's onset whose pitch differs from n's (a re-strike of n's pitch is not a note between).
ResolutionV2 resolutionV2(const PassageVoice& v, const VoiceNote& n, Tick tc, const std::set<int>& targets,
                          const std::vector<Span>& spans) {
    const auto r = resolution(v, n, tc);
    if (!r) return {true, -1};
    std::vector<const VoiceNote*> between;
    for (const auto& m : v.notes) {
        if (m.onset <= n.onset || m.pitch == n.pitch) continue;
        if (m.onset > tc + kBeat || between.size() > 1) break;
        if (m.onset >= tc && targets.count(m.pitch)) {
            const bool ok = between.size() <= 1 &&
                            std::none_of(between.begin(), between.end(), [&](const VoiceNote* b) { return chordToneAt(spans, *b); });
            return {ok, m.pitch};
        }
        between.push_back(&m);
    }
    return {false, *r};
}

int bassPcAt(const VoicedPassage& p, Tick t) {
    if (p.voices.empty()) return -1;
    const auto* n = soundingAt(p.voices.back(), t);
    return n ? pcOf(n->pitch) : -1;
}

void tendencyRules(Ctx& x) {
    const bool lt = x.on("vl.unresolved_leading_tone"), sev = x.on("vl.unresolved_seventh");
    if (!lt && !sev) return;
    auto ruleNa = [&](const std::string& reason) {
        if (lt) x.na.push_back({"vl.unresolved_leading_tone", std::nullopt, reason, {}});
        if (sev) x.na.push_back({"vl.unresolved_seventh", std::nullopt, reason, {}});
    };
    if (x.p.chords.empty()) return ruleNa("no_chord_map");
    bool anyKey = false;
    for (const auto& k : x.p.keys) anyKey |= k.key.has_value();
    if (!anyKey) return ruleNa("no_key");
    const auto spans = mergedSpans(x.p);
    const int last = static_cast<int>(x.p.voices.size()) - 1;
    for (std::size_t s = 1; s < spans.size(); ++s) {
        const Span& A = spans[s - 1];
        const Span& B = spans[s];
        const Tick tc = B.tick;
        if (A.end != tc) continue;
        auto locNa = [&](const std::string& reason) {
            if (lt) x.na.push_back({"vl.unresolved_leading_tone", tc, reason, {}});
            if (sev) x.na.push_back({"vl.unresolved_seventh", tc, reason, {}});
        };
        if (!A.known || !B.known) { locNa("unknown_chord"); continue; }
        const auto kA = keyAt(x.p, A.tick), kB = keyAt(x.p, tc);
        if (!(kA == kB)) { locNa("key_change"); continue; }
        if (!kB) { locNa("no_key"); continue; }
        const PassageKey key = *kB;
        auto inB = [&](int pc) { return std::find(B.pcs.begin(), B.pcs.end(), pcOf(pc)) != B.pcs.end(); };
        const bool intoTonic = B.roman == (key.minor ? "i" : "I");
        // Leading tone at a change of function.
        if (lt && kDominant.count(A.roman) && !kDominant.count(B.roman)) {
            const int ltPc = pcOf(key.tonic + 11);
            for (int vi = 0; vi <= last && x.version == 2; ++vi) {
                const auto& v = x.p.voices[static_cast<std::size_t>(vi)];
                const VoiceNote* n = tendencyNoteV2(v, A.tick, tc, ltPc);
                if (!n) continue;
                std::set<int> targets{n->pitch + 1};
                if (vi != 0 && vi != last && intoTonic) targets.insert(n->pitch - 4);  // inner-voice exception
                const auto r = resolutionV2(v, *n, tc, targets, spans);
                if (r.resolved) continue;
                JsonObject ev;
                ev["key"] = keyJson(key);
                ev["pitch"] = n->pitch;
                ev["resolution"] = r.pitch < 0 ? Json(nullptr) : Json(r.pitch);
                ev["chords"] = Json(JsonArray{Json(A.roman), Json(B.roman)});
                ev["possible_appoggiatura"] = r.pitch >= 0 && !inB(r.pitch);
                x.add("vl.unresolved_leading_tone", std::nullopt, {vi}, n->onset, "warning", std::move(ev));
            }
            for (int vi = 0; vi <= last && x.version == 1; ++vi) {
                const auto& v = x.p.voices[static_cast<std::size_t>(vi)];
                const VoiceNote* n = lastOnsetIn(v, A.tick, tc);
                if (!n || pcOf(n->pitch) != ltPc) continue;
                const auto r = resolution(v, *n, tc);
                if (!r) continue;
                if (*r == n->pitch + 1) continue;
                if (vi != 0 && vi != last && intoTonic && *r == n->pitch - 4) continue;  // inner-voice exception
                JsonObject ev;
                ev["key"] = keyJson(key);
                ev["pitch"] = n->pitch;
                ev["resolution"] = *r < 0 ? Json(nullptr) : Json(*r);
                ev["chords"] = Json(JsonArray{Json(A.roman), Json(B.roman)});
                ev["possible_appoggiatura"] = *r >= 0 && !inB(*r);
                x.add("vl.unresolved_leading_tone", std::nullopt, {vi}, n->onset, "warning", std::move(ev));
            }
        }
        // Chordal seventh when the next chord does not contain it.
        if (sev && A.seventh && !inB(*A.seventh)) {
            const int s7 = pcOf(*A.seventh);
            const bool rising43 = A.roman == "V7" && bassPcAt(x.p, A.tick) == pcOf(key.tonic + 2) && intoTonic &&
                                  bassPcAt(x.p, tc) == pcOf(key.tonic + (key.minor ? 3 : 4));
            for (int vi = 0; vi <= last && x.version == 2; ++vi) {
                const auto& v = x.p.voices[static_cast<std::size_t>(vi)];
                const VoiceNote* n = tendencyNoteV2(v, A.tick, tc, s7);
                if (!n) continue;
                std::set<int> targets{n->pitch - 1, n->pitch - 2};
                if (rising43)
                    for (int q : {n->pitch + 1, n->pitch + 2})
                        if (pcOf(q) == pcOf(key.tonic + 7)) targets.insert(q);
                const auto r = resolutionV2(v, *n, tc, targets, spans);
                if (r.resolved) continue;
                JsonObject ev;
                ev["key"] = keyJson(key);
                ev["pitch"] = n->pitch;
                ev["resolution"] = r.pitch < 0 ? Json(nullptr) : Json(r.pitch);
                ev["chords"] = Json(JsonArray{Json(A.roman), Json(B.roman)});
                ev["possible_appoggiatura"] = r.pitch >= 0 && !inB(r.pitch);
                x.add("vl.unresolved_seventh", std::nullopt, {vi}, n->onset, "warning", std::move(ev));
            }
            for (int vi = 0; vi <= last && x.version == 1; ++vi) {
                const auto& v = x.p.voices[static_cast<std::size_t>(vi)];
                const VoiceNote* n = lastOnsetIn(v, A.tick, tc);
                if (!n || pcOf(n->pitch) != s7) continue;
                const auto r = resolution(v, *n, tc);
                if (!r) continue;
                if (*r >= 0 && (*r == n->pitch - 1 || *r == n->pitch - 2)) continue;
                if (rising43 && *r >= 0 && (*r - n->pitch == 1 || *r - n->pitch == 2) && pcOf(*r) == pcOf(key.tonic + 7)) continue;
                JsonObject ev;
                ev["key"] = keyJson(key);
                ev["pitch"] = n->pitch;
                ev["resolution"] = *r < 0 ? Json(nullptr) : Json(*r);
                ev["chords"] = Json(JsonArray{Json(A.roman), Json(B.roman)});
                ev["possible_appoggiatura"] = *r >= 0 && !inB(*r);
                x.add("vl.unresolved_seventh", std::nullopt, {vi}, n->onset, "warning", std::move(ev));
            }
        }
    }
}

// ---------------- adapters ----------------

Result<VoicedPassage> invalid(const std::string& field) {
    return Result<VoicedPassage>::fail("theory.notes_invalid", "invalid or missing field: " + field);
}

bool isInt(const Json& j) { return j.isInt(); }

// Quality table (plan): pitch classes relative to the root -> quality.
std::string qualityOf(const std::vector<int>& rel) {
    static const std::map<std::vector<int>, std::string> q = {
        {{0, 4, 7}, "maj"}, {{0, 3, 7}, "min"}, {{0, 3, 6}, "dim"}, {{0, 4, 7, 10}, "dom7"},
        {{0, 3, 7, 10}, "min7"}, {{0, 3, 6, 9}, "dim7"}, {{0, 3, 6, 10}, "hdim7"}};
    auto it = q.find(rel);
    return it == q.end() ? std::string() : it->second;
}

std::string romanFor(int degree, const std::string& quality, bool minor) {
    static const std::map<std::pair<int, std::string>, std::string> major = {
        {{0, "maj"}, "I"},    {{2, "min"}, "ii"},  {{4, "min"}, "iii"},     {{5, "maj"}, "IV"},
        {{7, "maj"}, "V"},    {{9, "min"}, "vi"},  {{11, "dim"}, "viio"},   {{7, "dom7"}, "V7"},
        {{2, "min7"}, "ii7"}, {{11, "dim7"}, "viio7"}, {{11, "hdim7"}, "viih7"}};
    static const std::map<std::pair<int, std::string>, std::string> minorT = {
        {{0, "min"}, "i"},   {{2, "dim"}, "iio"}, {{3, "maj"}, "III"},   {{5, "min"}, "iv"},  {{7, "maj"}, "V"},
        {{8, "maj"}, "VI"},  {{11, "dim"}, "viio"}, {{7, "dom7"}, "V7"}, {{2, "hdim7"}, "iih7"}, {{11, "dim7"}, "viio7"}};
    const auto& t = minor ? minorT : major;
    auto it = t.find({degree, quality});
    return it == t.end() ? std::string() : it->second;
}

std::optional<int> seventhFor(const std::string& roman, int root) {
    if (roman == "V7" || roman == "ii7" || roman == "viih7" || roman == "iih7") return pcOf(root + 10);
    if (roman == "viio7") return pcOf(root + 9);
    return std::nullopt;
}

std::optional<PassageKey> keyFromSignature(const KeySignature& k) {
    static const std::set<std::string> minors = {"minor", "natural_minor", "harmonic_minor", "melodic_minor", "aeolian"};
    if (k.scale == "major") return PassageKey{pcOf(k.tonic), false};
    if (minors.count(k.scale)) return PassageKey{pcOf(k.tonic), true};
    return std::nullopt;
}

}  // namespace

const std::vector<std::string>& voiceRuleIds() { return kRules; }
const std::vector<std::string>& voiceRuleIdsV2() { return kRulesV2; }

Result<VoicedPassage> voicedPassageFromNotes(const Json& nl, std::string texture, int definitionsVersion) {
    if (definitionsVersion != 1 && definitionsVersion != 2) return invalid("definitions version");
    if (!nl.isObject()) return invalid("schema");
    if (nl["schema"].asString() != "mg.theory.notes/1") return invalid("schema");
    if (!isInt(nl["ppq"]) || nl["ppq"].asInt() != 480) return invalid("ppq");
    const Json& meter = nl["meter"];
    if (!meter.isArray() || meter.size() != 2 || !isInt(meter.asArray()[0]) || !isInt(meter.asArray()[1]) ||
        meter.asArray()[0].asInt() != 4 || meter.asArray()[1].asInt() != 4)
        return invalid("meter");
    if (!nl["voices"].isArray() || nl["voices"].size() == 0) return invalid("voices");
    VoicedPassage p;
    p.passageId = nl["passage_id"].asString();
    p.ppq = 480;
    p.texture = std::move(texture);
    std::set<std::string> names;
    int idx = 0;
    for (const auto& v : nl["voices"].asArray()) {
        if (!v.isObject() || !v["name"].isString()) return invalid("voices[].name");
        PassageVoice pv;
        pv.name = v["name"].asString();
        if (!names.insert(pv.name).second) return invalid("voices[].name (duplicate)");
        if (!isInt(v["rank"]) || v["rank"].asInt() != idx) return invalid("voices[].rank");
        pv.track = idx;
        const Json& range = v["range"];
        if (!range.isArray() || range.size() != 2 || !isInt(range.asArray()[0]) || !isInt(range.asArray()[1]))
            return invalid("voices[].range");
        pv.low = static_cast<int>(range.asArray()[0].asInt());
        pv.high = static_cast<int>(range.asArray()[1].asInt());
        if (pv.low > pv.high) return invalid("voices[].range");
        if (!v["notes"].isArray()) return invalid("voices[].notes");
        Tick lastEnd = 0, lastOnset = 0;
        bool first = true;
        for (const auto& n : v["notes"].asArray()) {
            if (!n.isObject() || !isInt(n["tick"]) || !isInt(n["dur"]) || !isInt(n["pitch"])) return invalid("voices[].notes[]");
            VoiceNote vn{n["tick"].asInt(), n["dur"].asInt(), static_cast<int>(n["pitch"].asInt())};
            if (vn.onset < 0) return invalid("voices[].notes[].tick");
            if (vn.duration <= 0) return invalid("voices[].notes[].dur");
            if (vn.pitch < 0 || vn.pitch > 127) return invalid("voices[].notes[].pitch");
            if (definitionsVersion == 1 && !first && vn.onset < lastEnd) return invalid("voices[].notes (unsorted or overlapping)");
            if (definitionsVersion == 2 && !first && vn.onset < lastOnset) return invalid("voices[].notes (unsorted)");
            lastEnd = vn.end();
            lastOnset = vn.onset;
            first = false;
            pv.notes.push_back(vn);
        }
        p.voices.push_back(std::move(pv));
        ++idx;
    }
    const Json& key = nl["key"];
    if (!key.isNull()) {
        if (!key.isObject() || !isInt(key["tonic_pc"]) || key["tonic_pc"].asInt() < 0 || key["tonic_pc"].asInt() > 11)
            return invalid("key.tonic_pc");
        const std::string mode = key["mode"].asString();
        if (mode != "major" && mode != "minor") return invalid("key.mode");
        p.keys.push_back({0, PassageKey{static_cast<int>(key["tonic_pc"].asInt()), mode == "minor"}});
    }
    if (!nl["chords"].isNull()) {
        if (!nl["chords"].isArray()) return invalid("chords");
        Tick lastEnd = 0;
        bool first = true;
        for (const auto& c : nl["chords"].asArray()) {
            if (!c.isObject() || !isInt(c["tick"]) || !isInt(c["dur"]) || !isInt(c["root_pc"]) || !c["pcs"].isArray() ||
                !c["roman"].isString())
                return invalid("chords[]");
            ChordSpan s;
            s.tick = c["tick"].asInt();
            s.duration = c["dur"].asInt();
            if (s.tick < 0 || s.duration <= 0) return invalid("chords[].tick");
            if (!first && s.tick < lastEnd) return invalid("chords (unsorted or overlapping)");
            lastEnd = s.end();
            first = false;
            s.roman = c["roman"].asString();
            s.rootPc = static_cast<int>(c["root_pc"].asInt());
            for (const auto& x : c["pcs"].asArray()) {
                if (!isInt(x)) return invalid("chords[].pcs");
                s.pcs.push_back(pcOf(static_cast<int>(x.asInt())));
            }
            if (isInt(c["seventh_pc"])) s.seventhPc = pcOf(static_cast<int>(c["seventh_pc"].asInt()));
            else if (!c["seventh_pc"].isNull()) return invalid("chords[].seventh_pc");
            p.chords.push_back(std::move(s));
        }
    }
    if (nl["phrase_ends"].isArray()) {
        for (const auto& t : nl["phrase_ends"].asArray()) {
            if (!isInt(t)) return invalid("phrase_ends");
            const Tick tf = t.asInt();
            const bool onset = std::any_of(p.chords.begin(), p.chords.end(), [&](const ChordSpan& c) { return c.tick == tf; });
            if (!onset) return invalid("phrase_ends (not a chord-span onset)");
            p.phraseEnds.push_back(tf);
        }
    }
    return p;
}

Result<VoicedPassage> voicedPassageFromComposition(const Composition& c, std::vector<int> trackOrder) {
    VoicedPassage p;
    p.passageId = c.title;
    p.ppq = c.timeMap.ppq();
    p.texture = "song";
    p.timeMap = &c.timeMap;
    p.meter.clear();
    for (const auto& m : c.timeMap.meters()) p.meter.push_back({c.timeMap.barToTick(m.bar), m.numerator, m.denominator});
    if (p.meter.empty()) p.meter.push_back({});
    auto isDrum = [](const Track& t) { return t.role == TrackRole::Drums || t.role == TrackRole::Percussion; };
    if (trackOrder.empty()) {
        std::vector<std::tuple<int, int>> order;  // (-median, index)
        for (std::size_t i = 0; i < c.tracks.size(); ++i) {
            const auto& t = c.tracks[i];
            if (isDrum(t) || t.notes.empty()) continue;
            std::vector<int> ps;
            for (const auto& n : t.notes) ps.push_back(n.pitch);
            std::sort(ps.begin(), ps.end());
            order.emplace_back(-ps[(ps.size() - 1) / 2], static_cast<int>(i));
        }
        std::sort(order.begin(), order.end());
        for (const auto& [m, i] : order) trackOrder.push_back(i);
    } else {
        for (int i : trackOrder)
            if (i < 0 || static_cast<std::size_t>(i) >= c.tracks.size() || isDrum(c.tracks[static_cast<std::size_t>(i)]))
                return invalid("trackOrder (unknown or drum track " + std::to_string(i) + ")");
    }
    std::map<std::string, int> nameCount;
    for (int i : trackOrder) ++nameCount[c.tracks[static_cast<std::size_t>(i)].name];
    for (int i : trackOrder) {
        const auto& t = c.tracks[static_cast<std::size_t>(i)];
        PassageVoice v;
        v.name = nameCount[t.name] > 1 ? t.name + "#" + std::to_string(i) : t.name;
        v.track = i;
        const auto res = instrumentInSong(c, t.role, t.program);  // MG-3547
        if (res.profile) {
            v.low = res.profile->low;
            v.high = res.profile->high;
        }
        std::vector<Note> notes = t.notes;
        std::stable_sort(notes.begin(), notes.end(), [](const Note& a, const Note& b) { return a.start < b.start; });
        for (const auto& n : notes) v.notes.push_back({n.start, n.duration, n.pitch});
        p.voices.push_back(std::move(v));
    }
    // Keys per tick.
    p.keys.push_back({0, c.keyDeclared ? keyFromSignature(c.key) : std::nullopt});
    std::vector<KeyChange> changes = c.keyChanges;
    std::stable_sort(changes.begin(), changes.end(), [](const KeyChange& a, const KeyChange& b) { return a.bar < b.bar; });
    for (const auto& kc : changes) {
        const Tick t = c.timeMap.barToTick(kc.bar);
        if (t == 0) p.keys.front().key = keyFromSignature(kc.key);
        else p.keys.push_back({t, keyFromSignature(kc.key)});
    }
    // Chord map: romans from the quality table relative to the key at each onset; else the stored roman when it is in
    // the vocabulary; else unknown.
    std::vector<ChordEvent> chords = c.chords;
    std::stable_sort(chords.begin(), chords.end(), [](const ChordEvent& a, const ChordEvent& b) { return a.start < b.start; });
    for (const auto& ch : chords) {
        ChordSpan s;
        s.tick = ch.start;
        s.duration = ch.duration;
        s.rootPc = pcOf(ch.root);
        std::set<int> pcs;
        for (int x : ch.pitchClasses) pcs.insert(pcOf(x));
        s.pcs.assign(pcs.begin(), pcs.end());
        const auto key = keyAt(p, ch.start);
        if (key) {
            std::vector<int> rel;
            for (int x : s.pcs) rel.push_back(pcOf(x - s.rootPc));
            std::sort(rel.begin(), rel.end());
            s.roman = romanFor(pcOf(s.rootPc - key->tonic), qualityOf(rel), key->minor);
            if (s.roman.empty()) {
                const auto& vocab = key->minor ? kMinorVocab : kMajorVocab;
                if (vocab.count(ch.roman)) s.roman = ch.roman;
            }
        }
        s.seventhPc = seventhFor(s.roman, s.rootPc);
        if (!p.chords.empty() && p.chords.back().end() > s.tick) {
            // Overlapping chord events: keep the earlier one (the chord map must not overlap).
            continue;
        }
        p.chords.push_back(std::move(s));
    }
    return p;
}

namespace {

void sortReport(VoiceCheckReport& rep, const std::vector<std::string>& ruleOrder) {
    auto byKey = [](const Finding& a, const Finding& b) {
        return std::tie(a.tick, a.ruleId, a.voices, a.subtype) < std::tie(b.tick, b.ruleId, b.voices, b.subtype);
    };
    std::stable_sort(rep.findings.begin(), rep.findings.end(), byKey);
    std::stable_sort(rep.diagnostics.begin(), rep.diagnostics.end(), byKey);
    auto ruleIndex = [&](const std::string& r) { return std::find(ruleOrder.begin(), ruleOrder.end(), r) - ruleOrder.begin(); };
    std::stable_sort(rep.notApplicable.begin(), rep.notApplicable.end(), [&](const NotApplicable& a, const NotApplicable& b) {
        const bool ra = !a.tick, rb = !b.tick;
        if (ra != rb) return ra;
        const Tick ta = a.tick.value_or(0), tb = b.tick.value_or(0);
        return std::make_tuple(ta, ruleIndex(a.ruleId)) < std::make_tuple(tb, ruleIndex(b.ruleId));
    });
}

// MG-877: the version 2 definitions reading (V5-V8, V11, V13 on top of version 1).
Result<VoiceCheckReport> checkVoiceLeadingV2(const VoicedPassage& in, const VoiceCheckOptions& o) {
    if (o.preprocessing != "" && o.preprocessing != kPreprocessingPre1)
        return Result<VoiceCheckReport>::fail("theory.notes_invalid", "unknown preprocessing step " + o.preprocessing);
    if (o.input == CheckInput::Performed && o.preprocessing != kPreprocessingPre1)
        return Result<VoiceCheckReport>::fail("theory.preprocessing_missing",
                                              "performed input " + (in.passageId.empty() ? std::string("(unnamed)") : in.passageId) +
                                                  " needs the declared preprocessing step pre/1 (theory definitions version 2 V13)");
    for (const auto& v : in.voices)
        for (std::size_t k = 1; k < v.notes.size(); ++k)
            if (v.notes[k].onset < v.notes[k - 1].onset)
                return Result<VoiceCheckReport>::fail("theory.notes_invalid", "voice " + v.name + " notes are not sorted by onset");
    const bool pre1 = o.preprocessing == kPreprocessingPre1;
    VoicedPassage p = in;  // working copy: pre/1, then sep/1
    std::vector<OffGridNote> offGrid;
    if (pre1) {
        for (auto& v : p.voices) {
            auto r = applyPre1(v.notes, p.ppq > 0 ? p.ppq : 480);
            v.notes = std::move(r.notes);
            for (Tick t : r.offGridOnsets) offGrid.push_back({t, v.name});
        }
    }
    std::vector<PassageVoice> lines;
    std::vector<int> base;
    std::vector<bool> separated;
    for (std::size_t i = 0; i < p.voices.size(); ++i) {
        auto parts = separateSep1(p.voices[i]);
        const bool split = hasOverlaps(p.voices[i].notes);
        for (auto& part : parts) {
            lines.push_back(std::move(part));
            base.push_back(static_cast<int>(i));
            separated.push_back(split);
        }
    }
    std::vector<std::string> baseNames;
    for (const auto& v : p.voices) baseNames.push_back(v.name);
    p.voices = std::move(lines);

    Ctx x{p, {}, {}, {}, p.texture == "pop"};
    x.version = 2;
    x.base = base;
    x.separated = separated;
    x.pre1 = pre1;
    for (const auto& r : o.rules) {
        if (std::find(kRulesV2.begin(), kRulesV2.end(), r) == kRulesV2.end())
            return Result<VoiceCheckReport>::fail("theory.notes_invalid", "unknown rule id " + r);
        x.rules.insert(r);
    }
    if (o.rules.empty()) x.rules.insert(kRulesV2.begin(), kRulesV2.end());

    const int n = static_cast<int>(p.voices.size());
    const std::string cause = outOfScopeCause(p, !pre1);
    if (!cause.empty()) {
        for (const auto& r : kRulesV2)
            if (r != "vl.range" && x.on(r)) x.na.push_back({r, std::nullopt, "input_out_of_scope", cause});
    } else {
        for (int i = 0; i < n; ++i)
            for (int j = i + 1; j < n; ++j) pairTransitions(x, i, j, i == 0 && j == n - 1);
        if (x.on("vl.voice_crossing"))
            for (int i = 0; i + 1 < n; ++i) crossingV2(x, i, i + 1);
        if (x.on("vl.spacing_upper")) {
            if (n < 3) x.na.push_back({"vl.spacing_upper", std::nullopt, "no_upper_pair", {}});
            else
                for (int i = 0; i + 2 < n; ++i) runs(x, "vl.spacing_upper", i, i + 1, 1, [](int h) { return std::abs(h) > 12; });
        }
        tendencyRules(x);
    }
    if (x.on("vl.range")) rangeRule(x);

    VoiceCheckReport rep;
    rep.passageId = p.passageId;
    rep.definitionsVersion = 2;
    rep.preprocessing = pre1 ? kPreprocessingPre1 : "";
    rep.offGrid = offGrid;
    // V13: a finding whose tick is the onset of a note still off the grid in one of its source voices is a diagnostic.
    std::set<std::pair<Tick, std::string>> bad;
    for (const auto& g : offGrid) bad.insert({g.tick, g.voice});
    std::map<std::string, std::string> lineBase;
    for (std::size_t i = 0; i < p.voices.size(); ++i) lineBase[p.voices[i].name] = baseNames[static_cast<std::size_t>(base[i])];
    for (auto& f : x.findings) {
        bool diag = false;
        for (const auto& v : f.voices) diag = diag || bad.count({f.tick, lineBase[v]}) > 0;
        (diag ? rep.diagnostics : rep.findings).push_back(std::move(f));
    }
    rep.notApplicable = std::move(x.na);
    sortReport(rep, kRulesV2);
    return rep;
}

}  // namespace

Result<VoiceCheckReport> checkVoiceLeading(const VoicedPassage& p, const VoiceCheckOptions& o) {
    if (o.definitionsVersion != 1 && o.definitionsVersion != 2)
        return Result<VoiceCheckReport>::fail("theory.notes_invalid", "unknown definitions version " + std::to_string(o.definitionsVersion));
    if (o.definitionsVersion == 2) return checkVoiceLeadingV2(p, o);
    if (o.input == CheckInput::Performed || !o.preprocessing.empty())
        return Result<VoiceCheckReport>::fail("theory.notes_invalid", "performed input and pre/1 need theory definitions version 2");
    Ctx x{p, {}, {}, {}, p.texture == "pop"};
    for (const auto& r : o.rules) {
        if (std::find(kRules.begin(), kRules.end(), r) == kRules.end())
            return Result<VoiceCheckReport>::fail("theory.notes_invalid", "unknown rule id " + r);
        x.rules.insert(r);
    }
    if (o.rules.empty()) x.rules.insert(kRules.begin(), kRules.end());
    for (const auto& v : p.voices)
        for (std::size_t k = 1; k < v.notes.size(); ++k)
            if (v.notes[k].onset < v.notes[k - 1].end() || v.notes[k].onset < v.notes[k - 1].onset)
                return Result<VoiceCheckReport>::fail("theory.voice_not_monophonic", "voice " + v.name + " is not a monophonic line");

    const int n = static_cast<int>(p.voices.size());
    const std::string cause = outOfScopeCause(p);
    if (!cause.empty()) {
        for (const auto& r : kRules)
            if (r != "vl.range" && x.on(r)) x.na.push_back({r, std::nullopt, "input_out_of_scope", cause});
    } else {
        for (int i = 0; i < n; ++i)
            for (int j = i + 1; j < n; ++j) pairTransitions(x, i, j, i == 0 && j == n - 1);
        if (x.on("vl.voice_crossing"))
            for (int i = 0; i + 1 < n; ++i) runs(x, "vl.voice_crossing", i, i + 1, 2, [](int h) { return h < 0; });
        if (x.on("vl.spacing_upper")) {
            if (n < 3) x.na.push_back({"vl.spacing_upper", std::nullopt, "no_upper_pair", {}});
            else
                for (int i = 0; i + 2 < n; ++i) runs(x, "vl.spacing_upper", i, i + 1, 1, [](int h) { return std::abs(h) > 12; });
        }
        tendencyRules(x);
    }
    if (x.on("vl.range")) rangeRule(x);

    VoiceCheckReport rep;
    rep.passageId = p.passageId;
    rep.findings = std::move(x.findings);
    std::stable_sort(rep.findings.begin(), rep.findings.end(), [](const Finding& a, const Finding& b) {
        return std::tie(a.tick, a.ruleId, a.voices, a.subtype) < std::tie(b.tick, b.ruleId, b.voices, b.subtype);
    });
    rep.notApplicable = std::move(x.na);
    auto ruleIndex = [](const std::string& r) { return std::find(kRules.begin(), kRules.end(), r) - kRules.begin(); };
    std::stable_sort(rep.notApplicable.begin(), rep.notApplicable.end(), [&](const NotApplicable& a, const NotApplicable& b) {
        const bool ra = !a.tick, rb = !b.tick;
        if (ra != rb) return ra;
        const Tick ta = a.tick.value_or(0), tb = b.tick.value_or(0);
        return std::make_tuple(ta, ruleIndex(a.ruleId)) < std::make_tuple(tb, ruleIndex(b.ruleId));
    });
    return rep;
}

Json findingToJson(const Finding& f) {
    JsonObject o;
    o["schema"] = "mg.theory.finding/1";
    o["rule_id"] = f.ruleId;
    o["subtype"] = f.subtype ? Json(*f.subtype) : Json(nullptr);
    o["definitions_sha256"] = f.definitionsVersion == 2 ? kTheoryDefinitionsV2Sha256 : kTheoryDefinitionsSha256;
    JsonArray tracks, voices;
    for (int t : f.tracks) tracks.push_back(Json(t));
    for (const auto& v : f.voices) voices.push_back(Json(v));
    o["tracks"] = Json(std::move(tracks));
    o["voices"] = Json(std::move(voices));
    o["bar"] = f.bar;
    o["beat"] = f.beat;
    o["tick"] = Json(f.tick);
    o["severity"] = f.severity;
    o["evidence"] = f.evidence;
    o["label_source"] = "checker";
    return Json(std::move(o));
}

Json reportToJson(const VoiceCheckReport& r) {
    JsonObject o;
    o["schema"] = "mg.theory.voice_report/1";
    o["reading"] = "definitions";
    o["passage_id"] = r.passageId;
    o["definitions_sha256"] = kTheoryDefinitionsSha256;
    JsonArray fs, na;
    for (const auto& f : r.findings) fs.push_back(findingToJson(f));
    for (const auto& n : r.notApplicable) {
        JsonObject e;
        e["rule_id"] = n.ruleId;
        e["tick"] = n.tick ? Json(*n.tick) : Json(nullptr);
        e["reason"] = n.reason;
        if (!n.cause.empty()) e["cause"] = n.cause;
        na.push_back(Json(std::move(e)));
    }
    o["findings"] = Json(std::move(fs));
    o["not_applicable"] = Json(std::move(na));
    if (r.definitionsVersion == 2) {  // MG-877: version 2 fields (version 1 reports are unchanged)
        o["definitions_sha256"] = kTheoryDefinitionsV2Sha256;
        o["definitions_version"] = 2;
        if (!r.preprocessing.empty()) o["preprocessing"] = r.preprocessing;
        if (!r.diagnostics.empty() || !r.offGrid.empty()) {
            JsonArray d;
            for (const auto& g : r.offGrid)
                d.push_back(Json(JsonObject{{"tick", Json(g.tick)}, {"voices", Json(JsonArray{Json(g.voice)})}, {"reason", Json("off_grid")}}));
            for (const auto& f : r.diagnostics) d.push_back(findingToJson(f));
            o["diagnostics"] = Json(std::move(d));
        }
    }
    return Json(std::move(o));
}

Json metricFindingToJson(const MetricFinding& f) {
    JsonObject o;
    o["schema"] = "mg.theory.metric_finding/1";
    o["rule_id"] = f.ruleId;
    o["metric"] = f.metric;
    JsonArray tracks, voices;
    for (int t : f.tracks) tracks.push_back(Json(t));
    for (const auto& v : f.voices) voices.push_back(Json(v));
    o["tracks"] = Json(std::move(tracks));
    o["voices"] = Json(std::move(voices));
    o["bar"] = f.bar;
    o["beat"] = f.beat;
    o["tick"] = Json(f.tick);
    JsonObject ev;
    ev["reading"] = "metric.voice/1";
    ev["scope"] = "metric";
    ev["kind"] = "observation";
    ev["witness"] = f.witness;
    o["evidence"] = Json(std::move(ev));
    o["label_source"] = "checker";
    return Json(std::move(o));
}

Json reportToJson(const MetricReport& r) {
    JsonObject o;
    o["schema"] = "mg.theory.metric_report/1";
    o["reading"] = "metric.voice/1";
    JsonArray fs;
    for (const auto& f : r.findings) fs.push_back(metricFindingToJson(f));
    o["findings"] = Json(std::move(fs));
    if (!r.counted.empty()) {  // MG-4190: only when there are some, so other readings stay byte-for-byte as before
        JsonArray cs;
        for (const auto& cp : r.counted) {
            Json j = metricFindingToJson(cp.finding);
            j["schema"] = "mg.theory.metric_counted/1";
            j["mark"] = cp.mark;
            cs.push_back(std::move(j));
        }
        o["counted"] = Json(std::move(cs));
    }
    JsonObject obs;
    for (const auto& [k, v] : r.observations) obs[k] = Json(static_cast<std::uint64_t>(v));
    o["observations"] = Json(std::move(obs));
    return Json(std::move(o));
}

}  // namespace mg::theory
