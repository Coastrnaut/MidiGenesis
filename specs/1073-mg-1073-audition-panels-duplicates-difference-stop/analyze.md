# Specification Analysis Report: MG-1073

Produced by `/speckit-analyze` (Skill tool) on 2026-12-10 over spec.md, plan.md, tasks.md, data-model.md,
contracts/panels.md and the constitution, before any implementation of MG-1073.

| ID | Category | Severity | Location(s) | Summary | Recommendation / disposition |
|----|----------|----------|-------------|---------|------------------------------|
| C1 | Coverage | MEDIUM | spec Edge Cases (disconnected output during stop; source changed while loaded); tasks T008 | Two edge cases had no test. | Remediated in tasks.md: T008 adds `MockMidiPort::unplug()` before Stop and `invalidate()` while playing. |
| D1 | Dependency | LOW | spec FR-003; plan design 5 | The difference column needs `VariantJobService::difference`, which MG-1072's contract gained before its implement (MG-1072 task T010a). | Recorded; T001 checks the interface exists before work starts. |
| I1 | Inconsistency | LOW | contracts/panels.md `stop()` | `stop()` already exists; the contract lists its new behaviour, not a new symbol. | Wording only; no change. |
| U1 | Underspecification | LOW | spec FR-010 mid-job stop | Rows stopped by a mid-job unavailability carry the existing not-run code `cancelled` while the status names the provider reason. | Consistent with MG-457's not-run codes; T013 asserts both. |

No constitution conflicts: no silent fallback or retry and offline only by the person's announced action (II, III),
tests first (V), counts and bars only with no rating (VI), accessible controls with text states (Studio 2.0), no
workspace write from audition or display (single mutable score). The AC05 transport-spy assertion stays with MG-1078
at X06 (FR-015).

## Coverage summary

| Requirement | Has task | Task IDs |
|---|---|---|
| FR-001..003 duplicate, summary, difference | yes | T003, T005 |
| FR-004 same-notes phrase | yes | T004, T006 |
| FR-004a side A choice | yes | T008, T011 |
| FR-005..008 start bar, switch, stop, cancel | yes | T008, T009 |
| FR-009 panel controls | yes | T008, T010 |
| FR-010..012 refusal journey | yes | T013, T014 |
| FR-013 no workspace write | yes | T016 |
| FR-014 test environment | yes | T003, T008, T013 |
| FR-015 X06 boundary | yes | T013 (names MG-1078) |
| SC-001..SC-005 | yes | T003, T008, T013 |

Unmapped tasks: none (T001, T002, T017, T018 setup/evidence).

## Metrics

- Requirements: 16 FR (incl. FR-004a), 5 SC
- Tasks: 18
- Coverage: 100%
- Ambiguities open: 0; duplications: 0; critical: 0

## Next actions

No CRITICAL or HIGH findings; C1 remediated in tasks.md in this commit (lead-agent default). Implementation waits for
MG-1072 to be implemented on this branch.
