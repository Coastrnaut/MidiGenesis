# Feature Specification: MG-2701 Extends MG-743 near-duplicate representations (grouping, suppression, flag rates, section queries)

**Feature Branch**: `feat/spec-ahead-10` (spec directory `2701-mg-2701-extends-mg-743-near-duplicate-representations-in-the-shared`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2701: extends passed MG-743. Candidates with equal note fingerprints grouped as one distinct output (separate from metric ties) and reported as one parameter neighbourhood; near-duplicate suppression on musical similarity that keeps the top candidate; MGL fixtures with transposed, re-timed, segment-shuffled and melody-altered copies with per-type flag rates; similar-section query without copy warning; a within-song verse-repeat flag with threshold and report; per-representation deterministic goldens bound independently. Tests backlog.r8_428.ac01..ac07."

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is a documented, reversible default chosen by the agent, not an owner approval.

- Q: Which representation and threshold does suppression use by default? → A: Interval, all voices, the MG-743 default n, whole song, threshold 0.8 (the MG-270 and MG-1231 near-copy default); the caller may pick contour or onset and a threshold in (0, 1].
- Q: When does a copy count as flagged in the flag-rate table? → A: When its whole-song resemblance to its source in that representation is at or above 0.8; the table states the threshold and n.
- Q: How are the four copy types made? → A: Transposed: every pitched note +5 semitones. Re-timed: every onset and length scaled by 3/2. Segment-shuffled: 4-bar blocks reordered by a permutation with no fixed block, drawn from the project's seeded random stream with seed 2701 (a song with fewer than two blocks is left out of the shuffled row and the row states how many were left out). Melody-altered: every fourth note of the top line moved +2 semitones. Each copy is written as MGL from the 24 frozen R6-004 songs that the MG-743 invariance check reads (tests/fixtures), and read back. (2026-12-25: one copy is about 60 KB of MGL and the set about 5 MB, so the check writes the MGL each time and the repository keeps the list of copies with the SHA-256 of their notes, `tests/r6/autonomy/similarity_repr/copies.tsv`; a copy that differs fails ac04.)
- Q: Where are the results shown? → A: As Qt-free library functions with JSON and text forms, read by the check program; no CLI, MCP or GUI surface in this feature (a later id may add one).
- Q: How is "unknown" similarity treated in grouping and suppression? → A: Never as similar: an unknown candidate stays its own output and is kept, marked unknown.

### Session 2026-12-27

Repair of the outside reader's findings (gate 9, requirements-read.md), no question asked, no behaviour changed.

- Q: What happens in the scenarios that named no action? → A: The step their story describes: grouping (US1), suppression (US2), the flag-rate report (US3), the section query (US4) or the golden cases (US5) run.
- Q: Is "nothing here is a legal determination" something to test? → A: No. It says how the results are to be read, so it is an assumption and no longer part of FR-008.

## User Scenarios & Testing *(mandatory)*

MG-743 gives one detector library with three representations (interval, contour, onset) and exact resemblance and
containment. A person choosing among ranked candidates still sees byte-identical candidates as separate options, the
ranking archive merges by objective-vector closeness rather than musical similarity, and there is no per-transform
flag rate, no within-song section query and no per-representation golden.

### User Story 1 - Identical candidates shown once (Priority: P1)

A person reviewing a ranked candidate list sees candidates whose notes are identical as one distinct output, with the
member ids listed as one parameter neighbourhood, separate from candidates that merely tie on metric values.

**Why this priority**: AC-1 and AC-2 of the ledger; six byte-identical candidates were ranked separately.

**Independent Test**: a pool of nine candidates in which 039-044 have identical notes and 045-047 differ but tie on
metric values. The grouping lists one group {039..044} and three single candidates; the metric tie stays three outputs.

**Acceptance Scenarios**:

1. **Given** the pool, **When** grouping runs, **Then** 039-044 are one group named by its best-ranked member, with all six ids listed.
2. **Given** two candidates with equal metric values and different notes, **When** grouping runs, **Then** they stay two outputs.
3. **Given** a candidate without music (missing id), **When** grouping runs, **Then** it stays a single output with its fingerprint unknown.

---

### User Story 2 - Near-duplicate suppression keeps the top candidate (Priority: P1)

A person asks for a diverse shortlist; near duplicates are removed by musical similarity (MG-743 resemblance), walking
the ranked list from the top, so the top candidate is always kept.

**Why this priority**: AC-3; filtering must never drop the best candidate.

**Independent Test**: a ranked list in which candidate 2 is a transposed copy of candidate 1 and candidate 3 differs.
With the interval representation and threshold 0.8, the shortlist is {1, 3} and the report names 2 as near duplicate of 1.

**Acceptance Scenarios**:

1. **Given** the ranked list, **When** suppression runs, **Then** the shortlist keeps rank 1, drops rank 2 naming rank 1 and its resemblance, keeps rank 3.
2. **Given** any pool, **When** suppression runs, **Then** the top-ranked candidate is in the shortlist.
3. **Given** unknown similarity (empty representation), **When** suppression runs, **Then** the candidate is kept and its resemblance is listed as "unknown", never dropped.

---

### User Story 3 - Per-transform flag rates on planted fixtures (Priority: P2)

A researcher wants to know how often each representation flags each kind of altered copy: transposed, re-timed,
segment-shuffled and melody-altered copies of fixture songs written as MGL.

**Why this priority**: AC-4; shows what each representation catches and misses.

**Independent Test**: a report table with one row per (copy type, representation): copies, flagged, rate, at the stated
threshold; transposed copies are flagged at rate 1.0 by interval; re-timed copies at rate 1.0 by contour.

**Acceptance Scenarios**:

1. **Given** the fixture set, **When** the flag-rate report is made, **Then** the table has 4 x 3 rows with counts and rates, and the threshold and n are stated.
2. **Given** a flag-rate report of the fixture set, **When** the report is made again, **Then** the table is byte-identical.

---

### User Story 4 - Similar sections and verse repeats inside a song (Priority: P2)

A producer asks which sections of a song are similar to each other. The answer lists section pairs with resemblance
per representation and uses the word "similar", never "copy". Verses whose interval resemblance reaches the stated
threshold are flagged "verse repeat" in a report that states the threshold.

**Why this priority**: AC-5 and the ledger's AC-2 (verse annotation).

**Independent Test**: a song with verse 1, chorus, verse 2 (verse 2 equals verse 1 transposed). The query lists the
verse pair with interval resemblance 1.0 and the verse-repeat flag; the text contains no "copy".

**Acceptance Scenarios**:

1. **Given** the song, **When** the section query runs, **Then** the verse pair is listed with its resemblance and flagged "verse repeat (threshold 0.8)".
2. **Given** a section with no pitched notes, **When** the section query runs, **Then** its pairs are "unknown", never 0 and never flagged.
3. **Given** a song without declared sections, **When** the section query runs, **Then** the query says so and returns no pairs.

---

### User Story 5 - Goldens bound per representation (Priority: P3)

A maintainer wants a change to one representation to fail a test named for that representation, with the others
still passing.

**Why this priority**: the ledger's AC-3 residual.

**Independent Test**: three cases, one per representation, each comparing its own golden; a planted change to contour
fails only the contour case.

**Acceptance Scenarios**:

1. **Given** unchanged code, **When** the golden cases run, **Then** all three cases pass and the existing combined golden still passes.
2. **Given** a change to one representation, **When** the golden cases run, **Then** only its case fails.

### Edge Cases

- A pool of one candidate: one output, shortlist of one.
- Threshold outside (0, 1]: refused with the existing `originality.bad_options` code.
- Sections overlapping or out of order: taken in start order as declared.
- Equal ranks in the ranked list: order as ranked (input order on ties, as the ranking gives).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Grouping MUST put candidates whose notes are identical (same pitch, start, length and velocity on every track, track order kept) into one group named by its best-ranked member, separate from metric ties (ac01, ac02).
- **FR-002**: Near-duplicate suppression MUST walk the ranked list from the top, drop a candidate whose resemblance to an already kept one reaches the threshold, report what it was a near duplicate of and the resemblance, and always keep the top candidate (ac03).
- **FR-003**: A fixture set written as MGL MUST hold transposed, re-timed, segment-shuffled and melody-altered copies; a report MUST give per copy type and representation the copies, flagged count and rate at the stated threshold and n (ac04).
- **FR-004**: A similar-section query MUST list section pairs with resemblance per representation, "unknown" where a section has no notes, and never use the word "copy" (ac05).
- **FR-005**: A verse-repeat flag MUST mark verse pairs whose interval resemblance reaches the threshold (default 0.8), with the threshold in the report (ac06).
- **FR-006**: Each representation MUST have its own golden and its own test case (ac07); the MG-743 combined golden stays.
- **FR-007**: All of it is read-only and opt-in: the ranking, its archive, the MG-743 functions, the MG-270 batch diversity results and every stored project and score stay unchanged.
- **FR-008**: No metric registry row; no metric value or definition changes.

### Key Entities

- **Fingerprint group**: name (best-ranked member), member ids in rank order, fingerprint known or not.
- **Suppression entry**: id, kept or dropped, near duplicate of, resemblance or unknown.
- **Flag-rate row**: copy type, representation, n, threshold, copies, flagged, rate.
- **Section pair**: section a, section b, resemblance per representation (or unknown), verse-repeat flag.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The nine-candidate pool yields 4 outputs with the six identical candidates in one group (backlog.r8_428.ac01, ac02).
- **SC-002**: The suppression shortlist is {1, 3} and the top candidate is kept in every planted pool (backlog.r8_428.ac03).
- **SC-003**: The flag-rate table has 12 rows; interval flags transposed copies at 1.0 and contour flags re-timed copies at 1.0 (backlog.r8_428.ac04).
- **SC-004**: The planted song lists the verse pair at resemblance 1.0, flags it, and its text contains no "copy" (backlog.r8_428.ac05, ac06).
- **SC-005**: A planted change to one representation fails exactly one of the three per-representation cases (backlog.r8_428.ac07).
- **SC-006**: Each case fails with its planted fault (MG-743 behaviour restored); existing `core.r6_simrepr_*` tests stay green.
- **SC-007**: Grouping and suppression of 240 candidates finish in under 1 second.

## Assumptions

- "Equal fingerprint" means identical notes as listed in FR-001 (byte-identical music); transposed or re-timed copies are near duplicates, not equal.
- Fixture copies are generated from the frozen MG-743 fixture songs by documented transforms; no copied music.
- "Verse" means a section whose label starts with "verse" (case-insensitive).
- The results are measurements; nothing here is a legal determination (until 2026-12-27 part of FR-008).

## Notes

- **Proposed splits** (about 5 h together): MG-2701a grouping and suppression (US1, US2; ac01-ac03); MG-2701b fixture flag rates and per-representation goldens (US3, US5; ac04, ac07); MG-2701c section query and verse flag (US4; ac05, ac06).
- No CHART input changes; no research ruling needed.
