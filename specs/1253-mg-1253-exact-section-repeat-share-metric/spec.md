# Feature Specification: Exact section repeat share metric

**Feature Branch**: `feat/b1000-metrics-2` (group MG-1253, MG-1264, MG-1270, MG-1233, MG-1234)

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1253 (backlog group PG-29, source keys G-06 and CX015-0218; nearest MG-266). Scope: evaluate_metrics
reports the share of sections exactly repeating the previous section. AC-1: metrics_catalog lists the metric with its
definition and the literature source [pass: catalog golden / fail: metric missing]. AC-2: evaluate_metrics gives the
expected value on a planted fixture [pass: AAB form -> 0.5 of transitions / fail: any-earlier-section repeat counted].
Literature: Dai, Zhang and Dannenberg 2020, "Automatic Analysis and Influence of Hierarchical Structure on Melody,
Rhythm and Harmony in Popular Music", arXiv:2010.07518, Sec 4.1-4.2, which reports that 20% of sections exactly repeat
the previous section (recorded as source C15-R3 in the project's style-band source register, whose mapping table says that
no registry metric computes this share).

## Clarifications

### Session 2026-12-12

The run is autonomous: each question was answered with the recommended, reversible default.

- Q: Is a section compared with every earlier section or only with the one before it? → A: Only with the section directly
  before it, as the cited study measures it; returns after a gap belong to `form.repeated_block_coverage`.
- Q: Do percussion tracks count as content? → A: No. The measure is about pitched material; a looped drum track would
  make most neighbouring sections look alike.
- Q: Does the new metric enter a composite score or a style range? → A: No, it is only reported.

### Session 2026-12-26

Outside reader's requirements review of 2026-12-25; answers are the recommended options, taken autonomously under the
owner's standing rule (decision 449) as reversible decisions.

- Q: Which metamorphic relations does the metric declare, and with which verdict? → A: Nine. Invariant (the value
  must not change): transposition, tempo scaling, a whole-bar shift, track reordering, a channel remap that keeps the
  drum channel, enharmonic respelling and velocity scaling. Undetermined (declared as doubt, never asserted): a
  sub-beat time shift (section bounds are bars and do not move) and reordering the sections (it changes which sections
  are compared) (FR-008).
- Q: May the specification name the repository file that holds the literature source? → A: No; it names the source
  register by purpose and the source key C15-R3 only (Input).

## User Scenarios & Testing *(mandatory)*

The users are a person or agent reading the metric vector of a song, and a researcher comparing generated songs with the
published share.

### User Story 1 - See how often a section is simply played again (Priority: P1)

A person wants one number that says how many section changes are not changes at all, because the next section is the
same music again.

**Why this priority**: it is the feature (AC-2). Existing form metrics measure repeated bar blocks anywhere in the song
or the difference between neighbouring sections; none counts exact repeats of the previous section.

**Independent Test**: planted three- and four-section songs with known forms, read from the metric vector.

**Acceptance Scenarios**:

1. **Given** a song of form A A B, **When** it is measured, **Then** the share is 0.5: one of its two transitions
   repeats (AC-2 pass).
2. **Given** a song of form A B A, **When** it is measured, **Then** the share is 0: the third section repeats an
   earlier section, not the previous one (AC-2 planted failure).
3. **Given** a song of form A A' where A' differs from A by one pitch, or by one note length, or is A moved up a
   semitone, **When** it is measured, **Then** the share is 0.
4. **Given** a song with one section, or whose sections hold no pitched note, **When** it is measured, **Then** the
   value is unknown and the explanation gives the reason.

---

### User Story 2 - Find the metric and its source in the catalog (Priority: P1)

**Why this priority**: AC-1.

**Independent Test**: list the metric catalog.

**Acceptance Scenarios**:

1. **Given** the metric catalog, **When** it is listed, **Then** it holds `form.section_exact_repeat_share` once, with
   its definition and a source naming arXiv:2010.07518 (AC-1 pass).
2. **Given** a listing without the metric, **When** the same check is applied, **Then** it fails (AC-1 planted failure).

### Edge Cases

- Sections of different length in bars, or with different bar lengths (meter change), are never exact repeats.
- A transition between two sections without a pitched note is left out of the count: silence repeating silence says
  nothing about form. A transition with one silent section counts and is not a repeat.
- Loudness and drum notes are not compared. A repeat with other dynamics or another drum fill still counts as a repeat.
- Notes belong to the section in which they start. A note held past the section end keeps its full length in the
  comparison.
- Declared section labels are never read: two sections both named "verse" with different notes are not a repeat.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The registry MUST include `form.section_exact_repeat_share`: family `literature`, category Longform, kind
  descriptor, version 1, appended after the existing metrics so that their order and values do not change.
- **FR-002**: Sections MUST be taken in order of start bar (ties: stored order), leaving out sections of zero or
  negative length. The content of a section is the set of (track, start relative to the section start, duration, pitch)
  of the notes of positive duration on pitched tracks (not drums or percussion) that start inside it.
- **FR-003**: Two consecutive sections MUST count as an exact repeat only when they have the same number of bars, the
  same length of every bar and the same non-empty content.
- **FR-004**: The raw value MUST be exact repeats divided by compared transitions, where a transition is compared when
  at least one of its two sections has content. Normalized value = raw. Confidence = min(1, compared transitions / 6).
- **FR-005**: The value MUST be unknown, with the reason in the explanation, when there are fewer than two sections or
  no transition is compared.
- **FR-006**: The explanation of a known value MUST give the number of repeats and of compared transitions.
- **FR-007**: The registry entry MUST carry formula, units, direction ("more sections play the previous section again",
  never "better"), advisory range 0.05 to 0.4 (around the published 0.2; uncalibrated), scope, confidence, unknown
  conditions, overlap (`shared-input: form.repeated_block_coverage, form.section_contrast`), fixture and a source naming
  arXiv:2010.07518 and the adaptation to declared sections.
- **FR-008**: Every metric surface MUST show the metric through the registry, with one relation declaration row whose
  verdicts are: invariant under transposition, tempo scaling, a whole-bar shift, track reordering, a channel remap that
  keeps the drum channel, enharmonic respelling and velocity scaling; undetermined (doubt) under a sub-beat time shift
  and under reordering the sections. The metric MUST NOT enter a composite score, gate or style band. The computation stays in the
  Qt-free, offline core.

### Key Entities

- **Section content**: the notes a section starts, relative to its start, per track.
- **Transition**: two consecutive sections.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A A B gives 0.5, A B A gives 0, A A A gives 1, and the three near-repeats give 0, exactly.
- **SC-002**: The catalog lists the metric once, with a definition and the publication.
- **SC-003**: Every metric registered before this feature keeps its id, order and value on the reference fixtures.

## Assumptions

- The published share uses sections found from melody by structure analysis. Here the declared sections are used and all
  pitched tracks must match, which is stricter; the registry source says so. The published 20% is therefore a reference,
  not a calibrated band, and the frozen band mapping table is not changed.
- The relation-declaration table gains one row, so its hash changes; the earlier rows are unchanged. The lead handles
  the hash as for MG-1248..MG-1252.
