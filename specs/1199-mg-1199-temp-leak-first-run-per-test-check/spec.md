# Feature Specification: MG-1199 temp_leak first-run per-test check

**Feature Branch**: `round8/gate-time-specs` (specs only; implementation waits for MG-1197 to land)

**Created**: 2026-12-10

**Status**: Draft

**Input**: Owner, PM session 19:40 EST: "get the tests rework and stripped down so the build is less than 20 or 25 minutes
again with testing". Gate-time plan step 2 (C:/GIT/MidiGenesis-tmp/gate-time-plan.md) and review item 6 of
C:/GIT/MidiGenesis-tmp/mg1200-slowest10.md (build engineer review, accepted by the lead). Predecessors MG-1014 and
MG-1087 (extended tier).

## Background

`governance.temp_leak` (chores C11, C31, C49) proves that a set of 18 tests that used to leak files into the temporary
folder no longer do. It does that by running all 18 tests a second time, one after another, against a private empty
temporary folder and counting what is left. Those 18 tests also run in the normal suite, so the gate runs them twice;
the second, sequential run makes `governance.temp_leak` the longest test of the default tier (343 s in gate
MG-769/20261210T001944Z, 251 s in the cost data). One of the 18, `research.r6_e51`, belongs to the extended tier since
MG-1014/1087 step 1 and does not run in a default gate at all, yet `governance.temp_leak` still re-runs it (~26 s).

MG-1034 already gives parameterized tests their own temporary folder under `<build>/test-temp/<test name>`, emptied
before the run by the setup test `governance.r8_test_temp_reset`. This feature applies the same idea to the 18 subject
tests: each subject runs once, in the normal suite, with its own temporary folder, and the leak check reads those
folders after the subjects finished instead of running the subjects again.

Names used below:
- **subject**: one of the tests on the temp_leak list in tests/governance/CMakeLists.txt (`_mg_temp_leak_tests`).
- **per-test temporary root**: the folder `<build>/test-temp/lNN` (NN the subject's place in the default list; `e01`
  for research.r6_e51), recorded in `<build>/temp-leak/<subject>.root`, that TEMP, TMP and TMPDIR point to while that
  subject runs.
- **leftover**: any file or folder found in a per-test temporary root after its subject finished, except the one
  documented exception that the current check also does not count (mg_ledger's git-answer cache file for the checkout).
- **default list / extended list**: the subjects checked in a default-tier run / only in an extended-tier run.

## Clarifications

### Session 2026-12-10

- Q: How does the leak check know that a subject actually ran in this ctest invocation, so that a filtered run is not
  judged on empty folders? → A: superseded by the build engineer review below (the first answer, CTest's
  LastTest.log, is withdrawn).
- Q: Where do the leftovers of a failing run go before the folders are emptied again? → A: the check copies the list
  of leftovers (relative path, size, modification time) into `<build>/temp_leak/leftovers.txt` and keeps the leftover
  files themselves in place; only the next run's setup empties the per-test roots (lead default).
- Q: How is research.r6_e51 checked when it leaves the default list? → A: a second check test,
  `governance.temp_leak_extended`, labelled tier_extended, with the same logic and research.r6_e51 as its only subject;
  it runs under `-DGATE_EXTENDED=ON` and the `*-tier-extended` presets (lead default).
- Q: Must the check also look outside the per-test roots (for example the real %TEMP%) for leftovers? → A: no; TEMP,
  TMP and TMPDIR redirect each subject into its root, which is what today's private-folder check covers too; a write to a
  hard-coded path outside TEMP is out of scope, as today (lead default).
- Q: Which signal tells the check that a subject ran? → A: build engineer review (2026-12-10, relayed by the lead):
  "Drop the LastTest.log signal. It's buffered, concurrent ctest runs share it, and repeat-until-pass writes into it.
  Each subject writes a "ran" stamp through MG-1034's per-test temp helper at `<build>/temp-leak/<test>.ran`, carrying
  a run id or timestamp. temp_leak treats a stamp older than its own start as absent and re-runs that subject. DEPENDS
  only orders the tests." Lead reading (reversible): every subject finishes before the check starts, so "its own
  start" is read as the start of the check's invocation, marked by `governance.r8_test_temp_reset` writing
  `<build>/temp-leak/invocation.start` (run id and UTC time); a stamp written before that marker counts as absent.

- Q: What is the per-test root's folder name? → A: lead decision at implement (2026-12-11, reversible): `<build>/test-temp/lNN`
  (NN = the subject's place in the default list, 01..17; `e01` for research.r6_e51) instead of the full test name,
  because the full name made planted trees inside governance.r6_repo_check_helpers' root pass Windows' 260-character
  path limit (8 self-test cases failed); `lNN` has the length of the old private folder `temp_leak/tmp`. The name is
  written to `<build>/temp-leak/<subject>.root`, and the check reads each root from the subject's registered TEMP.

### Session 2026-12-23

- Q: Which name does FR-001 give the per-test root, now that the implement-time answer above chose `lNN`? → A: The
  independent reader's repair (reader aa4d, requirements.md R06): FR-001, the names list and the contract say "its own
  per-test temporary root <build>/test-temp/lNN (NN its place in the default list; e01 for research.r6_e51), recorded
  in <build>/temp-leak/<subject>.root"; `<build>/test-temp/<subject name>` is no longer used anywhere in this spec.
  "Per-test temporary root" below means this folder.
- Q: How is a subject's command wrapped, given that add_test cannot change a command after registration? → A: lead
  decision at implement: each of the 18 registrations calls `mg_test_stamp_command(<test> <var> <command>...)` (tests/cmake/
  MidiGenesisParamTests.cmake) before `add_test(NAME <test> COMMAND ${<var>})`; the stamp runner is a CMake script
  (CMake 3.29+, evidence/stamp-runner.md); mg_repo_check's CTest listing reader looks through the wrapper so test-census
  runner families and test-honesty program keys are unchanged.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The gate checks for temporary-folder leaks without running the subjects twice (Priority: P1)

The lead runs the batch gate. Every subject runs once in the normal parallel suite with its own temporary root, and
`governance.temp_leak` only inspects those roots after the subjects finished, so the gate no longer pays for a second,
sequential run of 17 tests.

**Why this priority**: it is the gate-time saving the owner asked for (2-3 min of gate wall, the longest default-tier
test removed from the tail).

**Independent Test**: run the default-tier test preset on a clean build; `governance.temp_leak` passes, its log says
"0 re-run" and names every default subject as "checked from its first run", and its own run time is under 30 s.

**Acceptance Scenarios**:

1. **Given** a default-tier run where every default subject ran and left nothing, **When** `governance.temp_leak`
   runs, **Then** it passes, re-runs no subject and lists each subject with "0 leftovers".
2. **Given** a default-tier run where one subject leaves a file in its temporary root, **When** `governance.temp_leak`
   runs, **Then** it fails and names that subject and the leftover file's relative path.
3. **Given** the default tier, **When** the registered test list is read, **Then** `research.r6_e51` is not a subject
   of `governance.temp_leak` and no default-tier test runs research.r6_e51.

---

### User Story 2 - A planted leak still fails (Priority: P1)

A reviewer plants a leak to prove the check still bites: a planted subject that leaves a file behind, and a planted
subject that leaves a child process running that keeps a file open in its temporary root.

**Why this priority**: the check must keep its strength; a faster check that can no longer fail is worse than none.

**Independent Test**: the check's self-test registers two planted subjects in a scratch build tree and confirms each
makes the check fail with the expected message, then confirms a clean planted subject passes.

**Acceptance Scenarios**:

1. **Given** a planted subject that writes `leak.txt` into its temporary root and exits 0, **When** the check runs,
   **Then** it fails naming the planted subject and `leak.txt`.
2. **Given** a planted subject that starts a child process which keeps a file open in the temporary root and is still
   running when the check starts, **When** the check runs, **Then** it fails naming the planted subject and the open
   file, and the self-test stops the child it started (its own recorded process id only).
3. **Given** a planted subject that cleans up after itself, **When** the check runs, **Then** it passes.

---

### User Story 3 - A filtered run still judges every subject (Priority: P2)

An agent runs `ctest -R governance.temp_leak` alone (or with a filter that excludes some subjects). Subjects that did
not run in this invocation are re-run by the check the old way, so the result is never a vacuous pass.

**Why this priority**: agents' targeted runs (cycle-time rule 2) include `^(governance|docs)\.`, which selects the check
without most subjects.

**Independent Test**: run `ctest -R "^governance\.temp_leak$"` on a built tree: the check reports every default subject
as "re-run (not in this invocation)" and passes; plant a leak in one subject's code path and it fails as today.

**Acceptance Scenarios**:

1. **Given** a run that contains no subject, **When** the check runs, **Then** every default subject is re-run against
   a private folder and judged exactly as the current check does.
2. **Given** a run containing 10 of the 17 default subjects, **When** the check runs, **Then** those 10 are judged
   from their first run, the other 7 are re-run, and the log says which is which.

---

### User Story 4 - research.r6_e51 keeps its leak check in the extended tier (Priority: P2)

Research and the lead keep the leak check for research.r6_e51 at every extended-tier run (on demand, daily, before
each release and at research's four checkpoints).

**Independent Test**: list the extended tier: `governance.temp_leak_extended` is there with research.r6_e51 as its
subject and passes on an extended run.

**Acceptance Scenarios**:

1. **Given** `-DGATE_EXTENDED=ON` or the `*-tier-extended` preset, **When** the tier runs, **Then**
   `governance.temp_leak_extended` checks research.r6_e51's temporary root from its first run in that invocation, or
   re-runs it when it did not run.
2. **Given** a default-tier run, **When** the tests are listed, **Then** `governance.temp_leak_extended` is not in it.

### Edge Cases

- A subject fails on its first run: the check reports "cannot judge" for that subject, naming the failure, and fails
  (as today: a failing subject makes the leak count unjudgeable).
- A subject is missing from the build (for example the core build has few of them): it is listed as "not in this
  build" and not counted, as today.
- A subject already has its own TEMP (a MG-1034 family case): its existing per-test root is used; no second root.
- A subject writes to a hard-coded path outside TEMP: not counted (out of scope, as today).
- A filtered run of one subject (an agent's targeted run) does not start the check; the subject still gets its own
  emptied root.
- `MG_KEEP_TEMP=1`: the check is skipped with the same message as today.
- The gate's `--repeat until-pass:2` re-runs a failed subject: its stamp is rewritten by the later attempt, and the check
  judges the root after the last attempt; a re-run check judges the folders again without re-running subjects with
  current stamps, so a leak left by the first run still fails.
- A subject with SKIP_RETURN_CODE or WILL_FAIL keeps its behaviour, because the stamp runner passes the exact exit code.
- The subjects run in parallel with each other: each has its own root, so no subject's leftover is counted against
  another.
- mg_ledger's git-answer cache file for the checkout is not counted, as today (MG_LEDGER_GIT_CACHE=0 stays set for
  the subjects).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every default subject MUST run with TEMP, TMP and TMPDIR pointing to its own per-test temporary root
  `<build>/test-temp/lNN` (NN its place in the default list; `e01` for research.r6_e51), recorded in
  `<build>/temp-leak/<subject>.root`, created at configure time, and MUST keep its name, labels, timeout and pass
  expression unchanged. Its command MUST run through the per-test temp helper's stamp runner, which writes
  `<build>/temp-leak/<subject name>.ran` (run id, start and end UTC time, exit code, and whether the registered pass
  expression matched, or exit 0 when there is none) and passes the child's output and
  exact exit code through unchanged; the original command and its arguments stay as registered today.
- **FR-002**: MG-1034's setup test `governance.r8_test_temp_reset` (fixture `mg_test_temp`) MUST empty every subject's
  per-test root and write `<build>/temp-leak/invocation.start` (run id, UTC time) before any subject runs, and every subject MUST require that fixture (FIXTURES_REQUIRED), so a filtered
  run of one subject still gets an empty root.
- **FR-003**: `governance.temp_leak` MUST keep its name and MUST run after every subject in the same invocation
  (DEPENDS on every subject: ordering only, so a filtered run of one subject does not pull the check in), and MUST judge each subject that ran in this invocation from its
  per-test root without re-running it; a subject counts as run in this invocation when its `.ran` stamp is complete
  (has an end time and exit code) and was written after `invocation.start`; a missing, incomplete or older stamp
  counts as absent and the subject is re-run.
- **FR-004**: The check MUST re-run, exactly as the current check does (private folder, registered command,
  environment, working directory, timeout and pass expression), every default subject that did not run in this
  invocation.
- **FR-005**: The check MUST fail when any subject's root holds a leftover, naming the subject and each leftover's
  relative path, and MUST write the full leftover list to `<build>/temp_leak/leftovers.txt` before it exits; it MUST
  leave the leftover files in place.
- **FR-006**: The check MUST fail with "cannot judge" when a subject failed on the run being judged, naming the subject
  and its reason, as the current check does.
- **FR-007**: The default subject list MUST equal today's 18 subjects minus research.r6_e51, with no other change:
  core.r6_studio_plan_apply, core.round5_journeys, core.mcp_usability_standalone, core.melody_guards,
  governance.round6_migration, governance.r6_corpus_loader, governance.r6_null_wording, governance.r6_bundle_canonical,
  governance.r6_runner_refuses_unvalidated_method, governance.r6_journal_resume, governance.r6_repo_check_helpers,
  governance.r6_ledger_cpp_roundtrip, core.mcp_authoring_standalone, core.mcp_standalone, mcp.end_to_end,
  cli.r6_journeys, core.r6_theory_voice_checkers (17). The extended list is research.r6_e51 (1).
- **FR-008**: `governance.temp_leak_extended`, labelled tier_extended, MUST apply the same check to research.r6_e51
  only, and MUST NOT be in the default tier; its tier entry MUST carry a DISPOSITION (`MG-1199`) and one OD-R8-15 audit
  row (test, change "new extended-tier leak check", reason "research.r6_e51 is extended-tier since MG-1014/1087",
  replacement "the default check no longer re-runs it") in the feature's evidence.
- **FR-009**: The check's self-test (`governance.temp_leak_selftest`) MUST prove that a planted leaked file and a planted leaked child process holding an
  open file each make the check fail, and that a clean planted subject passes; the self-test stops only the processes
  it started, by their recorded process ids.
- **FR-010**: On the current tree, the new check's leftover verdict MUST equal the old check's for every default
  subject (old = new: both empty today; recorded side by side in the evidence).
- **FR-011**: The per-test RESOURCE_LOCKs `temp_leak_<subject>` MUST be kept on the subjects and on the check, so the
  re-run path never runs beside the same subject writing the same build-tree folders.
- **FR-012**: `MG_KEEP_TEMP=1` MUST still skip the count, and `MG_LEDGER_GIT_CACHE=0` MUST still be set for the
  subjects; the mg_ledger cache-file exception MUST stay as today.
- **FR-013**: No timeout is lowered, no retry is added and no subject's assertions change.

### Key Entities

- **Subject list**: the names in `_mg_temp_leak_tests` (default) and the extended list (research.r6_e51).
- **Per-test temporary root**: one folder per subject, emptied by setup, read by the check.
- **Ran stamp**: `<build>/temp-leak/<subject>.ran` (run id, start, end, exit code), written by the stamp runner.
- **Invocation marker**: `<build>/temp-leak/invocation.start` (run id, UTC time), written by the reset fixture.
- **Leftover report**: `<build>/temp_leak/leftovers.txt`, one line per leftover (subject, relative path, size, time).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In a default-tier gate, `governance.temp_leak` takes under 30 s (from 343 s in gate
  MG-769/20261210T001944Z) and re-runs 0 subjects, both read from the after gate's manifest and test log (MG-1009 data),
  not estimated.
- **SC-002**: The planted leaked file and the planted leaked child process each fail the check (2 of 2), and the
  clean planted subject passes (1 of 1).
- **SC-003**: `ctest -R "^governance\.temp_leak$"` alone re-runs and judges all 17 default subjects (17 of 17).
- **SC-004**: The default subject list has 17 entries, equal to today's 18 minus research.r6_e51; the extended check
  has 1.
- **SC-005**: Old and new verdicts agree for all 17 default subjects on the same commit.
- **SC-006**: governance/docs tests and the tier checks (governance.r8_extended_tier, build.tier*) pass; the
  registered test list differs from before only by the added `governance.temp_leak_extended` and its self-test, and the
  17 subjects' commands differ only by the stamp-runner prefix (original command and arguments kept).

## Assumptions

- MG-1034's per-test temporary folder helper and `governance.r8_test_temp_reset` are on the base branch (they are on
  c4d4ae694); MG-1034 itself is still pending, so this feature reuses its folder convention, not its family macro.
- MG-1014/1087's tier labels and `-DGATE_EXTENDED=ON` are on the base (merged into the MG-1197 branch).
- Two ctest invocations on the same build tree at once are not supported for this check (the reset of one would empty
  the other's roots); gates and agents use their own build trees. A stale or foreign stamp only causes a re-run, never
  a vacuous pass.
- Implementation starts after MG-1197 lands; it touches tests/governance/temp_leak.cmake, the temp_leak block of
  tests/governance/CMakeLists.txt and the subjects' ENVIRONMENT only, files disjoint from MG-1197 and MG-1198
  (gate-time plan: agent 2 leaves temp_leak.cmake to this feature).
- Tooling stays CMake (portable rule); no Python is added.
