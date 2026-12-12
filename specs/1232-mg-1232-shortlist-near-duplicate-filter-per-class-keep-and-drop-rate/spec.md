# Feature Specification: Shortlist near-duplicate filter per-class keep and drop rates

**Feature Branch**: `feat/mg-1232-1272-lab` (spec folder `specs/1232-mg-1232-shortlist-near-duplicate-filter-per-class-keep-and-drop-rate`)

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1232 (Round 8 backlog, source group PG-08, key CX015-0513; owner-started with Round 8, OD-R8-16).
Scope: "The discovery-lab semantic near-duplicate filter (shortlist) is tested on the same planted classes and reports
per-class keep/drop rates." AC-1: on the planted set, the shortlist report gives keep/drop counts per class (near-copy,
distinct) [pass: planted set shared with PG-07 / fail: report with one total only]. AC-2: near-copies by transposition
are dropped and the inversion pair is kept, or the report states the failure [pass: same set / fail: threshold that
drops everything]. Nearest passed: MG-253 (semantic descriptor), MG-255 (discovery lab).

## Clarifications

### Session 2026-12-12

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: Where does the per-class report run: a studio command for users, or the generators test tool? → A: The generators
  test tool (`lab_tool shortlist-classes`, run by CTest); the planted set is a test fixture, not product data. The
  shared filter routine it calls is the product code.
- Q: What is the anchor melody? → A: Sixteen eighth-note pitches in D minor over two bars of the catalog fixture
  context (D4 F4 A4 G4 F4 E4 D4 C4 D4 E4 F4 G4 A4 Bb4 A4 G4, velocity 90, one onset per eighth), so every member has
  enough events for 3-shingles.
- Q: How are the inversion and the retrograde formed? → A: Inversion = chromatic mirror about the first pitch (p' =
  2*p0 - p), same rhythm and velocities; retrograde = the pitch order reversed on the same onsets.
- Q: What order does the filter see? → A: Anchor first, then near-copies (+12, -12, +5), then distinct members
  (inversion, retrograde), the order a rank list would give; a member is dropped when its distance to any already kept
  item is strictly below the threshold.

## User Scenarios & Testing *(mandatory)*

The users are research (who read the lab shortlist and need to know what its near-duplicate filter really removes) and
the gate (which must catch a filter that silently drops everything or nothing).

### User Story 1 - Per-class keep and drop counts on a planted set (Priority: P1)

A maintainer runs the lab's shortlist filter on a planted set: one anchor melody, a near-copy class (the anchor
transposed by an octave up, an octave down and a perfect fourth up) and a distinct class (the anchor's inversion and its
retrograde). The report lists, for each class, how many members were kept and how many dropped, with the rates, and
names every member with its decision and its distance to the nearest kept item.

**Why this priority**: AC-1; a single total hides which class the filter got wrong.

**Independent Test**: CTest `catalog.lab_shortlist_classes` runs the planted report and checks that it has one row per
class with kept, dropped, keep rate and drop rate.

**Acceptance Scenarios**:

1. **Given** the planted set, **When** the class report runs, **Then** it prints a `near-copy` row and a `distinct` row,
   each with kept, dropped, keep rate and drop rate, and no single-total-only output.
2. **Given** the planted set, **When** the class report runs, **Then** every member is listed with its class, decision
   (kept or dropped) and nearest distance.

---

### User Story 2 - Verdict on transposed copies and the inversion pair (Priority: P1)

The report states whether every transposed near-copy was dropped and whether the anchor and its inversion were both
kept. Where the filter's measured behaviour differs from that expectation (for example a transposition that is not
an octave changes the key-relative pitch classes, so the filter keeps it), the report names the member and states the
failure instead of hiding it.

**Why this priority**: AC-2; the test must catch a threshold that drops everything.

**Independent Test**: the same CTest checks the inversion verdict line; the planted-defect CTest
`catalog.lab_shortlist_classes_planted` runs the report with a threshold above every possible distance (drops
everything) and must see the report state that the inversion pair was not kept and exit non-zero.

**Acceptance Scenarios**:

1. **Given** the planted set and the product threshold, **When** the report runs, **Then** it prints
   `inversion pair kept: yes` and, for the near-copies, either `transposed near-copies dropped: all` or a
   `filter miss:` line naming each transposed copy that was kept with its distance.
2. **Given** a threshold that drops everything, **When** the report runs, **Then** it prints
   `inversion pair kept: no (FAIL)` and exits with code 1.

### Edge Cases

- Ties at the threshold: a member exactly at the threshold distance is kept (the filter drops strictly closer items,
  as the lab does today).
- An empty class (no member) is reported with kept 0, dropped 0 and rates `n/a`, never a division by zero.
- The class report does not apply the shortlist size cap (5); it measures the filter alone.
- The lab cycle reports and their committed copies are unchanged by this feature (the filter decision is the same
  code, only exposed).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The lab's shortlist near-duplicate decision MUST be one shared routine used both by the lab cycle and by
  the class report, so the report measures the product filter and not a copy.
- **FR-002**: The planted set MUST be built in code from one anchor melody in the catalog fixture context (D minor):
  near-copy class = anchor transposed +12, -12 and +5 semitones; distinct class = the anchor's inversion about its first
  pitch and its retrograde. It is shared with PG-07 (MG-1231) as the same named members.
- **FR-003**: The class report MUST give, per class, kept, dropped, keep rate and drop rate (three decimals, `n/a` for
  an empty class), and per member: name, class, decision and nearest distance to an already kept item (three decimals; 1.000 when nothing is kept yet).
- **FR-004**: The report MUST print `inversion pair kept: yes|no` and either `transposed near-copies dropped: all` or one
  `filter miss: <member> kept at distance <d>` line per transposed copy that was kept.
- **FR-005**: The report MUST exit 1 when the inversion pair is not kept or when no member of the near-copy class
  is dropped (a filter that keeps everything); otherwise 0. A filter miss on a single member is stated, not hidden, and
  does not by itself fail. A bad option (threshold not a number in 0..2) exits 2.
- **FR-006**: A planted-defect run with a threshold that drops everything MUST be detected (exit 1, `inversion pair
  kept: no (FAIL)`).
- **FR-007**: The feature MUST NOT change any committed lab cycle report, promotion or fingerprint.

### Key Entities

- **Planted member**: name, class (near-copy or distinct), notes.
- **Class row**: class, kept, dropped, keep rate, drop rate.

## Success Criteria *(mandatory)*

- **SC-001**: The report gives two class rows (near-copy, distinct) with counts and rates on every run.
- **SC-002**: The inversion pair is kept with the product threshold, and the drop-everything planted defect is detected
  in 100% of runs.
- **SC-003**: Every transposed copy is either dropped or named in a `filter miss` line (0 silent misses).
- **SC-004**: All eight committed lab cycles still reproduce byte for byte.

## Assumptions

- "Planted set shared with PG-07" means the same anchor and members that MG-1231 tests in the diversity archive; this
  feature defines them in the generators test tool, and MG-1231 may reuse the names.
- The product threshold is MG-253's near-duplicate distance (0.20); this feature does not tune it.
- The report is a measurement of note data, not a quality judgement; no listening is implied.
