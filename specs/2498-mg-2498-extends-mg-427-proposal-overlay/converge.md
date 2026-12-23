# Converge: MG-2498 (speckit-converge, 2026-12-22, batch P)

Outcome: three gaps found and closed (T010-T012 in tasks.md Phase 6). Checked 8 FR, 4 SC, the acceptance scenarios, the
Clarifications and the Edge Cases. Test: backlog.r8_225.ac01 (`change_walk_check`), passing on the batch P branch.

| Item | Met by (code: src/orchestration/change_walk.cpp) | Test (tests/core_standalone/change_walk_check.cpp) | Gap |
|------|--------------------------------------------------|-----------------------------------------------------|-----|
| FR-001 | :100-125 one step per operation, key (bar, beat, track, remove/change/add, index), stable_sort :122 | :93-103 5 steps with number, cue, bar, track, label, beat; :253-257 same bar and beat on two tracks (T012) | was a gap: the same-position order was untested; closed by T012 |
| FR-002 | :140-150 decide (refuses step 0 and steps past the end), next and previous | :106-114 | none |
| FR-003 | :35-47 accepted, rejected, undecided and the summary | :93, :103, :120 | none |
| FR-004 | :190-199 one version through the person's approve with the walk label (:177) | :134-143 3 of 5 applied, notes equal the expected song, label in the version reason | none |
| FR-005 | :190 every step accepted -> approveCandidate | :191-198 the full walk equals the MG-329 approval | none |
| FR-006 | :182 not_permitted, :184 undecided, :185 empty, :186-188 branch (a record with no branch counts as prepared for main, T011), :196-197 revalidate; stale from approve | :119-130 undecided, agent, empty, revalidate write nothing; :150-151 stale; :155-172 another branch and a record with no branch on a draft branch, partial and full walk, all ws.bridge.branch with no event (T010, T011) | was a gap: ws.bridge.branch was untested, and a record with no branch was not tied to main (Clarifications Q1); closed by T010 and T011 |
| FR-007 | the walk is a value; records are read only | :145-146 the candidate record and its hash unchanged; :130, :151, :172 event counts unchanged | none |
| FR-008 | no provider, metric or network | by reading; mg_core links no Qt or network | none |
| SC-001 | as FR-004 | :134-140 | none |
| SC-002 | as FR-006 | :119-172 (undecided, empty, agent, stale, revalidate, branch) | none |
| SC-003 | as FR-005 | :198 | none |
| SC-004 | planted walk | :177-182 a walk that applies rejected step 2 is caught | none |
| Edge Cases (same position) | as FR-001 | :220-257 order Arp ~, Bass x, Bass ~, Bass + | none (T012) |
