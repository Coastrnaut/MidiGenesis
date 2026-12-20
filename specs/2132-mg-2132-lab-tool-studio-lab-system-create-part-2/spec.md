# Feature Specification: Role-guarded, diverse lab shortlist

**Feature Branch**: `feat/g-lab-2`
**Created**: 2026-12-20
**Status**: Draft
**Input**: MG-2132 (lab tool, system: create, part 2: studio lab shortlist; source CAP-0510). AC-2: The lab shortlist
ranks drum fills only against fills, never against grooves, reports a parameter dead zone where values give the same
output, and lists at most one entry per strategy unless their values differ. Test
backlog.cap_0510b.ac01_role_guarded_diverse_shortlist [fail: Fills are ranked against grooves, or one strategy fills
three slots with equal values.]

## Current state on main

`runLabCycle` ranks every valid candidate of a cycle on one Pareto ranking and draws the shortlist (5 entries) in rank
order, skipping only semantic near-duplicates (MG-1232). In the committed drum cycle c08 the tom fill `pc_tom_fill`
holds shortlist slot 2 between grooves: a fill ranked against grooves. Two entries of one strategy may share a
shortlist when their notes differ even if every measured value is equal. MG-1261 flags a sampled candidate whose notes
equal the default candidate's (`no_effect`), but no report names the parameter values that give one output (a dead zone).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Fills compete with fills (Priority: P1)

A researcher running a drum cycle gets fills and grooves ranked in separate classes, so a fill is never placed above or
below a groove on one scale, and the shortlist holds the best of each class.

**Independent Test**: run the c08 drum cycle; every fill candidate carries rank class `drum_fill`, every groove
`drum_groove`; ranks are 1..n within each class; the shortlist is the class rankings interleaved by rank.

**Acceptance Scenarios**:

1. **Given** a cycle with drum fills and grooves, **When** it runs, **Then** each class is ranked on its own (ranks 1..n
   within the class) and each candidate states its class.
2. **Given** a cycle with one class only (every non-drum cycle, a drum cycle without fills), **Then** ranks, fronts,
   shortlist and report bytes are unchanged.
3. **Given** a report whose fills were ranked with the grooves (planted), **Then** the check reports it.

### User Story 2 - One strategy, one slot unless values differ (Priority: P1)

**Acceptance Scenarios**:

1. **Given** two candidates of one strategy whose measured values are all equal, **When** the shortlist is drawn,
   **Then** only the better-ranked one is listed.
2. **Given** a report where one strategy holds three slots with equal values (planted), **Then** the check reports it.

### User Story 3 - Dead zones are reported (Priority: P2)

**Acceptance Scenarios**:

1. **Given** candidates of one strategy, role and seed with different parameter values and the same output
   (fingerprint), **When** the cycle runs, **Then** the report lists a dead zone: strategy, role, seed, the candidate ids
   and, for each parameter that differs, its lowest and highest value in the group.
2. **Given** a report that drops a dead zone (planted), **Then** the check reports it.

### Edge Cases

- A strategy is a fill when its id has the word `fill` or `fills` (`tr_drum_fill`, `pc_tom_fill`,
  `pc_phrase_boundary_fills`); class is only set for drum-role candidates.
- Unknown values: two value lists are equal only when every entry is known and equal or both unknown.
- Fewer candidates than slots: the shortlist may hold fewer than 5 entries.

## Clarifications

### Session 2026-12-20

- Q: How are fills told from grooves? → A: By strategy id (the word fill or fills), for drum-role candidates only; the
  strategy catalog has no fill category. (Lead decision, reversible.)
- Q: How do the class shortlists combine into one list of 5? → A: Interleaved by within-class rank (rank 1 of each class,
  then rank 2, ...), grooves before fills on a tie, each entry still passing the near-duplicate and same-strategy rules.
- Q: What are "values" in "unless their values differ"? → A: The measured metric values of the candidate (the report's
  `values`), compared exactly.
- Q: Is this a metric change? → A: No metric or CHART reading changes; ranks and shortlists of cycles with fills and
  grooves, the same-strategy rule and the new `rankClass`/`deadZones` report fields change the lab report. The committed
  cycle fixtures that change (drum cycles, and any cycle with dead zones or equal-valued same-strategy entries) are
  re-recorded in the same commit and listed in the hand-back; reviews and promoted presets are kept valid.
- Q: What happens to a review or promoted preset whose candidate leaves a shortlist? → A: Promoted presets must still
  reproduce (catalog.discovery_lab). A promoted candidate that leaves its shortlist is a blocker reported to the lead,
  never silently dropped; a rejected or noted candidate that leaves it has its review decision removed with a note in
  the re-recording commit.

## Requirements *(mandatory)*

- **FR-001**: When a cycle holds drum-role candidates of both classes, they MUST be ranked within their class
  (`drum_fill` or `drum_groove`) and other candidates form a third class; otherwise the cycle keeps one ranking. A
  candidate's report entry states its class when it has one.
- **FR-002**: The shortlist MUST interleave the class rankings by rank (grooves first on a tie) and keep the cap of 5.
- **FR-003**: The shortlist MUST NOT admit a candidate whose strategy already holds a slot with equal measured values.
- **FR-004**: The report MUST list dead zones (JSON `deadZones`, Markdown section) as defined in User Story 3.
- **FR-005**: Cycles with one class, no dead zone and no equal-valued same-strategy entries MUST produce byte-identical
  reports.
- **FR-006**: A check (lab_tool `role-guard`) MUST verify FR-001..FR-004 on the committed drum cycles and refuse three
  planted reports (fills ranked with grooves; one strategy in three slots with equal values; a dead zone dropped).

## Success Criteria *(mandatory)*

- **SC-001**: In c08 no fill shares a ranking with a groove and the shortlist holds at least one fill and one groove.
- **SC-002**: No shortlist of any committed cycle holds two entries of one strategy with equal values.
- **SC-003**: c03 reports the dead zone of `drums_ambient_pulse` (its two no-effect samples).
- **SC-004**: All three planted reports are refused; `catalog.discovery_lab` still reproduces every cycle.

## Assumptions

- The ranking itself (MG-274 objectives, Pareto fronts, unknowns incomparable) is unchanged inside each class.
