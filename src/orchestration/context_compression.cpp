// Context compression (MG-220). See include/midigenesis/orchestration/context_compression.h.
#include "midigenesis/orchestration/context_compression.h"

#include <algorithm>
#include <map>
#include <set>
#include <tuple>

#include "midigenesis/mgl/motif.h"
#include "midigenesis/orchestration/role.h"
#include "specialists/specialist_util.h"

namespace mg::orch {

namespace {

// Optional classes dropped (in this order) when the role does not need them and the summary does not fit.
const std::vector<std::string>& droppable() {
    static const std::vector<std::string> d = {"constraint_values", "motif_notes", "velocities", "bar_registers", "chords"};
    return d;
}

struct TrackFeature {
    int n = 0, lo = 128, hi = -1;
    long long velSum = 0;
    bool operator==(const TrackFeature& o) const { return n == o.n && lo == o.lo && hi == o.hi && velSum / std::max(1, n) == o.velSum / std::max(1, o.n); }
};
struct BarFeature {
    std::vector<std::string> chords;
    std::map<std::string, TrackFeature> tracks;  // only tracks with notes in the bar
    bool sameAs(const BarFeature& o) const { return chords == o.chords && tracks == o.tracks; }
};

std::string cut(std::string s, std::size_t max) {
    if (s.size() <= max) return s;
    std::size_t n = max;
    while (n > 0 && (static_cast<unsigned char>(s[n]) & 0xC0) == 0x80) --n;
    s.resize(n);
    return s;
}

// MG-4314: `shortenedFrom` is the full size of a value that was cut, 0 for one that is whole or replaced.
std::string safeValue(const std::string& v, std::size_t& shortenedFrom) {
    shortenedFrom = 0;
    ai::StructuredRequest probe;
    probe.system = v;
    ProviderBudget b;
    b.maxPromptBytes = static_cast<std::size_t>(-1);
    if (promptMinimizationViolation(probe, b)) return "[redacted]";
    if (v.size() > kMaxConstraintValueInContext) shortenedFrom = v.size();
    return cut(v, kMaxConstraintValueInContext);
}

std::vector<BarFeature> barFeatures(const Composition& c, int totalBars) {
    std::vector<BarFeature> bars(static_cast<std::size_t>(std::max(totalBars, 0)));
    auto at = [&](Tick t) -> BarFeature* {
        const int b = detail::barOf(c, t);
        if (b < 1 || b > totalBars) return nullptr;
        return &bars[static_cast<std::size_t>(b - 1)];
    };
    for (const auto& ch : c.chords)
        if (auto* f = at(ch.start)) f->chords.push_back(ch.symbol + (ch.estimated ? " (estimated)" : ""));  // MG-1602
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            if (auto* f = at(n.start)) {
                auto& tf = f->tracks[t.name];
                ++tf.n;
                tf.lo = std::min(tf.lo, n.pitch);
                tf.hi = std::max(tf.hi, n.pitch);
                tf.velSum += n.velocity;
            }
    return bars;
}

Json trackFeaturesJson(const std::map<std::string, TrackFeature>& tracks, const std::set<std::string>& drop) {
    Json o = Json::object();
    for (const auto& [name, f] : tracks) {
        Json t = Json::object();
        t["n"] = f.n;
        if (!drop.count("bar_registers")) {
            t["lo"] = f.lo;
            t["hi"] = f.hi;
        }
        if (!drop.count("velocities")) t["v"] = static_cast<std::int64_t>(f.velSum / std::max(1, f.n));
        o[name] = t;
    }
    return o;
}

Json chordsJson(const std::vector<std::string>& cs) {
    Json a = Json::array();
    for (const auto& s : cs) a.push(s);
    return a;
}

Json barEntry(int from, int to, const BarFeature& f, const std::set<std::string>& drop) {
    Json b = Json::object();
    if (from == to) {
        b["bar"] = from;
    } else {
        b["from"] = from;
        b["to"] = to;
    }
    if (!drop.count("chords")) b["chords"] = chordsJson(f.chords);
    b["tracks"] = trackFeaturesJson(f.tracks, drop);
    return b;
}

struct Built {
    Json context;
    std::string text;
};

}  // namespace

std::string contextDetailName(ContextDetail d) {
    switch (d) {
        case ContextDetail::Bars: return "bars";
        case ContextDetail::Runs: return "runs";
        case ContextDetail::Sections: return "sections";
    }
    return "bars";
}

std::vector<std::string> roleContextNeeds(std::string_view role) {
    std::set<std::string> n = {"locks", "references", "sections", "tracks", "key", "meters", "density", "registers"};
    auto add = [&](std::initializer_list<const char*> xs) {
        for (const char* x : xs) n.insert(x);
    };
    if (role == "music_theorist" || role == "harmony_specialist" || role == "harmonic_analyst" || role == "bass_specialist" ||
        role == "counterpoint_specialist" || role == "transition_specialist")
        add({"chords"});
    if (role == "rhythm_specialist" || role == "rhythmic_analyst" || role == "percussion_specialist" || role == "expression_specialist" ||
        role == "mix_texture_reviewer")
        add({"velocities"});
    if (role == "melody_specialist" || role == "counterpoint_specialist" || role == "form_specialist") add({"motifs", "motif_notes"});
    if (role == "lead_composer" || role == "form_specialist" || role == "genre_specialist" || role == "transition_specialist")
        add({"energy", "constraints", "constraint_values"});
    if (role == "orchestrator" || role == "mix_texture_reviewer") add({"bar_registers"});
    add({"motifs", "constraints", "energy"});  // motif names/identities, constraint ids and section energy are always kept
    return {n.begin(), n.end()};
}

ContextSummary compressContext(const Snapshot& s, const ContextOptions& o) {
    ContextSummary out;
    out.needs = roleContextNeeds(o.role);
    if (!o.role.empty() && !findRoleProfile(o.role)) {
        out.error = "orch.ctx.bad_options: unknown role";
        return out;
    }
    if (o.maxBytes < kMinContextBytes || o.maxBytes > kMaxContextBytes) {
        out.error = "orch.ctx.bad_options: maxBytes must be 1024..65536";
        return out;
    }
    if (o.maxTokens && *o.maxTokens < kMinContextBytes / kBytesPerTokenEstimate) {
        out.error = "orch.ctx.bad_options: maxTokens must be >= 256";
        return out;
    }
    const int total = s.timeline.totalBars;
    const bool focus = o.focusFromBar != 0 || o.focusToBar != 0;
    if (focus && (o.focusFromBar < 1 || o.focusToBar < o.focusFromBar || o.focusToBar > std::max(total, 1) || o.focusToBar - o.focusFromBar >= 64)) {
        out.error = "orch.ctx.bad_options: focus window must be 1..totalBars, at most 64 bars";
        return out;
    }
    out.budget = o.maxBytes;
    if (o.maxTokens) out.budget = std::min(out.budget, *o.maxTokens * kBytesPerTokenEstimate);

    const Composition& c = s.project.score;
    const auto bars = barFeatures(c, total);
    const std::set<std::string> needs(out.needs.begin(), out.needs.end());

    // compact (chore C24): the last resort, after every droppable class the role does not need is gone. Per-section
    // features then leave out their section label, which the sections list already holds in the same order with the
    // same start bar (`from`), so no information is lost; every summary that fit before is unchanged byte for byte.
    auto build = [&](ContextDetail detail, const std::set<std::string>& drop, bool compact) {
        Json j = Json::object();
        j["schema"] = "midigenesis.context";
        j["version"] = 1;
        j["revision"] = s.contentRevision;
        j["sequence"] = static_cast<std::int64_t>(s.sequence);
        j["detail"] = contextDetailName(detail);
        Json h = Json::object();
        h["ppq"] = s.timeline.ppq;
        h["key"] = s.timeline.key;
        Json meters = Json::array();
        for (const auto& m : s.timeline.meters) meters.push(m);
        h["meters"] = meters;
        Json tempos = Json::array();
        for (double t : s.timeline.tempos) tempos.push(t);
        h["tempos"] = tempos;
        h["total_bars"] = total;
        j["header"] = h;
        Json secs = Json::array();
        for (const auto& sec : s.timeline.sections) {
            Json x = Json::object();
            x["label"] = sec.label;
            x["type"] = sec.type;
            x["start_bar"] = sec.startBar + 1;
            x["bars"] = sec.bars;
            x["energy"] = sec.energy;
            x["tension"] = sec.tension;
            x["locked"] = sec.locked;
            secs.push(x);
        }
        j["sections"] = secs;
        Json tracks = Json::array();
        for (const auto& t : c.tracks) {
            Json x = Json::object();
            x["name"] = t.name;
            x["role"] = roleName(t.role);
            x["channel"] = t.channel + 1;
            x["program"] = t.program;
            x["engine"] = t.engine;
            x["locked"] = t.locked;
            x["notes"] = static_cast<std::int64_t>(t.notes.size());
            int lo = 128, hi = -1;
            for (const auto& n : t.notes) {
                lo = std::min(lo, n.pitch);
                hi = std::max(hi, n.pitch);
            }
            if (hi >= 0) {
                x["low"] = lo;
                x["high"] = hi;
            }
            tracks.push(x);
        }
        j["tracks"] = tracks;
        Json motifs = Json::array();
        for (const auto& m : s.motifs) {
            Json x = Json::object();
            x["name"] = m.name;
            x["phrase"] = m.phrase;
            x["identity"] = m.identity;
            x["length"] = static_cast<std::int64_t>(m.notes.size());
            if (!drop.count("motif_notes")) x["notes"] = mgl::motifContent(m.notes);
            motifs.push(x);
        }
        j["motifs"] = motifs;
        Json cons = Json::array();
        for (const auto& k : s.constraints) {
            Json x = Json::object();
            x["id"] = k.id;
            x["kind"] = constraintKindName(k.kind);
            x["hard"] = k.hard;
            x["owner"] = k.owner;
            if (!drop.count("constraint_values")) {
                std::size_t shortenedFrom = 0;
                x["value"] = safeValue(k.value, shortenedFrom);
                if (shortenedFrom > 0) x["shortened_from_bytes"] = static_cast<std::int64_t>(shortenedFrom);  // MG-4314: never cut silently
            }
            cons.push(x);
        }
        j["constraints"] = cons;
        Json locks = Json::object();
        Json lt = Json::array(), ln = Json::array(), lc = Json::array(), ls = Json::array();
        for (const auto& x : s.locks.tracks) lt.push(x);
        for (auto x : s.locks.notes) ln.push(static_cast<std::int64_t>(x));
        for (auto x : s.locks.chords) lc.push(static_cast<std::int64_t>(x));
        for (const auto& x : s.locks.sections) ls.push(x);
        locks["tracks"] = lt;
        locks["notes"] = ln;
        locks["chords"] = lc;
        locks["sections"] = ls;
        j["locks"] = locks;
        Json feats = Json::array();
        if (detail == ContextDetail::Bars) {
            for (int b = 1; b <= total; ++b) feats.push(barEntry(b, b, bars[static_cast<std::size_t>(b - 1)], drop));
        } else if (detail == ContextDetail::Runs) {
            for (int b = 1; b <= total;) {
                int e = b;
                while (e < total && bars[static_cast<std::size_t>(e)].sameAs(bars[static_cast<std::size_t>(b - 1)])) ++e;
                feats.push(barEntry(b, e, bars[static_cast<std::size_t>(b - 1)], drop));
                b = e + 1;
            }
        } else {
            for (const auto& sec : s.timeline.sections) {
                BarFeature agg;
                for (int b = sec.startBar + 1; b <= sec.startBar + sec.bars && b <= total; ++b) {
                    const auto& f = bars[static_cast<std::size_t>(b - 1)];
                    for (const auto& ch : f.chords)
                        if (std::find(agg.chords.begin(), agg.chords.end(), ch) == agg.chords.end()) agg.chords.push_back(ch);
                    for (const auto& [name, tf] : f.tracks) {
                        auto& a = agg.tracks[name];
                        a.n += tf.n;
                        a.lo = std::min(a.lo, tf.lo);
                        a.hi = std::max(a.hi, tf.hi);
                        a.velSum += tf.velSum;
                    }
                }
                Json x = barEntry(sec.startBar + 1, sec.startBar + std::max(sec.bars, 1), agg, drop);
                if (!compact) x["section"] = sec.label;
                feats.push(x);
            }
        }
        j["features"] = feats;
        if (focus) {
            Json fa = Json::array();
            for (int b = o.focusFromBar; b <= o.focusToBar && b <= total; ++b) fa.push(barEntry(b, b, bars[static_cast<std::size_t>(b - 1)], {}));
            j["focus"] = fa;
        }
        Json r = Json::object();
        r["revision"] = s.contentRevision;
        r["note_query"] = "exact notes by track and bar range, or by note id, for this revision";
        j["retrieval"] = r;
        Json om = Json::array();
        for (const auto& d : drop) om.push(d);
        j["omitted"] = om;
        return Built{j, j.dump()};
    };

    struct Attempt {
        ContextDetail detail;
        std::set<std::string> drop;
        bool compact;
    };
    std::vector<Attempt> attempts = {{ContextDetail::Bars, {}, false}, {ContextDetail::Runs, {}, false}, {ContextDetail::Sections, {}, false}};
    std::set<std::string> drop;
    for (const auto& d : droppable())
        if (!needs.count(d)) {
            drop.insert(d);
            attempts.push_back({ContextDetail::Sections, drop, false});
        }
    attempts.push_back({ContextDetail::Sections, drop, true});
    std::size_t smallest = static_cast<std::size_t>(-1);
    for (const auto& [detail, dr, compact] : attempts) {
        auto b = build(detail, dr, compact);
        smallest = std::min(smallest, b.text.size());
        if (b.text.size() <= out.budget) {
            out.context = std::move(b.context);
            out.text = std::move(b.text);
            out.bytes = out.text.size();
            out.estimatedTokens = (out.bytes + kBytesPerTokenEstimate - 1) / kBytesPerTokenEstimate;
            out.detail = detail;
            out.omitted.assign(dr.begin(), dr.end());
            return out;
        }
    }
    out.error = "orch.ctx.budget_too_small: the smallest summary keeping every lock, reference and needed class is " + std::to_string(smallest) +
                " bytes; the budget is " + std::to_string(out.budget);
    return out;
}

NoteRetrieval retrieveNotes(const Snapshot& s, const NoteQuery& q) {
    NoteRetrieval out;
    out.revision = s.contentRevision;
    if (q.maxNotes < 1 || q.maxNotes > kMaxRetrievedNotes) {
        out.error = "orch.ctx.bad_query: maxNotes must be 1..1024";
        return out;
    }
    const Composition& c = s.project.score;
    std::vector<RetrievedNote> found;
    if (!q.ids.empty()) {
        std::set<StableId> want(q.ids.begin(), q.ids.end()), seen;
        for (const auto& t : c.tracks)
            for (const auto& n : t.notes)
                if (want.count(n.id)) {
                    found.push_back({n.id, t.name, detail::barOf(c, n.start), n.start, n.duration, n.pitch, n.velocity, n.locked || t.locked});
                    seen.insert(n.id);
                }
        for (auto id : want)
            if (!seen.count(id)) out.missing.push_back(id);
    } else {
        const Track* t = detail::trackByName(c, q.track);
        if (!t) {
            out.error = "orch.ctx.bad_query: unknown track";
            return out;
        }
        if (q.fromBar < 1 || q.toBar < q.fromBar) {
            out.error = "orch.ctx.bad_query: bar range must be 1-based and ordered";
            return out;
        }
        for (const auto& n : t->notes) {
            const int b = detail::barOf(c, n.start);
            if (b >= q.fromBar && b <= q.toBar) found.push_back({n.id, t->name, b, n.start, n.duration, n.pitch, n.velocity, n.locked || t->locked});
        }
    }
    std::map<std::string, std::size_t> order;
    for (std::size_t i = 0; i < c.tracks.size(); ++i) order.emplace(c.tracks[i].name, i);
    std::stable_sort(found.begin(), found.end(), [&](const RetrievedNote& a, const RetrievedNote& b) {
        return std::make_tuple(order[a.track], a.start, a.pitch, a.id) < std::make_tuple(order[b.track], b.start, b.pitch, b.id);
    });
    if (found.size() > q.maxNotes) {
        found.resize(q.maxNotes);
        out.truncated = true;
    }
    out.notes = std::move(found);
    return out;
}

Json retrievalToJson(const NoteRetrieval& r) {
    Json j = Json::object();
    j["revision"] = r.revision;
    j["truncated"] = r.truncated;
    j["error"] = r.error;
    Json ns = Json::array();
    for (const auto& n : r.notes) {
        Json x = Json::object();
        x["id"] = static_cast<std::int64_t>(n.id);
        x["track"] = n.track;
        x["bar"] = n.bar;
        x["start"] = static_cast<std::int64_t>(n.start);
        x["duration"] = static_cast<std::int64_t>(n.duration);
        x["pitch"] = n.pitch;
        x["velocity"] = n.velocity;
        x["locked"] = n.locked;
        ns.push(x);
    }
    j["notes"] = ns;
    Json m = Json::array();
    for (auto id : r.missing) m.push(static_cast<std::int64_t>(id));
    j["missing"] = m;
    return j;
}

OutputHeadroom outputHeadroom(std::optional<std::int64_t> windowTokens, std::int64_t estimatedInputTokens, std::int64_t requestedOutputTokens) {
    OutputHeadroom h;
    if (windowTokens && *windowTokens > 0) h.window = windowTokens;
    h.estimatedInput = std::max<std::int64_t>(0, estimatedInputTokens);
    h.requestedOutput = requestedOutputTokens;
    const std::string k = std::to_string(h.estimatedInput);
    if (!h.window) {
        h.line = "output headroom: unknown (no context window stated); estimated input " + k + " tokens, requested " +
                 (requestedOutputTokens > 0 ? std::to_string(requestedOutputTokens) : std::string("no output limit"));
        return h;
    }
    h.left = std::max<std::int64_t>(0, *h.window - h.estimatedInput);
    h.line = "output headroom: " + std::to_string(*h.left) + " of " + std::to_string(*h.window) +
             " tokens left after an estimated input of " + k + "; ";
    if (requestedOutputTokens <= 0) {
        h.line += "no output limit stated";
        return h;
    }
    h.shortfall = std::max<std::int64_t>(0, requestedOutputTokens - *h.left);
    h.fits = h.shortfall == 0;
    const std::string r = std::to_string(requestedOutputTokens);
    h.line += *h.fits ? "the requested " + r + " fit" : "the requested " + r + " do not fit (short by " + std::to_string(h.shortfall) + ")";
    return h;
}

}  // namespace mg::orch
