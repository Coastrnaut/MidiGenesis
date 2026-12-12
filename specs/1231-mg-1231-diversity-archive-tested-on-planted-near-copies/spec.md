# Feature Specification: Diversity archive tested on planted near-copies

**Feature Branch**: `feat/mg-1230-1257-ranking-auto`

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-1231: The ranking diversity archive is tested on a planted set of near-copies (transposition, jitter, re-voicing) and musically distinct candidates with nearly equal objective vectors, with per-class keep/drop rates, and its explanation states when two candidates were merged only because their objective vectors are close. Source group PG-07 (product, ranking); source key CX015-0513. Nearest: MG-274 (pass)."

## Clarifications

### Session 2026-12-12

Autonomous run: each question resolved with the recommended default as a reversible lead decision.

- Q: Should the archive keep a musically distinct candidate that it currently merges on objective closeness? → A: No; the MG-274 keep rule stays unchanged (results and goldens stable). The feature explains the merge; changing the rule would be a separate feature.
- Q: Which musical similarity decides "near copy"? → A: The MG-270 transposition- and tempo-invariant fingerprint Jaccard similarity (top voice, 4-step units) at or above 0.8, the MG-270 default duplicate threshold.
- Q: Where does the explanation appear? → A: As a library report in mg_core (Qt-free) next to the diversity measurements; the MG-274 rankingJson output is not changed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The archive says why a musically distinct candidate was dropped (Priority: P1)

The MG-274 ranking archive keeps a candidate only when its objective vector is at least `archiveMinDistance` (RMS) away
from every kept one. Two songs can be musically different (a melody and its inversion) and still have equal objective
vectors. A person reading the result must see both candidates and learn that the second was merged only because the
objective vectors are close, not because the music is the same.

**Why this priority**: without the reason the archive silently looks like a duplicate filter, and a musically new
candidate disappears without explanation.

**Independent Test**: CTest `core.r8_archive_near_copies` case `inversion`.

**Acceptance Scenarios**:

1. **Given** a planted melody and its inversion with equal objective vectors, **When** the archive explanation is built,
   **Then** both candidates are listed (one kept, one merged into it), the merge reason is `objective_vector_close`,
   and the explanation text names objective-vector closeness and the low musical similarity.
2. **Given** the planted bare explanation (the MG-274 archive result alone, no reason), **When** the check validates it,
   **Then** the check fails (planted failure detected).

---

### User Story 2 - A transposed copy is reported as a near-copy drop (Priority: P1)

A transposed copy with an equal objective vector is the same music in another key. The explanation must call it a
near-copy drop.

**Why this priority**: the second half of the distinction; together with story 1 it separates real duplicates from
musically distinct candidates.

**Independent Test**: `core.r8_archive_near_copies` case `transposition`.

**Acceptance Scenarios**:

1. **Given** a planted melody and a copy transposed up 5 semitones with an equal objective vector, **When** the
   explanation is built, **Then** the copy is merged with reason `near_copy` and musical similarity 1.0.
2. **Given** the planted filter that keeps both (archive minimum distance 0), **When** the check runs, **Then** no
   near-copy drop is reported and the check fails (planted failure detected).

---

### User Story 3 - Per-class keep and drop rates on the planted set (Priority: P2)

On a planted set with the classes original, transposition, jitter, re-voicing and distinct (each with nearly equal
objective vectors), the report gives per class: candidates, kept, dropped, keep rate and drop rate, and per drop the
reason.

**Why this priority**: the rates make the archive's behaviour on near-copies measurable for E11-style comparisons.

**Independent Test**: `core.r8_archive_near_copies` case `classes`.

**Acceptance Scenarios**:

1. **Given** the planted set of 3 originals with one transposed, one jittered and one re-voiced copy each plus 3
   distinct melodies, all with objective vectors within the archive distance, **When** the report is built, **Then**
   every class row sums kept + dropped + not considered to its total, rates are kept/total and dropped/total, and every
   transposition drop is `near_copy` and every distinct drop is `objective_vector_close`.

### Edge Cases

- A candidate without a composition (or with an empty fingerprint): musical similarity unknown; reason
  `objective_vector_close` with "musical similarity unknown" in the text, never imputed.
- Candidates never considered (archive full) or with every objective unknown: listed as `archive_full` / `all_unknown`,
  counted under "not considered", not as drops.
- Candidates without a class label count under class `unlabelled`.
- The archive itself (which candidates are kept, `ranked`, `archive`, `rankingJson`) is unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The ranking result MUST record, for every candidate the archive considered and rejected, the kept
  candidate it was too close to and the RMS objective distance, without changing which candidates are kept.
- **FR-002**: An archive explanation MUST list every ranked candidate with a decision: `kept`, `merged` (too close to a
  kept one), `archive_full` or `all_unknown`.
- **FR-003**: For each merged candidate the explanation MUST give the musical similarity to the kept candidate (the
  transposition-invariant MG-270 fingerprint Jaccard similarity) when both compositions are given, and a reason:
  `near_copy` when that similarity is at or above the near-copy threshold (default 0.8), else `objective_vector_close`.
- **FR-004**: An `objective_vector_close` explanation MUST state that the candidates were merged only because their
  objective vectors are close (distance and threshold given) and that their music differs (or is unknown).
- **FR-005**: The report MUST give per-class totals, kept, dropped, not considered, keep rate and drop rate for the
  class labels given by the caller.
- **FR-006**: The explanation MUST carry the MG-270 similarity disclaimer (measurement, not a legal determination).
- **FR-007**: Bad options (threshold outside (0, 1], unit steps < 1) MUST be refused with `originality.bad_options`.

### Key Entities

- **Archive decision**: candidate id, decision, kept candidate it merged into, objective distance.
- **Merge explanation**: decision plus musical similarity (or unknown), reason and text.
- **Class rate row**: class label, total, kept, dropped, not considered, keep rate, drop rate.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the planted pairs, the inversion merge has reason `objective_vector_close` and the transposed copy
  reason `near_copy` with similarity 1.0.
- **SC-002**: On the planted class set, 100% of transposition drops are `near_copy` and 100% of distinct drops are
  `objective_vector_close`; per-class rows add up.
- **SC-003**: Both planted failures (bare explanation, keep-both filter) are detected.
- **SC-004**: MG-274 ranking checks pass unchanged (the archive keeps the same candidates).

## Assumptions

- The archive keep rule stays as MG-274 defines it; this feature measures and explains it rather than changing it.
- Musical similarity reuses the MG-270 invariant fingerprint (top voice, unit 4); jitter and re-voicing similarities are
  measured and reported, not asserted to a fixed class.
- Offline, deterministic, Qt-free; compositions are planted in the test, nothing is fetched.
