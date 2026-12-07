# Research: `mg_evidence cleanroom` (MG-953)

## R1 Which compare code the clean room uses

- Decision: MG-910's `compareReport` and `cleanroomMd` (tools/evidence/bundle.h on feat/mg-910-912-evidence-pack).
- Rationale: MG-910 already ports `compare_bundles` and the compare-mode report byte for byte (its FR-005); one copy.
- Alternatives: a second port inside cleanroom.cpp (rejected: two copies of the O7 verdict could drift).

## R2 The below-normal build without `%` in an argument

- Decision: Windows `cmd /c start /belownormal /wait /b cmake --build --preset P -j 8 --target T...`; Linux
  `nice -n 10 cmake --build ...`.
- Rationale: the MG-906 process helper refuses an argument holding `%` on Windows (tools/evidence/proc.h). `start
  /wait` sets cmd's exit code to the child's; implement checks this with a planted failing command
  (`cmake -P <missing file>` under the same wrapper must give a non-zero exit) before relying on it.
- Alternatives: a CreateProcess priority flag in the helper (rejected: a new launch site outside the allowlisted one);
  a batch file (rejected: writes a script into the clean room).

## R3 Which run-all runs inside the clean room

- Decision: registered mode runs `<run>/driver/mg_evidence` built from the commit (copied apart from `<run>/bin` so the
  bin-root holds exactly evidence.py's copy); development mode runs the
  calling executable (`programDir()/mg_evidence`).
- Rationale: evidence.py runs the commit's own evidence.py; the commit's own mg_evidence is the equivalent. Development
  binaries (the slot build) need not hold mg_evidence.
- Alternatives: always the caller (rejected for registered mode: not a rebuild of the commit's pipeline).

## R4 Removing the worktree on every path

- Decision: an RAII scope guard created right after the run folder is made runs `worktree remove --force`, `worktree
  prune`, a recursive delete of `src` if it is still there, a second prune, the empty-folder removal and the after
  state, in evidence.py's order (1435-1446).
- Rationale: evidence.py's `finally`; a C++ exception or early return must not leave a worktree (SC-004).

## R5 The preset lookup (finding F1)

- Decision: keep evidence.py's lookup (the record's `preset` matched against build preset names).
- Rationale: the port must equal the oracle; changing it would be an undeclared difference. The record writes the
  configure preset `windows-msvc` there (evidence.py:3499, 3683), and `named_as` holds `windows-msvc-release`, so after
  MG-769 a registered clean room would stop at configure (exit 5). Reported to the lead with the fix (read `named_as`
  as the build preset, or treat `preset` as the configure preset) for a new MG id after the port.

## R6 Inputs and refusals

- Decision: every path option passes MG-907's `refusedPath` (holdout, backup, registered fixture sets) before any
  process starts; tests use only the MG-791 fixture run folder, planted copies and the MG-795 planted git root. A
  committed fixture that needs holdout path text uses `@HOLDOUT@`, replaced in a temporary copy (MG-960 convention).
- Rationale: checklist 5.1 and the no-peek rule.

## R7 Test registration

- Decision: `evidence.r7_cleanroom` inside `if(Python3_EXECUTABLE AND TARGET mg_evidence AND TARGET midigenesis_ws AND
  TARGET midigenesis_studio_core AND TARGET midigenesis)`; the two governance tests get `--evidence` only under the
  same targets.
- Rationale: run-all's preflight starts the studio CLI (MG-950), absent from the Qt-free core build.
