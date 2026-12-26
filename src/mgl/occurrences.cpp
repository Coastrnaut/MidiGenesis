// MG-3677: the export occurrence sidecar, lineage and join. See include/midigenesis/mgl/occurrences.h.
#include "midigenesis/mgl/occurrences.h"

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <deque>
#include <map>
#include <set>
#include <tuple>

#include "midigenesis/core/project.h"
#include "midigenesis/midi/note_events.h"
#include "midigenesis/midi/smf.h"

namespace mg::chart {
namespace {

template <class T>
Result<T> refuse(const std::string& code, const std::string& message) { return Result<T>::fail(code, message); }

struct Message {     // one note of the file with the messages that start and end it
    int track = 0;
    int index = 0;   // among the track's note-ons
    std::string on, off;
};

// Every note-on of the file per track in file order, with "t<track>.m<message>" ids; a note-off (or a note-on with
// velocity 0) ends the oldest open note of its channel and pitch.
Result<std::vector<Message>> messages(const std::vector<std::uint8_t>& b) {
    auto bad = [] { return refuse<std::vector<Message>>("occurrences.midi", "the exported bytes are not a plain SMF"); };
    auto be32 = [&](std::size_t i) { return (std::size_t(b[i]) << 24) | (std::size_t(b[i + 1]) << 16) | (std::size_t(b[i + 2]) << 8) | b[i + 3]; };
    std::vector<Message> out;
    if (b.size() < 14 || std::string(b.begin(), b.begin() + 4) != "MThd") return bad();
    std::size_t at = 8 + be32(4);
    for (int track = 0; at + 8 <= b.size(); ++track) {
        if (std::string(b.begin() + static_cast<long>(at), b.begin() + static_cast<long>(at) + 4) != "MTrk") return bad();
        const std::size_t end = at + 8 + be32(at + 4);
        if (end > b.size()) return bad();
        std::size_t i = at + 8;
        int msg = 0, ons = 0;
        unsigned char running = 0;
        std::map<std::pair<int, int>, std::deque<std::size_t>> open;
        auto varint = [&](std::size_t& v) {
            v = 0;
            for (int n = 0; n < 4 && i < end; ++n) {
                const unsigned char c = b[i++];
                v = (v << 7) | (c & 0x7f);
                if (!(c & 0x80)) return true;
            }
            return false;
        };
        while (i < end) {
            std::size_t delta = 0, len = 0;
            if (!varint(delta) || i >= end) return bad();
            unsigned char status = b[i];
            if (status == 0xff) {
                if (i + 2 > end) return bad();
                i += 2;
                if (!varint(len) || i + len > end) return bad();
                i += len;
            } else if (status == 0xf0 || status == 0xf7) {
                ++i;
                if (!varint(len) || i + len > end) return bad();
                i += len;
            } else {
                if (status & 0x80) {
                    running = status;
                    ++i;
                } else if (!running) {
                    return bad();
                }
                status = running;
                const int kind = status & 0xf0, channel = status & 0x0f;
                const std::size_t n = (kind == 0xc0 || kind == 0xd0) ? 1 : 2;
                if (i + n > end) return bad();
                const int data1 = b[i], data2 = n > 1 ? b[i + 1] : 0;
                i += n;
                const std::string id = "t" + std::to_string(track) + ".m" + std::to_string(msg);
                if (kind == 0x90 && data2 > 0) {
                    open[{channel, data1}].push_back(out.size());
                    out.push_back({track, ons++, id, ""});
                } else if (kind == 0x80 || kind == 0x90) {
                    auto& q = open[{channel, data1}];
                    if (!q.empty()) {
                        out[q.front()].off = id;
                        q.pop_front();
                    }
                }
            }
            ++msg;
        }
        at = end;
    }
    return out;
}

std::string logicalId(const std::string& root, const std::string& key) {
    return "L" + sha256Hex(root + "\x1f" + key).substr(0, 16);
}

// Lines of a placement ("s<n>.l<statement>.p<position>" or "s<n>.take.<code>"); a derived note has its root's.
std::map<std::string, int> placementLines(const ChartDocument& doc) {
    std::map<std::string, int> lines;
    for (std::size_t si = 0; si < doc.sections.size(); ++si) {
        const auto& s = doc.sections[si];
        for (const auto& u : s.uses) lines[u.id] = u.line;
        for (const auto& [code, take] : s.takes) lines["s" + std::to_string(si + 1) + ".take." + code] = take.line;
    }
    return lines;
}

Json spanOf(const NoteTrace* t, const std::map<std::string, int>& lines) {
    if (!t) return Json();
    auto it = lines.find(t->placement);
    if (it == lines.end() || it->second <= 0) return Json();
    Json s = Json::object();  // a statement is one line
    s["first_line"] = it->second;
    s["last_line"] = it->second;
    return s;
}

Json strOrNull(const Json& j) { return j.isString() ? j : Json(); }

}  // namespace

Result<std::vector<Json>> tracesOf(const Json& file) {
    std::vector<Json> out;
    if (file["schema"].asString() == "mg.edit.trace/1") out.push_back(file);
    else if (file["edit_trace"].isObject()) out.push_back(file["edit_trace"]);
    else if (file["scopes"].isArray())
        for (const auto& s : file["scopes"].asArray())
            if (s["edit_trace"].isObject()) out.push_back(s["edit_trace"]);
    if (out.empty()) return refuse<std::vector<Json>>("occurrences.trace", "no mg.edit.trace/1 in the trace file");
    return out;
}

Result<Json> occurrenceSidecar(const CompileOutput& compiled, const std::string& chartText, Dialect dialect,
                               const std::optional<Lineage>& lineage) {
    const std::string chartSha = sha256Hex(chartText);
    std::vector<Message> msgs;
    std::vector<midi::NoteEvent> events;
    if (!compiled.smf.empty()) {
        auto m = messages(compiled.smf);
        if (!m) return m.error();
        msgs = std::move(m.value());
        auto e = midi::noteEvents(compiled.smf);
        if (!e) return e.error();
        events = std::move(e.value());
        if (events.size() != msgs.size()) return refuse<Json>("occurrences.midi", "note-on count differs from the note events");
    }
    // Score notes per lane name, with their MG-3595 traces.
    std::map<StableId, NoteTrace> traces;
    const auto score = toComposition(compiled.song, compiled.doc, &traces);
    std::map<std::string, std::map<std::pair<long long, int>, std::vector<const NoteTrace*>>> byLane;
    for (const auto& track : score.tracks) {
        auto& lane = byLane[track.name];
        if (!lane.empty()) continue;  // the first track of a name owns it
        for (const auto& n : track.notes) {
            auto t = traces.find(n.id);
            lane[{static_cast<long long>(n.start), n.pitch}].push_back(t == traces.end() ? nullptr : &t->second);
        }
    }
    const auto lines = placementLines(compiled.doc);
    std::map<std::pair<std::string, std::pair<long long, int>>, std::size_t> used;
    struct Row {
        Json json;
        std::string midiId, key;
    };
    std::vector<Row> rows;
    for (std::size_t k = 0; k < events.size(); ++k) {
        const auto& e = events[k];
        const auto& m = msgs[k];
        const std::pair<long long, int> at{static_cast<long long>(e.onset), e.pitch};
        const NoteTrace* t = nullptr;
        if (auto lane = byLane.find(e.trackName); lane != byLane.end())
            if (auto g = lane->second.find(at); g != lane->second.end()) {
                auto& r = used[{e.trackName, at}];
                if (r < g->second.size()) t = g->second[r++];
            }
        Json j = Json::object();
        j["stream"] = JsonObject{{"track", Json(static_cast<std::int64_t>(m.track))}, {"index", Json(static_cast<std::int64_t>(m.index))}};
        j["lane"] = e.trackName;
        j["source"] = spanOf(t, lines);
        j["occurrence"] = t ? Json(t->key) : Json();
        j["note_on"] = m.on;
        j["note_off"] = m.off;
        j["midi_id"] = e.id;
        rows.push_back({j, e.id, t ? t->key : ""});
    }
    // Logical ids.
    std::map<std::string, std::string> inherit;  // after midi id -> logical id
    std::map<std::string, std::string> previous;  // previous midi id -> logical id
    std::set<std::string> consumed;               // previous midi ids that a trace changed or removed
    Json lineageJson;
    if (lineage) {
        if (lineage->previous["schema"].asString() != kOccurrencesSchema)
            return refuse<Json>("occurrences.schema", "the lineage sidecar is not mg.export.occurrences/1");
        for (const auto& r : lineage->previous["rows"].asArray())
            if (r["logical_id"].isString()) previous[r["midi_id"].asString()] = r["logical_id"].asString();
        std::set<std::string> here;
        for (const auto& r : rows) here.insert(r.midiId);
        for (const auto& tr : lineage->traces)
            for (const auto& o : tr["occurrences"].asArray()) {
                const std::string kind = o["kind"].asString();
                const std::string b = strOrNull(o["ids"]["midi_before"]).asString(), a = strOrNull(o["ids"]["midi_after"]).asString();
                if (!b.empty() && !previous.count(b) && kind != "added")
                    return refuse<Json>("occurrences.lineage_missing", "the lineage sidecar has no note " + b + " that the trace names");
                if (!a.empty() && !here.count(a) && kind != "removed")
                    return refuse<Json>("occurrences.lineage_missing", "this export has no note " + a + " that the trace names");
                if (kind == "removed" || kind == "changed" || kind == "trimmed" || kind == "reverted") consumed.insert(b);
                if ((kind == "changed" || kind == "trimmed" || kind == "reverted") && !b.empty() && !a.empty()) {
                    if (inherit.count(a) && inherit[a] != previous[b])
                        return refuse<Json>("occurrences.lineage_duplicate", "the trace links note " + a + " to two previous notes");
                    inherit[a] = previous[b];
                }
            }
        lineageJson = JsonObject{{"sidecar_sha256", Json(sha256Hex(lineage->previousText))}, {"trace_sha256", Json(sha256Hex(lineage->traceText))}};
    }
    // New ids root at the chart, or under a lineage at the chart and the trace, so a note removed and added again in an
    // unchanged chart never gets its removed id back.
    const std::string root = lineage ? sha256Hex(chartSha + "\x1f" + sha256Hex(lineage->traceText)) : chartSha;
    std::map<std::string, std::int64_t> counts{{"notes", 0}, {"inherited", 0}, {"new", 0}, {"untraced", 0}};
    std::set<std::string> given;
    Json list = Json::array();
    for (auto& r : rows) {
        ++counts["notes"];
        std::string id, origin;
        if (auto it = inherit.find(r.midiId); it != inherit.end()) {
            id = it->second;
            origin = "inherited";
        } else if (auto p = previous.find(r.midiId); p != previous.end() && !consumed.count(r.midiId)) {
            id = p->second;
            origin = "inherited";
        } else if (!r.key.empty()) {
            id = logicalId(root, r.key);
            origin = "new";
        } else {
            origin = "untraced";
        }
        ++counts[origin];
        if (!id.empty() && !given.insert(id).second)
            return refuse<Json>("occurrences.lineage_duplicate", "logical id " + id + " would be given to two notes");
        r.json["logical_id"] = id.empty() ? Json() : Json(id);
        r.json["origin"] = origin;
        list.push(r.json);
    }
    Json c = Json::object();
    for (const auto& [k, v] : counts) c[k] = v;
    Json out = Json::object();
    out["schema"] = kOccurrencesSchema;
    out["midi_sha256"] = compiled.smf.empty() ? Json() : Json(sha256Hex(compiled.smf));
    out["chart_sha256"] = chartSha;
    out["dialect"] = std::string(dialectName(dialect));
    out["timing_rules"] = compiled.song.timingRules;
    out["id_scheme"] = JsonObject{{"schema", Json(kOccurrenceIdScheme)}, {"logical", Json(kLineageScheme)}};
    out["lineage"] = lineageJson;
    out["rows"] = list;
    out["counts"] = c;
    return out;
}

Result<Json> joinTrace(const std::vector<Json>& traces, const std::string& traceText, const Json& before,
                       const std::string& beforeText, const Json& after, const std::string& afterText) {
    for (const Json* s : {&before, &after})
        if ((*s)["schema"].asString() != kOccurrencesSchema) return refuse<Json>("occurrences.schema", "not an mg.export.occurrences/1 sidecar");
    auto index = [](const Json& s) {
        std::map<std::string, Json> m;
        for (const auto& r : s["rows"].asArray()) m[r["midi_id"].asString()] = r["logical_id"];
        return m;
    };
    const auto b = index(before), a = index(after);
    Json list = Json::array();
    for (const auto& tr : traces)
        for (const auto& o : tr["occurrences"].asArray()) {
            const std::string mb = strOrNull(o["ids"]["midi_before"]).asString(), ma = strOrNull(o["ids"]["midi_after"]).asString();
            if (!mb.empty() && !b.count(mb)) return refuse<Json>("occurrences.lineage_missing", "the before sidecar has no note " + mb);
            if (!ma.empty() && !a.count(ma)) return refuse<Json>("occurrences.lineage_missing", "the after sidecar has no note " + ma);
            Json x = Json::object();
            x["occurrence_id"] = o["occurrence_id"];
            x["kind"] = o["kind"];
            x["lane"] = tr["lane"];
            x["section"] = tr["section"];
            x["logical_before"] = mb.empty() ? Json() : b.at(mb);
            x["logical_after"] = ma.empty() ? Json() : a.at(ma);
            list.push(x);
        }
    Json out = Json::object();
    out["schema"] = kOccurrencesJoinSchema;
    out["trace_sha256"] = sha256Hex(traceText);
    out["before_sha256"] = sha256Hex(beforeText);
    out["after_sha256"] = sha256Hex(afterText);
    out["occurrences"] = list;
    return out;
}

// ---------------- MG-3718: matching by position ----------------

std::int64_t positionTolerance(int ticksPerQuarter) { return std::max<std::int64_t>(1, ticksPerQuarter / 8); }

Result<std::map<std::string, std::string>> rootEventsByMidiId(const Json& sidecar) {
    using R = std::map<std::string, std::string>;
    if (!sidecar.isObject() || sidecar["schema"].asString() != kOccurrencesSchema || !sidecar["rows"].isArray())
        return refuse<R>("occurrences.schema", std::string("not an ") + kOccurrencesSchema + " sidecar");
    R out;
    for (const auto& row : sidecar["rows"].asArray()) {
        if (!row["midi_id"].isString()) continue;
        const std::string key = row["occurrence"].isString() ? row["occurrence"].asString() : std::string();
        const auto at = key.find('@');
        out[row["midi_id"].asString()] = at == std::string::npos ? std::string() : key.substr(0, at);
    }
    return out;
}

Result<std::pair<std::vector<PositionNote>, int>> positionNotes(const std::vector<std::uint8_t>& smf) {
    using R = Result<std::pair<std::vector<PositionNote>, int>>;
    auto file = midi::readSmf(smf);
    if (!file) return R::fail("occurrences.midi", file.error().message);
    auto events = midi::noteEvents(smf);
    if (!events) return R::fail("occurrences.midi", events.error().message);
    std::vector<PositionNote> out;
    for (const auto& e : events.value()) out.push_back({e.trackName, e.onset, e.end - e.onset, e.pitch, e.id});
    return std::make_pair(std::move(out), file.value().division);
}

Result<std::map<StableId, std::string>> writtenEventsByNote(const Composition& score, const std::string& midi, const std::string& sidecarText) {
    using R = std::map<StableId, std::string>;
    auto sidecar = Json::parse(sidecarText);
    if (!sidecar.ok()) return refuse<R>("occurrences.schema", "the trace is not JSON");
    auto roots = rootEventsByMidiId(sidecar.value());
    if (!roots.ok()) return Result<R>(roots.error());
    if (sidecar.value()["midi_sha256"].asString() != sha256Hex(midi))
        return refuse<R>("occurrences.midi_mismatch", "the trace belongs to another MIDI file (midi_sha256 differs)");
    const std::vector<std::uint8_t> bytes(midi.begin(), midi.end());
    auto pos = positionNotes(bytes);
    if (!pos.ok()) return Result<R>(pos.error());
    const auto& [notes, smfPpq] = pos.value();
    std::map<std::tuple<std::string, Tick, int>, std::vector<std::string>> idAt;  // (lane, onset, pitch) -> midi ids
    for (const auto& n : notes)
        idAt[{n.lane, static_cast<Tick>(n.onset * score.timeMap.ppq() / std::max(1, smfPpq)), n.pitch}].push_back(n.midiId);
    R out;
    for (const auto& t : score.tracks)
        for (const auto& n : t.notes) {
            auto it = idAt.find({t.name, n.start, n.pitch});
            if (it == idAt.end() || it->second.empty())
                return refuse<R>("occurrences.lineage_missing", "note " + std::to_string(n.id) + " of track '" + t.name + "' has no row in the trace");
            const auto root = roots.value().find(it->second.back());
            out[n.id] = root == roots.value().end() ? std::string() : root->second;
            it->second.pop_back();
        }
    return out;
}

PositionMatch matchByPosition(const std::vector<PositionNote>& before, const std::vector<PositionNote>& after, std::int64_t tolerance) {
    PositionMatch m;
    std::map<std::string, std::vector<std::size_t>> laneB, laneA;
    for (std::size_t i = 0; i < before.size(); ++i) laneB[before[i].lane].push_back(i);
    for (std::size_t k = 0; k < after.size(); ++k) laneA[after[k].lane].push_back(k);
    std::vector<bool> usedA(after.size(), false), pairedB(before.size(), false);
    for (const bool samePitch : {true, false})
        for (const auto& [lane, bs] : laneB) {
            const auto it = laneA.find(lane);
            if (it == laneA.end()) continue;
            for (const std::size_t i : bs) {
                if (pairedB[i]) continue;
                const auto& b = before[i];
                std::size_t best = after.size();
                auto rank = [&](std::size_t k) {
                    const auto& a = after[k];
                    return std::make_tuple(std::llabs(a.onset - b.onset), std::llabs(a.duration - b.duration), std::abs(a.pitch - b.pitch), k);
                };
                for (const std::size_t k : it->second) {
                    const auto& a = after[k];
                    if (usedA[k] || std::llabs(a.onset - b.onset) > tolerance || std::llabs(a.duration - b.duration) > tolerance ||
                        (samePitch && a.pitch != b.pitch))
                        continue;
                    if (best == after.size() || rank(k) < rank(best)) best = k;
                }
                if (best < after.size()) usedA[best] = true, pairedB[i] = true, m.pairs.push_back({i, best});
            }
        }
    std::sort(m.pairs.begin(), m.pairs.end());
    for (std::size_t i = 0; i < before.size(); ++i)
        if (!pairedB[i]) m.beforeOnly.push_back(i);
    for (std::size_t k = 0; k < after.size(); ++k)
        if (!usedA[k]) m.afterOnly.push_back(k);
    return m;
}

Result<Json> joinByPosition(const Json& before, const std::string& beforeText, const std::vector<std::uint8_t>& beforeMidi,
                            const Json& after, const std::string& afterText, const std::vector<std::uint8_t>& afterMidi) {
    for (const Json* s : {&before, &after})
        if ((*s)["schema"].asString() != kOccurrencesSchema || !(*s)["rows"].isArray())
            return refuse<Json>("occurrences.schema", "not an mg.export.occurrences/1 sidecar");
    const std::string sb = sha256Hex(beforeMidi), sa = sha256Hex(afterMidi);
    if (before["midi_sha256"].asString() != sb)
        return refuse<Json>("occurrences.midi_mismatch", "--before-midi is not the file the before sidecar names (midi_sha256)");
    if (after["midi_sha256"].asString() != sa)
        return refuse<Json>("occurrences.midi_mismatch", "--after-midi is not the file the after sidecar names (midi_sha256)");
    auto nb = positionNotes(beforeMidi);
    if (!nb) return nb.error();
    auto na = positionNotes(afterMidi);
    if (!na) return na.error();
    auto ids = [](const Json& s) {
        std::map<std::string, Json> m;
        for (const auto& r : s["rows"].asArray()) m[r["midi_id"].asString()] = r["logical_id"];
        return m;
    };
    const auto ib = ids(before), ia = ids(after);
    const auto& b = nb.value().first;
    const auto& a = na.value().first;
    for (const auto& n : b)
        if (!ib.count(n.midiId)) return refuse<Json>("occurrences.lineage_missing", "the before sidecar has no note " + n.midiId);
    for (const auto& n : a)
        if (!ia.count(n.midiId)) return refuse<Json>("occurrences.lineage_missing", "the after sidecar has no note " + n.midiId);
    const std::int64_t tol = positionTolerance(nb.value().second);
    const PositionMatch m = matchByPosition(b, a, tol);
    // Bars (from 1) for the `section` field: the before file's time map, or the after file's for an added note.
    auto barsOf = [](const std::vector<std::uint8_t>& bytes) -> std::optional<TimeMap> {
        auto f = midi::readSmf(bytes);
        if (!f) return std::nullopt;
        midi::ImportReport report;
        auto c = midi::smfToComposition(f.value(), report);
        if (!c) return std::nullopt;
        return c.value().timeMap;
    };
    const auto mb = barsOf(beforeMidi), ma = barsOf(afterMidi);
    auto where = [](const std::optional<TimeMap>& t, std::int64_t tick) {
        return Json("bar " + std::to_string(t ? t->tickToBar(std::max<std::int64_t>(0, tick)).bar + 1 : 0));
    };
    auto occ = [&](const char* kind, const PositionNote* x, const PositionNote* y) {
        const PositionNote& at = x ? *x : *y;
        Json o = Json::object();
        o["occurrence_id"] = "position:" + at.lane + "@" + std::to_string(at.onset) + "/" + std::to_string(at.pitch);
        o["kind"] = kind;
        o["lane"] = at.lane;
        o["section"] = x ? where(mb, x->onset) : where(ma, y->onset);
        o["logical_before"] = x ? ib.at(x->midiId) : Json();
        o["logical_after"] = y ? ia.at(y->midiId) : Json();
        o["before"] = x ? Json(JsonObject{{"onset", Json(x->onset)}, {"duration", Json(x->duration)}, {"pitch", Json(x->pitch)}}) : Json();
        o["after"] = y ? Json(JsonObject{{"onset", Json(y->onset)}, {"duration", Json(y->duration)}, {"pitch", Json(y->pitch)}}) : Json();
        return o;
    };
    Json list = Json::array();
    std::int64_t changed = 0;
    for (const auto& [i, k] : m.pairs)
        if (b[i].pitch != a[k].pitch) list.push(occ("changed", &b[i], &a[k])), ++changed;
    for (const auto i : m.beforeOnly) list.push(occ("removed", &b[i], nullptr));
    for (const auto k : m.afterOnly) list.push(occ("added", nullptr, &a[k]));
    Json out = Json::object();
    out["schema"] = kOccurrencesJoinSchema;
    out["match"] = "position";
    out["tolerance_ticks"] = tol;
    out["trace_sha256"] = Json();
    out["before_sha256"] = sha256Hex(beforeText);
    out["after_sha256"] = sha256Hex(afterText);
    out["before_midi_sha256"] = sb;
    out["after_midi_sha256"] = sa;
    out["counts"] = JsonObject{{"matched", Json(static_cast<std::int64_t>(m.pairs.size()) - changed)}, {"changed", Json(changed)},
                               {"removed", Json(static_cast<std::int64_t>(m.beforeOnly.size()))},
                               {"added", Json(static_cast<std::int64_t>(m.afterOnly.size()))}};
    out["occurrences"] = list;
    return out;
}

}  // namespace mg::chart
