// MG-3649: mg.edit.trace/1. See include/midigenesis/mgl/edit_trace.h.
#include "midigenesis/mgl/edit_trace.h"

#include <algorithm>
#include <tuple>

#include "midigenesis/core/project.h"
#include "midigenesis/midi/match.h"
#include "midigenesis/midi/note_events.h"

namespace mg::chart {
namespace {

using Row = std::array<int, 4>;  // absolute start, duration, pitch, velocity

struct Scoped {
    Row row{};
    std::string traceKey;  // "" when the note has no MG-3595 trace
    std::string midiId;    // "" when no MIDI note matched
};

struct Side {
    int begin = 0, end = 0;
    std::vector<Scoped> notes;  // the section's notes in extraction order (scope index = position + 1)
};

int sectionTicks(const Section& s) {
    int ticks = 0;
    for (const auto& m : s.metres) ticks += m.num * 1920 / m.den;
    return ticks;
}

// The lane's notes of one section in chart-extract's order, each with its trace key and `events` MIDI id.
Result<Side> sideOf(const std::string& text, Dialect dialect, int laneIndex, const std::string& trackName, int section) {
    Side side;
    if (text.empty()) return side;
    auto built = compileChart(text, dialect);
    if (!built) return built.error();
    const auto& doc = built->doc;
    if (section < 1 || static_cast<std::size_t>(section) > doc.sections.size())
        return Result<Side>::fail("chart.trace.section", "the chart has no section " + std::to_string(section));
    for (int i = 0; i + 1 < section; ++i) side.begin += sectionTicks(doc.sections[static_cast<std::size_t>(i)]);
    side.end = side.begin + sectionTicks(doc.sections[static_cast<std::size_t>(section - 1)]);
    std::map<StableId, NoteTrace> traces;
    const auto score = toComposition(built->song, doc, &traces);
    if (static_cast<std::size_t>(laneIndex) >= score.tracks.size())
        return Result<Side>::fail("chart.trace.lane", "the chart has no lane " + trackName);
    std::vector<std::pair<Row, StableId>> rows;
    for (const auto& n : score.tracks[static_cast<std::size_t>(laneIndex)].notes) {
        const Row r{static_cast<int>(n.start), static_cast<int>(n.duration), n.pitch, n.velocity};
        const bool straddles = r[0] < side.end && r[0] + r[1] > side.end;
        if (r[0] >= side.begin && r[0] < side.end && !straddles) rows.emplace_back(r, n.id);  // straddlers are locked
    }
    std::stable_sort(rows.begin(), rows.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    // `events` ids of the lane's track, per (onset, pitch) in file order.
    std::map<std::pair<long long, int>, std::vector<std::string>> ids;
    if (!built->smf.empty()) {  // a chart with no notes writes no MIDI bytes
        auto events = midi::noteEvents(built->smf);
        if (!events) return events.error();
        for (const auto& e : events.value())
            if (e.trackName == trackName) ids[{static_cast<long long>(e.onset), e.pitch}].push_back(e.id);
    }
    std::map<std::pair<long long, int>, std::size_t> used;
    for (const auto& [r, id] : rows) {
        Scoped s;
        s.row = r;
        if (auto t = traces.find(id); t != traces.end()) s.traceKey = t->second.key;
        const std::pair<long long, int> key{r[0], r[2]};
        auto& k = used[key];
        if (auto it = ids.find(key); it != ids.end() && k < it->second.size()) s.midiId = it->second[k++];
        side.notes.push_back(std::move(s));
    }
    return side;
}

Json noteOf(const Row& r) {
    Json o = Json::object();
    o["onset"] = r[0];
    o["duration"] = r[1];
    o["pitch"] = r[2];
    o["velocity"] = r[3];
    return o;
}

Json orNull(const std::string& s) { return s.empty() ? Json() : Json(s); }

}  // namespace

Result<Json> editTrace(const TraceRequest& q) {
    using R = Result<Json>;
    const auto& info = dialectInfo(q.dialect);
    const int lane = info.laneIndex(q.lane);
    if (lane < 0) return R::fail("chart.trace.lane", "no lane " + q.lane + " in the dialect");
    const std::string trackName = info.lanes[static_cast<std::size_t>(lane)].trackName;
    auto before = sideOf(q.before, q.dialect, lane, trackName, q.section);
    if (!before) return before.error();
    auto after = sideOf(q.after, q.dialect, lane, trackName, q.section);
    if (!after) return after.error();
    const auto& B = before.value().notes;
    const auto& A = after.value().notes;

    struct Occ {
        std::string kind;
        int directive = 0;
        const Scoped* b = nullptr;
        const Scoped* a = nullptr;
        int index = 0;  // scope index of b
        bool paired = true;
        std::string reason;
        std::optional<Row> attempted;  // reverted: the attempted after
    };
    std::vector<Occ> occ;
    int unchanged = 0;
    std::vector<bool> aUsed(A.size(), false);
    auto directiveOf = [&](int i) {
        auto it = q.directiveOf.find(i);
        return it == q.directiveOf.end() ? 0 : it->second;
    };
    auto pairUp = [&](int i, const Scoped& b, const Scoped& a) {
        Occ o;
        o.directive = directiveOf(i);
        o.b = &b;
        o.a = &a;
        o.index = i;
        if (b.row == a.row) {
            auto rv = q.reverted.find(i);
            if (rv == q.reverted.end()) {
                ++unchanged;
                return;
            }
            o.kind = "reverted";
            o.reason = rv->second["reason"].asString("locked_overlap");
            Row t = b.row;
            if (rv->second.contains("to")) t[2] = static_cast<int>(rv->second["to"].asInt());
            o.attempted = t;
        } else if (q.trimmed.count(i)) {
            o.kind = "trimmed";
            o.reason = "same_pitch_trim";
        } else {
            o.kind = "changed";
        }
        occ.push_back(std::move(o));
    };
    if (q.indexed) {
        const int sectionBegin = after.value().begin;
        for (std::size_t k = 0; k < B.size(); ++k) {
            const int i = static_cast<int>(k + 1);
            const auto rr = q.removedReason.find(i);
            const bool gone = rr != q.removedReason.end() || k >= q.afterOf.size() || !q.afterOf[k];
            std::size_t hit = A.size();
            if (!gone) {
                Row want = *q.afterOf[k];
                want[0] += sectionBegin;
                for (std::size_t j = 0; j < A.size(); ++j)
                    if (!aUsed[j] && A[j].row == want) {
                        hit = j;
                        break;
                    }
            }
            if (hit < A.size()) {
                aUsed[hit] = true;
                pairUp(i, B[k], A[hit]);
            } else {
                Occ o;
                o.kind = "removed";
                o.directive = directiveOf(i);
                o.b = &B[k];
                o.index = i;
                o.paired = gone;
                o.reason = rr != q.removedReason.end() ? rr->second : gone ? "removed" : "not_found_in_result";
                occ.push_back(std::move(o));
            }
        }
    } else {
        auto events = [&](const std::vector<Scoped>& v) {
            std::vector<midi::NoteEvent> out;
            for (const auto& s : v) {
                midi::NoteEvent e;
                e.trackName = trackName;
                e.onset = s.row[0];
                e.end = s.row[0] + s.row[1];
                e.pitch = s.row[2];
                e.velocity = s.row[3];
                e.id = s.midiId;
                out.push_back(std::move(e));
            }
            return out;
        };
        const auto p = midi::pairEvents(events(B), events(A));
        std::vector<bool> bUsed(B.size(), false);
        for (const auto& pr : p.pairs) {
            bUsed[pr.a] = aUsed[pr.b] = true;
            pairUp(static_cast<int>(pr.a + 1), B[pr.a], A[pr.b]);
        }
        for (std::size_t k = 0; k < B.size(); ++k)
            if (!bUsed[k]) {
                Occ o;
                o.kind = "removed";
                o.directive = directiveOf(static_cast<int>(k + 1));
                o.b = &B[k];
                o.index = static_cast<int>(k + 1);
                o.paired = false;
                occ.push_back(std::move(o));
            }
    }
    for (std::size_t j = 0; j < A.size(); ++j)
        if (!aUsed[j]) {
            Occ o;
            o.kind = "added";
            o.directive = q.addedDirective;
            o.a = &A[j];
            o.paired = false;
            occ.push_back(std::move(o));
        }

    // MG-3692: declared generator notes take their directive by after note.
    std::map<int, std::int64_t> traced;
    if (!q.afterDirective.empty()) {
        const int sectionBegin = after.value().begin;
        std::vector<bool> taken(q.afterDirective.size(), false);
        for (auto& o : occ) {
            if (!o.a || (o.kind != "added" && o.kind != "changed" && o.kind != "trimmed")) continue;
            for (std::size_t k = 0; k < q.afterDirective.size(); ++k) {
                if (taken[k]) continue;
                Row want = q.afterDirective[k].first;
                want[0] += sectionBegin;
                if (want != o.a->row) continue;
                taken[k] = true;
                o.directive = q.afterDirective[k].second;
                break;
            }
        }
        // traced_notes: declared notes found among the result's notes (unchanged ones included).
        std::vector<bool> found(A.size(), false);
        for (const auto& [row, d] : q.afterDirective) {
            Row want = row;
            want[0] += sectionBegin;
            for (std::size_t j = 0; j < A.size(); ++j)
                if (!found[j] && A[j].row == want) {
                    found[j] = true;
                    ++traced[d];
                    break;
                }
        }
    }

    auto idOf = [](const Occ& o) { return o.b && !o.b->midiId.empty() ? o.b->midiId : o.a ? o.a->midiId : std::string(); };
    auto rowOf = [](const Occ& o) { return o.b ? o.b->row : o.a->row; };
    std::stable_sort(occ.begin(), occ.end(), [&](const Occ& x, const Occ& y) {
        const Row rx = rowOf(x), ry = rowOf(y);
        return std::make_tuple(x.directive, rx[0], rx[2], idOf(x)) < std::make_tuple(y.directive, ry[0], ry[2], idOf(y));
    });

    Json directives = Json::array();
    for (std::size_t d = 0; d < q.directives.size(); ++d) {
        Json x = Json::object();
        x["index"] = static_cast<int>(d);
        x["op"] = q.directives.asArray()[d]["op"];
        x["request_index"] = q.directives.asArray()[d]["request_index"];
        x["lane"] = q.lane;
        x["section"] = q.section;
        const Json& g = q.directives.asArray()[d]["generator"];
        if (g.isObject()) {  // MG-3692
            Json gen = g;
            if (gen["basis"].asString() == "declared") gen["traced_notes"] = traced[static_cast<int>(d)];
            x["generator"] = gen;
        }
        directives.push(x);
    }
    std::map<int, std::string> generatorOf;  // MG-3692: directive -> "strategy@version"
    for (std::size_t d = 0; d < q.directives.size(); ++d) {
        const Json& g = q.directives.asArray()[d]["generator"];
        if (g.isObject()) generatorOf[static_cast<int>(d)] = g["strategy"].asString() + "@" + std::to_string(g["strategy_version"].asInt());
    }
    std::map<std::string, int> counts{{"unchanged", unchanged}, {"added", 0}, {"removed", 0}, {"changed", 0}, {"reverted", 0}, {"trimmed", 0}};
    Json list = Json::array();
    static const char* names[] = {"onset", "duration", "pitch", "velocity"};
    for (const auto& o : occ) {
        ++counts[o.kind];
        Json x = Json::object();
        x["occurrence_id"] = orNull(idOf(o));
        x["kind"] = o.kind;
        x["directive"] = o.directive;
        x["before"] = o.b ? noteOf(o.b->row) : Json();
        x["after"] = o.attempted ? noteOf(*o.attempted) : o.a ? noteOf(o.a->row) : Json();
        Json fields = Json::array();
        if (o.b && (o.a || o.attempted)) {
            const Row to = o.attempted ? *o.attempted : o.a->row;
            for (int f = 0; f < 4; ++f)
                if (o.b->row[static_cast<std::size_t>(f)] != to[static_cast<std::size_t>(f)]) fields.push(names[f]);
        }
        x["changed_fields"] = fields;
        x["paired"] = o.paired;
        x["reason"] = orNull(o.reason);
        Json ids = Json::object();
        ids["scope_index"] = o.b ? Json(static_cast<std::int64_t>(o.index)) : Json();
        ids["trace_key"] = orNull(o.b ? o.b->traceKey : o.a->traceKey);
        ids["midi_before"] = orNull(o.b ? o.b->midiId : "");
        ids["midi_after"] = orNull(o.a ? o.a->midiId : "");
        x["ids"] = ids;
        if (auto g = generatorOf.find(o.directive); g != generatorOf.end()) x["generator"] = g->second;
        list.push(x);
    }
    Json c = Json::object();
    for (const auto& [k, v] : counts) c[k] = v;
    Json out = Json::object();
    out["schema"] = kEditTraceSchema;
    // MG-3649 amendment 001 (carried by MG-3677): how before and after notes were paired, and the id scheme. MG-3676: the
    // request index for an indexed (morph) trace, mg.match/1 edit-2tick v1 for the event pairing of chart-write and
    // chart-replace (the open matcher object keeps schema and mode; version and tolerance_ticks sit beside them).
    out["matcher"] = q.indexed ? Json(JsonObject{{"schema", "mg.edit.pair/1"}, {"mode", "index"}})
                               : midi::describe(midi::matcherOf("edit-2tick").value());
    out["id_scheme"] = JsonObject{{"schema", Json("mg.occurrence.id/1")}, {"logical", Json()}};
    out["dialect"] = std::string(dialectName(q.dialect));
    out["lane"] = q.lane;
    out["section"] = q.section;
    out["begin_tick"] = (q.after.empty() ? before.value() : after.value()).begin;
    out["end_tick"] = (q.after.empty() ? before.value() : after.value()).end;
    out["scope_sha256"] = orNull(q.scopeSha256);
    out["before_sha256"] = q.before.empty() ? Json() : Json(sha256Hex(q.before));
    out["after_sha256"] = sha256Hex(q.after);
    out["directives"] = directives;
    out["occurrences"] = list;
    out["counts"] = c;
    return out;
}

}  // namespace mg::chart
