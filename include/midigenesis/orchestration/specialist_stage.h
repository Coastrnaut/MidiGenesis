#pragma once
// Generation specialists in the AI song session (MG-614, research EP-1). Contract:
// specs/614-mg-614-specialist-roles-in-the-ai-song-flow/contracts/specialist-stage.md.
// The form, melody, bass, rhythm and orchestration specialists run in the coordinator's proposal stage when a session
// lists them (the AI song flow does; the default session does not). Like the MG-375 per-track windows, each specialist
// gets one (track, section) window chosen deterministically from the track roles; windows of different roles never
// share a (track, section). A specialist measures the guard facts of its window (guards, not quality judgements),
// consults the provider with them (the MG-611 tool loop when the coordinator attached tools) and turns its native
// candidate for the window into a lock-checked change request authored by the role; the review merge stages it for
// the person's approval. Nothing is applied here. Part of mg_core (ADR 0003): no Qt, no network.
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/state.h"

namespace mg::orch {

inline constexpr const char* kGuardFactsLabel = "guards, not quality judgements";

// form_specialist, melody_specialist, bass_specialist, rhythm_specialist, orchestrator (task prerequisite order).
const std::vector<std::string>& specialistRoles();
bool isSpecialistRole(std::string_view role);
// The AI song flow's generation roles: defaultSessionRoles() plus specialistRoles(), in the coordinator's run order.
std::vector<std::string> aiSongSessionRoles();

// MG-1589: the AI song flow's role choices: one per role profile (20, profile order). defaultOn: in aiSongSessionRoles();
// alwaysOn: reviewer (merges every session) and coordinator (sequences every session).
struct AiSongRoleChoice {
    std::string role, title;
    bool defaultOn = false;
    bool alwaysOn = false;
};
std::vector<AiSongRoleChoice> aiSongRoleChoices();
// The session role list of a choice: the chosen roles the coordinator runs, in its run order, then coordinator when chosen.
// Error orch.roles.empty when no chosen role other than reviewer and coordinator; orch.roles.unknown for an id that is not a
// role profile.
Result<std::vector<std::string>> aiSongRolesFor(const std::vector<std::string>& chosen);

// MG-3517: the specialists that the AI song flow does not use today (harmony, percussion, counterpoint, expression). A song's
// result lists each as run or not run, so nobody believes that one of them worked on it. Computed from the session's roles
// and the turns that came: a planned role that never started did not run.
struct SongSpecialist {
    std::string role;
    bool run = false;
    std::string reason;  // only when it did not run
};
std::vector<SongSpecialist> songSpecialists(const std::vector<std::string>& roleOrder, const std::vector<std::string>& skippedRoles,
                                            const std::vector<std::string>& startedRoles);
// The same list for a command that makes the song from the plan and runs no role.
std::vector<SongSpecialist> songSpecialistsWithoutRoles();
// "Not run for this song: harmony specialist (...), ..."; "" when all four ran.
std::string songSpecialistsText(const std::vector<SongSpecialist>& specialists);
Json songSpecialistsJson(const std::vector<SongSpecialist>& specialists);

struct SpecialistAssignment {
    std::string role;
    std::string track;    // score track name; empty when no track fits
    std::string section;  // plan section name of the window; empty when none
    int fromBar = 0, toBar = 0;  // 1-based inclusive score bars of the window
    std::string reason;   // why there is no track (when track is empty)
};
// One assignment per specialist role, in specialistRoles() order. Deterministic for a snapshot.
std::vector<SpecialistAssignment> assignSpecialists(const Snapshot& snapshot);

// Guard facts of an assignment's track (see data-model.md): label, track, section, notes, low, high, range,
// stepwise_share, interval_entropy, strong_beat_chord_tones (null for drums or without chords), register_overlap (null
// for drums), bars_covered, song_bars, plan_bars.
Json specialistGuardFacts(const Snapshot& snapshot, const SpecialistAssignment& assignment);

struct SpecialistOutput {
    SpecialistAssignment assignment;
    Json facts;
    std::vector<std::pair<ChangeRequest, std::string>> proposals;  // authored by the role; summary
    std::vector<std::string> notes;
    Provenance provenance;
};
// Runs one specialist on `snapshot`. `ctx` may carry a provider and a tool session (consulted once through the
// commentary request with the assignment and guard facts); native candidates are built offline. `seed` makes the
// fallback regeneration deterministic.
SpecialistOutput runSpecialist(const std::string& role, const Snapshot& snapshot, const RoleContext& ctx, std::uint64_t seed);

}  // namespace mg::orch
