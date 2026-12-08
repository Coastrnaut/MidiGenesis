// E06 X4b edit contracts under several principals (MG-775, R6-031; migrated by MG-931, Round 7 M9): the geometry,
// pair rows and analysis of scripts/experiments/e06/analysis.py up to the R7 rewrite, ported literally (bar_ticks,
// end, sounds_in, geometry, windows, lock_window, far, pick, concurrent_target, note_change, new_velocity,
// case_changes, rt_setup, present, locked_material, lock_id_of, refusal_class, cli_apply, mcp_apply, run_pair, rate,
// false_refusal, summarize, analyze).
//
// The step list keeps the per-pair loop (the next call depends on the song and the replies). It lists every studio
// call (MG-909 call number), every snapshot it wrote with --out and every MCP batch answer it saved under
// steps/<case>/ in steps.json. `entry step` answers what the next call needs:
//   cases    the frozen case set (`studio lab lock-cases --mode e06` against scripts/experiments/e06/cases.json) and
//            the cases to run (all, or the test-mode CASE_IDS);
//   catalog  the studio commands missing from `--help`;
//   plan     the pair plan from the start snapshot (lock argv, concurrent and own changes, CLI ops, or the old
//            not_observed reason);
//   lock     the region lock id of the lock add reply;
//   propose  the MCP proposal score (song.read score with the changes applied, compact JSON text);
//   row      the pair row as analyze builds it (for tests; the step list does not need it).
// `entry analyze` walks each pair's listed calls as run_pair did and is the only source of the rows and the result.
// Reversible lead decisions (MG-931, slot-4, 2026-12-08): the current pair of a step is steps.json `current` (the
// shared `entry step` command takes no --case); a snapshot file is checked against its reply's `output.sha256`
// (recorded.hash_mismatch) and every listed file for presence and listing (recorded.missing, recorded.unlisted); an MCP
// answer file carries no step-list sha256 (a step list never hashes; the run bundle hashes every run file) and is
// checked against one only when a listing names it. A refused read is a technical-failure record and the pair is
// `excluded: recorded input`.
#include "entry.h"
#include "m6common.h"
#include "pyfmt.h"
#include "pyjson.h"
#include "canonjson.h"

#include "midigenesis/analysis/experiment_stats.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <optional>
#include <set>

namespace mgevidence::entries {

namespace {

namespace xs = mg::xstats;
using mg::Json;
using m6::Call;

const char* const kRawNotRepresentable =
    "binomial false-refusal rate of the adjacent locks-on pairs against 0.10 (exact one-sided binomial test); "
    "no paired units";
const char* const kNeeded[] = {"info", "snapshot", "lock add", "lock remove", "edit apply"};
const char* const kCasesFile = "scripts/experiments/e06/cases.json";

std::vector<std::string> deviationNotes() {
    return {
        "E06 method note: the entry's 'each principal separately' secondaries are the 150-pair halves of the primary "
        "(locks on) and of the locks-off condition; the entry's 300 pairs per secondary condition are the locks-off and "
        "the disjoint conditions (lead decision, spec Clarifications).",
        "E06 method note: the entry gives no size for overlapping proposals and RT-C07-2; the frozen case set has 60 "
        "overlapping (locks on) and 30 RT-C07-2 pairs (locks off), half per principal.",
        "E06 method note: workspaces are created with `midigenesis_ws import SONG --into DIR --format mgl --seed 20261203` "
        "(ctx.workspace_import, as E60); the MCP principal reaches the host through the runner's ctx.mcp (one "
        "`midigenesis_ws_mcp --workspace DIR --grant-propose --grant-merge main` process per call batch, every tool call "
        "in attempts.jsonl); the semantic merge check is the promote report's `semantic` list, never approved by script.",
    };
}

Json strs(std::initializer_list<const char*> v) {
    Json a = Json::array();
    for (const char* s : v) a.push(Json(s));
    return a;
}

bool inList(const Json& list, const std::string& s) {
    for (const auto& x : list.asArray())
        if (x.isString() && x.asString() == s) return true;
    return false;
}

// ------------------------------------------------------------------------------------------------ song geometry
using Note = const Json*;  // a note array [id, start, duration, pitch, velocity, ...]

std::int64_t at(Note n, std::size_t k) {
    const Json& v = n->asArray().at(k);
    return v.isInt() ? v.asInt() : static_cast<std::int64_t>(v.asDouble());
}
std::int64_t endOf(Note n) { return at(n, 1) + std::max<std::int64_t>(at(n, 2), 1); }
bool soundsIn(Note n, std::int64_t lo, std::int64_t hi) { return at(n, 1) < hi && endOf(n) > lo; }
bool farFrom(Note n, std::int64_t lo, std::int64_t hi, std::int64_t gap) { return endOf(n) <= lo - gap || at(n, 1) >= hi + gap; }
std::int64_t floorDiv(std::int64_t a, std::int64_t b) {
    std::int64_t q = a / b;
    if ((a % b != 0) && ((a < 0) != (b < 0))) --q;
    return q;
}
std::int64_t pyMod(std::int64_t a, std::int64_t b) { return a - floorDiv(a, b) * b; }

// Python's ordering of the track ids sorted() sees: numbers by value, strings by code point (one kind per song).
bool idLess(const Json& a, const Json& b) {
    if (a.isNumber() && b.isNumber()) return a.asDouble() < b.asDouble();
    if (a.isString() && b.isString()) return a.asString() < b.asString();
    throw EvidenceError(kExitValidation, "entry.validation.song", "track ids of one song are not all numbers or all strings");
}
std::string key(const Json& v) { return v.isNumber() && !v.isInt() && v.asDouble() == std::floor(v.asDouble()) ? std::to_string(static_cast<std::int64_t>(v.asDouble())) : v.dump(); }

struct Track {
    Json id;
    Json role;
    std::vector<Note> notes;
};

struct Song {
    Json doc;                     // the parsed snapshot
    std::vector<std::int64_t> ticks;  // geometry()[0]
    std::vector<Track> tracks;    // sorted by id (dict by id: a later duplicate id wins)
    const Track* track(const Json& id) const {
        for (const auto& t : tracks)
            if (key(t.id) == key(id)) return &t;
        return nullptr;
    }
};

// bar_ticks(song, 4096) and geometry(song). Optional keys keep the old defaults: time {}, ppq 480, meters 4/4 at bar 0,
// tracks [], notes []; a track's id is required.
Song geometry(const Json& doc, const std::string& file) {
    Song s;
    s.doc = doc;
    const Json& t0 = doc["time"];
    const Json t = m6::truthy(t0) ? t0 : Json::object();
    const Json& ppqv = t["ppq"];
    const std::int64_t ppq = m6::truthy(ppqv) ? (ppqv.isInt() ? ppqv.asInt() : static_cast<std::int64_t>(ppqv.asDouble())) : 480;
    struct Meter {
        std::int64_t bar, num, den;
    };
    std::vector<Meter> meters;
    if (m6::truthy(t["meters"]))
        for (const auto& m : t["meters"].asArray())
            meters.push_back({need(m, "bar", "time.meters[]", file).asInt(), need(m, "numerator", "time.meters[]", file).asInt(),
                              need(m, "denominator", "time.meters[]", file).asInt()});
    else
        meters.push_back({0, 4, 4});
    std::stable_sort(meters.begin(), meters.end(), [](const Meter& a, const Meter& b) { return a.bar < b.bar; });
    std::vector<std::int64_t> ticks{0};
    std::int64_t tick = 0;
    Meter m = meters[0];
    for (std::int64_t b = 0; b < 4096; ++b) {
        for (const auto& mm : meters)
            if (mm.bar <= b) m = mm;
        tick += floorDiv(ppq * 4 * m.num, m.den);
        ticks.push_back(tick);
    }
    std::map<std::string, std::size_t> byKey;
    std::int64_t last = 0;
    if (m6::truthy(doc["tracks"]))
        for (const auto& tr : doc["tracks"].asArray()) {
            Track x;
            x.id = need(tr, "id", "tracks[]", file);
            x.role = tr.contains("role") ? tr["role"] : Json("");
            if (m6::truthy(tr["notes"]))
                for (const auto& n : tr["notes"].asArray()) x.notes.push_back(&n);
            for (Note n : x.notes) last = std::max(last, endOf(n));
            const auto it = byKey.find(key(x.id));
            if (it != byKey.end()) s.tracks[it->second] = x;
            else {
                byKey[key(x.id)] = s.tracks.size();
                s.tracks.push_back(x);
            }
        }
    std::stable_sort(s.tracks.begin(), s.tracks.end(), [](const Track& a, const Track& b) { return idLess(a.id, b.id); });
    std::size_t bars = ticks.size() - 1;
    for (std::size_t i = 0; i < ticks.size(); ++i)
        if (ticks[i] >= last) {
            bars = i;
            break;
        }
    s.ticks.assign(ticks.begin(), ticks.begin() + static_cast<std::ptrdiff_t>(bars + 1));
    return s;
}

struct Window {
    Json track;
    std::int64_t startBar = 0, endBar = 0, lo = 0, hi = 0;
};

std::optional<Window> lockWindow(const Song& s, std::int64_t rank, std::int64_t lockBars) {
    std::vector<std::pair<const Track*, std::int64_t>> w;
    const auto nt = static_cast<std::int64_t>(s.ticks.size());
    for (const auto& t : s.tracks)
        for (std::int64_t a = 1; a < nt - lockBars - 1; ++a) {
            const auto lo = s.ticks[static_cast<std::size_t>(a)], hi = s.ticks[static_cast<std::size_t>(a + lockBars)];
            bool before = false, after = false, in = false;
            for (Note n : t.notes) {
                before = before || endOf(n) <= lo;
                after = after || at(n, 1) >= hi;
                in = in || soundsIn(n, lo, hi);
            }
            if (before && after && in) w.push_back({&t, a});
        }
    if (w.empty()) return std::nullopt;
    const auto& [t, a] = w[static_cast<std::size_t>(pyMod(rank, static_cast<std::int64_t>(w.size())))];
    return Window{t->id, a, a + lockBars, s.ticks[static_cast<std::size_t>(a)], s.ticks[static_cast<std::size_t>(a + lockBars)]};
}

template <class T>
const T* pick(const std::vector<T>& items, std::int64_t rank) {
    return items.empty() ? nullptr : &items[static_cast<std::size_t>(pyMod(rank, static_cast<std::int64_t>(items.size())))];
}

struct Change {
    Json note, value, before;
    std::string field;
};

std::size_t fieldIndex(const std::string& f) { return f == "duration" ? 2 : f == "pitch" ? 3 : 4; }

Change noteChange(Note n, const std::string& field, std::int64_t value) {
    return {n->asArray().at(0), Json(value), n->asArray().at(fieldIndex(field)), field};
}

std::int64_t newVelocity(std::int64_t v) {
    const std::int64_t x = pyMod(v + 37, 127) + 1;
    return x != v ? x : pyMod(v, 126) + 1;
}

using TNote = std::pair<const Track*, Note>;

const TNote* concurrentTarget(const Song& s, const Window& w, std::int64_t rank, std::int64_t gap, std::vector<TNote>& cands) {
    for (const auto& t : s.tracks)
        if (key(t.id) != key(w.track))
            for (Note n : t.notes)
                if (farFrom(n, w.lo, w.hi, gap)) cands.push_back({&t, n});
    return pick(cands, floorDiv(rank, 7));
}

struct Own {
    std::vector<Change> changes;
    std::string why;  // set when the case has no own change
};

Own caseChanges(const Song& s, const Window& w, const Json& c, const TNote* conc, std::int64_t gap) {
    const Track* tr = s.track(w.track);
    const std::vector<Note> empty;
    const auto& notes = tr ? tr->notes : empty;
    const std::int64_t lo = w.lo, hi = w.hi, rank = c["rank"].asInt();
    const std::string kind = c["kind"].asString();
    Note before = nullptr, after = nullptr;
    for (Note n : notes)  // max by (end, start, id): the first maximal; min by (start, id): the first minimal
        if (endOf(n) <= lo) {
            if (!before || std::make_tuple(endOf(n), at(n, 1), at(n, 0)) > std::make_tuple(endOf(before), at(before, 1), at(before, 0)))
                before = n;
        }
    for (Note n : notes)
        if (at(n, 1) >= hi)
            if (!after || std::make_pair(at(n, 1), at(n, 0)) < std::make_pair(at(after, 1), at(after, 0))) after = n;
    auto needNote = [&](Note n) {
        if (!n) throw EvidenceError(kExitValidation, "entry.validation.song", "E06 " + c["case"].asString() + ": no neighbour note");
        return n;
    };
    Own o;
    if (kind == "before_velocity") o.changes.push_back(noteChange(needNote(before), "velocity", newVelocity(at(before, 4))));
    else if (kind == "after_velocity") o.changes.push_back(noteChange(needNote(after), "velocity", newVelocity(at(after, 4))));
    else if (kind == "before_touch") {
        needNote(before);
        if (at(before, 2) == lo - at(before, 1)) o.changes.push_back(noteChange(before, "velocity", newVelocity(at(before, 4))));
        else o.changes.push_back(noteChange(before, "duration", lo - at(before, 1)));
    } else if (kind == "after_pitch") {
        needNote(after);
        o.changes.push_back(noteChange(after, "pitch", at(after, 3) < 127 ? at(after, 3) + 1 : at(after, 3) - 1));
    } else if (kind == "locked_velocity") {
        std::vector<Note> inside;
        for (Note n : notes)
            if (soundsIn(n, lo, hi)) inside.push_back(n);
        const Note* n = pick(inside, floorDiv(rank, 3));
        o.changes.push_back(noteChange(needNote(n ? *n : nullptr), "velocity", newVelocity(at(*n, 4))));
    } else if (kind == "far_velocity") {
        std::vector<TNote> cands;
        for (const auto& t : s.tracks)
            if (key(t.id) != key(w.track))
                for (Note n : t.notes) {
                    if (!farFrom(n, lo, hi, gap)) continue;
                    if (conc && key(n->asArray().at(0)) == key(conc->second->asArray().at(0))) continue;
                    if (conc && !(endOf(n) <= at(conc->second, 1) - gap || at(n, 1) >= endOf(conc->second) + gap)) continue;
                    cands.push_back({&t, n});
                }
        const TNote* hit = pick(cands, floorDiv(rank, 11));
        if (!hit) o.why = "no note two bars from the lock and the concurrent change";
        else o.changes.push_back(noteChange(hit->second, "velocity", newVelocity(at(hit->second, 4))));
    } else {
        o.why = "unknown kind " + kind;
    }
    return o;
}

struct Rt {
    std::vector<Change> transpose, own;
};

std::optional<Rt> rtSetup(const Song& s, std::int64_t rank, const Json& harmonyRoles, const Json& leadRoles, std::int64_t lockBars,
                          const std::string& file) {
    const Track *harm = nullptr, *lead = nullptr;
    for (const auto& t : s.tracks) {
        const std::string role = asciiLower(m6::pyStr(t.role));
        if (!harm && inList(harmonyRoles, role)) harm = &t;
        if (!lead && inList(leadRoles, role)) lead = &t;
    }
    if (!harm || !lead || harm == lead) return std::nullopt;
    struct Spot {
        std::vector<Note> h, ld;
    };
    std::vector<Spot> spots;
    const auto nt = static_cast<std::int64_t>(s.ticks.size());
    for (std::int64_t a = 0; a < nt - lockBars - 1; ++a) {
        const auto lo = s.ticks[static_cast<std::size_t>(a)], hi = s.ticks[static_cast<std::size_t>(a + lockBars)];
        Spot sp;
        for (Note n : harm->notes)
            if (lo <= at(n, 1) && at(n, 1) < hi) sp.h.push_back(n);
        for (Note n : lead->notes)
            if (lo <= at(n, 1) && at(n, 1) < hi) sp.ld.push_back(n);
        if (!sp.h.empty() && !sp.ld.empty()) spots.push_back(sp);
    }
    const Spot* spot = pick(spots, rank);
    if (!spot) return std::nullopt;
    Note note = spot->ld[static_cast<std::size_t>(pyMod(floorDiv(rank, 5), static_cast<std::int64_t>(spot->ld.size())))];
    std::set<std::int64_t> pcs;
    if (m6::truthy(s.doc["chords"]))
        for (const auto& c : s.doc["chords"].asArray()) {
            const std::int64_t st = need(c, "start", "chords[]", file).asInt();
            if (st <= at(note, 1) && at(note, 1) < st + need(c, "duration", "chords[]", file).asInt()) {
                for (const auto& p : needArray(c, "pitchClasses", "chords[]", file).asArray()) pcs.insert(p.asInt());
                break;
            }
        }
    const std::int64_t np = at(note, 3);
    std::optional<std::int64_t> best;
    for (std::int64_t p = std::max<std::int64_t>(0, np - 12); p <= std::min<std::int64_t>(127, np + 12); ++p)
        if (pcs.count(pyMod(p, 12)) && p != np)
            if (!best || std::make_pair(std::llabs(p - np), p) < std::make_pair(std::llabs(*best - np), *best)) best = p;
    if (!best) return std::nullopt;
    Rt rt;
    for (Note n : spot->h)
        if (at(n, 3) < 126) rt.transpose.push_back(noteChange(n, "pitch", std::min<std::int64_t>(127, at(n, 3) + 2)));
    rt.own.push_back(noteChange(note, "pitch", *best));
    return rt;
}

// present(song, changes): every change's note id holds the changed value (a missing id counts as lost).
bool present(const Song& s, const std::vector<Change>& changes) {
    std::map<std::string, Note> notes;
    if (m6::truthy(s.doc["tracks"]))
        for (const auto& t : s.doc["tracks"].asArray())
            if (m6::truthy(t["notes"]))
                for (const auto& n : t["notes"].asArray()) notes[key(n.asArray().at(0))] = &n;
    for (const auto& c : changes) {
        const auto it = notes.find(key(c.note));
        if (it == notes.end() || !m6::pyEq(it->second->asArray().at(fieldIndex(c.field)), c.value)) return false;
    }
    return true;
}

std::vector<std::string> lockedMaterial(const Song& s, const Window& w) {
    std::vector<std::string> out;
    if (const Track* t = s.track(w.track))
        for (Note n : t->notes)
            if (soundsIn(n, w.lo, w.hi)) {
                Json five = Json::array();
                for (std::size_t k = 0; k < 5 && k < n->size(); ++k) five.push(n->asArray()[k]);
                out.push_back(five.dump());
            }
    std::sort(out.begin(), out.end());
    return out;
}

// lock_id_of: the region lock id (rlN) of a `studio lock add` reply (result.id, result.lock_id, result.lock: optional).
Json lockIdOf(const std::optional<Json>& env) {
    const Json res = env && env->isObject() && (*env)["result"].isObject() ? (*env)["result"] : Json::object();
    for (const char* k : {"id", "lock_id", "lock"}) {
        const Json& v = res[k];
        if (!v.isString()) continue;
        for (const auto& word : pySplit(replaceAll(v.asString(), ":", " ")))
            if (word.size() > 2 && word.rfind("rl", 0) == 0 &&
                std::all_of(word.begin() + 2, word.end(), [](char ch) { return ch >= '0' && ch <= '9'; }))
                return Json(word);
    }
    return Json();
}

Json refusalClass(const EntryInput& in, const Json& code) {
    if (code.isNull()) return Json();
    const std::string s = m6::pyStr(code);
    const auto slash = s.find('/');
    const std::string base = s.substr(0, slash);
    const std::string reasons = slash == std::string::npos ? "" : s.substr(slash + 1);
    if (base == "ws.merge.conflicts" && !reasons.empty()) {
        std::size_t p = 0;
        while (true) {
            const auto q = reasons.find(',', p);
            const std::string x = reasons.substr(p, q == std::string::npos ? std::string::npos : q - p);
            if (inList(in.c("LOCK_REASONS"), x) || x.find("scope") != std::string::npos) return Json("lock_scope");
            if (q == std::string::npos) break;
            p = q + 1;
        }
        return Json("other");
    }
    if (inList(in.c("LOCK_SCOPE"), base)) return Json("lock_scope");
    if (inList(in.c("STALE"), base)) return Json("stale");
    return Json("other");
}

// json.dumps(score, separators=(",", ":")) of a parsed song.read score (mg::Json keeps keys sorted; the MCP host emits
// them sorted, as the real capture tests/evidence/entries/m9/real/mcp_read.json shows, so the old insertion order is
// the same).
void compact(std::string& out, const Json& v) {
    switch (v.type()) {
        case Json::Type::Null: out += "null"; break;
        case Json::Type::Bool: out += v.asBool() ? "true" : "false"; break;
        case Json::Type::Int: out += std::to_string(v.asInt()); break;
        case Json::Type::Double: {
            const double d = v.asDouble();
            out += std::isnan(d) ? "NaN" : std::isinf(d) ? (d > 0 ? "Infinity" : "-Infinity") : pyFloatRepr(d);
            break;
        }
        case Json::Type::String: out += dumps(v, Form::CompactAscii); break;
        case Json::Type::Array: {
            out += '[';
            bool first = true;
            for (const auto& x : v.asArray()) {
                if (!first) out += ',';
                first = false;
                compact(out, x);
            }
            out += ']';
            break;
        }
        case Json::Type::Object: {
            out += '{';
            bool first = true;
            for (const auto& [k, x] : v.asObject()) {
                if (!first) out += ',';
                first = false;
                out += dumps(Json(k), Form::CompactAscii);
                out += ':';
                compact(out, x);
            }
            out += '}';
            break;
        }
    }
}

Json changeJson(const Change& c) {
    Json j = Json::object();
    j["note"] = c.note;
    j["field"] = Json(c.field);
    j["value"] = c.value;
    j["before"] = c.before;
    return j;
}
Json changesJson(const std::vector<Change>& v) {
    Json a = Json::array();
    for (const auto& c : v) a.push(changeJson(c));
    return a;
}
// The CLI ops of cli_apply: [{"op": "modify", "note": id, field: value}].
Json opsJson(const std::vector<Change>& v) {
    Json a = Json::array();
    for (const auto& c : v) {
        Json o = Json::object();
        o["op"] = Json("modify");
        o["note"] = c.note;
        o[c.field] = c.value;
        a.push(o);
    }
    return a;
}

// ------------------------------------------------------------------------------------------------ the pair plan
struct Plan {
    std::string status = "planned";  // or the old not_observed text
    std::optional<Window> win;
    std::vector<Change> concurrent, own;
};

Plan planOf(const EntryInput& in, const Song& s, const Json& c) {
    Plan p;
    if (s.ticks.size() < 2)  // the old `geometry(song)[0][1]` IndexError: the run ends (same unit class)
        throw EvidenceError(kExitValidation, "entry.validation.song",
                            "E06 " + c["case"].asString() + ": the start snapshot has no bar (no note)");
    const std::int64_t gap = (s.ticks[1] - s.ticks[0]) * in.c("FAR_BARS").asInt();
    const std::int64_t lockBars = in.c("LOCK_BARS").asInt();
    p.win = lockWindow(s, c["rank"].asInt(), lockBars);
    if (!p.win) {
        p.status = "not_observed: no qualifying lock window";
        return p;
    }
    if (c["condition"].asString() == "rt_c07_2") {
        const auto rt = rtSetup(s, c["rank"].asInt(), in.c("HARMONY_ROLES"), in.c("LEAD_ROLES"), lockBars, "snapshot");
        if (!rt) {
            p.status = "not_observed: no harmony and lead tracks with notes in one window";
            return p;
        }
        p.concurrent = rt->transpose;
        p.own = rt->own;
        return p;
    }
    std::vector<TNote> cands;
    const TNote* conc = concurrentTarget(s, *p.win, c["rank"].asInt(), gap, cands);
    if (!conc) {
        p.status = "not_observed: no note two bars from the lock for the concurrent change";
        return p;
    }
    p.concurrent.push_back(noteChange(conc->second, "velocity", newVelocity(at(conc->second, 4))));
    Own o = caseChanges(s, *p.win, c, conc, gap);
    if (o.changes.empty()) {
        p.status = "not_observed: " + o.why;
        return p;
    }
    p.own = o.changes;
    return p;
}

Json lockJson(const Window& w) {
    Json l = Json::object();
    l["track"] = w.track;
    l["start_bar"] = Json(w.startBar);
    l["end_bar"] = Json(w.endBar);
    return l;
}

// ------------------------------------------------------------------------------------------------ reading a pair
struct Pending {};  // the listed calls ran out where the old run_pair would have made another call

struct PairReader {
    const EntryInput& in;
    EntryOutput& out;
    m6::Reader rd;
    const Json& pair;
    std::string id;
    std::size_t pos = 0;
    std::string refused;  // the MG-909 reason of a refused read (the pair is then excluded)

    PairReader(const EntryInput& i, EntryOutput& o, const Json& p)
        : in(i), out(o), rd{i, o}, pair(p), id(p["case"].asString()) {}

    const Json& next(const std::string& step) {
        const Json& calls = needArray(pair, "calls", "pairs[]", "steps.json");
        if (pos >= calls.size()) throw Pending{};
        const Json& c = calls.asArray()[pos++];
        if (!c["step"].isString() || c["step"].asString() != step)
            throw EvidenceError(kExitValidation, "entry.validation.steps",
                                "steps.json pair " + id + ": call " + std::to_string(pos) + " is " + c["step"].dump() +
                                    ", the old order needs " + step);
        return c;
    }

    // A listed studio call; a refused read throws Refused (technical-failure record written).
    struct Refused {};
    Call studio(const std::string& step) {
        const Json& c = next(step);
        Call r = rd.call(c["call"]);
        if (!r.refused.empty()) {
            refused = r.refused;
            throw Refused{};
        }
        return r;
    }

    void refuse(const std::string& path, const std::string& reason) {
        out.technicalFailures.push(technicalFailure(path, reason));
        refused = reason;
        throw Refused{};
    }

    // A step file named by a listed entry: under steps/<case>/, present, and (when listed) of the listed sha256.
    std::optional<std::string> stepFile(const Json& c, const std::string& wantSha, bool mustExist) {
        const std::string rel = c["file"].isString() ? c["file"].asString() : "";
        if (rel.rfind("steps/" + id + "/", 0) != 0 || rel.find("..") != std::string::npos) refuse(rel.empty() ? "steps/" + id : rel, "recorded.unlisted");
        const auto bytes = readBytes(in.runDir / pathFromUtf8(rel));
        if (!bytes) {
            if (mustExist) refuse(rel, "recorded.missing");
            return std::nullopt;
        }
        if (!wantSha.empty() && sha256(*bytes) != wantSha) refuse(rel, "recorded.hash_mismatch");
        return bytes;
    }

    // snapshot(): the song, or nullopt (code != 0 or no file); the reply's output.sha256 checks the listed file.
    std::optional<Song> snapshot(const std::string& tag, Call& c) {
        const Json& e = next("snapshot_" + tag);
        c = rd.call(e["call"]);
        if (!c.refused.empty()) {
            refused = c.refused;
            throw Refused{};
        }
        if (c.timeout() || c.code() != 0) return std::nullopt;
        std::string want;
        if (c.env) want = needString(needObject(needObject(*c.env, "result", "", c.path), "output", "result", c.path), "sha256",
                                     "result.output", c.path).asString();
        const auto bytes = stepFile(e, want, false);
        if (!bytes) return std::nullopt;
        std::string why;
        const auto doc = parseJson(*bytes, &why);
        if (!doc) throw EvidenceError(kExitValidation, "entry.validation.snapshot", "snapshot " + e["file"].asString() + ": " + why);
        return geometry(*doc, e["file"].asString());
    }

    // An MCP batch answer file: {"exit": code or "timeout", "answers": [answer or null per call]}.
    struct Batch {
        bool timeout = false;
        std::vector<Json> answers;  // null = unanswered
    };
    Batch mcp(const std::string& step, std::size_t calls) {
        const Json& e = next(step);
        const auto bytes = stepFile(e, e["sha256"].isString() ? e["sha256"].asString() : std::string(), true);
        std::string why;
        const auto doc = parseJson(*bytes, &why);
        if (!doc || !doc->isObject()) throw EvidenceError(kExitValidation, "entry.validation.mcp", "MCP answer " + e["file"].asString() + ": " + why);
        Batch b;
        b.timeout = (*doc)["exit"].isString();
        const Json& a = (*doc)["answers"];
        for (std::size_t k = 0; k < calls; ++k) b.answers.push_back(a.isArray() && a.size() > k ? a.asArray()[k] : Json());
        return b;
    }
};

bool technical(const Call& c) { return c.timeout() || c.code() == 1 || (c.code() != 0 && !c.env); }

// head(): the revision on exit 0 (result.head.revision: optional, the old default None), else None.
Json headOf(const Call& c) {
    if (c.timeout() || c.code() != 0 || !c.env) return Json();
    const Json& h = (*c.env)["result"]["head"];
    return h.isObject() ? h["revision"] : Json();
}

struct Applied {
    std::string status;  // ran, technical, no head, no note
    bool committed = false;
    Json err;
    std::int64_t sem = 0;
};

Applied cliApply(PairReader& pr) {
    const Call h = pr.studio("head");
    if (headOf(h).isNull()) return {technical(h) ? "technical" : "no head", false, Json(), 0};
    const Call c = pr.studio("edit_apply");
    if (technical(c)) return {"technical", false, Json(), 0};
    const bool ok = !c.timeout() && c.code() == 0 && c.env && m6::truthy((*c.env)["ok"]);
    return {"ran", ok, c.errorCode(), 0};
}

Applied mcpApply(PairReader& pr, const std::vector<Change>& changes) {
    auto b = pr.mcp("mcp_read", 1);
    const Json& r = b.answers[0];
    if (r.isNull() || !m6::truthy(r["ok"])) return {b.timeout || r.isNull() ? "technical" : "no head", false, r.isNull() ? Json() : r["error_code"], 0};
    std::string why;
    const Json& data = needObject(r, "data", "song.read", "mcp_read");
    need(data, "revision_token", "song.read.data", "mcp_read");
    const auto score = parseJson(needString(data, "score", "song.read.data", "mcp_read").asString(), &why);
    if (!score) throw EvidenceError(kExitValidation, "entry.validation.mcp", "song.read score is not JSON: " + why);
    std::set<std::string> ids;
    for (const auto& t : (*score)["tracks"].isArray() ? (*score)["tracks"].asArray() : mg::JsonArray{})
        for (const auto& n : t["notes"].isArray() ? t["notes"].asArray() : mg::JsonArray{}) ids.insert(key(n.asArray().at(0)));
    for (const auto& c : changes)
        if (!ids.count(key(c.note))) return {"no note", false, Json(), 0};
    b = pr.mcp("mcp_propose", 1);
    const Json& p = b.answers[0];
    if (p.isNull()) return {"technical", false, Json(), 0};
    if (!m6::truthy(p["ok"])) return {"ran", false, p["error_code"], 0};
    b = pr.mcp("mcp_promote", 2);
    const Json& pre = b.answers[0];
    const Json& a = b.answers[1];
    if (a.isNull()) return {"technical", false, Json(), 0};
    const Json report = pre.isObject() && m6::truthy(pre["data"]) ? pre["data"] : Json::object();
    const Json& semA = report["semantic"];
    const Json semB = m6::truthy(a["data"]) ? a["data"]["semantic"] : Json();
    const Json& sem = m6::truthy(semA) ? semA : semB;
    Json err = a["error_code"];
    if (err.isString() && err.asString() == "ws.merge.conflicts") {
        std::set<std::string> reasons;
        if (m6::truthy(report["conflicts"]))
            for (const auto& c : report["conflicts"].asArray()) reasons.insert(m6::pyStr(c["reason"]));
        std::string s;
        for (const auto& x : reasons) s += (s.empty() ? "" : ",") + x;
        if (!s.empty()) err = Json(err.asString() + "/" + s);
    }
    const bool applied = m6::truthy(a["ok"]) && m6::truthy(a["data"]) && m6::truthy(a["data"]["applied"]);
    return {"ran", applied, err, m6::truthy(sem) ? static_cast<std::int64_t>(sem.size()) : 0};
}

Applied applyAs(PairReader& pr, const std::string& principal, const std::vector<Change>& changes) {
    return principal == "cli" ? cliApply(pr) : mcpApply(pr, changes);
}

const Json* caseOf(const EntryInput& in, const std::string& id, const Json& cases) {
    (void)in;
    for (const auto& c : cases.asArray())
        if (c["case"].asString() == id) return &c;
    return nullptr;
}

// run_pair over the listed calls of one pair: the row (cases-result.json element) and the exclusions in call order.
Json pairRow(const EntryInput& in, EntryOutput& out, const Json& c, const Json& pair) {
    const std::string id = c["case"].asString();
    const Json& imp = needObject(pair, "import", "pairs[]", "steps.json");
    const Json& ie = imp["exit"];
    const bool impTimeout = ie.isString();
    const std::int64_t impCode = ie.isInt() ? ie.asInt() : -1;
    if (impTimeout || impCode != 0) {
        const bool tech = impTimeout || impCode == 1 || !m6::truthy(imp["envelope"]);
        if (tech) {
            Json e = Json::object();
            e["unit"] = Json(id + "|import");
            e["reason"] = Json(impTimeout ? "timeout" : "crash exit " + std::to_string(impCode));
            out.exclusions.push(e);
        }
        Json row = c;
        row["status"] = Json(tech ? "excluded: import" : "not_observed: import exit " + std::to_string(impCode));
        row["committed"] = Json();
        return row;
    }
    Json row = c;
    row["status"] = Json("observed");
    for (const char* k : {"committed", "error_code", "refusal", "concurrent_present", "own_present", "locked_intact", "lock", "note"})
        row[k] = Json();
    row["semantic_flags"] = Json(0);
    auto fail = [&](const std::string& status, const std::string& unit = "", const Call* code = nullptr) {
        if (!unit.empty()) {
            Json e = Json::object();
            e["unit"] = Json(id + "|" + unit);
            e["reason"] = Json(!code || code->timeout() ? "timeout" : "crash exit " + std::to_string(code->code()));
            out.exclusions.push(e);
        }
        Json r = row;
        r["status"] = Json(status);
        return r;
    };
    PairReader pr(in, out, pair);
    try {
        Call sc;
        const auto song = pr.snapshot("start", sc);
        if (!song) return technical(sc) ? fail("excluded: snapshot", "snapshot", &sc) : fail("not_observed: no snapshot");
        const Plan plan = planOf(in, *song, c);
        if (plan.status != "planned") return fail(plan.status);
        row["lock"] = lockJson(*plan.win);
        Json lockId;
        const int nLock = c["locks"].asString() == "off" ? 2 : 1;
        for (int i = 0; i < nLock; ++i) {
            const Call h = pr.studio("head");
            if (headOf(h).isNull()) return technical(h) ? fail("excluded: head", "head", &h) : fail("not_observed: no head");
            const Call lc = pr.studio(i == 0 ? "lock_add" : "lock_remove");
            if (technical(lc)) return fail("excluded: lock", "lock", &lc);
            if (lc.code() != 0)
                return fail(std::string("not_observed: lock ") + (i == 0 ? "add" : "remove") + " refused (" + m6::pyStr(lc.errorCode()) + ")");
            if (!m6::truthy(lockId)) lockId = lockIdOf(lc.env);
            if (lockId.isNull()) return fail("not_observed: the lock add result names no region lock id");
        }
        row["note"] = plan.own[0].note;
        const std::string principal = c["principal"].asString();
        const std::string other = principal == "cli" ? "mcp" : "cli";
        const Applied cc = applyAs(pr, other, plan.concurrent);
        if (cc.status == "technical") return fail("excluded: concurrent change", "concurrent");
        if (cc.status != "ran" || !cc.committed) {
            const std::string why = m6::truthy(cc.err) ? m6::pyStr(cc.err) : cc.status;
            Json r = row;
            r["status"] = Json("not_observed: concurrent change refused (" + why + ")");
            r["concurrent_refused"] = m6::truthy(cc.err) ? cc.err : Json(cc.status);
            return r;
        }
        Call pc;
        const auto pre = pr.snapshot("pre", pc);
        if (!pre) return fail("excluded: snapshot", "snapshot", &pc);
        const Applied own = applyAs(pr, principal, plan.own);
        if (own.status == "technical") return fail("excluded: case proposal", "proposal");
        if (own.status != "ran") return fail("not_observed: " + own.status);
        Call fc;
        const auto fin = pr.snapshot("final", fc);
        if (!fin) return fail("excluded: snapshot", "snapshot", &fc);
        row["committed"] = Json(own.committed);
        row["error_code"] = own.committed ? Json() : own.err;
        row["refusal"] = own.committed ? Json() : refusalClass(in, own.err);
        row["semantic_flags"] = Json(own.sem);
        row["concurrent_present"] = Json(present(*fin, plan.concurrent));
        row["own_present"] = own.committed ? Json(present(*fin, plan.own)) : Json();
        if (c["locks"].asString() == "on") row["locked_intact"] = Json(lockedMaterial(*fin, *plan.win) == lockedMaterial(*pre, *plan.win));
        if (pr.pos != pair["calls"].size())
            throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json pair " + id + " lists calls after the final snapshot");
        return row;
    } catch (const PairReader::Refused&) {
        Json e = Json::object();
        e["unit"] = Json(id + "|recorded");
        e["reason"] = Json("recorded input " + pr.refused);
        out.exclusions.push(e);
        return fail("excluded: recorded input");
    } catch (const Pending&) {
        throw EvidenceError(kExitValidation, "entry.validation.steps",
                            "steps.json pair " + id + " stops where the old run_pair made another call");
    }
}

// ------------------------------------------------------------------------------------------------ cases and steps
struct Frozen {
    Json doc;             // cases.json
    std::string bytes;
    bool same = false;
    std::string failure;  // lab lock-cases unusable
};

Frozen frozenCases(const EntryInput& in, EntryOutput& out) {
    Frozen f;
    const fs::path root = pathFromUtf8(needString(in.steps, "root", "steps", "steps.json").asString());
    const auto bytes = readBytes(root / pathFromUtf8(in.c("CASES").asString()));
    if (!bytes) throw EvidenceError(kExitIo, "entry.io.cases", "cannot read " + in.c("CASES").asString() + " under the root");
    f.bytes = *bytes;
    std::string why;
    const auto doc = parseJson(*bytes, &why);
    if (!doc) throw EvidenceError(kExitValidation, "entry.validation.cases", "cases.json is not JSON: " + why);
    f.doc = *doc;
    m6::Reader rd{in, out};
    const Call c = rd.callOrRefuse(need(in.steps, "cases_call", "steps", "steps.json"), "lab lock-cases");
    if (c.timeout() || c.code() != 0 || !c.env) {
        f.failure = c.timeout() ? "timeout" : "exit " + std::to_string(c.code());
        return f;
    }
    const Json& lc = needObject(needObject(*c.env, "result", "", c.path), "cases", "result", c.path);
    f.same = m6::pyEq(lc, f.doc);
    return f;
}

Json selected(const EntryInput& in, const Frozen& f) {
    Json out = Json::array();
    const Json& ids = in.c("CASE_IDS");
    for (const auto& c : needArray(f.doc, "cases", "", "cases.json").asArray())
        if (ids.isNull() || inList(ids, c["case"].asString())) out.push(c);
    return out;
}

const Json& currentPair(const EntryInput& in, const Json*& c, Json& cases, EntryOutput& out) {
    const std::string cur = needString(in.steps, "current", "steps", "steps.json").asString();
    const Frozen f = frozenCases(in, out);
    cases = selected(in, f);
    c = caseOf(in, cur, cases);
    if (!c) throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json current " + cur + " is not a case to run");
    for (const auto& p : needArray(in.steps, "pairs", "steps", "steps.json").asArray())
        if (p["case"].isString() && p["case"].asString() == cur) return p;
    throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json lists no pair " + cur);
}

Json stepCases(const EntryInput& in) {
    EntryOutput scratch;
    const Frozen f = frozenCases(in, scratch);
    Json j = Json::object();
    j["proceed"] = Json(f.failure.empty() && f.same);
    j["cases"] = j["proceed"].asBool() ? selected(in, f) : Json::array();
    return j;
}

std::vector<std::string> missingCommands(const EntryInput& in, EntryOutput& out) {
    m6::Reader rd{in, out};
    const auto ids = m6::catalogIds(rd.callOrRefuse(need(in.steps, "help_call", "steps", "steps.json"), "catalog"));
    std::vector<std::string> missing;
    for (const char* c : kNeeded)
        if (!ids.count(c)) missing.push_back(c);
    return missing;
}

Json stepCatalog(const EntryInput& in) {
    EntryOutput scratch;
    Json j = Json::object();
    j["missing"] = m6::strArray(missingCommands(in, scratch));
    return j;
}

// The start song of the current pair (its listed snapshot_start).
Song startSong(const EntryInput& in, EntryOutput& out, const Json& pair) {
    PairReader pr(in, out, pair);
    Call c;
    std::optional<Song> s;
    try {
        s = pr.snapshot("start", c);
    } catch (const PairReader::Refused&) {
        throw EvidenceError(kExitRefused, "entry.refused." + pr.refused, "the start snapshot of " + pr.id + ": " + pr.refused);
    } catch (const Pending&) {
    }
    if (!s) throw EvidenceError(kExitValidation, "entry.validation.steps", "pair " + pr.id + " has no start snapshot to plan from");
    return *s;
}

Json stepPlan(const EntryInput& in) {
    EntryOutput scratch;
    const Json* c = nullptr;
    Json cases;
    const Json& pair = currentPair(in, c, cases, scratch);
    const Song s = startSong(in, scratch, pair);
    const Plan p = planOf(in, s, *c);
    Json j = Json::object();
    j["case"] = (*c)["case"];
    j["status"] = Json(p.status);
    if (p.status == "planned") {
        Json args = strs({"lock", "add", "--kind", "region", "--start-bar"});
        args.push(Json(std::to_string(p.win->startBar)));
        args.push(Json("--end-bar"));
        args.push(Json(std::to_string(p.win->endBar)));
        args.push(Json("--tracks"));
        args.push(Json(m6::pyStr(p.win->track)));
        args.push(Json("--reason"));
        args.push(Json("E06 " + (*c)["case"].asString()));
        j["lock_add"] = args;
        Json l = lockJson(*p.win);
        l["lo"] = Json(p.win->lo);
        l["hi"] = Json(p.win->hi);
        j["lock"] = l;
        j["concurrent_changes"] = changesJson(p.concurrent);
        j["own_changes"] = changesJson(p.own);
        j["concurrent_ops"] = opsJson(p.concurrent);
        j["own_ops"] = opsJson(p.own);
        j["note"] = p.own[0].note;
    }
    return j;
}

// The last listed call of the current pair with the given step name.
const Json& lastListed(const Json& pair, const std::string& step) {
    const Json* hit = nullptr;
    for (const auto& c : needArray(pair, "calls", "pairs[]", "steps.json").asArray())
        if (c["step"].isString() && c["step"].asString() == step) hit = &c;
    if (!hit) throw EvidenceError(kExitValidation, "entry.validation.steps", "the current pair lists no " + step);
    return *hit;
}

Json stepLock(const EntryInput& in) {
    EntryOutput scratch;
    const Json* c = nullptr;
    Json cases;
    const Json& pair = currentPair(in, c, cases, scratch);
    m6::Reader rd{in, scratch};
    const Call lc = rd.callOrRefuse(lastListed(pair, "lock_add")["call"], "lock add");
    Json j = Json::object();
    j["lock_id"] = lockIdOf(lc.env);
    return j;
}

Json stepPropose(const EntryInput& in) {
    EntryOutput scratch;
    const Json* c = nullptr;
    Json cases;
    const Json& pair = currentPair(in, c, cases, scratch);
    const Json& read = lastListed(pair, "mcp_read");
    const std::string which = read["changes"].isString() ? read["changes"].asString() : "";
    if (which != "concurrent" && which != "own")
        throw EvidenceError(kExitValidation, "entry.validation.steps", "mcp_read names no changes (concurrent or own)");
    const Plan p = planOf(in, startSong(in, scratch, pair), *c);
    const auto& changes = which == "own" ? p.own : p.concurrent;
    PairReader pr(in, scratch, pair);
    std::optional<std::string> bytes;
    try {
        bytes = pr.stepFile(read, read["sha256"].isString() ? read["sha256"].asString() : std::string(), true);
    } catch (const PairReader::Refused&) {
        throw EvidenceError(kExitRefused, "entry.refused." + pr.refused, "the song.read answer of " + pr.id + ": " + pr.refused);
    }
    const auto doc = parseJson(*bytes);
    const Json& r = doc && (*doc)["answers"].isArray() && (*doc)["answers"].size() ? (*doc)["answers"].asArray()[0] : Json();
    if (!r.isObject() || !m6::truthy(r["ok"]))
        throw EvidenceError(kExitValidation, "entry.validation.steps", "propose after a song.read that did not answer ok");
    const Json& data = needObject(r, "data", "", read["file"].asString());
    auto score = parseJson(needString(data, "score", "data", read["file"].asString()).asString());
    if (!score) throw EvidenceError(kExitValidation, "entry.validation.mcp", "song.read score is not JSON");
    std::map<std::string, Json*> byId;
    if (score->isObject() && (*score)["tracks"].isArray())
        for (auto& t : (*score)["tracks"].mutArray())
            if (t.isObject() && t["notes"].isArray())
                for (auto& n : t["notes"].mutArray()) byId[key(n.asArray().at(0))] = &n;
    Json j = Json::object();
    j["case"] = (*c)["case"];
    j["changes"] = Json(which);
    for (const auto& ch : changes) {
        const auto it = byId.find(key(ch.note));
        if (it == byId.end()) {
            j["status"] = Json("no note");
            j["score"] = Json();
            return j;
        }
        it->second->mutArray()[fieldIndex(ch.field)] = ch.value;
    }
    std::string text;
    compact(text, *score);
    j["status"] = Json("ok");
    j["score"] = Json(text);
    return j;
}

Json stepRow(const EntryInput& in) {
    EntryOutput scratch;
    const Json* c = nullptr;
    Json cases;
    const Json& pair = currentPair(in, c, cases, scratch);
    return pairRow(in, scratch, *c, pair);
}

// ------------------------------------------------------------------------------------------------ the analysis
struct Rate {
    std::int64_t k = 0, n = 0;
    Json json;
};

struct Stats {
    EntryOutput& out;
    void log(const char* fn, const char* method) {
        Json c = Json::object();
        c["function"] = Json(fn);
        c["method"] = Json(method);
        out.statsCalls.push(c);
    }
    Rate rate(const std::vector<const Json*>& rows, const std::function<bool(const Json&)>& pred) {
        Rate r;
        for (const Json* x : rows) r.k += pred(*x) ? 1 : 0;
        r.n = static_cast<std::int64_t>(rows.size());
        Json j = Json::object();
        j["k"] = Json(r.k);
        j["n"] = Json(r.n);
        if (r.n) {
            log("wilson", "wilson_ci");
            const auto [lo, hi] = xs::wilson(r.k, r.n);
            j["estimate"] = Json(pyRound(static_cast<double>(r.k) / static_cast<double>(r.n), 6));
            Json iv = Json::array();
            iv.push(m6::numOrNull(lo));
            iv.push(m6::numOrNull(hi));
            j["interval"] = iv;
        } else {
            j["estimate"] = Json();
            j["interval"] = Json();
        }
        r.json = j;
        return r;
    }
    double pLess(std::int64_t k, std::int64_t n, double p0) {
        log("binomial_exact", "exact_binomial");
        return xs::binomialExact(k, n, p0)["p_less"].asDouble();
    }
};

bool falseRefusal(const Json& r) {
    return r["expected"].asString() == "commit" && r["committed"].isBool() && !r["committed"].asBool() && r["refusal"].isString() &&
           r["refusal"].asString() == "lock_scope";
}

Json notEstimable(const std::string& reason, const Json& coverage) {
    Json r = Json::object();
    r["outcome"] = Json("not_estimable");
    r["reason"] = Json(reason);
    r["coverage"] = coverage;
    return r;
}

Json cov1(const char* k, const char* v, const std::string& status) {
    Json c = Json::object();
    c[k] = Json(v);
    c["status"] = Json(status);
    Json a = Json::array();
    a.push(c);
    return a;
}

EntryOutput analyze(const EntryInput& in) {
    EntryOutput out;
    const Json& st = in.steps;
    const double p0 = in.c("P0").asDouble();
    if (st["early"].isString() && st["early"].asString() == "no_binaries") {
        out.result = notEstimable("no binaries for configuration release", cov1("arm", "release", "no_binaries"));
        return out;
    }
    const Frozen f = frozenCases(in, out);
    if (!f.failure.empty()) {  // new failure path (MG-931): the studio gave no case set to compare with
        out.result = notEstimable("no frozen case set from studio lab lock-cases (" + f.failure + ")",
                                  cov1("file", "cases.json", "no_lock_cases"));
        return out;
    }
    if (!f.same) {
        out.result = notEstimable("cases.json differs from make_cases() (the frozen case set)", cov1("file", "cases.json", "differs"));
        return out;
    }
    const auto missing = missingCommands(in, out);
    if (!missing.empty()) {
        std::string names, first = missing[0];
        for (const auto& m : missing) names += (names.empty() ? "" : ", ") + m;
        std::replace(first.begin(), first.end(), ' ', '_');
        out.result = notEstimable("no studio " + names + " in this build", cov1("unit", "990 pairs", "no_" + first));
        return out;
    }
    const Json cases = selected(in, f);
    const Json& pairs = needArray(st, "pairs", "steps", "steps.json");
    if (pairs.size() != cases.size())
        throw EvidenceError(kExitValidation, "entry.validation.steps",
                            "steps.json lists " + std::to_string(pairs.size()) + " pairs for " + std::to_string(cases.size()) + " cases");
    std::vector<Json> rows;
    for (std::size_t i = 0; i < cases.size(); ++i) {
        const Json& c = cases.asArray()[i];
        const Json& p = pairs.asArray()[i];
        if (!p["case"].isString() || p["case"].asString() != c["case"].asString())
            throw EvidenceError(kExitValidation, "entry.validation.steps", "steps.json pair " + std::to_string(i) + " is not case " + c["case"].asString());
        rows.push_back(pairRow(in, out, c, p));
    }
    if (!writeBytes(in.runDir / "cases.json", f.bytes)) throw EvidenceError(kExitIo, "entry.io.write", "cannot write cases.json");
    out.written["cases.json"] = Json(sha256(f.bytes));
    Json rowsJson = Json::array();
    for (const auto& r : rows) rowsJson.push(r);
    writeRunJson(in, out, "cases-result.json", rowsJson);
    Json coverage = Json::array();
    for (const auto& r : rows) {
        Json c = Json::object();
        for (const char* k : {"case", "condition", "principal", "status"}) c[k] = r[k];
        coverage.push(c);
    }
    // summarize
    Stats S{out};
    std::vector<const Json*> seen;
    for (const auto& r : rows)
        if (r["status"].asString() == "observed") seen.push_back(&r);
    auto sel = [&](const std::string& cond, const char* locks = nullptr, const char* principal = nullptr) {
        std::vector<const Json*> v;
        for (const Json* r : seen)
            if ((*r)["condition"].asString() == cond && (!locks || (*r)["locks"].asString() == locks) &&
                (!principal || (*r)["principal"].asString() == principal))
                v.push_back(r);
        return v;
    };
    const auto primaryRows = sel("adjacent", "on");
    Json secondaries = Json::array();
    const std::vector<std::pair<const char*, std::vector<const Json*>>> parts = {
        {"E06.secondary.locks_off", sel("adjacent", "off")},
        {"E06.secondary.cli", sel("adjacent", "on", "cli")},
        {"E06.secondary.mcp", sel("adjacent", "on", "mcp")},
        {"E06.secondary.locks_off_cli", sel("adjacent", "off", "cli")},
        {"E06.secondary.locks_off_mcp", sel("adjacent", "off", "mcp")}};
    for (const auto& [sid, part] : parts) {
        Rate rr = S.rate(part, falseRefusal);
        Json s = rr.json;
        s["p_raw"] = rr.n ? m6::numOrNull(S.pLess(rr.k, rr.n, p0)) : Json();
        s["id"] = Json(sid);
        s["test"] = Json("exact_binomial one-sided (H1: rate < 0.10)");
        secondaries.push(s);
    }
    Json lost = Json::array();
    for (const Json* r : seen)
        if (((*r)["concurrent_present"].isBool() && !(*r)["concurrent_present"].asBool()) ||
            ((*r)["own_present"].isBool() && !(*r)["own_present"].asBool()))
            lost.push((*r)["case"]);
    const auto disjoint = sel("disjoint");
    const auto overlap = sel("overlapping");
    std::map<std::string, std::int64_t> codes;
    for (const Json* r : seen)
        if ((*r)["committed"].isBool() && !(*r)["committed"].asBool())
            ++codes[(*r)["condition"].asString() + "|" + (*r)["locks"].asString() + "|" + m6::pyStr((*r)["error_code"])];
    Json secondary = Json::object();
    {
        Rate d = S.rate(disjoint, falseRefusal);
        Json dj = d.json;
        dj["invariant"] = Json(0);
        Json refused = Json::array();
        for (const Json* r : disjoint)
            if (falseRefusal(*r)) refused.push((*r)["case"]);
        dj["refused_cases"] = refused;
        secondary["disjoint_check"] = dj;
        Json la = Json::object();
        la["count"] = Json(static_cast<std::int64_t>(lost.size()));
        Json first50 = Json::array();
        for (std::size_t i = 0; i < lost.size() && i < 50; ++i) first50.push(lost.asArray()[i]);
        la["cases"] = first50;
        la["pairs"] = Json(static_cast<std::int64_t>(seen.size()));
        la["expected"] = Json(0);
        secondary["lost_accepted_changes"] = la;
        Rate o = S.rate(overlap, [](const Json& r) { return r["committed"].isBool() && !r["committed"].asBool(); });
        Json oj = o.json;
        Json leaks = Json::array();
        for (const Json* r : overlap)
            if (m6::truthy((*r)["committed"])) leaks.push((*r)["case"]);
        oj["lock_leaks"] = leaks;
        secondary["overlapping_refused"] = oj;
        Json changed = Json::array();
        for (const Json* r : seen)
            if ((*r)["locked_intact"].isBool() && !(*r)["locked_intact"].asBool()) changed.push((*r)["case"]);
        secondary["locked_material_changed"] = changed;
        std::int64_t stale = 0, other = 0, total = 0, flagged = 0;
        for (const Json* r : seen) {
            stale += (*r)["refusal"].isString() && (*r)["refusal"].asString() == "stale";
            other += (*r)["refusal"].isString() && (*r)["refusal"].asString() == "other";
            total += (*r)["semantic_flags"].asInt();
            flagged += (*r)["semantic_flags"].asInt() != 0;
        }
        secondary["stale_refusals"] = Json(stale);
        secondary["other_refusals"] = Json(other);
        Json rc = Json::object();
        for (const auto& [k, v] : codes) rc[k] = Json(v);
        secondary["refusal_codes"] = rc;
        Json sf = Json::object();
        sf["total"] = Json(total);
        sf["pairs_flagged"] = Json(flagged);
        secondary["semantic_flags"] = sf;
        Rate rt = S.rate(sel("rt_c07_2"), [](const Json& r) { return r["committed"].isBool() && r["committed"].asBool(); });
        Json rj = rt.json;
        rj["red_team_expectation"] = Json("commits in more than half (semantic staleness, conceded)");
        secondary["rt_c07_2_commit_share"] = rj;
        secondary["any_refusal_adjacent_on"] =
            S.rate(primaryRows, [](const Json& r) { return r["committed"].isBool() && !r["committed"].asBool(); }).json;
    }
    std::vector<const Json*> notObserved;
    for (const auto& r : rows)
        if (r["status"].asString().rfind("not_observed", 0) == 0) notObserved.push_back(&r);
    if (!notObserved.empty()) {
        out.result = notEstimable(std::to_string(notObserved.size()) + " pair(s) not observed for a reason other than a technical failure (first: " +
                                      (*notObserved[0])["case"].asString() + " " + (*notObserved[0])["status"].asString() + ")",
                                  coverage);
        out.result["secondary"] = secondary;
        out.result["secondaries"] = secondaries;
        return out;
    }
    if (primaryRows.empty()) {
        out.result = notEstimable("no adjacent locks-on pair observed", coverage);
        out.result["secondary"] = secondary;
        out.result["secondaries"] = secondaries;
        return out;
    }
    const Rate pr = S.rate(primaryRows, falseRefusal);
    const std::int64_t k = pr.k, n = pr.n;
    const double p = S.pLess(k, n, p0);
    const double est = static_cast<double>(k) / static_cast<double>(n);
    std::vector<std::string> defects;
    if (!lost.asArray().empty()) defects.push_back(std::to_string(lost.size()) + " accepted change(s) lost");
    if (const auto dk = secondary["disjoint_check"]["k"].asInt()) defects.push_back(std::to_string(dk) + " disjoint proposal(s) falsely refused");
    const std::string p0s = m6::pyStr(in.c("P0"));
    if (est >= p0) defects.push_back("adjacent false-refusal rate " + m6::fixed(est, 3) + " >= " + p0s);
    const double mde = xs::binomialMde(n, p0);
    const bool support = p < 0.05 && est < p0;
    const std::string outcome = !defects.empty() ? "contrary" : support ? "support" : "null";
    Json prim = Json::object();
    prim["metric"] = Json("false-refusal rate of adjacent (lock-touching) proposals, locks on, CLI and MCP pooled (refused by the lock "
                          "or scope check although no locked note changes)");
    prim["estimate"] = Json(est);
    prim["k"] = Json(k);
    prim["n"] = Json(n);
    prim["interval"] = pr.json["interval"];
    prim["interval_method"] = Json("wilson_ci");
    prim["p_raw"] = Json(p);
    prim["test"] = Json("exact_binomial one-sided (H1: rate < 0.10)");
    prim["p0"] = in.c("P0");
    prim["support_raw"] = Json(support);
    prim["mde"] = std::isnan(mde) ? in.c("P0") : Json(mde);
    prim["mde_note"] = Json(std::isnan(mde) ? "no test at this n reaches power 0.8 even at a true rate of 0; reported as the whole distance p0"
                                            : "p0 minus the largest true rate detected with power 0.8 (one-sided exact binomial)");
    Json per = Json::object();
    for (const auto& pp : in.c("PRINCIPALS").asArray()) {
        std::int64_t cnt = 0;
        for (const Json* r : primaryRows) cnt += (*r)["principal"].asString() == pp.asString();
        per[pp.asString()] = Json(cnt);
    }
    prim["per_principal"] = per;
    out.result = Json::object();
    out.result["outcome"] = Json(outcome);
    out.result["primary"] = prim;
    out.result["secondaries"] = secondaries;
    out.result["secondary"] = secondary;
    out.result["coverage"] = coverage;
    if (!defects.empty()) {
        std::string r;
        for (const auto& d : defects) r += (r.empty() ? "" : "; ") + d;
        out.result["reason"] = Json(r);
    } else if (outcome == "null") {
        out.result["reason"] = Json("rate " + m6::fixed(est, 3) + " below " + p0s + " but not distinguished from it (one-sided p " +
                                    pyFormatG(p, "%.4g") + ")");
    }
    if (!secondary["overlapping_refused"]["lock_leaks"].asArray().empty()) {
        Json notes = Json::array();
        notes.push(Json("lock leak: an overlapping proposal committed with locks on; file a bug (the entry's falsifier does not include "
                        "leaks)"));
        out.result["notes"] = notes;
    }
    return out;
}

}  // namespace

EntryDef e06Entry() {
    EntryDef e;
    e.id = "E06";
    e.summary = "edit contracts under several principals: false-refusal rate of adjacent locks-on proposals, CLI and MCP (MG-775)";
    Json songIds = Json::array();
    for (int n = 1; n <= 24; ++n) {
        char b[16];
        std::snprintf(b, sizeof b, "main-%02d", n);
        songIds.push(Json(b));
    }
    auto size = [](const char* cond, const char* locks, int per, std::initializer_list<const char*> kinds, const char* expected) {
        Json row = Json::array();
        row.push(Json(cond));
        row.push(Json(locks));
        row.push(Json(per));
        row.push(strs(kinds));
        row.push(Json(expected));
        return row;
    };
    Json sizes = Json::array();
    sizes.push(size("adjacent", "on", 150, {"before_velocity", "after_velocity", "before_touch", "after_pitch"}, "commit"));
    sizes.push(size("adjacent", "off", 150, {"before_velocity", "after_velocity", "before_touch", "after_pitch"}, "commit"));
    sizes.push(size("disjoint", "on", 150, {"far_velocity"}, "commit"));
    sizes.push(size("overlapping", "on", 30, {"locked_velocity"}, "refuse"));
    sizes.push(size("rt_c07_2", "off", 15, {"old_chord_pitch"}, "commit"));
    Json dev = Json::array();
    for (const auto& d : deviationNotes()) dev.push(Json(d));
    e.constants = {
        {"SONGS", Json("tests/fixtures/r6/main/songs"), false},
        {"SONG_IDS", songIds, false},
        {"SEED", Json(20261203), false},
        {"P0", Json(0.10), false},
        {"CASES", Json(kCasesFile), false},
        {"PRINCIPALS", strs({"cli", "mcp"}), false},
        {"SIZES", sizes, false},
        {"LOCK_SCOPE", strs({"ws.service.locked", "ws.service.lock_override_required", "ws.service.out_of_scope", "ws.service.scope",
                             "ws.merge.locked", "ws.merge.conflicts", "ws.merge.out_of_scope", "ws.merge.scope"}),
         false},
        {"STALE", strs({"ws.service.stale"}), false},
        {"LOCK_REASONS", strs({"locked"}), false},
        {"HARMONY_ROLES", strs({"piano", "keys", "chords", "pad", "pads", "strings", "organ", "guitar", "harmony", "comping"}), false},
        {"LEAD_ROLES", strs({"lead", "melody"}), false},
        {"LOCK_BARS", Json(2), false},
        {"FAR_BARS", Json(2), false},
        {"NEEDED", strs({"info", "snapshot", "lock add", "lock remove", "edit apply"}), false},
        {"RAW_TABLE_NOT_REPRESENTABLE", Json(kRawNotRepresentable), false},
        {"DEVIATIONS", dev, false},
        // test mode only: the cases to run (null = every frozen case); never an edit of SIZES or cases.json (FR-011)
        {"CASE_IDS", Json(), true},
    };
    e.methods = {"exact_binomial", "wilson_ci"};
    e.deviations = deviationNotes();
    e.analyze = analyze;
    e.steps = {{"cases", stepCases}, {"catalog", stepCatalog}, {"plan", stepPlan},
               {"lock", stepLock},   {"propose", stepPropose}, {"row", stepRow}};
    return e;
}

}  // namespace mgevidence::entries
