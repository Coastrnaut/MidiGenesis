// Orchestrator role (MG-211). See include/midigenesis/orchestration/orchestrator.h.
// Instrument ranges, polyphony and articulations come from the project's MG-030 instrument table (playable estimates,
// not verified against an orchestration treatise). Layer grouping, register masking and doubling as fusion of
// coincident onsets follow the orchestral grouping principles of S060 (McAdams et al.) and auditory streaming (S002,
// Huron); thresholds are original defaults, not perceptual measurements. Candidates come only from the registered
// orchestration-texture, instrument-idiom and voice-leading strategies; no recording or artist style is used.
#include "midigenesis/orchestration/orchestrator.h"

#include <algorithm>
#include <cmath>
#include <set>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/core/owned_bars.h"
#include "midigenesis/core/preview_sound.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/mgl/arrangement.h"
#include "midigenesis/theory/low_tuning.h"
#include "midigenesis/theory/theory.h"
#include "specialists/specialist_util.h"

namespace mg::orch {

namespace {

double round4(double x) { return std::round(x * 10000.0) / 10000.0; }

std::string fmt1(double x) {
    std::string s = std::to_string(std::round(x * 10.0) / 10.0);
    return s.substr(0, s.find('.') + 2);
}

bool isRhythm(const Track& t) { return t.role == TrackRole::Drums || t.role == TrackRole::Percussion || t.channel == kPercussionChannel; }

OrcAssignment fromProfile(const Track& t, const theory::InstrumentProfile& p, std::string source) {
    OrcAssignment a;
    a.track = t.name;
    a.layer = orchestraLayer(t);
    a.instrument = p.name;
    a.program = p.program;
    a.low = p.low;
    a.high = p.high;
    a.maxPolyphony = p.maxPolyphony;
    a.articulations = p.articulations;
    a.source = std::move(source);
    return a;
}

double medianOf(std::vector<int> v) {
    if (v.empty()) return 0;
    std::sort(v.begin(), v.end());
    const std::size_t n = v.size();
    return n % 2 ? v[n / 2] : (v[n / 2 - 1] + v[n / 2]) / 2.0;
}

std::vector<const Note*> startingIn(const Track& t, Tick s0, Tick s1) {
    std::vector<const Note*> v;
    for (const auto& n : t.notes)
        if (n.start >= s0 && n.start < s1) v.push_back(&n);
    return v;
}

std::string articulationWord(Articulation a) {
    switch (a) {
        case Articulation::Normal: return "normal";
        case Articulation::Staccato: return "staccato";
        case Articulation::Legato: return "legato";
        case Articulation::Accent: return "accent";
        case Articulation::Tenuto: return "tenuto";
        case Articulation::Marcato: return "marcato";
    }
    return "normal";
}

struct Ctx {
    const Composition& c;
    std::vector<OrcFinding>* out;
    void add(std::string code, FindingSeverity sev, Tick tick, const std::string& section, std::vector<std::string> tracks, int pitch, std::string text) const {
        OrcFinding f;
        f.code = std::move(code);
        f.severity = sev;
        f.bar = detail::barOf(c, tick);
        f.section = section;
        f.tracks = std::move(tracks);
        f.tick = tick;
        f.pitch = pitch;
        std::string names;
        for (const auto& t : f.tracks) names += (names.empty() ? "" : ", ") + t;
        f.explanation = "Bar " + std::to_string(f.bar) + (section.empty() ? "" : " (" + section + ")") + ", " + names + ": " + text;
        out->push_back(std::move(f));
    }
};

std::string sectionNameAt(const Composition& c, Tick t) {
    const Section* s = detail::sectionAtBar(c, detail::barOf(c, t) - 1);
    return s ? s->label : std::string();
}

// Range, polyphony and articulation findings for the notes of `t` starting in [s0, s1) (spec Clarifications); with `own` only for the
// notes that belong to these bars (MG-5404).
void instrumentFindings(const Composition& c, const Track& t, const OrcAssignment& a, Tick s0, Tick s1, std::vector<OrcFinding>& out,
                        const OwnedBars* own = nullptr) {
    if (a.layer == OrcLayer::Rhythm) return;
    Ctx ctx{c, &out};
    std::set<Tick> polyReported;
    for (const Note* n : startingIn(t, own ? std::max<Tick>(0, s0 - kMaxEarlyTicks) : s0, s1)) {
        if (own && !own->contains(*n)) continue;
        const std::string sec = sectionNameAt(c, n->start);
        if (n->pitch < a.low || n->pitch > a.high)
            ctx.add("orc.range", FindingSeverity::Warning, n->start, sec, {t.name}, n->pitch,
                    "pitch " + std::to_string(n->pitch) + " is outside the " + a.instrument + " range " + std::to_string(a.low) + ".." + std::to_string(a.high) + ".");
        if (std::find(a.articulations.begin(), a.articulations.end(), n->articulation) == a.articulations.end())
            ctx.add("orc.articulation", FindingSeverity::Warning, n->start, sec, {t.name}, n->pitch,
                    "articulation " + articulationWord(n->articulation) + " is not supported by " + a.instrument + ".");
        if (polyReported.count(n->start)) continue;
        int sounding = 0;
        for (const auto& m : t.notes) sounding += (m.start <= n->start && m.end() > n->start) ? 1 : 0;
        if (sounding > a.maxPolyphony) {
            polyReported.insert(n->start);
            ctx.add("orc.polyphony", FindingSeverity::Warning, n->start, sec, {t.name}, -1,
                    std::to_string(sounding) + " notes sound at once; " + a.instrument + " plays at most " + std::to_string(a.maxPolyphony) + ".");
        }
    }
}

// Balance, texture, crowding, missing foreground, masking and doubling of one section. With `own` only the notes that belong to its bars count:
// a part that opens the next section a little early does not play in this one (MG-5404).
OrcSection sectionReview(const Composition& c, const Section& s, const std::vector<OrcAssignment>& assigned, std::vector<OrcFinding>& out,
                         const OwnedBars* own = nullptr) {
    OrcSection r;
    r.section = s.label;
    r.firstBar = s.startBar + 1;
    const Tick s0 = c.timeMap.barToTick(s.startBar), s1 = c.timeMap.barToTick(s.startBar + s.bars);
    Ctx ctx{c, &out};
    struct Active { const Track* t; OrcLayer layer; std::vector<const Note*> notes; double median; };
    std::vector<Active> act;
    for (std::size_t i = 0; i < c.tracks.size(); ++i) {
        const Track& t = c.tracks[i];
        auto notes = startingIn(t, own ? std::max<Tick>(0, s0 - kMaxEarlyTicks) : s0, s1);
        if (own) std::erase_if(notes, [&](const Note* n) { return !own->contains(*n); });
        if (notes.empty()) continue;
        std::vector<int> ps;
        for (const Note* n : notes) ps.push_back(n->pitch);
        act.push_back({&t, assigned[i].layer, notes, medianOf(ps)});
        r.active.push_back(t.name);
        switch (assigned[i].layer) {
            case OrcLayer::Foreground: ++r.foreground; break;
            case OrcLayer::Harmony: ++r.harmony; break;
            case OrcLayer::Bass: ++r.bass; break;
            case OrcLayer::Rhythm: ++r.rhythm; break;
        }
    }
    std::vector<const Note*> pitched;
    for (const auto& a : act)
        if (a.layer != OrcLayer::Rhythm)
            for (const auto& n : a.t->notes)
                if (n.start < s1 && n.end() > s0) pitched.push_back(&n);
    for (const auto& a : act) {
        if (a.layer == OrcLayer::Rhythm) continue;
        for (const Note* n : a.notes) {
            int k = 0;
            for (const Note* m : pitched) k += (m->start <= n->start && m->end() > n->start) ? 1 : 0;
            r.maxVoices = std::max(r.maxVoices, k);
            r.lowest = r.lowest == 0 ? n->pitch : std::min(r.lowest, n->pitch);
            r.highest = std::max(r.highest, n->pitch);
        }
    }
    std::vector<std::string> fg, pitchedNames;
    for (const auto& a : act) {
        if (a.layer == OrcLayer::Foreground) fg.push_back(a.t->name);
        if (a.layer != OrcLayer::Rhythm) pitchedNames.push_back(a.t->name);
    }
    if (static_cast<int>(fg.size()) > kMaxForeground)
        ctx.add("orc.crowded_foreground", FindingSeverity::Warning, s0, s.label, fg,
                -1, std::to_string(fg.size()) + " foreground tracks play at once (at most " + std::to_string(kMaxForeground) + " keep the melody clear).");
    if (fg.empty() && pitchedNames.size() >= 2)
        ctx.add("orc.no_foreground", FindingSeverity::Info, s0, s.label, pitchedNames, -1, "no foreground (lead, winds or brass) track is active in the section.");
    for (const auto& f : act) {
        if (f.layer != OrcLayer::Foreground) continue;
        for (const auto& a : act) {
            if (a.layer != OrcLayer::Harmony && a.layer != OrcLayer::Bass) continue;
            if (std::abs(a.median - f.median) <= kMaskingSemitones)
                ctx.add("orc.masking", FindingSeverity::Warning, s0, s.label, {a.t->name, f.t->name}, -1,
                        a.t->name + " (median " + fmt1(a.median) + ") sits within " + std::to_string(kMaskingSemitones) + " semitones of the foreground " +
                            f.t->name + " (median " + fmt1(f.median) + ").");
        }
    }
    for (std::size_t i = 0; i < act.size(); ++i)
        for (std::size_t j = i + 1; j < act.size(); ++j) {
            if (act[i].layer == OrcLayer::Rhythm || act[j].layer == OrcLayer::Rhythm) continue;
            const auto& small = act[i].notes.size() <= act[j].notes.size() ? act[i] : act[j];
            const auto& large = &small == &act[i] ? act[j] : act[i];
            if (static_cast<int>(small.notes.size()) < kDoublingMinNotes) continue;
            std::size_t hit = 0;
            for (const Note* n : small.notes)
                hit += std::any_of(large.notes.begin(), large.notes.end(), [&](const Note* m) { return m->start == n->start && m->pitch % 12 == n->pitch % 12; }) ? 1 : 0;
            const double share = static_cast<double>(hit) / static_cast<double>(small.notes.size());
            if (share >= kDoublingShare)
                ctx.add("orc.doubling", FindingSeverity::Info, s0, s.label, {act[i].t->name, act[j].t->name}, -1,
                        fmt1(share * 100) + "% of the notes of " + small.t->name + " double " + large.t->name + " at the unison or octave.");
        }
    return r;
}

std::vector<OrcAssignment> assignAll(const mgl::Project& p) {
    std::vector<OrcAssignment> v;
    for (const auto& t : p.score.tracks) v.push_back(resolveInstrument(p.plan, t));
    return v;
}

OrcError bad(std::string code, std::string message) { return OrcError{std::move(code), std::move(message)}; }

bool involves(const OrcFinding& f, const std::string& t) { return std::find(f.tracks.begin(), f.tracks.end(), t) != f.tracks.end(); }

}  // namespace

std::string orchestraLayerName(OrcLayer layer) {
    switch (layer) {
        case OrcLayer::Foreground: return "foreground";
        case OrcLayer::Harmony: return "harmony";
        case OrcLayer::Bass: return "bass";
        case OrcLayer::Rhythm: return "rhythm";
    }
    return "harmony";
}

OrcLayer orchestraLayer(const Track& t) {
    if (isRhythm(t)) return OrcLayer::Rhythm;
    switch (t.role) {
        case TrackRole::Lead:
        case TrackRole::Winds:
        case TrackRole::Brass: return OrcLayer::Foreground;
        case TrackRole::Bass: return OrcLayer::Bass;
        default: return OrcLayer::Harmony;
    }
}

OrcAssignment resolveInstrument(const mgl::Document& plan, const Track& t) {
    if (isRhythm(t)) return fromProfile(t, theory::defaultInstrumentFor(TrackRole::Drums), "rhythm");
    if (const auto* tuned = theory::tunedRange(mgl::planTuning(plan), t.role, t.program)) return fromProfile(t, *tuned, "tuning");  // MG-3547
    if (const mgl::TrackStmt* ts = detail::planTrack(plan, t.name); ts && ts->instrument) {
        auto p = theory::findInstrument(*ts->instrument);
        if (p.ok() && p.value().program == t.program) return fromProfile(t, p.value(), "plan");
    }
    // MG-3712: the same program lookup as the range gate (the catalogue and the GM guitar and bass range entries).
    if (const auto ri = theory::instrumentForTrack(t.role, t.program); ri.source == theory::RangeSource::Program) return fromProfile(t, *ri.profile, "program");
    return fromProfile(t, theory::defaultInstrumentFor(t.role), "role_default");
}

OrcReview analyseOrchestration(const Snapshot& snapshot, const OrcOptions& options, const RoleContext& ctx) {
    OrcReview rv;
    rv.provenance.role = kOrchestratorRole;
    const Composition& c = snapshot.project.score;
    if (!options.section.empty() && !detail::sectionByLabel(c, options.section)) {
        rv.error = "orch.orc.bad_request";
        rv.summary = "no section '" + options.section + "'";
        return rv;
    }
    const bool pitched = std::any_of(c.tracks.begin(), c.tracks.end(), [](const Track& t) { return !isRhythm(t) && !t.notes.empty(); });
    if (!pitched) {
        rv.error = "orch.orc.no_tracks";
        rv.summary = "No pitched track to orchestrate.";
        return rv;
    }
    rv.assignments = assignAll(snapshot.project);
    for (const auto& s : c.sections) {
        if (!options.section.empty() && s.label != options.section) continue;
        rv.sections.push_back(sectionReview(c, s, rv.assignments, rv.findings));
        const Tick s0 = c.timeMap.barToTick(s.startBar), s1 = c.timeMap.barToTick(s.startBar + s.bars);
        for (std::size_t i = 0; i < c.tracks.size(); ++i) instrumentFindings(c, c.tracks[i], rv.assignments[i], s0, s1, rv.findings);
    }
    std::stable_sort(rv.findings.begin(), rv.findings.end(), [](const OrcFinding& a, const OrcFinding& b) {
        if (a.bar != b.bar) return a.bar < b.bar;
        if (a.code != b.code) return a.code < b.code;
        return a.tracks < b.tracks;
    });
    if (rv.findings.size() > options.maxFindings) {
        rv.findings.resize(options.maxFindings);
        rv.truncated = true;
    }
    int warnings = 0;
    for (const auto& f : rv.findings) warnings += f.severity == FindingSeverity::Info ? 0 : 1;
    rv.summary = "Reviewed " + std::to_string(rv.assignments.size()) + " tracks over " + std::to_string(rv.sections.size()) + " sections: " +
                 (warnings == 0 ? std::string("instrument constraints and balance hold") : std::to_string(warnings) + " warnings") + ".";
    if (ctx.provider) {
        Json brief = Json::object();
        brief["summary"] = rv.summary;
        Json fs = Json::array();
        for (std::size_t i = 0; i < rv.findings.size() && i < 40; ++i) {
            Json o = Json::object();
            o["code"] = rv.findings[i].code;
            o["bar"] = rv.findings[i].bar;
            Json ts = Json::array();
            for (const auto& t : rv.findings[i].tracks) ts.push(t);
            o["tracks"] = ts;
            fs.push(o);
        }
        brief["findings"] = fs;
        rv.commentary = detail::providerCommentary(ctx, "orchestrator", brief, rv.provenance);
    }
    return rv;
}

Json orchestrationReviewToJson(const OrcReview& r) {
    Json j = Json::object();
    j["error"] = r.error;
    j["summary"] = r.summary;
    j["commentary"] = r.commentary;
    j["truncated"] = r.truncated;
    j["provenance"] = provenanceToJson(r.provenance);
    Json as = Json::array();
    for (const auto& a : r.assignments) {
        Json o = Json::object();
        o["track"] = a.track;
        o["layer"] = orchestraLayerName(a.layer);
        o["instrument"] = a.instrument;
        o["program"] = a.program;
        o["low"] = a.low;
        o["high"] = a.high;
        o["max_polyphony"] = a.maxPolyphony;
        o["source"] = a.source;
        as.push(o);
    }
    j["assignments"] = as;
    Json ss = Json::array();
    for (const auto& s : r.sections) {
        Json o = Json::object();
        o["section"] = s.section;
        o["first_bar"] = s.firstBar;
        Json at = Json::array();
        for (const auto& t : s.active) at.push(t);
        o["active"] = at;
        o["foreground"] = s.foreground;
        o["harmony"] = s.harmony;
        o["bass"] = s.bass;
        o["rhythm"] = s.rhythm;
        o["max_voices"] = s.maxVoices;
        o["lowest"] = s.lowest;
        o["highest"] = s.highest;
        ss.push(o);
    }
    j["sections"] = ss;
    Json fs = Json::array();
    for (const auto& f : r.findings) {
        Json o = Json::object();
        o["code"] = f.code;
        o["severity"] = findingSeverityName(f.severity);
        o["bar"] = f.bar;
        o["section"] = f.section;
        Json ts = Json::array();
        for (const auto& t : f.tracks) ts.push(t);
        o["tracks"] = ts;
        o["tick"] = static_cast<std::int64_t>(f.tick);
        o["pitch"] = f.pitch;
        o["explanation"] = f.explanation;
        fs.push(o);
    }
    j["findings"] = fs;
    return j;
}

bool isVoicedPair(const std::vector<Note>& part) {
    if (part.empty()) return false;
    std::map<Tick, std::vector<int>> onsets;
    for (const auto& n : part) onsets[n.start].push_back(n.pitch);
    for (const auto& [t, pitches] : onsets) {
        if (pitches.size() != 2) return false;
        const int gap = std::abs(pitches[0] - pitches[1]);
        if (gap < 3 || gap > 12) return false;
        const auto sounding = std::count_if(part.begin(), part.end(), [t = t](const Note& n) { return n.start <= t && t < n.end(); });
        if (sounding > 2) return false;
    }
    return true;
}

OrcResult proposeOrchestration(const Snapshot& snapshot, const OrcRequest& request, const RoleContext& ctx) {
    OrcResult out;
    out.provenance.role = kOrchestratorRole;
    auto fail = [&](std::string code, std::string message) {
        out.error = bad(std::move(code), std::move(message));
        return out;
    };
    const mgl::Project& base = snapshot.project;
    const Composition& c = base.score;
    if (request.candidates < 1 || request.candidates > kMaxOrcCandidates) return fail("orch.orc.bad_request", "candidates must be 1..8");
    const Track* tr = detail::trackByName(c, request.track);
    if (!tr) return fail("orch.orc.bad_request", "no track '" + request.track + "'");
    if (isRhythm(*tr)) return fail("orch.orc.bad_request", "track '" + tr->name + "' is a drum or percussion track");
    const mgl::TrackStmt* ts = detail::planTrack(base.plan, tr->name);
    if (!ts) return fail("orch.orc.bad_request", "the plan has no track '" + tr->name + "'");
    const auto sections = detail::planSections(base.plan);
    const bool known = std::any_of(sections.begin(), sections.end(), [&](const detail::PlanSection& s) { return s.name == request.section; });
    const Section* sec = detail::sectionByLabel(c, request.section);
    if (!known || !sec) return fail("orch.orc.bad_request", "the plan has no section '" + request.section + "'");
    if (!detail::engineIn(*ts, request.section)) return fail("orch.orc.bad_request", "track '" + tr->name + "' does not play in section '" + request.section + "'");
    for (const auto& o : ts->overrides)
        if (o.section == request.section && o.engine)
            return fail("orch.orc.bad_request", "a section override sets the engine of '" + tr->name + "' in '" + request.section + "'; remove it first");
    OrcAssignment target = resolveInstrument(base.plan, *tr);
    if (!request.instrument.empty()) {
        auto p = theory::findInstrument(request.instrument);
        if (!p.ok()) return fail("orch.orc.bad_request", "unknown instrument '" + request.instrument + "'");
        if (p.value().role != tr->role)
            return fail("orch.orc.bad_request", "instrument '" + request.instrument + "' belongs to the " + roleName(p.value().role) + " family, not " + roleName(tr->role));
        target = fromProfile(*tr, p.value(), "request");
    }
    const bool voicedPair = request.texture == kVoicedPairTexture;  // MG-2374
    if (!request.texture.empty() && !voicedPair)
        return fail("orch.orc.bad_request", "unknown texture style '" + request.texture + "' (known: voiced_pair)");
    if (voicedPair && target.maxPolyphony < 2)
        return fail("orch.orc.bad_request", "a voiced pair needs two voices; " + target.instrument + " plays one note at a time");
    out.instrument = target;
    const auto& registry = gen::GeneratorRegistry::builtin();
    auto compatible = [&](const gen::StrategyInfo& s) {
        return (s.category == "orchestration" || s.category == "idiom" || s.category == "voice_leading") &&
               std::find(s.roles.begin(), s.roles.end(), tr->role) != s.roles.end();
    };
    std::vector<std::string> strategies;
    if (!request.strategies.empty()) {
        for (const auto& id : request.strategies) {
            auto info = registry.info(id);
            if (!info.ok() || !compatible(info.value()))
                return fail("orch.orc.bad_request", "strategy '" + id + "' is not a registered orchestration, idiom or voice-leading strategy for this track");
            strategies.push_back(id);
        }
    } else {
        for (const auto& s : registry.list())
            if (compatible(s)) strategies.push_back(s.id);
        if (strategies.empty())
            return fail("orch.orc.bad_request", "no orchestration, idiom or voice-leading strategy supports the role of track '" + tr->name + "'");
        const std::size_t rot = static_cast<std::size_t>(ctx.seed % strategies.size());
        std::rotate(strategies.begin(), strategies.begin() + static_cast<std::ptrdiff_t>(rot), strategies.end());
    }
    if (tr->locked) return fail("orch.orc.locked", "track '" + tr->name + "' is locked; only the user may unlock it");
    if (sec->locked) return fail("orch.orc.locked", "section '" + request.section + "' is locked; only the user may unlock it");

    const Tick s0 = c.timeMap.barToTick(sec->startBar), s1 = c.timeMap.barToTick(sec->startBar + sec->bars);
    const OwnedBars own = ownedBars(c, s0, s1);  // MG-5404
    auto sectionNotes = [&](const Composition& comp) {
        std::vector<Note> v;
        if (const Track* t = detail::trackByName(comp, tr->name))
            for (const auto& n : t->notes)
                if (own.contains(n)) v.push_back(n);
        return v;
    };
    auto distance = [](const std::vector<Note>& a, const std::vector<Note>& b) {
        std::set<std::pair<Tick, int>> ea, eb;
        for (const auto& n : a) ea.insert({n.start, n.pitch});
        for (const auto& n : b) eb.insert({n.start, n.pitch});
        std::set<std::pair<Tick, int>> u = ea;
        u.insert(eb.begin(), eb.end());
        if (u.empty()) return 0.0;
        std::size_t inter = 0;
        for (const auto& x : ea) inter += eb.count(x);
        return 1.0 - static_cast<double>(inter) / static_cast<double>(u.size());
    };
    const auto current = sectionNotes(c);
    const std::string currentEngine = detail::engineIn(*ts, request.section).value_or("");
    const bool setProgram = !request.instrument.empty() && (target.program != tr->program || hasOnlyPreviewSound(c, *tr));  // MG-3552
    std::size_t trackIndex = 0;
    for (std::size_t i = 0; i < c.tracks.size(); ++i)
        if (c.tracks[i].name == tr->name) trackIndex = i;
    const std::size_t maxAttempts = voicedPair ? std::max(4 * request.candidates, 2 * strategies.size()) : 4 * request.candidates;
    for (std::size_t i = 0; i < maxAttempts && out.candidates.size() < request.candidates; ++i) {
        const std::string& id = strategies[i % strategies.size()];
        const std::uint64_t seed = ctx.seed + i / strategies.size();
        OrcCandidate cand;
        cand.strategy = id;
        cand.seed = seed;
        cand.instrument = target.instrument;
        cand.program = setProgram ? target.program : tr->program;
        if (currentEngine != id || setProgram) {
            mgl::TxOp op;
            op.kind = mgl::TxOpKind::AdjustTrack;
            op.track = tr->name;
            if (currentEngine != id) op.engine = id;
            if (setProgram) op.program = target.program;
            cand.transaction.ops.push_back(op);
        }
        mgl::TxOp regen;
        regen.kind = mgl::TxOpKind::RegeneratePhrase;
        regen.track = tr->name;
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
        const Track* rt = detail::trackByName(rc, tr->name);
        cand.notes = sectionNotes(rc);
        if (cand.notes.empty()) {
            out.dropped.push_back(tag + ": no notes in the section");
            continue;
        }
        if (voicedPair && !isVoicedPair(cand.notes)) {
            out.dropped.push_back(tag + ": not a voiced pair (texture voiced_pair)");
            continue;
        }
        std::vector<OrcFinding> problems;
        instrumentFindings(rc, *rt, target, s0, s1, problems, &own);
        if (!problems.empty()) {
            out.dropped.push_back(tag + ": breaks the " + target.instrument + " constraints (" + problems.front().code + ": " + problems.front().explanation + ")");
            continue;
        }
        auto assigned = assignAll(dry.project);
        assigned[trackIndex] = target;
        std::vector<OrcFinding> balance;
        sectionReview(rc, *sec, assigned, balance, &own);
        const auto warn = std::find_if(balance.begin(), balance.end(), [&](const OrcFinding& f) { return f.severity != FindingSeverity::Info && involves(f, tr->name); });
        if (warn != balance.end()) {
            out.dropped.push_back(tag + ": unbalances the section (" + warn->code + ": " + warn->explanation + ")");
            continue;
        }
        const auto dbl = std::find_if(balance.begin(), balance.end(), [&](const OrcFinding& f) {
            if (f.code != "orc.doubling" || !involves(f, tr->name)) return false;
            for (const auto& t : f.tracks)
                if (t != tr->name)
                    if (const Track* o = detail::trackByName(rc, t); o && orchestraLayer(*o) == OrcLayer::Foreground) return true;
            return false;
        });
        cand.doublesForeground = dbl != balance.end();
        if (cand.doublesForeground && !request.allowDoubling) {
            out.dropped.push_back(tag + ": doubles the foreground (" + dbl->explanation + ")");
            continue;
        }
        cand.distanceToCurrent = round4(distance(cand.notes, current));
        if (cand.distanceToCurrent < kMinOrcDistance) {
            out.dropped.push_back(tag + ": too close to the current part");
            continue;
        }
        if (std::any_of(out.candidates.begin(), out.candidates.end(), [&](const OrcCandidate& o) { return distance(cand.notes, o.notes) < kMinOrcDistance; })) {
            out.dropped.push_back(tag + ": too close to an earlier candidate");
            continue;
        }
        std::vector<int> ps;
        for (const auto& n : cand.notes) ps.push_back(n.pitch);
        cand.median = medianOf(ps);
        double nearest = -1;
        for (const auto& t : rc.tracks) {
            if (t.name == tr->name || orchestraLayer(t) != OrcLayer::Foreground) continue;
            std::vector<int> fp;
            for (const Note* n : startingIn(t, std::max<Tick>(0, s0 - kMaxEarlyTicks), s1))
                if (own.contains(*n)) fp.push_back(n->pitch);  // MG-5404
            if (fp.empty()) continue;
            const double d = std::abs(cand.median - medianOf(fp));
            nearest = nearest < 0 ? d : std::min(nearest, d);
        }
        cand.separation = round4(nearest < 0 ? 1.0 : std::min(1.0, nearest / 12.0));
        const double centre = (target.low + target.high) / 2.0, half = std::max(1.0, (target.high - target.low) / 2.0);
        cand.centrality = round4(std::clamp(1.0 - std::abs(cand.median - centre) / half, 0.0, 1.0));
        cand.score = round4(0.5 * cand.separation + 0.5 * cand.centrality);
        for (const auto& mv : analysis::computeAllMetrics(rc))
            if (mv.id == "arrangement.register_collisions" || mv.id == "texture.register_occupancy") cand.metrics[mv.id] = round4(mv.value);
        cand.transaction.baseRevision = snapshot.contentRevision;
        cand.rationale = "orchestrator: " + tr->name + " in section " + request.section + " with " + id + " (seed " + std::to_string(seed) + ") on " +
                         target.instrument + " (program " + std::to_string(cand.program) + "): every note within " + std::to_string(target.low) + ".." +
                         std::to_string(target.high) + ", at most " + std::to_string(target.maxPolyphony) + " voices, median " + fmt1(cand.median) +
                         ", separation from the foreground " + fmt1(cand.separation) + (cand.doublesForeground ? ", doubles the foreground as requested" : "") +
                         (voicedPair ? ", voiced pair" : "") + ".";
        out.candidates.push_back(std::move(cand));
    }
    for (std::size_t i = 0; i < out.candidates.size(); ++i)
        out.candidates[i].id = "orc-" + std::to_string(i + 1) + "-" + out.candidates[i].strategy + "-s" + std::to_string(out.candidates[i].seed);
    std::stable_sort(out.candidates.begin(), out.candidates.end(), [](const OrcCandidate& a, const OrcCandidate& b) { return a.score > b.score; });
    if (out.candidates.empty())
        out.error = bad("orch.orc.infeasible", "no part satisfied the " + target.instrument + " constraints and the section balance within " + std::to_string(maxAttempts) + " attempts");
    return out;
}

ChangeRequest orchestrationProposal(const Snapshot& snapshot, const OrcCandidate& candidate) {
    ChangeRequest r = requestOn(snapshot, kOrchestratorRole, ChangeKind::Transaction);
    r.transaction = candidate.transaction;
    r.transaction.baseRevision = snapshot.contentRevision;
    r.rationale = candidate.rationale.size() > 2000 ? candidate.rationale.substr(0, 2000) : candidate.rationale;
    return r;
}

}  // namespace mg::orch
