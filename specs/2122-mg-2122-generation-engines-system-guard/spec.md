# Feature Specification: Guard the evolve search against degenerate bass

**Feature Branch**: `feat/g-engines` (spec folder `specs/2122-mg-2122-generation-engines-system-guard`)

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-2122 (generation engines, system: guard; source CAP-0505, unit RR07-0014; nearest MG-036, MG-607).
AC-1: guard evolve search against degenerate bass: a bass collapse is flagged with `evolve.guard_alarm`, and the
winner keeps at least half the original bass notes. Test `backlog.cap_0505.ac01_guard_evolve_search_against_degenera`
[fail: planted evolve report where the bass guard step is skipped, so the collapse is not flagged and the winner keeps
fewer than half the original bass notes].

## Clarifications

### Session 2026-12-20

Autonomous run: each answer is the recommended reversible default (owner rule 2026-12-04).

- Q: Does a collapse alarm change the ranking or the winner choice? → A: No. Like the MG-622 soft bands it is an alarm only; the hard note-ratio finding is what keeps the winner at half the notes or more.
- Q: Where do the bass bands show in the search response? → A: As codes on each version (`rejected`, `guard_alarms`); the guards block keeps its five melody bands and version unchanged, and its note names the bass guard.
- Q: Which regions does the bass guard check? → A: Every gene region whose track has the Bass role, in evolve.search; evolve.refine and evolve.rank stay as they are (out of scope).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A bass that collapses is flagged (Priority: P1)

An AI agent or musician runs the evolve search with a gene on the bass track. Some regenerated versions turn the bass
region into one repeated pitch or drop most of its notes. The person wants such a collapse named in the search report
instead of silently ranked like any other version.

**Why this priority**: the first half of the acceptance criterion; without the flag a degenerate bass can win unseen.

**Independent Test**: regenerate a bass region into a single repeated pitch (keeping its note count) and check the
guard report and the search report both carry the alarm `evolve.guard_alarm.bass_collapse`.

**Acceptance Scenarios**:

1. **Given** a bass region of 16 notes over several pitches, **When** a version replaces it with 16 notes of one pitch,
   **Then** the guard report has the alarm `evolve.guard_alarm.bass_collapse` and the version is not rejected for it.
2. **Given** a bass region of 16 notes, **When** a version keeps only 4 notes there, **Then** the guard report has the
   alarm `evolve.guard_alarm.bass_collapse` and the hard finding `evolve.guard.bass_note_ratio`.
3. **Given** a bass region regenerated with several pitches and at least half the notes, **When** it is checked,
   **Then** no bass finding is raised.

---

### User Story 2 - The winner keeps at least half the bass notes (Priority: P1)

The person wants the stored winner of an evolve search never to be a version whose bass regions lost more than half
of their notes.

**Why this priority**: the second half of the acceptance criterion.

**Independent Test**: run the evolve search on a two-track fixture with a bass gene whose strategies include one that
thins the bass below half; every stored candidate keeps, in each bass gene region, at least half the notes the
region had before.

**Acceptance Scenarios**:

1. **Given** an evolve search with guards on and a bass gene, **When** a version keeps fewer than half the bass
   region's notes, **Then** the version is rejected with `evolve.guard.bass_note_ratio` and never stored.
2. **Given** the same search, **When** it stores its winner, **Then** in every bass gene region the winner has at least
   half as many notes as the original.
3. **Given** guards switched off (`guards: false`), **When** the search runs, **Then** no bass finding is raised and the
   response equals the response before this feature.

### Edge Cases

- A bass region with no notes before the edit: the note ratio is undefined, so no ratio finding; collapse is not
  checked either.
- A bass region with fewer than 4 notes after the edit and at least half the original: too short to call one pitch a
  collapse, no collapse finding from the one-pitch rule.
- A bass region that was already one pitch before the edit (a pedal bass): staying on one pitch is not a collapse.
- Chords in the bass track (several notes on one onset): the lowest note per onset is the bass line.
- evolve.refine and evolve.rank do not run the bass guard (out of scope).
- Tracks whose role is not Bass are never checked by the bass guard (melody guards stay as they are).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The guard MUST measure, for each regenerated region of a Bass-role track, the bass line before and after
  the edit (lowest note per onset inside the region): note count and number of distinct pitches.
- **FR-002**: A region MUST be flagged as a bass collapse (alarm `evolve.guard_alarm.bass_collapse`) when, after the
  edit, it keeps fewer than half its original notes, or it plays one distinct pitch over at least 4 notes while the
  original line had at least 2 distinct pitches.
- **FR-003**: A region that keeps fewer than half its original notes MUST also raise the hard finding
  `evolve.guard.bass_note_ratio` (reject).
- **FR-004**: With guards on (the default), the evolve search MUST apply the bass guard to every gene region: a hard
  finding rejects the version (it is never stored), and collapse alarms are listed in the version's `guard_alarms`.
- **FR-005**: The stored winner of a guarded evolve search MUST keep, in every bass gene region, at least half the
  number of notes the region had in the original.
- **FR-009**: The guards block of the search response MUST keep its five melody bands and version; its note MUST name the bass guard and its two codes.
- **FR-006**: With guards off, the bass guard MUST NOT run, and the search response MUST be unchanged from before.
- **FR-007**: The bass guard MUST be deterministic and part of the Qt-free core; the melody guard table (its five bands
  and version) MUST stay unchanged.
- **FR-008**: The bass guard bands MUST carry a version and a written source, like the melody guard bands.

### Key Entities

- **Bass guard band**: id, measure (note ratio or distinct-pitch collapse), bound, level (reject or alarm), source.
- **Bass guard finding**: band, code, level, region label, value, bound, message (the melody guard finding shape).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of planted collapses (one-pitch and thinned bass regions) raise `evolve.guard_alarm.bass_collapse`.
- **SC-002**: In the guarded evolve search on the fixture, 100% of stored candidates keep at least half the original
  notes in every bass gene region, checked independently from the stored candidates.
- **SC-003**: With the bass guard step skipped (planted report), the test fails: it detects both the missing alarm and
  the winner below half.
- **SC-004**: 0 changes to the guards-off legacy responses and to the melody guard table.

## Assumptions

- "Keeps half the original bass notes" counts notes (lowest note per onset) in the region before and after; a
  regenerated region writes new notes, so identity of individual notes is not required.
- The one-pitch collapse needs at least 4 notes to avoid flagging very short fills.
- The bass bands are heuristic guards on symbolic measures, not judgements of musical quality (as MG-622).

## Dependencies

- MG-622 melody guards (guard finding shape, the `guards` switch of the evolution tools).
- The evolve search (MG-036 evolution tools, MG-627 gene regions).
