# Feature Specification: MG-1200 slowest default-tier tests: journal kill-point family, kill census, catalog sufficiency

**Feature Branch**: `round8/gate-time-specs` (specs only; implementation waits for MG-1197 to land)

**Created**: 2026-12-10

**Status**: Draft

**Input**: Owner, PM session 19:40 EST: "get the tests rework and stripped down so the build is less than 20 or 25 minutes
again with testing". Gate-time plan step 7 (C:/GIT/MidiGenesis-tmp/gate-time-plan.md) and the prep table
C:/GIT/MidiGenesis-tmp/mg1200-slowest10.md with its build engineer review (2026-12-10 ~20:55, accepted by the lead):
rows #1, #3, #4, #10 (journal family), #2 (kill census) and #5 (catalog sufficiency); rows #6-#9 deferred.
Predecessors MG-1014, MG-1087 (extended tier) and MG-1197 (kill_points_3 serial reason, tests/cli edits).

## Background

After the extended tier leaves the default presets (step 1), the longest default-tier tests set the end of the gate's
test step: a test that starts late stretches the run by its whole length. The six slowest in scope (cost data of the
12-09 gate family, estimates, not measurements):

| Row | Test | Cost (s) | Why it is slow |
|---|---|---|---|
| #1 | governance.r6_journal_kill_points (shard 1/4) | 345 | each shard plants its own root, runs a full reference run, 15 kill-and-resume cycles, then plants a second root and runs a second reference (KPT-005) |
| #3 | governance.r6_journal_kill_points_4 | 216 | as #1 |
| #4 | governance.r6_journal_kill_points_2 | 211 | as #1 |
| #10 | governance.r6_journal_atomic | 90 | its own planting and reference run before its atomic kill cycles |
| #2 | cli.r6_studio_script_kill_census | 241 | 24 songs, ~330 child processes, a fresh song import before every case, all in one test |
| #5 | cli.r6_studio_catalog_sufficiency | 204 | every catalog example run one after another, each through an extra command shell, with a project set up per example |

(governance.r6_journal_kill_points_3, about 170 s, is in the same family; MG-1197 kept it serial with a written reason.)

One product change is included (build engineer review): `mg::platform::runCommand` in the Qt-free core platform layer
becomes safe to call from several threads (FR-017), proven by a new 4-thread test and the existing callers' tests with
unchanged outputs.

The work that repeats in every shard (planting, reference run, second planting) or before every case (song import,
project setup) is done once and copied; long single tests are split into shards that run in parallel. No case, seed,
kill point, song, example or assertion changes.

Names used below:
- **journal reference fixture**: a setup test that plants one template root, runs the reference run once on a copy of
  it, runs KPT-005's independent planting and its reference once, and writes the labels, the reference content root and
  the template for the tests that need them.
- **shard**: one test that runs a fixed part of a family's cases; old names keep their part, new parts get `_N` names.
- **old-to-new map**: a table, shipped in the same commit as a split, naming for every old test the cases it ran before
  (kill points, songs) and the test that runs each of them now.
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

### User Story 1 - Journal kill-point family without repeated plantings and reference runs (Priority: P1)

The lead runs a gate. The journal family plants and runs its reference once (in the journal reference fixture), the
kill-point cases run in 8 parallel shards that each copy the template into their own folder, and
governance.r6_journal_atomic reuses the same fixture. The longest journal test falls from about 345 s to about 150 s
or less.

**Why this priority**: it is the largest single saving (~170 CPU-s) and removes the longest default-tier test.

**Independent Test**: run `ctest -R "governance\.r6_journal_(kill_points|atomic)"`: the fixture runs first, all 8
shards and the atomic test pass, and together they report the same 60 kill points, the same KPT and JAT ids and the
same verdicts as before.

**Acceptance Scenarios**:

1. **Given** a built tree, **When** `ctest -R governance.r6_journal_kill_points_5` runs alone, **Then** CTest runs the
   journal reference fixture first and then the shard (the fixture is pulled in by the filtered run).
2. **Given** the fixture fails (planted reference failure), **When** the family runs, **Then** every dependent test is
   reported "Not Run", ctest exits non-zero and the gate's test step fails.
3. **Given** the 8 shards, **When** their kill points are listed, **Then** the union is the same 60 seeded points as
   before, each exactly once, and the shipped old-to-new map says which new shard runs each point of each old shard.
4. **Given** KPT-005, **When** the fixture runs, **Then** the second independent planting and its reference run are done
   exactly as today and compared to the first reference content root with the same id and message, and a mismatch
   fails the fixture itself (dependents Not Run).
6. **Given** a template and its copy, **When** a shard starts, **Then** the copy's freeze manifest hash and
   `git rev-parse HEAD` equal the template's, or the shard fails KPT-000 / JAT-000 naming the difference.
5. **Given** 8 shards, **When** `ctest -R <journal family> --repeat until-fail:20 -j 24` runs while a build runs beside
   it, **Then** all repetitions pass; otherwise the family keeps 4 shards and only the shared-reference saving.

---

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

### User Story 3 - Catalog sufficiency with a worker pool and no extra shell (Priority: P2)

The catalog sufficiency check starts its commands directly instead of through a command shell, runs examples on a pool
of 4 workers, and sets up the example project once from the catalog recipe and copies it per example.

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
2. **Given** a planted failure per assertion family (KPT-002, KPT-003, KPT-004, KPT-005, JAT-002..007, census
   integrity, census lost version, census partial-in-atomic, catalog EXPECT), **When** the tests run, **Then** each
   fails naming that id or message.
3. **Given** two gates (before and after), **When** their manifests are compared, **Then** the per-test times are
   recorded side by side (MG-1009 data, no estimate reported as measured).

### Edge Cases

- A shard's copy of the template fails (disk full, locked file): the shard fails with its setup id (KPT-000, JAT-000 or
  the census import message); it never falls back to planting its own root silently.
- Two shards run at the same time: each copies into its own unique folder under its own work dir; no file is shared.
- governance.r6_journal_kill_points_3's RUN_SERIAL (MG-1197 reason: kill timing against the live process tree): `_3`
  keeps exactly old shard 3's 15 points and stays the only serial shard, at or under today's ~170 s; `_7` and every
  other shard run in parallel. If `_3` cannot stay at or under ~170 s, its points split into two serial shards of at
  most ~85 s each (`_3` and a new `_9`), with the map updated.
- A planted root contains an absolute .git path (a worktree `.git` file, `objects/info/alternates`) or a freeze check
  that compares modification times: the copy refuses or is fixed before any case; the copy keeps modification times
  (as CMake `file(COPY)` does, not `copy_directory`); if a copy still cannot match, the feature falls back to replanting
  per shard with the shared labels and reference root.
- The 8-shard proof is flaky (a kill point missed under load): fall back to 4 shards with the same names as today,
  keep the shared fixture, record the failed proof run in the evidence.
- A song has no partial state in its per-line baseline: the shard holding it fails the sensitivity check (as the old
  test would have, if no other song had one); the prep note says every song has one, the plan confirms it from the
  current report.
- A catalog example writes into the copied project: each example has its own copy, so nothing leaks to the next one.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A journal reference fixture test (FIXTURES_SETUP) MUST plant the template root once, run the reference
  run on a copy of it, and write the reference labels, the reference content root and the template for its dependents.
- **FR-002**: The fixture MUST run KPT-005 exactly as today: a second independent planting, its own reference run, and
  the comparison of the two reference content roots, with the same id and message; a failed comparison MUST fail the
  fixture test itself (so its dependents are Not Run). It records the verdict; shards only read and print it.
- **FR-003**: Every kill-point shard and governance.r6_journal_atomic MUST declare FIXTURES_REQUIRED on the fixture, so a
  filtered run pulls the fixture in, and MUST copy the template into its own unique folder before any case. The copy
  MUST keep file modification times, MUST be refused when the template holds an absolute .git path (worktree `.git`
  file, `objects/info/alternates`), and MUST be proven before any case: the freeze manifest hash and
  `git rev-parse HEAD` of copy and template are equal, else KPT-000 / JAT-000 naming the difference.
- **FR-004**: The kill-point family MUST run as 8 shards: `_3` runs exactly old shard 3's 15 points (list indexes i with
  i mod 4 = 2, today's `--shard 3/4`); the other 45 points are dealt in list order to governance.r6_journal_kill_points,
  `_2`, `_4`, `_5`, `_6`, `_7`, `_8`; the 60 seeded points, the forced first point of each kind, the seeds 1..56 and the
  KPT-001..004 assertions MUST NOT change.
- **FR-005**: The 8-shard layout MUST be accepted only after `ctest -R <journal family> --repeat until-fail:20 -j 24`
  passes while a build runs beside it; otherwise the family MUST stay at 4 shards (names and point lists as today) with
  the fixture saving only.
- **FR-006**: Only `_3` MUST keep RUN_SERIAL, with MG-1197's written reason, at or under today's ~170 s; every other
  shard (including `_7`) MUST run in parallel. If `_3` exceeds ~170 s, its points MUST split into two serial shards of at
  most ~85 s each (`_3`, `_9`). PROCESSORS 2, TIMEOUT 3600 and the pass expression MUST stay on every shard.
- **FR-007**: governance.r6_journal_atomic MUST use the fixture's template, labels and reference root instead of its own
  planting and reference, with JAT-001..007 unchanged.
- **FR-008**: The kill census MUST import each song once into a per-song template folder and copy it before each case,
  and MUST prove (once per song, in the test) that the copy inspects equal to a fresh import.
- **FR-009**: The kill census MUST run as 4 shards of 6 songs (`--songs A-B`): the old name runs songs 1-6, new
  `_2`, `_3`, `_4` run 7-12, 13-18, 19-24, each with its own work dir and report; seeds, cases, counts and the per-shard
  sensitivity check as described in User Story 2; the child program stays as today.
- **FR-010**: The catalog sufficiency check MUST start commands directly (no command shell) except for the examples that
  depend on the shell's quoting, which keep the shell path. An example depends on the shell's quoting when any of its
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
- **FR-014**: For each assertion family named in User Story 4, a planted failure MUST still fail with its id or
  message, shown by temporary mutation runs recorded in `evidence/planted.md` (patch, failing output, restored green
  run); no test-only switch is added.
- **FR-015**: No timeout, sleep that is an assertion (kill windows, probe windows) or retry MUST change; no fixture
  content or hash MUST change; Windows outputs stay byte-identical. Tests stop only child processes they started, by
  their own recorded process ids.
- **FR-016**: Rows #6-#9 of the prep table (theory_fixtures_manifest, runner_failure_standins, repo_check_helpers,
  reproduce_tracks) and the journal_resume/torn_record reuse of the fixture are out of scope (deferred until the
  post-step-1 gate's cost data shows them on the tail).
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

- **Journal reference fixture**: setup test plus its output folder (template root, labels file, reference root, KPT-005
  verdict).
- **Shard**: test name, part (K/N or song range), work dir.
- **Old-to-new map**: old test, old case list, new test per case.
- **Audit row**: test, change, reason, replacement (OD-R8-15).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The longest test of the journal family takes at most 150 s in the after gate (from 345 s); the family's
  summed test time falls by at least 150 s.
- **SC-002**: The kill census's longest shard takes at most 70 s (from 241 s); catalog sufficiency at most 90 s
  (from 204 s).
- Times for SC-001 and SC-002 are read from the before and after gates' manifests and test logs (MG-1009 data); a missed
  bound is reported with the measured numbers and does not by itself undo a correct change.
- **SC-003**: 100% of the old cases run after the change: 60 of 60 kill points, 24 of 24 songs with all their cases,
  every catalog example; the summed counts equal the old counts.
- **SC-004**: 100% of the planted failures in User Story 4 fail.
- **SC-005**: 20 of 20 repetitions pass for the chosen shard layout at -j 24 under build load.
- **SC-006**: Every changed or added test has one audit row and every split one map (count of maps = count of split
  tests).
- **SC-007**: governance/docs tests and the tier checks pass; the registered test list changes only by the added names
  (fixture, `_5`..`_8`, census `_2`..`_4`, `core.platform_run_command_threads`; `_9` only if `_3` is split; under the
  4-shard fallback no `_5`..`_8`).
- **SC-009**: The serial chain at the gate loses the two CLI tests and test_review_hub (or each keeps RUN_SERIAL with an
  observed failure written down); the ×20 logs are in evidence/repeat-20-serial.md.
- **SC-008**: Exactly one journal shard is RUN_SERIAL (or two of at most ~85 s each after a split), and `_3`'s measured
  time in the after gate is at or under ~170 s.

## Assumptions

- The base is c4d4ae694 (MG-1197 branch): it carries MG-1014/1087's tiers and MG-1197's kill_points_3 reason.
  Implementation starts after MG-1197 lands (journal family after its kill_points_3 edit; #2/#5 after its
  tests/cli/CMakeLists.txt edit) and re-ranks from the first post-step-1 gate's cost data before starting.
- A planted root can be copied and still run: the fixture's reference runs on a copy and every copy is proven by its
  freeze manifest hash and HEAD; if a copy cannot match, the feature falls back to replanting per shard with the shared
  reference labels only.
- tests/r6/experiments.cmake and tests/r6/hb are also in MG-1198's area (RUN_SERIAL part b): whichever of MG-1198 and
  MG-1200 lands first merges first, and the other merges main before its final tests (build engineer review).
- FR-017 changes product code in the Qt-free core platform layer (src/platform/platform.cpp,
  include/midigenesis/core/platform.h); governance.qt_free_core and the mg_core link check stay unchanged.
- Tooling stays C++ and CMake; no Python is added. Before/after times come from gate manifests (MG-1009).
