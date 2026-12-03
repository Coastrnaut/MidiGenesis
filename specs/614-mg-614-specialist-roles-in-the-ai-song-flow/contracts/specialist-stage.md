# Contract: specialist stage (MG-614)

Header `midigenesis/orchestration/specialist_stage.h` (mg_core, no Qt, no network).

```cpp
namespace mg::orch {
const std::vector<std::string>& specialistRoles();     // form_specialist, melody_specialist, bass_specialist, rhythm_specialist, orchestrator
bool isSpecialistRole(std::string_view role);
std::vector<std::string> aiSongSessionRoles();          // defaultSessionRoles() + specialistRoles(), stage order
struct SpecialistAssignment { std::string role, track, section, reason; int fromBar = 0, toBar = 0; };
std::vector<SpecialistAssignment> assignSpecialists(const Snapshot& snapshot);   // one per specialist role, in order
Json specialistGuardFacts(const Snapshot& snapshot, const SpecialistAssignment& a);
struct SpecialistOutput {
    SpecialistAssignment assignment;
    Json facts;
    std::vector<std::pair<ChangeRequest, std::string>> proposals;  // request authored by the role, summary
    std::vector<std::string> notes;
    Provenance provenance;
};
SpecialistOutput runSpecialist(const std::string& role, const Snapshot& snapshot, const RoleContext& ctx, std::uint64_t seed);
}
```

Coordinator additions: the five ids are runnable in stage `proposal`; `defaultSessionRoles()` excludes them;
`std::map<std::string, int> Coordinator::stagedByRole() const`; `toJson()["staged_by_role"]`.

Errors: none thrown. A role without a track returns notes and no proposals. Provider failure leaves a fallback reason
in provenance. Locked windows produce proposals the review marks invalid (never staged).

Invariants: proposals are only staged by the review; the state's score of record never changes in a session; provider
calls stay within `ctx.budget.maxCalls`.
