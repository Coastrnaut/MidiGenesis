# Feature Specification: Diversity search screens against approved references

**Feature Branch**: `feat/mg-1241-1245-screen` (group branch; feature MG-1245)

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1245 (ledger scope): "The diversity search screens candidates against the project's approved reference set
and flags or excludes near-copies." Source group PG-21 (product, diversity search); source keys R-IDEA-22303,
C19.json:591-1080 L1010 (p3 partial). Nearest features: MG-279 (diversity search), MG-669 (screen).

## Context

The MG-279 diversity search (quality-diversity, novelty or crowding) returns a final set of candidate songs. It
measures how far the candidates are from each other, but it never asks whether a candidate is a near-copy of approved
reference material: its batch analysis runs with an empty reference list. This feature lets a caller give the search
the approved reference set (the MG-669 screen's reference manifest: every entry with provenance `original` or
`approved:...`). Every final-set candidate is then screened with the MG-669 screen (including the MG-1243 run rule)
and either flagged in the result or, on request, excluded from it. With no references the search and its output are
exactly as today.

## Clarifications

### Session 2026-12-12

Autonomous run: each answer is a reversible lead decision (CLAUDE.md "work autonomously").

- Q: What counts as "the project's approved reference set" for the command line? → A: The MG-669 reference manifest
  given with `--references`; only its `sources` are used (a `background` list is ignored by the search, as it only
  weights the screen report).
- Q: Should the screen run on every evaluated candidate or only on the final set? → A: Only on the final set (the
  result the caller receives); screening every evaluation would change the search's cost and is out of scope.
- Q: Which threshold does the search use? → A: The screen default (0.35, uncalibrated) with the MG-1243 run rule;
  no new option, so the search and `studio screen` agree on what a hit is.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Near-copies are flagged (Priority: P1)

An experiment runner searches from a song while giving the search one approved reference: the song itself (a dev
fixture). Candidates that are variations of the song near-copy the reference and are flagged in the result.

**Why this priority**: first acceptance row; today the reference list is always empty.

**Independent Test**: `core.qd_reference_screen`.

**Acceptance Scenarios**:

1. **Given** a dev song and one approved reference equal to it, **When** the search runs with the flag policy,
   **Then** the result has `reference_screen` with the policy, the reference labels and one entry per final-set
   candidate (id, outcome, max overlap, the labels it matched), at least one candidate is flagged (`hit`), and the
   final set is unchanged (the planted failure "empty reference list" flags nothing).
2. **Given** the same search with one approved reference unrelated to the song, **When** it runs, **Then** the
   flagged list is empty.
3. **Given** the same search with the exclude policy, **When** it runs, **Then** no flagged candidate remains in the
   final set, the number excluded is reported and the final-set size counts only the kept candidates.

---

### User Story 2 - No references, same results (Priority: P1)

**Independent Test**: the existing diversity search and `studio lab qd` tests and goldens, unchanged.

**Acceptance Scenarios**:

1. **Given** no references, **When** the search runs, **Then** its result is byte-identical to today's (no
   `reference_screen` field), and the existing fixtures and goldens pass unchanged (the planted failure: a search
   that refuses to run without references).

---

### User Story 3 - On the command line (Priority: P2)

**Independent Test**: `cli.qd_reference_screen`.

**Acceptance Scenarios**:

1. **Given** `studio lab qd --song S --references R` where R lists S as an approved reference, **When** it runs twice,
   **Then** the outputs are byte-identical and `reference_screen.flagged` is not empty.
2. **Given** `--reference-policy exclude`, **When** it runs, **Then** no flagged id is in `final_set`.
3. **Given** `--reference-policy nosuch` or `--reference-policy` without `--references`, **When** it runs, **Then**
   it exits with the usage class (2); a reference with a refused provenance exits with the screen's refusal (5).

### Edge Cases

- References are checked before the search starts: a bad reference set stops the search with the screen's error, and
  no candidate is generated.
- If the exclude policy removes every candidate, the final set is empty and the report says how many were excluded.
- The screen uses the default MG-669 threshold (0.35, uncalibrated) and the MG-1243 run rule; the report names both.
- Order of `reference_screen.items` follows the final set before exclusion.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The search MUST accept an optional list of approved references (label, provenance, lines) and a policy
  `flag` (default) or `exclude`.
- **FR-002**: With references, every final-set candidate MUST be screened with the MG-669 screen; a candidate whose
  outcome is `hit` is flagged.
- **FR-003**: The result MUST carry `reference_screen`: policy, threshold, reference labels, items (id, outcome,
  max_overlap, run_hit, matched labels), flagged ids and the number excluded.
- **FR-004**: With the exclude policy, flagged candidates MUST be removed from the final set and the final-set figures
  (size, descriptor distances, fingerprint figures) MUST describe the kept candidates.
- **FR-005**: Without references the result MUST be unchanged, byte for byte, and no `reference_screen` is written.
- **FR-006**: References are validated before the search; refused provenance or labels stop it with the screen's
  error code.
- **FR-007**: `studio lab qd` MUST offer `--references FILE` (the MG-669 manifest) and `--reference-policy flag|exclude`.
- **FR-008**: Offline, deterministic, Qt-free in the engine.

### Key Entities

- **Reference screen result**: policy, threshold, labels, items, flagged ids, excluded count.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With the song as its own approved reference at least one candidate is flagged; with an unrelated
  reference none is.
- **SC-002**: With the exclude policy no flagged id remains in the final set.
- **SC-003**: Without references the existing diversity search and `lab qd` tests and goldens pass unchanged.
- **SC-004**: Reruns are byte-identical.

## Assumptions

- "The project's approved reference set" is the MG-669 reference manifest (provenance `original` or `approved:...`);
  the engine refuses anything else.
- Screening happens after the search, on the final set; it does not steer the search (a later feature may).
- All fixtures are synthetic or project-owned.
