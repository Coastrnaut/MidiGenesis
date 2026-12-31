# Quickstart: validate program reading v2 (MG-4724)

Run from the build slot root (agent rules: build and test through the token wrapper).

## 0 Pin today's output (before any product change)

Build `mg_core_tests` on the unchanged base with the new `program_v2_check` (case `pin` prints the SHA-256 values of
data-model.md "Pinned v1 output"); paste them into the test as constants and commit. From then on `v1_pinned` compares
with today's build, not with itself.

## 1 Build the touched targets

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release --target mg_core_tests midigenesis midigenesis_ws
```

## 2 Feature tests (synthetic only)

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- ctest --preset agent-ninja-release -R "program_v2|role_reading_flag|song_open|open_notes|mg4177" -j 8
```

Expected: causes a-d are bass with program 33 under `program_v2` and not a bass by program under `program_v1`; the
pinned v1 and names_v2 hashes match; edges pass; the no-bass file gives today's text under v1/names_v2 and the v2 text
under v2; the flag accepts the two values and refuses others. Deleting the v2 branch turns `causes` red (check once by
hand before join).

## 3 Area tests

`ctest -R "^(midi|cli)\."` and the MIDI import suites (cycle-time rule 2), then the product guards because tests/ and
CMake change.

## 4 One-off smoke check over the 183 factory songs (not a committed test, not evidence for v2)

- Input: `C:/GIT/MidiGenesis-tmp/research-r/R261/r261-songs.tsv` (read in place).
- Output folder: `C:/GIT/MidiGenesis-tmp/mg4724-smoke/<commit>/` (outside the repo).
- For each song, under each reading: the per-part roles from the import (`midigenesis_ws import SONG --into <tmp dir>
  --role-reading ... --json` if its JSON lists the parts' roles; otherwise the parts' roles read back from the imported
  workspace; name the source used in smoke.md), and `midigenesis analyze --all --json --role-reading ... SONG` for metrics.
- Compare per song: import roles and every metric value. Expected 0 differences (none of the files holds a program
  change). A role change on a part whose track name gives a role other than drums under the MG-4177 track-name rule
  (the `names_v2` rule) is a failure.
- Commit only `specs/4724-mg-4724-import-program-in-force/smoke.md` (data-model.md "Smoke record").

## 5 Hand-off to research (not a task here)

Once a drop with this feature exists, research reruns its Lakh counts under `program_v2` (the real-file evidence,
including the pickup-note limit) and, separately, recomputes a candidate CHART profile beside the current lock (decision
271: replaces the lock only after section 9 and the damage check pass).
