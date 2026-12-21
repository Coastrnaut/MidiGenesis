// MG-3832: the transform trace of a compiled plan (see include/midigenesis/mgl/transform_trace.h).
#include "midigenesis/mgl/transform_trace.h"

#include <algorithm>
#include <map>
#include <set>

#include "midigenesis/mgl/compiler.h"

namespace mg::mgl {

namespace {

bool startsWith(const std::string& text, const char* prefix) { return text.rfind(prefix, 0) == 0; }

// The statements of one part in one section. A plan may use a section name twice, so each run of statements (they count
// from 1 in every section) is kept apart and the run that begins last before the step is taken.
std::vector<TraceStatement> statementsOf(const CompileResult& compiled, const TraceStep& step) {
    std::vector<TraceStatement> found, run;
    for (const auto& m : compiled.motifOccurrences) {
        if (m.track != step.track || m.section != step.section) continue;
        if (m.statement <= 1 || run.empty()) run.clear();
        run.push_back({m.statement, m.bar, m.operation, m.notes});
        if (run.front().bar <= step.bar) found = run;
    }
    return found;
}

std::string joinedOperations(const std::vector<TraceStatement>& statements) {
    std::string text;
    std::set<std::string> named;
    for (const auto& s : statements)
        if (named.insert(s.operation).second) text += (text.empty() ? "" : "; ") + s.operation;
    return text.empty() ? "as written" : text;
}

}  // namespace

TransformTrace transformTrace(const CompileResult& compiled) {
    TransformTrace trace;
    if (!compiled.composition) return trace;
    const Composition& song = *compiled.composition;
    struct Place {
        std::size_t track;
        Tick start;
    };
    std::map<StableId, Place> open;  // the notes that no step has named yet
    for (std::size_t t = 0; t < song.tracks.size(); ++t)
        for (const auto& n : song.tracks[t].notes) open.emplace(n.id, Place{t, n.start});
    trace.notes = open.size();
    const auto barAt = [&](Tick tick) { return song.timeMap.tickToBar(tick).bar + 1; };

    for (const auto& entry : compiled.sourceMap.entries) {
        if (entry.kind != SourceKind::Notes) continue;
        TraceStep step;
        std::optional<Place> first;
        for (StableId id : entry.noteIds) {
            const auto it = open.find(id);
            if (it == open.end()) continue;
            if (!first || it->second.start < first->start) first = it->second;
            ++step.notes;
            open.erase(it);
        }
        if (!first) continue;
        step.track = song.tracks[first->track].name;
        step.section = entry.section;
        step.bar = barAt(first->start);
        if (startsWith(entry.origin, "theme:") || startsWith(entry.origin, "phrase:")) {
            step.origin = entry.origin;
            step.statements = statementsOf(compiled, step);
            step.operation = joinedOperations(step.statements);
        } else if (entry.origin == "patch") {
            step.origin = entry.origin;
            step.operation = "written by a patch of the plan";
        } else if (entry.origin == "base_lock") {
            step.origin = entry.origin;
            step.operation = "kept from the locked song";
        } else {
            step.origin = "engine:" + entry.origin;
            step.operation = "written by the engine";
            for (const auto& f : compiled.familyCounts.fallbacks) {
                if (f.track != step.track || f.section != step.section || f.used != entry.origin) continue;
                step.fallback = TraceFallback{f.requested, f.used, f.code};
                step.operation = "written by the fallback engine";
                break;
            }
        }
        for (const auto& r : compiled.padBassRepairs) {
            const bool here = r.track == step.track && r.section == step.section && r.startBar < step.bar && step.bar <= r.startBar + std::max(r.bars, 1);
            if (!here) continue;
            step.repairs.insert(step.repairs.end(), r.reasons.begin(), r.reasons.end());
            step.operation += ", repaired by the pad and bass guard";
        }
        trace.steps.push_back(std::move(step));
    }

    // Notes that the source map does not name (none in a plan without patches that change them): said, not hidden.
    std::map<std::size_t, TraceStep> rest;
    for (const auto& [id, place] : open) {
        TraceStep& step = rest[place.track];
        const int bar = barAt(place.start);
        step.bar = step.notes == 0 ? bar : std::min(step.bar, bar);
        ++step.notes;
    }
    for (auto& [track, step] : rest) {
        step.track = song.tracks[track].name;
        step.origin = "unattributed";
        step.operation = "not named by the compile";
        trace.steps.push_back(std::move(step));
    }
    return trace;
}

Json transformTraceJson(const TransformTrace& trace) {
    Json steps = Json::array();
    for (const auto& s : trace.steps) {
        Json j = Json::object();
        j["track"] = s.track;
        j["section"] = s.section;
        j["bar"] = Json(s.bar);
        j["origin"] = s.origin;
        j["operation"] = s.operation;
        j["notes"] = Json(static_cast<std::uint64_t>(s.notes));
        if (!s.statements.empty()) {
            Json list = Json::array();
            for (const auto& x : s.statements) {
                Json e = Json::object();
                e["statement"] = Json(x.statement);
                e["bar"] = Json(x.bar);
                e["operation"] = x.operation;
                e["notes"] = Json(static_cast<std::uint64_t>(x.notes));
                list.push(e);
            }
            j["statements"] = list;
        }
        if (s.fallback) {
            Json f = Json::object();
            f["requested"] = s.fallback->requested;
            f["used"] = s.fallback->used;
            f["code"] = s.fallback->code;
            j["fallback"] = f;
        }
        if (!s.repairs.empty()) {
            Json list = Json::array();
            for (const auto& r : s.repairs) list.push(Json(r));
            j["repairs"] = list;
        }
        steps.push(j);
    }
    Json out = Json::object();
    out["steps"] = steps;
    out["notes"] = Json(static_cast<std::uint64_t>(trace.notes));
    return out;
}

}  // namespace mg::mgl
