# Feature Specification: Key is "cannot be estimated" when no pitched note sounds

**Feature Branch**: `feat/mg-3525-3519-reader-key`

**Created**: 2026-12-18

**Status**: Draft

**Input**: MG-3519 (source RP-449). AC-1: an empty song and a drums-only song give "cannot be estimated", not C major, in
the metric, the command line and the key check. AC-2: a check that needs the key then says it did not run.

## Survey of the surfaces (2026-12-18, origin/proto/1217 25c2cb062)

Measured with a 2-bar empty song and a 2-bar drums-only song (31 drum notes, no key declared):

| Surface | Today | State |
|---|---|---|
| `midigenesis analyze` metrics (harmony.scale_alignment, tension.key_distance, harmony.voice_leading_smoothness) | unknown: no pitched notes | already right |
| `midigenesis analyze` seam report key | null | already right |
| Chart analysis key (chart scores) | status unknown below 3 pitch classes | already right |
| `studio theory key` | outcome undefined, key null | already right |
| Findings key check (brief without a key) | "not estimable" | already right |
| Section key check of structure adherence | "no pitched notes", not compared | already right |
| `midigenesis adherence` prompt key item | actual "C major (estimated from notes C major)" | **wrong** |
| `studio adherence` key field, realised key and shipped estimate | key actual "C major", a tonic distance from C, realised and shipped key "C major" with confidence 0 | **wrong** |

So this feature fixes the two adherence reports and adds tests that hold every surface above to "cannot be estimated".

## Guard (lead brief)

No number Music's lane uses may move: the review scripts read kit key maps (not the musical key), suggest reads no key
estimate and chart scores take the chart analysis key, which already reports unknown. Every change here applies only
when the notes-only estimate is undefined (no pitched note sounds, or a flat pitch-class distribution); every output for
a song with a defined estimate stays byte-identical, and the historical estimate the rest of the product reads (the
legacy key and score) is not changed.

## Clarifications

### Session 2026-12-18

Answered with documented, reversible defaults (autonomous run).

- Q: What exact words do the reports use? → A: "cannot be estimated (no pitched note sounds)" when the reason is empty, and "cannot be estimated (flat pitch-class distribution)" when all 12 pitch classes sound for exactly the same total time (no key can win).
- Q: Does an undecidable key comparison count as a fail in the studio adherence report? → A: No: its pass value is empty (null), the status stays "not_estimable" and the reason names the cause; the prompt report's key item, which has only satisfied yes or no, is not satisfied and says the check did not run.
- Q: Which output keeps its shape? → A: Every field stays; only values change in the undefined case (strings to the wording above, numbers to null), so readers of the JSON need no change.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The adherence report does not invent a key (Priority: P1)

A person checks a drums-only sketch, or a song that has no notes yet, against a brief that asks for D minor. The report
says the key cannot be estimated because no pitched note sounds; it never says the song is in C major.

**Why this priority**: AC-1; a made-up "C major" can look like a passing or failing key match.

**Independent Test**: run both adherence reports on the two fixtures and read the key fields.

**Acceptance Scenarios**:

1. **Given** a drums-only song and a brief asking for a key, **When** the prompt adherence report runs, **Then** the key
   item names the declared key only if the song declares one and says "cannot be estimated (no pitched note sounds)"
   instead of an estimated key.
2. **Given** an empty song, **When** the same report runs, **Then** the same wording appears.
3. **Given** either song, **When** the studio adherence report runs, **Then** the realised key and the shipped estimate
   are "cannot be estimated" with no confidence, and the key field's actual value says "cannot be estimated" with no
   distance in semitones.
4. **Given** a song with pitched notes, **When** either report runs, **Then** its output is byte-identical to before.

---

### User Story 2 - A check that needs the key says it did not run (Priority: P1)

The key comparison of the studio adherence report cannot be decided without a key, so it reports that it did not run,
instead of a pass or a fail.

**Why this priority**: AC-2; a "fail" on a drums-only sketch blames the song for a key it never had.

**Independent Test**: the key field's verdict on the two fixtures.

**Acceptance Scenarios**:

1. **Given** an empty or drums-only song and a brief with a key, **When** the studio adherence report runs, **Then** the
   key field has no pass value (it did not run), its status stays "not_estimable" and its reason names the cause.
2. **Given** the prompt adherence report on the same input and a song that declares no key, **When** it runs, **Then**
   the key item is not satisfied and its text says the check did not run because the key cannot be estimated.

---

### User Story 3 - Every key surface stays honest (Priority: P2)

The surfaces that already say "unknown" keep doing so.

**Independent Test**: one test runs every surface of the survey on the two fixtures.

**Acceptance Scenarios**:

1. **Given** the two fixtures, **When** analyze, studio theory key and the findings key check run, **Then** none reports
   C major and each reports the key as unknown, undefined or not estimable.

### Edge Cases

- A song in which all 12 pitch classes sound for the same total time (flat distribution, for example an even
  chromatic run): the estimate is undefined too and the
  same wording applies, with the reason "flat pitch-class distribution".
- A song that declares a key but has no pitched notes: the declared key is still shown as declared; only the estimate
  says it cannot be estimated.
- A song with pitched notes in some sections and drums only in others: whole-song estimates are defined and unchanged;
  the section check already reports the drums-only sections as having no pitched notes.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When the notes-only key estimate of a song is undefined, the prompt adherence key item MUST NOT show an
  estimated key; it MUST say "cannot be estimated" with the cause, and show the declared key only when the song
  declares one.
- **FR-002**: When the notes-only estimate is undefined, the studio adherence report's realised key MUST be "cannot be
  estimated" with no confidence value, its key field MUST carry no pass value and no distance, and its status and
  reason MUST say why.
- **FR-003**: When the shipped estimate is undefined, the studio adherence report's shipped entry MUST be "cannot be
  estimated" with no confidence value.
- **FR-004**: When the song declares no key and its estimate is undefined, the prompt adherence key item MUST NOT be
  satisfied, and its text MUST say the check did not run.
- **FR-005**: For every song whose notes-only and shipped estimates are defined, both reports MUST stay byte-identical,
  and the historical key estimate the rest of the product reads MUST not change.
- **FR-006**: A test MUST run the core surfaces of the survey (estimate, analyze metric, chart key, findings key check,
  both adherence reports; `studio theory key` keeps its own existing test) on an empty and a drums-only song and fail if any reports
  C major or a key-derived pass or distance.

### Key Entities

- **Undefined estimate**: the notes-only estimate has no key because no pitched note sounds ("empty") or all 12 pitch
  classes sound for the same total time ("flat_distribution").

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the two fixtures, 0 of the surveyed surfaces show "C major" or any estimated key.
- **SC-002**: On the two fixtures, the studio adherence key verdict has no pass value and the prompt key item is not
  satisfied when no key is declared.
- **SC-003**: On songs with pitched notes, 0 bytes of either adherence report change (checked on the existing
  adherence fixtures and their tests).
- **SC-004**: The tests of the adherence reports, the key estimate and the chart analysis all pass unchanged.

## Assumptions

- "The metric" of AC-1 is the analyze metric set, which already reports unknown; "the CLI" covers `midigenesis
  analyze`, `midigenesis adherence` and `studio adherence`/`studio theory key`; "the key check" is the findings key
  check and the key fields of the adherence reports.
- The fit commands (`preview --fit-parent`) that write music in a key are not reports and are out of scope; a song
  without pitched notes gives them nothing to fit to.
- Music's lane is unaffected (see Guard); research's frozen experiment results are not rerun.
- MG-1054's instrument key field gave `pass` false for not_estimable; MG-3519 makes it null (AC-2: the check did not
  run), so a song without pitched notes no longer lists the key among `failed_fields`. core.findings is updated to match.
