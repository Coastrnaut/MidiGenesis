// Rules and key estimate of mg_oracle_theory (MG-1049). Section numbers point into theory-definitions.md, "V<n>" into
// theory-definitions-v2.md, A2 into amendment 2 (MG-887). Each function names the reference function it ports.
// Standard C++20 only.
#include "rules.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>

namespace th {
namespace {

using oracle::JValue;

std::int64_t pymod(std::int64_t a, std::int64_t m) { return ((a % m) + m) % m; }

const std::set<std::string> kDominant = {"V", "V7", "viio", "viio7", "viih7"};
const std::set<std::string> kTonic = {"I", "i"};

// Section 12.1 (values as in the reference; index 0 is the tonic). The retired `as` profile is not ported.
// Typed by hand from docs/lab/engineering/rounds/round6/contracts/theory-definitions.md, heading "12.1 Profiles" (the
// eng-support copy numbers it 10.1), value by value. Research's note (r8-key-profile-sources.md section 4): music21,
// Essentia and partitura agree with these values, 48/48 equal; the primary locators (Krumhansl 1990 p. 30, Temperley
// 2007 Table 6.1 p. 86) were not read. Shared derivation: the Python reference and the product hold the same table, so
// the oracle checks rotation, correlation, ties and argmax, not the values (PROTOCOL.md).
const double kKkMajor[12] = {6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88};
const double kKkMinor[12] = {6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17};
const double kTemperleyMajor[12] = {5.0, 2.0, 3.5, 2.0, 4.5, 4.0, 2.0, 4.5, 2.0, 3.5, 1.5, 4.0};
const double kTemperleyMinor[12] = {5.0, 2.0, 3.5, 4.5, 2.0, 4.0, 2.0, 4.5, 3.5, 2.0, 1.5, 4.0};
constexpr double kTieTolerance = 1e-9;

using Voices = std::vector<Voice>;

bool has(const std::set<std::string>& s, const std::optional<std::string>& v) { return v && s.count(*v) > 0; }
PV romanPV(const std::optional<std::string>& r) { return r ? PV::str(*r) : PV::null(); }

PV keyPV(std::int64_t tonic, const std::string& mode) {
    PV k = PV::object();
    k.set("tonic_pc", PV::integer(tonic));
    k.set("mode", PV::str(mode));
    return k;
}

PV fromTo(std::int64_t t1, std::int64_t a1, std::int64_t b1, std::int64_t t2, std::int64_t a2, std::int64_t b2,
          PV& ev) {
    PV from = PV::object(), to = PV::object();
    from.set("tick", PV::integer(t1));
    from.set("pitches", pitchesPV(a1, b1));
    to.set("tick", PV::integer(t2));
    to.set("pitches", pitchesPV(a2, b2));
    ev.set("from", from);
    ev.set("to", to);
    return ev;
}

// pair_onsets: onsets of either voice at which both sound (section 2).
std::vector<std::int64_t> pairOnsets(const Voice& u, const Voice& l) {
    std::set<std::int64_t> on;
    for (const Note& n : u.notes) on.insert(n.on);
    for (const Note& n : l.notes) on.insert(n.on);
    std::vector<std::int64_t> out;
    for (std::int64_t t : on)
        if (u.pitchAt(t) && l.pitchAt(t)) out.push_back(t);
    return out;
}

// transitions: t1 -> t2 with no rest of either voice in [t1, t2) (D5).
std::vector<std::pair<std::int64_t, std::int64_t>> transitions(const Voice& u, const Voice& l) {
    const auto e = pairOnsets(u, l);
    std::vector<std::pair<std::int64_t, std::int64_t>> out;
    for (std::size_t k = 0; k + 1 < e.size(); ++k)
        if (!u.restsIn(e[k], e[k + 1]) && !l.restsIn(e[k], e[k + 1])) out.emplace_back(e[k], e[k + 1]);
    return out;
}

struct Facts {
    std::int64_t u1, l1, u2, l2, h1, h2, du, dl;
    std::string kind;
};

// transition_facts and motion. The `interval` plant takes the interval lower - upper, signed (C++ remainder).
Facts facts(const Voice& u, const Voice& l, std::int64_t t1, std::int64_t t2, const Plants& plants) {
    Facts f;
    f.u1 = *u.pitchAt(t1);
    f.l1 = *l.pitchAt(t1);
    f.u2 = *u.pitchAt(t2);
    f.l2 = *l.pitchAt(t2);
    if (plants.interval) {
        f.h1 = f.l1 - f.u1;
        f.h2 = f.l2 - f.u2;
    } else {
        f.h1 = std::llabs(f.u1 - f.l1);
        f.h2 = std::llabs(f.u2 - f.l2);
    }
    f.du = f.u2 - f.u1;
    f.dl = f.l2 - f.l1;
    const std::int64_t c1 = plants.interval ? f.h1 % 12 : pymod(f.h1, 12);
    const std::int64_t c2 = plants.interval ? f.h2 % 12 : pymod(f.h2, 12);
    if (f.du == 0 && f.dl == 0) f.kind = "static";
    else if (f.du == 0 || f.dl == 0) f.kind = "oblique";
    else if ((f.du > 0) != (f.dl > 0)) f.kind = "contrary";
    else f.kind = c1 == c2 ? "parallel" : "similar";
    return f;
}

std::int64_t cls(std::int64_t h, const Plants& plants) { return plants.interval ? h % 12 : pymod(h, 12); }

PV intervals(const Facts& f) { return PV::array({PV::integer(f.h1), PV::integer(f.h2)}); }

// check_parallels (sections 3 and 4).
void parallels(const Voices& vs, const Plants& plants, std::vector<PV>& out) {
    for (std::size_t i = 0; i < vs.size(); ++i)
        for (std::size_t j = i + 1; j < vs.size(); ++j) {
            const Voice &u = vs[i], &l = vs[j];
            for (auto [t1, t2] : transitions(u, l)) {
                const Facts f = facts(u, l, t1, t2, plants);
                if (f.kind != "parallel" || (pymod(f.du, 12) == 0 && pymod(f.dl, 12) == 0)) continue;
                const std::int64_t c = cls(f.h1, plants);
                const char* rule = c == 7 ? "vl.parallel_fifths" : c == 0 ? "vl.parallel_octaves_unisons" : nullptr;
                if (rule == nullptr) continue;
                PV ev = PV::object();
                fromTo(t1, f.u1, f.l1, t2, f.u2, f.l2, ev);
                ev.set("intervals_semitones", intervals(f));
                ev.set("motion", PV::str("parallel"));
                out.push_back(finding(rule, std::nullopt, {&u, &l}, t2, "warning", ev));
            }
        }
}

// check_hidden_outer (section 5, D2).
void hiddenOuter(const Voices& vs, const Plants& plants, std::vector<PV>& out) {
    if (vs.size() < 2) return;
    const Voice &u = vs.front(), &l = vs.back();
    for (auto [t1, t2] : transitions(u, l)) {
        const Facts f = facts(u, l, t1, t2, plants);
        const std::int64_t c1 = cls(f.h1, plants), c2 = cls(f.h2, plants);
        if (f.kind != "similar" || (c2 != 0 && c2 != 7) || c1 == c2 || std::llabs(f.du) <= 2 || std::llabs(f.dl) <= 2)
            continue;
        PV ev = PV::object();
        fromTo(t1, f.u1, f.l1, t2, f.u2, f.l2, ev);
        ev.set("intervals_semitones", intervals(f));
        ev.set("motion", PV::str("similar"));
        ev.set("motions", PV::array({PV::integer(f.du), PV::integer(f.dl)}));
        out.push_back(finding("vl.hidden_outer", c2 == 0 ? "octave" : "fifth", {&u, &l}, t2, c2 == 0 ? "warning" : "info", ev));
    }
}

// runs: maximal runs of consecutive pair onsets whose signed interval passes test.
template <class Test>
std::vector<std::vector<std::int64_t>> runs(const Voice& u, const Voice& l, Test test) {
    std::vector<std::vector<std::int64_t>> out;
    std::vector<std::int64_t> current;
    for (std::int64_t t : pairOnsets(u, l)) {
        if (test(*u.pitchAt(t) - *l.pitchAt(t))) {
            current.push_back(t);
            continue;
        }
        if (!current.empty()) out.push_back(current);
        current.clear();
    }
    if (!current.empty()) out.push_back(current);
    return out;
}

PV runEvidence(const Voice& u, const Voice& l, const std::vector<std::int64_t>& run) {
    PV ev = PV::object();
    ev.set("run", PV::array({PV::integer(run.front()), PV::integer(run.back())}));
    ev.set("pitches_first", pitchesPV(*u.pitchAt(run.front()), *l.pitchAt(run.front())));
    ev.set("pitches_last", pitchesPV(*u.pitchAt(run.back()), *l.pitchAt(run.back())));
    return ev;
}

// persistence (V6, RD-V2-5).
std::int64_t persistence(const Voice& u, const Voice& l, std::int64_t start) {
    std::set<std::int64_t> times;
    for (const Voice* v : {&u, &l})
        for (const Note& n : v->notes)
            for (std::int64_t x : {n.on, n.end()})
                if (x > start) times.insert(x);
    for (std::int64_t x : times) {
        const auto pu = u.pitchAt(x), pl = l.pitchAt(x);
        if (!pu || !pl || *pu >= *pl) return x - start;
    }
    return 0;
}

// check_crossing (section 6, D1; V6 in version 2).
void crossing(const Voices& vs, int version, std::vector<PV>& out) {
    for (std::size_t k = 0; k + 1 < vs.size(); ++k) {
        const Voice &u = vs[k], &l = vs[k + 1];
        for (const auto& run : runs(u, l, [](std::int64_t h) { return h < 0; })) {
            const std::int64_t lasting = version == 2 ? persistence(u, l, run.front()) : 0;
            if (run.size() >= 2 || lasting >= kBeat) {
                PV ev = runEvidence(u, l, run);
                if (version == 2) ev.set("persistence_ticks", PV::integer(lasting));
                out.push_back(finding("vl.voice_crossing", std::nullopt, {&u, &l}, run.front(), "warning", ev));
            }
        }
    }
}

// check_dim_to_perfect_fifth (V11).
void dimToFifth(const Voices& vs, const Plants& plants, std::vector<PV>& out) {
    for (std::size_t i = 0; i < vs.size(); ++i)
        for (std::size_t j = i + 1; j < vs.size(); ++j) {
            const Voice &u = vs[i], &l = vs[j];
            for (auto [t1, t2] : transitions(u, l)) {
                const Facts f = facts(u, l, t1, t2, plants);
                if (f.kind == "similar" && cls(f.h1, plants) == 6 && cls(f.h2, plants) == 7) {
                    PV ev = PV::object();
                    fromTo(t1, f.u1, f.l1, t2, f.u2, f.l2, ev);
                    ev.set("intervals_semitones", intervals(f));
                    ev.set("motion", PV::str("similar"));
                    out.push_back(finding("vl.dim_to_perfect_fifth", std::nullopt, {&u, &l}, t2, "warning", ev));
                }
            }
        }
}

// check_spacing (section 7): pairs (0,1) .. (n-3, n-2).
void spacing(const Voices& vs, std::vector<PV>& out) {
    for (std::size_t k = 0; k + 2 < vs.size(); ++k) {
        const Voice &u = vs[k], &l = vs[k + 1];
        for (const auto& run : runs(u, l, [](std::int64_t h) { return std::llabs(h) > 12; }))
            out.push_back(finding("vl.spacing_upper", std::nullopt, {&u, &l}, run.front(), "warning", runEvidence(u, l, run)));
    }
}

// check_range (section 8).
void range(const Voices& vs, std::vector<PV>& out) {
    for (const Voice& v : vs)
        for (const Note& n : v.notes)
            if (n.pitch < v.low || n.pitch > v.high) {
                PV ev = PV::object();
                ev.set("pitch", PV::integer(n.pitch));
                ev.set("low", PV::integer(v.low));
                ev.set("high", PV::integer(v.high));
                out.push_back(finding("vl.range", n.pitch < v.low ? "below" : "above", {&v}, n.on, "warning", ev));
            }
}

std::optional<std::int64_t> bassPc(const Voices& vs, const Span& s) {
    const auto p = vs.back().pitchAt(s.tick);
    if (!p) return std::nullopt;
    return pymod(*p, 12);
}

// resolution: steps 2-3 of section 9.
std::pair<bool, const Note*> resolution(const Voice& v, const Note& n, std::int64_t tc) {
    const Note* r = nullptr;
    for (const Note& c : v.notes)
        if (tc <= c.on && c.on <= tc + kBeat && c.pitch != n.pitch) {
            r = &c;
            break;
        }
    const std::int64_t end = r ? r->on : tc + kBeat + 1;
    return {v.restsIn(tc, end), r};
}

bool chordTone(const std::vector<Span>& spans, const Note& n) {
    for (const Span& s : spans)
        if (s.tick <= n.on && n.on < s.end() && s.hasPc(static_cast<double>(pymod(n.pitch, 12)))) return true;
    return false;
}

// tendency_note (V5, V8 item 2). pc compared as Python compares an int with the chord-map value.
const Note* tendencyNote(const Voice& v, const Span& ending, std::int64_t tc, double pc) {
    const Note* held = v.noteAt(tc - 1);
    if (held == nullptr || static_cast<double>(pymod(held->pitch, 12)) == pc) return held;
    const Note* left = nullptr;
    for (const Note& n : v.notes)
        if (ending.tick <= n.on && n.on < tc && static_cast<double>(pymod(n.pitch, 12)) == pc) left = &n;
    return left;
}

// resolution_v2 (V8 item 1).
std::pair<bool, std::optional<std::int64_t>> resolutionV2(const Voice& v, const Note& n, std::int64_t tc,
                                                          const std::set<std::int64_t>& targets,
                                                          const std::vector<Span>& spans) {
    const auto [ended, r] = resolution(v, n, tc);
    if (ended) return {true, std::nullopt};
    std::vector<const Note*> between;
    for (const Note& m : v.notes) {
        if (m.on <= n.on || m.pitch == n.pitch) continue;
        if (m.on > tc + kBeat || between.size() > 1) break;
        if (m.on >= tc && targets.count(m.pitch)) {
            bool ok = between.size() <= 1;
            for (const Note* x : between)
                if (chordTone(spans, *x)) ok = false;
            return {ok, m.pitch};
        }
        between.push_back(&m);
    }
    return {false, r ? std::optional<std::int64_t>(r->pitch) : std::nullopt};
}

PV tendencyEvidence(std::int64_t tonic, const std::string& mode, std::int64_t pitch, std::optional<std::int64_t> res,
                    const Span& ending, const Span& starting) {
    PV ev = PV::object();
    ev.set("key", keyPV(tonic, mode));
    ev.set("pitch", PV::integer(pitch));
    ev.set("resolution", intOrNull(res));
    ev.set("chords", PV::array({romanPV(ending.roman), romanPV(starting.roman)}));
    return ev;
}

void unknownBoundary(std::int64_t tc, std::vector<PV>& na) {
    for (const char* rule : {"vl.unresolved_leading_tone", "vl.unresolved_seventh"}) {
        PV n = PV::object();
        n.set("rule_id", PV::str(rule));
        n.set("tick", PV::integer(tc));
        n.set("reason", PV::str("unknown_chord"));
        na.push_back(n);
    }
}

// check_tendency_tones (sections 9 and 10, version 1).
void tendencyV1(const Passage& p, const std::vector<Span>& spans, std::vector<PV>& out, std::vector<PV>& na) {
    const Voices& vs = p.voices;
    const std::int64_t tonic = p.tonic, ltPc = pymod(tonic - 1, 12);
    const std::int64_t third = pymod(tonic + (p.mode == "major" ? 4 : 3), 12);
    for (std::size_t b = 0; b + 1 < spans.size(); ++b) {
        const Span &ending = spans[b], &starting = spans[b + 1];
        const std::int64_t tc = starting.tick;
        if (!ending.known || !starting.known) {
            unknownBoundary(tc, na);
            continue;
        }
        const bool ltChange = has(kDominant, ending.roman) && !has(kDominant, starting.roman);
        const Val& s = ending.seventh;
        const bool seventhChange = s.isNum && !starting.hasPc(s.num);
        for (std::size_t vi = 0; vi < vs.size(); ++vi) {
            const Voice& v = vs[vi];
            const Note* n = v.lastOnsetIn(ending.tick, tc);
            if (n == nullptr) continue;
            const bool inner = 0 < v.index && v.index < static_cast<int>(vs.size()) - 1;
            if (ltChange && pymod(n->pitch, 12) == ltPc) {
                const auto [ended, r] = resolution(v, *n, tc);
                const bool ok = ended || (r && (r->pitch == n->pitch + 1 ||
                                                (inner && has(kTonic, starting.roman) && r->pitch == n->pitch - 4)));
                if (!ok)
                    out.push_back(finding("vl.unresolved_leading_tone", std::nullopt, {&v}, n->on, "warning",
                                          tendencyEvidence(tonic, p.mode, n->pitch,
                                                           r ? std::optional<std::int64_t>(r->pitch) : std::nullopt,
                                                           ending, starting)));
            }
            if (seventhChange && static_cast<double>(pymod(n->pitch, 12)) == s.num) {
                const auto [ended, r] = resolution(v, *n, tc);
                const bool rising = ending.roman == "V7" && bassPc(vs, ending) == pymod(tonic + 2, 12) &&
                                    has(kTonic, starting.roman) && bassPc(vs, starting) == third && r &&
                                    (r->pitch - n->pitch == 1 || r->pitch - n->pitch == 2) &&
                                    pymod(r->pitch, 12) == pymod(tonic + 7, 12);
                const bool ok = ended || rising || (r && (n->pitch - r->pitch == 1 || n->pitch - r->pitch == 2));
                if (!ok)
                    out.push_back(finding("vl.unresolved_seventh", std::nullopt, {&v}, n->on, "warning",
                                          tendencyEvidence(tonic, p.mode, n->pitch,
                                                           r ? std::optional<std::int64_t>(r->pitch) : std::nullopt,
                                                           ending, starting)));
            }
        }
    }
}

// check_tendency_tones_v2 (V5, V8, A2).
void tendencyV2(const Passage& p, const std::vector<Span>& spans, std::vector<PV>& out, std::vector<PV>& na) {
    const Voices& vs = p.voices;
    const std::int64_t tonic = p.tonic, ltPc = pymod(tonic - 1, 12);
    const std::int64_t third = pymod(tonic + (p.mode == "major" ? 4 : 3), 12);
    for (std::size_t b = 0; b + 1 < spans.size(); ++b) {
        const Span &ending = spans[b], &starting = spans[b + 1];
        const std::int64_t tc = starting.tick;
        if (!ending.known || !starting.known) {
            unknownBoundary(tc, na);
            continue;
        }
        struct Check { const char* rule; double pc; };
        std::vector<Check> checks;
        if (has(kDominant, ending.roman) && !has(kDominant, starting.roman))
            checks.push_back({"vl.unresolved_leading_tone", static_cast<double>(ltPc)});
        const Val& s = ending.seventh;
        if (s.isNum && !starting.hasPc(s.num)) checks.push_back({"vl.unresolved_seventh", s.num});
        for (const Voice& v : vs) {
            for (const Check& c : checks) {
                const Note* n = tendencyNote(v, ending, tc, c.pc);
                if (n == nullptr) continue;
                std::set<std::int64_t> targets;
                const std::string rule = c.rule;
                if (rule == "vl.unresolved_leading_tone") {
                    targets.insert(n->pitch + 1);
                    if (0 < v.pos && v.pos < static_cast<int>(vs.size()) - 1 && has(kTonic, starting.roman)) {
                        const auto [ended3, r3] = resolution(v, *n, tc);
                        (void)ended3;
                        if (r3 && r3->pitch == n->pitch - 4) continue;  // A2: TD 9 step 4 with r of step 3
                        targets.insert(n->pitch - 4);
                    }
                } else {
                    targets = {n->pitch - 1, n->pitch - 2};
                    if (ending.roman == "V7" && bassPc(vs, ending) == pymod(tonic + 2, 12) &&
                        has(kTonic, starting.roman) && bassPc(vs, starting) == third)
                        for (std::int64_t q : {n->pitch + 1, n->pitch + 2})
                            if (pymod(q, 12) == pymod(tonic + 7, 12)) targets.insert(q);
                }
                const auto [ok, r] = resolutionV2(v, *n, tc, targets, spans);
                if (!ok)
                    out.push_back(finding(rule, std::nullopt, {&v}, n->on, "warning",
                                          tendencyEvidence(tonic, p.mode, n->pitch, r, ending, starting)));
            }
        }
    }
}

// top_pitch (section 11).
std::optional<std::int64_t> topPitch(const Voice& v, const Span& pen, const Span& fin) {
    if (const Note* n = v.lastOnsetIn(fin.tick, fin.end())) return n->pitch;
    const Note* held = v.noteAt(fin.tick - 1);
    if (held && pen.tick <= held->on && held->on < pen.end()) return held->pitch;
    return std::nullopt;
}

struct Cadence {
    std::string subtype;
    std::vector<std::string> iac;
    std::optional<std::string> none;
};

// classify_cadence (the table of section 11). The `cadence-order` plant tries the IAC row before the PAC row.
Cadence classify(const Span& pen, const Span& fin, std::optional<std::int64_t> penBass, std::optional<std::int64_t> finBass,
                 std::optional<std::int64_t> top, std::int64_t tonic, const Plants& plants) {
    const bool penChordTone = penBass && pen.hasPc(static_cast<double>(*penBass));
    const bool penRoot = pen.root.equalsInt(penBass), finRoot = fin.root.equalsInt(finBass);
    const bool topTonic = top && pymod(*top, 12) == tonic;
    auto is = [](const Span& s, std::initializer_list<const char*> names) {
        if (!s.roman) return false;
        for (const char* n : names)
            if (*s.roman == n) return true;
        return false;
    };
    if (has(kTonic, fin.roman) && is(pen, {"V", "V7", "viio", "viio7"}) && penChordTone) {
        std::vector<std::string> reasons;
        if (!(penRoot && finRoot)) reasons.push_back("inversion");
        if (!top) reasons.push_back("no_top");
        else if (!topTonic) reasons.push_back("soprano_not_tonic");
        if (is(pen, {"viio", "viio7"})) reasons.push_back("leading_tone_chord");
        std::sort(reasons.begin(), reasons.end());
        if (!reasons.empty() || plants.cadenceOrder) return {"IAC", reasons, std::nullopt};
        return {"PAC", {}, std::nullopt};
    }
    if (is(pen, {"V", "V7"}) && is(fin, {"vi", "VI"})) return {"DC", {}, std::nullopt};
    if (is(pen, {"IV", "iv"}) && has(kTonic, fin.roman)) return {"PC", {}, std::nullopt};
    if (is(fin, {"V"}) && finRoot) return {"HC", {}, std::nullopt};
    std::string reason = "other";
    if (is(fin, {"V7"})) reason = "v7_final";
    else if (is(fin, {"V"})) reason = "inverted_v_final";
    else if (is(pen, {"V", "V7"}) && is(fin, {"IV", "iv"})) reason = "v_to_iv";
    return {"none", {}, reason};
}

// check_cadences (section 11).
void cadences(const Passage& p, const std::vector<Span>& spans, const Plants& plants, std::vector<PV>& out,
              std::vector<PV>& na) {
    const Voices& vs = p.voices;
    std::vector<std::int64_t> ends = p.phraseEnds;
    std::sort(ends.begin(), ends.end());
    for (std::int64_t tf : ends) {
        const Span *fin = nullptr, *pen = nullptr;
        for (const Span& s : spans)
            if (fin == nullptr && s.tick == tf) fin = &s;
        for (const Span& s : spans)
            if (pen == nullptr && s.end() == tf) pen = &s;
        if (!fin || !pen || !fin->known || !pen->known) {
            PV n = PV::object();
            n.set("rule_id", PV::str("cad.type"));
            n.set("tick", PV::integer(tf));
            n.set("reason", PV::str("unknown_chord"));
            na.push_back(n);
            continue;
        }
        const auto penBass = bassPc(vs, *pen), finBass = bassPc(vs, *fin);
        const auto top = topPitch(vs.front(), *pen, *fin);
        const Cadence c = classify(*pen, *fin, penBass, finBass, top, p.tonic, plants);
        PV ev = PV::object();
        ev.set("key", keyPV(p.tonic, p.mode));
        ev.set("penultimate", romanPV(pen->roman));
        ev.set("final", romanPV(fin->roman));
        ev.set("bass", PV::array({intOrNull(penBass), intOrNull(finBass)}));
        ev.set("top", intOrNull(top));
        PV iac = PV::array();
        for (const auto& r : c.iac) iac.arr.push_back(PV::str(r));
        ev.set("iac_reason", iac);
        ev.set("none_reason", c.none ? PV::str(*c.none) : PV::null());
        out.push_back(finding("cad.type", c.subtype, {&vs.front(), &vs.back()}, tf, "info", ev));
    }
}

// pearson (section 12.2) with CPython 3.12 sum() semantics.
double pearson(const std::vector<std::int64_t>& a, const std::vector<double>& b) {
    std::int64_t sa = 0;
    for (std::int64_t v : a) sa += v;
    const double ma = static_cast<double>(sa) / 12.0;
    const double mb = pySum(b) / 12.0;
    std::vector<double> cov, va, vb;
    for (std::size_t k = 0; k < 12; ++k) {
        const double p = static_cast<double>(a[k]) - ma, q = b[k] - mb;
        cov.push_back(p * q);
        va.push_back(p * p);
        vb.push_back(q * q);
    }
    return pySum(cov) / std::sqrt(pySum(va) * pySum(vb));
}

// estimate_key (sections 12, 12.2, 12.3, D7). The `rotation` plant rotates the profile the wrong way.
PV estimateKey(const Voices& vs, const std::string& profile, const Plants& plants) {
    PV ev = PV::object();
    ev.set("profile", PV::str(profile));
    ev.set("match", PV::str("pearson"));
    ev.set("input", PV::str("duration"));
    ev.set("key", PV::null());
    ev.set("reason", PV::null());
    ev.set("score", PV::null());
    ev.set("runner_up", PV::null());
    ev.set("margin", PV::null());
    ev.set("tied", PV::boolean(false));
    ev.set("tied_keys", PV::array());
    ev.set("bass_weight", PV::real(1.0));
    ev.set("final_root_boost", PV::null());
    ev.set("profile_status", PV::str("agreed_implementations"));
    std::vector<std::int64_t> x(12, 0);
    for (const Voice& v : vs)
        for (const Note& n : v.notes) x[static_cast<std::size_t>(pymod(n.pitch, 12))] += n.dur;
    std::int64_t total = 0;
    for (std::int64_t v : x) total += v;
    if (total == 0) {
        ev.set("reason", PV::str("empty"));
        return ev;
    }
    if (*std::max_element(x.begin(), x.end()) == *std::min_element(x.begin(), x.end())) {
        ev.set("reason", PV::str("flat_distribution"));
        return ev;
    }
    struct Score { std::int64_t tonic; std::string mode; double s; };
    std::vector<Score> scores;
    for (std::int64_t tonic = 0; tonic < 12; ++tonic)
        for (const std::string mode : {"major", "minor"}) {
            const double* prof = profile == "kk" ? (mode == "major" ? kKkMajor : kKkMinor)
                                                 : (mode == "major" ? kTemperleyMajor : kTemperleyMinor);
            std::vector<double> rotated;
            for (std::int64_t pc = 0; pc < 12; ++pc)
                rotated.push_back(prof[plants.rotation ? pymod(tonic - pc, 12) : pymod(pc - tonic, 12)]);
            scores.push_back({tonic, mode, pearson(x, rotated)});
        }
    double best = scores.front().s;
    for (const Score& s : scores) best = std::max(best, s.s);
    auto tied = [&](double s) { return std::fabs(s - best) <= kTieTolerance; };
    std::stable_sort(scores.begin(), scores.end(), [&](const Score& a, const Score& b) {
        const int ta = tied(a.s) ? 0 : 1, tb = tied(b.s) ? 0 : 1;
        if (ta != tb) return ta < tb;
        const double sa = ta == 0 ? 0.0 : -a.s, sb = tb == 0 ? 0.0 : -b.s;
        if (sa != sb) return sa < sb;
        if (a.tonic != b.tonic) return a.tonic < b.tonic;
        return (a.mode != "major") < (b.mode != "major");
    });
    std::vector<const Score*> tiedKeys;
    for (const Score& s : scores)
        if (tied(s.s)) tiedKeys.push_back(&s);
    const Score &top = scores[0], &second = scores[1];
    ev.set("key", keyPV(top.tonic, top.mode));
    ev.set("score", PV::real(round12(top.s)));
    PV runner = PV::object();
    runner.set("key", keyPV(second.tonic, second.mode));
    runner.set("score", PV::real(round12(second.s)));
    ev.set("runner_up", runner);
    ev.set("margin", PV::real(round12(top.s - second.s)));
    ev.set("tied", PV::boolean(tiedKeys.size() > 1));
    PV tk = PV::array();
    if (tiedKeys.size() > 1)
        for (const Score* s : tiedKeys) tk.arr.push_back(keyPV(s->tonic, s->mode));
    ev.set("tied_keys", tk);
    return ev;
}

PV naEntry(const std::string& rule, const std::string& reason) {
    PV n = PV::object();
    n.set("rule_id", PV::str(rule));
    n.set("tick", PV::null());
    n.set("reason", PV::str(reason));
    return n;
}

const std::string& str(const PV& o, const char* key) { return o.get(key)->s; }

// version_2_result (V7, RD-V2-6, V13, RD-V2-7).
void version2(PV& result, const JValue& data, const Voices& vs, const std::vector<PV>& offGrid, bool performed) {
    std::map<std::string, const Voice*> lines;
    for (const Voice& v : vs) lines[v.name] = &v;
    bool pop = false;
    for (const auto& [k, x] : data.obj)
        if (k == "voices") {
            const JValue& first = x.arr.front();
            const JValue* name = nullptr;
            for (const auto& [nk, nv] : first.obj)
                if (nk == "name") name = &nv;
            pop = name && name->s() == "M";
        }
    std::set<std::pair<std::int64_t, std::string>> bad;
    for (const PV& d : offGrid) bad.insert({d.get("tick")->i, d.get("voices")->arr.front().s});
    std::vector<PV> findings, diagnostics(offGrid);
    for (PV f : result.get("findings")->arr) {
        f.set("definitions_sha256", PV::str(kDefinitionsV2Sha256));
        std::vector<std::string> base;
        bool separated = false;
        for (const PV& name : f.get("voices")->arr) {
            const Voice* line = lines.at(name.s);
            base.push_back(line->base ? *line->base : name.s);
            if (line->base) separated = true;
        }
        const std::string rule = str(f, "rule_id");
        if (rule != "key.estimate" && separated) f.get("evidence")->set("separation", PV::str("sep/1"));
        if (pop && (((rule == "vl.spacing_upper" || rule == "vl.voice_crossing") &&
                     base == std::vector<std::string>{"M", "C1"}) ||
                    (rule == "vl.unresolved_leading_tone" && base == std::vector<std::string>{"M"})))
            f.set("severity", PV::str("info"));
        bool diag = false;
        if (rule != "key.estimate")
            for (const auto& b : base)
                if (bad.count({f.get("tick")->i, b})) diag = true;
        (diag ? diagnostics : findings).push_back(f);
    }
    result.set("definitions_sha256", PV::str(kDefinitionsV2Sha256));
    result.set("definitions_version", PV::integer(2));
    result.set("findings", PV::array(findings));
    if (performed) result.set("preprocessing", PV::str("pre/1"));
    if (!diagnostics.empty()) result.set("diagnostics", PV::array(diagnostics));
}

}  // namespace

PV checkPassage(const JValue& data, const std::string& profile, int version, bool performed, const Plants& plants) {
    Passage p = loadPassage(data, version, performed);
    Voices& vs = p.voices;
    // The `voice-order` plant checks the voices lowest first (the voice-leading rules only).
    Voices ordered = vs;
    if (plants.voiceOrder) std::reverse(ordered.begin(), ordered.end());
    std::vector<PV> findings, na;
    parallels(ordered, plants, findings);
    hiddenOuter(ordered, plants, findings);
    crossing(ordered, version, findings);
    spacing(ordered, findings);
    range(ordered, findings);
    if (version == 2) dimToFifth(ordered, plants, findings);
    if (vs.size() < 3) na.push_back(naEntry("vl.spacing_upper", "no_upper_pair"));
    if (p.chords.empty() || !p.hasKey) {
        const std::string reason = p.chords.empty() ? "no_chord_map" : "no_key";
        for (const char* r : {"vl.unresolved_leading_tone", "vl.unresolved_seventh", "cad.type"}) na.push_back(naEntry(r, reason));
    } else {
        const std::vector<Span> spans = chordSpans(p.chords, p.mode);
        if (version == 2) tendencyV2(p, spans, findings, na);
        else tendencyV1(p, spans, findings, na);
        if (p.phraseEnds.empty()) na.push_back(naEntry("cad.type", "no_phrase_end"));
        else cadences(p, spans, plants, findings, na);
    }
    std::vector<const Voice*> all;
    for (const Voice& v : vs) all.push_back(&v);
    findings.push_back(finding("key.estimate", std::nullopt, all, 0, "warning", estimateKey(vs, profile, plants)));
    auto tracksOf = [](const PV& f) {
        std::vector<std::int64_t> t;
        for (const PV& x : f.get("tracks")->arr) t.push_back(x.i);
        return t;
    };
    std::stable_sort(findings.begin(), findings.end(), [&](const PV& a, const PV& b) {
        const std::int64_t ta = a.get("tick")->i, tb = b.get("tick")->i;
        if (ta != tb) return ta < tb;
        if (str(a, "rule_id") != str(b, "rule_id")) return str(a, "rule_id") < str(b, "rule_id");
        const auto ka = tracksOf(a), kb = tracksOf(b);
        if (ka != kb) return ka < kb;
        const PV *sa = a.get("subtype"), *sb = b.get("subtype");
        const std::string xa = sa->kind == PV::Kind::Str ? sa->s : "", xb = sb->kind == PV::Kind::Str ? sb->s : "";
        return xa < xb;
    });
    std::stable_sort(na.begin(), na.end(), [](const PV& a, const PV& b) {
        if (str(a, "rule_id") != str(b, "rule_id")) return str(a, "rule_id") < str(b, "rule_id");
        const PV *ta = a.get("tick"), *tb = b.get("tick");
        const std::int64_t xa = ta->kind == PV::Kind::Null ? -1 : ta->i, xb = tb->kind == PV::Kind::Null ? -1 : tb->i;
        return xa < xb;
    });
    PV result = PV::object();
    result.set("schema", PV::str("mg.theory.reference_result/1"));
    result.set("passage_id", p.id);
    result.set("definitions_sha256", PV::str(kDefinitionsSha256));
    result.set("profile", PV::str(profile));
    result.set("findings", PV::array(findings));
    result.set("not_applicable", PV::array(na));
    if (version == 2) version2(result, data, vs, p.offGrid, performed);
    return result;
}

}  // namespace th
