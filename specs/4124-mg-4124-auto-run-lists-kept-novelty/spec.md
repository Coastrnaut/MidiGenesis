# Feature Specification: An offline auto run lists the novelty of every song it kept

**Feature Branch**: `fix/midi-faults`
**Created**: 2026-12-22
**Status**: Draft
**Input**: User description: "MG-4124: a run that ends before its first selection returns an empty archive though a song was kept (autonomy_loop.cpp:701, 703, 818-820; studio_auto.cpp:484). AC-1 an offline run that is satisfied at once gives one row with its value [planted: today's empty list]; AC-2 a case where the option changes the decision, so that removing its wiring fails a test; AC-3 compared with MG-2718 and MG-3885 before work starts; no second novelty measure." (The ledger's line numbers are those of an older revision; the Background gives
those of fb5dd0b012.)

## Background (shown by a run, AC-1)

Source: the re-check of MG-1256 (2026-12-22), gaps G1 and G2. Line numbers are those of fb5dd0b012.

1. On the gated programs of fb5dd0b012, `studio auto run --provider offline --plan tests/fixtures/album/01_ignition.mgl
   --novelty-guard on` ends with outcome `satisfied` and `"archive": []`, though the run kept one song (its final
   revision is listed). The loop stops at src/orchestration/autonomy/autonomy_loop.cpp:775 (`satisfied`) or :777
   (`plan_faults_only`) before its first selection (:895), and the result lists only the rows of the last archive the
   selector built (src/cli/studio/studio_auto.cpp:487-501). Nobody can tell "nothing kept" from "nothing compared".
2. No test of the command shows that `--novelty-guard` changes a decision: the test script in use ends `not_better`,
   and with the option's wiring taken out (studio_auto.cpp:393) every check of tests/cli/auto_novelty_guard.cmake still
   holds. A mock script whose first song and repair tie on every check, the repair being more novel, does show it on
   the base programs: with the option on the run keeps the repair and reports `selection_decided_by_novelty` true; with
   it off the first song stays (run notes in research.md).
3. AC-3, compared before work started: MG-2718 (extends MG-764) and its part b MG-3885 ("a novelty measure for
   candidates and the selection pressure it applies") are pending, with no spec folder and no code. MG-4124 adds no
   measure: it lists the value MG-1256 already uses (`development.novelty_ratio`) for the song the run kept, and changes
   no ranking. MG-3885 stays free to choose its measure; if it keeps this one, these rows are already its values.

## Clarifications

### Session 2026-12-22

- Q: Which row is listed when no archive was built? → A: The song the run kept (its draft at the end), with its novelty
  (a number, or nothing when the measure does not apply to it), and "novelty decided" false; the run's
  `selection_decided_by_novelty` stays false.
- Q: Does this change runs that made a selection? → A: No. Their rows stay those of the last archive, as today.
- Q: Does it change anything without the option? → A: No. The result has no novelty keys without `--novelty-guard`,
  as today; with `--novelty-guard off` the row is listed with no novelty value, as the rows of a built archive are.
- Q: Is the new row written anywhere else (the run's decision log, the session, the draft branch)? → A: No. It is part
  of the command's result only; the decision log, the stored songs and the draft branch get the same bytes as today.
- Q: Which values does the row carry? → A: Those an archive of that one song would give (the same calculation as the
  rows of a built archive), so a row means the same in both cases.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A run that is satisfied at once lists its song (Priority: P1)

A person runs `studio auto run` offline with `--novelty-guard on` on a song plan that meets every check. The run keeps
the song at once. The result lists that song as one row with its novelty value.

**Why this priority**: today the list is empty, and the person cannot tell whether a song was kept.

**Independent Test**: the offline run of the album fixture song through the command; the result's `archive` is read.

**Acceptance Scenarios**:

1. **Given** the offline plan of tests/fixtures/album/01_ignition.mgl, **When** it is run with `--novelty-guard on`,
   **Then** the outcome is `satisfied`, `archive` has exactly one row, its revision is the run's final revision, its
   novelty is a number, "novelty decided" is false, and `selection_decided_by_novelty` is false.
2. **Given** the same run with `--novelty-guard off`, **Then** `archive` has the same one row with no novelty value.
3. **Given** the same run without the option, **Then** the result has no `novelty_guard`, `archive` or
   `selection_decided_by_novelty` key (as before).
4. **Given** the planted result (today's empty list), **When** the test reads it, **Then** it fails.

---

### User Story 2 - The option changes a decision (Priority: P1)

A person runs `studio auto run` with a script whose repair ties with the first song on every check and is more novel.
With the option on, the run keeps the repair; with it off, it keeps the first song.

**Why this priority**: the option is only worth having if it can decide; nothing shows that today.

**Independent Test**: the mock script through the command, once with the option on and once off.

**Acceptance Scenarios**:

1. **Given** the tie script, **When** it is run with `--novelty-guard on`, **Then** the final revision is the repair's,
   `selection_decided_by_novelty` is true, every row has a novelty number, and the repair's novelty is higher than the
   first song's.
2. **Given** the same script with `--novelty-guard off`, **Then** the final revision is the first song's and
   `selection_decided_by_novelty` is false.
3. **Given** the planted program with the option's wiring taken out (the option read, never given to the selector),
   **When** scenario 1 runs, **Then** the test fails (the first song stays).

### Edge Cases

- A run that stops on `plan_faults_only`, a stop rule, a refused request or a closed session before any selection: the
  song it kept is listed the same way, when there is one.
- A run that ends before any song was staged (a refused or malformed plan): no row; the list stays empty.
- A kept song that the archive's recurrence guard rejects (a ceiling is set and the song is over it): no row, as in a
  built archive, where such a song is listed among the rejected, not the kept.
- A run that made selections: rows as today (the last archive).
- Arms: `loop`, `resample`, `single` and `best-of-n` use the archive selector (studio_auto.cpp:401-405), so they list
  the kept song the same way; `greedy` uses another selector and lists no rows, as today.
- The same run twice gives the same rows.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When a run with `--novelty-guard` given ends after a song was kept and before any selection, the result
  MUST list that song as one row: its revision, checks met, checks in all, deviation, novelty (number, or none when
  unknown or when the option is off) and "novelty decided" false. Exceptions: the `greedy` arm lists no rows, and a song
  that the recurrence guard rejects gives none (Edge Cases).
- **FR-002**: The decision log, the stored songs and the draft branch MUST be unchanged by the row. Runs that made a selection, runs without the option and runs that kept no song MUST give the result they
  give today.
- **FR-003**: The novelty value MUST be the one MG-1256 uses (`development.novelty_ratio`); no other measure is added
  and no ranking changes.
- **FR-004**: A test MUST run the offline song of US1 through the command and reject today's empty list.
- **FR-005**: A test MUST run the tie script of US2 through the command with the option on and off, and reject the
  program with the option's wiring taken out.

### Key Entities

- **Archive row**: revision, checks met, checks in all, deviation, novelty, novelty decided (as in MG-1256).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The US1 run gives exactly 1 row (today 0), with a novelty number.
- **SC-002**: The US2 runs give different final revisions with the option on and off, and the on run reports that
  novelty decided; the planted program gives the same final revision for both.
- **SC-003**: The existing tests of the novelty guard, the archive selector and the loop (tests/cli/auto_novelty_guard.cmake,
  the core novelty-guard check, the mock-script and loop-count checks) pass unchanged.
- **SC-004**: The novelty in the row equals `development.novelty_ratio` of that song, and 0 measures are added (AC-3).

## Assumptions

- The offline plan of 01_ignition meets every check at once on the base programs (run notes in research.md).
- The tie script is a test fixture of the mock provider (0 USD, nothing sent); it is not a model result.
- The text of MG-1256's last edge case (other arms ignore the option; `resample` follows it) is MG-1256's to correct by
  an amendment; it is named to the lead, not edited here.
