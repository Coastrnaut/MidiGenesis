# Feature Specification: MG-1200 slowest default-tier tests: journal kill-point family, kill census, catalog sufficiency

**Feature Branch**: `round8/gate-time-specs` (specs only; implementation waits for MG-1197 to land)

**Created**: 2026-12-10

**Status**: Draft

**Input**: Owner, PM session 19:40 EST: "get the tests rework and stripped down so the build is less than 20 or 25 minutes
again with testing". Gate-time plan step 7 (C:/GIT/MidiGenesis-tmp/gate-time-plan.md) and the prep table
C:/GIT/MidiGenesis-tmp/mg1200-slowest10.md with its build engineer review (2026-12-10 ~20:55, accepted by the lead):
rows #1, #3, #4, #10 (journal family), #2 (kill census) and #5 (catalog sufficiency); rows #6-#9 deferred.
Predecessors MG-1014, MG-1087 (extended tier) and MG-1197 (kill_points_3 serial reason, tests/cli edits).

## Scope amendment 2026-12-21 (lead decision, reversible)

**The journal family is out of scope.** The owner-approved phase 2 slim-down retired it in cf1b87619f ("Phase 2 D3: retire
historical checks and isolate registered-run self-tests from ordinary CI", 2026-12-15): governance.r6_journal_reference,
governance.r6_journal_kill_points (all 8 shards) and governance.r6_journal_atomic are registered in no CMake file and are
not in the test list. Checked on 2026-12-21: `git grep` finds the names in CMake only in one comment of
tests/r6/experiments.cmake, and `ctest -N` lists none of them. Their sources stay in tests/r6/pipeline/resume but no
target compiles them. The parent dd7b02569e holds the last registrations.

Removed: User Story 1, FR-001 to FR-007, SC-001, SC-005, SC-008, the journal parts of User Story 4, FR-013, FR-014,
FR-016, SC-003, SC-004 and SC-007, and the journal edge cases and assumptions. The numbers are not used again. The
journal change was built and measured before the family was retired (43c1f1a30f, evidence/journal-family-run1.txt); its
planted failures (KPT-002 to KPT-005, JAT-002 to JAT-007, the reference run and a copied HEAD) were never run and are
claimed nowhere. If the family is registered again, this scope and its planted failures come back with it.

In scope: the kill census (User Story 2), the catalog check (User Story 3), the proof for both (User Story 4), the
thread-safe runCommand (FR-017, FR-018) and the three serial tests (FR-019, FR-020). The Clarifications of 2026-12-10
about the journal family are kept as history only.

## Background

After the extended tier leaves the default presets (step 1), the longest default-tier tests set the end of the gate's
test step: a test that starts late stretches the run by its whole length. The six slowest first chosen (cost data of the
12-09 gate family, estimates, not measurements; the four journal rows left the scope on 2026-12-21, see above):

| Row | Test | Cost (s) | Why it is slow |
|---|---|---|---|
| #1 | governance.r6_journal_kill_points (shard 1/4) | 345 | each shard plants its own root, runs a full reference run, 15 kill-and-resume cycles, then plants a second root and runs a second reference (KPT-005) |
| #3 | governance.r6_journal_kill_points_4 | 216 | as #1 |
| #4 | governance.r6_journal_kill_points_2 | 211 | as #1 |
| #10 | governance.r6_journal_atomic | 90 | its own planting and reference run before its atomic kill cycles |
| #2 | cli.r6_studio_script_kill_census | 241 | 24 songs, ~330 child processes, a fresh song import before every case, all in one test |
| #5 | cli.r6_studio_catalog_sufficiency | 204 | every catalog example run one after another, each through an extra command shell, with a project set up per example |

One product change is included (build engineer review): `mg::platform::runCommand` in the Qt-free core platform layer
becomes safe to call from several threads (FR-017), proven by a new 4-thread test and the existing callers' tests with
unchanged outputs.

The work that repeats before every case (song import, project setup) is done once and copied; the kill census is split into
shards that run in parallel. No case, seed, song, example or assertion changes.

Names used below:
- **shard**: one test that runs a fixed part of a family's cases; old names keep their part, new parts get `_N` names.
- **old-to-new map**: a table, shipped in the same commit as a split, naming for every old test the cases it ran before
  (songs) and the test that runs each of them now.
- **OD-R8-15 audit row**: one row per changed test (test, change, reason, replacement), the record format of the
  every-test audit (MG-1163).

## Clarifications

### Session 2026-12-10

- Q: Does KPT-005 (the second independent planting) run once in the shared fixture or once in every shard? → A: once,
  in the journal reference fixture, with the same planting, reference run, id and message (lead default; the per-shard
  repetition was 8 identical plantings of the same inputs). Who fails on a bad verdict is set by the review below.
- Q: Which shards keep RUN_SERIAL after the split into 8? → A: superseded by the build engineer review below (the first
  answer, `_3` and `_7` both serial, is withdrawn).
- Q: Where do the old-to-new maps and the OD-R8-15 audit rows live? → A: in the feature folder,
  `evidence/test-name-map.md` and `evidence/od-r8-15-rows.md`, committed in the same commit as each split, plus a
  one-line pointer comment at each changed registration; MG-1163 takes the rows over (lead default).
- Q: How are the planted failures produced for the proof? → A: by temporary mutation runs in the agent's slot (one
  patched build per assertion family), with the patch, the failing output and the restored green run recorded in
  `evidence/planted.md`; no test-only switch is added to the tests or the product (lead default).
- Q: Is the census check that a copied template equals a fresh import part of every run, or a one-time proof? → A:
  part of every run, once per song (one extra import per song against eleven removed), so a future copy problem fails
  the test instead of passing silently (lead default).
- Q: What did the build engineer's review of this spec change? → A: review of 2026-12-10, relayed by the lead, quoted:
  "The setup test itself fails on a bad KPT-005 verdict; the shards only read it. Don't make two RUN_SERIAL shards. Put
  all timing-sensitive points in _3 only, kept at or under today's ~170 s, and keep _7 parallel. If they can't be
  combined, cap each serial shard at ~85 s. Prove the planted-root copy by matching the freeze manifest hash and
  `git rev-parse HEAD` between template and copy. Watch for absolute .git paths (worktrees, alternates) and any freeze
  check based on mtime; use file(COPY), which keeps mtimes, not copy_directory. The fallback is replanting. Make
  runCommand thread-safe: it must never set process-wide state (current directory, SetEnvironmentVariable or putenv,
  SetErrorMode at call time); pass cwd and env through CreateProcess. Add a 4-thread test that runs commands with
  different cwd and env and checks each child saw its own. Order with MG-1198: whichever of MG-1198 and MG-1200 lands
  first merges first, and the other merges main before its final tests." Applied in FR-002, FR-003, FR-004, FR-006,
  FR-017, FR-018, the edge cases and the assumptions. The timing-sensitive points are old shard 3's 15 points (the only
  shard that failed under load, MG-1197 reason).
- Q: The build engineer's review (relayed by the lead, 2026-12-10) adds the two big serial CLI tests and test_review_hub.
  What changes? → A: (1) cli.r6_studio_client_cli_parity (~293 s at the gate) and cli.r6_operator_authored_replay
  (~213 s) are RUN_SERIAL with the written reason "CPU contention"; each writes only below its own WORK folder. MG-1200
  turns that reason into per-test isolation (own TEMP/TMP root under the build folder, own WORK, no shared file, port,
  registry key or settings) and drops RUN_SERIAL, so they run beside the rest; names unchanged, no split. Each is
  proven with `--repeat until-fail:20 -j 24` beside its neighbours; one still flaky stays RUN_SERIAL with the observed
  reason (FR-019). (2) test_review_hub went back to RUN_SERIAL for a focus bug fixed in 37ce968cf (cherry-picked here;
  it reaches main with G-R8-1); with the fix it is re-proven ×20 under the qt-offscreen lock beside the parallel suite
  and moved back to RESOURCE_LOCK qt-offscreen if clean (FR-020). Order: MG-1199, then the journal items, then these.
- Q: FR-017 names CreateProcess. Is a shell prefix acceptable? → A: Lead decision (reversible): runCommand keeps its
  existing shell pipe (so every caller's exit codes and output bytes stay identical) and gives the working directory
  and environment overrides to that child shell as a `cd /d "<dir>" && set "N=V" &&` prefix (POSIX: `cd "<dir>" && env
  "N=V"`). This process's current directory and environment are never changed, which is what FR-017 protects; the
  4-thread test (FR-018) proves it.
- Q: With runCommand keeping its shell pipe, how is FR-010's "no command shell" met? → A: Lead decision (reversible,
  2026-12-11): it is not met in this feature. The catalog check starts quotable examples through runCommand (the
  thread-safe seam) and the shell examples (`shell examples: N`, the JSON `--params` arguments) through the old _popen
  path, but runCommand itself still starts the platform shell, so no shell start is saved. The time saved comes from
  the 4-worker pool and the one project template (FR-011, FR-012). Starting children without the shell (CreateProcessW
  with its own pipes, posix_spawn elsewhere) is left to a follow-up id, since it changes the process seam every caller
  uses.

## User Scenarios & Testing *(mandatory)*

### User Story 2 - Kill census in 4 song shards with one import per song (Priority: P2)

The kill census imports each song once into a template folder and copies it before each case instead of re-importing,
and runs as 4 shards of 6 songs each.

**Independent Test**: run `ctest -R cli.r6_studio_script_kill_census`: the 4 shards pass and their summed counts
(atomic runs, kills, planted failures, reruns, per-line runs, integrity errors, lost versions) equal the old single
test's counts on the same commit.

**Acceptance Scenarios**:

1. **Given** the old test name, **When** it runs, **Then** it runs songs 1-6; `_2`, `_3`, `_4` run songs 7-12, 13-18,
   19-24, with the same per-song seeds (20261203 + song number).
2. **Given** each shard, **When** it ends, **Then** it applies the sensitivity check (at least one partial state in the
   per-line baseline) to its own songs.
3. **Given** a copied template, **When** a case starts, **Then** the workspace it inspects is equal (integrity, revision
   set, main content) to a fresh import of the same song.
4. **Given** the children, **When** they run, **Then** they are still the same test-runner program as today (the
   helper-executable swap is out of scope).

---

### User Story 3 - Catalog sufficiency with a worker pool (Priority: P2)

The catalog sufficiency check runs its examples on a pool of 4 workers through the thread-safe runCommand, and sets up the
example project once from the catalog recipe and copies it per example.

**Independent Test**: run `ctest -R cli.r6_studio_catalog_sufficiency`: it passes with the same example, invalid-input
and ablation counts and the same EXPECT lines as before.

**Acceptance Scenarios**:

1. **Given** an example whose arguments depend on the command shell's quoting, **When** it runs, **Then** it still runs
   through the shell exactly as today (listed by name in the plan).
2. **Given** examples that use the shared test key ring or its scratch ledger, **When** the pool runs, **Then** they run
   one after another on one worker, never beside each other.
3. **Given** the pool, **When** examples finish in any order, **Then** each example keeps the folder name and number it
   had before (numbers assigned before dispatch) and the printed summary lines are identical.
4. **Given** 4 threads starting commands at once with different working directories and environment values, **When**
   each child reports its working directory and the value it saw, **Then** every child saw its own, and the parent's
   working directory and environment are unchanged (new test `core.platform_run_command_threads`).

---

### User Story 4 - Proof and record for every changed test (Priority: P1)

Research and the lead can check that no coverage was lost: every changed test has an OD-R8-15 audit row, every split
ships its old-to-new map, and a planted failure for each assertion family still fails.

**Independent Test**: read the map and audit rows in the feature's evidence; run the planted-failure set: every planted
case fails with its expected id.

**Acceptance Scenarios**:

1. **Given** the commit that splits a test, **When** it is read, **Then** it contains the old-to-new map for that test.
2. **Given** a planted failure per assertion family (census integrity, census lost version, census partial-in-atomic,
   census copy differs from import, catalog EXPECT), **When** the tests run, **Then** each fails naming that message.
3. **Given** two gates (before and after), **When** their manifests are compared, **Then** the per-test times are
   recorded side by side (MG-1009 data, no estimate reported as measured).

### Edge Cases

- A shard's copy of a song template fails (disk full, locked file): the shard fails with the census import message.
- Two shards run at the same time: each copies into its own unique folder under its own work dir; no file is shared.
- A song has no partial state in its per-line baseline: the shard holding it fails the sensitivity check (as the old
  test would have, if no other song had one); the prep note says every song has one, the plan confirms it from the
  current report.
- A catalog example writes into the copied project: each example has its own copy, so nothing leaks to the next one.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001 to FR-007**: Removed (scope amendment 2026-12-21, journal family).
- **FR-008**: The kill census MUST import each song once into a per-song template folder and copy it before each case,
  and MUST prove (once per song, in the test) that the copy inspects equal to a fresh import.
- **FR-009**: The kill census MUST run as 4 shards of 6 songs (`--songs A-B`): the old name runs songs 1-6, new
  `_2`, `_3`, `_4` run 7-12, 13-18, 19-24, each with its own work dir and report; seeds, cases, counts and the per-shard
  sensitivity check as described in User Story 2; the child program stays as today.
- **FR-010**: The catalog sufficiency check MUST start commands through `mg::platform::runCommand`, except the examples that
  depend on the shell's quoting, which keep the old `_popen` path. runCommand still starts the platform shell itself, so
  no shell start is saved; starting children without a shell is a follow-up id (lead decision 2026-12-11, Clarifications;
  text aligned 2026-12-21). An example depends on the shell's quoting when any of its
  arguments contains one of `% ^ & | < > ! "` or the direct start refuses an argument as unquotable; the test prints the
  count and names of these examples (`shell examples: N`), recorded in the evidence.
- **FR-011**: The catalog sufficiency check MUST run examples on at most 4 workers (within the 4-helper-process rule),
  with example numbers and folders assigned before dispatch, and with every example that touches the test key ring or
  its ledger on one serial lane.
- **FR-012**: The catalog sufficiency check MUST set up the `{project}` project once from the catalog recipe into a
  template and copy it per example, with the same examples, counts and EXPECT lines.
- **FR-013**: Every split MUST ship its old-to-new map in the same commit, and every changed test MUST get an OD-R8-15
  audit row (test, change, reason, replacement) in `evidence/test-name-map.md` and `evidence/od-r8-15-rows.md` of this
  feature folder, with a one-line pointer comment at each changed registration; MG-1163 takes the rows over.
- **FR-014**: For each census and catalog assertion family named in User Story 4, a planted failure MUST still fail with its id or
  message, shown by temporary mutation runs recorded in `evidence/planted.md` (patch, failing output, restored green
  run); no test-only switch is added.
- **FR-015**: No timeout, sleep that is an assertion (kill windows, probe windows) or retry MUST change; no fixture
  content or hash MUST change; Windows outputs stay byte-identical. Tests stop only child processes they started, by
  their own recorded process ids.
- **FR-016**: Rows #6-#9 of the prep table (theory_fixtures_manifest, runner_failure_standins, repo_check_helpers,
  reproduce_tracks) are out of scope (deferred until the post-step-1 gate's cost data shows them on the tail). The
  journal family is out of scope (scope amendment 2026-12-21).
- **FR-017**: `mg::platform::runCommand` MUST NOT change process-wide state during a call (no current-directory switch,
  no SetEnvironmentVariable/putenv, no SetErrorMode at call time): the working directory and any environment overrides
  MUST be passed to the child at creation (CreateProcess on Windows; the POSIX spawn equivalent elsewhere). Existing
  callers MUST see the same exit codes and output bytes as today.
- **FR-018**: A new test `core.platform_run_command_threads` MUST start commands from 4 threads at once, each with its
  own working directory and environment value, and MUST fail unless every child saw its own and the parent's working
  directory and environment are unchanged afterwards.
- **FR-019**: cli.r6_studio_client_cli_parity and cli.r6_operator_authored_replay MUST each run with their own temporary
  root (TEMP/TMP/TMPDIR under the build folder) besides their own WORK, and MUST NOT be RUN_SERIAL once
  `ctest -R <both> --repeat until-fail:20 -j 24` passes beside the parallel suite; a test that fails that proof stays
  RUN_SERIAL with the observed failure written as its reason. Names stay unchanged.
- **FR-020**: test_review_hub MUST be moved from RUN_SERIAL back to RESOURCE_LOCK qt-offscreen only after 20 clean runs
  with the 37ce968cf fix under that lock beside the parallel suite; otherwise it stays RUN_SERIAL with the observed reason.

### Key Entities

- **Shard**: test name, part (K/N or song range), work dir.
- **Old-to-new map**: old test, old case list, new test per case.
- **Audit row**: test, change, reason, replacement (OD-R8-15).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Removed (scope amendment 2026-12-21, journal family).
- **SC-002**: The kill census's longest shard takes at most 70 s (from 241 s); catalog sufficiency at most 90 s
  (from 204 s).
- Times for SC-002 are read from the before and after gates' manifests and test logs (MG-1009 data); a missed
  bound is reported with the measured numbers and does not by itself undo a correct change.
- **SC-002 result (three gates of 2026-12-20, evidence/timing.md): both bounds are missed.** The census shards take 68 to
  120 s; the longest shard of each gate takes 75, 83 and 120 s, against 70 s. The catalog check takes 108 s, against 90 s.
- **SC-003**: 100% of the old cases run after the change: 24 of 24 songs with all their cases,
  every catalog example; the summed counts equal the old counts.
- **SC-004**: 100% of the planted failures in User Story 4 fail (5 of 5: four census, one catalog).
- **SC-005**: Removed (scope amendment 2026-12-21; it was the journal shard layout's repetition proof).
- **SC-006**: Every changed or added test has one audit row and every split one map (count of maps = count of split
  tests).
- **SC-007**: governance/docs tests and the tier checks pass; the registered test list changes only by the added names
  (census `_2`..`_4`, `core.platform_run_command_threads`).
- **SC-009**: The serial chain at the gate loses the two CLI tests and test_review_hub (or each keeps RUN_SERIAL with an
  observed failure written down); the ×20 logs are in evidence/repeat-20-serial.md.
- **SC-008**: Removed (scope amendment 2026-12-21, journal family).

## Assumptions

- The base is c4d4ae694 (MG-1197 branch): it carries MG-1014/1087's tiers. Implementation starts after MG-1197 lands
  (after its tests/cli/CMakeLists.txt edit) and re-ranks from the first post-step-1 gate's cost data before starting.
- MG-1198 also edits test registrations: whichever of MG-1198 and MG-1200 lands first merges first, and the other merges
  main before its final tests (build engineer review).
- FR-017 changes product code in the Qt-free core platform layer (src/platform/platform.cpp,
  include/midigenesis/core/platform.h); governance.qt_free_core and the mg_core link check stay unchanged.
- Tooling stays C++ and CMake; no Python is added. Before/after times come from gate manifests (MG-1009).
