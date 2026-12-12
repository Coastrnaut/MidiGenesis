# MG-965 wording note (MG-2765)

MG-965 amendment 003 (2026-12-08, about 17:30 EST) says scripts/experiments/studio.py "stays byte-unchanged before
MG-769". That sentence is literally untrue: commit fa57165b3 (2026-12-08 19:03 EST, regen_generated after
C57/C58/C59) changed studio.py before MG-769 passed (2026-12-10T01:25Z, 539659b55). The change is the generated
api block only: optional keyword arguments for `album add-track` (compile_seed, song) and `auto album` (guard).
The call-and-record runtime that amendment 003 protects is unchanged (lines 60-503 unchanged), and so is every
existing call. No FR or SC id of MG-965 changes; this is a wording note (cycle-time rule 4), not a reopen.

Source: research note N1 in docs/lab/round7/baseline-readiness-note.md (R-IDEA-32263, R-IDEA-0043).
