// Bass specialist role (MG-208). See include/midigenesis/orchestration/bass_specialist.h.
// The collision rule (exact unisons and semitone interval classes below middle C) is a conservative symbolic flag
// motivated by auditory grouping and masking in orchestration (McAdams et al., S060) and voice denumerability
// (Huron, S061); the bass-kick relationship follows general groove practice (Witek et al., S020; Janata et al.,
// S025). Tolerances, thresholds and the ranking formula are original; no bass line or artist style is used.
#include "midigenesis/orchestration/bass_specialist.h"

#include <algorithm>
#include <cmath>
#include <set>

#include "midigenesis/core/owned_bars.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/theory/theory.h"
#include "specialist_util.h"

namespace mg::orch {

namespace {

double round4(double x) { return std::round(x * 10000.0) / 10000.0; }

std::string fmt2(double x) {
    std::string s = std::to_string(std::round(x * 100.0) / 100.0);
    return s.substr(0, s.find('.') + 3);
}

std::string pitchName(int p) { return theory::spellPitchClass(((p % 12) + 12) % 12, false) + std::to_string(p / 12 - 1); }

bool isDrumTrack(const Track& t) { return t.role == TrackRole::Drums || t.role == TrackRole::Percussion || t.channel == kPercussionChannel; }

struct Kick {
    std::set<Tick> ticks;
    std::string track;  // first track contributing kick notes
};

Kick kicksOf(const Composition& c, const std::string& named) {
    Kick k;
    for (const auto& t : c.tracks) {
        if (named.empty() ? !(t.role == TrackRole::Drums || t.channel == kPercussionChannel) : t.name != named) continue;
        for (const auto& n : t.notes)
            if (n.pitch == 35 || n.pitch == 36) {
                k.ticks.insert(n.start);
                if (k.track.empty()) k.track = t.name;
            }
    }
    if (!named.empty() && k.track.empty()) k.track = named;
    return k;
}

const Track* resolveBass(const Composition& c, const std::string& named) {
    if (!named.empty()) return detail::trackByName(c, named);
    for (const auto& t : c.tracks)
        if (t.role == TrackRole::Bass) return &t;
    return nullptr;
}

std::pair<int, int> registerOf(const mgl::Document& plan, const std::string& name) {
    if (const auto* ts = detail::planTrack(plan, name))
        if (auto r = detail::planRegister(*ts)) return *r;
    return {kDefaultBassLow, kDefaultBassHigh};
}

struct Measured {
    BassMeasures m;
    std::vector<BassFinding> findings;
};

// MG-2372 opt-in extras of a measure.
struct Extras {
    std::set<StableId> rubs;  // named deliberate rubs (validated)
    bool syncopated = false;
};

Tick flamWindowOf(const Composition& c) { return std::max<Tick>(1, c.timeMap.ppq() / 8); }

// MG-2372: each named rub must be a locked note of `bass` starting within the flam window of a kick but not on it.
// Returns "" or the refusal message.
std::string checkRubs(const Composition& c, const Track& bass, const Kick& kick, const std::set<StableId>& rubs) {
    const Tick w = flamWindowOf(c);
    for (StableId id : rubs) {
        const Note* n = nullptr;
        for (const auto& x : bass.notes)
            if (x.id == id) n = &x;
        const std::string tag = "deliberate rub " + std::to_string(id);
        if (!n) return tag + " is not a note of " + bass.name;
        if (!n->locked) return tag + " is not locked; lock it to keep it as a rub";
        if (kick.ticks.empty()) return tag + ": there is no kick to rub against";
        if (kick.ticks.count(n->start)) return tag + " starts on a kick, so it is aligned, not a rub";
        auto it = kick.ticks.lower_bound(n->start > w ? n->start - w : 0);
        if (it == kick.ticks.end() || *it > n->start + w) return tag + " is not within " + std::to_string(w) + " ticks of a kick";
    }
    return {};
}

// Measures the bass notes of [r0, r1) (MG-5404: an early first note counts in the bar it opens) against chords, kick, register and other tracks of `c`.
Measured measure(const Composition& c, const Track& bass, const Kick& kick, std::pair<int, int> reg, Tick r0, Tick r1, const Extras& extras = {}) {
    Measured out;
    BassMeasures& m = out.m;
    const OwnedBars range = ownedBars(c, r0, r1);
    std::vector<const Note*> notes;
    for (const auto& n : bass.notes)
        if (range.contains(n)) notes.push_back(&n);
    auto finding = [&](std::string code, FindingSeverity sev, Tick t, std::string other, std::string chord, std::vector<int> pitches, std::string text) {
        BassFinding f;
        f.code = std::move(code);
        f.severity = sev;
        f.bar = detail::barOf(c, t);
        f.track = bass.name;
        f.other = std::move(other);
        f.chord = std::move(chord);
        f.pitches = std::move(pitches);
        const Section* s = detail::sectionAtBar(c, f.bar - 1);
        f.explanation = "Bar " + std::to_string(f.bar) + (s ? " (" + s->label + ")" : "") + ", " + bass.name + ": " + text;
        out.findings.push_back(std::move(f));
    };
    if (notes.empty()) {
        finding("bass.empty", FindingSeverity::Info, r0, "", "", {}, "the bass has no notes here, so register, harmony and kick measures are 0.");
        return out;
    }
    m.notes = static_cast<int>(notes.size());
    for (const Note* n : notes) {
        if (n->pitch >= reg.first && n->pitch <= reg.second) {
            ++m.notesInRegister;
        } else {
            finding("bass.register", FindingSeverity::Warning, n->start, "", "", {n->pitch},
                    pitchName(n->pitch) + " lies outside the bass register " + pitchName(reg.first) + ".." + pitchName(reg.second) + ".");
        }
    }
    m.registerCompliance = round4(static_cast<double>(m.notesInRegister) / m.notes);
    // chord changes
    const Tick window = std::max<Tick>(1, c.timeMap.ppq() / 4);
    for (const auto& ch : c.chords) {
        if (ch.start < r0 || ch.start >= r1) continue;
        ++m.chordChanges;
        std::vector<int> pcs = ch.pitchClasses;
        int root = ch.root;
        if (auto parsed = theory::parseChordSymbol(ch.symbol); parsed.ok()) {
            pcs = parsed.value().pitchClasses();
            root = parsed.value().root;
        }
        std::vector<int> at;
        for (const Note* n : notes)
            if ((n->start <= ch.start && ch.start < n->end()) || (n->start >= ch.start && n->start < ch.start + window)) at.push_back(n->pitch);
        if (at.empty()) {
            finding("bass.no_note_at_change", FindingSeverity::Info, ch.start, "", ch.symbol, {}, "no bass note sounds at the change to " + ch.symbol + ".");
            continue;
        }
        bool tone = false, isRoot = false;
        for (int p : at) {
            const int pc = ((p % 12) + 12) % 12;
            if (std::find(pcs.begin(), pcs.end(), pc) != pcs.end()) tone = true;
            if (pc == root) isRoot = true;
        }
        if (tone) ++m.chordToneAtChange;
        if (isRoot) ++m.rootAtChange;
        if (!tone) {
            std::string ps;
            for (int p : at) ps += (ps.empty() ? "" : " ") + pitchName(p);
            finding("bass.non_chord_tone", FindingSeverity::Warning, ch.start, "", ch.symbol, at, "the bass plays " + ps + " at the change to " + ch.symbol + ", not a chord tone.");
        }
    }
    m.chordToneShare = m.chordChanges ? round4(static_cast<double>(m.chordToneAtChange) / m.chordChanges) : 0.0;
    m.rootShare = m.chordChanges ? round4(static_cast<double>(m.rootAtChange) / m.chordChanges) : 0.0;
    // kick alignment and flams
    std::set<Tick> onsets, rubOnsets;
    for (const Note* n : notes) {
        onsets.insert(n->start);
        if (extras.rubs.count(n->id)) {
            rubOnsets.insert(n->start);
            ++m.deliberateRubs;
        }
    }
    m.bassOnsets = static_cast<int>(onsets.size());
    const Tick flamWindow = flamWindowOf(c);
    if (!kick.ticks.empty()) {
        for (Tick t : onsets) {
            if (kick.ticks.count(t)) {
                ++m.alignedOnsets;
                continue;
            }
            auto it = kick.ticks.lower_bound(t > flamWindow ? t - flamWindow : 0);
            if (it != kick.ticks.end() && *it <= t + flamWindow && rubOnsets.count(t)) {
                const Tick d = *it > t ? *it - t : t - *it;
                finding("bass.deliberate_rub", FindingSeverity::Info, t, kick.track, "", {},
                        "a deliberate rub: the bass starts " + std::to_string(d) + " ticks " + (*it > t ? "before" : "after") + " a kick on " + kick.track +
                            ", locked and kept as the person asked.");
                continue;
            }
            if (it != kick.ticks.end() && *it <= t + flamWindow) {
                ++m.flams;
                const Tick d = *it > t ? *it - t : t - *it;
                finding("bass.flam", FindingSeverity::Warning, t, kick.track, "", {},
                        "the bass starts " + std::to_string(d) + " ticks " + (*it > t ? "before" : "after") + " a kick on " + kick.track +
                            " (a flam); start together or clearly apart.");
            }
        }
        m.kickAlignment = m.bassOnsets ? round4(static_cast<double>(m.alignedOnsets) / m.bassOnsets) : 0.0;
    }
    // MG-2372: syncopated kicks (off the beat of their bar) met by a bass start
    if (extras.syncopated) {
        for (Tick k : kick.ticks) {
            if (k < r0 || k >= r1) continue;
            const BarPosition bp = c.timeMap.tickToBar(k);
            const Tick beat = std::max<Tick>(1, c.timeMap.ticksPerBeat(bp.bar));
            if (bp.tickInBar % beat == 0) continue;
            ++m.syncopatedKicks;
            if (onsets.count(k)) {
                ++m.syncopatedMet;
                continue;
            }
            finding("bass.syncopated_kick_missed", FindingSeverity::Info, k, kick.track, "", {},
                    "no bass start meets the off-beat kick on " + kick.track + " here.");
        }
        if (m.syncopatedKicks) m.syncopatedAlignment = round4(static_cast<double>(m.syncopatedMet) / m.syncopatedKicks);
    }
    // low-register collisions
    for (const Note* b : notes)
        for (const auto& t : c.tracks) {
            if (t.name == bass.name || isDrumTrack(t)) continue;
            for (const auto& o : t.notes) {
                if (o.pitch >= 60 || !(o.start < b->end() && b->start < o.end())) continue;
                const int ic = std::abs(o.pitch - b->pitch) % 12;
                if (o.pitch != b->pitch && ic != 1 && ic != 11) continue;
                ++m.collisions;
                if (b->locked) ++m.lockedCollisions;
                finding("bass.collision", FindingSeverity::Warning, std::max(b->start, o.start), t.name, "", {b->pitch, o.pitch},
                        pitchName(b->pitch) + " sounds with " + pitchName(o.pitch) + " on " + t.name +
                            (o.pitch == b->pitch ? " (a low unison)" : " (a low semitone clash)") + ", which blurs the bass line.");
            }
        }
    return out;
}

BassError bad(std::string code, std::string message) { return BassError{std::move(code), std::move(message)}; }

}  // namespace

BassReview analyseBass(const Snapshot& snapshot, const BassOptions& options, const RoleContext& ctx) {
    BassReview rv;
    rv.provenance.role = kBassSpecialistRole;
    const Composition& c = snapshot.project.score;
    const Track* bass = resolveBass(c, options.bassTrack);
    if (!bass) {
        rv.error = "orch.bass.no_bass";
        rv.summary = "No bass track to review.";
        return rv;
    }
    rv.bassTrack = bass->name;
    const auto reg = registerOf(snapshot.project.plan, bass->name);
    rv.registerLow = reg.first;
    rv.registerHigh = reg.second;
    const Kick kick = kicksOf(c, options.kickTrack);
    rv.kickTrack = kick.ticks.empty() ? std::string() : kick.track;
    Extras extras;
    extras.rubs.insert(options.deliberateRubs.begin(), options.deliberateRubs.end());
    extras.syncopated = options.syncopatedKicks;
    rv.reportsRubs = !extras.rubs.empty();
    rv.reportsSyncopation = extras.syncopated;
    if (const std::string why = checkRubs(c, *bass, kick, extras.rubs); !why.empty()) {
        rv.error = "orch.bass.rub";
        rv.summary = "Refused: " + why + ".";
        return rv;
    }
    auto measured = measure(c, *bass, kick, reg, 0, std::max<Tick>(1, c.endTick() + 1), extras);
    rv.measures = measured.m;
    std::stable_sort(measured.findings.begin(), measured.findings.end(), [](const BassFinding& a, const BassFinding& b) {
        if (a.bar != b.bar) return a.bar < b.bar;
        return a.code < b.code;
    });
    if (measured.findings.size() > options.maxFindings) {
        measured.findings.resize(options.maxFindings);
        rv.truncated = true;
    }
    rv.findings = std::move(measured.findings);
    const auto& m = rv.measures;
    rv.summary = "Bass " + rv.bassTrack + ": " + std::to_string(m.notes) + " notes, register " + fmt2(m.registerCompliance) + ", chord tones at changes " +
                 fmt2(m.chordToneShare) + ", roots " + fmt2(m.rootShare) + ", kick alignment " + (m.kickAlignment < 0 ? std::string("n/a") : fmt2(m.kickAlignment)) +
                 ", " + std::to_string(m.flams) + " flams, " + std::to_string(m.collisions) + " collisions.";
    if (rv.reportsRubs || rv.reportsSyncopation) {
        rv.summary.pop_back();
        if (rv.reportsRubs) rv.summary += ", " + std::to_string(m.deliberateRubs) + " deliberate rubs";
        if (rv.reportsSyncopation)
            rv.summary += ", syncopated kicks met " + std::to_string(m.syncopatedMet) + "/" + std::to_string(m.syncopatedKicks);
        rv.summary += ".";
    }
    if (ctx.provider) {
        Json brief = Json::object();
        brief["summary"] = rv.summary;
        Json fs = Json::array();
        for (std::size_t i = 0; i < rv.findings.size() && i < 40; ++i) {
            Json o = Json::object();
            o["code"] = rv.findings[i].code;
            o["bar"] = rv.findings[i].bar;
            o["other"] = rv.findings[i].other;
            fs.push(o);
        }
        brief["findings"] = fs;
        rv.commentary = detail::providerCommentary(ctx, "bass specialist", brief, rv.provenance);
    }
    return rv;
}

Json bassReviewToJson(const BassReview& r) {
    Json j = Json::object();
    j["bass_track"] = r.bassTrack;
    j["kick_track"] = r.kickTrack;
    j["register_low"] = r.registerLow;
    j["register_high"] = r.registerHigh;
    j["error"] = r.error;
    j["summary"] = r.summary;
    j["commentary"] = r.commentary;
    j["truncated"] = r.truncated;
    j["provenance"] = provenanceToJson(r.provenance);
    Json m = Json::object();
    m["notes"] = r.measures.notes;
    m["register_compliance"] = r.measures.registerCompliance;
    m["chord_changes"] = r.measures.chordChanges;
    m["chord_tone_share"] = r.measures.chordToneShare;
    m["root_share"] = r.measures.rootShare;
    m["bass_onsets"] = r.measures.bassOnsets;
    m["aligned_onsets"] = r.measures.alignedOnsets;
    m["kick_alignment"] = r.measures.kickAlignment;
    m["flams"] = r.measures.flams;
    m["collisions"] = r.measures.collisions;
    m["locked_collisions"] = r.measures.lockedCollisions;
    if (r.reportsRubs) m["deliberate_rubs"] = r.measures.deliberateRubs;
    if (r.reportsSyncopation) {
        m["syncopated_kicks"] = r.measures.syncopatedKicks;
        m["syncopated_met"] = r.measures.syncopatedMet;
        m["syncopated_alignment"] = r.measures.syncopatedAlignment;
    }
    j["measures"] = m;
    Json fs = Json::array();
    for (const auto& f : r.findings) {
        Json o = Json::object();
        o["code"] = f.code;
        o["severity"] = findingSeverityName(f.severity);
        o["bar"] = f.bar;
        o["track"] = f.track;
        o["other"] = f.other;
        o["chord"] = f.chord;
        Json ps = Json::array();
        for (int p : f.pitches) ps.push(p);
        o["pitches"] = ps;
        o["explanation"] = f.explanation;
        fs.push(o);
    }
    j["findings"] = fs;
    return j;
}

BassResult proposeBassLines(const Snapshot& snapshot, const BassRequest& request, const RoleContext& ctx) {
    BassResult out;
    out.provenance.role = kBassSpecialistRole;
    auto fail = [&](std::string code, std::string message) {
        out.error = bad(std::move(code), std::move(message));
        return out;
    };
    const mgl::Project& base = snapshot.project;
    const Composition& c = base.score;
    if (request.candidates < 1 || request.candidates > kMaxBassCandidates) return fail("orch.bass.bad_request", "candidates must be 1..8");
    const Track* bass = resolveBass(c, request.track);
    if (!bass) return fail(request.track.empty() ? "orch.bass.no_bass" : "orch.bass.bad_request", "no bass track '" + request.track + "'");
    if (bass->role != TrackRole::Bass) return fail("orch.bass.bad_request", "track '" + bass->name + "' is not a bass track");
    const mgl::TrackStmt* ts = detail::planTrack(base.plan, bass->name);
    if (!ts) return fail("orch.bass.bad_request", "the plan has no track '" + bass->name + "'");
    const auto sections = detail::planSections(base.plan);
    const bool known = std::any_of(sections.begin(), sections.end(), [&](const detail::PlanSection& s) { return s.name == request.section; });
    const Section* sec = detail::sectionByLabel(c, request.section);
    if (!known || !sec) return fail("orch.bass.bad_request", "the plan has no section '" + request.section + "'");
    if (!request.kickTrack.empty() && !detail::trackByName(c, request.kickTrack)) return fail("orch.bass.bad_request", "no kick track '" + request.kickTrack + "'");
    if (!detail::engineIn(*ts, request.section)) return fail("orch.bass.bad_request", "track '" + bass->name + "' does not play in section '" + request.section + "'");
    if (bass->locked) return fail("orch.bass.locked", "track '" + bass->name + "' is locked; only the user may unlock it");
    if (sec->locked) return fail("orch.bass.locked", "section '" + request.section + "' is locked; only the user may unlock it");
    Extras extras;
    extras.rubs.insert(request.deliberateRubs.begin(), request.deliberateRubs.end());
    extras.syncopated = request.syncopatedKicks;
    if (const std::string why = checkRubs(c, *bass, kicksOf(c, request.kickTrack), extras.rubs); !why.empty()) return fail("orch.bass.rub", why);
    std::vector<Note> rubNotes;
    for (const auto& n : bass->notes)
        if (extras.rubs.count(n.id)) rubNotes.push_back(n);

    const auto& registry = gen::GeneratorRegistry::builtin();
    auto compatible = [](const gen::StrategyInfo& s) {
        return s.category == "bass" && std::find(s.roles.begin(), s.roles.end(), TrackRole::Bass) != s.roles.end();
    };
    std::vector<std::string> strategies;
    if (!request.strategies.empty()) {
        for (const auto& id : request.strategies) {
            auto info = registry.info(id);
            if (!info.ok() || !compatible(info.value())) return fail("orch.bass.bad_request", "strategy '" + id + "' is not a registered bass strategy");
            strategies.push_back(id);
        }
    } else {
        for (const auto& s : registry.list())
            if (compatible(s)) strategies.push_back(s.id);
        if (strategies.empty()) return fail("orch.bass.infeasible", "no bass strategy is registered");
        const std::size_t rot = static_cast<std::size_t>(ctx.seed % strategies.size());
        std::rotate(strategies.begin(), strategies.begin() + static_cast<std::ptrdiff_t>(rot), strategies.end());
    }

    const auto reg = registerOf(base.plan, bass->name);
    const Tick s0 = c.timeMap.barToTick(sec->startBar), s1 = c.timeMap.barToTick(sec->startBar + sec->bars);
    const OwnedBars own = ownedBars(c, s0, s1);  // MG-5404
    auto sectionNotes = [&](const Composition& comp) {
        std::vector<Note> v;
        if (const Track* t = detail::trackByName(comp, bass->name))
            for (const auto& n : t->notes)
                if (own.contains(n)) v.push_back(n);
        return v;
    };
    auto events = [](const std::vector<Note>& v) {
        std::set<std::pair<Tick, int>> s;
        for (const auto& n : v) s.insert({n.start, n.pitch});
        return s;
    };
    auto distance = [&](const std::vector<Note>& a, const std::vector<Note>& b) {
        const auto ea = events(a), eb = events(b);
        std::set<std::pair<Tick, int>> u = ea;
        u.insert(eb.begin(), eb.end());
        if (u.empty()) return 0.0;
        std::size_t inter = 0;
        for (const auto& x : ea) inter += eb.count(x);
        return 1.0 - static_cast<double>(inter) / static_cast<double>(u.size());
    };
    const auto current = sectionNotes(c);
    const std::string currentEngine = detail::engineIn(*ts, request.section).value_or("");
    const std::size_t maxAttempts = 4 * request.candidates;
    for (std::size_t i = 0; i < maxAttempts && out.candidates.size() < request.candidates; ++i) {
        const std::string& id = strategies[i % strategies.size()];
        const std::uint64_t seed = ctx.seed + i / strategies.size();
        BassCandidate cand;
        cand.strategy = id;
        cand.seed = seed;
        if (currentEngine != id) {
            mgl::TxOp op;
            op.kind = mgl::TxOpKind::AdjustTrack;
            op.track = bass->name;
            op.engine = id;
            cand.transaction.ops.push_back(op);
        }
        mgl::TxOp regen;
        regen.kind = mgl::TxOpKind::RegeneratePhrase;
        regen.track = bass->name;
        regen.section = request.section;
        regen.seed = seed;
        cand.transaction.ops.push_back(regen);
        const std::string tag = id + " seed " + std::to_string(seed);
        const auto dry = detail::dryRun(base, cand.transaction);
        if (!dry.ok) {
            out.dropped.push_back(tag + ": " + dry.failure);
            continue;
        }
        const Composition& rc = dry.project.score;
        cand.notes = sectionNotes(rc);
        if (cand.notes.empty()) {
            out.dropped.push_back(tag + ": no bass notes in the section");
            continue;
        }
        const Kick kick = kicksOf(rc, request.kickTrack);
        cand.measures = measure(rc, *detail::trackByName(rc, bass->name), kick, reg, s0, s1, extras).m;
        if (!rubNotes.empty()) {
            const auto& after = detail::trackByName(rc, bass->name)->notes;
            const auto lost = std::find_if(rubNotes.begin(), rubNotes.end(), [&](const Note& r) { return std::find(after.begin(), after.end(), r) == after.end(); });
            if (lost != rubNotes.end()) {
                out.dropped.push_back(tag + ": lost deliberate rub " + std::to_string(lost->id));
                continue;
            }
            for (const auto& r : rubNotes) cand.keptRubs.push_back(r.id);
            std::sort(cand.keptRubs.begin(), cand.keptRubs.end());
        }
        if (cand.measures.notesInRegister < cand.measures.notes) {
            out.dropped.push_back(tag + ": notes outside the register");
            continue;
        }
        if (cand.measures.collisions - cand.measures.lockedCollisions > 0) {
            out.dropped.push_back(tag + ": " + std::to_string(cand.measures.collisions - cand.measures.lockedCollisions) + " low-register collisions");
            continue;
        }
        cand.distanceToCurrent = round4(distance(cand.notes, current));
        if (cand.distanceToCurrent < kMinBassDistance) {
            out.dropped.push_back(tag + ": too close to the current line");
            continue;
        }
        if (std::any_of(out.candidates.begin(), out.candidates.end(), [&](const BassCandidate& o) { return distance(cand.notes, o.notes) < kMinBassDistance; })) {
            out.dropped.push_back(tag + ": too close to an earlier candidate");
            continue;
        }
        const auto& m = cand.measures;
        cand.score = round4(0.35 * m.chordToneShare + 0.15 * m.rootShare + 0.3 * (m.kickAlignment < 0 ? 0.5 : m.kickAlignment) + 0.2 / (1.0 + m.flams));
        if (extras.syncopated) cand.score = round4(0.8 * cand.score + 0.2 * (m.syncopatedAlignment < 0 ? 0.5 : m.syncopatedAlignment));
        cand.transaction.baseRevision = snapshot.contentRevision;
        cand.rationale = "bass specialist: " + bass->name + " in section " + request.section + " with " + id + " (seed " + std::to_string(seed) + "): " +
                         std::to_string(m.notes) + " notes inside " + pitchName(reg.first) + ".." + pitchName(reg.second) + ", chord tones at changes " +
                         fmt2(m.chordToneShare) + ", roots " + fmt2(m.rootShare) + ", kick alignment " + (m.kickAlignment < 0 ? std::string("n/a") : fmt2(m.kickAlignment)) +
                         ", " + std::to_string(m.flams) + " flams, no collisions of new notes" + (m.lockedCollisions ? " (" + std::to_string(m.lockedCollisions) + " on user-locked notes)" : std::string()) + ". Locked notes are kept; the engine applies to the whole track and only this section is regenerated.";
        if (!cand.keptRubs.empty()) {
            cand.rationale += " Deliberate rubs kept: " + std::to_string(cand.keptRubs.size()) + " (notes";
            for (StableId rid : cand.keptRubs) cand.rationale += " " + std::to_string(rid);
            cand.rationale += "), not counted as flams.";
        }
        if (extras.syncopated)
            cand.rationale += " Syncopated kicks met " + (m.syncopatedAlignment < 0 ? std::string("n/a") : fmt2(m.syncopatedAlignment)) + ".";
        out.candidates.push_back(std::move(cand));
    }
    for (std::size_t i = 0; i < out.candidates.size(); ++i)
        out.candidates[i].id = "bass-" + std::to_string(i + 1) + "-" + out.candidates[i].strategy + "-s" + std::to_string(out.candidates[i].seed);
    std::stable_sort(out.candidates.begin(), out.candidates.end(), [](const BassCandidate& a, const BassCandidate& b) { return a.score > b.score; });
    if (out.candidates.empty()) out.error = bad("orch.bass.infeasible", "no bass line passed the register, collision and distance checks within " + std::to_string(maxAttempts) + " attempts");
    return out;
}

ChangeRequest bassProposal(const Snapshot& snapshot, const BassCandidate& candidate) {
    ChangeRequest r = requestOn(snapshot, kBassSpecialistRole, ChangeKind::Transaction);
    r.transaction = candidate.transaction;
    r.transaction.baseRevision = snapshot.contentRevision;
    r.rationale = candidate.rationale.size() > 2000 ? candidate.rationale.substr(0, 2000) : candidate.rationale;
    return r;
}

}  // namespace mg::orch
