// MG-689 (R6-067): `studio edit apply` and `studio lock add|remove|list` (studio family mg.studio.cli/1). Note edits and
// locks become scriptable with the checks the studio applies: every op of a JSON op file (docs/cli/schema/
// edit-ops.schema.json, at most 512) becomes the piano roll's own roll::NoteEdit (src/pianoroll/edit.cpp; quantize from
// src/pianoroll/snap.cpp) and is applied in file order to one working copy with roll::applyEdit, so the CLI accepts
// exactly the edits the piano roll accepts. The result is one version built like the document bridge's gesture
// (ws::envelopeWithScore + ws::gestureKind) and committed against --base-revision as the non-interactive person
// (Actor::cli: the service's lock, stale-revision and lock-override checks apply). Lock commands edit the score's lock
// flags (track, section, note, chord) or its MG-443 region locks and commit one lock_change version. Contract:
// specs/689-mg-689-edit-op-and-lock-commands/contracts/studio-edit.md. Qt-free, offline.
#include <algorithm>
#include <cstdint>
#include <limits>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "studio_core.h"

#include "midigenesis/workspace/cli_driver.h"
#include "midigenesis/ai/structured.h"

#include "midigenesis/arrange/region_locks.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/generators/motif_develop.h"
#include "midigenesis/core/lanes.h"
#include "midigenesis/core/option_number.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/core/section_place.h"
#include "midigenesis/pianoroll/edit.h"
#include "midigenesis/pianoroll/snap.h"
#include "midigenesis/analysis/hook_recurrence.h"
#include "midigenesis/theory/low_tuning.h"
#include "midigenesis/workspace/document_bridge.h"

namespace mg::studio {

// The op-file schema; docs/cli/schema/edit-ops.schema.json holds the same document (core.r6_studio_edit_ops checks).
const char* editOpsSchemaText() {
    return R"js({
  "$schema": "https://json-schema.org/draft/2020-12/schema",
  "title": "MidiGenesis studio edit operations (mg.studio.edit-ops/1)",
  "description": "midigenesis_ws studio edit apply --ops FILE: a JSON array of 1..512 note edit operations, applied in order as one version. Notes and tracks are named by id (studio snapshot --out song.json).",
  "type": "array",
  "minItems": 1,
  "maxItems": 512,
  "items": {
    "type": "object",
    "additionalProperties": false,
    "required": ["op"],
    "properties": {
      "op": {"type": "string", "enum": ["add", "remove", "modify", "move", "quantize", "transpose"]},
      "note": {"type": "integer", "minimum": 1, "description": "modify: the note id"},
      "notes": {"type": "array", "minItems": 1, "maxItems": 4096, "items": {"type": "integer", "minimum": 1},
                "description": "remove, move, quantize, transpose: note ids"},
      "track": {"type": "integer", "minimum": 1, "description": "add: the track id"},
      "start": {"type": "integer", "minimum": 0, "maximum": 1099511627776, "description": "add, modify: onset tick"},
      "duration": {"type": "integer", "minimum": 1, "maximum": 1099511627776, "description": "add, modify: length in ticks"},
      "pitch": {"type": "integer", "minimum": 0, "maximum": 127, "description": "add, modify: MIDI pitch"},
      "velocity": {"type": "integer", "minimum": 1, "maximum": 127, "description": "add (default 100), modify"},
      "delta_ticks": {"type": "integer", "minimum": -1099511627776, "maximum": 1099511627776, "description": "move"},
      "delta_pitch": {"type": "integer", "minimum": -127, "maximum": 127, "description": "move"},
      "semitones": {"type": "integer", "minimum": -127, "maximum": 127, "description": "transpose (not 0)"},
      "division": {"type": "integer", "enum": [1, 2, 4, 8, 16, 32, 64], "description": "quantize: grid 1/division (default 16)"},
      "strength": {"type": "integer", "minimum": 1, "maximum": 100, "description": "quantize: percent of the distance (default 100)"},
      "ends": {"type": "boolean", "description": "quantize: also snap note ends (default false)"}
    }
  }
}
)js";
}

namespace {

constexpr std::size_t kMaxOps = 512;
constexpr std::size_t kMaxOpFileBytes = 1024 * 1024;

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

std::string opText(std::size_t i) { return "op " + std::to_string(i + 1); }

// ---------------- working copy ----------------
const Note* findNote(const Composition& c, StableId id, StableId* track = nullptr) {
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            if (n.id == id) {
                if (track) *track = t.id;
                return &n;
            }
    return nullptr;
}

roll::EditScope allTracks(const Composition& c) {
    roll::EditScope s;
    s.mode = roll::EditMode::MultiTrack;
    for (const auto& t : c.tracks) s.tracks.push_back(t.id);
    std::sort(s.tracks.begin(), s.tracks.end());
    s.tracks.erase(std::unique(s.tracks.begin(), s.tracks.end()), s.tracks.end());
    return s;
}

Error opError(std::size_t i, std::string message) {
    return Error{"studio.validation.ops", opText(i) + ": " + std::move(message) + "; nothing was written"};
}

// Piano-roll refusals: a lock is a refusal of the change (7, the lock named), the rest are invalid ops (5).
// The locked tracks among an edit's targets and creations, named ("track 3 'Bass'").
std::string lockedTracksOf(const Composition& c, const roll::NoteEdit& e) {
    std::set<StableId> ids;
    for (const auto& t : e.targets) ids.insert(t.trackId);
    for (const auto& n : e.creations) ids.insert(n.trackId);
    std::string out;
    for (const auto& t : c.tracks)
        if (t.locked && ids.count(t.id)) out += (out.empty() ? "" : ", ") + std::string("track ") + std::to_string(t.id) + " '" + t.name + "'";
    return out;
}

// Piano-roll refusals: a lock is a refusal of the change (7, the lock named), the rest are invalid ops (5).
Error mapRollError(std::size_t i, const Error& e, const std::string& lockedTracks = {}) {
    if (e.code == "pianoroll.track_locked" || e.code == "pianoroll.note_locked" || e.code == "pianoroll.region_locked")
        return Error{"ws.service.locked", opText(i) + ": " + e.message + (lockedTracks.empty() ? "" : " (locked: " + lockedTracks + ")") + " (" +
                                              e.code + "); nothing was written"};
    return opError(i, e.message + " (" + e.code + ")");
}

Result<std::vector<roll::NoteTarget>> targetsOf(const Composition& c, std::size_t i, const Json& ids) {
    std::vector<roll::NoteTarget> out;
    for (const auto& v : ids.asArray()) {
        const auto id = static_cast<StableId>(v.asInt());
        StableId track = 0;
        if (!findNote(c, id, &track)) return Result<std::vector<roll::NoteTarget>>(opError(i, "note " + std::to_string(id) + " does not exist"));
        out.push_back({id, track});
    }
    return out;
}

// Applies one NoteEdit to the working copy with the piano roll's rules.
Status applyRoll(Composition& c, std::size_t i, roll::NoteEdit e, std::vector<std::string>& summary) {
    const roll::EditScope scope = allTracks(c);
    e.scopeToken = scope.token();
    const std::string text = roll::describeEdit(c, e);
    if (auto st = roll::applyEdit(c, e, scope); !st.ok()) return Status(mapRollError(i, st.error(), lockedTracksOf(c, e)));
    summary.push_back(opText(i) + ": " + text);
    return okStatus();
}

const std::map<std::string, std::set<std::string>> kOpFields = {
    {"add", {"track", "start", "duration", "pitch", "velocity"}},
    {"remove", {"notes"}},
    {"modify", {"note", "start", "duration", "pitch", "velocity"}},
    {"move", {"notes", "delta_ticks", "delta_pitch"}},
    {"quantize", {"notes", "division", "strength", "ends"}},
    {"transpose", {"notes", "semitones"}},
};
const std::map<std::string, std::set<std::string>> kOpRequired = {
    {"add", {"track", "start", "duration", "pitch"}}, {"remove", {"notes"}}, {"modify", {"note"}},
    {"move", {"notes"}},  {"quantize", {"notes"}},   {"transpose", {"notes", "semitones"}},
};

Status applyOp(Composition& c, std::size_t i, const Json& op, std::vector<std::string>& summary) {
    const std::string kind = op["op"].asString();
    for (const auto& [k, v] : op.asObject())
        if (k != "op" && !kOpFields.at(kind).count(k)) return Status(opError(i, "field '" + k + "' is not used by op '" + kind + "'"));
    for (const auto& k : kOpRequired.at(kind))
        if (!op.contains(k)) return Status(opError(i, "op '" + kind + "' needs '" + k + "'"));
    roll::NoteEdit e;
    if (kind == "add") {
        e.kind = roll::EditKind::Create;
        roll::NewNote n;
        n.trackId = static_cast<StableId>(op["track"].asInt());
        n.start = op["start"].asInt();
        n.duration = op["duration"].asInt();
        n.pitch = static_cast<int>(op["pitch"].asInt());
        n.velocity = static_cast<int>(op["velocity"].asInt(100));
        e.creations.push_back(n);
        return applyRoll(c, i, e, summary);
    }
    if (kind == "modify") {
        const auto id = static_cast<StableId>(op["note"].asInt());
        StableId track = 0;
        const Note* n = findNote(c, id, &track);
        if (!n) return Status(opError(i, "note " + std::to_string(id) + " does not exist"));
        const Note before = *n;
        bool any = false;
        const Tick start = op.contains("start") ? op["start"].asInt() : before.start;
        const Tick duration = op.contains("duration") ? op["duration"].asInt() : before.duration;
        if (start != before.start || duration != before.duration) {
            roll::NoteEdit t;
            t.kind = roll::EditKind::Timing;
            t.targets = {{id, track}};
            t.timings = {{id, start, duration}};
            if (auto st = applyRoll(c, i, t, summary); !st.ok()) return st;
            any = true;
        }
        if (op.contains("pitch") && op["pitch"].asInt() != before.pitch) {
            roll::NoteEdit m;
            m.kind = roll::EditKind::Move;
            m.targets = {{id, track}};
            m.deltaPitch = static_cast<int>(op["pitch"].asInt() - before.pitch);
            if (auto st = applyRoll(c, i, m, summary); !st.ok()) return st;
            any = true;
        }
        if (op.contains("velocity") && op["velocity"].asInt() != before.velocity) {
            roll::NoteEdit v;
            v.kind = roll::EditKind::VelocityValues;
            v.targets = {{id, track}};
            v.velocities = {{id, static_cast<int>(op["velocity"].asInt())}};
            if (auto st = applyRoll(c, i, v, summary); !st.ok()) return st;
            any = true;
        }
        if (!any) return Status(opError(i, "modify changes nothing on note " + std::to_string(id)));
        return okStatus();
    }
    auto targets = targetsOf(c, i, op["notes"]);
    if (!targets.ok()) return Status(targets.error());
    e.targets = targets.value();
    if (kind == "remove") {
        e.kind = roll::EditKind::Delete;
    } else if (kind == "move") {
        e.kind = roll::EditKind::Move;
        e.deltaTick = op["delta_ticks"].asInt(0);
        e.deltaPitch = static_cast<int>(op["delta_pitch"].asInt(0));
    } else if (kind == "transpose") {
        e.kind = roll::EditKind::Move;
        e.deltaPitch = static_cast<int>(op["semitones"].asInt());
    } else {  // quantize
        roll::QuantizeOptions q;
        q.division = roll::noteDivision(static_cast<int>(op["division"].asInt(16)));
        q.strengthPercent = static_cast<int>(op["strength"].asInt(100));
        q.ends = op["ends"].asBool(false);
        auto p = roll::quantizePreview(c, e.targets, q);
        if (!p.ok()) return Status(mapRollError(i, p.error()));
        if (p->changes.empty()) return Status(opError(i, "quantize moves nothing (" + p->summary() + ")"));
        const roll::EditScope scope = allTracks(c);
        e = roll::quantizeEdit(p.value(), scope.token());
    }
    return applyRoll(c, i, e, summary);
}

// MG-2279: where the notes named by an op sound (tick, pitch); drums and percussion have no key and are left out.
std::map<StableId, std::pair<Tick, int>> pitchedPlaces(const Composition& c, const Json& ids) {
    std::set<StableId> wanted;
    for (const auto& id : ids.asArray()) wanted.insert(static_cast<StableId>(id.asInt()));
    std::map<StableId, std::pair<Tick, int>> out;
    for (const auto& t : c.tracks) {
        if (t.role == TrackRole::Drums || t.role == TrackRole::Percussion || t.channel == kPercussionChannel) continue;
        for (const auto& n : t.notes)
            if (wanted.count(n.id)) out[n.id] = {n.start, n.pitch};
    }
    return out;
}

// Applies one op; a transpose or move that takes notes out of the key adds one warning (MG-2279). The notes stay as asked.
Status applyOpWithReport(Composition& c, std::size_t i, const Json& op, std::vector<std::string>& summary, std::vector<std::string>& warnings) {
    const bool moves = (op["op"].asString() == "transpose" || op["op"].asString() == "move") && op["notes"].isArray();
    const auto before = moves ? pitchedPlaces(c, op["notes"]) : std::map<StableId, std::pair<Tick, int>>{};
    if (auto st = applyOp(c, i, op, summary); !st.ok()) return st;
    if (before.empty()) return okStatus();
    std::vector<gen::motif::MovedNote> moved;
    for (const auto& [id, place] : pitchedPlaces(c, op["notes"]))
        if (const auto was = before.find(id); was != before.end() && was->second != place)  // MG-4152: a new place counts too
            moved.push_back({was->second.first, was->second.second, place.first, place.second});
    std::string text = gen::motif::leftKeyWarning(c, moved);
    constexpr std::string_view kTransposing = "transposing moves";
    if (op["op"].asString() == "move" && text.rfind(kTransposing, 0) == 0) text = "moving puts" + text.substr(kTransposing.size());
    if (!text.empty()) warnings.push_back(opText(i) + ": " + text);
    return okStatus();
}

// Added, removed and modified note ids between two scores (ascending).
Json changedIds(const Composition& before, const Composition& after) {
    std::map<StableId, const Note*> a, b;
    std::map<StableId, StableId> ta, tb;
    for (const auto& t : before.tracks)
        for (const auto& n : t.notes) a[n.id] = &n, ta[n.id] = t.id;
    for (const auto& t : after.tracks)
        for (const auto& n : t.notes) b[n.id] = &n, tb[n.id] = t.id;
    Json added = Json::array(), removed = Json::array(), modified = Json::array();
    for (const auto& [id, n] : b)
        if (!a.count(id)) added.push(Json(static_cast<std::uint64_t>(id)));
        else if (!(*a[id] == *n) || ta[id] != tb[id]) modified.push(Json(static_cast<std::uint64_t>(id)));
    for (const auto& [id, n] : a)
        if (!b.count(id)) removed.push(Json(static_cast<std::uint64_t>(id)));
    Json out = Json::object();
    out["added"] = added;
    out["removed"] = removed;
    out["modified"] = modified;
    return out;
}

// One version of `edited` on the head of the invocation's branch, built like the document bridge's gesture and
// committed as the non-interactive person.
Result<Json> commitScore(Invocation& inv, const ws::Snapshot& head, Composition edited, std::optional<ws::ChangeKind> kind,
                         const std::string& label) {
    const ws::ChangeKind k = kind ? *kind : ws::gestureKind(head.envelope, edited);
    auto env = ws::envelopeWithScore(head.envelope, std::move(edited), "manual edit: " + label);
    if (!env.ok()) return Result<Json>(env.error());
    ws::ChangeRequest req;
    req.branch = inv.branch();
    req.baseToken = head.token.str();
    req.proposed = std::move(env).take();
    req.kind = k;
    req.reason = label;
    auto c = inv.service.commit(req, ws::Actor::cli(inv.allowLockOverride, ws::detectedCliDriver()));
    if (!c.ok()) return Result<Json>(c.error());
    auto snap = inv.service.snapshotAt(c->revision.str());
    if (!snap.ok()) return Result<Json>(snap.error());
    Json out = Json::object();
    out["revision"] = c->revision.str();
    out["token"] = c->token.str();
    out["sequence"] = Json(c->sequence);
    out["content_hash"] = snap->revision.envelopeHash;
    out["score_hash"] = snap->revision.scoreHash;
    return out;
}

Result<ws::Snapshot> writableHead(Invocation& inv) {
    if (!inv.dryRun && !inv.baseRevision)
        return Result<ws::Snapshot>::fail("studio.usage.base_revision",
                                          "give --base-revision ID, the head you reviewed (or --dry-run); nothing was written");
    // run() already refused a base revision that is not the head; commit against that head's token.
    return inv.service.snapshot(inv.branch());
}

// ---------------- edit apply ----------------
Result<Json> cmdEditApply(Invocation& inv) {
    const Json& p = inv.params["ops"];
    if (!p.isString() || p.asString().empty()) return Result<Json>::fail("studio.usage.ops", "name the op file: --ops OPS.json");
    auto text = readText(p.asString(), kMaxOpFileBytes + 1);
    if (!text.ok())  // the file name only, never the path
        return Result<Json>::fail("studio.io.ops", "cannot read the op file " + pathToUtf8(pathFromUtf8(p.asString()).filename()));
    if (text.value().size() > kMaxOpFileBytes) return Result<Json>::fail("studio.usage.ops", "the op file is larger than 1 MiB");
    const std::string name = pathToUtf8(pathFromUtf8(p.asString()).filename());
    auto parsed = Json::parse(text.value());
    if (!parsed.ok()) return Result<Json>::fail("studio.parse.ops", "the op file " + name + " is not JSON: " + parsed.error().message);
    const Json& ops = parsed.value();
    if (ops.isArray() && ops.size() > kMaxOps)
        return Result<Json>::fail("studio.validation.ops", "the op file holds " + std::to_string(ops.size()) + " ops; at most " +
                                                               std::to_string(kMaxOps) + " per apply (split it across commits); nothing was written");
    if (ops.isArray() && ops.size() == 0) return Result<Json>::fail("studio.validation.ops", "the op file holds no op; nothing was written");
    if (auto issue = ai::validateJsonSchema(ops, schemaOf(editOpsSchemaText())))  // the studio catalog's validator
        return Result<Json>::fail("studio.validation.ops", "the op file does not match edit-ops.schema.json at '" + issue->path + "': " +
                                                               issue->message + "; nothing was written");
    auto head = writableHead(inv);
    if (!head.ok()) return Result<Json>(head.error());
    Composition work = head->envelope.score;
    std::vector<std::string> summary;
    for (std::size_t i = 0; i < ops.size(); ++i)
        if (auto st = applyOpWithReport(work, i, ops.asArray()[i], summary, inv.warnings); !st.ok()) return Result<Json>(st.error());
    Json changed = changedIds(head->envelope.score, work);
    auto committed = commitScore(inv, head.value(), std::move(work), std::nullopt, "edit apply --ops " + name + " (studio cli)");
    if (!committed.ok()) return committed;
    Json out = committed.value();
    out["file"] = name;
    out["sha256"] = sha256Hex(text.value());
    out["ops"] = Json(static_cast<std::uint64_t>(ops.size()));
    out["changed"] = changed;
    Json s = Json::array();
    for (const auto& line : summary) s.push(line);
    out["summary"] = s;
    return out;
}

// MG-3549: the tuning of the bass and the guitars, which says how low they may play. No note changes.
Result<Json> cmdEditTuning(Invocation& inv) {
    const std::string id = inv.params["tuning"].isString() ? inv.params["tuning"].asString() : std::string();
    if (id.empty()) return Result<Json>::fail("studio.usage.tuning", "name the tuning: --tuning drop_d, drop_c_sharp, drop_c or standard");
    auto head = writableHead(inv);
    if (!head.ok()) return Result<Json>(head.error());
    Composition work = head->envelope.score;
    if (auto st = theory::setSongTuning(work, id); !st.ok())
        return Result<Json>::fail("studio.validation.tuning", st.error().message + "; nothing was written");
    auto out = commitScore(inv, head.value(), std::move(work), std::nullopt, "tuning " + id + " (studio cli)");
    if (out.ok()) out.value()["tuning"] = id;
    return out;
}

// ---------------- locks ----------------
Error lockError(std::string message) { return Error{"studio.validation.lock", std::move(message) + "; nothing was written"}; }

// The ids of a list "3,5"; blanks between them are passed. MG-4870: one item that is not an id refuses the list.
Result<std::vector<StableId>> idList(const char* option, const std::string& text) {
    std::vector<StableId> out;
    std::string cur;
    for (char ch : text + ",") {
        if (ch == ',') {
            while (!cur.empty() && (cur.back() == ' ' || cur.back() == '\r' || cur.back() == '\n')) cur.pop_back();
            if (!cur.empty()) {
                const auto id = readWhole(option, cur, 0, static_cast<std::uint64_t>(std::numeric_limits<StableId>::max()));
                if (!id.ok()) return lockError(std::string(option) + " must be ids: ID,ID,... (got '" + cur + "')");
                out.push_back(static_cast<StableId>(id.value()));
            }
            cur.clear();
        } else if (ch != ' ' || !cur.empty()) {
            cur += ch;
        }
    }
    return out;
}

std::string str(const Json& params, const char* key) { return params[key].isString() ? params[key].asString() : std::string(); }

Result<std::optional<int>> intParam(const Json& params, const char* key) {
    const std::string s = str(params, key);
    if (s.empty()) return std::optional<int>();
    std::size_t used = 0;
    int v = 0;
    try {
        v = std::stoi(s, &used);
    } catch (...) {
        used = 0;
    }
    if (used == 0 || used != s.size()) return Result<std::optional<int>>(lockError(std::string("--") + key + " must be a whole number"));
    return std::optional<int>(v);
}

// MG-3831: marks bars of one part as the hook of the song, or removes the mark, as one version; no note changes.
Result<Json> cmdEditHook(Invocation& inv) {
    const bool clear = inv.params["clear"].isBool() && inv.params["clear"].asBool();
    const auto track = intParam(inv.params, "track"), first = intParam(inv.params, "start_bar"), end = intParam(inv.params, "end_bar");
    const bool numbers = track.ok() && first.ok() && end.ok();
    const bool all = numbers && track.value() && first.value() && end.value();
    const bool any = !numbers || track.value() || first.value() || end.value();
    if (clear ? any : !all)
        return Result<Json>::fail("studio.usage.hook", "give --track ID --start-bar N --end-bar N (whole numbers, bars from 0, end not included), or --clear alone");
    auto head = writableHead(inv);
    if (!head.ok()) return Result<Json>(head.error());
    Composition work = head->envelope.score;
    if (clear) {
        if (!work.metadata.contains(analysis::kHookMarkMetadata))
            return Result<Json>::fail("studio.validation.hook", "the song has no hook mark; nothing was written");
        analysis::clearHookMark(work);
    } else if (auto st = analysis::markHook(work, static_cast<StableId>(*track.value()), *first.value(), *end.value()); !st.ok()) {
        return Result<Json>::fail("studio.validation.hook", st.error().message + "; nothing was written");
    }
    const Json hook = analysis::hookRecurrenceJson(work, analysis::hookRecurrence(work))["declared_hook"];
    auto out = commitScore(inv, head.value(), std::move(work), std::nullopt, clear ? "hook mark removed (studio cli)" : "hook marked (studio cli)");
    if (out.ok()) out.value()["declared_hook"] = hook;
    return out;
}

// Edits the lock of one unit on `c`; returns the lock in words.
Result<std::string> editLock(Composition& c, const Json& params, bool add) {
    using R = Result<std::string>;
    const std::string kind = str(params, "kind");
    const char* verb = add ? "lock" : "unlock";
    if (kind == "track") {
        // MG-4479: what is not a whole number is a track's name or id:N, by the rules every other command uses (findLane).
        if (const std::string ref = str(params, "track"); !ref.empty() && !readWhole("--track", ref, 0, std::numeric_limits<StableId>::max()).ok()) {
            const auto at = findLane(c, ref);
            if (!at.ok()) return R(lockError(at.error().message));
            const std::string label = laneLabel(c, at.value());
            if (c.tracks[at.value()].locked == add) return R(lockError("track " + label + " is already " + (add ? "locked" : "unlocked")));
            if (const auto set = setLaneLock(c, ref, add); !set.ok()) return R(lockError(set.error().message));
            return "track " + label;
        }
        const auto given = idList("--track", str(params, "track"));
        if (!given.ok()) return R(given.error());
        const auto& ids = given.value();
        if (ids.size() != 1) return R(lockError("--kind track needs --track ID"));
        for (auto& t : c.tracks)
            if (t.id == ids[0]) {
                if (t.locked == add) return R(lockError("track " + std::to_string(t.id) + " '" + t.name + "' is already " + (add ? "locked" : "unlocked")));
                t.locked = add;
                return "track " + std::to_string(t.id) + " '" + t.name + "'";
            }
        return R(lockError("no track " + std::to_string(ids[0]) + " to " + verb));
    }
    if (kind == "section") {
        const std::string label = str(params, "section");
        if (label.empty()) return R(lockError("--kind section needs --section LABEL"));
        const auto at = findSection(c.sections, label);  // a name, or "Chorus, bar 17" where two have one name (MG-3561)
        if (!at.ok()) return R(lockError(at.error().message + " (nothing to " + verb + ")"));
        Section& s = c.sections[at.value()];
        if (s.locked == add) return R(lockError("section '" + s.label + "' (bar " + std::to_string(s.startBar + 1) + ") is already " + (add ? "locked" : "unlocked")));
        s.locked = add;
        return "section '" + s.label + "' (bar " + std::to_string(s.startBar + 1) + ", " + std::to_string(s.bars) + " bars)";
    }
    if (kind == "note") {
        const auto given = idList("--notes", str(params, "notes"));
        if (!given.ok()) return R(given.error());
        const auto& ids = given.value();
        if (ids.empty()) return R(lockError("--kind note needs --notes ID,ID,..."));
        std::string list;
        for (StableId id : ids) {
            Note* hit = nullptr;
            for (auto& t : c.tracks)
                for (auto& n : t.notes)
                    if (n.id == id) hit = &n;
            if (!hit) return R(lockError("no note " + std::to_string(id) + " to " + verb));
            if (hit->locked == add) return R(lockError("note " + std::to_string(id) + " is already " + (add ? "locked" : "unlocked")));
            hit->locked = add;
            list += (list.empty() ? "" : ",") + std::to_string(id);
        }
        return "notes " + list;
    }
    if (kind == "chord") {
        auto idx = intParam(params, "chord");
        if (!idx.ok()) return R(idx.error());
        if (!idx.value()) return R(lockError("--kind chord needs --chord INDEX"));
        const int i = *idx.value();
        if (i < 0 || static_cast<std::size_t>(i) >= c.chords.size())
            return R(lockError("no chord " + std::to_string(i) + " to " + verb + " (the song has " + std::to_string(c.chords.size()) + ")"));
        auto& ch = c.chords[static_cast<std::size_t>(i)];
        if (ch.locked == add) return R(lockError("chord " + std::to_string(i) + " is already " + (add ? "locked" : "unlocked")));
        ch.locked = add;
        return "chord " + std::to_string(i) + " " + ch.symbol;
    }
    if (kind == "region") {
        if (!add) {
            const std::string id = str(params, "lock");
            if (id.empty()) return R(lockError("removing a region lock needs --lock ID (see studio lock list)"));
            if (auto st = arrange::removeRegionLock(c, id); !st.ok())
                return R(lockError("region lock " + id + ": " + st.error().message + " (" + st.error().code + ")"));
            return "region lock " + id;
        }
        // MG-2107: --scope section|track|chord|note|range (default range), the same five region locks as the Region
        // Lock panel, built into the same request the panel builds.
        const std::string scope = str(params, "scope").empty() ? std::string("range") : str(params, "scope");
        arrange::RegionLockRequest r;
        if (scope == "section") r.scope = arrange::RegionScope::Section;
        else if (scope == "track") r.scope = arrange::RegionScope::Track;
        else if (scope == "chord") r.scope = arrange::RegionScope::Chord;
        else if (scope == "note") r.scope = arrange::RegionScope::Note;
        else if (scope == "range") r.scope = arrange::RegionScope::Range;
        else return R(lockError("--scope must be section, track, chord, note or range"));
        auto a = intParam(params, "start_bar");
        auto b = intParam(params, "end_bar");
        if (!a.ok()) return R(a.error());
        if (!b.ok()) return R(b.error());
        const bool hasTracks = !str(params, "tracks").empty();
        if (r.scope == arrange::RegionScope::Section) {
            if (a.value() || b.value() || hasTracks)
                return R(lockError("--scope section locks the whole section: --start-bar, --end-bar and --tracks are refused"));
            const std::string label = str(params, "section");
            if (label.empty()) return R(lockError("--scope section needs --section LABEL"));
            const auto at = findSection(c.sections, label);
            if (!at.ok()) return R(lockError(at.error().message + " (nothing to lock)"));
            r.section = at.value();
        } else {
            if (!a.value() || !b.value())
                return R(lockError("--kind region --scope " + scope + " needs --start-bar A --end-bar B (0-based bars, end exclusive)"));
            r.startBar = *a.value();
            r.endBar = *b.value();
            if (r.scope == arrange::RegionScope::Chord && hasTracks) return R(lockError("--scope chord locks chords only: --tracks is refused"));
            if ((r.scope == arrange::RegionScope::Track || r.scope == arrange::RegionScope::Note) && !hasTracks)
                return R(lockError("--scope " + scope + " needs --tracks ID,ID,..."));
        }
        if (hasTracks) {
            auto given = idList("--tracks", str(params, "tracks"));
            if (!given.ok()) return R(given.error());
            r.tracks = std::move(given).take();
            if (r.tracks.empty()) return R(lockError("--tracks must be track ids: ID,ID,..."));
        }
        r.reason = str(params, "reason");
        auto lock = arrange::regionLockFor(c, r);
        if (!lock.ok()) return R(lockError(lock.error().message + " (" + lock.error().code + ")"));
        if (auto st = arrange::addRegionLock(c, r); !st.ok()) return R(lockError(st.error().message + " (" + st.error().code + ")"));
        return "region lock " + lock->id + ": " + arrange::regionLockText(c, lock.value());
    }
    return R(lockError("--kind must be track, section, region, note or chord"));
}

Result<Json> cmdLockEdit(Invocation& inv, bool add) {
    auto head = writableHead(inv);
    if (!head.ok()) return Result<Json>(head.error());
    Composition work = head->envelope.score;
    auto what = editLock(work, inv.params, add);
    if (!what.ok()) return Result<Json>(what.error());
    auto committed = commitScore(inv, head.value(), std::move(work), ws::ChangeKind::LockChange,
                                 std::string(add ? "lock " : "unlock ") + what.value() + " (studio cli)");
    if (!committed.ok()) return committed;
    Json out = committed.value();
    out["kind"] = str(inv.params, "kind");
    out["lock"] = what.value();
    return out;
}

Result<Json> cmdLockAdd(Invocation& inv) { return cmdLockEdit(inv, true); }
Result<Json> cmdLockRemove(Invocation& inv) { return cmdLockEdit(inv, false); }

Result<Json> cmdLockList(Invocation& inv) {
    auto snap = inv.params["revision"].isString() ? inv.service.snapshotAt(inv.params["revision"].asString()) : inv.service.snapshot(inv.branch());
    if (!snap.ok() && snap.error().code.rfind("ws.id.", 0) == 0)
        return Result<Json>::fail("ws.service.revision", "malformed version id: " + snap.error().message);
    if (!snap.ok()) return Result<Json>(snap.error());
    const Composition& c = snap->envelope.score;
    Json tracks = Json::array(), sections = Json::array(), notes = Json::array(), chords = Json::array(), regions = Json::array();
    for (const auto& t : c.tracks) {
        if (t.locked) {
            Json j = Json::object();
            j["id"] = Json(static_cast<std::uint64_t>(t.id));
            j["name"] = t.name;
            tracks.push(j);
        }
    }
    std::vector<StableId> ids;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            if (n.locked) ids.push_back(n.id);
    std::sort(ids.begin(), ids.end());
    for (StableId id : ids) notes.push(Json(static_cast<std::uint64_t>(id)));
    for (const auto& s : c.sections)
        if (s.locked) {
            Json j = Json::object();
            j["label"] = s.label;
            j["start_bar"] = Json(static_cast<std::int64_t>(s.startBar));
            j["bars"] = Json(static_cast<std::int64_t>(s.bars));
            sections.push(j);
        }
    for (std::size_t i = 0; i < c.chords.size(); ++i)
        if (c.chords[i].locked) {
            Json j = Json::object();
            j["index"] = Json(static_cast<std::uint64_t>(i));
            j["symbol"] = c.chords[i].symbol;
            chords.push(j);
        }
    auto rl = regionLocksOf(c);
    if (!rl.ok()) return Result<Json>(rl.error());
    for (const auto& l : rl.value()) {
        Json j = Json::object();
        j["id"] = l.id;
        j["start"] = Json(static_cast<std::int64_t>(l.start));
        j["end"] = Json(static_cast<std::int64_t>(l.end));
        Json tr = Json::array();
        for (StableId t : l.tracks) tr.push(Json(static_cast<std::uint64_t>(t)));
        j["tracks"] = tr;
        j["kinds"] = regionKindsText(l.kinds);
        j["reason"] = l.reason;
        j["scope"] = l.scope;
        j["text"] = arrange::regionLockText(c, l);
        regions.push(j);
    }
    Json out = Json::object();
    out["revision"] = snap->revision.id.str();
    out["tracks"] = tracks;
    out["sections"] = sections;
    out["notes"] = notes;
    out["chords"] = chords;
    out["regions"] = regions;
    return out;
}

// ---------------- catalog ----------------
CatalogInfo info(const std::string& params, const std::string& output, const char* sideEffect, std::vector<CatalogExample> examples,
                 const char* base) {
    CatalogInfo c;
    c.params = schemaOf(params.c_str());
    c.output = schemaOf(output.c_str());
    c.sideEffect = sideEffect;
    c.baseRevision = base;
    c.examples = std::move(examples);
    return c;
}

bool alwaysWrites(const Json&) { return true; }

void add(Registry& r, std::string name, std::string summary, bool writes, Handler h, CatalogInfo c) {
    CommandRow row{std::move(name), std::move(summary), writes ? std::function<bool(const Json&)>(alwaysWrites) : nullptr, false,
                   {0, 1, 2, 3, 4, 5, 7}, std::move(h)};
    row.catalog = std::move(c);
    r.add(std::move(row));
}

const char* kBranchProp = R"js("branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "branch name or id, default main"})js";
const char* kCommitProps = R"js("revision": {"type": "string"}, "token": {"type": "string"}, "sequence": {"type": "integer"},
    "content_hash": {"type": "string"}, "score_hash": {"type": "string"})js";

std::string lockParams() {
    return std::string(R"js({"type": "object", "additionalProperties": false, "required": ["kind"], "properties": {)js") + kBranchProp +
           R"js(, "kind": {"type": "string", "enum": ["track", "section", "region", "note", "chord"]},
        "track": {"type": "string", "minLength": 1, "maxLength": 256, "description": "track id, track name or id:N (kind track)"},
        "section": {"type": "string", "minLength": 1, "maxLength": 256, "description": "section label (kind section; kind region with scope section)"},
        "scope": {"type": "string", "enum": ["section", "track", "chord", "note", "range"], "description": "what a region lock protects, as the Region Lock panel (kind region, add; default range)"},
        "notes": {"type": "string", "minLength": 1, "maxLength": 65536, "description": "note ids ID,ID,... (kind note)"},
        "chord": {"type": "string", "minLength": 1, "maxLength": 32, "description": "chord index (kind chord)"},
        "start_bar": {"type": "string", "minLength": 1, "maxLength": 32, "description": "first bar, 0-based (kind region, add)"},
        "end_bar": {"type": "string", "minLength": 1, "maxLength": 32, "description": "end bar, exclusive (kind region, add)"},
        "tracks": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "track ids ID,ID,... (kind region, add; default all)"},
        "reason": {"type": "string", "minLength": 1, "maxLength": 200, "description": "why the region is locked (kind region, add)"},
        "lock": {"type": "string", "minLength": 1, "maxLength": 32, "description": "region lock id rlN (kind region, remove)"}}})js";
}

std::string lockOutput() {
    return std::string(R"js({"type": "object", "required": ["kind", "lock", "revision", "token", "sequence", "content_hash", "score_hash"],
        "properties": {"kind": {"type": "string"}, "lock": {"type": "string"}, )js") +
           kCommitProps + "}}";
}

}  // namespace

void addEditCommands(Registry& r) {
    const std::string branch = kBranchProp;
    add(r, "edit apply",
        "apply the note edit operations of --ops FILE (add, remove, modify, move, quantize, transpose by note id; at most 512) as one "
        "version with the piano roll's rules (needs --base-revision unless --dry-run)",
        true, cmdEditApply,
        info(std::string(R"js({"type": "object", "additionalProperties": false, "required": ["ops"], "properties": {)js") + branch +
                 R"js(, "ops": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "the op file (JSON, docs/cli/schema/edit-ops.schema.json)"}}})js",
             std::string(R"js({"type": "object", "required": ["file", "sha256", "ops", "revision", "token", "sequence", "content_hash", "score_hash",
                "changed", "summary"], "properties": {"file": {"type": "string"}, "sha256": {"type": "string"}, "ops": {"type": "integer"}, )js") +
                 kCommitProps + R"js(, "changed": {"type": "object", "required": ["added", "removed", "modified"], "properties": {
                "added": {"type": "array", "items": {"type": "integer"}}, "removed": {"type": "array", "items": {"type": "integer"}},
                "modified": {"type": "array", "items": {"type": "integer"}}}}, "summary": {"type": "array", "items": {"type": "string"}}}})js",
             "write",
             {{{"studio", "edit", "apply", "--ops", "{outdir}/missing-ops.json", "--input", "{song}", "--dry-run", "--json"}, 3,
               "an op file that cannot be read exits 3 and writes nothing (ops name notes by id from studio snapshot --out song.json)"}},
             "required"));

    add(r, "edit tuning",
        "set how low the bass and the guitars of the song may play (--tuning drop_d, drop_c_sharp, drop_c or standard) as one version; no note "
        "changes (needs --base-revision unless --dry-run)",
        true, cmdEditTuning,
        info(std::string(R"js({"type": "object", "additionalProperties": false, "required": ["tuning"], "properties": {)js") + branch +
                 R"js(, "tuning": {"type": "string", "enum": ["drop_d", "drop_c_sharp", "drop_c", "standard"], "description": "standard removes the tuning"}}})js",
             std::string(R"js({"type": "object", "required": ["tuning", "revision", "token", "sequence", "content_hash", "score_hash"],
                "properties": {"tuning": {"type": "string"}, )js") + kCommitProps + "}}",
             "write",
             {{{"studio", "edit", "tuning", "--tuning", "drop_c", "--input", "{song}", "--dry-run", "--json"}, 0,
               "the bass may go down to C1 and the guitars to C2 (dry run on a copy)"}},
             "required"));

    add(r, "edit hook",
        "mark bars of one part as the hook of the song (--track ID --start-bar N --end-bar N, bars from 0, end not included) or remove the mark (--clear) "
        "as one version; no note changes (needs --base-revision unless --dry-run)",
        true, cmdEditHook,
        info(std::string(R"js({"type": "object", "additionalProperties": false, "properties": {)js") + branch +
                 R"js(, "track": {"type": "string", "minLength": 1, "maxLength": 20, "description": "id of the part"},
                "start_bar": {"type": "string", "minLength": 1, "maxLength": 10, "description": "first bar, from 0"},
                "end_bar": {"type": "string", "minLength": 1, "maxLength": 10, "description": "bar after the last one"},
                "clear": {"type": "boolean", "description": "remove the mark; given alone"}}})js",
             std::string(R"js({"type": "object", "required": ["declared_hook", "revision", "token", "sequence", "content_hash", "score_hash"],
                "properties": {"declared_hook": {"type": "object", "description": "the hook the song has now, as in studio melody recurrence"}, )js") + kCommitProps + "}}",
             "write",
             {{{"studio", "edit", "hook", "--clear", "--input", "{song}", "--dry-run", "--json"}, 5,
               "a song without a hook mark has nothing to remove (studio.validation.hook); nothing is written"}},
             "required"));

    add(r, "lock list", "locked tracks, sections, notes, chords and region locks of the head or --revision", false, cmdLockList,
        info(std::string(R"js({"type": "object", "additionalProperties": false, "properties": {)js") + branch +
                 R"js(, "revision": {"type": "string", "minLength": 1, "maxLength": 256, "description": "revision id"}}})js",
             R"js({"type": "object", "required": ["revision", "tracks", "sections", "notes", "chords", "regions"], "properties": {
                "revision": {"type": "string"},
                "tracks": {"type": "array", "items": {"type": "object", "required": ["id", "name"], "properties": {"id": {"type": "integer"}, "name": {"type": "string"}}}},
                "sections": {"type": "array", "items": {"type": "object", "required": ["label", "start_bar", "bars"], "properties": {
                    "label": {"type": "string"}, "start_bar": {"type": "integer"}, "bars": {"type": "integer"}}}},
                "notes": {"type": "array", "items": {"type": "integer"}},
                "chords": {"type": "array", "items": {"type": "object", "required": ["index", "symbol"], "properties": {
                    "index": {"type": "integer"}, "symbol": {"type": "string"}}}},
                "regions": {"type": "array", "items": {"type": "object", "required": ["id", "start", "end", "tracks", "kinds", "reason", "scope", "text"],
                    "properties": {"id": {"type": "string"}, "start": {"type": "integer"}, "end": {"type": "integer"},
                    "tracks": {"type": "array", "items": {"type": "integer"}}, "kinds": {"type": "string"}, "reason": {"type": "string"},
                    "scope": {"type": "string"}, "text": {"type": "string"}}}}}})js",
             "read", {{{"studio", "lock", "list", "--input", "{song}", "--json"}, 0, "the locks of the head of main"}}, "optional"));

    add(r, "lock add",
        "lock a track (--track ID), section (--section LABEL), region (--kind region [--scope section|track|chord|note|range] with --section "
        "LABEL or --start-bar A --end-bar B [--tracks IDS], --reason TEXT, as the Region Lock panel), notes (--notes IDS) or chord "
        "(--chord INDEX) as one lock_change version (needs --base-revision unless --dry-run)",
        true, cmdLockAdd,
        info(lockParams(), lockOutput(), "write",
             {{{"studio", "lock", "add", "--kind", "region", "--start-bar", "0", "--end-bar", "1", "--reason", "approved opening", "--input",
                "{song}", "--dry-run", "--json"},
               0, "lock bar 1 on every track (dry run on a copy)"}},
             "required"));

    add(r, "lock remove",
        "unlock a track, section, region lock (--lock ID), notes or chord as one lock_change version; a command line clears a lock only "
        "with --allow-lock-override",
        true, cmdLockRemove,
        info(lockParams(), lockOutput(), "write",
             {{{"studio", "lock", "remove", "--kind", "region", "--lock", "rl1", "--input", "{song}", "--dry-run", "--json"}, 5,
               "removing a region lock the song does not have exits 5 and writes nothing"}},
             "required"));
}

}  // namespace mg::studio
