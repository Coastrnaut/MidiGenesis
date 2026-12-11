# Specification Analysis Report: MG-1115

Read-only cross-check of spec.md, plan.md and tasks.md (2026-12-10).

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| C1 | Coverage | MEDIUM | FR-002, T004 | The track schema moves v1 -> v2; any other consumer of `midigenesis.r7.reproduce_track.v1` (verifiers, release assembly, research scripts) must accept v2. The spec names only reproduce_check.py. | At T004, search for the v1 id (holdout pruned, name lists filtered) and update each consumer in the same change, or list it in the hand-back. |
| U1 | Underspecification | MEDIUM | Clarifications (git show), plan step 3 | Spawning `git` from mg_evidence is a new process dependency if no existing evidence command does so. | At implement, reuse an existing process helper if present; otherwise keep `--rules-file` as the only path in tests and document the `git` requirement in the command's help text. |
| A1 | Ambiguity | LOW | SC-001 | The pin is the same bytes as the base file, so "byte-identical" is expected by construction; the test still guards against a wrong pin commit. | Keep the test; no change. |
| I1 | Inconsistency | LOW | US3 scenario 2 vs Clarifications | US3 says the runbook link is "updated"; Clarifications say it changes only with research's merge. | Read US3 as "after research's merge"; T008 follows Clarifications. |

**Coverage Summary**

| Requirement | Has Task? | Task IDs |
|-------------|-----------|----------|
| FR-001 | Yes | T004, T005 |
| FR-002 | Yes | T001, T004, T006 |
| FR-003 | Yes | T002, T005 |
| FR-004 | Yes | T002 |
| FR-005 | Yes | T003, T007 |
| FR-006 | Yes | T008 |
| FR-007 | Yes | T008, T009 |
| FR-008 | Yes | T003, T005 |
| FR-009 | Yes | T002, T003 |

**Constitution alignment**: no conflicts.

**Unmapped tasks**: none.

**Metrics**: 9 FR, 4 SC, 9 tasks, coverage 100%, ambiguity 1, duplication 0, critical 0.

**Next actions**: no critical issues; C1 and U1 are implement-time checks.
