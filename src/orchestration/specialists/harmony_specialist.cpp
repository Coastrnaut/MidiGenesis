// Harmony specialist role (MG-206). See include/midigenesis/orchestration/harmony_specialist.h.
// Voicing rule: chord-tone completeness, root present and upper-voice spacing within an octave, the textbook
// four-part rules read through Huron's perceptual derivation (S002); movement is measured as voice-leading distance
// (Tymoczko, S014). Key context follows the preference-rule view of key and harmony (Temperley, S016); pivot chords
// for modulations are motivated by shared regions of neighbouring keys (Lerdahl, S008). Progressions come from the
// catalog's MG-227 harmonic maps. Thresholds and the ranking formula are original; no progression is copied.
#include "midigenesis/orchestration/harmony_specialist.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>

#include "midigenesis/core/random.h"
#include "midigenesis/generators/harmonic_progressions.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/generators/pipeline.h"
#include "midigenesis/mgl/harmony.h"
#include "midigenesis/mgl/timeline.h"
#include "midigenesis/theory/theory.h"
#include "specialist_util.h"

namespace mg::orch {

namespace {

using detail::barOf;

int pcOf(int p) { return ((p % 12) + 12) % 12; }

std::string keyText(const KeySignature& k) { return theory::spellPitchClass(k.tonic, theory::keyPrefersFlats(k.tonic, k.scale)) + " " + k.scale; }

KeySignature keyAtBar(const Composition& c, int bar0) {
    KeySignature k = c.key;
    for (const auto& kc : c.keyChanges)
        if (kc.bar <= bar0) k = kc.key;
    return k;
}

bool minorScale(const std::string& scale) {
    auto sc = theory::findScale(scale);
    if (!sc.ok()) return false;
    const auto& iv = sc.value().intervals;
    return std::find(iv.begin(), iv.end(), 3) != iv.end() && std::find(iv.begin(), iv.end(), 4) == iv.end();
}

// Chord symbol from root and pitch classes (theory chord qualities; triad on the root otherwise).
std::string spell(int root, const std::vector<int>& pcs, bool flats) {
    std::set<int> iv;
    for (int p : pcs) iv.insert(pcOf(p - root));
    for (const auto& q : theory::chordQualities()) {
        std::set<int> qi;
        for (int x : q.intervals) qi.insert(pcOf(x));
        if (qi == iv) {
            auto c = theory::makeChord(root, q.symbol);
            if (c.ok()) return c.value().symbol(flats);
        }
    }
    const bool minor = iv.count(3) && !iv.count(4);
    auto c = theory::makeChord(root, minor ? "m" : "");
    return c.ok() ? c.value().symbol(flats) : theory::spellPitchClass(root, flats);
}

std::string tonicSymbol(const KeySignature& k) {
    auto c = theory::makeChord(k.tonic, minorScale(k.scale) ? "m" : "");
    return c.ok() ? c.value().symbol(theory::keyPrefersFlats(k.tonic, k.scale)) : theory::spellPitchClass(k.tonic, false);
}

HarmonyError bad(std::string code, std::string message) { return HarmonyError{std::move(code), std::move(message)}; }

const mgl::HarmonyStmt* resolveHarmony(const mgl::Document& d, const std::string& requested) {
    if (!requested.empty()) {
        for (const auto& h : d.harmonies)
            if (h.name == requested) return &h;
        return nullptr;
    }
    for (const auto& s : d.sections)
        if (s.harmony)
            for (const auto& h : d.harmonies)
                if (h.name == *s.harmony) return &h;
    for (const auto& h : d.harmonies)
        if (h.name == "main") return &h;
    return d.harmonies.empty() ? nullptr : &d.harmonies.front();
}

// Expanded bars (1-based) that lie inside repeat groups.
std::set<int> groupBars(const mgl::HarmonyStmt& h) {
    std::set<int> out;
    int expanded = 0;
    for (const auto& b : h.bars) {
        if (!b.isGroup()) {
            ++expanded;
            continue;
        }
        mgl::HarmonyStmt probe;
        probe.bars = {b};
        const int n = static_cast<int>(mgl::expandHarmonyBars(probe).size());
        for (int i = 1; i <= n; ++i) out.insert(expanded + i);
        expanded += n;
    }
    return out;
}

// Top-level plain bar at 1-based expanded index (null inside groups).
mgl::HarmonyBar* plainBar(mgl::HarmonyStmt& h, int index) {
    int expanded = 0;
    for (auto& b : h.bars) {
        if (!b.isGroup()) {
            if (++expanded == index) return &b;
            continue;
        }
        mgl::HarmonyStmt probe;
        probe.bars = {b};
        expanded += static_cast<int>(mgl::expandHarmonyBars(probe).size());
        if (expanded >= index) return nullptr;
    }
    return nullptr;
}

struct HarmonyContext {
    const mgl::HarmonyStmt* stmt = nullptr;
    std::vector<std::vector<std::string>> bars;  // expanded
    std::vector<mgl::ChordSpan> spans;           // spans of this harmony
    std::map<int, std::string> keptWhy;          // harmony bar -> reason
};

std::optional<HarmonyError> buildContext(const Snapshot& s, const std::string& harmony, HarmonyContext& hc) {
    const auto& plan = s.project.plan;
    const auto& c = s.project.score;
    if (plan.harmonies.empty()) return bad("orch.harmony.no_harmony", "the plan has no harmony");
    hc.stmt = resolveHarmony(plan, harmony);
    if (!hc.stmt) return bad("orch.harmony.bad_request", "the plan has no harmony '" + harmony + "'");
    hc.bars = mgl::expandHarmonyBars(*hc.stmt);
    auto tl = mgl::buildTimeline(plan);
    if (!tl.ok()) return bad("orch.harmony.bad_request", "the plan timeline is invalid");
    const auto real = mgl::realizeHarmony(plan, *tl.timeline);
    std::map<Tick, const ChordEvent*> events;
    for (const auto& e : c.chords) events[e.start] = &e;
    const auto sections = detail::planSections(plan);
    for (const auto& sp : real.spans) {
        if (sp.harmony != hc.stmt->name) continue;
        hc.spans.push_back(sp);
        if (sp.locked) hc.keptWhy.emplace(sp.harmonyBar, "inside an MGL harmony lock range");
        if (auto it = events.find(sp.start); it != events.end() && it->second->locked)
            hc.keptWhy.emplace(sp.harmonyBar, "holds a locked chord (bar " + std::to_string(barOf(c, sp.start)) + ")");
        for (const auto& ps : sections)
            if (sp.bar >= ps.startBar && sp.bar < ps.startBar + ps.bars)
                if (const Section* sec = detail::sectionByLabel(c, ps.name); sec && sec->locked)
                    hc.keptWhy.emplace(sp.harmonyBar, "sounds in locked section " + ps.name);
    }
    for (int b : groupBars(*hc.stmt)) hc.keptWhy.emplace(b, "lies inside a repeat group");
    return std::nullopt;
}

struct TickRange {
    Tick a = 0, b = 0;
};

// Voicing checks of `tracks` (empty = every harmony-role track) for chords starting inside `ranges` (empty = all).
std::vector<VoicingCheck> checkVoicings(const mgl::Project& p, const std::set<std::string>& tracks, const std::vector<TickRange>& ranges) {
    std::vector<VoicingCheck> out;
    const Composition& c = p.score;
    for (std::size_t i = 0; i < c.chords.size(); ++i) {
        const ChordEvent& ev = c.chords[i];
        if (!ranges.empty() && std::none_of(ranges.begin(), ranges.end(), [&](const TickRange& r) { return ev.start >= r.a && ev.start < r.b; })) continue;
        const int bar0 = c.timeMap.tickToBar(ev.start).bar;
        const Tick window = std::max<Tick>(1, c.timeMap.ticksPerBeat(bar0) / 8);
        for (const auto& t : c.tracks) {
            if (t.muted || !isHarmonyRole(t.role)) continue;
            if (!tracks.empty() && !tracks.count(t.name)) continue;
            std::set<int> pitches;
            for (const auto& n : t.notes)
                if ((n.start <= ev.start && ev.start < n.end()) || (n.start > ev.start && n.start <= ev.start + window && n.start < ev.start + ev.duration))
                    pitches.insert(n.pitch);
            VoicingCheck v;
            v.chordIndex = i;
            v.bar = bar0 + 1;
            v.chord = ev.symbol;
            v.track = t.name;
            v.pitches.assign(pitches.begin(), pitches.end());
            if (v.pitches.size() < 2) {
                v.problem = "skipped (texture)";
                out.push_back(v);
                continue;
            }
            int low = 0, high = 127;
            if (const auto* ts = detail::planTrack(p.plan, t.name))
                if (auto reg = detail::planRegister(*ts)) {
                    low = reg->first;
                    high = reg->second;
                }
            std::vector<int> pcs = ev.pitchClasses;
            int root = ev.root;
            if (auto ch = theory::parseChordSymbol(ev.symbol); ch.ok()) {
                pcs = ch.value().pitchClasses();
                root = ch.value().root;
            }
            v.checked = true;
            v.problem = voicingProblem(v.pitches, root, pcs, low, high);
            v.valid = v.problem.empty();
            out.push_back(v);
        }
    }
    return out;
}

// Mean sorted-matching movement per chord change on each track.
double meanMovement(const std::vector<VoicingCheck>& vs) {
    std::map<std::string, std::vector<const VoicingCheck*>> byTrack;
    for (const auto& v : vs)
        if (v.checked) byTrack[v.track].push_back(&v);
    double total = 0;
    int changes = 0;
    for (const auto& [name, seq] : byTrack)
        for (std::size_t i = 1; i < seq.size(); ++i) {
            const auto& a = seq[i - 1]->pitches;
            const auto& b = seq[i]->pitches;
            const std::size_t m = std::min(a.size(), b.size());
            int sum = 0;
            for (std::size_t k = 0; k < m; ++k) sum += std::abs(a[k] - b[k]);
            total += sum;
            ++changes;
        }
    return changes ? total / changes : 0.0;
}

double round4(double x) { return std::round(x * 10000.0) / 10000.0; }

}  // namespace

bool isHarmonyRole(TrackRole r) { return r == TrackRole::Pad || r == TrackRole::Piano || r == TrackRole::Chords || r == TrackRole::Strings; }

std::string voicingProblem(const std::vector<int>& pitches, int root, const std::vector<int>& pcs, int low, int high) {
    std::vector<int> p = pitches;
    std::sort(p.begin(), p.end());
    p.erase(std::unique(p.begin(), p.end()), p.end());
    std::set<int> tones;
    for (int x : pcs) tones.insert(pcOf(x));
    const std::size_t need = std::min<std::size_t>(3, tones.size());
    if (p.size() < need) return "too_few_notes: " + std::to_string(p.size()) + " of " + std::to_string(need) + " required";
    std::set<int> seen;
    for (int x : p) {
        if (!tones.count(pcOf(x))) return "non_chord_tone: pitch " + std::to_string(x) + " (" + theory::spellPitchClass(pcOf(x), false) + ") is not a chord tone";
        seen.insert(pcOf(x));
    }
    if (!seen.count(pcOf(root))) return "missing_root: no " + theory::spellPitchClass(pcOf(root), false) + " sounds";
    for (std::size_t i = 2; i < p.size(); ++i)
        if (p[i] - p[i - 1] > 12)
            return "spacing: upper voices " + std::to_string(p[i - 1]) + " and " + std::to_string(p[i]) + " are " + std::to_string(p[i] - p[i - 1]) + " semitones apart";
    for (int x : p)
        if (x < low || x > high) return "register: pitch " + std::to_string(x) + " is outside " + std::to_string(low) + ".." + std::to_string(high);
    return {};
}

HarmonyReview reviewHarmonyPlan(const Snapshot& snapshot, const HarmonyReviewOptions& options, const RoleContext& ctx) {
    HarmonyReview rv;
    rv.provenance.role = kHarmonySpecialistRole;
    const Composition& c = snapshot.project.score;
    // key in force per chord: the MGL realization (modulations) when it matches the score, else score key changes
    std::map<Tick, KeySignature> spanKey;
    if (auto tl = mgl::buildTimeline(snapshot.project.plan); tl.ok()) {
        const auto real = mgl::realizeHarmony(snapshot.project.plan, *tl.timeline);
        for (const auto& sp : real.spans)
            if (!sp.key.tonic.empty())
                if (auto pc = theory::pitchClassFromName(sp.key.tonic); pc.ok()) spanKey[sp.start] = KeySignature{pc.value(), sp.key.mode};
    }
    std::vector<KeySignature> keys;
    for (std::size_t i = 0; i < c.chords.size(); ++i) {
        const auto& ev = c.chords[i];
        const int bar0 = c.timeMap.tickToBar(ev.start).bar;
        auto it = spanKey.find(ev.start);
        keys.push_back(it != spanKey.end() ? it->second : keyAtBar(c, bar0));
        HarmonyChord h;
        h.index = i;
        h.bar = bar0 + 1;
        h.chord = ev.symbol;
        const Section* s = detail::sectionAtBar(c, bar0);
        h.section = s ? s->label : "";
        h.key = keyText(keys.back());
        h.locked = ev.locked || (s && s->locked);
        rv.chords.push_back(h);
    }
    rv.voicings = checkVoicings(snapshot.project, {}, {});
    for (const auto& v : rv.voicings) {
        if (!v.checked) continue;
        ++rv.voicingsChecked;
        if (v.valid) ++rv.voicingsValid;
    }
    auto add = [&](HarmonyFinding f) {
        if (rv.findings.size() >= options.maxFindings) {
            rv.truncated = true;
            return;
        }
        rv.findings.push_back(std::move(f));
    };
    for (const auto& v : rv.voicings) {
        if (!v.checked || v.valid) continue;
        HarmonyFinding f;
        f.code = "harmony.voicing_invalid";
        f.severity = FindingSeverity::Warning;
        f.bar = v.bar;
        f.chordIndex = v.chordIndex;
        f.chord = v.chord;
        f.track = v.track;
        f.section = rv.chords[v.chordIndex].section;
        f.locked = rv.chords[v.chordIndex].locked;
        std::string ps;
        for (std::size_t k = 0; k < v.pitches.size(); ++k) ps += (k ? " " : "") + std::to_string(v.pitches[k]);
        f.explanation = "Bar " + std::to_string(v.bar) + (f.section.empty() ? "" : " (" + f.section + ")") + ": " + v.chord + " on " + v.track + " sounds [" + ps +
                        "], an invalid voicing (" + v.problem + ")." + (f.locked ? " The chord is locked." : "");
        add(f);
    }
    for (const auto& s : c.sections) {
        HarmonicRhythm hr;
        hr.section = s.label;
        hr.bars = s.bars;
        std::string prev;
        std::size_t first = c.chords.size();
        for (std::size_t i = 0; i < c.chords.size(); ++i) {
            const int b0 = rv.chords[i].bar - 1;
            if (b0 < s.startBar || b0 >= s.startBar + s.bars) continue;
            if (first == c.chords.size()) first = i;
            if (hr.changes == 0 || c.chords[i].symbol != prev) ++hr.changes;
            prev = c.chords[i].symbol;
        }
        hr.changesPerBar = s.bars > 0 ? static_cast<double>(hr.changes) / s.bars : 0.0;
        rv.rhythm.push_back(hr);
        if (s.bars <= 0 || first == c.chords.size()) continue;
        const bool fast = hr.changesPerBar > options.fastChangesPerBar, slow = hr.changesPerBar < options.slowChangesPerBar;
        if (!fast && !slow) continue;
        HarmonyFinding f;
        f.code = fast ? "harmony.rhythm_fast" : "harmony.rhythm_slow";
        f.bar = s.startBar + 1;
        f.chordIndex = first;
        f.chord = c.chords[first].symbol;
        f.section = s.label;
        f.locked = s.locked;
        f.explanation = "Section " + s.label + " (bar " + std::to_string(s.startBar + 1) + ", " + std::to_string(s.bars) + " bars) changes chord " + std::to_string(hr.changes) +
                        " times, " + std::to_string(hr.changesPerBar).substr(0, 4) + " per bar: " +
                        (fast ? "a fast harmonic rhythm that may blur the harmony." : "a slow harmonic rhythm; intentional for drones, otherwise consider more changes.");
        add(f);
    }
    for (std::size_t i = 1; i < keys.size(); ++i) {
        if (keys[i] == keys[i - 1]) continue;
        rv.keyChanges.push_back(rv.chords[i].key + "@" + std::to_string(rv.chords[i].bar));
        HarmonyFinding f;
        f.code = "harmony.key_change";
        f.bar = rv.chords[i].bar;
        f.chordIndex = i;
        f.chord = c.chords[i].symbol;
        f.section = rv.chords[i].section;
        f.locked = rv.chords[i].locked;
        f.explanation = "Bar " + std::to_string(f.bar) + ": the key changes from " + rv.chords[i - 1].key + " to " + rv.chords[i].key + " at " + f.chord + ".";
        add(f);
    }
    std::stable_sort(rv.findings.begin(), rv.findings.end(), [](const HarmonyFinding& a, const HarmonyFinding& b) {
        if (a.bar != b.bar) return a.bar < b.bar;
        if (a.chordIndex != b.chordIndex) return a.chordIndex < b.chordIndex;
        return a.code < b.code;
    });
    rv.summary = "Reviewed " + std::to_string(c.chords.size()) + " chords in " + std::to_string(c.sections.size()) + " sections: " + std::to_string(rv.voicingsValid) +
                 " of " + std::to_string(rv.voicingsChecked) + " checked voicings valid, " + std::to_string(rv.keyChanges.size()) + " key changes, " +
                 std::to_string(rv.findings.size()) + " findings.";
    if (ctx.provider) {
        Json brief = Json::object();
        brief["summary"] = rv.summary;
        Json fs = Json::array();
        for (std::size_t i = 0; i < rv.findings.size() && i < 40; ++i) {
            Json o = Json::object();
            o["code"] = rv.findings[i].code;
            o["bar"] = rv.findings[i].bar;
            o["chord"] = rv.findings[i].chord;
            o["track"] = rv.findings[i].track;
            fs.push(o);
        }
        brief["findings"] = fs;
        rv.commentary = detail::providerCommentary(ctx, "harmony specialist", brief, rv.provenance);
    }
    return rv;
}

Json harmonyReviewToJson(const HarmonyReview& r) {
    Json j = Json::object();
    j["summary"] = r.summary;
    j["commentary"] = r.commentary;
    j["voicings_checked"] = r.voicingsChecked;
    j["voicings_valid"] = r.voicingsValid;
    j["truncated"] = r.truncated;
    j["provenance"] = provenanceToJson(r.provenance);
    Json ks = Json::array();
    for (const auto& k : r.keyChanges) ks.push(k);
    j["key_changes"] = ks;
    Json rh = Json::array();
    for (const auto& h : r.rhythm) {
        Json o = Json::object();
        o["section"] = h.section;
        o["bars"] = h.bars;
        o["changes"] = h.changes;
        o["changes_per_bar"] = h.changesPerBar;
        rh.push(o);
    }
    j["harmonic_rhythm"] = rh;
    Json vs = Json::array();
    for (const auto& v : r.voicings) {
        Json o = Json::object();
        o["chord_index"] = static_cast<std::uint64_t>(v.chordIndex);
        o["bar"] = v.bar;
        o["chord"] = v.chord;
        o["track"] = v.track;
        Json ps = Json::array();
        for (int p : v.pitches) ps.push(p);
        o["pitches"] = ps;
        o["checked"] = v.checked;
        o["valid"] = v.valid;
        o["problem"] = v.problem;
        vs.push(o);
    }
    j["voicings"] = vs;
    Json fs = Json::array();
    for (const auto& f : r.findings) {
        Json o = Json::object();
        o["code"] = f.code;
        o["severity"] = findingSeverityName(f.severity);
        o["bar"] = f.bar;
        o["chord_index"] = static_cast<std::uint64_t>(f.chordIndex);
        o["chord"] = f.chord;
        o["track"] = f.track;
        o["section"] = f.section;
        o["explanation"] = f.explanation;
        o["locked"] = f.locked;
        fs.push(o);
    }
    j["findings"] = fs;
    return j;
}

HarmonyPlanResult planProgressions(const Snapshot& snapshot, const HarmonyRequest& request, const RoleContext& ctx) {
    HarmonyPlanResult out;
    out.provenance.role = kHarmonySpecialistRole;
    if (request.candidates < 1 || request.candidates > kMaxHarmonyCandidates) {
        out.error = bad("orch.harmony.bad_request", "candidates must be 1..8");
        return out;
    }
    if (request.chordsPerBar < 1 || request.chordsPerBar > 2) {
        out.error = bad("orch.harmony.bad_request", "chords per bar must be 1 or 2");
        return out;
    }
    const auto& registry = gen::GeneratorRegistry::builtin();
    if (!request.engine.empty()) {
        auto info = registry.info(request.engine);
        if (!info.ok() || !(info.value().category == "voice_leading" || info.value().category == "progression" || info.value().category == "texture")) {
            out.error = bad("orch.harmony.bad_request", "engine '" + request.engine + "' is not a registered voice-leading, progression or texture strategy");
            return out;
        }
    }
    HarmonyContext hc;
    if (auto e = buildContext(snapshot, request.harmony, hc)) {
        out.error = *e;
        return out;
    }
    const int n = static_cast<int>(hc.bars.size());
    if (static_cast<int>(hc.keptWhy.size()) >= n) {
        out.error = bad("orch.harmony.all_locked", "every bar of harmony '" + hc.stmt->name + "' is locked or cannot be revised");
        return out;
    }
    const mgl::Project& base = snapshot.project;
    const Composition& c = base.score;
    const KeySignature key = c.key;
    const bool flats = theory::keyPrefersFlats(key.tonic, key.scale);
    const auto sections = detail::planSections(base.plan);

    std::vector<gen::StrategyInfo> strategies;
    for (const auto& s : registry.list())
        if (s.id.rfind("hp_", 0) == 0) strategies.push_back(s);
    if (strategies.empty()) {
        out.error = bad("orch.harmony.infeasible", "no harmonic-progression strategy is registered");
        return out;
    }
    const std::size_t rot = static_cast<std::size_t>(ctx.seed % strategies.size());
    std::rotate(strategies.begin(), strategies.begin() + static_cast<std::ptrdiff_t>(rot), strategies.end());
    const std::size_t maxTries = std::min<std::size_t>(strategies.size(), 2 * request.candidates);

    std::set<std::vector<std::vector<std::string>>> seen = {hc.bars};
    std::vector<int> kept;
    for (const auto& [b, why] : hc.keptWhy) kept.push_back(b);
    std::string keptText;
    for (const auto& [b, why] : hc.keptWhy) keptText += (keptText.empty() ? "" : "; ") + std::string("bar ") + std::to_string(b) + " kept: " + why;

    for (std::size_t t = 0; t < maxTries; ++t) {
        const auto& info = strategies[t];
        gen::StrategyInput in;
        in.ctx = gen::contextFromComposition(c);
        in.ctx.key = key;
        in.role = TrackRole::Chords;
        in.startBar = 0;
        in.bars = n * request.chordsPerBar;
        in.low = 48;
        in.high = 72;
        for (const auto& p : info.params) in.params[p.name] = p.def;
        RandomStream rng = RandomStream(ctx.seed).substream(info.id);
        auto map = gen::prog::harmonicMap(info.id, in, rng);
        if (!map.ok()) {
            out.dropped.push_back(info.id + ": " + map.error().message);
            continue;
        }
        const auto& spans = map.value();
        if (static_cast<int>(spans.size()) < n * request.chordsPerBar) {
            out.dropped.push_back(info.id + ": map shorter than the harmony");
            continue;
        }
        HarmonyCandidate cand;
        cand.strategy = info.id;
        cand.bars = hc.bars;
        for (int k = 0; k < n; ++k) {
            if (hc.keptWhy.count(k + 1)) continue;
            std::vector<std::string> items;
            for (int j = 0; j < request.chordsPerBar; ++j) {
                const auto& sp = spans[static_cast<std::size_t>(k * request.chordsPerBar + j)];
                items.push_back(spell(sp.root, sp.pcs, flats));
            }
            cand.bars[static_cast<std::size_t>(k)] = items;
        }
        if (!hc.keptWhy.count(n)) cand.bars.back().back() = tonicSymbol(key);
        for (int k = 0; k < n; ++k)
            if (cand.bars[static_cast<std::size_t>(k)] != hc.bars[static_cast<std::size_t>(k)]) cand.changedBars.push_back(k + 1);
        if (cand.changedBars.empty() || !seen.insert(cand.bars).second) {
            out.dropped.push_back(info.id + ": duplicate of the current or an earlier progression");
            continue;
        }
        cand.keptBars = kept;
        if (auto last = theory::parseChordSymbol(cand.bars.back().back()); last.ok()) cand.tonicEnding = last.value().root == key.tonic;

        // transaction: chord revisions, optional engine change, regeneration of harmony tracks over affected sections
        for (int b : cand.changedBars) {
            mgl::TxOp op;
            op.kind = mgl::TxOpKind::ReviseChord;
            op.harmony = hc.stmt->name;
            op.bar = b;
            op.chords = cand.bars[static_cast<std::size_t>(b - 1)];
            cand.transaction.ops.push_back(op);
        }
        std::vector<TickRange> ranges;
        std::set<std::string> affected;
        for (const auto& sp : hc.spans)
            if (std::find(cand.changedBars.begin(), cand.changedBars.end(), sp.harmonyBar) != cand.changedBars.end()) {
                ranges.push_back({sp.start, sp.end});
                for (const auto& ps : sections)
                    if (sp.bar >= ps.startBar && sp.bar < ps.startBar + ps.bars) affected.insert(ps.name);
            }
        std::vector<std::string> notes;
        std::set<std::string> regenTracks;
        for (const auto& ts : base.plan.tracks) {
            const Track* st = detail::trackByName(c, ts.name);
            if (!st || !isHarmonyRole(st->role)) continue;
            if (st->locked) {
                notes.push_back(ts.name + " left out: the track is locked");
                continue;
            }
            std::vector<mgl::TxOp> regen;
            for (const auto& ps : sections) {
                if (!affected.count(ps.name)) continue;
                auto eng = detail::engineIn(ts, ps.name);
                if (!eng) continue;
                if (!request.engine.empty() ? false : eng->empty()) continue;
                if (const Section* sec = detail::sectionByLabel(c, ps.name); sec && sec->locked) {
                    notes.push_back(ts.name + " not regenerated in locked section " + ps.name);
                    continue;
                }
                mgl::TxOp op;
                op.kind = mgl::TxOpKind::RegeneratePhrase;
                op.track = ts.name;
                op.section = ps.name;
                op.seed = ctx.seed;
                regen.push_back(op);
                cand.regenerated.push_back(ts.name + "@" + ps.name);
            }
            if (regen.empty()) continue;
            if (!request.engine.empty() && ts.engine.value_or("") != request.engine) {
                mgl::TxOp op;
                op.kind = mgl::TxOpKind::AdjustTrack;
                op.track = ts.name;
                op.engine = request.engine;
                cand.transaction.ops.push_back(op);
            }
            for (auto& op : regen) cand.transaction.ops.push_back(op);
            regenTracks.insert(ts.name);
        }
        const auto dry = detail::dryRun(base, cand.transaction);
        if (!dry.ok) {
            out.dropped.push_back(info.id + ": " + dry.failure);
            continue;
        }
        cand.transaction.baseRevision = snapshot.contentRevision;
        // chords of the result inside the affected ranges, on the regenerated tracks (all harmony tracks if none)
        const auto checks = checkVoicings(dry.project, regenTracks, ranges);
        for (const auto& v : checks) {
            if (!v.checked) continue;
            ++cand.voicingsChecked;
            if (v.valid) ++cand.voicingsValid;
        }
        cand.movement = round4(meanMovement(checks));
        const double share = cand.voicingsChecked ? static_cast<double>(cand.voicingsValid) / cand.voicingsChecked : 1.0;
        cand.score = round4(0.6 * share + 0.2 * std::clamp(1.0 - cand.movement / 12.0, 0.0, 1.0) + 0.2 * (cand.tonicEnding ? 1.0 : 0.0));
        std::string changed;
        for (int b : cand.changedBars) {
            std::string items;
            for (const auto& x : cand.bars[static_cast<std::size_t>(b - 1)]) items += (items.empty() ? "" : " ") + x;
            changed += (changed.empty() ? "" : ", ") + std::string("bar ") + std::to_string(b) + " -> " + items;
        }
        cand.rationale = "harmony specialist (" + info.id + "): " + changed + ". Voicings valid " + std::to_string(cand.voicingsValid) + "/" +
                         std::to_string(cand.voicingsChecked) + (cand.voicingsChecked ? "" : " (no block voicings to check)") + ".";
        if (!keptText.empty()) cand.rationale += " " + keptText + ".";
        for (const auto& note : notes) cand.rationale += " " + note + ".";
        if (cand.rationale.size() > 2000) cand.rationale.resize(2000);
        out.candidates.push_back(std::move(cand));
    }
    for (std::size_t i = 0; i < out.candidates.size(); ++i) out.candidates[i].id = "harmony-" + std::to_string(i + 1) + "-" + out.candidates[i].strategy;
    std::stable_sort(out.candidates.begin(), out.candidates.end(), [](const HarmonyCandidate& a, const HarmonyCandidate& b) {
        const bool av = a.voicingsValid == a.voicingsChecked, bv = b.voicingsValid == b.voicingsChecked;
        if (av != bv) return av;
        if (a.score != b.score) return a.score > b.score;
        return a.id < b.id;
    });
    if (out.candidates.size() > request.candidates) out.candidates.resize(request.candidates);
    if (out.candidates.empty()) out.error = bad("orch.harmony.infeasible", "no strategy produced a usable progression");
    return out;
}

ChangeRequest harmonyProposal(const Snapshot& snapshot, const HarmonyCandidate& candidate) {
    ChangeRequest r = requestOn(snapshot, kHarmonySpecialistRole, ChangeKind::Transaction);
    r.transaction = candidate.transaction;
    r.transaction.baseRevision = snapshot.contentRevision;
    r.rationale = candidate.rationale;
    return r;
}

ModulationResult modulationProposal(const Snapshot& snapshot, const ModulationRequest& request) {
    ModulationResult out;
    static const std::set<std::string> kVoicings = {"close", "open", "drop2", "drop3", "spread"};
    if (!request.voicing.empty() && !kVoicings.count(request.voicing)) {
        out.error = bad("orch.harmony.bad_request", "voicing style must be close, open, drop2, drop3 or spread");
        return out;
    }
    if (request.target.tonic < 0 || request.target.tonic > 11 || !theory::findScale(request.target.scale).ok()) {
        out.error = bad("orch.harmony.bad_request", "unknown target key");
        return out;
    }
    HarmonyContext hc;
    if (auto e = buildContext(snapshot, request.harmony, hc)) {
        out.error = *e;
        return out;
    }
    const int n = static_cast<int>(hc.bars.size());
    if (request.bar < 2 || request.bar > n) {
        out.error = bad("orch.harmony.bad_request", "the modulation bar must be 2.." + std::to_string(n) + " of harmony '" + hc.stmt->name + "'");
        return out;
    }
    const KeySignature from = snapshot.project.score.key;
    const KeySignature& to = request.target;
    const bool toFlats = theory::keyPrefersFlats(to.tonic, to.scale);
    auto plan = theory::planModulation(from, to);
    out.method = plan.ok() ? plan.value().method : "direct";
    out.pivot = plan.ok() ? plan.value().pivot : "";
    mgl::Document doc = snapshot.project.plan;
    mgl::HarmonyStmt* h = nullptr;
    for (auto& x : doc.harmonies)
        if (x.name == hc.stmt->name) h = &x;
    if (!h) {
        out.error = bad("orch.harmony.bad_request", "harmony not found");
        return out;
    }
    std::erase_if(h->modulations, [&](const mgl::Modulation& m) { return m.bar == request.bar; });
    mgl::Modulation m;
    m.tonic = theory::spellPitchClass(to.tonic, toFlats);
    m.mode = to.scale;
    m.bar = request.bar;
    h->modulations.push_back(m);
    std::sort(h->modulations.begin(), h->modulations.end(), [](const mgl::Modulation& a, const mgl::Modulation& b) { return a.bar < b.bar; });
    if (!request.voicing.empty()) h->voicing = request.voicing;
    std::vector<std::pair<int, std::string>> edits;
    if (!out.pivot.empty()) edits.push_back({request.bar - 1, out.pivot});
    auto dom = theory::makeChord((to.tonic + 7) % 12, "");
    if (dom.ok()) edits.push_back({request.bar, dom.value().symbol(toFlats)});
    if (request.bar + 1 <= n) edits.push_back({request.bar + 1, tonicSymbol(to)});
    std::string why = "harmony specialist: modulate harmony " + hc.stmt->name + " to " + keyText(to) + " at its bar " + std::to_string(request.bar) + " (" + out.method +
                      (out.pivot.empty() ? "" : ", pivot " + out.pivot) + ")";
    for (const auto& [bar, sym] : edits) {
        if (auto it = hc.keptWhy.find(bar); it != hc.keptWhy.end()) {
            out.keptBars.push_back(bar);
            why += "; bar " + std::to_string(bar) + " kept (" + it->second + ")";
            continue;
        }
        mgl::HarmonyBar* hb = plainBar(*h, bar);
        if (!hb) continue;
        if (hb->chords != std::vector<std::string>{sym}) {
            hb->chords = {sym};
            out.changedBars.push_back(bar);
            why += "; bar " + std::to_string(bar) + " -> " + sym;
        }
    }
    if (!request.voicing.empty()) why += "; voicing " + request.voicing;
    if (why.size() > 2000) why.resize(2000);
    ChangeRequest r = requestOn(snapshot, kHarmonySpecialistRole, ChangeKind::PlanRevision);
    r.plan = doc;
    r.rationale = why;
    out.proposal = r;
    return out;
}

}  // namespace mg::orch
