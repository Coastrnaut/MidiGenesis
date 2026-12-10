// MG-1045 `kit check --base FILE [--output FILE] --locks FILE --out FILE [--case ID] [--tuples]` (mg.kit.check/1).
//
// Note tuples (research R1, rev10 S-1) from the product SMF import (mg::midi::readSmf): per track, note-on/off paired
// first-in first-out per (channel, key), a note-on with velocity 0 is a note-off, ticks scaled to 480 PPQ by
// tick*480/division (a remainder is the flag `ppq_not_integral`, never a rounding), a note still sounding at the end of
// its track ends there (flag `unclosed_note`). A tuple is (track, pitch, onset, duration, velocity); the channel is not
// part of it. The track id is the track's name (its first meta 0x03) when it has one, else its 0-based index as text,
// so reordering named tracks changes no tuple (G11).
//
// Lock set (spec FR-002): tuples on a locked track whose onset lies in one of its ranges, half-open [start, end), at
// 480 PPQ; a lock entry without ranges covers the whole track. L (base) and O (output) are multisets: P = |L n O| / |L|
// (`p_defined` false when |L| = 0), D_lock = |L \ O| + |O \ L|, E_max = N_base + N_scope, R_scope = failing scope
// checks, E = D_lock + (N_scope if R_scope > 0) with an output, E_max when the output is missing or fails the import;
// acceptable = output present and D_lock = 0 and R_scope = 0. The round trip writes each imported file with the product
// SMF writer, reads it again and compares tuples; round_trip_ok is false without an output.
//
// Fault flags (FR-007), values unchanged: tempo_changed, metre_changed, track_count_changed, program_changed (first
// program of a locked track), out_of_scope_edit (an added or removed tuple whose onset is outside the scope region),
// plus the import flags ppq_not_integral, unclosed_note and import_failed.
#include "verify.h"

#include "canonjson.h"
#include "midigenesis/midi/smf.h"

#include <algorithm>
#include <deque>
#include <map>
#include <set>
#include <tuple>

namespace mgevidence::kit::ver {

mg::Json loadJson(const fs::path& p, const std::string& what) {
    const auto bytes = readBytes(p);
    if (!bytes) throw EvidenceError(kExitIo, "evidence.io.read", "cannot read the " + what + " " + pathToUtf8(p));
    auto parsed = mg::Json::parse(*bytes);
    if (!parsed.ok()) fail5("json_invalid", "the " + what + " " + pathToUtf8(p) + " is not JSON: " + parsed.error().message);
    return parsed.value();
}

namespace {

constexpr std::int64_t kPpq = 480;

struct Tuple {
    std::string track;
    std::int64_t pitch = 0, onset = 0, duration = 0, velocity = 0;
    auto key() const { return std::tie(track, pitch, onset, duration, velocity); }
    bool operator<(const Tuple& o) const { return key() < o.key(); }
    bool operator==(const Tuple& o) const { return key() == o.key(); }
};

struct Extract {
    bool present = false;  // a file was given and exists
    bool ok = false;       // the product import read it
    std::string errorCode, errorMessage;
    std::int64_t tracks = 0;
    std::vector<Tuple> notes;  // sorted
    std::map<std::string, std::int64_t> program;  // track id -> first GM program
    std::vector<std::string> tempo, metre;        // "tick@480:payload hex", in file order per track
    mg::Json flags = mg::Json::array();
    mg::midi::SmfFile smf;
};

std::string hexOf(const std::vector<std::uint8_t>& d) {
    static const char* k = "0123456789abcdef";
    std::string s;
    for (auto b : d) {
        s += k[b >> 4];
        s += k[b & 15];
    }
    return s;
}

Extract tuplesOf(const mg::midi::SmfFile& f, const std::string& file) {
    Extract x;
    x.present = x.ok = true;
    x.smf = f;
    x.tracks = static_cast<std::int64_t>(f.tracks.size());
    const std::int64_t div = f.division;
    std::set<std::int64_t> badTicks;
    auto scale = [&](std::int64_t tick) {
        const std::int64_t num = tick * kPpq;
        if (num % div != 0 && badTicks.insert(tick).second) {
            mg::Json fl = mg::Json::object();
            fl["code"] = "ppq_not_integral";
            fl["file"] = file;
            fl["tick"] = tick;
            fl["division"] = div;
            x.flags.push(fl);
        }
        return num / div;
    };
    for (std::size_t ti = 0; ti < f.tracks.size(); ++ti) {
        const auto& evs = f.tracks[ti].events;
        std::string id = std::to_string(ti);
        for (const auto& e : evs)
            if (e.isMeta() && e.metaType == 0x03) {
                id.assign(e.data.begin(), e.data.end());
                break;
            }
        std::map<std::pair<int, int>, std::deque<std::pair<std::int64_t, std::int64_t>>> open;  // (channel, key) -> (on tick, velocity)
        std::int64_t end = 0;
        auto emit = [&](int key, std::int64_t on, std::int64_t off, std::int64_t vel) {
            const std::int64_t s = scale(on), t = scale(off);
            x.notes.push_back(Tuple{id, key, s, t - s, vel});
        };
        for (const auto& e : evs) {
            end = std::max<std::int64_t>(end, e.tick);
            if (e.isMeta()) {
                if (e.metaType == 0x51) x.tempo.push_back(std::to_string(scale(e.tick)) + ":" + hexOf(e.data));
                if (e.metaType == 0x58) x.metre.push_back(std::to_string(scale(e.tick)) + ":" + hexOf(e.data));
                continue;
            }
            if (e.isSysEx()) continue;
            const int kind = e.kind();
            if (kind == 0xC0 && !e.data.empty() && !x.program.count(id)) x.program[id] = e.data[0];
            if ((kind == 0x90 || kind == 0x80) && e.data.size() >= 2) {
                const int key = e.data[0], vel = e.data[1];
                auto& q = open[{e.channel(), key}];
                if (kind == 0x90 && vel > 0) {
                    q.emplace_back(e.tick, vel);
                } else if (!q.empty()) {
                    emit(key, q.front().first, e.tick, q.front().second);
                    q.pop_front();
                }
            }
        }
        for (auto& [ck, q] : open)
            for (const auto& [on, vel] : q) {
                emit(ck.second, on, end, vel);
                mg::Json fl = mg::Json::object();
                fl["code"] = "unclosed_note";
                fl["file"] = file;
                fl["track"] = id;
                fl["tick"] = on;
                fl["end_tick"] = end;
                x.flags.push(fl);
            }
    }
    std::sort(x.notes.begin(), x.notes.end());
    return x;
}

Extract importFile(const std::optional<std::string>& pathText, const std::string& file) {
    Extract x;
    if (!pathText) return x;
    const fs::path p = pathFromUtf8(*pathText);
    std::error_code ec;
    if (!fs::exists(p, ec)) return x;
    const auto bytes = readBytes(p);
    if (!bytes) throw EvidenceError(kExitIo, "evidence.io.read", "cannot read " + *pathText);
    auto r = mg::midi::readSmf(std::vector<std::uint8_t>(bytes->begin(), bytes->end()));
    if (!r.ok()) {
        x.present = true;
        x.errorCode = r.error().code;
        x.errorMessage = r.error().message;
        return x;
    }
    return tuplesOf(r.value(), file);
}

// |a n b| of two sorted multisets
std::int64_t common(const std::vector<Tuple>& a, const std::vector<Tuple>& b) {
    std::int64_t n = 0;
    std::size_t i = 0, j = 0;
    while (i < a.size() && j < b.size()) {
        if (a[i] < b[j]) ++i;
        else if (b[j] < a[i]) ++j;
        else {
            ++n;
            ++i;
            ++j;
        }
    }
    return n;
}

// a \ b of two sorted multisets
std::vector<Tuple> minus(const std::vector<Tuple>& a, const std::vector<Tuple>& b) {
    std::vector<Tuple> out;
    std::set_difference(a.begin(), a.end(), b.begin(), b.end(), std::back_inserter(out));
    return out;
}

struct Lock {
    std::string track;
    std::vector<std::pair<std::int64_t, std::int64_t>> ranges;
};

std::int64_t intField(const mg::Json& d, const std::string& k, const std::string& what) {
    if (!d.contains(k) || !d[k].isInt() || d[k].asInt() < 0) fail5("locks_invalid", what + ": `" + k + "` must be a non-negative integer");
    return d[k].asInt();
}

mg::Json tupleJson(const Tuple& t) {
    mg::Json a = mg::Json::array();
    a.push(t.track);
    a.push(t.pitch);
    a.push(t.onset);
    a.push(t.duration);
    a.push(t.velocity);
    return a;
}

mg::Json roundTrip(const Extract& x, const std::string& file) {
    mg::Json r = mg::Json::object();
    r["tuples"] = static_cast<std::int64_t>(x.notes.size());
    const auto bytes = mg::midi::writeSmf(x.smf);
    auto back = mg::midi::readSmf(bytes);
    std::int64_t equal = 0;
    if (back.ok()) {
        const Extract y = tuplesOf(back.value(), file);
        equal = common(x.notes, y.notes);
        r["reimported"] = static_cast<std::int64_t>(y.notes.size());
    } else {
        r["reimported"] = 0;
        r["error"] = back.error().code;
    }
    r["equal"] = equal;
    r["ok"] = back.ok() && equal == static_cast<std::int64_t>(x.notes.size()) && r["reimported"].asInt() == equal;
    return r;
}

}  // namespace

Command checkCommand() {
    Command c;
    c.name = "kit check";
    c.summary = "MG-1045: product-side lock and edit-cost values (P, D_lock, E), round trip and fault flags of one output";
    c.schema = "mg.kit.check/1";
    c.usage = "--base FILE [--output FILE] --locks FILE --out FILE [--case ID] [--tuples]";
    c.valueOptions = {"base", "output", "locks", "out", "case"};
    c.flagOptions = {"tuples"};
    c.run = [](const Args& a) {
        const std::string basePath = need(a, "base"), out = need(a, "out");
        const mg::Json lk = loadJson(pathFromUtf8(need(a, "locks")), "lock/scope file");
        if (lk["schema"].asString() != "mg.kit.locks/1") fail5("locks_invalid", "a lock/scope file is mg.kit.locks/1");
        const std::int64_t nScope = intField(lk, "N_scope", "locks"), nBase = intField(lk, "N_base", "locks");
        std::vector<Lock> locks;
        if (!lk["locks"].isArray()) fail5("locks_invalid", "`locks` must be a list");
        for (const auto& e : lk["locks"].asArray()) {
            Lock l;
            l.track = e["track"].isInt() ? std::to_string(e["track"].asInt()) : e["track"].asString();
            if (l.track.empty()) fail5("locks_invalid", "a lock entry names its track");
            if (e.contains("ranges"))
                for (const auto& rg : e["ranges"].asArray()) {
                    if (!rg.isArray() || rg.size() != 2 || !rg.asArray()[0].isInt() || !rg.asArray()[1].isInt() || rg.asArray()[0].asInt() > rg.asArray()[1].asInt())
                        fail5("locks_invalid", "a lock range is [start, end) with start <= end");
                    l.ranges.emplace_back(rg.asArray()[0].asInt(), rg.asArray()[1].asInt());
                }
            locks.push_back(l);
        }
        mg::Json checks = mg::Json::array();
        std::int64_t rScope = 0;
        if (lk.contains("scope_checks"))
            for (const auto& sc : lk["scope_checks"].asArray()) {
                if (!sc["pass"].isBool()) fail5("locks_invalid", "a scope check has a boolean `pass`");
                if (!sc["pass"].asBool()) ++rScope;
                checks.push(sc);
            }
        const bool hasScope = lk.contains("scope");
        const std::int64_t sStart = hasScope ? lk["scope"]["start"].asInt() : 0, sEnd = hasScope ? lk["scope"]["end"].asInt() : 0;

        const Extract base = importFile(basePath, "base");
        if (!base.present) throw EvidenceError(kExitIo, "evidence.io.read", "the base file " + basePath + " does not exist");
        const Extract output = importFile(a.value("output"), "output");

        auto inLock = [&](const Tuple& t) {
            for (const auto& l : locks) {
                if (l.track != t.track) continue;
                if (l.ranges.empty()) return true;
                for (const auto& [s, e] : l.ranges)
                    if (t.onset >= s && t.onset < e) return true;
            }
            return false;
        };
        std::vector<Tuple> L, O;
        for (const auto& t : base.notes)
            if (inLock(t)) L.push_back(t);
        for (const auto& t : output.notes)
            if (inLock(t)) O.push_back(t);
        const std::int64_t inter = common(L, O);
        const std::int64_t dLock = static_cast<std::int64_t>(L.size()) - inter + static_cast<std::int64_t>(O.size()) - inter;
        const std::int64_t eMax = nBase + nScope;
        const bool usable = base.ok && output.ok;
        const std::int64_t E = usable ? dLock + (rScope > 0 ? nScope : 0) : eMax;

        mg::Json faults = mg::Json::array();
        auto fault = [&](const std::string& code, mg::Json detail) {
            detail["code"] = code;
            faults.push(detail);
        };
        for (const Extract* x : {&base, &output}) {
            const std::string file = x == &base ? "base" : "output";
            if (x->present && !x->ok) {
                mg::Json d = mg::Json::object();
                d["file"] = file;
                d["import_code"] = x->errorCode;
                d["message"] = x->errorMessage;
                fault("import_failed", d);
            }
            for (const auto& fl : x->flags.asArray()) faults.push(fl);
        }
        if (usable) {
            if (base.tempo != output.tempo) fault("tempo_changed", mg::Json::object());
            if (base.metre != output.metre) fault("metre_changed", mg::Json::object());
            if (base.tracks != output.tracks) {
                mg::Json d = mg::Json::object();
                d["base"] = base.tracks;
                d["output"] = output.tracks;
                fault("track_count_changed", d);
            }
            std::set<std::string> lockedTracks;
            for (const auto& l : locks) lockedTracks.insert(l.track);
            for (const auto& t : lockedTracks) {
                const auto b = base.program.find(t), o = output.program.find(t);
                const std::int64_t bp = b == base.program.end() ? -1 : b->second, op = o == output.program.end() ? -1 : o->second;
                if (bp != op) {
                    mg::Json d = mg::Json::object();
                    d["track"] = t;
                    d["base"] = bp;
                    d["output"] = op;
                    fault("program_changed", d);
                }
            }
            if (hasScope) {
                std::int64_t n = 0;
                mg::Json ex = mg::Json::array();
                auto scan = [&](const std::vector<Tuple>& v, const std::string& side) {
                    for (const auto& t : v)
                        if (t.onset < sStart || t.onset >= sEnd) {
                            ++n;
                            if (ex.size() < 5) {
                                mg::Json e = tupleJson(t);
                                e.push(side);
                                ex.push(e);
                            }
                        }
                };
                scan(minus(output.notes, base.notes), "added");
                scan(minus(base.notes, output.notes), "removed");
                if (n > 0) {
                    mg::Json d = mg::Json::object();
                    d["count"] = n;
                    d["examples"] = ex;
                    fault("out_of_scope_edit", d);
                }
            }
        }

        mg::Json rt = mg::Json::object();
        bool rtOk = base.ok;
        if (base.ok) {
            rt["base"] = roundTrip(base, "base");
            rtOk = rt["base"]["ok"].asBool();
        }
        if (output.present) {
            if (output.ok) {
                rt["output"] = roundTrip(output, "output");
                rtOk = rtOk && rt["output"]["ok"].asBool();
            } else {
                rtOk = false;
            }
        } else {
            rtOk = false;  // no export to round-trip (REV-14 4.1: a cell with no output has round_trip_ok false)
        }

        mg::Json r = mg::Json::object();
        r["schema"] = "mg.kit.check/1";
        if (const auto id = a.value("case")) r["case_id"] = *id;
        r["output_present"] = output.present;
        r["L_size"] = static_cast<std::int64_t>(L.size());
        r["O_size"] = static_cast<std::int64_t>(O.size());
        r["P_num"] = inter;
        r["P_den"] = static_cast<std::int64_t>(L.size());
        r["p_defined"] = !L.empty();
        r["D_lock"] = dLock;
        r["R_scope"] = rScope;
        r["N_scope"] = nScope;
        r["N_base"] = nBase;
        r["E"] = E;
        r["E_max"] = eMax;
        r["acceptable"] = usable && dLock == 0 && rScope == 0;
        r["round_trip_ok"] = rtOk;
        r["round_trip"] = rt;
        r["scope_checks"] = checks;
        r["faults"] = faults;
        if (a.flag("tuples")) {
            mg::Json bt = mg::Json::array();
            for (const auto& t : base.notes) bt.push(tupleJson(t));
            r["base_tuples"] = bt;
            mg::Json pg = mg::Json::object();
            for (const auto& [t, p] : base.program) pg[t] = p;
            r["base_programs"] = pg;
        }
        r["tool_version"] = toolVersion();
        if (!writeBytes(pathFromUtf8(out), dumps(r, Form::PrettyUnicode) + "\n"))
            throw EvidenceError(kExitIo, "evidence.io.write", "cannot write " + out);
        return Outcome::ok(r);
    };
    return c;
}

std::vector<Command> verifyCommands() { return {checkCommand(), compareCommand(), pairedCommand(), packetCommand()}; }

}  // namespace mgevidence::kit::ver
