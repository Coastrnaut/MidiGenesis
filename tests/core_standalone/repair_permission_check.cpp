// MG-3493 (backlog.mg3493.ac01, backlog.mg3493.ac02): a repair asked by a role that may not change music is refused with
// repair.not_permitted before any copy is made and the song hash stays the same; a role that proposes changes gets
// exactly the person's result. The expected role tables are written out here on purpose (an oracle independent of the
// role contracts): a later change to a role's proposesChanges must update them in the same change. Each mode also runs
// a planted stand-in (an open check giving every role the person's result; a closed check refusing every role) and
// passes only when the comparison reports it unequal. Qt-free, offline.
// Usage: repair_permission_check ac01|ac02
#include "mg_test_main.h"

#include <cstdio>
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/core/region_locks.h"
#include "midigenesis/shell/findings_repair.h"

using namespace mg;
using namespace mg::analysis;
using namespace mg::shell;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

Note note(StableId id, Tick start, Tick duration, int pitch) {
    Note n;
    n.id = id;
    n.start = start;
    n.duration = duration;
    n.pitch = pitch;
    return n;
}

Composition song(bool lockNote) {
    Composition c;
    c.timeMap = TimeMap(480);
    Track lead;
    lead.id = 1;
    lead.name = "Lead";
    lead.role = TrackRole::Lead;
    lead.notes = {note(17, 0, 3840, 60), note(18, 1920, 480, 64)};
    c.tracks = {lead};
    c.sections = {Section{"A", "verse", 0, 2}};
    c.nextId = 30;
    if (lockNote) c.tracks[0].locked = true;
    return c;
}

Finding hanging(bool withPreview) {
    Finding f;
    f.code = "note.hanging";
    f.severity = FindingSeverity::Advisory;
    f.location.track = 0;
    f.location.noteIds = {17};
    if (withPreview)
        f.extra["repair"] = Json(JsonObject{{"kind", Json("set_end")}, {"note_id", Json(static_cast<std::int64_t>(17))},
                                            {"end_tick", Json(static_cast<std::int64_t>(1440))}, {"text", Json("end at the next onset")}});
    return f;
}

struct Case {
    const char* name;
    Composition song;
    Finding finding;
};
std::vector<Case> cases() {
    return {{"hanging note", song(false), hanging(true)}, {"locked note", song(true), hanging(true)}, {"no preview", song(false), hanging(false)}};
}

const std::vector<std::string> kNotPermitted = {"independent_critic", "harmonic_analyst", "rhythmic_analyst", "mix_texture_reviewer",
                                                "reviewer",           "coordinator",      "no_such_role"};
const std::vector<std::string> kPermitted = {"lead_composer",          "music_theorist",       "melody_specialist",       "harmony_specialist",
                                             "rhythm_specialist",      "bass_specialist",      "percussion_specialist",   "counterpoint_specialist",
                                             "orchestrator",           "expression_specialist", "transition_specialist", "form_specialist",
                                             "genre_specialist",       "revision_specialist"};

using Repair = std::function<RepairResult(const Composition&, const Finding&, const RepairRequester&)>;

// ac01: every request of a role in kNotPermitted is refused with repair.not_permitted and the song is unchanged.
int notPermittedMisses(const Repair& repair) {
    int misses = 0;
    for (const auto& role : kNotPermitted)
        for (const auto& c : cases()) {
            const std::string before = songHash(c.song);
            const RepairResult r = repair(c.song, c.finding, {role});
            const bool ok = r.status == "refused" && r.code == kRepairNotPermitted && r.code != "repair.locked" && r.code != "repair.outside_scope" &&
                            r.repairedHash.empty() && r.diff.empty() && !r.repaired && r.originalHash == before && songHash(c.song) == before &&
                            r.message == (role == "no_such_role" ? "role no_such_role is not a known role, so it may not repair the song"
                                                                 : "the " + role + " role only comments, so it may not repair the song");
            if (!ok) ++misses;
        }
    return misses;
}

// ac02: every request of a role in kPermitted gives the person's result (status, code, repaired hash).
int permittedMisses(const Repair& repair) {
    int misses = 0;
    for (const auto& role : kPermitted)
        for (const auto& c : cases()) {
            const RepairResult person = requestRepair(c.song, c.finding);
            const RepairResult r = repair(c.song, c.finding, {role});
            if (!(r.status == person.status && r.code == person.code && r.repairedHash == person.repairedHash)) ++misses;
        }
    return misses;
}
}  // namespace

MG_TEST_MAIN_ARGS(repair_permission_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[argc - 1] : "all";
    const Repair product = [](const Composition& s, const Finding& f, const RepairRequester& w) { return requestRepair(s, f, w); };
    // The person's path is unchanged: a request naming no one equals the two-argument result.
    for (const auto& c : cases()) {
        const RepairResult a = requestRepair(c.song, c.finding), b = requestRepair(c.song, c.finding, RepairRequester{});
        check(a.status == b.status && a.code == b.code && a.repairedHash == b.repairedHash && a.message == b.message,
              std::string(c.name) + ": a request naming no one is the person's");
    }
    {
        const auto cs = cases();
        check(requestRepair(cs[0].song, cs[0].finding).status == "repaired" && requestRepair(cs[1].song, cs[1].finding).code == "repair.locked" &&
                  requestRepair(cs[2].song, cs[2].finding).code == "repair.unavailable",
              "the three cases give repaired, repair.locked and repair.unavailable for the person");
    }
    if (mode == "ac01" || mode == "all") {
        check(notPermittedMisses(product) == 0, "ac01: every role without permission is refused, song unchanged (" +
                                                    std::to_string(notPermittedMisses(product)) + " misses)");
        const Repair open = [](const Composition& s, const Finding& f, const RepairRequester&) { return requestRepair(s, f); };
        check(notPermittedMisses(open) > 0, "ac01: planted-open-check (every role gets the person's result) is reported unequal");
    }
    if (mode == "ac02" || mode == "all") {
        check(permittedMisses(product) == 0, "ac02: every permitted role gets the person's result (" + std::to_string(permittedMisses(product)) + " misses)");
        const Repair closed = [](const Composition& s, const Finding& f, const RepairRequester& w) {
            return requestRepair(s, f, RepairRequester{w.role.empty() ? std::string() : std::string("no_such_role")});
        };
        check(permittedMisses(closed) > 0, "ac02: planted-closed-check (every role refused) is reported unequal");
    }
    if (failures) {
        std::printf("repair_permission_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("repair_permission_check: OK\n");
    return 0;
}
