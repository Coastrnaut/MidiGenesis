// MG-1599: role screen facts before a run. See include/midigenesis/orchestration/role_screen.h.
#include "midigenesis/orchestration/role_screen.h"

#include <algorithm>

#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/role_catalog_view.h"
#include "midigenesis/orchestration/role_tools.h"
#include "midigenesis/theory/low_tuning.h"

namespace mg::orch {

namespace {
std::string joined(const std::vector<std::string>& v, const char* sep = ", ") {
    std::string s;
    for (const auto& x : v) s += (s.empty() ? "" : sep) + x;
    return s;
}

// The stored examples: one short, typical output per role contract (shown only for runnable roles).
const std::map<std::string, std::string, std::less<>>& storedExamples() {
    static const std::map<std::string, std::string, std::less<>> m = {
        {"lead_composer", "Plan: 4 sections (A A B A), 96 BPM in D minor; lead on contour_arch, bass on root-fifth."},
        {"music_theorist", "Analysis: bars 5-8 cadence on V-i in D minor; no parallel fifths between lead and bass."},
        {"melody_specialist", "Proposal: lead bars 1-4, motif D5 F5 E5 D5 C5, answered a step higher in bars 5-8."},
        {"harmony_specialist", "Proposal: bars 9-12 Dm | Bb | Gm | A7 (secondary dominant into the return)."},
        {"rhythm_specialist", "Proposal: drums bars 1-8, backbeat on 2 and 4, eighth-note hats, a fill in bar 8."},
        {"bass_specialist", "Proposal: bass bars 1-8 on roots and fifths, a walk-up D-E-F-A into bar 5."},
        {"percussion_specialist", "Proposal: shaker sixteenths and a tambourine on 4 in the B section."},
        {"counterpoint_specialist", "Proposal: a second line in contrary motion to the lead, bars 9-12, thirds and sixths."},
        {"orchestrator", "Proposal: strings double the lead an octave below in the last A; pad drops out in B."},
        {"expression_specialist", "Proposal: velocities rise 70 -> 96 over bars 9-12; lead notes in bar 12 held 10% longer."},
        {"transition_specialist", "Proposal: a two-beat drum fill and a bass pickup into bar 9."},
        {"form_specialist", "Proposal: form A A B A + 2-bar outro; B is 8 bars at the relative major."},
        {"genre_specialist", "Review: the groove and instruments fit the brief's genre; swing 55% suggested."},
        {"independent_critic", "Critique: bars 13-16 repeat bars 1-4 exactly; vary the last two bars of the lead."},
        {"revision_specialist", "Revision: lead bars 15-16 changed to resolve on D5; 6 notes changed, locks kept."},
        {"harmonic_analyst", "Analysis: 12 of 16 bars diatonic; one borrowed chord (Bb) in bar 10."},
        {"rhythmic_analyst", "Analysis: note density 3.2 per beat in B vs 1.8 in A; syncopation 0.21."},
        {"mix_texture_reviewer", "Review: pad and strings share C4-G4 in bars 9-12; thin the pad there."},
        {"reviewer", "Review: approve the plan; one finding (register overlap, bars 9-12) for the orchestrator."},
        {"coordinator", "Coordination: lead plan approved; melody, bass and rhythm stages queued; review last."},
    };
    return m;
}
}  // namespace

Result<std::vector<RoleRangeRow>> effectiveRoleRanges(const Composition& song, const std::map<TrackRole, std::pair<int, int>>& overrides) {
    using R = Result<std::vector<RoleRangeRow>>;
    for (const auto& [role, r] : overrides)
        if (r.first < 0 || r.second > 127 || r.first > r.second)
            return R::fail("orch.roles.range", "the range override of " + roleName(role) + " must be MIDI 0..127 with low <= high (got " +
                                                   std::to_string(r.first) + ".." + std::to_string(r.second) + ")");
    std::map<TrackRole, int> programs;  // first track of each role
    for (const auto& t : song.tracks) programs.emplace(t.role, t.program);
    const theory::LowTuning* tuning = theory::tuningOfSong(song);
    std::map<TrackRole, RoleRangeRow> rows;
    for (const auto& [role, program] : programs) {
        RoleRangeRow row;
        row.role = role;
        const auto& inst = theory::roleRangeInSong(song, role, program);
        row.low = inst.low;
        row.high = inst.high;
        row.source = theory::tunedRange(tuning, role, program) ? "tuning" : "usual";
        rows[role] = row;
    }
    for (const auto& [role, r] : overrides) rows[role] = RoleRangeRow{role, r.first, r.second, "override"};
    std::vector<RoleRangeRow> out;
    for (auto& [role, row] : rows) out.push_back(row);
    return out;
}

std::string roleRangeTableText(const std::vector<RoleRangeRow>& rows) {
    if (rows.empty()) return "No roles in this song";
    std::string s;
    for (const auto& r : rows)
        s += roleName(r.role) + ": " + std::to_string(r.low) + ".." + std::to_string(r.high) + " (" + r.source + ")\n";
    return s;
}

Result<std::vector<RoleToolRow>> roleToolListing(const std::vector<std::string>& roles, bool toolsOn) {
    using R = Result<std::vector<RoleToolRow>>;
    std::vector<RoleToolRow> out;
    for (const auto& id : roles) {
        if (!findRoleProfile(id)) return R::fail("orch.roles.unknown", "unknown role " + id);
        RoleToolRow row;
        row.role = id;
        row.toolsOn = toolsOn;
        if (toolsOn) row.tools = roleToolNames(id);
        out.push_back(std::move(row));
    }
    return out;
}

std::string roleToolListingText(const std::vector<RoleToolRow>& rows) {
    std::string s;
    for (const auto& r : rows)
        s += r.role + ": " + (!r.toolsOn ? std::string("tools off") : r.tools.empty() ? std::string("no tools") : joined(r.tools)) + "\n";
    return s;
}

Result<std::string> roleExampleOutput(std::string_view role) {
    const RoleProfile* p = findRoleProfile(role);
    if (!p) return Result<std::string>::fail("orch.roles.unknown", "unknown role " + std::string(role));
    if (!roleCapability(*p).runnable) return std::string("none");
    auto it = storedExamples().find(role);
    if (it == storedExamples().end()) return std::string("none");
    return it->second;
}

TaskGraphDiff diffTaskGraphs(const TaskGraph& before, const TaskGraph& after) {
    std::map<std::string, const PlannedTask*> a, b;
    for (const auto& t : before.tasks()) a[t.key] = &t;
    for (const auto& t : after.tasks()) b[t.key] = &t;
    TaskGraphDiff d;
    for (const auto& [k, t] : a)
        if (!b.count(k)) d.removed.push_back(k);
    for (const auto& [k, t] : b) {
        auto it = a.find(k);
        if (it == a.end()) {
            d.added.push_back(k);
            continue;
        }
        const PlannedTask& o = *it->second;
        auto pa = o.prerequisites, pb = t->prerequisites;
        std::sort(pa.begin(), pa.end());
        std::sort(pb.begin(), pb.end());
        if (pa != pb || o.role != t->role || o.kind != t->kind) d.changed.push_back({k, o.prerequisites, t->prerequisites});
    }
    return d;
}

std::string taskGraphDiffText(const TaskGraphDiff& d) {
    if (d.empty()) return "No difference";
    std::string s;
    for (const auto& k : d.added) s += "added: " + k + "\n";
    for (const auto& k : d.removed) s += "removed: " + k + "\n";
    for (const auto& c : d.changed) s += "changed: " + c.key + " (" + joined(c.before) + " -> " + joined(c.after) + ")\n";
    return s;
}

}  // namespace mg::orch
