# Analysis: Back up, archive and restore a song from the command line

Read-only check of spec, plan and tasks on 2026-12-13.

| Requirement | Tasks |
|---|---|
| FR-001 | T001, T002 |
| FR-002 | T004 |
| FR-003 | T001, T002, T004 |
| FR-004 | T001, T002 |
| FR-005 | T001, T002 |
| FR-006 | T001, T002 |
| FR-007 | T001, T002 |
| FR-008 | T003 |
| FR-009 | T004 |

| Finding | Severity | Result |
|---|---|---|
| A backup opens the original for writing, so lock and side files may change | medium | SC-002 speaks of the restore; the assumption names the rest. |

Coverage 9 of 9 requirements. No constitution conflict. No open critical finding.

## Second analysis (2026-12-13, this feature alone)

| Finding | Severity | Result |
|---|---|---|
| FR-009 (transcripts stay out of an archive) has no check through this command | low | The command uses the default of the archive function, which `test_workspace_archive` covers; no option can change it. |
| The identity of a restored song was not stated | medium | Stated in the clarifications; the command prints it. |

Every requirement has a task. No constitution conflict. No open critical finding.

Checked again after the code was written (2026-12-13).

Converge: every requirement is met by the code. Tried by hand: backup, archive, restore of both, every refusal of the spec; the original file kept its bytes. One gap was found and fixed: when a restore failed after it had made the parent folders of the target, these stayed.
The automated tests are written and compiled, not run.

Older ticks read again: CHK004 (state after a failed restore) was not true of the program and is ticked again after the fix in `restore.cpp`; the other ticks are confirmed. Parent folders are now named in the edge cases. The fix is compiled; a disk failure was not tried.
