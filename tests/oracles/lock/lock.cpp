// mg_oracle_lock scoring (MG-1102). Rules from S-6 (docs/lab/research-review-audit/s6-golden-cases.md at 41942816c):
// R-T1 tuple, R-T2/ruling 1 track id by name, ruling 2 locked_program_changed (second pass A1: the track's notes are
// left out of O), R-P1/R-P2 through MG-1037's tuple layer, R-P3/ruling 3 invalid or missing output, R-R1 onset-only
// regions, R-M1 multisets, R-E1 edit cost, R-L0/ruling 4 empty lock set. Integer arithmetic only.
#include "lock.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <map>
#include <numeric>
#include <set>
#include <sstream>
#include <tuple>
#include <vector>

#include "../fileformat/smf.h"
#include "../fileformat/tuples.h"

namespace lockor {

using oracle::JValue;

namespace {

// ---------------------------------------------------------------- JSON building and printing

JValue jInt(std::int64_t v) {
    JValue j;
    j.kind = JValue::Kind::Number;
    j.num = static_cast<double>(v);
    j.isInt = true;
    return j;
}
JValue jBool(bool v) {
    JValue j;
    j.kind = JValue::Kind::Bool;
    j.b = v;
    return j;
}
JValue jStr(const std::string& v) {
    JValue j;
    j.kind = JValue::Kind::String;
    j.str = v;
    return j;
}
JValue jNull() { return JValue(); }
JValue jArr() {
    JValue j;
    j.kind = JValue::Kind::Array;
    return j;
}
JValue jObj() {
    JValue j;
    j.kind = JValue::Kind::Object;
    return j;
}
void put(JValue& o, const std::string& k, JValue v) { o.obj.emplace_back(k, std::move(v)); }

std::string quote(const std::string& s) {
    std::string r = "\"";
    for (char c : s) {
        if (c == '"' || c == '\\') {
            r += '\\';
            r += c;
        } else if (static_cast<unsigned char>(c) < 0x20) {
            char buf[8];
            std::snprintf(buf, sizeof buf, "\\u%04x", static_cast<unsigned char>(c));
            r += buf;
        } else {
            r += c;
        }
    }
    return r + "\"";
}

std::string dump(const JValue& v, bool sortKeys) {
    switch (v.kind) {
    case JValue::Kind::Null: return "null";
    case JValue::Kind::Bool: return v.b ? "true" : "false";
    case JValue::Kind::Number: {
        if (!v.isInt) throw std::runtime_error("non-integer number in a lock oracle value");
        return std::to_string(static_cast<std::int64_t>(v.num));
    }
    case JValue::Kind::String: return quote(v.str);
    case JValue::Kind::Array: {
        std::string r = "[";
        for (std::size_t i = 0; i < v.arr.size(); ++i) r += (i ? "," : "") + dump(v.arr[i], sortKeys);
        return r + "]";
    }
    case JValue::Kind::Object: {
        std::vector<std::pair<std::string, const JValue*>> items;
        for (const auto& [k, x] : v.obj) items.emplace_back(k, &x);
        if (sortKeys) std::sort(items.begin(), items.end(), [](auto& a, auto& b) { return a.first < b.first; });
        std::string r = "{";
        for (std::size_t i = 0; i < items.size(); ++i)
            r += (i ? "," : "") + quote(items[i].first) + ":" + dump(*items[i].second, sortKeys);
        return r + "}";
    }
    }
    return "null";
}

// ---------------------------------------------------------------- case reading and validation

struct LockEntry {
    std::string track;  // empty: any track
    bool hasRange = false;
    std::int64_t start = 0, end = 0;
};
struct Check {
    std::string id, kind;
    std::int64_t value = 0, imin = 0, imax = 0;
    std::string dmin, dmax;  // notes_per_bar decimal bounds
};
struct Scope {
    std::string track;
    std::int64_t start = 0, end = 0;
    std::vector<Check> checks;
};
struct Case {
    std::string id;
    std::vector<LockEntry> lock;
    bool hasScope = false;
    Scope scope;
};

void allowOnly(const JValue& o, const std::set<std::string>& keys, const std::string& where) {
    if (o.kind != JValue::Kind::Object) throw CaseError(where + ": not an object");
    for (const auto& [k, x] : o.obj)
        if (!keys.count(k)) throw CaseError(where + ": unknown field " + k);
}
std::int64_t needTick(const JValue& o, const std::string& k, const std::string& where) {
    if (!o.has(k) || o[k].kind != JValue::Kind::Number || !o[k].isInt)
        throw CaseError(where + ": " + k + " missing or not an integer");
    const std::int64_t v = o[k].i();
    if (v < 0) throw CaseError(where + ": negative tick " + k);
    return v;
}
std::string needStr(const JValue& o, const std::string& k, const std::string& where) {
    if (!o.has(k) || o[k].kind != JValue::Kind::String || o[k].str.empty())
        throw CaseError(where + ": " + k + " missing or empty");
    return o[k].str;
}

const JValue& findCase(const JValue& doc, const std::string& id) {
    if (!doc.has("schema") || doc["schema"].str != "mg.oracle.lock.cases/1")
        throw CaseError("cases: schema is not mg.oracle.lock.cases/1");
    for (const JValue& c : doc["cases"].arr)
        if (c.has("id") && c["id"].str == id) return c;
    throw CaseError("cases: no case " + id);
}

Case readCase(const JValue& c) {
    Case r;
    r.id = c["id"].str;
    allowOnly(c, {"id", "group", "base", "output", "lock", "scope", "expect", "planted", "derivation"}, r.id);
    if (!c.has("lock") || c["lock"].kind != JValue::Kind::Array) throw CaseError(r.id + ": lock is not a list");
    for (std::size_t i = 0; i < c["lock"].arr.size(); ++i) {
        const JValue& e = c["lock"].arr[i];
        const std::string where = r.id + ".lock[" + std::to_string(i) + "]";
        allowOnly(e, {"track", "start", "end"}, where);
        LockEntry le;
        if (e.has("track")) le.track = needStr(e, "track", where);
        if (e.has("start") != e.has("end")) throw CaseError(where + ": start and end go together");
        if (e.has("start")) {
            le.hasRange = true;
            le.start = needTick(e, "start", where);
            le.end = needTick(e, "end", where);
            if (le.start >= le.end) throw CaseError(where + ": start >= end");
        }
        if (le.track.empty() && !le.hasRange) throw CaseError(where + ": neither track nor range");
        r.lock.push_back(le);
    }
    if (c.has("scope") && !c["scope"].isNull()) {
        const JValue& s = c["scope"];
        const std::string where = r.id + ".scope";
        allowOnly(s, {"track", "start", "end", "checks"}, where);
        r.hasScope = true;
        r.scope.track = needStr(s, "track", where);
        r.scope.start = needTick(s, "start", where);
        r.scope.end = needTick(s, "end", where);
        if (r.scope.start >= r.scope.end) throw CaseError(where + ": start >= end");
        for (const JValue& k : s["checks"].arr) {
            Check ch;
            ch.id = needStr(k, "id", where + ".checks");
            ch.kind = needStr(k, "kind", where + "." + ch.id);
            const std::string cw = where + "." + ch.id;
            if (ch.kind == "program" || ch.kind == "bar_count") {
                allowOnly(k, {"id", "kind", "value"}, cw);
                ch.value = needTick(k, "value", cw);
            } else if (ch.kind == "pitch_range") {
                allowOnly(k, {"id", "kind", "min", "max"}, cw);
                ch.imin = needTick(k, "min", cw);
                ch.imax = needTick(k, "max", cw);
            } else if (ch.kind == "notes_per_bar") {
                allowOnly(k, {"id", "kind", "min", "max"}, cw);
                ch.dmin = needStr(k, "min", cw);
                ch.dmax = needStr(k, "max", cw);
            } else if (ch.kind == "key") {
                allowOnly(k, {"id", "kind"}, cw);
            } else {
                throw CaseError(cw + ": unknown check kind " + ch.kind);
            }
            r.scope.checks.push_back(ch);
        }
    }
    return r;
}

// Decimal string "4.0" as num / 10^k, exactly.
std::pair<std::int64_t, std::int64_t> decimal(const std::string& s, const std::string& where) {
    std::int64_t num = 0, den = 1;
    bool dot = false, digit = false;
    for (char ch : s) {
        if (ch == '.' && !dot) {
            dot = true;
        } else if (ch >= '0' && ch <= '9') {
            num = num * 10 + (ch - '0');
            if (dot) den *= 10;
            digit = true;
        } else {
            throw CaseError(where + ": not a decimal: " + s);
        }
    }
    if (!digit) throw CaseError(where + ": not a decimal: " + s);
    return {num, den};
}

// ---------------------------------------------------------------- file reading

using Key = std::tuple<std::string, int, int, std::int64_t, std::int64_t, int>;  // track, program, pitch, onset, dur, vel

struct Song {
    std::vector<oracle::NoteTuple> tuples;
    std::vector<oracle::Flag> flags;
    std::vector<std::pair<std::int64_t, std::int64_t>> tempo;
    std::vector<std::tuple<std::int64_t, int, int>> meter;
    std::vector<std::string> names;  // first FF 03 text per chunk ("" when none)
    std::map<std::string, int> programByName;  // first program change per named track (-1 none)
};

std::string firstName(const std::vector<oracle::Event>& t) {
    for (const oracle::Event& e : t)
        if (e.kind == oracle::EvKind::Meta && e.type == 0x03) return e.data;
    return "";
}
int firstProgram(const std::vector<oracle::Event>& t) {
    for (const oracle::Event& e : t)
        if (e.kind == oracle::EvKind::Program) return e.value;
    return -1;
}

// Plant "lifo" (test only): pairs same channel and key last in, first out inside this oracle, so MG-1037's layer stays
// untouched. Ticks are scaled as R-P2; used only on the contract files, which all scale exactly.
std::vector<oracle::NoteTuple> lifoTuples(const oracle::SmfFile& f) {
    std::vector<oracle::NoteTuple> out;
    for (std::size_t i = 0; i < f.tracks.size(); ++i) {
        const auto& t = f.tracks[i];
        const std::string name = firstName(t);
        const int program = firstProgram(t);
        std::map<std::pair<int, int>, std::vector<std::pair<std::int64_t, int>>> open;
        for (const oracle::Event& e : t) {
            const bool on = e.kind == oracle::EvKind::NoteOn && e.vel > 0;
            const bool off = e.kind == oracle::EvKind::NoteOff || (e.kind == oracle::EvKind::NoteOn && e.vel == 0);
            if (on) {
                open[{e.ch, e.key}].push_back({e.tick, e.vel});
            } else if (off) {
                auto& st = open[{e.ch, e.key}];
                if (st.empty()) continue;
                const auto [onTick, vel] = st.back();
                st.pop_back();
                oracle::NoteTuple n;
                n.track = name;
                n.index = static_cast<int>(i);
                n.program = program;
                n.pitch = e.key;
                n.onset = onTick * 480 / f.division;
                n.duration = e.tick * 480 / f.division - n.onset;
                n.velocity = vel;
                out.push_back(n);
            }
        }
    }
    return out;
}

Song readSong(const oracle::SmfFile& f, bool lifo) {
    Song s;
    oracle::TupleReport r = oracle::readTuples(f);
    s.tuples = lifo ? lifoTuples(f) : r.tuples;
    s.flags = r.flags;
    s.tempo = r.tempo;
    s.meter = r.meter;
    for (const auto& t : f.tracks) {
        s.names.push_back(firstName(t));
        if (!s.names.back().empty() && !s.programByName.count(s.names.back()))
            s.programByName[s.names.back()] = firstProgram(t);
    }
    return s;
}

bool invalidating(const oracle::Flag& fl) { return fl.name == "ppq_not_integral" || fl.name == "track_id_ambiguous"; }

std::string trackKey(const oracle::NoteTuple& n, bool byIndex) {
    return byIndex ? "#" + std::to_string(n.index) : n.track;
}
Key keyOf(const oracle::NoteTuple& n, bool byIndex) {
    return {trackKey(n, byIndex), n.program, n.pitch, n.onset, n.duration, n.velocity};
}

bool inEntry(const oracle::NoteTuple& n, const LockEntry& e, const std::string& entryTrack, bool byIndex,
             bool overlap) {
    if (!e.track.empty() && trackKey(n, byIndex) != entryTrack) return false;
    if (!e.hasRange) return true;
    if (overlap) return n.onset < e.end && n.onset + n.duration > e.start;  // plant "overlap" (test only)
    return oracle::inRegion(n.onset, e.start, e.end);
}

JValue flagJson(const oracle::Flag& f, const Song& s) {
    JValue o = jObj();
    put(o, "name", jStr(f.name));
    put(o, "track", f.track >= 0 && f.track < static_cast<int>(s.names.size()) ? jStr(s.names[f.track]) : jNull());
    put(o, "index", jInt(f.track));
    put(o, "tick", jInt(f.tick));
    put(o, "division", jInt(f.division));
    put(o, "reason", f.reason.empty() ? jNull() : jStr(f.reason));
    return o;
}

JValue keyJson(const Key& k) {
    JValue a = jArr();
    a.arr.push_back(jStr(std::get<0>(k)));
    a.arr.push_back(jInt(std::get<1>(k)));
    a.arr.push_back(jInt(std::get<2>(k)));
    a.arr.push_back(jInt(std::get<3>(k)));
    a.arr.push_back(jInt(std::get<4>(k)));
    a.arr.push_back(jInt(std::get<5>(k)));
    return a;
}

}  // namespace

std::string canonical(const JValue& v) { return dump(v, true); }

std::string score(const ScoreArgs& a) {
    if (!a.plant.empty() && a.plant != "lifo" && a.plant != "overlap" && a.plant != "set" && a.plant != "reduce" &&
        a.plant != "index")
        throw CaseError("unknown plant " + a.plant);
    const bool lifo = a.plant == "lifo", overlap = a.plant == "overlap", asSet = a.plant == "set",
               reduce = a.plant == "reduce", byIndex = a.plant == "index";

    JValue doc;
    try {
        doc = oracle::readJsonFile(a.cases);
    } catch (const std::exception& e) {
        throw IoError(a.cases + ": " + e.what());
    }
    const Case c = readCase(findCase(doc, a.id));

    // Base: the reference; never scored as invalid (Edge Cases).
    std::string baseBytes;
    try {
        baseBytes = oracle::readFileBytes(a.base);
    } catch (const std::exception& e) {
        throw IoError(a.base + ": " + e.what());
    }
    oracle::SmfFile baseFile;
    try {
        baseFile = oracle::parseSmf(baseBytes);
    } catch (const oracle::SmfError& e) {
        throw CaseError("base parse error: " + std::string(e.what()));
    }
    const Song base = readSong(baseFile, lifo);
    for (const oracle::Flag& f : base.flags)
        if (invalidating(f)) throw CaseError("base " + f.name);

    // Lock entries: a named track must exist in the base; with the "index" plant it is matched by chunk index.
    std::vector<std::string> entryTracks;
    for (const LockEntry& e : c.lock) {
        if (e.track.empty()) {
            entryTracks.push_back("");
            continue;
        }
        const auto it = std::find(base.names.begin(), base.names.end(), e.track);
        if (it == base.names.end()) throw CaseError(c.id + ": lock track " + e.track + " not in the base");
        entryTracks.push_back(byIndex ? "#" + std::to_string(it - base.names.begin()) : e.track);
    }
    auto locked = [&](const oracle::NoteTuple& n) {
        for (std::size_t i = 0; i < c.lock.size(); ++i)
            if (inEntry(n, c.lock[i], entryTracks[i], byIndex, overlap)) return true;
        return false;
    };

    // Scope bar arithmetic at the base metre (first meter entry; 4/4 when none).
    std::int64_t barLen = 1920, bars = 0;
    if (!base.meter.empty()) barLen = std::int64_t{std::get<1>(base.meter.front())} * 480 * 4 /
                                      std::get<2>(base.meter.front());
    if (c.hasScope) {
        if ((c.scope.end - c.scope.start) % barLen != 0)
            throw CaseError(c.id + ": scope range is not a whole number of bars");
        bars = (c.scope.end - c.scope.start) / barLen;
    }

    // Output.
    bool present = !a.output.empty(), valid = present;
    std::string invalidReason;
    Song out;
    std::vector<oracle::Flag> outFlags;
    if (present) {
        std::string bytes;
        try {
            bytes = oracle::readFileBytes(a.output);
        } catch (const std::exception& e) {
            throw IoError(a.output + ": " + e.what());
        }
        try {
            out = readSong(oracle::parseSmf(bytes), lifo);
            outFlags = out.flags;
            for (const oracle::Flag& f : outFlags)
                if (invalidating(f)) valid = false;
        } catch (const oracle::SmfError& e) {
            valid = false;
            invalidReason = e.what();
        }
    } else {
        invalidReason = "no output";
    }

    // Ruling 2: a locked track (by name) whose output program differs from the base is left out of O.
    std::set<std::string> lockedNames;
    for (const oracle::NoteTuple& n : base.tuples)
        if (locked(n)) lockedNames.insert(n.track);
    std::set<std::string> programChanged;
    if (valid)
        for (const std::string& nm : lockedNames) {
            const auto bi = base.programByName.find(nm);
            const auto oi = out.programByName.find(nm);
            if (bi != base.programByName.end() && oi != out.programByName.end() && bi->second != oi->second) {
                programChanged.insert(nm);
                oracle::Flag f;
                f.name = "locked_program_changed";
                f.track = static_cast<int>(std::find(out.names.begin(), out.names.end(), nm) - out.names.begin());
                outFlags.push_back(f);
            }
        }

    std::vector<Key> L, O;
    for (const oracle::NoteTuple& n : base.tuples)
        if (locked(n)) L.push_back(keyOf(n, byIndex));
    if (valid)
        for (const oracle::NoteTuple& n : out.tuples)
            if (locked(n) && !programChanged.count(n.track)) O.push_back(keyOf(n, byIndex));
    std::sort(L.begin(), L.end());
    std::sort(O.begin(), O.end());
    if (asSet) {  // plant "set" (test only)
        L.erase(std::unique(L.begin(), L.end()), L.end());
        O.erase(std::unique(O.begin(), O.end()), O.end());
    }
    // Sorted merge: both = sum min(l, o), lost = sum max(0, l - o), added = sum max(0, o - l).
    std::int64_t both = 0, lost = 0, added = 0;
    for (std::size_t i = 0, j = 0; i < L.size() || j < O.size();) {
        if (j == O.size() || (i < L.size() && L[i] < O[j])) {
            ++lost;
            ++i;
        } else if (i == L.size() || O[j] < L[i]) {
            ++added;
            ++j;
        } else {
            ++both;
            ++i;
            ++j;
        }
    }
    std::int64_t pNum = both, pDen = static_cast<std::int64_t>(L.size());
    if (reduce && pDen > 0) {  // plant "reduce" (test only)
        const std::int64_t g = std::gcd(pNum, pDen);
        pNum /= g;
        pDen /= g;
    }
    const std::int64_t dLock = lost + added;

    // O3 and scope checks.
    const std::int64_t nBase = static_cast<std::int64_t>(base.tuples.size());
    std::int64_t nScope = 0;
    std::vector<int> pcCounts(12, 0);
    std::vector<oracle::NoteTuple> scopeNotes;
    JValue checks = jObj();
    bool allPass = true, hasKey = false;
    if (c.hasScope) {
        for (const oracle::NoteTuple& n : base.tuples)
            if (n.track == c.scope.track && oracle::inRegion(n.onset, c.scope.start, c.scope.end)) ++nScope;
        const bool trackPresent =
            valid && std::find(out.names.begin(), out.names.end(), c.scope.track) != out.names.end();
        if (trackPresent)
            for (const oracle::NoteTuple& n : out.tuples)
                if (n.track == c.scope.track && oracle::inRegion(n.onset, c.scope.start, c.scope.end))
                    scopeNotes.push_back(n);
        for (const oracle::NoteTuple& n : scopeNotes) ++pcCounts[n.pitch % 12];
        for (const Check& ch : c.scope.checks) {
            if (ch.kind == "key") {
                hasKey = true;
                put(checks, ch.id, jStr("theory"));  // label from mg_oracle_theory (FR-009)
                continue;
            }
            bool pass = trackPresent;
            if (pass && ch.kind == "program") {
                pass = out.programByName.at(c.scope.track) == ch.value;
            } else if (pass && ch.kind == "pitch_range") {
                for (const oracle::NoteTuple& n : scopeNotes)
                    if (n.pitch < ch.imin || n.pitch > ch.imax) pass = false;
            } else if (pass && ch.kind == "notes_per_bar") {
                const auto [mn, md] = decimal(ch.dmin, c.id + "." + ch.id);
                const auto [xn, xd] = decimal(ch.dmax, c.id + "." + ch.id);
                const std::int64_t cnt = static_cast<std::int64_t>(scopeNotes.size());
                // cnt / bars >= mn / md and cnt / bars <= xn / xd, as integer cross products.
                pass = cnt * md >= mn * bars && cnt * xd <= xn * bars;
            } else if (pass && ch.kind == "bar_count") {
                pass = bars == ch.value;
            }
            if (!pass) allPass = false;
            put(checks, ch.id, jStr(pass ? "pass" : "fail"));
        }
    }

    JValue r = jObj();
    put(r, "schema", jStr("mg.oracle.lock.result/1"));
    put(r, "case", jStr(c.id));
    put(r, "plant", a.plant.empty() ? jNull() : jStr(a.plant));
    put(r, "output_present", jBool(present));
    put(r, "output_valid", jBool(valid));
    put(r, "invalid_reason", invalidReason.empty() ? jNull() : jStr(invalidReason));
    JValue flags = jArr();
    std::int64_t flagCount = 0;
    for (const oracle::Flag& f : outFlags) {
        flags.arr.push_back(flagJson(f, out));
        if (invalidating(f)) ++flagCount;
    }
    put(r, "flags", flags);
    put(r, "flag_count", jInt(flagCount));
    put(r, "round_trip_ok", jBool(valid));
    put(r, "L", jInt(static_cast<std::int64_t>(L.size())));
    put(r, "O", jInt(static_cast<std::int64_t>(O.size())));
    put(r, "both", jInt(both));
    put(r, "lost", jInt(lost));
    put(r, "added", jInt(added));
    put(r, "P_num", jInt(pNum));
    put(r, "P_den", jInt(pDen));
    put(r, "P_defined", jBool(pDen > 0));
    put(r, "D_lock", jInt(dLock));
    JValue oList = jArr();
    for (const Key& k : O) oList.arr.push_back(keyJson(k));
    put(r, "O_list", oList);
    put(r, "N_base", jInt(nBase));
    if (c.hasScope) {
        const std::int64_t eMax = nBase + nScope;
        const std::int64_t rScope = (valid && allPass) ? 0 : nScope;
        const std::int64_t e = valid ? dLock + rScope : eMax;
        put(r, "N_scope", jInt(nScope));
        put(r, "E_max", jInt(eMax));
        put(r, "checks", checks);
        put(r, "R_scope", jInt(rScope));
        put(r, "E", jInt(e));
        put(r, "acceptable", jBool(valid && dLock == 0 && allPass));
    } else {
        for (const char* k : {"N_scope", "E_max", "checks", "R_scope", "E", "acceptable"}) put(r, k, jNull());
    }
    JValue tempo = jObj();
    put(tempo, "base", jInt(static_cast<std::int64_t>(base.tempo.size())));
    put(tempo, "output", valid ? jInt(static_cast<std::int64_t>(out.tempo.size())) : jNull());
    put(tempo, "changed", valid ? jBool(base.tempo != out.tempo) : jNull());
    put(r, "tempo", tempo);
    if (hasKey) {
        JValue pc = jArr();
        for (int v : pcCounts) pc.arr.push_back(jInt(v));
        put(r, "pc_counts", pc);
    } else {
        put(r, "pc_counts", jNull());
    }

    if (!a.theoryNotes.empty()) {
        if (!c.hasScope) throw CaseError(c.id + ": --theory-notes needs a scope");
        std::sort(scopeNotes.begin(), scopeNotes.end(), [](const auto& x, const auto& y) {
            return std::tie(x.onset, x.pitch, x.duration) < std::tie(y.onset, y.pitch, y.duration);
        });
        int num = 4, den = 4;
        if (!base.meter.empty()) {
            num = std::get<1>(base.meter.front());
            den = std::get<2>(base.meter.front());
        }
        std::ostringstream t;
        t << "{\n \"schema\": \"mg.theory.notes/1\",\n \"passage_id\": " << quote(c.id) << ",\n \"ppq\": 480,\n"
          << " \"meter\": [" << num << ", " << den << "],\n \"voices\": [\n  {\"name\": \"scope\", \"range\": [0, 127], "
          << "\"notes\": [";
        for (std::size_t i = 0; i < scopeNotes.size(); ++i)
            t << (i ? ",\n   " : "\n   ") << "{\"tick\": " << scopeNotes[i].onset - c.scope.start
              << ", \"dur\": " << scopeNotes[i].duration << ", \"pitch\": " << scopeNotes[i].pitch << "}";
        // No declared key, chords or phrase ends: the key estimate reads the notes only (S-6 G21c).
        t << "\n  ]}\n ],\n \"key\": null,\n \"chords\": [],\n \"phrase_ends\": []\n}\n";
        std::ofstream f(a.theoryNotes, std::ios::binary | std::ios::trunc);
        if (!f || !(f << t.str())) throw IoError(a.theoryNotes + ": cannot write");
    }

    // One line per top-level key, keys in the fixed order above.
    std::string text = "{\n";
    for (std::size_t i = 0; i < r.obj.size(); ++i)
        text += " " + quote(r.obj[i].first) + ": " + dump(r.obj[i].second, false) + (i + 1 < r.obj.size() ? ",\n" : "\n");
    return text + "}\n";
}

int compare(const std::string& resultPath, const std::string& casesPath, const std::string& id, bool planted,
            const std::string& theoryResult) {
    JValue result, doc;
    try {
        result = oracle::readJsonFile(resultPath);
        doc = oracle::readJsonFile(casesPath);
    } catch (const std::exception& e) {
        throw IoError(e.what());
    }
    const JValue& c = findCase(doc, id);
    JValue expect = c["expect"];
    if (planted) {
        if (!c.has("planted")) throw CaseError(id + ": no planted value");
        const std::string field = c["planted"]["field"].str;
        bool replaced = false;
        for (auto& [k, x] : expect.obj)
            if (k == field) {
                x = c["planted"]["value"];
                replaced = true;
            }
        if (!replaced) throw CaseError(id + ": planted field " + field + " not in expect");
    }
    if (!theoryResult.empty()) {
        JValue th;
        try {
            th = oracle::readJsonFile(theoryResult);
        } catch (const std::exception& e) {
            throw IoError(e.what());
        }
        for (const JValue& f : th["findings"].arr)
            if (f["rule_id"].str == "key.estimate") put(result, "key", f["evidence"]["key"]);
    }
    int fields = 0, mismatches = 0;
    for (const auto& [k, want] : expect.obj) {
        ++fields;
        const std::string w = canonical(want);
        const std::string g = result.has(k) ? canonical(result[k]) : std::string("missing");
        if (w == g) {
            std::cout << "MATCH " << k << "\n";
        } else {
            ++mismatches;
            std::cout << "MISMATCH " << k << ": expected " << w << ", got " << g << "\n";
        }
    }
    std::cout << "oracle lock compare: " << fields << " fields, " << mismatches << " mismatches\n";
    return mismatches;
}

}  // namespace lockor
