# Converge: MG-4161 (speckit-converge, 2026-12-22, by reading at 337b148677, after the merge of combo/slot7-recheck 7bc02b7c97)

Outcome: three tasks appended (T010-T012, Phase 6). Checked 6 FR, 3 SC, the acceptance scenarios of US1-US3, the plan's
touch-points and constitution I-VII. Judged by reading; no script. Not yet built or run: the build moved to a77's
integration tree (integ/w1-batch-q-try).
The merge of 7bc02b7c97 brought MG-4159 (whole merge names what it drops), which rewrote the merge side in
src/workspace/selective_merge.cpp: a whole-song merge now takes chords and sections like notes, names every chord,
section and constraint left outside its scope, and takes or names every song setting by one rule. This branch's own
merge changes were dropped for MG-4159's (same names); the diff's settings now follow MG-4159's rule.
X = tests/cli/studio/branch/mg4161_branch_diff_check.cpp.

| Item | Met by (code) | Assertion read | Gap |
|------|---------------|----------------|-----|
| FR-001 | src/workspace/version_diff.cpp:55-63 (`sameContent`), :216-231 (pairing, removed in number order); include/midigenesis/workspace/version_diff.h:94-95; src/cli/studio/studio_branch.cpp:200 | X:202 renumbered 1; X:203 the repitched one stays removed 1, added 1; X:208 summary "Renumbered: 1."; X:220 the pair has two numbers | not run (T012) |
| FR-002 | version_diff.cpp:51 (`releaseOf`, 0 = 64), :72 | X:204 one changed note; X:218 its fields name release_velocity; X:225 0 -> 64 gives an empty diff | not run |
| FR-003 | version_diff.cpp:310-325 (every stored entry but engine records, preview sounds, region locks, merge numbers, plan copy, project id) | X:207 one song change; X:219 it is `setting:pad_bass_guard` | **partial**: the code lists every setting by MG-4159's rule, the FR names two (T010) |
| FR-004 | selective_merge.cpp:771-811 (MG-4159: `wholeSong`, `outsideScope` for chords, sections, constraints) | X:262 a bars 1-4 merge names `section:4=outside_scope` and takes `chord:0` | not run |
| FR-005 | selective_merge.cpp:826 (`takeWhole`, outside_scope unless whole song), :869-886 (settings) | X:243 the whole-song merge takes `setting:pad_bass_guard` | not run |
| FR-006 | version_diff.cpp:156 (`empty()` counts renumbered) | X:227 identical versions empty; X:225 the 64 copy empty | not run |
| SC-001 | as FR-001..003 | X:202-208 | not run |
| SC-002 | as FR-004, FR-005 | X:242 note items = added + removed + modified + moved + 2 x renumbered; X:243 setting taken; X:244-245 the whole-song merge takes chord:0 and section:4; X:249 each counted chord and section is taken or left out | **contradicts** the SC's words "names the chord and the section as left out": since MG-4159 the whole-song merge takes them (T010) |
| SC-003 | no existing assertion changed by this branch | existing tests: `^core\.r6_studio_branch$`, `^core\.workspace_(version_diff|selective_merge)`, `^workspace\.` | not run; risk: diffs whose versions differ in another stored entry now list `setting:<key>` (T012 watches it) |
| US1-US3 acceptance | as above | as above | as above |
| Constitution I | version_diff.cpp is mg_workspace, Qt-free (no Qt include) | by reading | none |

Planted faults (T012): comparison by number only, no release_velocity field, no setting compare in the diff, the
whole-song branch of MG-4159 (`wholeSong` false), no outside-scope naming.

## Addendum 2026-12-22: self-move in the renumbering step (lead, from the Mac)

- `src/workspace/version_diff.cpp` (renumbering block of diffEnvelopes): `d.notes[keep++] = std::move(d.notes[i])` with
  keep == i moved a change onto itself and emptied its fields on libc++ (Mac). Now the kept changes go into a new list.
  Searched the rest of this id's code (`git diff fb5dd0b012..HEAD -- src include`) and all of src for the same indexed
  self-move: none left. Windows does not show it (see spec, Assumptions); the Mac run of
  core.workspace_version_diff_standalone and backlog.r8_208.ac01 is the check. Not built here (second shared round).
