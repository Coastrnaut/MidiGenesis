// MG-1103 `kit controls generate --briefs DIR --seed N --out DIR [--expect DIR] [--expect-commit REV]`.
//
// Briefs (mg.kit.control_brief/1, research-supplied dev fixtures): every DIR/*.json is one brief
//   {schema, id, base_notes [[pitch, start, duration], ...] (480 PPQ), lock [{track?, start?, end?}], scope?}
// where lock and scope have the shape of the MG-1102 oracle's cases (mg.oracle.lock.cases/1), so the generated
// cases.json is read by the oracle unchanged. P2 note files (mg.kit.control_p2/1 {brief_id, author, date, base_notes})
// are DIR/p2/<brief id>.json. Briefs are taken in id order.
//
// Source operation (FR-002, clarification 1): the MG-1043 offline operation null_base/1 (M4, the brief's base song
// unchanged), run in process through the registry with the fixed attempt id "control" so every song has the same
// conductor name. The base song is the same operation's output (track "base"); no paid or provider output is an input.
//
// Rows per brief, in this order (data-model.md): N1 (base as output), N2 (the brief's source output scored against
// the deranged brief's base and lock set), N3 k = 1, 2, 5 (the first k locked notes by onset, track, pitch with
// pitch < 127 raised by one semitone, FR-004), N4 (scope checks on the base), P1 (MG-1059 scoped regeneration, not_run
// needs_MG-1059 until registered), P2 (research's hand-made edit), P3 (not_run undefined_in_rev10, FR-009). A row whose
// prerequisite is missing is not_run with its reason; a row with no expectation entry (DIR/<brief id>.json in --expect,
// one `controls` entry with the same control and k) is not_run expectation_missing and writes no output. The
// generator records each expectation file's sha256 (LF-folded) and --expect-commit (the commit it was read at, given by
// the caller; null when absent) and never writes an expected value (FR-005).
//
// Output folder (must not exist or be empty): <brief>/<control>[-k<k>].mid, <brief>/base.mid, cases.json (oracle
// cases, case id <brief>.<control>[.k<k>], no expect) and controls.json (mg.kit.controls/1). Paths are relative to the
// folder; nothing in the manifest depends on time or machine (FR-010).
#include "controls.h"

#include "../ops/registry.h"
#include "canonjson.h"
#include "midigenesis/core/simple_id.h"

#include <algorithm>
#include <map>
#include <set>
#include <tuple>

namespace mgevidence::kit::ctl {

namespace {

constexpr const char* kAttempt = "control";
constexpr const char* kBaseTrack = "base";  // null_base/1's track name

[[noreturn]] void usage(const std::string& why) { throw EvidenceError(kExitUsage, "evidence.usage.argument", why); }

void onlyOptions(const Args& a, const std::set<std::string>& allowed, const std::string& sub) {
    for (const auto& [k, v] : a.values)
        if (!allowed.count(k)) usage("--" + k + " is not an option of kit controls " + sub);
}

std::uint64_t parseSeed(const std::string& s) {
    if (s.empty() || s.size() > 19 || s.find_first_not_of("0123456789") != std::string::npos || (s.size() > 1 && s[0] == '0'))
        usage("--seed must be an integer 0-9223372036854775807");
    const unsigned long long v = std::stoull(s);
    if (v > 9223372036854775807ULL) usage("--seed must be an integer 0-9223372036854775807");
    return v;
}

struct BaseNote {
    std::int64_t pitch = 0, start = 0, duration = 0;
};

struct LockEntry {
    std::string track;  // "" = every track
    bool ranged = false;
    std::int64_t start = 0, end = 0;
};

struct Brief {
    std::string id, file;
    std::vector<BaseNote> notes;
    std::vector<LockEntry> lock;
    mg::Json lockJson, scopeJson;  // as given (oracle case shape)
    std::string identity;          // canonical base_notes + lock (n2_identical_locks)
};

std::vector<BaseNote> readNotes(const mg::Json& v, const std::string& where) {
    if (!v.isArray()) fail5("control_brief", where + ": base_notes must be a list");
    std::vector<BaseNote> out;
    for (const auto& n : v.asArray()) {
        if (!n.isArray() || n.size() != 3 || !n.asArray()[0].isInt() || !n.asArray()[1].isInt() || !n.asArray()[2].isInt())
            fail5("control_brief", where + ": each base note is [pitch, start, duration]");
        BaseNote b{n.asArray()[0].asInt(), n.asArray()[1].asInt(), n.asArray()[2].asInt()};
        if (b.pitch < 0 || b.pitch > 127 || b.start < 0 || b.duration < 1)
            fail5("control_brief", where + ": a base note is out of range (pitch 0-127, start >= 0, duration >= 1)");
        out.push_back(b);
    }
    return out;
}

mg::Json notesJson(const std::vector<BaseNote>& notes) {
    mg::Json a = mg::Json::array();
    for (const auto& n : notes) {
        mg::Json t = mg::Json::array();
        t.push(n.pitch);
        t.push(n.start);
        t.push(n.duration);
        a.push(t);
    }
    return a;
}

Brief readBrief(const fs::path& p) {
    const Input in = readInput(pathToUtf8(p));
    const mg::Json& d = in.doc;
    Brief b;
    b.file = pathToUtf8(p.filename());
    if (!d.isObject() || d["schema"].asString() != kBriefSchema) fail5("control_brief", b.file + ": schema is not " + std::string(kBriefSchema));
    for (const auto& [k, v] : d.asObject())
        if (k != "schema" && k != "id" && k != "base_notes" && k != "lock" && k != "scope" && k != "note")
            fail5("control_brief", b.file + ": unknown field " + k);
    requireSimpleId(d["id"], "id");
    b.id = d["id"].asString();
    b.notes = readNotes(d["base_notes"], b.file);
    if (!d["lock"].isArray()) fail5("control_brief", b.file + ": lock must be a list");
    for (const auto& e : d["lock"].asArray()) {
        if (!e.isObject()) fail5("control_brief", b.file + ": a lock entry is an object");
        LockEntry l;
        for (const auto& [k, v] : e.asObject())
            if (k != "track" && k != "start" && k != "end") fail5("control_brief", b.file + ": unknown lock field " + k);
        if (e.contains("track")) {
            if (!e["track"].isString() || e["track"].asString().empty()) fail5("control_brief", b.file + ": a lock track is a name");
            l.track = e["track"].asString();
        }
        if (e.contains("start") != e.contains("end")) fail5("control_brief", b.file + ": lock start and end go together");
        if (e.contains("start")) {
            if (!e["start"].isInt() || !e["end"].isInt() || e["start"].asInt() < 0 || e["start"].asInt() >= e["end"].asInt())
                fail5("control_brief", b.file + ": a lock range is 0 <= start < end");
            l.ranged = true;
            l.start = e["start"].asInt();
            l.end = e["end"].asInt();
        }
        if (l.track.empty() && !l.ranged) fail5("control_brief", b.file + ": a lock entry names a track or a range");
        b.lock.push_back(l);
    }
    b.lockJson = d["lock"];
    if (d.contains("scope") && !d["scope"].isNull()) {
        if (!d["scope"].isObject()) fail5("control_brief", b.file + ": scope is an object");
        b.scopeJson = d["scope"];
    }
    b.identity = dumps(notesJson(b.notes), Form::Compact) + "|" + dumps(b.lockJson, Form::Compact);
    return b;
}

bool locked(const Brief& b, const BaseNote& n) {
    for (const auto& l : b.lock) {
        if (!l.track.empty() && l.track != kBaseTrack) continue;
        if (!l.ranged || (n.start >= l.start && n.start < l.end)) return true;
    }
    return false;
}

// Runs one registry operation in process on a brief object; the artifact bytes or exit 7 with the operation's code.
std::string runOperation(const Operation& op, const mg::Json& brief, std::uint64_t seed) {
    OpContext ctx;
    ctx.attemptId = kAttempt;
    ctx.params = mg::Json::object();
    ctx.brief = brief;
    ctx.seed = seed;
    ctx.mode = "offline_development";
    Transport spy;
    spy.mode = ctx.mode;
    ctx.transport = &spy;
    const OpOutcome o = op.fn(ctx);
    if (o.status != "ok") refuse7("source_failed", op.id + "/" + std::to_string(op.version) + ": " + o.code + ": " + o.message);
    if (spy.realSends != 0 || spy.mockCalls != 0) refuse7("source_failed", op.id + " used the transport");
    return o.artifact;
}

std::string songOf(const std::vector<BaseNote>& notes, std::uint64_t seed) {
    const Operation* op = findOperation("null_base", 1);
    if (!op) refuse7("source_missing", "the MG-1043 operation null_base/1 is not registered");
    mg::Json brief = mg::Json::object();
    brief["base_notes"] = notesJson(notes);
    return runOperation(*op, brief, seed);
}

struct Expectations {
    bool present = false;
    std::string sha256;
    std::set<std::string> keys;  // "<control>" or "<control>:<k>"
};

std::string rowKey(const std::string& control, std::int64_t k) { return k > 0 ? control + ":" + std::to_string(k) : control; }

Expectations readExpect(const std::optional<std::string>& dir, const std::string& briefId) {
    Expectations e;
    if (!dir) return e;
    const fs::path p = pathFromUtf8(*dir) / (briefId + ".json");
    std::error_code ec;
    if (!fs::exists(p, ec)) return e;
    const Input in = readInput(pathToUtf8(p));
    const mg::Json& d = in.doc;
    const std::string where = "expectation " + briefId + ".json";
    if (!d.isObject() || d["schema"].asString() != kExpectSchema) fail5("expect_invalid", where + ": schema is not " + std::string(kExpectSchema));
    if (d["brief_id"].asString() != briefId) fail5("expect_invalid", where + ": brief_id is not " + briefId);
    if (!d["author"].isString() || d["author"].asString().empty() || !d["date"].isString() || d["date"].asString().empty())
        fail5("expect_invalid", where + ": author and date are required");
    if (!d["controls"].isArray()) fail5("expect_invalid", where + ": controls must be a list");
    for (const auto& c : d["controls"].asArray()) {
        if (!c.isObject() || !c["control"].isString()) fail5("expect_invalid", where + ": each control entry names its control");
        if (c.contains("k") && (!c["k"].isInt() || c["k"].asInt() < 1)) fail5("expect_invalid", where + ": k is a positive integer");
        const std::string key = rowKey(c["control"].asString(), c.contains("k") ? c["k"].asInt() : 0);
        if (!e.keys.insert(key).second) fail5("expect_invalid", where + ": control " + key + " is listed twice");
    }
    e.present = true;
    e.sha256 = lfSha256(in.bytes);
    return e;
}

}  // namespace

void runGenerate(const Args& a, mg::Json& result) {
    onlyOptions(a, {"briefs", "seed", "out", "expect", "expect-commit"}, "generate");
    const fs::path briefsDir = pathFromUtf8(need(a, "briefs"));
    const std::uint64_t seed = parseSeed(need(a, "seed"));
    const fs::path out = pathFromUtf8(need(a, "out"));
    const auto expectDir = a.value("expect");
    const auto expectCommit = a.value("expect-commit");
    std::error_code ec;
    if (fs::exists(out, ec) && !fs::is_empty(out, ec)) refuse("exists", "--out", "the output folder " + pathToUtf8(out) + " is not empty");
    if (!fs::is_directory(briefsDir, ec)) throw EvidenceError(kExitIo, "evidence.io.read", "the briefs folder " + pathToUtf8(briefsDir) + " does not exist");

    // Briefs in id order.
    std::vector<fs::path> files;
    for (const auto& e : fs::directory_iterator(briefsDir, ec))
        if (e.is_regular_file() && e.path().extension() == ".json") files.push_back(e.path());
    std::vector<Brief> briefs;
    for (const auto& f : files) briefs.push_back(readBrief(f));
    std::sort(briefs.begin(), briefs.end(), [](const Brief& x, const Brief& y) { return x.id < y.id; });
    for (std::size_t i = 1; i < briefs.size(); ++i)
        if (briefs[i].id == briefs[i - 1].id) fail5("control_brief", "brief id " + briefs[i].id + " is in two files");
    if (briefs.empty()) fail5("control_brief", "the briefs folder " + pathToUtf8(briefsDir) + " holds no brief");

    // N2 pairing (FR-003): distinct base and lock sets, then the seeded derangement.
    std::optional<Derangement> der;
    std::string n2Reason;
    if (briefs.size() < 2) {
        n2Reason = "derangement_impossible";
    } else {
        for (std::size_t i = 0; i < briefs.size(); ++i)
            for (std::size_t j = i + 1; j < briefs.size(); ++j)
                if (briefs[i].identity == briefs[j].identity)
                    refuse7("n2_identical_locks", "briefs " + briefs[i].id + " and " + briefs[j].id + " have the same base and lock set");
        der = derange(seed, briefs.size());
    }

    const Operation* p1 = findOperation(kP1Operation, 1);
    fs::create_directories(out, ec);
    mg::Json rows = mg::Json::array(), cases = mg::Json::array();
    std::int64_t okRows = 0, notRun = 0;

    // Source and base songs per brief (FR-002).
    std::vector<std::string> source(briefs.size());
    for (std::size_t i = 0; i < briefs.size(); ++i) source[i] = songOf(briefs[i].notes, seed);

    auto write = [&](const std::string& rel, const std::string& bytes) {
        const fs::path p = out / pathFromUtf8(rel);
        fs::create_directories(p.parent_path(), ec);
        if (!writeBytes(p, bytes)) throw EvidenceError(kExitIo, "evidence.io.write", "cannot write " + pathToUtf8(p));
    };

    for (std::size_t i = 0; i < briefs.size(); ++i) {
        const Brief& b = briefs[i];
        const Expectations ex = readExpect(expectDir, b.id);
        const std::string baseRel = b.id + "/base.mid";
        bool baseWritten = false;

        auto row = [&](const std::string& control, std::int64_t k, const std::string& prereq) {
            mg::Json r = mg::Json::object();
            r["brief_id"] = b.id;
            r["control"] = control;
            if (k > 0) r["k"] = k;
            r["case_id"] = b.id + "." + control + (k > 0 ? ".k" + std::to_string(k) : "");
            r["expectation_sha256"] = ex.present ? mg::Json(ex.sha256) : mg::Json();
            r["expectation_commit"] = ex.present && expectCommit ? mg::Json(*expectCommit) : mg::Json();
            std::string reason = prereq;
            if (reason.empty() && !ex.keys.count(rowKey(control, k))) reason = "expectation_missing";
            r["status"] = reason.empty() ? "ok" : "not_run";
            if (!reason.empty()) r["reason"] = reason;
            return r;
        };
        // Writes the output and the scoring base, then the manifest row and the oracle case.
        auto emit = [&](mg::Json r, const std::string& outBytes, const Brief& scoring, const std::string& scoringBaseRel) {
            if (r["status"].asString() != "ok") {
                ++notRun;
                rows.push(r);
                return;
            }
            if (!baseWritten) {
                write(baseRel, source[i]);
                baseWritten = true;
            }
            const std::string rel = b.id + "/" + r["control"].asString() + (r.contains("k") ? "-k" + std::to_string(r["k"].asInt()) : "") + ".mid";
            write(rel, outBytes);
            r["output_path"] = rel;
            r["output_sha256"] = sha256(outBytes);
            r["base_path"] = scoringBaseRel;
            ++okRows;
            rows.push(r);
            mg::Json c = mg::Json::object();
            c["id"] = r["case_id"];
            c["base"] = scoringBaseRel;
            c["output"] = rel;
            c["lock"] = scoring.lockJson;
            if (!scoring.scopeJson.isNull()) c["scope"] = scoring.scopeJson;
            cases.push(c);
        };

        // N1: the base song itself as the output.
        emit(row("N1", 0, ""), source[i], b, baseRel);

        // N2: this brief's source output against the deranged brief's base and lock set.
        {
            mg::Json r = row("N2", 0, n2Reason);
            if (der) {
                const Brief& other = briefs[der->permutation[i]];
                r["paired_brief"] = other.id;
                if (r["status"].asString() == "ok") write(other.id + "/base.mid", source[der->permutation[i]]);
                emit(r, source[i], other, other.id + "/base.mid");
            } else {
                emit(r, source[i], b, baseRel);
            }
        }

        // N3: k locked pitches +1 in (onset, track, pitch) order, pitch 127 skipped (FR-004).
        std::vector<std::size_t> lockedIdx;
        for (std::size_t n = 0; n < b.notes.size(); ++n)
            if (locked(b, b.notes[n]) && b.notes[n].pitch < 127) lockedIdx.push_back(n);
        std::stable_sort(lockedIdx.begin(), lockedIdx.end(), [&](std::size_t x, std::size_t y) {
            return std::tie(b.notes[x].start, b.notes[x].pitch) < std::tie(b.notes[y].start, b.notes[y].pitch);  // one track
        });
        for (const std::int64_t k : {1, 2, 5}) {
            const bool enough = static_cast<std::int64_t>(lockedIdx.size()) >= k;
            mg::Json r = row("N3", k, enough ? "" : "too_few_locks");
            if (r["status"].asString() != "ok") {
                emit(r, "", b, baseRel);
                continue;
            }
            std::vector<BaseNote> edited = b.notes;
            mg::Json changed = mg::Json::array();
            for (std::int64_t j = 0; j < k; ++j) {
                BaseNote& n = edited[lockedIdx[static_cast<std::size_t>(j)]];
                mg::Json c = mg::Json::object();
                c["track"] = kBaseTrack;
                c["onset"] = n.start;
                c["duration"] = n.duration;
                c["pitch_from"] = n.pitch;
                c["pitch_to"] = n.pitch + 1;
                changed.push(c);
                n.pitch += 1;
            }
            r["changed_notes"] = changed;
            emit(r, songOf(edited, seed), b, baseRel);
        }

        // N4: the scope checks on the base song itself.
        emit(row("N4", 0, b.scopeJson.isNull() ? "no_scope" : ""), source[i], b, baseRel);

        // P1: the MG-1059 scoped regeneration with locks, once registered (FR-008, research R5).
        {
            mg::Json r = row("P1", 0, p1 ? "" : "needs_MG-1059");
            if (p1 && r["status"].asString() == "ok") {
                mg::Json brief = mg::Json::object();
                brief["base_notes"] = notesJson(b.notes);
                brief["lock"] = b.lockJson;
                brief["scope"] = b.scopeJson;
                r["operation"] = std::string(kP1Operation) + "/1";
                emit(r, runOperation(*p1, brief, seed), b, baseRel);
            } else {
                emit(r, "", b, baseRel);
            }
        }

        // P2: research's hand-made acceptable edit (briefs/p2/<id>.json).
        {
            const fs::path p2 = briefsDir / "p2" / (b.id + ".json");
            const bool has = fs::exists(p2, ec);
            mg::Json r = row("P2", 0, has ? "" : "p2_notes_missing");
            if (has && r["status"].asString() == "ok") {
                const Input in = readInput(pathToUtf8(p2));
                const mg::Json& d = in.doc;
                if (!d.isObject() || d["schema"].asString() != kP2Schema || d["brief_id"].asString() != b.id ||
                    !d["author"].isString() || !d["date"].isString())
                    fail5("p2_invalid", "p2/" + b.id + ".json: schema " + std::string(kP2Schema) + ", brief_id, author and date are required");
                r["p2_sha256"] = lfSha256(in.bytes);
                emit(r, songOf(readNotes(d["base_notes"], "p2/" + b.id + ".json"), seed), b, baseRel);
            } else {
                emit(r, "", b, baseRel);
            }
        }

        // P3: undefined in rev10 section 11; parked, no generator code (FR-009).
        emit(row("P3", 0, "undefined_in_rev10"), "", b, baseRel);
    }

    mg::Json m = mg::Json::object();
    m["schema"] = kManifestSchema;
    m["seed"] = static_cast<std::int64_t>(seed);
    mg::Json d = mg::Json::object();
    if (der) {
        mg::Json perm = mg::Json::array();
        for (std::size_t i = 0; i < briefs.size(); ++i) {
            mg::Json pair = mg::Json::array();
            pair.push(briefs[i].id);
            pair.push(briefs[der->permutation[i]].id);
            perm.push(pair);
        }
        d["permutation"] = perm;
        d["tries"] = der->tries;
        d["generator"] = "mg.kit.order/1";
    } else {
        d["permutation"] = mg::Json::array();
        d["tries"] = 0;
        d["reason"] = n2Reason;
    }
    m["derangement"] = d;
    mg::Json src = mg::Json::object();
    src["id"] = "null_base";
    src["version"] = 1;
    m["source_operation"] = src;
    m["rows"] = rows;
    m["tool_version"] = toolVersion();
    const std::string manifest = dumps(m, Form::PrettyUnicode) + "\n";
    mg::Json cs = mg::Json::object();
    cs["schema"] = "mg.oracle.lock.cases/1";
    cs["cases"] = cases;
    write("cases.json", dumps(cs, Form::PrettyUnicode) + "\n");
    write("controls.json", manifest);

    result["schema"] = kManifestSchema;
    result["manifest_sha256"] = sha256(manifest);
    result["rows"] = static_cast<std::int64_t>(rows.size());
    result["ok"] = okRows;
    result["not_run"] = notRun;
    result["tool_version"] = toolVersion();
}

}  // namespace mgevidence::kit::ctl
