// MG-1873 (CAP-0349 part 2): `kit base-check --brief FILE`, the offline feasibility check of one scoped brief's base
// plan before a brief set is sealed. One compile at the fixed check seed 0 (never the brief seed) through the kit's base
// compile (compileBase: the plan path, then L applied); then only these checks, in this order, each with one code:
//   compile_failed               the plan does not compile (the only code when present)
//   scope_bar_empty              a scope track has no note starting in one of the scope bars
//   scope_notes_below_minimum    fewer than 8 notes of the scope tracks start in the scope bars
//   locked_notes_below_minimum   fewer than 16 notes are locked (the notes of the lock tracks)
//   lock_check_vacuous           a planted pitch edit of one locked note is not seen by the locked-note comparison
//   scope_check_vacuous          a planted pitch edit of one note outside the scope is not seen by the out-of-scope
//                                comparison (both vacuous when there is no note to plant on)
// The result (mg.kit.base_check/1) holds the schema, the seed, feasible and the codes: never a note, pitch or plan text.
// A malformed brief is refused (exit 7): evidence.kit.base_plan_missing, evidence.kit.scope_invalid. Nothing is sent
// or written. Final inclusion still compiles at the brief seed (kit run, store.cpp, unchanged).
#include "scoped.h"

#include "cli.h"
#include "../../kit.h"

#include <set>
#include <tuple>
#include <vector>

namespace mgevidence::kit::scoped {

namespace {

constexpr std::int64_t kMinScopeNotes = 8;
constexpr std::int64_t kMinLockedNotes = 16;

[[noreturn]] void refuseBrief(const std::string& code, const std::string& message) {
    throw EvidenceError(kExitRefused, "evidence.kit." + code, code + ": " + message);
}

struct Scope {
    int fromBar = 0, toBar = 0;  // 1-based, inclusive
    std::set<std::string> tracks;  // empty = every track
    mg::Tick start = 0, end = 0;
    bool trackIn(const std::string& name) const { return tracks.empty() || tracks.count(name) > 0; }
    bool noteIn(const std::string& track, const mg::Note& n) const { return trackIn(track) && n.start >= start && n.start < end; }
};

using NoteKey = std::tuple<std::string, mg::Tick, mg::Tick, int, int>;
NoteKey key(const mg::Track& t, const mg::Note& n) { return {t.name, n.start, n.duration, n.pitch, n.velocity}; }

// The notes the comparison keeps: the locked ones (lock tracks) or the ones outside the scope.
std::vector<NoteKey> selected(const mg::Composition& c, const Scope& s, bool lockedNotes) {
    std::vector<NoteKey> out;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            if (lockedNotes ? (t.locked || n.locked) : !s.noteIn(t.name, n)) out.push_back(key(t, n));
    return out;
}

// Plants a one-semitone pitch edit on the first note the comparison keeps and reports whether the comparison sees it.
bool plantedEditCaught(const mg::Composition& c, const Scope& s, bool lockedNotes) {
    mg::Composition planted = c;
    bool done = false;
    for (auto& t : planted.tracks) {
        for (auto& n : t.notes) {
            const bool kept = lockedNotes ? (t.locked || n.locked) : !s.noteIn(t.name, n);
            if (!kept) continue;
            n.pitch = n.pitch < 127 ? n.pitch + 1 : n.pitch - 1;
            done = true;
            break;
        }
        if (done) break;
    }
    return done && selected(c, s, lockedNotes) != selected(planted, s, lockedNotes);
}

Scope readScope(const mg::Json& sb, const mg::Composition& c) {
    const mg::Json& sc = sb["scope"];
    if (!sc.isObject() || !sc["from_bar"].isInt() || !sc["to_bar"].isInt())
        refuseBrief("scope_invalid", "scope needs from_bar and to_bar (bars counted from 1)");
    Scope s;
    s.fromBar = static_cast<int>(sc["from_bar"].asInt());
    s.toBar = static_cast<int>(sc["to_bar"].asInt());
    const int bars = c.totalBars();
    if (s.fromBar < 1 || s.toBar < s.fromBar || s.toBar > bars)
        refuseBrief("scope_invalid", "scope bars " + std::to_string(s.fromBar) + ".." + std::to_string(s.toBar) +
                                         " are not within the base's " + std::to_string(bars) + " bars");
    if (sc.contains("tracks") && !sc["tracks"].isArray()) refuseBrief("scope_invalid", "scope tracks must be a list");
    if (sc["tracks"].isArray())
        for (const auto& t : sc["tracks"].asArray()) {
            const std::string name = t.isString() ? t.asString() : "";
            bool found = false;
            for (const auto& tr : c.tracks) found = found || tr.name == name;
            if (!found) refuseBrief("scope_invalid", "scope track " + name + " is not a track of the base");
            s.tracks.insert(name);
        }
    s.start = c.timeMap.barToTick(s.fromBar - 1);
    s.end = c.timeMap.barToTick(s.toBar);
    return s;
}

}  // namespace

mg::Json baseCheck(const mg::Json& doc) {
    const mg::Json& sb = doc.contains("scoped") ? doc["scoped"] : doc;
    if (!sb.isObject() || !sb["base_plan"].isString() || sb["base_plan"].asString().empty())
        refuseBrief("base_plan_missing", "the brief has no scoped object with a base_plan (MGL text)");
    mg::Json atCheckSeed = sb;
    atCheckSeed["seed"] = std::int64_t{0};  // the fixed check seed; the brief seed is never used here
    mg::Json r = mg::Json::object();
    r["schema"] = "mg.kit.base_check/1";
    r["seed"] = std::int64_t{0};
    mg::Json codes = mg::Json::array();
    const Base base = compileBase(atCheckSeed);
    if (base.error == "scope_invalid") refuseBrief("scope_invalid", base.message);
    if (!base.error.empty()) {
        codes.push("compile_failed");
    } else {
        const mg::Composition& c = base.locked;
        const Scope s = readScope(sb, c);
        bool everyBar = true;
        std::int64_t scopeNotes = 0;
        for (const auto& t : c.tracks) {
            if (!s.trackIn(t.name)) continue;
            for (int bar = s.fromBar; bar <= s.toBar; ++bar) {
                const mg::Tick b0 = c.timeMap.barToTick(bar - 1), b1 = c.timeMap.barToTick(bar);
                bool any = false;
                for (const auto& n : t.notes) any = any || (n.start >= b0 && n.start < b1);
                everyBar = everyBar && any;
            }
            for (const auto& n : t.notes) scopeNotes += s.noteIn(t.name, n) ? 1 : 0;
        }
        if (!everyBar) codes.push("scope_bar_empty");
        if (scopeNotes < kMinScopeNotes) codes.push("scope_notes_below_minimum");
        if (base.lockedNotes < kMinLockedNotes) codes.push("locked_notes_below_minimum");
        if (!plantedEditCaught(c, s, true)) codes.push("lock_check_vacuous");
        if (!plantedEditCaught(c, s, false)) codes.push("scope_check_vacuous");
    }
    r["feasible"] = codes.asArray().empty();
    r["codes"] = codes;
    return r;
}

Command baseCheckCommand() {
    Command c;
    c.name = "kit base-check";
    c.summary = "MG-1873: check one scoped brief's base plan before sealing (one compile at seed 0); codes only, never notes";
    c.schema = "mg.kit.base_check/1";
    c.usage = "--brief FILE";
    c.valueOptions = {"brief"};
    c.run = [](const Args& a) {
        const auto file = a.value("brief");
        if (!file || file->empty()) throw EvidenceError(kExitUsage, "evidence.usage.argument", "--brief is required");
        return Outcome::ok(baseCheck(readInput(*file).doc));
    };
    return c;
}

}  // namespace mgevidence::kit::scoped
