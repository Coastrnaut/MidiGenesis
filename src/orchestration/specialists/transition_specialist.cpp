// Transition specialist role (MG-213). See include/midigenesis/orchestration/transition_specialist.h.
// Boundary devices (pickup, fill, pause, dominant arrival) follow the formal-function view of transitions and
// boundaries (S017, Caplin) and the grouping view the catalog transition strategies cite (S060, McAdams, Goodchild
// and Soden); detectors and thresholds are original symbolic rules. Bridges use only the registered transition
// strategies, regenerate only the one-bar window and restore the planned engine; no fills or patterns are copied.
#include "midigenesis/orchestration/transition_specialist.h"

#include <algorithm>
#include <cmath>
#include <set>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/core/owned_bars.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/orchestration/orchestrator.h"
#include "midigenesis/theory/theory.h"
#include "specialist_util.h"

namespace mg::orch {

namespace {

double round4(double x) { return std::round(x * 10000.0) / 10000.0; }

std::string fmt2(double x) {
    std::string s = std::to_string(std::round(x * 100.0) / 100.0);
    return s.substr(0, s.find('.') + 3);
}

bool isRhythm(const Track& t) { return t.role == TrackRole::Drums || t.role == TrackRole::Percussion || t.channel == kPercussionChannel; }
bool isTom(int key) { return key == 41 || key == 43 || key == 45 || key == 47 || key == 48 || key == 50; }

struct Info {
    TrDevice d;
    const char* name;
    const char* strategy;
};
const Info kDevices[] = {
    {TrDevice::Pickup, "pickup", "tr_motif_pickup"},  {TrDevice::Fill, "fill", "tr_drum_fill"},
    {TrDevice::Harmonic, "harmonic", "tr_pivot_bridge"}, {TrDevice::Silence, "silence", "tr_dropout"},
    {TrDevice::Thinning, "thinning", "tr_rhythmic_thinning"}, {TrDevice::Sweep, "sweep", "tr_register_sweep"},
    {TrDevice::Ramp, "ramp", "tr_energy_ramp"},
};

Tick scoreEnd(const Composition& c) {
    int bars = 0;
    for (const auto& s : c.sections) bars = std::max(bars, s.startBar + s.bars);
    return c.timeMap.barToTick(bars);
}

bool pickupOn(const Track& t, Tick b, Tick beat) {
    const bool before = std::any_of(t.notes.begin(), t.notes.end(), [&](const Note& n) { return n.start >= b - beat && n.start < b; });
    const bool after = std::any_of(t.notes.begin(), t.notes.end(), [&](const Note& n) { return n.start >= b && n.start < b + beat; });
    return before && after;
}

int hitsIn(const Track& t, Tick a, Tick b, bool* tom = nullptr) {
    int n = 0;
    for (const auto& x : t.notes)
        if (x.start >= a && x.start < b) {
            ++n;
            if (tom && isTom(x.pitch)) *tom = true;
        }
    return n;
}

// Fill in the last bar of section `s` on rhythm track `t` (spec Clarifications).
bool fillOn(const Composition& c, const Track& t, const Section& s) {
    if (s.bars < 1) return false;
    const int lastBar = s.startBar + s.bars - 1;
    bool tom = false;
    const int last = hitsIn(t, c.timeMap.barToTick(lastBar), c.timeMap.barToTick(lastBar + 1), &tom);
    if (tom) return true;
    if (s.bars < 2 || last == 0) return false;
    double others = 0;
    for (int b = s.startBar; b < lastBar; ++b) others += hitsIn(t, c.timeMap.barToTick(b), c.timeMap.barToTick(b + 1));
    others /= (s.bars - 1);
    return others > 0 && last >= kTrFillFactor * others;
}

// Longest interval inside [a, b) where none of `notes` sounds.
Tick longestGap(const std::vector<const Note*>& notes, Tick a, Tick b) {
    std::vector<std::pair<Tick, Tick>> iv;
    for (const Note* n : notes)
        if (n->start < b && n->end() > a) iv.push_back({std::max(a, n->start), std::min(b, n->end())});
    std::sort(iv.begin(), iv.end());
    Tick cursor = a, best = 0;
    for (const auto& [s, e] : iv) {
        if (s > cursor) best = std::max(best, s - cursor);
        cursor = std::max(cursor, e);
    }
    return std::max(best, b - cursor);
}

const ChordEvent* chordAt(const Composition& c, Tick t) {
    for (const auto& ch : c.chords)
        if (ch.start <= t && t < ch.start + ch.duration) return &ch;
    return nullptr;
}

std::vector<int> pitchClassesOf(const ChordEvent& ch, int& root) {
    root = ch.root;
    if (!ch.pitchClasses.empty()) return ch.pitchClasses;
    auto p = theory::parseChordSymbol(ch.symbol);
    if (!p.ok()) return {};
    root = p.value().root;
    return p.value().pitchClasses();
}

std::string connectionAt(const Composition& c, Tick b, std::string& before, std::string& after) {
    const ChordEvent* x = b > 0 ? chordAt(c, b - 1) : nullptr;
    const ChordEvent* y = chordAt(c, b);
    before = x ? x->symbol : "";
    after = y ? y->symbol : "";
    if (!x || !y) return "unknown";
    int rx = 0, ry = 0;
    const auto px = pitchClassesOf(*x, rx), py = pitchClassesOf(*y, ry);
    if (px.empty() || py.empty()) return "unknown";
    if (((rx - ry) % 12 + 12) % 12 == 7) return "dominant";
    for (int a : px)
        if (std::find(py.begin(), py.end(), a) != py.end()) return "common_tone";
    return "none";
}

struct Range {
    int low = 0, high = 127;
    std::string what;
};
Range rangeOf(const mgl::Document& plan, const Track& t) {
    if (isRhythm(t)) return {35, 81, "the GM percussion keys 35..81"};
    if (const mgl::TrackStmt* ts = detail::planTrack(plan, t.name))
        if (auto r = detail::planRegister(*ts)) return {r->first, r->second, "its register " + std::to_string(r->first) + ".." + std::to_string(r->second)};
    const auto a = resolveInstrument(plan, t);
    return {a.low, a.high, "the " + a.instrument + " range " + std::to_string(a.low) + ".." + std::to_string(a.high)};
}

TrError bad(std::string code, std::string message) { return TrError{std::move(code), std::move(message)}; }

}  // namespace

std::string trDeviceName(TrDevice d) {
    for (const auto& i : kDevices)
        if (i.d == d) return i.name;
    return "pickup";
}

std::optional<TrDevice> trDeviceFromName(const std::string& name) {
    for (const auto& i : kDevices)
        if (name == i.name) return i.d;
    return std::nullopt;
}

std::string trDeviceStrategy(TrDevice d) {
    for (const auto& i : kDevices)
        if (i.d == d) return i.strategy;
    return "tr_motif_pickup";
}

std::optional<TrDevice> trDeviceOfStrategy(const std::string& strategy) {
    for (const auto& i : kDevices)
        if (strategy == i.strategy) return i.d;
    return std::nullopt;
}

TrReview analyseTransitions(const Snapshot& snapshot, const TrOptions& options, const RoleContext& ctx) {
    TrReview rv;
    rv.provenance.role = kTransitionSpecialistRole;
    const mgl::Project& p = snapshot.project;
    const Composition& c = p.score;
    std::vector<const Section*> secs;
    for (const auto& s : c.sections) secs.push_back(&s);
    std::sort(secs.begin(), secs.end(), [](const Section* a, const Section* b) { return a->startBar < b->startBar; });
    if (secs.size() < 2) {
        rv.error = "orch.tr.no_boundaries";
        rv.summary = "Fewer than two sections: there is no boundary to analyse.";
        return rv;
    }
    std::set<StableId> reported;
    auto add = [&](std::string code, FindingSeverity sev, Tick tick, int bar, std::string boundary, std::vector<std::string> tracks, int pitch, std::string text) {
        TrFinding f;
        f.code = std::move(code);
        f.severity = sev;
        f.bar = bar;
        f.boundary = std::move(boundary);
        f.tracks = std::move(tracks);
        f.tick = tick;
        f.pitch = pitch;
        f.explanation = "Bar " + std::to_string(bar) + (f.boundary.empty() ? "" : " (" + f.boundary + ")") + ": " + text;
        rv.findings.push_back(std::move(f));
    };
    for (std::size_t i = 0; i + 1 < secs.size(); ++i) {
        const Section& a = *secs[i];
        const Section& b = *secs[i + 1];
        TrBoundary bd;
        bd.from = a.label;
        bd.to = b.label;
        const int bar0 = b.startBar;
        bd.bar = bar0 + 1;
        bd.tick = c.timeMap.barToTick(bar0);
        const Tick B = bd.tick;
        const Tick lastStart = c.timeMap.barToTick(bar0 - 1), beat = c.timeMap.ticksPerBeat(bar0 - 1);
        const Tick nextEnd = c.timeMap.barToTick(bar0 + 1);
        bd.energyChange = round4(b.energy - a.energy);
        const std::string tag = a.label + "->" + b.label;
        std::vector<const Note*> all;
        for (const auto& t : c.tracks) {
            for (const auto& n : t.notes) {
                all.push_back(&n);
                if (n.start < B && n.end() > B) ++bd.crossing;
            }
            if (orchestraLayer(t) == OrcLayer::Foreground && pickupOn(t, B, beat)) bd.pickupTracks.push_back(t.name);
            if (isRhythm(t) && fillOn(c, t, a)) bd.fillTracks.push_back(t.name);
        }
        bd.silence = longestGap(all, lastStart, B) >= beat;
        bd.connection = connectionAt(c, B, bd.chordBefore, bd.chordAfter);
        if (std::abs(bd.energyChange) >= kAbruptEnergy - 1e-9 && bd.pickupTracks.empty() && bd.fillTracks.empty() && !bd.silence)
            add("tr.abrupt", FindingSeverity::Warning, B, bd.bar, tag, {}, -1,
                "the energy changes by " + fmt2(bd.energyChange) + " with no pickup, fill or pause to prepare it.");
        if (bd.connection == "none")
            add("tr.harmonic_gap", FindingSeverity::Info, B, bd.bar, tag, {}, -1,
                bd.chordBefore + " to " + bd.chordAfter + " shares no chord tone and is not a dominant arrival.");
        for (const auto& t : c.tracks) {
            const mgl::TrackStmt* ts = detail::planTrack(p.plan, t.name);
            const bool playsNext = !ts || detail::engineIn(*ts, b.label).has_value();
            const Range r = rangeOf(p.plan, t);
            for (const auto& n : t.notes) {
                if (!playsNext && n.start < B && n.end() > B)
                    add("tr.hanging_note", FindingSeverity::Warning, n.start, bd.bar, tag, {t.name}, n.pitch,
                        t.name + " holds pitch " + std::to_string(n.pitch) + " across the boundary but does not play in " + b.label + ".");
                if (n.start >= lastStart && n.start < nextEnd && (n.pitch < r.low || n.pitch > r.high) && reported.insert(n.id).second)
                    add("tr.out_of_range", FindingSeverity::Warning, n.start, bd.bar, tag, {t.name}, n.pitch,
                        "pitch " + std::to_string(n.pitch) + " of " + t.name + " lies outside " + r.what + ".");
            }
        }
        rv.boundaries.push_back(std::move(bd));
    }
    const Tick end = scoreEnd(c);
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            if (n.end() > end && reported.insert(n.id).second)
                add("tr.out_of_range", FindingSeverity::Warning, n.start, detail::barOf(c, n.start), "", {t.name}, n.pitch,
                    "a note of " + t.name + " ends at tick " + std::to_string(n.end()) + ", after the end of the score (" + std::to_string(end) + ").");
    std::stable_sort(rv.findings.begin(), rv.findings.end(), [](const TrFinding& a, const TrFinding& b) {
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
    rv.summary = "Analysed " + std::to_string(rv.boundaries.size()) + " boundaries: " +
                 (warnings == 0 ? std::string("no abrupt change, hanging note or out-of-range event") : std::to_string(warnings) + " warnings") + ".";
    if (ctx.provider) {
        Json brief = Json::object();
        brief["summary"] = rv.summary;
        Json bs = Json::array();
        for (const auto& b : rv.boundaries) {
            Json o = Json::object();
            o["boundary"] = b.from + "->" + b.to;
            o["energy_change"] = b.energyChange;
            o["connection"] = b.connection;
            bs.push(o);
        }
        brief["boundaries"] = bs;
        Json fs = Json::array();
        for (std::size_t i = 0; i < rv.findings.size() && i < 40; ++i) {
            Json o = Json::object();
            o["code"] = rv.findings[i].code;
            o["bar"] = rv.findings[i].bar;
            fs.push(o);
        }
        brief["findings"] = fs;
        rv.commentary = detail::providerCommentary(ctx, "transition specialist", brief, rv.provenance);
    }
    return rv;
}

Json transitionReviewToJson(const TrReview& r) {
    Json j = Json::object();
    j["error"] = r.error;
    j["summary"] = r.summary;
    j["commentary"] = r.commentary;
    j["truncated"] = r.truncated;
    j["provenance"] = provenanceToJson(r.provenance);
    Json bs = Json::array();
    for (const auto& b : r.boundaries) {
        Json o = Json::object();
        o["from"] = b.from;
        o["to"] = b.to;
        o["bar"] = b.bar;
        o["tick"] = static_cast<std::int64_t>(b.tick);
        o["energy_change"] = b.energyChange;
        Json pk = Json::array();
        for (const auto& t : b.pickupTracks) pk.push(t);
        o["pickup_tracks"] = pk;
        Json fl = Json::array();
        for (const auto& t : b.fillTracks) fl.push(t);
        o["fill_tracks"] = fl;
        o["silence"] = b.silence;
        o["connection"] = b.connection;
        o["chord_before"] = b.chordBefore;
        o["chord_after"] = b.chordAfter;
        o["crossing"] = b.crossing;
        bs.push(o);
    }
    j["boundaries"] = bs;
    Json fs = Json::array();
    for (const auto& f : r.findings) {
        Json o = Json::object();
        o["code"] = f.code;
        o["severity"] = findingSeverityName(f.severity);
        o["bar"] = f.bar;
        o["boundary"] = f.boundary;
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

TrResult proposeTransitions(const Snapshot& snapshot, const TrRequest& request, const RoleContext& ctx) {
    TrResult out;
    out.provenance.role = kTransitionSpecialistRole;
    auto fail = [&](std::string code, std::string message) {
        out.error = bad(std::move(code), std::move(message));
        return out;
    };
    const mgl::Project& base = snapshot.project;
    const Composition& c = base.score;
    if (request.candidates < 1 || request.candidates > kMaxTrCandidates) return fail("orch.tr.bad_request", "candidates must be 1..8");
    const auto planSecs = detail::planSections(base.plan);
    auto it = std::find_if(planSecs.begin(), planSecs.end(), [&](const detail::PlanSection& s) { return s.name == request.into; });
    if (it == planSecs.end()) return fail("orch.tr.bad_request", "the plan has no section '" + request.into + "'");
    if (it == planSecs.begin()) return fail("orch.tr.bad_request", "section '" + request.into + "' is the first section; there is no boundary before it");
    const detail::PlanSection prevPlan = *(it - 1);
    const Section* prev = detail::sectionByLabel(c, prevPlan.name);
    const Section* next = detail::sectionByLabel(c, request.into);
    if (!prev || !next) return fail("orch.tr.bad_request", "the score has no section '" + prevPlan.name + "' or '" + request.into + "'");
    const Track* tr = detail::trackByName(c, request.track);
    if (!tr) return fail("orch.tr.bad_request", "no track '" + request.track + "'");
    const mgl::TrackStmt* ts = detail::planTrack(base.plan, tr->name);
    if (!ts) return fail("orch.tr.bad_request", "the plan has no track '" + tr->name + "'");
    const auto planned = detail::engineIn(*ts, prevPlan.name);
    if (!planned) return fail("orch.tr.bad_request", "track '" + tr->name + "' does not play in section '" + prevPlan.name + "'");
    for (const auto& o : ts->overrides)
        if (o.section == prevPlan.name && o.engine)
            return fail("orch.tr.bad_request", "a section override sets the engine of '" + tr->name + "' in '" + prevPlan.name + "'; remove it first");
    std::optional<TrDevice> device;
    if (!request.device.empty()) {
        device = trDeviceFromName(request.device);
        if (!device) return fail("orch.tr.bad_request", "unknown device '" + request.device + "'");
    }
    const auto& registry = gen::GeneratorRegistry::builtin();
    auto compatible = [&](const gen::StrategyInfo& s) { return s.category == "transition" && std::find(s.roles.begin(), s.roles.end(), tr->role) != s.roles.end(); };
    std::vector<std::string> strategies;
    if (!request.strategies.empty()) {
        for (const auto& id : request.strategies) {
            auto info = registry.info(id);
            if (!info.ok() || !compatible(info.value())) return fail("orch.tr.bad_request", "strategy '" + id + "' is not a registered transition strategy for this track");
            strategies.push_back(id);
        }
    } else if (device) {
        const std::string id = trDeviceStrategy(*device);
        auto info = registry.info(id);
        if (!info.ok() || !compatible(info.value()))
            return fail("orch.tr.bad_request", "device " + request.device + " (" + id + ") does not suit the " + roleName(tr->role) + " track '" + tr->name + "'");
        strategies.push_back(id);
    } else {
        for (const auto& s : registry.list())
            if (compatible(s)) strategies.push_back(s.id);
        if (strategies.empty()) return fail("orch.tr.bad_request", "no transition strategy supports the role of track '" + tr->name + "'");
        const std::size_t rot = static_cast<std::size_t>(ctx.seed % strategies.size());
        std::rotate(strategies.begin(), strategies.begin() + static_cast<std::ptrdiff_t>(rot), strategies.end());
    }
    if (tr->locked) return fail("orch.tr.locked", "track '" + tr->name + "' is locked; only the user may unlock it");
    if (prev->locked) return fail("orch.tr.locked", "section '" + prev->label + "' (holding the transition window) is locked; only the user may unlock it");

    const int windowBar0 = prev->startBar + prev->bars - 1;
    const int windowMgl = prevPlan.startBar + prevPlan.bars - 1;
    const Tick ws = c.timeMap.barToTick(windowBar0), B = c.timeMap.barToTick(windowBar0 + 1);
    const Tick beat = c.timeMap.ticksPerBeat(windowBar0);
    const Range range = rangeOf(base.plan, *tr);
    const double d = next->energy - prev->energy;
    const OwnedBars window = ownedBars(c, ws, B);  // MG-5404: the early first note of the next section is not a note of the window
    auto windowNotes = [&](const Composition& comp) {
        std::vector<Note> v;
        if (const Track* t = detail::trackByName(comp, tr->name))
            for (const auto& n : t->notes)
                if (window.contains(n)) v.push_back(n);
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
    auto sameContent = [](const Note& a, const Note& b) {
        return a.start == b.start && a.duration == b.duration && a.pitch == b.pitch && a.velocity == b.velocity && a.articulation == b.articulation;
    };
    auto outsideUnchanged = [&](const Composition& rc) {
        if (rc.tracks.size() != c.tracks.size()) return false;
        for (std::size_t i = 0; i < c.tracks.size(); ++i) {
            std::vector<Note> a, b;
            for (const auto& n : c.tracks[i].notes)
                if (c.tracks[i].name != tr->name || !window.contains(n)) a.push_back(n);
            for (const auto& n : rc.tracks[i].notes)
                if (rc.tracks[i].name != tr->name || !window.contains(n)) b.push_back(n);
            auto less = [](const Note& x, const Note& y) { return x.start != y.start ? x.start < y.start : x.pitch < y.pitch; };
            std::sort(a.begin(), a.end(), less);
            std::sort(b.begin(), b.end(), less);
            if (a.size() != b.size() || !std::equal(a.begin(), a.end(), b.begin(), sameContent)) return false;
        }
        return true;
    };
    const auto current = windowNotes(c);
    const std::string plannedEngine = *planned;
    const std::size_t maxAttempts = 4 * request.candidates;
    for (std::size_t i = 0; i < maxAttempts && out.candidates.size() < request.candidates; ++i) {
        const std::string& id = strategies[i % strategies.size()];
        const std::uint64_t seed = ctx.seed + i / strategies.size();
        TrCandidate cand;
        cand.strategy = id;
        cand.seed = seed;
        cand.windowStart = ws;
        cand.windowEnd = B;
        const auto dev = trDeviceOfStrategy(id);
        cand.device = dev ? trDeviceName(*dev) : "";
        if (plannedEngine != id) {
            mgl::TxOp set;
            set.kind = mgl::TxOpKind::AdjustTrack;
            set.track = tr->name;
            set.engine = id;
            cand.transaction.ops.push_back(set);
        }
        mgl::TxOp regen;
        regen.kind = mgl::TxOpKind::RegeneratePhrase;
        regen.track = tr->name;
        regen.from = windowMgl;
        regen.to = windowMgl;
        regen.seed = seed;
        cand.transaction.ops.push_back(regen);
        if (plannedEngine != id) {
            mgl::TxOp restore;
            restore.kind = mgl::TxOpKind::AdjustTrack;
            restore.track = tr->name;
            restore.engine = plannedEngine;  // "" clears, as planned
            cand.transaction.ops.push_back(restore);
        }
        const std::string tag = id + " seed " + std::to_string(seed);
        const auto dry = detail::dryRun(base, cand.transaction);
        if (!dry.ok) {
            out.dropped.push_back(tag + ": " + dry.failure);
            continue;
        }
        const Composition& rc = dry.project.score;
        cand.notes = windowNotes(rc);
        if (cand.notes.empty()) {
            out.dropped.push_back(tag + ": no notes in the window");
            continue;
        }
        for (const auto& n : cand.notes)
            if (n.end() > B || n.pitch < range.low || n.pitch > range.high || n.velocity < 1 || n.velocity > 127) ++cand.outOfRange;
        if (cand.outOfRange > 0) {
            out.dropped.push_back(tag + ": " + std::to_string(cand.outOfRange) + " window notes outside " + range.what + " or the window");
            continue;
        }
        if (!outsideUnchanged(rc)) {
            out.dropped.push_back(tag + ": notes outside the window changed");
            continue;
        }
        const Track* rt = detail::trackByName(rc, tr->name);
        bool hasDetector = true;
        if (!dev) hasDetector = false;
        else switch (*dev) {
            case TrDevice::Fill: cand.confirmed = fillOn(rc, *rt, *detail::sectionByLabel(rc, prev->label)); break;
            case TrDevice::Pickup:  // MG-5404: a note of the window leads over the line, not only the early first note after it
                cand.confirmed = pickupOn(*rt, B, beat) && std::any_of(cand.notes.begin(), cand.notes.end(), [&](const Note& n) { return n.start >= B - beat; });
                break;
            case TrDevice::Silence: {
                std::vector<const Note*> own;
                for (const auto& n : rt->notes) own.push_back(&n);
                cand.confirmed = longestGap(own, ws, B) >= beat;
                break;
            }
            case TrDevice::Harmonic: {
                const ChordEvent* arrival = chordAt(rc, B);
                int root = 0;
                const auto pcs = arrival ? pitchClassesOf(*arrival, root) : std::vector<int>{};
                const Note& last = *std::max_element(cand.notes.begin(), cand.notes.end(), [](const Note& a, const Note& b) { return a.start < b.start; });
                cand.confirmed = std::find(pcs.begin(), pcs.end(), last.pitch % 12) != pcs.end();
                break;
            }
            default: hasDetector = false; break;
        }
        if (hasDetector && !cand.confirmed) {
            out.dropped.push_back(tag + ": the " + cand.device + " is not confirmed at the boundary");
            continue;
        }
        cand.distanceToCurrent = round4(distance(cand.notes, current));
        if (cand.distanceToCurrent < kMinTrDistance) {
            out.dropped.push_back(tag + ": too close to the current window");
            continue;
        }
        if (std::any_of(out.candidates.begin(), out.candidates.end(), [&](const TrCandidate& o) { return distance(cand.notes, o.notes) < kMinTrDistance; })) {
            out.dropped.push_back(tag + ": too close to an earlier candidate");
            continue;
        }
        double fit = 0.5;
        if (dev) switch (*dev) {
            case TrDevice::Fill:
            case TrDevice::Pickup:
            case TrDevice::Sweep:
            case TrDevice::Ramp: fit = 0.5 + d; break;
            case TrDevice::Silence:
            case TrDevice::Thinning: fit = 0.5 - d; break;
            default: break;
        }
        cand.score = round4(0.5 * std::clamp(fit, 0.0, 1.0) + 0.5 * (cand.confirmed ? 1.0 : 0.5));
        for (const auto& mv : analysis::computeAllMetrics(rc))
            if (!mv.unknown && (mv.id == "longform.transition_smoothness" || mv.id == "form.boundary_novelty")) cand.metrics[mv.id] = round4(mv.value);
        cand.transaction.baseRevision = snapshot.contentRevision;
        cand.rationale = "transition specialist: " + (cand.device.empty() ? id : cand.device) + " for " + tr->name + " into section " + request.into + " with " + id +
                         " (seed " + std::to_string(seed) + "), window bar " + std::to_string(windowBar0 + 1) + " only, planned engine kept: " +
                         std::to_string(cand.notes.size()) + " notes inside " + range.what + " and ending by the boundary" +
                         (cand.confirmed ? ", device confirmed" : "") + "; energy change " + fmt2(d) + ".";
        out.candidates.push_back(std::move(cand));
    }
    for (std::size_t i = 0; i < out.candidates.size(); ++i)
        out.candidates[i].id = "tr-" + std::to_string(i + 1) + "-" + out.candidates[i].strategy + "-s" + std::to_string(out.candidates[i].seed);
    std::stable_sort(out.candidates.begin(), out.candidates.end(), [](const TrCandidate& a, const TrCandidate& b) { return a.score > b.score; });
    if (out.candidates.empty())
        out.error = bad("orch.tr.infeasible", "no window bridge stayed in range, kept the rest unchanged and confirmed its device within " + std::to_string(maxAttempts) + " attempts");
    return out;
}

ChangeRequest transitionProposal(const Snapshot& snapshot, const TrCandidate& candidate) {
    ChangeRequest r = requestOn(snapshot, kTransitionSpecialistRole, ChangeKind::Transaction);
    r.transaction = candidate.transaction;
    r.transaction.baseRevision = snapshot.contentRevision;
    r.rationale = candidate.rationale.size() > 2000 ? candidate.rationale.substr(0, 2000) : candidate.rationale;
    return r;
}

}  // namespace mg::orch
