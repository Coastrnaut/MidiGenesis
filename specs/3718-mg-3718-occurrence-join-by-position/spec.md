# Feature Specification: occurrence join by position, and a hook gate that is always measured

**Feature Branch**: `feat/mg-3716-3718-v4-gates`

**Created**: 2026-12-18

**Status**: Draft (changes the locked gate's behaviour: on the owner's card with MG-3716; not merged to main without the
owner's approval)

**Input**: User description: "MG-3718. `occurrences join --by-position --before A --after B` (match by lane, onset and
duration), with no trace. Its output must work with lock-check. Test cli.occurrences_join_position." Lead brief
2026-12-18 (research section 16a): "the hook gate must never pass unmeasured. In `target check`, when `--hook-check` is
absent, the hook gate measures the v1 hook directly: v1 lead-lane hook rows against v4 by lane, onset and duration,
through the same by-position matcher, using a hook definition from the plan (`--plan`'s hook ids) or `--hook-lock
LOCK.json`; if neither a hook check nor a hook definition is given, the gate result is FAIL `chart.gate.hook` with reason
'hook not measured'. Put that rule in MG-3718's spec (FR plus a test: a broken hook without a trace fails; an intact hook
passes; no hook definition fails)."

## Background

The MG-3687 hook lock is checked through an occurrence join, and until now a join needs the edit trace that
`chart-morph` writes. Music's v4 titles are edited directly as chart text, so they have no trace: lock-check could not run,
and `target check` left the hook gate unmeasured, which counted as passing. Research (section 16a) ruled that an
unmeasured hook gate must never pass.

The export sidecar (`midi-export --occurrences`, mg.export.occurrences/1) names each note by its MIDI message ids and its
note id, not by its time. Positions therefore come from the exported MIDI file the sidecar names by `midi_sha256`.

## Clarifications

### Session 2026-12-18

- Q: How does the by-position join learn where each note sits, given that sidecar rows carry no ticks? → A: Through the
  exported MIDI files: `--before-midi A.mid --after-midi B.mid`. Each file must be the one its sidecar names
  (sha256 equal to the sidecar's `midi_sha256`), else the join is refused (`occurrences.midi_mismatch`). Deviation from
  the brief's command line, approved by the lead on 2026-12-18.
- Q: What counts as the same position? → A: The same lane (track name) with onset and duration each within a
  thirty-second note (ticks per quarter / 8, at least 1 tick), so humanizer jitter of a few ticks never breaks a pair.
  Same-pitch pairs are made first, then any pitch; ties go to the nearer onset, then nearer duration, nearer pitch,
  earlier note.
- Q: What does the join list? → A: Only differences: a paired note with another pitch is `changed`, an unpaired before
  note `removed`, an unpaired after note `added`. Unchanged notes are counted, not listed.
- Q: Where does the hook definition for `target check` come from? → A: Either the plan's `"hook": {"lead": LANE, "ids":
  [logical ids]}` (logical ids of v1's own occurrence sidecar, all in the lead lane) or `--hook-lock LOCK.json`, an
  MG-3687 lock whose `sidecar_sha256` equals v1's own sidecar as `midi-export --occurrences` writes it. A lock over any
  other sidecar is refused (`target.hook.invalid`, exit 3). `--hook-check` and `--hook-lock` together are a usage error.
- Q: When is a measured hook broken? → A: When any hook note has no partner in v4 at the same lane and position
  (`missing`) or its partner has another pitch (`changed`). Velocity is not compared.
- Q: Does the section 9 harness (`editGates`) also fail without a hook? → A: No. Only `target check` requires a measured
  hook; `editGates` keeps the hook row out when given neither record nor notes (reported not_measured), and measures it
  when notes are given.
- Q: How is a note whose length changed (same lane and onset) reported? → A: Durations must also agree within a
  thirty-second note, so a longer change lists the note as `removed` plus `added`; for a hook note that means broken.
  (On the fixture, one added bass note per bar shortens the 4 notes before it: 4 removed and 8 added, all in the bass lane.)
- Q: Which sidecar is "v1's own"? → A: The one `midi-export V1 --dialect D --occurrences` writes with its default credit
  ("MG Chart") and no lineage, written as the document plus a newline; `target check` rebuilds it from the v1 chart text
  only when a hook definition is given, so scores and every other gate are unchanged.

## User Scenarios & Testing

### User Story 1 - Check a hook lock on a chart edited as text (Priority: P1)

Music edits a v1 chart by hand into v4, exports both with occurrence sidecars, joins them by position and runs
lock-check against the v1 hook lock.

**Why this priority**: it is the only way to prove hook identity for text-edited titles.

**Independent Test**: cli.occurrences_join_position on the MG-3716 humanized fixtures.

**Acceptance Scenarios**:

1. **Given** v1 and a v4 that adds a bass note per bar elsewhere (every later attack nudged by the humanizer), **When**
   joined by position, **Then** the join lists only bass-lane notes (4 removed, 8 added: the 4 shortened notes and the 4
   new ones), its `trace_sha256` is null, and lock-check over it passes.
2. **Given** a v4 that re-pitches the hook in place, **When** joined and lock-checked, **Then** lock-check exits 5 with
   `chart.lock.occurrence_changed` and the changed hook rows.
3. **Given** a MIDI file that is not the sidecar's, **When** joined, **Then** the join is refused with
   `occurrences.midi_mismatch` (exit 5); a missing option or `--trace` with `--by-position` is a usage error (exit 2).
4. **Given** the same inputs twice, **Then** the join bytes are identical.

### User Story 2 - The hook gate is never passed unmeasured (Priority: P1)

**Why this priority**: research 16a; a pass with an unmeasured hook would let a broken hook through the locked gate.

**Independent Test**: analysis.fault_hook_measured (planted songs) and the CLI part of cli.occurrences_join_position.

**Acceptance Scenarios**:

1. **Given** a hook definition and a v4 with the hook intact (jitter of a few ticks allowed), **Then** the hook gate
   passes with `source` plan or lock.
2. **Given** a hook definition and a v4 that re-pitches or moves a hook note, with no trace, **Then** the hook gate fails
   and lists the note as `changed` or `missing`.
3. **Given** no `--hook-check`, no `--hook-lock` and no plan hook, **Then** the hook gate fails with detail
   "hook not measured", CHART is 0 and the verdict is FAIL.

### Edge Cases

- A hook id that is not a note of v1, named twice, or outside the plan's lead lane: refused (`target.hook.invalid`).
- A MIDI v1 (not a chart) with a hook definition: refused, since hook ids need v1's chart sidecar.
- A sidecar whose note is missing from its MIDI file (or the reverse): refused (`occurrences.lineage_missing`).
- A plan `hook` with no ids or extra keys: refused as an invalid plan.

## Requirements

### Functional Requirements

- **FR-001**: `occurrences join --by-position --before SIDECAR --after SIDECAR --before-midi A.mid --after-midi B.mid
  [--out FILE]` MUST write an mg.occurrences.join/1 document with `match` "position", `trace_sha256` null,
  `before_sha256`/`after_sha256` of the sidecar files, both MIDI sha256s, `tolerance_ticks`, counts (matched, changed,
  removed, added) and the listed occurrences, each with `kind`, `lane`, a `section` ("bar N"), `logical_before`,
  `logical_after` and the before/after onset, duration and pitch; `occurrence_id` is "position:LANE@ONSET/PITCH".
- **FR-002**: Notes MUST be paired per lane when onset and duration each differ by at most ticks-per-quarter / 8 (at
  least 1), same pitch first, then any pitch, with the tie order of the Clarifications; output order is deterministic.
- **FR-003**: Each MIDI file MUST match its sidecar's `midi_sha256`, else refusal `occurrences.midi_mismatch` (exit 5).
- **FR-004**: `occurrences lock-check --lock L --join J` MUST accept the by-position join unchanged: an intact hook
  passes, a changed or removed hook note exits 5 with `chart.lock.occurrence_changed`.
- **FR-005**: `target check` MUST read a hook definition from the plan key `"hook": {"lead", "ids"}` or from
  `--hook-lock LOCK.json` (over v1's own sidecar), and with no `--hook-check` record MUST measure v1's hook notes against
  v4 through the FR-002 matcher, failing `chart.gate.hook` for any `missing` or `changed` hook note.
- **FR-006**: `target check` with neither a `--hook-check` record nor a hook definition MUST fail the hook gate with detail
  "hook not measured" (research 16a); never pass or not_measured.
- **FR-007**: A `--hook-check` record keeps its MG-3715 meaning and takes precedence; `--hook-check` with `--hook-lock`
  is a usage error (exit 2); `target score` refuses both options (exit 2). The report's input hashes name the hook lock.
- **FR-008**: `editGates` (section 9 harness) MUST NOT require a hook: with no record and no notes it leaves the hook
  unmeasured as before; with hook notes it measures it as FR-005.

### Key Entities

- **Position note**: lane, onset, duration, pitch and note id of an exported note.
- **Hook definition**: the lead lane and logical ids (plan) or an MG-3687 lock; resolved to v1's position notes.

## Success Criteria

### Measurable Outcomes

- **SC-001**: On the fixtures, an edit elsewhere gives a join with 8 added, 4 removed, 0 changed, all in the bass lane,
  and lock-check passes;
  re-pitching the hook gives exit 5 `chart.lock.occurrence_changed` (cli.occurrences_join_position).
- **SC-002**: 3 planted cases of analysis.fault_hook_measured hold: broken hook without a trace fails, intact hook (with
  3-tick jitter) passes, no hook definition fails "hook not measured".
- **SC-003**: Through the CLI, the same hook lock passes `target check` on the edit-elsewhere v4 and fails it on the
  re-pitched v4; a check with no hook definition exits 5 with "hook not measured".
- **SC-004**: cli.fault_check, updated to give a plan hook, passes, and its old no-hook PASS now fails "hook not measured".
- **SC-005**: Two runs of the same join give identical bytes.

## Assumptions

- The sidecar files are the ones `midi-export --occurrences` writes (`dump()` plus a newline), so v1's regenerated
  sidecar hash equals the hash a lock records.
- The thirty-second-note tolerance matches the MG-3716 onset tolerance (0.125 quarter) of the locked rules.
- Music's accept script and the locked v4 gate change behaviour (FR-006); the owner approves before merge.
- Both commands read local files only and make no outbound connection; they write only the `--out` file (refusing an
  existing one) or standard output, so there is no partial write to roll back.
- Evidence is the CTest logs of the three named tests and the lock-fix binary folder with its SHA256SUMS.
