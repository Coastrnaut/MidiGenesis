// MG-3715: the v4 per-title pass check (one CHART = graded mean x gate). See include/midigenesis/analysis/v4_target.h
// and specs/3715-mg-3715-v4-fault-target. Rules, term scores, song loading, note matching, the gate and the reports; the
// located fault families live in v4_target_faults.cpp.
#include "midigenesis/analysis/v4_target.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <initializer_list>
#include <iterator>
#include <tuple>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/analysis/registry_report.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/midi/song_open.h"
#include "midigenesis/mgl/chart_check.h"
#include "midigenesis/mgl/occurrence_lock.h"
#include "midigenesis/theory/opened_song.h"

namespace mg::analysis::target {

namespace {

Result<Rules> invalid(const std::string& why) { return Result<Rules>::fail("target.rules.invalid", why); }

// The first key of `o` outside `keys` ("" when none).
std::string strayKey(const Json& o, std::initializer_list<const char*> keys) {
    for (const auto& [k, v] : o.asObject()) {
        bool known = false;
        for (const char* allowed : keys) known = known || k == allowed;
        if (!known) return k;
    }
    return {};
}

bool number(const Json& j, double& out) {
    if (!j.isNumber()) return false;
    out = j.asDouble();
    return std::isfinite(out);
}

bool text(const Json& j, std::string& out) {
    if (!j.isString() || j.asString().empty()) return false;
    out = j.asString();
    return true;
}

bool side(const Json& j, bool& upper) {
    if (!j.isString()) return false;
    if (j.asString() == "lower") upper = false;
    else if (j.asString() == "upper") upper = true;
    else return false;
    return true;
}

// The allowed parameter keys of each family (all numbers, number lists, string lists or booleans).
const std::map<std::string, std::vector<std::string>>& familyKeys() {
    static const std::map<std::string, std::vector<std::string>> m = {
        {"clash", {"classes", "pc_distances", "max_semitones", "min_sixteenths", "dominant_exempt"}},
        {"wrong_chord", {"classes", "beats", "min_sixteenths", "onset_tolerance_sixteenths", "approach_eighths", "modal_b3_exempt"}},
        {"clutter", {"classes", "min_lanes", "min_beats"}},
        {"stab", {"max_sixteenths"}},
        {"range", {}},
        {"parse", {}}};
    return m;
}

Json num(double d) { return Json(d); }

}  // namespace

const std::vector<std::string>& chartFamilies() {
    static const std::vector<std::string> v = {"hook_development", "form_contrast", "arrangement_texture",
                                               "voice_leading_harmony", "groove_lock", "energy_arc"};
    return v;
}

const std::vector<std::string>& familyNames() {
    static const std::vector<std::string> v = {"clash", "hook_return", "wrong_chord", "clutter", "stab", "range", "parse"};
    return v;
}

const std::vector<std::string>& gateReasons() {
    static const std::vector<std::string> v = {"range",       "parse", "hook",        "gate_term",  "note_count",   "register",
                                               "chord_track", "lanes", "onset_shift", "fault_rise", "velocity_only"};
    return v;
}

Result<Rules> parseRules(const std::string& textIn) {
    auto parsed = Json::parse(textIn);
    if (!parsed || !parsed.value().isObject()) return invalid("not a JSON object");
    const Json& j = parsed.value();
    if (auto k = strayKey(j, {"schema", "id", "version", "genre", "aliases", "provenance", "definition_sha256", "threshold", "terms",
                              "gate", "lanes", "programs", "fault_families"});
        !k.empty())
        return invalid("unknown key " + k);
    if (j["schema"].asString() != kRulesSchema) return invalid(std::string("schema must be ") + kRulesSchema);
    Rules r;
    if (!text(j["id"], r.id) || !text(j["version"], r.version) || !text(j["genre"], r.genre))
        return invalid("id, version and genre must be non-empty strings");
    if (j.contains("provenance") && !j["provenance"].isString()) return invalid("provenance must be a string");
    r.provenance = j["provenance"].asString();
    if (j.contains("definition_sha256") && j["definition_sha256"].asString() != kDefinitionSha256 &&
        j["definition_sha256"].asString() != kDefinitionSha256Amendment1 && j["definition_sha256"].asString() != kDefinitionSha256Base)
        return invalid(std::string("definition_sha256 must name the frozen CHART definition ") + kDefinitionSha256);
    if (j.contains("aliases")) {
        if (!j["aliases"].isObject()) return invalid("aliases must map genre names to this file's genre");
        for (const auto& [name, to] : j["aliases"].asObject()) {
            if (name.empty() || !to.isString() || to.asString() != r.genre) return invalid("alias " + name + " must map to genre " + r.genre);
            r.aliases[name] = to.asString();
        }
    }
    if (!number(j["threshold"], r.threshold) || r.threshold < 0 || r.threshold > 1) return invalid("threshold must be in [0, 1]");
    if (!j["terms"].isArray() || j["terms"].size() < 1 || j["terms"].size() > 64) return invalid("terms must list 1 to 64 terms");
    std::set<std::string> seen;
    bool graded = false;
    for (const auto& t : j["terms"].asArray()) {
        Term x;
        if (!t.isObject() || !strayKey(t, {"metric", "side", "family", "role", "p5", "p25", "p75", "p95", "stands_for"}).empty())
            return invalid("a term has an unknown key");
        if (!text(t["metric"], x.metric) || !side(t["side"], x.upper)) return invalid("a term needs metric and side lower|upper");
        if (x.metric.find("velocity") != std::string::npos || x.metric.find("loudness") != std::string::npos)
            return invalid("term " + x.metric + ": no velocity or loudness term (decision 242)");
        if (!text(t["family"], x.family) || std::find(chartFamilies().begin(), chartFamilies().end(), x.family) == chartFamilies().end())
            return invalid("term " + x.metric + ": family must be one of the six CHART families");
        const std::string role = t["role"].asString();
        if (role != "graded" && role != "gate" && role != "removed") return invalid("term " + x.metric + ": role must be graded, gate or removed");
        if (role == "removed") {  // amendment 3: kept in the file and the report, never scored or gated
            for (const char* k : {"p5", "p25", "p75", "p95"})
                if (t.contains(k) && !t[k].isNumber()) return invalid("term " + x.metric + ": percentiles must be numbers");
            if (t.contains("stands_for")) return invalid("removed term " + x.metric + " takes no stands_for");
            if (!seen.insert(x.metric).second) return invalid("metric repeats: " + x.metric);
            r.removed.push_back(x.metric);
            continue;
        }
        x.gate = role == "gate";
        if (!number(t["p5"], x.p5) || !number(t["p95"], x.p95) || x.p5 > x.p95) return invalid("term " + x.metric + " needs numbers p5 <= p95");
        if (!x.gate) {
            if (!number(t["p25"], x.p25) || !number(t["p75"], x.p75)) return invalid("graded term " + x.metric + " needs p25 and p75");
            if (!(x.p5 <= x.p25 && x.p25 <= x.p75 && x.p75 <= x.p95)) return invalid("term " + x.metric + ": percentiles out of order");
            if (x.upper ? !(x.p25 < x.p95) : !(x.p5 < x.p75)) return invalid("term " + x.metric + ": the scored span is empty");
            graded = true;
        } else if (t.contains("p25") || t.contains("p75")) {
            return invalid("gate term " + x.metric + " takes only p5 and p95");
        }
        if (t.contains("stands_for")) {
            if (!t["stands_for"].isArray()) return invalid("term " + x.metric + ": stands_for must list metric ids");
            for (const auto& m : t["stands_for"].asArray()) {
                if (!m.isString() || m.asString().empty()) return invalid("term " + x.metric + ": stands_for must list metric ids");
                x.standsFor.push_back(m.asString());
            }
        }
        if (!seen.insert(x.metric).second) return invalid("metric repeats: " + x.metric);
        r.terms.push_back(x);
    }
    for (const auto& t : r.terms)
        for (const auto& m : t.standsFor)
            if (!seen.insert(m).second) return invalid("clustered metric " + m + " is also a term or in another cluster");
    if (!graded) return invalid("at least one term must be graded");
    if (j.contains("gate")) {
        const Json& g = j["gate"];
        if (!g.isObject()) return invalid("gate must be an object");
        if (auto k = strayKey(g, {"register_semitones", "note_count_share", "note_count_slack", "note_count_floor", "onset_tolerance_quarters"}); !k.empty())
            return invalid("gate: unknown key " + k);
        auto read = [&](const char* key, double& out, double max) {
            if (!g.contains(key)) return true;
            return number(g[key], out) && out >= 0 && out <= max;
        };
        double slack = r.gate.noteCountSlack, floor = r.gate.noteCountFloor;
        if (!read("register_semitones", r.gate.registerSemitones, 127) || !read("note_count_share", r.gate.noteCountShare, 1) ||
            !read("note_count_slack", slack, 1e6) || !read("note_count_floor", floor, 1e6) ||
            !read("onset_tolerance_quarters", r.gate.onsetToleranceQuarters, 64))
            return invalid("gate values must be numbers >= 0 (shares <= 1)");
        if (floor != static_cast<double>(static_cast<int>(floor))) return invalid("gate note_count_floor must be a whole number >= 0");
        r.gate.noteCountSlack = static_cast<int>(slack);
        r.gate.noteCountFloor = static_cast<int>(floor);
    }
    if (j.contains("lanes")) {
        if (!j["lanes"].isArray()) return invalid("lanes must be a list");
        for (const auto& l : j["lanes"].asArray()) {
            LaneRule x;
            double program = -1;
            if (!l.isObject() || !strayKey(l, {"name", "class", "role", "program"}).empty() || !text(l["name"], x.name) || !text(l["class"], x.cls))
                return invalid("each lane entry needs name and class (role and program optional)");
            if (l.contains("role")) {
                if (!text(l["role"], x.role) || !roleFromName(x.role)) return invalid("lane " + x.name + ": unknown role");
            }
            if (l.contains("program") && (!number(l["program"], program) || program < 0 || program > 127)) return invalid("lane " + x.name + ": program 0..127");
            x.program = static_cast<int>(program);
            r.lanes.push_back(x);
        }
    }
    if (j.contains("programs")) {
        if (!j["programs"].isArray()) return invalid("programs must be a list");
        for (const auto& p : j["programs"].asArray()) {
            ProgramRule x;
            double from = 0, to = 0;
            if (!p.isObject() || !strayKey(p, {"from", "to", "class"}).empty() || !number(p["from"], from) || !number(p["to"], to) ||
                !text(p["class"], x.cls) || from < 0 || to > 127 || from > to)
                return invalid("each program entry needs from <= to in 0..127 and class");
            x.from = static_cast<int>(from);
            x.to = static_cast<int>(to);
            r.programs.push_back(x);
        }
    }
    if (j.contains("fault_families")) {
        if (!j["fault_families"].isObject()) return invalid("fault_families must be an object");
        for (const auto& [name, params] : j["fault_families"].asObject()) {
            const auto it = familyKeys().find(name);
            if (it == familyKeys().end()) return invalid("unknown fault family " + name);
            if (!params.isObject()) return invalid("fault family " + name + " must be an object");
            for (const auto& [k, v] : params.asObject()) {
                if (std::find(it->second.begin(), it->second.end(), k) == it->second.end()) return invalid("fault family " + name + ": unknown key " + k);
                const bool ok = v.isNumber() || v.isBool() || (v.isArray() && std::all_of(v.asArray().begin(), v.asArray().end(), [](const Json& e) {
                                                                   return e.isNumber() || e.isString();
                                                               }));
                if (!ok) return invalid("fault family " + name + ": " + k + " must be a number, a boolean or a list");
            }
            r.faultFamilies[name] = params;
        }
    }
    r.sha256 = sha256Hex(textIn);
    return r;
}

Result<std::string> resolveGenre(const Rules& r, const std::string& name) {
    if (name == r.genre) return r.genre;
    const auto it = r.aliases.find(name);
    if (it != r.aliases.end()) return it->second;
    return Result<std::string>::fail("target.rules.genre_mismatch", "the rules file is for genre " + r.genre + ", not " + name);
}

double termScore(const Term& t, double v) {
    if (t.upper) {
        if (v >= t.p95) return 0.0;
        if (v <= t.p25) return 1.0;
        return (t.p95 - v) / (t.p95 - t.p25);
    }
    if (v <= t.p5) return 0.0;
    if (v >= t.p75) return 1.0;
    return (v - t.p5) / (t.p75 - t.p5);
}

double gradedScore(const Term& t, double v) {
    const double s = termScore(t, v);
    return s < 0.5 ? 0.0 : s;
}

// ---------------- loading ----------------

namespace {

Result<Composition> openForMetrics(const std::vector<std::uint8_t>& smf, const char* code) {
    auto opened = midi::openSong(smf);
    if (!opened) return Result<Composition>::fail(code, opened.error().code + ": " + opened.error().message);
    midi::OpenedSong song = std::move(opened).take();
    theory::completeOpenedSong(song.song, song.report.tracksWithoutProgram);  // as `analyze` reads a MIDI file
    return std::move(song.song);
}

}  // namespace

Result<SongInput> loadChartInput(const std::string& bytes, chart::Dialect dialect) {
    auto compiled = chart::compileChart(bytes, dialect);
    if (!compiled) return Result<SongInput>::fail("target.input.not_built", compiled.error().code + ": " + compiled.error().message);
    const auto& out = compiled.value();
    if (!out.doc.fatal.empty()) return Result<SongInput>::fail("target.input.not_built", out.doc.fatal);
    auto song = openForMetrics(out.smf, "target.input.not_built");
    if (!song) return song.error();
    SongInput in;
    in.kind = "chart";
    in.sha256 = sha256Hex(bytes);
    in.song = std::move(song).take();
    const Composition structure = chart::toComposition(out.song, out.doc);
    for (const auto& s : structure.sections) in.sections.push_back({s.label, s.startBar, s.bars});
    in.chords = structure.chords;
    for (std::size_t si = 0; si < out.doc.sections.size(); ++si)
        for (const auto& c : out.doc.sections[si].chords) {
            std::string line = c.line >= 1 && static_cast<std::size_t>(c.line) <= out.doc.lines.size() ? out.doc.lines[c.line - 1] : c.symbol;
            if (!line.empty() && line.back() == '\r') line.pop_back();
            in.chordTrack.push_back(std::to_string(si + 1) + ":" + line);
        }
    for (const auto& d : chart::checkChart(bytes, dialect).findings)
        if (d.severity == chart::Severity::Error) in.parseErrors.push_back(d.code + "@" + std::to_string(d.span.line));
    in.warnings = chart::filledRowWarnings(out.doc);
    if (auto pos = chart::positionNotes(out.smf)) in.positions = pos.value().first, in.ppq = pos.value().second;
    in.chartText = bytes;
    in.dialect = dialect;
    return in;
}

Result<SongInput> loadMidiInput(const std::string& bytes) {
    auto song = openForMetrics(std::vector<std::uint8_t>(bytes.begin(), bytes.end()), "target.input.unreadable");
    if (!song) return song.error();
    SongInput in;
    in.kind = "midi";
    in.sha256 = sha256Hex(bytes);
    in.song = std::move(song).take();
    for (const auto& s : in.song.sections) in.sections.push_back({s.label, s.startBar, s.bars});
    if (in.sections.empty())  // amendment 3: consecutive 8-bar blocks from bar 1, the last one possibly shorter
        for (int b = 0, n = std::max(1, in.song.totalBars()); b < n; b += 8)
            in.sections.push_back({"bars " + std::to_string(b + 1) + "-" + std::to_string(std::min(n, b + 8)), b, std::min(8, n - b)});
    in.chords = in.song.chords;
    for (const auto& c : in.chords)
        in.chordTrack.push_back(std::to_string(c.start) + ":" + std::to_string(c.duration) + ":" + c.symbol);
    if (auto pos = chart::positionNotes(std::vector<std::uint8_t>(bytes.begin(), bytes.end())))
        in.positions = pos.value().first, in.ppq = pos.value().second;
    return in;
}

std::map<std::string, TermValue> metricValues(const Composition& song) {
    std::map<std::string, TermValue> m;
    for (const auto& r : registryReport(song).values) m[r.id] = {r.value, r.unknown};
    for (const auto& r : computeMetricsLegacyV1(song)) m[r.id] = {r.value, r.unknown};  // as `analyze --all` prints
    return m;
}

// ---------------- plan and lock-check record ----------------

Result<Plan> parsePlan(const std::string& textIn) {
    auto bad = [](const std::string& why) { return Result<Plan>::fail("target.plan.invalid", why); };
    auto parsed = Json::parse(textIn);
    if (!parsed || !parsed.value().isObject()) return bad("not a JSON object");
    const Json& j = parsed.value();
    if (auto k = strayKey(j, {"schema", "stab_lanes", "modal_sections", "hook"}); !k.empty()) return bad("unknown key " + k);
    if (j["schema"].asString() != kPlanSchema) return bad(std::string("schema must be ") + kPlanSchema);
    Plan p;
    if (j.contains("stab_lanes")) {
        if (!j["stab_lanes"].isArray()) return bad("stab_lanes must be a list of lane names");
        for (const auto& s : j["stab_lanes"].asArray()) {
            if (!s.isString()) return bad("stab_lanes must be a list of lane names");
            p.stabLanes.insert(s.asString());
        }
    }
    if (j.contains("modal_sections")) {
        if (!j["modal_sections"].isArray()) return bad("modal_sections must be a list");
        for (const auto& s : j["modal_sections"].asArray()) {
            if (!(s.isString() || (s.isInt() && s.asInt() >= 1))) return bad("modal_sections holds section numbers from 1 or names");
            p.modalSections.push_back(s);
        }
    }
    if (j.contains("hook")) {  // MG-3718
        const Json& h = j["hook"];
        if (!h.isObject() || !h["lead"].isString() || h["lead"].asString().empty() || !h["ids"].isArray() || h["ids"].asArray().empty())
            return bad("hook must be {\"lead\": LANE, \"ids\": [logical ids]}");
        if (auto k = strayKey(h, {"lead", "ids"}); !k.empty()) return bad("unknown hook key " + k);
        p.hookLead = h["lead"].asString();
        for (const auto& id : h["ids"].asArray()) {
            if (!id.isString() || id.asString().empty()) return bad("hook ids must be logical id strings");
            p.hookIds.push_back(id.asString());
        }
    }
    return p;
}

namespace {

// v1's own occurrence sidecar exactly as `midi-export V1 --occurrences` writes it (default credit "MG Chart", no
// lineage): its file sha256, and its notes by position with their logical ids.
struct OwnSidecar {
    std::string sha256;
    std::vector<chart::PositionNote> notes;
    std::map<std::string, std::string> logicalToMidi;
};

Result<OwnSidecar> ownSidecar(const SongInput& v1) {
    using R = Result<OwnSidecar>;
    if (v1.kind != "chart" || v1.chartText.empty()) return R::fail("target.hook.invalid", "a hook definition needs a chart v1 (its occurrence sidecar)");
    chart::ExpandOptions options;
    options.credit = "MG Chart";
    auto compiled = chart::compileChart(v1.chartText, v1.dialect, options);
    if (!compiled) return R::fail("target.hook.invalid", compiled.error().message);
    auto side = chart::occurrenceSidecar(compiled.value(), v1.chartText, v1.dialect);
    if (!side) return R::fail("target.hook.invalid", side.error().code + ": " + side.error().message);
    auto pos = chart::positionNotes(compiled.value().smf);
    if (!pos) return R::fail("target.hook.invalid", pos.error().message);
    OwnSidecar o;
    o.sha256 = sha256Hex(side.value().dump() + "\n");
    o.notes = pos.value().first;
    for (const auto& r : side.value()["rows"].asArray())
        if (r["logical_id"].isString()) o.logicalToMidi[r["logical_id"].asString()] = r["midi_id"].asString();
    return o;
}

Result<std::vector<chart::PositionNote>> hookNotesOf(const OwnSidecar& own, const std::string& lead, const std::vector<std::string>& ids) {
    using R = Result<std::vector<chart::PositionNote>>;
    std::map<std::string, const chart::PositionNote*> byMidi;
    for (const auto& n : own.notes) byMidi[n.midiId] = &n;
    std::vector<chart::PositionNote> out;
    std::set<std::string> seen;
    for (const auto& id : ids) {
        if (!seen.insert(id).second) return R::fail("target.hook.invalid", "hook id " + id + " is named twice");
        const auto m = own.logicalToMidi.find(id);
        if (m == own.logicalToMidi.end() || !byMidi.count(m->second)) return R::fail("target.hook.invalid", "hook id " + id + " is not a note of v1");
        const auto& n = *byMidi.at(m->second);
        if (!lead.empty() && n.lane != lead) return R::fail("target.hook.invalid", "hook id " + id + " is in lane '" + n.lane + "', not the lead '" + lead + "'");
        out.push_back(n);
    }
    return out;
}

}  // namespace

Result<std::vector<chart::PositionNote>> hookFromIds(const SongInput& v1, const std::string& lead, const std::vector<std::string>& ids) {
    auto own = ownSidecar(v1);
    if (!own) return own.error();
    return hookNotesOf(own.value(), lead, ids);
}

Result<std::vector<chart::PositionNote>> hookFromLock(const SongInput& v1, const Json& lock) {
    using R = Result<std::vector<chart::PositionNote>>;
    if (!lock.isObject() || lock["schema"].asString() != chart::kOccurrenceLockSchema || !lock["hooks"].isArray() || lock["hooks"].asArray().empty())
        return R::fail("target.hook.invalid", std::string("not an ") + chart::kOccurrenceLockSchema + " lock");
    auto own = ownSidecar(v1);
    if (!own) return own.error();
    if (lock["sidecar_sha256"].asString() != own.value().sha256)
        return R::fail("target.hook.invalid", "the hook lock is not over v1's own occurrence sidecar (sidecar_sha256)");
    std::vector<std::string> ids;
    for (const auto& h : lock["hooks"].asArray()) {
        if (!h["logical_id"].isString()) return R::fail("target.hook.invalid", "a lock hook has no logical_id");
        ids.push_back(h["logical_id"].asString());
    }
    return hookNotesOf(own.value(), "", ids);  // the lock already holds each hook to its lane
}

Status checkLockRecord(const Json& record) {
    if (!record.isObject() || record["schema"].asString() != kLockCheckSchema || !record["changed"].isArray())
        return Status::fail("target.hook.invalid", std::string("not an ") + kLockCheckSchema + " record");
    for (const auto& c : record["changed"].asArray())
        if (!c.isObject() || !c["lane"].isString() || !(c["section"].isInt() || c["section"].isString()))
            return Status::fail("target.hook.invalid", "each changed entry needs lane and section");
    return okStatus();
}

// ---------------- the gate ----------------

namespace {

struct GateRow {
    std::string reason, status;  // pass | fail | not_measured
    Json detail;
    // MG-3725 (research §25): gate terms that could not be measured, named ({"metric", "v1"}); emitted as the row's
    // "not_measured" key only when set.
    Json unmeasured = Json();
    std::string failAs;         // the reason a failing row adds (default: its own reason)
    bool allUnmeasured = false; // every gate term unknown in the parent: written as gate_terms_all_unmeasured: true
};

bool drumTrack(const Track& t) { return t.channel == kPercussionChannel || t.role == TrackRole::Drums || t.role == TrackRole::Percussion; }

int barOf(const Composition& c, Tick t) { return c.timeMap.tickToBar(std::max<Tick>(0, t)).bar; }

Json optValue(bool unknown, double v) { return unknown ? Json() : num(v); }

// How far a gate term's value lies past its band on the bad side: P5 - v for a lower side, v - P95 for an upper side,
// 0 inside (amendment 3 measures "further out" by this distance).
double beyondBand(const Term& t, double v) { return t.upper ? std::max(0.0, v - t.p95) : std::max(0.0, t.p5 - v); }

// GRADED and the gate terms of one song: {families, terms, graded}; the gate terms outside their band go to `outside`.
Json gradedJson(const SongInput& s, const Rules& r, double& graded, std::vector<std::string>& outside, bool& gateTerms) {
    const auto values = metricValues(s.song);
    Json terms = Json::array();
    std::map<std::string, std::pair<double, int>> fam;  // family -> (sum, known graded terms)
    std::map<std::string, int> listed;                  // family -> graded terms listed
    gateTerms = false;
    for (const auto& t : r.terms) {
        const auto it = values.find(t.metric);
        const bool unknown = it == values.end() || it->second.unknown;
        const double v = unknown ? 0.0 : it->second.value;
        Json row = Json(JsonObject{{"metric", Json(t.metric)}, {"family", Json(t.family)}, {"side", Json(t.upper ? "upper" : "lower")},
                                   {"role", Json(t.gate ? "gate" : "graded")}, {"value", optValue(unknown, v)}, {"unknown", Json(unknown)}});
        if (!t.standsFor.empty()) {
            Json members = Json::array();
            for (const auto& m : t.standsFor) members.push(Json(m));
            row["stands_for"] = members;
        }
        if (t.gate) {
            gateTerms = true;
            const bool off = !unknown && beyondBand(t, v) > 0;
            if (off) outside.push_back(t.metric);
            row["outside"] = Json(off);
            row["beyond"] = unknown ? Json() : num(beyondBand(t, v));
        } else {
            ++listed[t.family];
            const double raw = unknown ? 0.0 : termScore(t, v), score = unknown ? 0.0 : gradedScore(t, v);
            if (!unknown) fam[t.family].first += score, ++fam[t.family].second;
            row["raw_score"] = unknown ? Json() : num(raw);
            row["score"] = unknown ? Json() : num(score);
            row["gap"] = unknown ? Json() : num(1.0 - score);
        }
        terms.push(row);
    }
    Json families = Json::array();
    double sum = 0;
    int counted = 0;
    for (const auto& name : chartFamilies()) {
        const int n = listed.count(name) ? listed.at(name) : 0;
        const auto it = fam.find(name);
        const bool scored = it != fam.end() && it->second.second > 0;
        const double score = scored ? it->second.first / it->second.second : 0.0;
        if (scored) sum += score, ++counted;
        families.push(Json(JsonObject{{"family", Json(name)}, {"graded_terms", Json(n)},
                                      {"known_terms", Json(scored ? it->second.second : 0)},
                                      {"status", Json(n == 0 ? "dropped" : scored ? "scored" : "unknown")},
                                      {"score", scored ? num(score) : Json()}}));
    }
    graded = counted == 0 ? 0.0 : sum / counted;
    Json removed = Json::array();
    for (const auto& m : r.removed) removed.push(Json(m));
    return Json(JsonObject{{"families", families}, {"terms", terms}, {"graded", num(graded)}, {"families_scored", Json(counted)},
                           {"removed_terms", removed}});
}

Json faultsJson(const Faults& f) {
    Json counts = Json::object();
    for (const auto& name : familyNames()) {
        const auto it = f.counts.find(name);
        counts[name] = it == f.counts.end() || !it->second ? Json() : Json(*it->second);
    }
    Json list = Json::array();
    for (const auto& x : f.list) {
        Json lanes = Json::array();
        for (const auto& l : x.lanes) lanes.push(Json(l));
        list.push(Json(JsonObject{{"family", Json(x.family)}, {"bar", Json(x.bar + 1)}, {"lanes", lanes}, {"detail", Json(x.detail)}}));
    }
    return Json(JsonObject{{"counts", counts}, {"list", list}});
}

std::optional<int> countOf(const Faults& f, const std::string& family) {
    const auto it = f.counts.find(family);
    return it == f.counts.end() ? std::nullopt : it->second;
}

// The song-level reasons: range and parse (hook is added by the check, which has the record). Gate terms outside their
// band are only reported for one song (amendment 3); the parent-relative gate_term row comes from parentRows.
void songRows(const Faults& f, const std::vector<std::string>& outside, bool gateTerms, std::map<std::string, GateRow>& rows) {
    for (const char* fam : {"range", "parse"}) {
        if (rows.count(fam)) continue;  // MG-3721: a v4 check's range row is parent-relative (parentRows)
        const auto n = countOf(f, fam);
        rows[fam] = n ? GateRow{fam, *n > 0 ? "fail" : "pass", Json(*n)} : GateRow{fam, "not_measured", Json()};
    }
    Json off = Json::array();
    for (const auto& m : outside) off.push(Json(m));
    if (!rows.count("gate_term"))
        rows["gate_term"] = gateTerms ? GateRow{"gate_term", outside.empty() ? "pass" : "reported", off} : GateRow{"gate_term", "not_measured", Json()};
}

struct Pn {
    Tick on;
    int pitch;
    Tick dur;
    int vel;
    auto key() const { return std::tie(on, pitch, dur, vel); }
    bool operator<(const Pn& o) const { return key() < o.key(); }
    bool operator==(const Pn& o) const { return key() == o.key(); }
};

std::map<std::string, std::vector<Pn>> notesByLane(const Composition& c) {
    std::map<std::string, std::vector<Pn>> m;
    for (const auto& t : c.tracks) {
        auto& v = m[t.name];
        for (const auto& n : t.notes) v.push_back({n.start, n.pitch, n.duration, n.velocity});
    }
    for (auto& [k, v] : m) std::stable_sort(v.begin(), v.end());  // equal keys are equal notes
    return m;
}

struct Diff {
    std::vector<Json> shifts;
    bool changed = false;       // any note differs
    bool velocityOnly = false;  // every difference is a velocity change
};

// Note matching per lane: exact, then by onset within the tolerance (unchanged onset, any pitch), then the left-over
// notes: a same-pitch pair within a bar is a shift; the rest are added or removed notes (note_count's business).
Diff noteDiff(const SongInput& v1, const SongInput& v4, const Rules& r) {
    Diff d;
    const auto a = notesByLane(v1.song), b = notesByLane(v4.song);
    const Tick tol = static_cast<Tick>(std::llround(r.gate.onsetToleranceQuarters * v1.song.timeMap.ppq()));
    std::set<std::string> lanes;
    for (const auto& [k, v] : a) lanes.insert(k);
    for (const auto& [k, v] : b) lanes.insert(k);
    bool timingSame = true;
    for (const auto& lane : lanes) {
        std::vector<Pn> x = a.count(lane) ? a.at(lane) : std::vector<Pn>{}, y = b.count(lane) ? b.at(lane) : std::vector<Pn>{};
        if (x != y) d.changed = true;
        auto noVel = [](std::vector<Pn> v) {
            for (auto& n : v) n.vel = 0;
            std::stable_sort(v.begin(), v.end());
            return v;
        };
        if (noVel(x) != noVel(y)) timingSame = false;
        std::vector<Pn> rx, ry;  // left over after the exact match
        std::set_difference(x.begin(), x.end(), y.begin(), y.end(), std::back_inserter(rx));
        std::set_difference(y.begin(), y.end(), x.begin(), x.end(), std::back_inserter(ry));
        // MG-3716: pair the left-over notes by lane and onset (within the tolerance), whatever their pitch, duration or
        // velocity: a re-pitched note at an unchanged onset (or one the humanizer nudged by a few ticks after an edit
        // elsewhere) keeps its onset. First pass same pitch, second pass any pitch; the nearer onset, then the nearer
        // pitch, wins.
        std::vector<bool> usedY(ry.size(), false), keptX(rx.size(), true);
        for (const bool samePitch : {true, false})
            for (std::size_t i = 0; i < rx.size(); ++i) {
                if (!keptX[i]) continue;
                std::size_t best = ry.size();
                auto rank = [&](std::size_t k) { return std::make_tuple(std::llabs(ry[k].on - rx[i].on), std::abs(ry[k].pitch - rx[i].pitch), k); };
                for (std::size_t k = 0; k < ry.size(); ++k) {
                    if (usedY[k] || std::llabs(ry[k].on - rx[i].on) > tol || (samePitch && ry[k].pitch != rx[i].pitch)) continue;
                    if (best == ry.size() || rank(k) < rank(best)) best = k;
                }
                if (best < ry.size()) usedY[best] = true, keptX[i] = false;
            }
        std::vector<Pn> lx, ly;
        for (std::size_t i = 0; i < rx.size(); ++i)
            if (keptX[i]) lx.push_back(rx[i]);
        for (std::size_t k = 0; k < ry.size(); ++k)
            if (!usedY[k]) ly.push_back(ry[k]);
        // Shifts: a left-over v1 note and the nearest left-over v4 note of the same pitch within one bar.
        std::vector<bool> usedShift(ly.size(), false);
        for (const auto& n : lx) {
            const Tick window = v1.song.timeMap.ticksPerBar(barOf(v1.song, n.on));
            std::size_t best = ly.size();
            Tick bestGap = window + 1;
            for (std::size_t k = 0; k < ly.size(); ++k) {
                if (usedShift[k] || ly[k].pitch != n.pitch) continue;
                const Tick gap = std::llabs(ly[k].on - n.on);
                if (gap < bestGap) best = k, bestGap = gap;
            }
            if (best == ly.size() || bestGap <= tol) continue;
            usedShift[best] = true;
            d.shifts.push_back(Json(JsonObject{{"lane", Json(lane)}, {"bar", Json(barOf(v1.song, n.on) + 1)}, {"pitch", Json(n.pitch)},
                                               {"from", Json(static_cast<std::int64_t>(n.on))}, {"to", Json(static_cast<std::int64_t>(ly[best].on))}}));
        }
    }
    d.velocityOnly = d.changed && timingSame;
    return d;
}

int lowerMedian(std::vector<int> v) {
    std::stable_sort(v.begin(), v.end());
    return v[(v.size() - 1) / 2];
}

// The parent-relative reasons and hook, for a v4 against its v1 parent.
// The notes of a song by position: the exported SMF's, or for a song built in memory its tracks'.
std::vector<chart::PositionNote> positionsOf(const SongInput& s) {
    if (!s.positions.empty()) return s.positions;
    std::vector<chart::PositionNote> v;
    for (const auto& t : s.song.tracks)
        for (const auto& n : t.notes) v.push_back({t.name, n.start, n.duration, n.pitch, ""});
    return v;
}

// MG-3718: v1's hook notes against v4 by lane, onset and duration; every hook note must keep its position and pitch.
GateRow measuredHook(const SongInput& v1, const SongInput& v4, const std::vector<chart::PositionNote>& hook, const std::string& source) {
    std::set<std::string> lanes;
    for (const auto& n : hook) lanes.insert(n.lane);
    std::vector<chart::PositionNote> after;
    for (const auto& n : positionsOf(v4))
        if (lanes.count(n.lane)) after.push_back(n);
    const int ppq = v1.ppq > 0 ? v1.ppq : static_cast<int>(v1.song.timeMap.ppq());
    const auto m = chart::matchByPosition(hook, after, chart::positionTolerance(ppq));
    Json changed = Json::array();
    auto row = [&](const chart::PositionNote& n, const char* kind, const chart::PositionNote* to) {
        Json j = Json(JsonObject{{"lane", Json(n.lane)}, {"bar", Json(barOf(v1.song, n.onset) + 1)}, {"onset", Json(n.onset)},
                                 {"pitch", Json(n.pitch)}, {"kind", Json(kind)}});
        if (to) j["to_pitch"] = Json(to->pitch);
        changed.push(j);
    };
    for (const auto& [i, k] : m.pairs)
        if (hook[i].pitch != after[k].pitch) row(hook[i], "changed", &after[k]);
    for (const auto i : m.beforeOnly) row(hook[i], "missing", nullptr);
    return {"hook", changed.size() == 0 ? "pass" : "fail",
            Json(JsonObject{{"source", Json(source)}, {"notes", Json(static_cast<std::int64_t>(hook.size()))}, {"changed", changed}})};
}

std::map<std::string, GateRow> parentRows(const SongInput& v1, const SongInput& v4, const Rules& r, const Faults& f1, const Faults& f4,
                                          const CheckInputs& in) {
    std::map<std::string, GateRow> rows;
    const std::optional<Json>& hook = in.hook;
    if (hook) {  // MG-3687: a refused check (stale chain or changed locked occurrence) breaks hook identity
        const auto n = countOf(f4, "hook_return").value_or(0);
        const std::string status = (*hook)["status"].asString();
        rows["hook"] = {"hook", status == "pass" && n == 0 ? "pass" : "fail",
                        Json(JsonObject{{"status", Json(status)}, {"code", (*hook)["code"]}, {"changed", Json(n)}})};
    } else if (in.hookNotes && !in.hookNotes->empty()) {
        rows["hook"] = measuredHook(v1, v4, *in.hookNotes, in.hookSource.empty() ? "notes" : in.hookSource);
    }  // else unmeasured: research 16a, MG-3725: the v4 side of a check refuses it as hook_not_measured
    {  // range (MG-3721, research §18.3): an edit may not add out-of-range notes in a lane or widen its largest margin
        const auto a = rangeByLane(v1, r), b = rangeByLane(v4, r);
        if (a && b) {
            Json off = Json::array();
            for (const auto& [lane, x4] : *b) {
                const auto it = a->find(lane);
                const LaneRange x1 = it == a->end() ? LaneRange{} : it->second;
                if (x4.notes <= x1.notes && x4.margin <= x1.margin) continue;
                off.push(Json(JsonObject{{"lane", Json(lane)}, {"v1_notes", Json(x1.notes)}, {"v4_notes", Json(x4.notes)},
                                         {"v1_margin", Json(x1.margin)}, {"v4_margin", Json(x4.margin)},
                                         {"kind", Json(x4.notes > x1.notes ? "added" : "widened")}}));
            }
            rows["range"] = {"range", off.size() == 0 ? "pass" : "fail", off};
        }
    }
    rows["chord_track"] = {"chord_track", v1.chordTrack == v4.chordTrack ? "pass" : "fail",
                           Json(JsonObject{{"v1", Json(static_cast<std::int64_t>(v1.chordTrack.size()))},
                                           {"v4", Json(static_cast<std::int64_t>(v4.chordTrack.size()))}})};
    {  // gate_term (amendment 3): inside the band in the parent stays inside; outside may not move further out.
        // MG-3725 (research §25): a term unknown in the parent and the edit is not applied (named under not_measured, no
        // refusal, the row passing as the single-song row does); known in the parent and unknown in the edit refuses (gate_term_not_measured); unknown in the parent
        // and known in the edit is applied to the edit's own band.
        bool applied = false;
        Json moved = Json::array(), skipped = Json::array(), lost = Json::array();
        const auto a1 = metricValues(v1.song), a4 = metricValues(v4.song);
        for (const auto& t : r.terms) {
            if (!t.gate) continue;
            const auto i1 = a1.find(t.metric), i4 = a4.find(t.metric);
            const bool k1 = i1 != a1.end() && !i1->second.unknown, k4 = i4 != a4.end() && !i4->second.unknown;
            if (!k4) {
                (k1 ? lost : skipped).push(Json(JsonObject{{"metric", Json(t.metric)}, {"v1", k1 ? num(i1->second.value) : Json()}}));
                continue;
            }
            applied = true;
            const double b1 = k1 ? beyondBand(t, i1->second.value) : 0.0, b4 = beyondBand(t, i4->second.value);
            if (b4 > b1)
                moved.push(Json(JsonObject{{"metric", Json(t.metric)}, {"v1", k1 ? num(i1->second.value) : Json()},
                                           {"v4", num(i4->second.value)}, {"v1_beyond", k1 ? num(b1) : Json()}, {"v4_beyond", num(b4)},
                                           {"kind", Json(!k1 ? "outside the band (not measured in the parent)"
                                                         : b1 == 0 ? "left the band" : "moved further out")}}));
        }
        Json named = Json::array();
        for (const auto* list : {&lost, &skipped})
            for (const auto& x : list->asArray()) named.push(x);
        GateRow row;
        if (moved.size() > 0) row = {"gate_term", "fail", moved};
        else if (lost.size() > 0) row = {"gate_term", "fail", Json("gate_term_not_measured"), Json(), "gate_term_not_measured"};  // check and editGates alike
        else if (applied || skipped.size() > 0) row = {"gate_term", "pass", moved};  // skipped terms are named, as on v1
        else row = {"gate_term", "not_measured", Json()};
        if (named.size() > 0) row.unmeasured = named;
        row.allUnmeasured = skipped.size() > 0 && !applied && lost.size() == 0 && moved.size() == 0;
        rows["gate_term"] = row;
    }
    {  // lanes
        auto ids = [](const Composition& c) {
            std::vector<std::string> v;
            for (const auto& t : c.tracks) v.push_back(t.name + "|" + std::to_string(t.program) + "|" + std::to_string(t.channel));
            return v;
        };
        auto sounding = [](const Composition& c) {
            std::set<std::string> s;
            for (const auto& t : c.tracks)
                if (!t.notes.empty()) s.insert(t.name);
            return s;
        };
        const auto s1 = sounding(v1.song), s4 = sounding(v4.song);
        Json changed = Json::array();
        for (const auto& n : s1)
            if (!s4.count(n)) changed.push(Json("silent: " + n));
        for (const auto& n : s4)
            if (!s1.count(n)) changed.push(Json("added: " + n));
        if (ids(v1.song) != ids(v4.song)) changed.push(Json("lane list (name, program, channel) differs"));
        rows["lanes"] = {"lanes", changed.size() == 0 ? "pass" : "fail", changed};
    }
    {  // register
        std::map<std::string, std::vector<int>> p1, p4;
        for (const auto& t : v1.song.tracks)
            if (!drumTrack(t))
                for (const auto& n : t.notes) p1[t.name].push_back(n.pitch);
        for (const auto& t : v4.song.tracks)
            if (!drumTrack(t))
                for (const auto& n : t.notes) p4[t.name].push_back(n.pitch);
        Json moved = Json::array();
        for (const auto& [lane, v] : p1) {
            if (v.empty() || !p4.count(lane) || p4[lane].empty()) continue;
            const int m1 = lowerMedian(v), m4 = lowerMedian(p4[lane]);
            if (std::abs(m4 - m1) > r.gate.registerSemitones) moved.push(Json(JsonObject{{"lane", Json(lane)}, {"v1", Json(m1)}, {"v4", Json(m4)}}));
        }
        rows["register"] = {"register", moved.size() == 0 ? "pass" : "fail", moved};
    }
    {  // note_count per lane and v1 section
        // MG-3716: both songs are counted against the parent's section map in the parent's ticks, so the child's own
        // structure cannot shift it; a note up to half the onset tolerance before a section start (an attack the
        // humanizer nudged across the bar line) counts in that section.
        const Tick half = static_cast<Tick>(std::llround(r.gate.onsetToleranceQuarters * v1.song.timeMap.ppq() / 2));
        std::vector<std::pair<Tick, Tick>> spans;  // [from, to) per parent section, shifted back by `half`
        for (const auto& sec : v1.sections)
            spans.push_back({v1.song.timeMap.barToTick(sec.firstBar) - half, v1.song.timeMap.barToTick(sec.firstBar + sec.bars) - half});
        auto counts = [&](const SongInput& s) {
            std::map<std::pair<std::string, std::size_t>, long long> m;
            for (const auto& t : s.song.tracks)
                for (const auto& n : t.notes)
                    for (std::size_t k = 0; k < spans.size(); ++k)
                        if (n.start >= spans[k].first && n.start < spans[k].second) {
                            ++m[{t.name, k}];
                            break;
                        }
            return m;
        };
        const auto c1 = counts(v1), c4 = counts(v4);
        std::set<std::pair<std::string, std::size_t>> keys;
        for (const auto& [k, v] : c1) keys.insert(k);
        for (const auto& [k, v] : c4) keys.insert(k);
        Json off = Json::array();
        for (const auto& k : keys) {
            const long long n1 = c1.count(k) ? c1.at(k) : 0, n4 = c4.count(k) ? c4.at(k) : 0;
            // MG-3716 amendment 001: max(15 percent, the floor in notes) per lane-section.
            const double allowed = std::max(r.gate.noteCountShare * static_cast<double>(n1) + r.gate.noteCountSlack,
                                            static_cast<double>(r.gate.noteCountFloor));
            if (static_cast<double>(std::llabs(n4 - n1)) > allowed)
                off.push(Json(JsonObject{{"lane", Json(k.first)}, {"section", Json(static_cast<std::int64_t>(k.second + 1))},
                                         {"v1", Json(static_cast<std::int64_t>(n1))}, {"v4", Json(static_cast<std::int64_t>(n4))}}));
        }
        rows["note_count"] = {"note_count", off.size() == 0 ? "pass" : "fail", off};
    }
    {  // onset_shift and velocity_only
        const Diff d = noteDiff(v1, v4, r);
        Json shifts = Json::array();
        for (const auto& s : d.shifts) shifts.push(s);
        rows["onset_shift"] = {"onset_shift", d.shifts.empty() ? "pass" : "fail", shifts};
        rows["velocity_only"] = {"velocity_only", d.velocityOnly ? "fail" : "pass", Json(d.velocityOnly)};
    }
    {  // fault_rise
        Json rose = Json::array();
        bool measured = false;
        for (const char* fam : {"clash", "wrong_chord", "clutter", "stab"}) {
            const auto n1 = countOf(f1, fam), n4 = countOf(f4, fam);
            if (!n1 || !n4) continue;
            measured = true;
            if (*n4 > *n1) rose.push(Json(JsonObject{{"family", Json(fam)}, {"v1", Json(*n1)}, {"v4", Json(*n4)}}));
        }
        rows["fault_rise"] = measured ? GateRow{"fault_rise", rose.size() == 0 ? "pass" : "fail", rose} : GateRow{"fault_rise", "not_measured", Json()};
    }
    return rows;
}

// MG-3725 (research P1, §16a): the gates a rules file may leave out. On the v4 side of a check such a gate reports
// not_configured; any other gate that cannot measure refuses with <gate>_not_measured.
std::set<std::string> unconfigured(const Rules& r) {
    std::set<std::string> out;
    for (const char* fam : {"range", "parse"})
        if (!r.has(fam)) out.insert(fam);
    if (std::none_of(r.terms.begin(), r.terms.end(), [](const Term& t) { return t.gate; })) out.insert("gate_term");
    if (!r.has("clash") && !r.has("wrong_chord") && !r.has("clutter") && !r.has("stab")) out.insert("fault_rise");
    return out;
}

Json gateJson(const std::map<std::string, GateRow>& rows, std::vector<std::string>& failed, const std::set<std::string>* refuse = nullptr) {
    Json out = Json::array();
    for (const auto& reason : gateReasons()) {
        const auto it = rows.find(reason);
        GateRow row = it == rows.end() ? GateRow{reason, "not_measured", Json()} : it->second;
        if (refuse && row.status == "not_measured") {
            if (refuse->count(reason)) row.status = "not_configured";
            else row.status = "fail", row.detail = Json(reason + "_not_measured");
            if (row.status == "fail") failed.push_back(reason + "_not_measured");
        } else if (row.status == "fail") {
            failed.push_back(row.failAs.empty() ? reason : row.failAs);
        }
        Json o = Json(JsonObject{{"reason", Json(reason)}, {"code", Json("chart.gate." + reason)}, {"status", Json(row.status)},
                                 {"detail", row.detail}});
        if (!row.unmeasured.isNull()) o["not_measured"] = row.unmeasured;
        if (row.allUnmeasured) o["gate_terms_all_unmeasured"] = Json(true);
        out.push(o);
    }
    return out;
}

Json songJson(const SongInput& s, const Rules& r, const Faults& f, const std::map<std::string, GateRow>& rows, double& chart,
              bool refuseUnmeasured = false, bool nameUnmeasured = false) {
    double graded = 0;
    std::vector<std::string> outside;
    bool gateTerms = false;
    Json out = gradedJson(s, r, graded, outside, gateTerms);
    std::map<std::string, GateRow> all = rows;
    songRows(f, outside, gateTerms, all);
    if (nameUnmeasured && !rows.count("gate_term")) {  // MG-3725 (research §25): a check's v1 side names its unknown gate terms
        Json named = Json::array();
        bool anyKnown = false;
        for (const auto& t : out["terms"].asArray())
            if (t["role"].asString() == "gate") {
                if (t["unknown"].asBool()) named.push(Json(JsonObject{{"metric", t["metric"]}, {"v1", Json()}}));
                else anyKnown = true;
            }
        if (named.size() > 0) all["gate_term"].unmeasured = named;
        all["gate_term"].allUnmeasured = named.size() > 0 && !anyKnown;
    }
    std::vector<std::string> failed;
    const std::set<std::string> loose = unconfigured(r);
    out["gate"] = gateJson(all, failed, refuseUnmeasured ? &loose : nullptr);
    Json reasons = Json::array();
    for (const auto& x : failed) reasons.push(Json(x));
    chart = failed.empty() ? graded : 0.0;
    out["gate_value"] = Json(failed.empty() ? 1 : 0);
    out["reasons"] = reasons;
    out["chart"] = num(chart);
    out["faults"] = faultsJson(f);
    return out;
}

// ---------------- MG-3717: per-section family scores and located low families ----------------

// The notes, controls and chords of one section, moved so the section starts at tick 0, with the tempo and metre in force
// at its first bar, one section spanning it and the song's key.
Composition sectionExcerpt(const Composition& c, const SectionSpan& sec) {
    Composition e;
    e.title = c.title;
    e.key = c.key;
    e.keyDeclared = c.keyDeclared;
    e.tempoDeclared = c.tempoDeclared;
    const Tick start = c.timeMap.barToTick(sec.firstBar), end = c.timeMap.barToTick(sec.firstBar + sec.bars);
    TimeMap tm(c.timeMap.ppq());
    tm.setTempoMicros(0, c.timeMap.microsAt(start));
    const MeterChange m = c.timeMap.meterAtBar(sec.firstBar);
    tm.setMeters({MeterChange{0, m.numerator, m.denominator}});
    e.timeMap = tm;
    Section one;
    one.label = sec.name;
    one.startBar = 0;
    one.bars = sec.bars;
    e.sections = {one};
    for (const auto& ch : c.chords) {
        if (ch.start >= end || ch.start + ch.duration <= start) continue;
        ChordEvent x = ch;
        const Tick from = std::max(ch.start, start), to = std::min(ch.start + ch.duration, end);
        x.start = from - start;
        x.duration = to - from;
        e.chords.push_back(x);
    }
    for (const auto& tr : c.tracks) {
        Track t = tr;
        t.notes.clear();
        t.controls.clear();
        for (const auto& n : tr.notes) {
            if (n.start < start || n.start >= end) continue;
            Note x = n;
            x.start = n.start - start;
            x.duration = std::max<Tick>(1, std::min(n.start + n.duration, end) - n.start);
            t.notes.push_back(x);
        }
        for (const auto& k : tr.controls) {
            if (k.tick >= end) continue;
            ControlEvent x = k;
            x.tick = std::max<Tick>(0, k.tick - start);  // a control before the section is its state at tick 0
            t.controls.push_back(x);
        }
        e.tracks.push_back(std::move(t));
    }
    return e;
}

// section_families: per section of `map`, the six families (score or null) with every graded term. A term's direction
// is descriptive (research 2026-12-19 condition 2): "low" for a lower-side term, "high" for an upper-side term.
Json sectionFamilies(const SongInput& s, const std::vector<SectionSpan>& map, const Rules& r) {
    Json out = Json::array();
    for (std::size_t i = 0; i < map.size(); ++i) {
        const auto values = metricValues(sectionExcerpt(s.song, map[i]));
        Json families = Json::array();
        for (const auto& name : chartFamilies()) {
            Json terms = Json::array();
            double sum = 0;
            int known = 0;
            for (const auto& t : r.terms) {
                if (t.gate || t.family != name) continue;
                const auto it = values.find(t.metric);
                const bool unknown = it == values.end() || it->second.unknown;
                const double score = unknown ? 0.0 : gradedScore(t, it->second.value);
                if (!unknown) sum += score, ++known;
                terms.push(Json(JsonObject{{"metric", Json(t.metric)}, {"score", unknown ? Json() : num(score)},
                                           {"direction", Json(t.upper ? "high" : "low")}}));
            }
            families.push(Json(JsonObject{{"family", Json(name)}, {"score", known ? num(sum / known) : Json()}, {"terms", terms}}));
        }
        out.push(Json(JsonObject{{"section", Json(static_cast<std::int64_t>(i + 1))}, {"name", Json(map[i].name)},
                                 {"first_bar", Json(map[i].firstBar + 1)}, {"bars", Json(map[i].bars)}, {"families", families}}));
    }
    return out;
}

// low_sections: for each scored family below the threshold, its lowest section (earliest on ties) and the terms there
// below 1, lowest first (rules order on ties); v1_score from `parent` (same map) when given.
Json lowSections(const Json& song, const Json& sections, const Rules& r, const Json* parent) {
    Json out = Json::array();
    for (std::size_t f = 0; f < chartFamilies().size(); ++f) {
        const Json& fam = song["families"].asArray()[f];
        if (fam["status"].asString() != "scored" || !(fam["score"].asDouble() < r.threshold)) continue;
        std::size_t best = sections.size();
        for (std::size_t i = 0; i < sections.size(); ++i) {
            const Json& sc = sections.asArray()[i]["families"].asArray()[f]["score"];
            if (sc.isNull()) continue;
            if (best == sections.size() || sc.asDouble() < sections.asArray()[best]["families"].asArray()[f]["score"].asDouble()) best = i;
        }
        if (best == sections.size()) continue;
        const Json& sec = sections.asArray()[best];
        const Json& here = sec["families"].asArray()[f];
        std::vector<std::pair<double, std::size_t>> shortTerms;
        for (std::size_t k = 0; k < here["terms"].size(); ++k) {
            const Json& t = here["terms"].asArray()[k];
            if (!t["score"].isNull() && t["score"].asDouble() < 1.0) shortTerms.push_back({t["score"].asDouble(), k});
        }
        std::sort(shortTerms.begin(), shortTerms.end());
        Json terms = Json::array();
        for (const auto& [score, k] : shortTerms) terms.push(here["terms"].asArray()[k]);
        Json row = Json(JsonObject{{"family", fam["family"]}, {"family_score", fam["score"]}, {"section", sec["section"]},
                                   {"name", sec["name"]}, {"first_bar", sec["first_bar"]}, {"bars", sec["bars"]},
                                   {"score", here["score"]}});
        if (parent) row["v1_score"] = parent->asArray()[best]["families"].asArray()[f]["score"];
        row["terms"] = terms;
        out.push(row);
    }
    return out;
}

Json rulesJson(const Rules& r, const CheckInputs& in) {
    return Json(JsonObject{{"id", Json(r.id)},          {"version", Json(r.version)},       {"genre", Json(r.genre)},
                           {"genre_source", Json(in.genreSource)}, {"sha256", Json(r.sha256)}, {"provenance", Json(r.provenance)},
                           {"definition_sha256", Json(kDefinitionSha256)}});
}

Json sha(const std::string& s) { return s.empty() ? Json() : Json(s); }

// MG-3724 round 2 (owner decision 309, research chart2 §22): the edit's graded part in a check. R1: the family set is
// the parent's scored families; one unscored in the edit counts 0, one scored only in the edit is left out. R2:
// hook_development and energy_arc are credited at min(edit, parent). The edit's own single-song value stays as
// graded_own; chart = gate_value x credited graded. `target score` and the parent's result are unchanged.
double creditFamilies(const Json& parent, Json& edit) {
    static const std::vector<std::string> capped = {"energy_arc", "hook_development"};
    auto scores = [](const Json& song) {
        std::map<std::string, double> m;
        for (const auto& f : song["families"].asArray())
            if (f["status"].asString() == "scored") m[f["family"].asString()] = f["score"].asDouble();
        return m;
    };
    const auto p = scores(parent), e = scores(edit);
    Json rows = Json::array(), leftOut = Json::array(), cappedJ = Json::array();
    for (const auto& c : capped) cappedJ.push(Json(c));
    double sum = 0;
    for (const auto& family : chartFamilies()) {  // the order gradedJson sums in, so a no-op check is bit-identical
        const auto pit = p.find(family);
        if (pit == p.end()) continue;
        const double pv = pit->second;
        const auto it = e.find(family);
        const bool cap = std::find(capped.begin(), capped.end(), family) != capped.end();
        const double own = it == e.end() ? 0.0 : it->second, credited = cap ? std::min(own, pv) : own;
        sum += credited;
        rows.push(Json(JsonObject{{"family", Json(family)}, {"own", it == e.end() ? Json() : num(it->second)}, {"parent", num(pv)},
                                  {"credited", num(credited)}, {"capped", Json(cap)}}));
    }
    for (const auto& [family, v] : e)
        if (!p.count(family)) leftOut.push(Json(family));
    // Research §25.5: when every credited value equals the parent's bit for bit (a no-op edit), the credited GRADED is
    // the parent's own value, so a no-op check never differs from the single-song CHART by summation rounding.
    bool same = e.size() == p.size();
    for (const auto& [family, v] : p) {
        const auto it = e.find(family);
        same = same && it != e.end() && it->second == v;
    }
    const double graded = same ? parent["graded"].asDouble() : p.empty() ? 0.0 : sum / static_cast<double>(p.size());
    edit["graded_own"] = edit["graded"];
    edit["credited"] = Json(JsonObject{{"rule", Json("parent_families_capped/1")}, {"capped", cappedJ}, {"families", rows},
                                       {"left_out", leftOut}, {"graded", num(graded)}});
    edit["graded"] = num(graded);
    const double chart = edit["gate_value"].asInt() == 1 ? graded : 0.0;
    edit["chart"] = num(chart);
    return chart;
}

}  // namespace

Json editGates(const SongInput& parent, const SongInput& child, const Rules& r, const CheckInputs& in) {
    const Faults f1 = locateFaults(parent, r, in.plan, nullptr);
    const Faults f4 = locateFaults(child, r, in.plan, in.hook ? &*in.hook : nullptr);
    std::vector<std::string> failed;
    Json out = Json::object();
    out["gate"] = gateJson(parentRows(parent, child, r, f1, f4, in), failed);
    Json reasons = Json::array();
    for (const auto& x : failed) reasons.push(Json(x));
    out["reasons"] = reasons;
    out["zero"] = Json(!failed.empty());
    return out;
}

Json checkTarget(const SongInput& v1, const SongInput& v4, const Rules& r, const CheckInputs& in) {
    const Faults f1 = locateFaults(v1, r, in.plan, nullptr);
    const Faults f4 = locateFaults(v4, r, in.plan, in.hook ? &*in.hook : nullptr);
    double c1 = 0, c4 = 0;
    Json s1 = songJson(v1, r, f1, {}, c1, false, true);
    Json s4 = songJson(v4, r, f4, parentRows(v1, v4, r, f1, f4, in), c4, true);
    c4 = creditFamilies(s1, s4);  // MG-3724 round 2: R1 and R2
    Json out = Json::object();
    out["schema"] = kCheckSchema;
    out["rules"] = rulesJson(r, in);
    out["threshold"] = num(r.threshold);
    // MG-3716 amendment 001: the note-count allowance this check used (floor 0 = the literal 15 percent band).
    out["note_count"] = Json(JsonObject{{"share", num(r.gate.noteCountShare)}, {"slack", Json(r.gate.noteCountSlack)},
                                        {"floor", Json(r.gate.noteCountFloor)}});
    out["inputs"] = Json(JsonObject{{"v1", Json(JsonObject{{"kind", Json(v1.kind)}, {"sha256", Json(v1.sha256)}})},
                                    {"v4", Json(JsonObject{{"kind", Json(v4.kind)}, {"sha256", Json(v4.sha256)}})},
                                    {"plan", sha(in.planSha256)}, {"hook_check", sha(in.hookSha256)}, {"hook_lock", sha(in.hookLockSha256)}});
    // MG-3717: both songs in the parent's section map.
    const Json sf1 = sectionFamilies(v1, v1.sections, r), sf4 = sectionFamilies(v4, v1.sections, r);
    s1["section_families"] = sf1;
    s1["low_sections"] = lowSections(s1, sf1, r, nullptr);
    s4["section_families"] = sf4;
    s4["low_sections"] = lowSections(s4, sf4, r, &sf1);
    out["v1"] = s1;
    out["v4"] = s4;
    out["verdict"] = c4 >= r.threshold ? "PASS" : "FAIL";
    return out;
}

Json scoreTarget(const SongInput& s, const Rules& r, const CheckInputs& in) {
    const Faults f = locateFaults(s, r, in.plan, nullptr);
    double c = 0;
    Json out = Json::object();
    out["schema"] = kScoreSchema;
    out["rules"] = rulesJson(r, in);
    out["threshold"] = num(r.threshold);
    out["input"] = Json(JsonObject{{"kind", Json(s.kind)}, {"sha256", Json(s.sha256)}, {"plan", sha(in.planSha256)}});
    Json song = songJson(s, r, f, {}, c);
    const Json sf = sectionFamilies(s, s.sections, r);  // MG-3717: the song's own map
    song["section_families"] = sf;
    song["low_sections"] = lowSections(song, sf, r, nullptr);
    out["song"] = song;
    out["verdict"] = c >= r.threshold ? "PASS" : "FAIL";
    return out;
}

}  // namespace mg::analysis::target
