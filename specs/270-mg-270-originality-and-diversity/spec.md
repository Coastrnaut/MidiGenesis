# Feature Specification: MG-270 Originality and diversity

**Feature Branch**: `worktree-agent-ae7e36af59a69472a` (spec directory `270-mg-270-originality-and-diversity`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-270 Originality and diversity: Add transposition/tempo-invariant fingerprint matching, within-batch duplicate rates, nearest-neighbor distances and coverage. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Original synthetic overlap fixtures, no legal conclusion. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blocker (offline, Qt-free, fixtures are original and synthetic, no corpus).

- Q: What exactly is a fingerprint unit? → A: Per pitched track (not drums/percussion), the line of notes with duration > 0, top note per onset, in onset order. Step i (i >= 2) = (pitch interval p_i - p_(i-1) clamped to -12..12, rhythm class round(2 log2(IOI_i / IOI_(i-1))) clamped to -6..6, IOI_i = start_i - start_(i-1)). A unit is 4 consecutive steps (6 notes) of one line; a piece's fingerprint is the set of its units over all pitched tracks. Intervals make it transposition invariant; IOI ratios make it invariant to tempo maps and to uniform scaling of note values.
- Q: How are similarity, containment and distance defined? → A: Similarity = Jaccard |A n B| / |A u B| of the unit sets; distance = 1 - similarity; containment(A in B) = |A n B| / |A|. Unknown when either fingerprint is empty (fewer than 6 notes on every line). Every shared unit is reported with all its occurrences in both pieces (track index, first note start tick, last note end tick).
- Q: When is a batch item a duplicate, and what is the nearest-neighbor distance? → A: Item j is a duplicate when some earlier item i with a fingerprint has similarity >= 0.8 (default, configurable); duplicate rate = duplicates / items with a fingerprint (unknown with fewer than 2). Nearest-neighbor distance of an item = minimum distance to any other batch item with a fingerprint (unknown if none); mean and minimum over known items are reported.
- Q: How is coverage computed? → A: Coverage after Naeem et al. 2020 with k = 1: for each reference r with a fingerprint, radius_r = distance to its nearest other reference; r is covered when some batch item has distance to r strictly below radius_r or equal to 0 (strict, because disjoint material saturates at distance 1 and must not count as covering); coverage = covered / references with a fingerprint. Unknown with fewer than 2 such references or no batch item with a fingerprint.
- Q: Which references are accepted? → A: Provenance "original" or tags starting "project:fixture:" or "project:output:"; any other provenance refuses the whole analysis with error `originality.unapproved_reference`. References are passed in memory by the caller; nothing is fetched, cached or written. The MG-085 `ReferenceCorpus` / `screenOriginality` remain unchanged.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Find overlapping material regardless of key and tempo (Priority: P1)

A producer generating many candidates wants to know whether two pieces share melodic-rhythmic material even
when one is transposed, played at another tempo or written with longer note values, and exactly where the
shared passages are.

**Why this priority**: Exact-note comparison misses the most common forms of reuse (a figure moved to another
key or written in half time). Without invariant matching, duplicate or near-duplicate outputs go unnoticed.

**Independent Test**: an original synthetic melody compared with (a) itself transposed up 5 semitones, (b)
itself with every start and duration doubled, (c) itself under a different tempo map, (d) a version whose
first half is the melody and second half unrelated original material, (e) an unrelated original melody.

**Acceptance Scenarios**:

1. **Given** the melody and its transposition, augmentation or re-tempo, **When** compared, **Then** similarity = 1 and every shared passage is reported with its location in both pieces.
2. **Given** the half-overlap version, **Then** the similarity equals the exact share of shared fingerprint units (computed by hand in the fixture) and the reported matches lie only in the first half.
3. **Given** the unrelated melody, **Then** similarity = 0 and no match is reported.
4. **Given** any comparison, **Then** the report states it is a similarity measurement, not a legal determination of originality, infringement or non-infringement.

---

### User Story 2 - Diversity of a batch (Priority: P1)

A reviewer looking at a batch of generated pieces wants the within-batch duplicate rate, each item's
nearest-neighbor distance within the batch, and how well the batch covers a set of reference pieces from the
project's own fixtures or earlier outputs.

**Why this priority**: A batch can look large while containing near-copies; coverage shows whether the batch
spreads over the variety of the references or collapses onto a few.

**Independent Test**: a batch of five synthetic pieces where two are transpositions of a third; references of
three original pieces of which the batch reproduces one in a transposed form.

**Acceptance Scenarios**:

1. **Given** the batch, **When** analysed, **Then** duplicate rate = 2/5 (the two later copies), and the copies' nearest-neighbor distance is 0.
2. **Given** an all-distinct batch, **Then** duplicate rate = 0 and nearest-neighbor distances equal the hand-computed values.
3. **Given** the references, **Then** coverage = 1/3 (only the reference the batch reproduces lies within its own nearest-reference radius of a batch item).

---

### User Story 3 - Provenance and error paths (Priority: P2)

Comparisons use only material the project owns: its own fixtures and outputs, or explicitly original
material. Nothing is downloaded or stored from external corpora.

**Acceptance Scenarios**:

1. **Given** a reference whose provenance is not original or a project fixture/output, **Then** the batch analysis is refused with an explicit error.
2. **Given** a piece too short to fingerprint (or drums only), **Then** its similarities and distances are unknown, never 0 or 1.
3. **Given** a batch of one, **Then** nearest-neighbor distance and duplicate rate are unknown; **given** fewer than two references, **Then** coverage is unknown.

### Edge Cases

- Fingerprints use every pitched track (skyline: top note per onset), never drums; matches carry the track.
- Repeated material inside one piece counts once per distinct fingerprint unit (set semantics); occurrences are still all reported.
- Very large intervals and extreme rhythm ratios are clamped to fixed classes.
- The comparison is symmetric; containment (share of one piece found in the other) is reported in both directions.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Provide a transposition- and tempo-invariant melodic-rhythmic fingerprint of a composition and a pairwise comparison returning similarity, containment in both directions and located matches.
- **FR-002**: Provide batch analysis: within-batch duplicate rate (threshold-based), per-item nearest-neighbor distance, mean and minimum nearest-neighbor distance, and coverage of a reference set.
- **FR-003**: References are accepted only with provenance "original" or a project fixture/output tag; anything else is refused. No corpus is fetched or stored.
- **FR-004**: Every report carries a disclaimer that values are similarity measurements and not legal conclusions; no "original" / "infringing" verdict is produced.
- **FR-005**: Unknown rules per User Story 3.
- **FR-006**: An independent oracle recomputes fingerprints, similarities and batch statistics over the reference fixtures and derived variants with 0 mismatches.
- **FR-008**: Exact unit, similarity, duplicate, nearest-neighbor, coverage and provenance rules per Clarifications.
- **FR-007**: The 39 frozen baseline values, the registry, the composite and the existing MG-085 screening (`screenOriginality`) stay unchanged.

### Key Entities

- **Fingerprint unit**: a short sequence of consecutive (pitch interval, rhythm ratio class) steps of one track's line.
- **Match**: a shared fingerprint unit with its locations (track, start, end) in both pieces.
- **Batch report**: per-item nearest neighbors and distances, duplicate flags, coverage and the disclaimer.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All synthetic overlap fixtures reproduce their exact similarities (1, the hand-computed share, 0).
- **SC-002**: Duplicate rate, nearest-neighbor distances and coverage of the batch fixtures equal the hand-computed values.
- **SC-003**: Oracle 0 mismatches; baseline 0 differences; registry count unchanged (batch measures are not single-piece metrics).
- **SC-004**: 100% of reports include the no-legal-conclusion disclaimer.

## Assumptions

- Fixtures are original synthetic melodies written for the tests; no copyrighted music, no external corpus.
- Non-goals: no legal or originality verdict, no plagiarism detection against outside music, no audio fingerprinting, no new registry metric, no change to MG-085 screening.
- Read-only analysis; locks unaffected; offline; Qt-free; no new dependency.
