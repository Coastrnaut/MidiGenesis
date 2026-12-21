// MG-3595 (design v2 F8, minimum stage): source-preserving refresh of a chart version. See chart_refresh.h.
#include "midigenesis/workspace/chart_refresh.h"

#include <algorithm>
#include <map>
#include <set>
#include <tuple>

#include "midigenesis/core/articulation_names.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/chart_check.h"
#include "midigenesis/workspace/chart_project.h"

namespace mg::ws::chartproj {

namespace {

std::string metaOf(const Composition& c, const char* key) {
    auto it = c.metadata.find(key);
    return it == c.metadata.end() ? std::string() : it->second;
}

std::string str(std::int64_t v) { return std::to_string(v); }

using NoteKey = std::tuple<Tick, Tick, int, int, int>;
NoteKey keyOf(const Note& n) { return {n.start, n.duration, n.pitch, n.velocity, static_cast<int>(n.articulation)}; }
bool sameEvent(const Note& a, const Note& b) { return keyOf(a) == keyOf(b); }

const char* controlName(ControlType t) {
    switch (t) {
        case ControlType::ProgramChange: return "program";
        case ControlType::ControlChange: return "cc";
        case ControlType::PitchBend: return "bend";
        case ControlType::ChannelPressure: return "channel_pressure";
        case ControlType::PolyPressure: return "poly_pressure";
    }
    return "cc";
}

std::string laneLabel(std::size_t i, const Track& t) { return "lane " + std::to_string(i) + " (" + t.name + ")"; }

// The first difference that a note and control delta cannot carry, in FR-004 order; empty when there is none.
std::string firstMismatch(const Composition& base, const Composition& cur) {
    if (base.title != cur.title) return "title: \"" + base.title + "\" became \"" + cur.title + "\"";
    if (!(base.key == cur.key) || base.keyDeclared != cur.keyDeclared) return "key: the song's key changed";
    if (base.keyChanges != cur.keyChanges) return "key changes: " + str(static_cast<std::int64_t>(base.keyChanges.size())) + " became " + str(static_cast<std::int64_t>(cur.keyChanges.size())) + " or one of them changed";
    const auto& tb = base.timeMap;
    const auto& tc = cur.timeMap;
    if (tb.ppq() != tc.ppq()) return "tempo map: resolution " + str(tb.ppq()) + " became " + str(tc.ppq());
    if (base.tempoDeclared != cur.tempoDeclared) return "tempo map: the declared tempo changed";
    for (std::size_t i = 0; i < std::max(tb.tempos().size(), tc.tempos().size()); ++i) {
        if (i >= tb.tempos().size()) return "tempo map: a tempo at tick " + str(tc.tempos()[i].tick) + " was added";
        if (i >= tc.tempos().size()) return "tempo map: the tempo at tick " + str(tb.tempos()[i].tick) + " was removed";
        const auto& a = tb.tempos()[i];
        const auto& b = tc.tempos()[i];
        if (a.tick != b.tick || a.microsPerQuarter != b.microsPerQuarter)
            return "tempo map: tick " + str(a.tick) + " " + str(a.microsPerQuarter) + " us became tick " + str(b.tick) + " " + str(b.microsPerQuarter) + " us";
    }
    for (std::size_t i = 0; i < std::max(tb.meters().size(), tc.meters().size()); ++i) {
        if (i >= tb.meters().size()) return "metre map: a metre at bar " + str(tc.meters()[i].bar) + " was added";
        if (i >= tc.meters().size()) return "metre map: the metre at bar " + str(tb.meters()[i].bar) + " was removed";
        const auto& a = tb.meters()[i];
        const auto& b = tc.meters()[i];
        if (a.bar != b.bar || a.numerator != b.numerator || a.denominator != b.denominator)
            return "metre map: bar " + str(a.bar) + " " + str(a.numerator) + "/" + str(a.denominator) + " became bar " + str(b.bar) + " " + str(b.numerator) + "/" + str(b.denominator);
    }
    for (std::size_t i = 0; i < std::max(base.sections.size(), cur.sections.size()); ++i) {
        if (i >= base.sections.size()) return "sections: section " + str(static_cast<std::int64_t>(i)) + " (" + cur.sections[i].label + ") was added";
        if (i >= cur.sections.size()) return "sections: section " + str(static_cast<std::int64_t>(i)) + " (" + base.sections[i].label + ") was removed";
        Section a = base.sections[i], b = cur.sections[i];
        a.locked = b.locked = false;  // a section lock is reported in locks.changed, never a mismatch
        if (!(a == b)) return "sections: section " + str(static_cast<std::int64_t>(i)) + " (" + base.sections[i].label + ") changed";
    }
    if (base.chords != cur.chords) return "chords: the chord list changed";
    if (base.motifs != cur.motifs) return "motifs: the motif list changed";
    if (base.seed != cur.seed) return "seed: " + std::to_string(base.seed) + " became " + std::to_string(cur.seed);
    if (base.tracks.size() != cur.tracks.size())
        return "lanes: " + str(static_cast<std::int64_t>(base.tracks.size())) + " lanes became " + str(static_cast<std::int64_t>(cur.tracks.size()));
    for (std::size_t i = 0; i < base.tracks.size(); ++i) {
        const Track& a = base.tracks[i];
        const Track& b = cur.tracks[i];
        const std::string at = laneLabel(i, a);
        if (a.id != b.id) return at + ": lane id " + std::to_string(a.id) + " became " + std::to_string(b.id);
        if (a.name != b.name) return at + ": name became \"" + b.name + "\"";
        if (a.role != b.role) return at + ": role " + roleName(a.role) + " became " + roleName(b.role);
        if (a.channel != b.channel) return at + ": channel " + str(a.channel) + " became " + str(b.channel);
        if (a.program != b.program) return at + ": program " + str(a.program) + " became " + str(b.program);
        if (a.sourcePort != b.sourcePort || a.sourceChannel != b.sourceChannel || a.sourceTrack != b.sourceTrack)  // MG-2177
            return at + ": source route changed";
    }
    return {};
}

void refuse(RefreshResult& r, std::string code, std::string message) {
    r.verdict = "refused";
    r.notes.clear();
    r.controls.clear();
    r.reproduces = false;
    r.refusals.push_back({std::move(code), std::move(message)});
}

bool lanesEqual(const Track& a, const Track& b) {
    if (a.notes.size() != b.notes.size() || a.controls != b.controls) return false;
    std::vector<NoteKey> x, y;
    for (const auto& n : a.notes) x.push_back(keyOf(n));
    for (const auto& n : b.notes) y.push_back(keyOf(n));
    std::sort(x.begin(), x.end());
    std::sort(y.begin(), y.end());
    return x == y;
}

Json noteJson(const Note& n) {
    Json o = Json::object();
    o["id"] = Json(static_cast<std::uint64_t>(n.id));
    o["start"] = Json(static_cast<std::int64_t>(n.start));
    o["duration"] = Json(static_cast<std::int64_t>(n.duration));
    o["pitch"] = n.pitch;
    o["velocity"] = n.velocity;
    o["articulation"] = exporter::articulationName(n.articulation);
    return o;
}

Json controlJson(const ControlEvent& c) {
    Json o = Json::object();
    o["tick"] = Json(static_cast<std::int64_t>(c.tick));
    o["type"] = controlName(c.type);
    o["a"] = c.a;
    o["b"] = c.b;
    return o;
}

Json traceJson(const chart::NoteTrace& t) {
    Json o = Json::object();
    o["key"] = t.key;
    o["event"] = t.event;
    o["placement"] = t.placement;
    o["repeat"] = t.repeat;
    o["part"] = t.part;
    o["derivation"] = t.derivation;
    o["parent"] = t.parent;
    o["child"] = t.child;
    return o;
}

}  // namespace

namespace detail {

Composition applyDelta(const Composition& base, const RefreshResult& r) {
    Composition out = base;
    for (std::size_t li = 0; li < out.tracks.size(); ++li) {
        Track& t = out.tracks[li];
        std::map<StableId, const NoteDelta*> byId;
        std::vector<Note> inserted;
        for (const auto& d : r.notes) {
            if (d.lane != static_cast<int>(li)) continue;
            if (d.kind == "insert") inserted.push_back(*d.after);
            else byId[d.id] = &d;
        }
        std::vector<Note> notes;
        for (const auto& n : t.notes) {
            auto it = byId.find(n.id);
            if (it == byId.end()) notes.push_back(n);
            else if (it->second->kind == "replace") notes.push_back(*it->second->after);
        }
        notes.insert(notes.end(), inserted.begin(), inserted.end());
        t.notes = std::move(notes);
        // controls: replacements and deletes by base position, inserts before their position
        const std::size_t nb = t.controls.size();
        std::vector<std::optional<ControlEvent>> slot(t.controls.begin(), t.controls.end());
        std::map<std::size_t, std::vector<ControlEvent>> before;
        for (const auto& d : r.controls) {
            if (d.lane != static_cast<int>(li)) continue;
            const auto at = static_cast<std::size_t>(d.at);
            if (d.kind == "insert") before[at].push_back(*d.after);
            else if (at < nb) slot[at] = d.kind == "replace" ? d.after : std::nullopt;
        }
        std::vector<ControlEvent> controls;
        for (std::size_t i = 0; i <= nb; ++i) {
            if (auto it = before.find(i); it != before.end()) controls.insert(controls.end(), it->second.begin(), it->second.end());
            if (i < nb && slot[i]) controls.push_back(*slot[i]);
        }
        t.controls = std::move(controls);
    }
    return out;
}

}  // namespace detail

namespace {
Result<RefreshResult> refreshImpl(const Composition& score, const std::string& revision, bool dropOneTrace);
}  // namespace

Result<RefreshResult> refreshFromScore(const Composition& score, const std::string& revision) { return refreshImpl(score, revision, false); }

namespace detail {
Result<RefreshResult> refreshDroppingOneTrace(const Composition& score, const std::string& revision) { return refreshImpl(score, revision, true); }
}  // namespace detail

namespace {
Result<RefreshResult> refreshImpl(const Composition& score, const std::string& revision, bool dropOneTrace) {
    RefreshResult r;
    r.revision = revision;
    r.timing = metaOf(score, kTimingKey);
    r.writer = metaOf(score, kWriterKey);
    r.dialect = metaOf(score, kDialectKey);
    r.sourceSha256 = metaOf(score, kSourceShaKey);
    for (const auto& t : score.tracks) {
        r.currentNotes += static_cast<int>(t.notes.size());
        if (t.locked) r.lockedLanes.push_back(t.name);
        for (const auto& n : t.notes)
            if (n.locked) r.lockedNotes.push_back(n.id);
    }
    auto src = chartSourceOf(score);
    if (!src.ok()) {
        refuse(r, src.error().code, src.error().message);
        return r;
    }
    r.text = src.value();
    const auto dialect = chart::dialectFromName(r.dialect);
    if (!dialect) {
        refuse(r, "chart.project.no_source", "the version names no MG Chart dialect");
        return r;
    }
    const std::string sha = sha256Hex(r.text);
    if (r.sourceSha256 != sha) {
        refuse(r, "chart.refresh.source_mismatch", "the kept source SHA-256 " + r.sourceSha256 + " is not the text's " + sha);
        return r;
    }
    if (r.timing != chart::kTimingRules) {
        refuse(r, "chart.refresh.timing_version", "the version was built with timing rules '" + r.timing + "', not " + chart::kTimingRules);
        return r;
    }
    const chart::ChartCheck check = chart::checkChart(r.text, *dialect);  // F1: its findings are the diagnostics
    r.diagnostics = chart::checkJson(check)["findings"];
    if (!check.accepted) {
        for (const auto& f : check.findings)
            if (f.severity == chart::Severity::Error &&
                std::none_of(r.refusals.begin(), r.refusals.end(), [&](const RefreshRefusal& x) { return x.code == f.code; }))
                refuse(r, f.code, f.message);
        return r;
    }
    chart::ExpandOptions opt;
    if (!metaOf(score, kBuildDateKey).empty()) opt.buildDate = metaOf(score, kBuildDateKey);
    auto env = chartEnvelope(r.text, *dialect, r.writer, opt);  // the import path itself (FR-003)
    if (!env.ok()) {
        refuse(r, env.error().code, env.error().message);
        return r;
    }
    // Both scores are compared in their stored form (the workspace's serialization): an in-memory chart score carries a
    // source channel without a source port, which the serialization does not keep (MG-3582: both or neither).
    auto stored = [](const Composition& c) { return compositionFromJson(toJson(c)); };
    auto baseStored = stored(env.value().score);
    auto curStored = stored(score);
    if (!baseStored.ok()) return baseStored.error();
    if (!curStored.ok()) return curStored.error();
    const Composition& base = baseStored.value();
    const Composition& current = curStored.value();
    // traces: the same build once more, with the same options as chartEnvelope (the writer names the model)
    std::map<StableId, chart::NoteTrace> traces;
    {
        chart::ExpandOptions withWriter = opt;
        withWriter.model = r.writer;
        auto built = chart::compileChart(r.text, *dialect, withWriter);
        if (!built.ok()) return built.error();  // chartEnvelope built it a moment ago: an internal fault
        const auto out = std::move(built).take();
        (void)chart::toComposition(out.song, out.doc, &traces);
        if (dropOneTrace && !traces.empty()) traces.erase(traces.begin());  // test seam only
    }
    std::map<std::string, int> keyCount, fanOut;
    for (const auto& t : base.tracks) {
        r.baseNotes += static_cast<int>(t.notes.size());
        for (const auto& n : t.notes) {
            auto it = traces.find(n.id);
            if (it == traces.end()) continue;
            ++r.traced;
            ++keyCount[it->second.key];
            ++fanOut[it->second.event];
        }
    }
    for (const auto& [k, c] : keyCount)
        if (c > 1) r.traceCollisions += c;
    if (r.traced != r.baseNotes) {  // every base note must be traced, or the delta could not name where an edit came from
        refuse(r, "chart.refresh.untraced", std::to_string(r.baseNotes - r.traced) + " of " + std::to_string(r.baseNotes) +
                                                " notes of the rebuilt chart have no trace");
        return r;
    }
    // MG-3599: a version-2 song's chord list is its CHORDS lines; a changed chord cannot be carried back into them.
    if ((metaOf(base, kVersionKey) == "2" || metaOf(base, kVersionKey) == "3") && base.chords != current.chords) {
        std::string m = "chords: the chord list changed";
        for (std::size_t i = 0; i < std::max(base.chords.size(), current.chords.size()); ++i) {
            const auto label = [](const ChordEvent& c) { return c.symbol + " at tick " + std::to_string(c.start) + " for " + std::to_string(c.duration); };
            if (i >= base.chords.size()) { m = "chords: " + label(current.chords[i]) + " was added"; break; }
            if (i >= current.chords.size()) { m = "chords: " + label(base.chords[i]) + " was removed"; break; }
            if (!(base.chords[i] == current.chords[i])) { m = "chords: " + label(base.chords[i]) + " became " + label(current.chords[i]); break; }
        }
        r.mismatch = m;
        refuse(r, "chart.refresh.chords", "the declared chords cannot be refreshed from the score: " + m);
        return r;
    }
    if (auto m = firstMismatch(base, current); !m.empty()) {
        r.mismatch = m;
        refuse(r, "chart.refresh.unrepresentable", "this edit cannot be carried as a note and control delta: " + m);
        return r;
    }
    // non-deciding differences, reported only (FR-010)
    for (std::size_t li = 0; li < base.tracks.size(); ++li) {
        const Track& a = base.tracks[li];
        const Track& b = current.tracks[li];
        const std::string at = laneLabel(li, a);
        if (a.locked != b.locked) r.lockChanges.push_back(at + " locked: " + (a.locked ? "true" : "false") + " -> " + (b.locked ? "true" : "false"));
        if (a.muted != b.muted) r.otherChanges.push_back(at + ": muted");
        if (a.solo != b.solo) r.otherChanges.push_back(at + ": solo");
        if (a.group != b.group) r.otherChanges.push_back(at + ": group");
        if (a.engine != b.engine) r.otherChanges.push_back(at + ": engine");
    }
    for (std::size_t i = 0; i < base.sections.size(); ++i)
        if (base.sections[i].locked != current.sections[i].locked)
            r.lockChanges.push_back("section " + std::to_string(i) + " (" + base.sections[i].label + ") locked: " + (base.sections[i].locked ? "true" : "false") + " -> " +
                                    (current.sections[i].locked ? "true" : "false"));
    std::set<std::string> metaKeys;
    for (const auto& [k, v] : base.metadata) metaKeys.insert(k);
    for (const auto& [k, v] : current.metadata) metaKeys.insert(k);
    for (const auto& k : metaKeys)
        if (k.rfind("mgchart.", 0) != 0 && metaOf(base, k.c_str()) != metaOf(current, k.c_str())) r.otherChanges.push_back("metadata " + k);
    // note ids must bind: each id at most once per score
    const auto uniqueIds = [](const Composition& c) {
        std::set<StableId> seen;
        for (const auto& t : c.tracks)
            for (const auto& n : t.notes)
                if (!seen.insert(n.id).second) return false;
        return true;
    };
    if (!uniqueIds(base) || !uniqueIds(current)) {
        refuse(r, "chart.refresh.not_reproduced", "a note id appears twice in one score, so the delta cannot bind to it");
        return r;
    }
    std::map<StableId, const Note*> baseLocks;
    for (const auto& t : base.tracks)
        for (const auto& n : t.notes) baseLocks[n.id] = &n;
    for (std::size_t li = 0; li < base.tracks.size(); ++li) {
        const Track& a = base.tracks[li];
        const Track& b = current.tracks[li];
        std::map<StableId, const Note*> now;
        for (const auto& n : b.notes) now[n.id] = &n;
        std::set<StableId> was;
        for (const auto& n : a.notes) {
            was.insert(n.id);
            auto it = now.find(n.id);
            if (it != now.end() && sameEvent(n, *it->second)) {
                if (n.motifId != it->second->motifId)  // a label-only edit is not musical: reported, never in the delta
                    r.otherChanges.push_back("note " + std::to_string(n.id) + " motif label");
                continue;
            }
            NoteDelta d;
            d.kind = it == now.end() ? "delete" : "replace";
            d.lane = static_cast<int>(li);
            d.laneName = a.name;
            d.id = n.id;
            d.before = n;
            if (it != now.end()) d.after = *it->second;
            if (auto tr = traces.find(n.id); tr != traces.end()) {
                d.trace = tr->second;
                d.fanOut = fanOut[tr->second.event];
            }
            r.notes.push_back(std::move(d));
        }
        for (const auto& n : b.notes) {
            if (auto bl = baseLocks.find(n.id); bl != baseLocks.end() && bl->second->locked != n.locked)
                r.lockChanges.push_back("note " + std::to_string(n.id) + " locked: " + (bl->second->locked ? "true" : "false") + " -> " + (n.locked ? "true" : "false"));
            if (was.count(n.id)) continue;
            NoteDelta d;
            d.kind = "insert";
            d.lane = static_cast<int>(li);
            d.laneName = b.name;
            d.id = n.id;
            d.after = n;
            r.notes.push_back(std::move(d));
        }
        // controls: equal leading and trailing runs kept, the rest replaced pairwise, then inserted or deleted
        const auto& x = a.controls;
        const auto& y = b.controls;
        std::size_t p = 0;
        while (p < x.size() && p < y.size() && x[p] == y[p]) ++p;
        std::size_t s = 0;
        while (s < x.size() - p && s < y.size() - p && x[x.size() - 1 - s] == y[y.size() - 1 - s]) ++s;
        const std::size_t mb = x.size() - p - s, mc = y.size() - p - s, m = std::min(mb, mc);
        for (std::size_t i = 0; i < m; ++i)
            r.controls.push_back({"replace", static_cast<int>(li), a.name, static_cast<int>(p + i), x[p + i], y[p + i]});
        for (std::size_t i = m; i < mb; ++i) r.controls.push_back({"delete", static_cast<int>(li), a.name, static_cast<int>(p + i), x[p + i], std::nullopt});
        for (std::size_t i = m; i < mc; ++i) r.controls.push_back({"insert", static_cast<int>(li), a.name, static_cast<int>(p + mb), std::nullopt, y[p + i]});
    }
    // proof (FR-007): the delta applied to the base gives the current score
    const Composition applied = detail::applyDelta(base, r);
    bool same = applied.tracks.size() == current.tracks.size();
    for (std::size_t li = 0; same && li < current.tracks.size(); ++li) same = lanesEqual(applied.tracks[li], current.tracks[li]);
    if (!same) {
        refuse(r, "chart.refresh.not_reproduced", "the delta applied to the rebuilt chart does not give the current score");
        return r;
    }
    r.reproduces = true;
    r.verdict = r.notes.empty() && r.controls.empty() ? "unchanged" : "delta";
    return r;
}

}  // namespace

Json refreshJson(const RefreshResult& r) {
    Json j = Json::object();
    j["schema"] = kRefreshSchema;
    j["verdict"] = r.verdict;
    // Top-level absent values are omitted (the strict MCP schema has one type per field); delta entries below keep
    // explicit nulls for old, new and trace where they do not apply.
    if (!r.revision.empty()) j["revision"] = r.revision;
    j["dialect"] = r.dialect;
    j["timing"] = r.timing;
    j["writer"] = r.writer;
    j["source_sha256"] = r.sourceSha256;
    j["text"] = r.text;
    if (r.verdict == "delta") {
        Json d = Json::object();
        d["schema"] = kDeltaSchema;
        d["source_sha256"] = r.sourceSha256;
        d["timing"] = r.timing;
        Json notes = Json::array();
        for (const auto& n : r.notes) {
            Json o = Json::object();
            o["kind"] = n.kind;
            o["lane"] = n.lane;
            o["lane_name"] = n.laneName;
            o["id"] = Json(static_cast<std::uint64_t>(n.id));
            o["old"] = n.before ? noteJson(*n.before) : Json();
            o["new"] = n.after ? noteJson(*n.after) : Json();
            if (n.kind != "insert") {
                o["trace"] = n.trace ? traceJson(*n.trace) : Json();
                o["fan_out"] = n.fanOut;
            }
            notes.push(std::move(o));
        }
        d["notes"] = std::move(notes);
        Json controls = Json::array();
        for (const auto& c : r.controls) {
            Json o = Json::object();
            o["kind"] = c.kind;
            o["lane"] = c.lane;
            o["lane_name"] = c.laneName;
            o["at"] = c.at;
            o["old"] = c.before ? controlJson(*c.before) : Json();
            o["new"] = c.after ? controlJson(*c.after) : Json();
            controls.push(std::move(o));
        }
        d["controls"] = std::move(controls);
        j["delta"] = std::move(d);  // present only on a delta
    }
    j["reproduces"] = r.reproduces;
    Json refusals = Json::array();
    for (const auto& x : r.refusals) {
        Json o = Json::object();
        o["code"] = x.code;
        o["message"] = x.message;
        refusals.push(std::move(o));
    }
    j["refusals"] = std::move(refusals);
    if (!r.mismatch.empty()) j["mismatch"] = r.mismatch;
    j["diagnostics"] = r.diagnostics;
    Json locks = Json::object();
    Json lanes = Json::array();
    for (const auto& l : r.lockedLanes) lanes.push(Json(l));
    Json notes = Json::array();
    for (auto id : r.lockedNotes) notes.push(Json(static_cast<std::uint64_t>(id)));
    Json changed = Json::array();
    for (const auto& c : r.lockChanges) changed.push(Json(c));
    locks["locked_lanes"] = std::move(lanes);
    locks["locked_notes"] = std::move(notes);
    locks["changed"] = std::move(changed);
    j["locks"] = std::move(locks);
    Json other = Json::array();
    for (const auto& c : r.otherChanges) other.push(Json(c));
    j["other_changes"] = std::move(other);
    Json counts = Json::object();
    counts["base_notes"] = r.baseNotes;
    counts["current_notes"] = r.currentNotes;
    counts["traced"] = r.traced;
    counts["trace_collisions"] = r.traceCollisions;
    j["counts"] = std::move(counts);
    return j;
}

}  // namespace mg::ws::chartproj
