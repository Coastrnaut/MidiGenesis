# Feature Specification: MG-2400 Extends MG-253 Multi-seed semantic diversity (within-voice interval, disabled strategies)

**Feature Branch**: `feat/spec-ahead-10` (spec directory `2400-mg-2400-extends-mg-253-multi-seed-semantic-diversity`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2400: Extends passed MG-253 Multi-seed semantic diversity. AC-1 measure the melodic interval within a voice, not across the merged event stream (test addition). AC-2 assert that disabled strategies are recorded with their reason and excluded from diversity enforcement; the self-test must plant a disabled strategy (catalog_tool.cpp:489). Tests backlog.r8_127.ac01 and ac02 with planted faults."

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead, owner decisions 311 and 323): documented reversible defaults, not owner approvals.

- Q: How are notes assigned to voices? → A: Notes in onset order (ties by pitch descending); each note joins the open voice whose last pitch is nearest, if that distance is at most 7 semitones and that voice has no note at the same onset; otherwise it starts a new voice. Ties between voices go to the voice started first. The interval token of a note is its step from the previous note of its voice (0 for a voice's first note), clamped to +-12 as in MG-253.
- Q: Which note's interval enters an onset event of the within-voice variant? → A: The top note's, as in MG-253; only the reference note changes (the previous note of the top note's voice instead of the previous onset's top note).
- Q: How is the disable reason shown in the report? → A: As "`id` (disabled: REASON)" in the existing disabled list; the line format for the empty case ("none needed") is unchanged.
- Q: What error does disabling without a reason give? → A: `registry.bad_reason` (empty or whitespace-only reason) on the new route; the existing switch is unchanged because existing tests disable through it, and re-enabling through either route clears the reason.
- Q: Who uses the within-voice variant in this feature? → A: Only the diversity self-test and the feature check; enforcement keeps the MG-253 descriptor (FR-003).

## User Scenarios & Testing *(mandatory)*

MG-253 compares the outputs of each generation strategy across eight seeds with a structural descriptor of the note
data. One part of that descriptor is the melodic step from one onset's top note to the next onset's top note. When a
strategy alternates two voices (a high line and a low line on separate onsets), that step jumps between the voices and
measures the leap between registers, not the movement of either line.

### User Story 1 - Interval measured inside a voice (Priority: P1)

A catalogue maintainer wants the melodic step read inside each voice, so two strategies that differ only in how two
lines interleave are not reported as different, and a single line's real contour is what is compared.

**Why this priority**: AC-1; the descriptor is the base of every MG-253 diversity verdict.

**Independent Test**: a planted output with a high line moving by step and a low line moving by step, interleaved on
alternate onsets. The within-voice reading gives steps of at most 2 semitones; the event-stream reading (MG-253) gives
leaps of an octave or more. A second planted output with the same two lines on the same onsets in another interleaving
gives the same within-voice interval tokens.

**Acceptance Scenarios**:

1. **Given** the interleaved two-line output, **When** the within-voice descriptor is computed, **Then** every interval token is within 2 semitones.
2. **Given** the same output, **When** the MG-253 descriptor is computed, **Then** it is unchanged (byte-identical shingles) and its interval tokens show the leaps.
3. **Given** a single-line output, **Then** the within-voice and event-stream interval tokens are identical.

---

### User Story 2 - Disabled strategies are recorded and excluded (Priority: P1)

A maintainer disables a strategy and must give a reason. The diversity report lists it with that reason and the
diversity checks neither run it nor report violations for it.

**Why this priority**: AC-2; the exclusion exists in the check but nothing asserts it, and no reason is recorded.

**Independent Test**: the diversity self-test plants a registry with one strategy disabled with a reason and a
seed-policy defect on that strategy. The report lists the strategy with the reason; no violation names it; the run
count excludes it.

**Acceptance Scenarios**:

1. **Given** a strategy disabled with reason "replaced by X", **Then** the diversity report lists the id with that reason.
2. **Given** the disabled strategy would violate its seed policy if run, **Then** no violation names it and it is never run.
3. **Given** an attempt to disable a strategy through the new route without a reason, **Then** it is refused with a clear error; **given** a strategy disabled through the existing switch, **Then** it is listed as "no reason recorded".
4. **Given** the current catalogue (no strategy disabled), **Then** the committed diversity report is unchanged.

### Edge Cases

- Re-enabling a disabled strategy clears its reason.
- A disabled strategy still appears in the catalogue census (MG-3692 rows), unchanged.
- Notes starting together cannot share a voice (one note per voice per onset); chord notes go to separate voices.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A within-voice descriptor variant MUST compute the interval token from the previous note of the same voice; the existing MG-253 descriptor, its distances, classes and the committed diversity report MUST stay byte-identical.
- **FR-002**: Voices MUST be assigned deterministically from the note data alone (rule in Clarifications).
- **FR-003**: Switching the enforced diversity checks to the within-voice variant changes stored verdicts and is not done here; it is a proposed follow-up that needs a lead or owner decision (it is not a CHART input, so no research ruling is needed).
- **FR-004**: A new disable route MUST record a non-empty reason and refuse an empty one; the existing enable/disable switch keeps working unchanged (used by existing tests), and a strategy disabled through it is reported as "no reason recorded".
- **FR-005**: The diversity report MUST list each disabled strategy with its reason; disabled strategies MUST NOT be run by the diversity checks and MUST NOT appear in violations.
- **FR-006**: The diversity self-test MUST plant a disabled strategy and fail if it is run, named in a violation, or listed without its reason.
- **FR-007**: No metric registry row; no metric value or stored score changes.

### Key Entities

- **Voice**: an ordered line of notes from one strategy output.
- **Disabled entry**: strategy id and reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the interleaved planted output 100% of within-voice interval tokens are within 2 semitones and the MG-253 descriptor is byte-identical (backlog.r8_127.ac01).
- **SC-002**: The planted disabled strategy is listed with its reason, never run, and named in 0 violations (backlog.r8_127.ac02).
- **SC-003**: Each check fails with its planted fault (ac01: the variant falls back to the event stream; ac02: the disabled strategy is run and enforced).
- **SC-004**: `catalog.semantic_diversity` stays green with the committed report unchanged.

- **SC-005**: The within-voice descriptor of a strategy output costs at most twice the MG-253 descriptor of the same notes.

## Assumptions

- No strategy is disabled in the catalogue today ("none needed" in the committed report), so recording reasons changes no committed output.
- Offline, deterministic, Qt-free.

## Notes

- Proposed follow-up (not split now): adopt the within-voice descriptor for enforcement after reviewing which seed-policy verdicts change.
