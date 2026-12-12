# Feature Specification: Commonness-weighted overlap in the screen report

**Feature Branch**: `feat/mg-1241-1245-screen` (group branch; feature MG-1242)

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1242 (ledger scope): "The screen report adds an optional commonness-weighted overlap (n-gram weights from a
declared background corpus) beside the unweighted share." Source group PG-18 (product, reference screen); source keys
P3-06, CX015-0537. Nearest feature: MG-669 (the screen command and report).

## Context

The MG-669 screen reports, for each match, the share of a reference line's melodic n-grams that the song also has.
Every n-gram counts the same, so a song that shares only a commonplace scale run with a reference scores as high as a
song that shares a short distinctive phrase of it. A weighted share, where n-grams found in many pieces of a declared
background corpus count less, lets the reader tell the two apart. It stays a measurement beside the unweighted share,
never a judgement of overlap risk or merit, and it is only computed when the person declares a background corpus.

## Clarifications

### Session 2026-12-12

Autonomous run: each answer is a reversible lead decision (CLAUDE.md "work autonomously").

- Q: Which lines of a background piece give its n-grams? → A: The same screened lines as a reference source (the top
  line of each pitched track), so a weight and an overlap count the same n-grams (FR-002).
- Q: Does the weighted overlap change the verdict? → A: No; it is shown beside the unweighted overlap and the outcome,
  hit flags and order stay unweighted (FR-005), because the threshold is calibrated (E04) on the unweighted share.
- Q: Is the MCP tool `score.screen` given a background corpus here? → A: No; the engine builder and the studio CLI take
  it, the MCP tool keeps its MG-669 contract and reports `weighting.status: absent` (scope bound).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A commonplace shared run weighs less (Priority: P1)

An experiment runner screens a song that shares only a scale run with a reference, and declares a background corpus in
which scale runs are common. The report shows a weighted overlap below the unweighted overlap for that match.

**Why this priority**: first acceptance row; it is the reason the weighting exists.

**Independent Test**: `core.screen_weighted` on synthetic material.

**Acceptance Scenarios**:

1. **Given** a reference whose first half is a scale run and second half a distinctive phrase, a declared synthetic
   background corpus whose pieces contain scale runs but not the phrase, and a song that quotes only the scale run,
   **When** the screen runs, **Then** the match's `weighted_overlap` is strictly below its `overlap`.
2. **Given** the same inputs, **When** the weights are read, **Then** they are not all 1 (the planted failure "weights
   all 1" would make the two values equal, which the check rejects).

---

### User Story 2 - A short distinctive quote weighs more (Priority: P1)

**Independent Test**: `core.screen_weighted`.

**Acceptance Scenarios**:

1. **Given** the same reference and corpus and a song that quotes only the distinctive phrase, **When** the screen runs,
   **Then** the match's `weighted_overlap` is strictly above its `overlap` (the planted failure "weights inverted"
   would put it below).

---

### User Story 3 - Without a background corpus nothing is invented (Priority: P1)

**Independent Test**: `core.screen_weighted` and `cli.screen_weighted`.

**Acceptance Scenarios**:

1. **Given** no background corpus, **When** the screen runs, **Then** no match carries `weighted_overlap`, and the
   report's `weighting` says `status: absent` with the reason "no background corpus declared".
2. **Given** a references manifest with a `background` list, **When** `studio screen` runs twice, **Then** the outputs
   are byte-identical, `weighting.status` is `weighted`, the corpus size and every background label with its
   provenance are reported, and every match carries `weighted_overlap`.
3. **Given** a background entry with provenance other than `original` or `approved:<note>`, an empty or duplicate
   background label, or an unreadable background file, **When** the screen runs, **Then** it fails with the MG-669
   error class (validation 5, I/O 3, parse 4) and prints no report; more than 64 background pieces is the usage
   class (exit 2).

### Edge Cases

- A background piece with no screenable line still counts toward the corpus size N (it simply contains no n-gram).
- A reference line with no n-grams has no match, so no weighted value is reported for it.
- An empty `background` list in a manifest is the same as no background corpus (`status: absent`).
- The weighting never changes the outcome or the match order (both stay on the unweighted overlap).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The screen MUST accept an optional background corpus: a list of labelled pieces with declared provenance
  (`original` or `approved:<note>`, as for reference sources), at most 64 pieces, labels 1..128 bytes and unique within
  the corpus. The references manifest MAY carry it as `background: [{label, provenance, file}]`.
- **FR-002**: The weight of an n-gram MUST be `1 + ln((N + 1) / (df + 1))`, where N is the number of background pieces
  and df the number of pieces whose screened lines contain that n-gram; n-grams are the MG-669 screen's n-grams.
- **FR-003**: With a background corpus, every match MUST carry `weighted_overlap` = sum of the weights of the shared
  n-grams divided by the sum of the weights of the reference line's n-grams, rounded to 6 decimals, beside the
  unchanged `overlap`.
- **FR-004**: Every report MUST carry `weighting`: with a corpus, `status: weighted`, the rule text, `pieces` (N) and
  the background labels with provenance (and file name and sha256 when read from files); without one, `status:
  absent` and `reason: "no background corpus declared"`, and no match carries `weighted_overlap`.
- **FR-005**: The outcome, `max_overlap`, hit flags and match order MUST stay on the unweighted overlap.
- **FR-006**: Read-only, offline (zero outbound connections, 0 USD), deterministic, Qt-free; files named by last path
  component and sha256 only.

### Key Entities

- **Background corpus**: labelled pieces with provenance; only their n-gram sets are used.
- **Weighting block**: status, rule, pieces, labels, or the reason it is absent.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the scale-run quote, weighted overlap < unweighted overlap.
- **SC-002**: For the distinctive quote, weighted overlap > unweighted overlap.
- **SC-003**: With no corpus, 0 matches carry a weighted value and the report states the reason.
- **SC-004**: Reruns give byte-identical reports; outcome and match order equal those without a corpus.

## Assumptions

- The weight is a smoothed inverse document frequency (Sparck Jones 1972) over the declared corpus only; nothing is
  fetched and no built-in corpus exists (reversible lead decision).
- All fixtures are synthetic or project-owned; no copied songs or corpora.
