# Contract: revision specialist API (MG-217)

Header `include/midigenesis/orchestration/revision_specialist.h`, namespace `mg::orch`, mg_core (Qt-free).

```cpp
inline constexpr const char* kRevisionSpecialistRole = "revision_specialist";
inline constexpr std::size_t kMaxRevisionFindings = 16, kMaxRevisionCandidates = 8;
inline constexpr double kMinRevisionDistance = 0.1;

RevisionResult proposeRevisions(const Snapshot&, const CriticReport&, const RevisionRequest& = {}, const RoleContext& = {});
ChangeRequest revisionProposal(const Snapshot&, const RevisionCandidate&);
```

Errors: `orch.revision.bad_request`, `orch.revision.no_findings`, `orch.revision.infeasible`.

Guarantees: deterministic and bounded; every patch is one `regenerate_phrase` with the planned engine; dry run with
the MG-202 lock invariant; nothing outside the window changes; the finding's deviation decreases; no guarded objective
drops beyond the tolerance; locked, protected and track-wide targets are skipped with reasons; nothing is applied
without MG-202 approval.
