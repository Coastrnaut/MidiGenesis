# Feature Specification: MG-267 Development metrics

**Feature Branch**: `worktree-agent-a44911bbfdb06deb1` (spec directory `267-mg-267-development-metrics`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-267 Development metrics: Add motif edit distance, transformation diversity, thematic return timing, melodic novelty ratio and repetition balance. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Known transforms and original/shuffled controls. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blocker (offline, Qt-free, no new dependency, textbook transformation vocabulary).

- Q: What is "the motif" and how is the melody cut into comparable units? → A: The melody line's interval sequence iv (semitones) and inter-onset intervals ioi (ticks); cell j = iv[4j..4j+3] with ioi[4j..4j+3] (full cells only); cell 0 is the opening motif M. Declared Composition motifs are not used (they are generator metadata, not always present).
- Q: How is each later cell classified, and in which priority? → A: Intervals equal to M: repeat if every ioi ratio to M's ioi is exactly 1, augmentation if all ratios equal one constant > 1, diminution if one constant < 1, otherwise variation; else inversion (−M), retrograde (−M reversed), retrograde inversion (M reversed); else variation when the Levenshtein distance to M is <= 1; else other. Transformation diversity = number of distinct classes other than "other" (0..7).
- Q: What is the motif edit distance exactly? → A: Mean over later cells of the Levenshtein distance (unit insert, delete, substitute costs) between the cell's and M's interval sequences, in edits per cell (0..4).
- Q: How are thematic returns timed? → A: Exact occurrences of M's interval sequence at any interval position p (sliding, any transposition, rhythm ignored), including the opening; raw = mean gap between consecutive occurrence onsets (start of note p) in quarter notes; unknown when M occurs only once.
- Q: How are novelty and balance defined? → A: Novelty ratio = share of sliding four-interval windows at positions 1..n-4 whose interval sequence did not occur at any earlier position. Repetition balance = 4 x r x (1 - r) with r = share of later cells whose class is not "other" (1 for an even mix, 0 when all related or all new); kind conformance (an uncalibrated convention of balanced repetition), never a quality score.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - How the opening motif is developed (Priority: P1)

A composer wants to know how far the melody travels from its opening motif, which classical transformations
of that motif appear (repetition, inversion, retrograde, retrograde inversion, augmentation, diminution,
small variation) and how often the remaining material is related to the motif rather than new.

**Why this priority**: Development is the core of melodic writing; existing metrics count exact recurring
figures or compare fixed two-bar segments, but never recognise a transformed motif.

**Independent Test**: A melody whose four-interval opening motif is followed by its repeat, inversion,
retrograde, retrograde inversion, augmentation, diminution, a one-interval variation and one unrelated cell
reports each class correctly, mean motif edit distance 2.125 edits per cell and seven transformation classes.
The same notes with pitches in a fixed shuffled order report no related cell.

**Acceptance Scenarios**:

1. **Given** the developed fixture, **When** development metrics are computed, **Then** the per-cell classes are repeat, inversion, retrograde, retrograde inversion, augmentation, diminution, variation, other; transformation diversity = 7 classes; motif edit distance = 2.125 edits per cell.
2. **Given** the shuffled control (same onsets and pitches, pitch order permuted), **Then** transformation diversity = 0 and motif edit distance = 7.75 / 8 x 4 = 3.875 edits per cell.
3. **Given** each single transform following the motif, **Then** the class reported for it is the expected one.

---

### User Story 2 - Return, novelty and balance (Priority: P1)

A reviewer wants to know when the opening motif comes back (mean time between its exact returns, any
transposition), how much of the melody is new four-interval material, and whether related and new material
are mixed or one dominates.

**Independent Test**: Developed fixture: the motif occurs at 0, 960, 4800 and 6720 ticks: mean return gap
14/3 quarter notes; 23 of 32 later four-interval windows are new (0.71875); related share 7/8 gives balance
4 x 7/8 x 1/8 = 0.4375. Shuffled control: no return (unknown), novelty 1.0, balance 0.

**Acceptance Scenarios**:

1. **Given** the developed fixture, **Then** return timing = 14/3 quarter notes, novelty ratio = 23/32, repetition balance = 0.4375.
2. **Given** the shuffled control, **Then** return timing is unknown, novelty ratio = 1 and repetition balance = 0.
3. **Given** a melody that only repeats its motif, **Then** novelty ratio = 3/12 = 0.25 (only the three rotations of the motif are new) and repetition balance = 0 (all related) (analysis B1).

---

### User Story 3 - Unknown instead of zero (Priority: P2)

**Acceptance Scenarios**:

1. **Given** an empty composition or a melody shorter than two motif cells, **Then** edit distance, diversity and balance are unknown.
2. **Given** a melody whose motif never returns, **Then** return timing is unknown.
3. **Given** fewer than two four-interval windows, **Then** novelty ratio is unknown.

### Edge Cases

- The melody line follows the baseline policy (Lead track, else the pitched track with the highest mean pitch; top note per onset).
- Transposition is ignored everywhere (interval sequences); repeated pitches are intervals of 0.
- A cell matching several classes (e.g. a palindromic motif) takes the first class in the fixed priority order.
- A trailing partial cell (fewer than four intervals) is ignored.
- Augmentation and diminution require identical intervals and one constant inter-onset ratio above or below 1; a zero inter-onset interval in the motif leaves the ratio undefined and such a cell is a variation (analysis U2).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Add five metrics: motif edit distance, transformation diversity, thematic return timing, melodic novelty ratio and repetition balance, appended after the form family.
- **FR-002**: Each metric is registered with all fields; edit distance, diversity, return timing and novelty are neutral descriptors; repetition balance is a conformance metric that encodes an uncalibrated convention (an even mix), never a quality judgement.
- **FR-003**: Per-cell transformation classes and the motif return times are available to callers.
- **FR-004**: Unknown (never zero) per US3.
- **FR-005**: Non-redundancy with `melody.motif_recurrence`, `melody.phrase_development`, `interval.longest_repeat` and `longform.repetition_balance` is documented with fixtures where they disagree.
- **FR-007**: Exact semantics per Clarifications (cells of four intervals, class priority, Levenshtein edit distance, sliding exact returns, sliding-window novelty, balance 4r(1-r)).
- **FR-006**: The independent oracle recomputes all five on the seven reference fixtures with 0 mismatches; the 39 baseline values remain byte-identical.

### Key Entities

- **Cell**: four consecutive melody intervals (five notes) starting at interval 4j; cell 0 is the opening motif.
- **Transformation class**: repeat, augmentation, diminution, inversion, retrograde, retrograde inversion, variation, other.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Known-transform fixtures are classified 100% correctly; developed and shuffled values match the worked numbers within 1e-12.
- **SC-002**: Every metric separates the developed fixture from its shuffled control in the documented direction.
- **SC-003**: Oracle 0 mismatches; baseline 0 differences; registry 92 -> 97 metrics.

## Assumptions

- Normalizations: edit distance / 4, diversity / 7, return timing / 64 quarter notes (clamped), shares as is.
- Non-goals: no generation changes, no claim that more development is better, no recognition of transforms across voices.
- Read-only analysis; locks unaffected; offline; no new dependency.
