# Feature Specification: Memory growth over many edits and a withheld claim on a loaded host

**Feature Branch**: `feat/g-originality-perf`

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-2561 (R8-288, rule-8 addition to the passed MG-542 performance baseline). Ledger AC-1: "show memory growth
over many edit @ performance-report [extension]. Test backlog.r8_288.ac01 [fail: planted: MG-542 behaviour reverted to
its passed state, so this ask fails]". AC-2: "Mark host load in result and withhold performance claim; generic host
metadata insufficient.; refusal/flag of optimisation claims from a loaded-host run".

## Clarifications

### Session 2026-12-20

- Q: Can the number of edits and the sampling step be chosen per run? → A: Yes, by two optional baseline options (growth edits and growth step, defaults 120 and 20); the step must divide the edits and both are at least 1, otherwise the run is refused as a usage error (FR-002a). Tests use small counts to stay bounded.
- Q: Which edit does each step apply, so the final song is predictable? → A: Edit i (1-based) sets the velocity of note (i - 1) mod 64 of the third track to 20 + (i mod 100); each edit is applied and saved durably before the next (FR-002).
- Q: How does the report check tell the two formats apart? → A: By the schema value: v1 (`mg.studio.baseline.v1`) keeps the MG-542 rules; v2 (`mg.studio.baseline.v2`) adds the growth and claim rules (FR-001, FR-006).
- Q: Is the edit-growth journey also timed like the others? → A: No; it records memory samples and its output hash only, not latency percentiles; the six MG-542 journeys keep their timing (FR-003).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The report shows how memory grows across many edits (Priority: P1)

An engineer runs the studio performance baseline. Today it reports one peak memory figure per journey, so a slow leak
across a long editing session is invisible. After this feature the report has an edit-growth journey: the studio applies
many durable note edits in a row, and the report lists the process memory (resident and private) at fixed edit counts,
the total growth from the first sample to the last, and the growth per edit.

**Why this priority**: it is AC-1, the extension the ledger asks for; without it a leak per edit cannot be seen.

**Independent Test**: run the baseline with only the edit-growth journey; the report holds the growth record with the
stated number of edits, one sample per fixed step (first at 0 edits), totals equal to last minus first and per-edit
growth equal to the total divided by the edits. A report from the MG-542 tool (no growth record) is refused by the
report check.

**Acceptance Scenarios**:

1. **Given** a baseline run, **When** the report is written, **Then** it carries the edit-growth journey with edits,
   step, samples, total growth (resident and private) and growth per edit, and every edit was a durable studio edit.
2. **Given** a current-format report without the edit-growth journey (MG-542 behaviour), **When** the report check runs,
   **Then** it fails and names the missing journey.
3. **Given** a growth record whose totals disagree with its samples, **When** the report check runs, **Then** it fails.

---

### User Story 2 - A loaded host withholds the performance claim (Priority: P1)

The report already records the processor load before and after the run. That alone does not stop a reader drawing a
claim from a busy machine. After this feature every current-format report carries an explicit claim field: "measured"
when the host was not loaded, "withheld" with the load figures in the reason when it was. The report check refuses a
loaded-host report that does not withhold its claim, a report with no claim field, and any recorded baseline (the record
a performance or optimisation claim is made from) whose claim is withheld.

**Why this priority**: it is AC-2; generic host metadata was judged insufficient.

**Independent Test**: planted reports through the report check: loaded host + withheld passes as a smoke report; loaded
host + measured fails; claim missing fails; withheld used as a recorded baseline fails.

**Acceptance Scenarios**:

1. **Given** a run on a host above the load threshold before or after, **When** the report is written, **Then** its
   claim is "withheld" and the reason states the two load figures and that no performance or optimisation claim may be
   drawn from it.
2. **Given** a run on a host at or below the threshold, **When** the report is written, **Then** its claim is
   "measured".
3. **Given** a loaded-host report whose claim says "measured", **When** checked, **Then** it fails.
4. **Given** a withheld report checked as a recorded baseline, **When** checked, **Then** it fails ("a baseline record
   cannot come from a loaded host").
5. **Given** a current-format report with no claim, **When** checked, **Then** it fails.

### Edge Cases

- Earlier reports (the MG-542 format, including the two recorded MG-542 baselines) stay valid under their own rules;
  only current-format reports need the growth journey and the claim.
- The edit-growth journey fails (status failed with a reason) if any edit or durable save fails; a failed journey fails
  the report check as other journeys do.
- Memory may shrink between samples (the system can trim memory): growth may be negative; it is reported, never clamped.
- The load threshold is the existing one (more than half of all processors busy, rounded figures as stored).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The baseline tool MUST write a new report format version that adds the edit-growth journey and the claim;
  the previous version's reports MUST remain accepted by the report check unchanged.
- **FR-002**: The edit-growth journey MUST apply a fixed number of durable note edits (default 120) in one studio
  session on the baseline song (edit i sets the velocity of note (i - 1) mod 64 of the third track to 20 + (i mod 100),
  applied and saved durably before the next), taking a memory sample (resident and private bytes now, not peak) before
  the first edit and after every fixed step (default 20) edits.
- **FR-002a**: The run MAY set the number of edits and the step; both MUST be at least 1 and the step MUST divide the
  edits, otherwise the run is refused as a usage error before anything is measured.
- **FR-003**: The growth record MUST state: edits, step, samples (each with its edit count, resident bytes, private
  bytes), total resident growth and total private growth (last minus first sample), and private growth per edit (total
  divided by edits, rounded to two decimals; a checker accepts a difference up to 0.01). The journey has no latency percentiles; the six MG-542 journeys keep theirs.
- **FR-004**: The edit-growth journey MUST check that the song after all edits equals the expected song (a content hash
  recorded as the output hash), so the measured session really applied the edits.
- **FR-005**: Every current-format report MUST carry a claim with status "measured" or "withheld" and a reason;
  "withheld" exactly when the host was loaded, and its reason MUST name both load figures and say that no performance or
  optimisation claim may be drawn from the report.
- **FR-006**: The report check MUST refuse a current-format report that lacks the edit-growth journey, whose growth
  record is inconsistent (sample count, edit counts, totals, per-edit figure), that lacks the claim, whose claim
  disagrees with the loaded-host flag, or, when checking a recorded baseline, whose claim is "withheld".
- **FR-007**: The tests MUST assert structure and recorded fields only, never machine timing or memory amounts, and
  each MUST finish in under 60 seconds on the reference host.

### Key Entities

- **Edit-growth record**: edits, step, samples [{edits, working_set_bytes, private_bytes}], growth totals, per-edit
  growth, output hash, status.
- **Claim**: status (measured | withheld) and reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of current-format reports carry the growth record with (edits / step) + 1 samples.
- **SC-002**: 100% of loaded-host reports carry a withheld claim; 0 loaded-host reports are accepted as a recorded
  baseline.
- **SC-003**: The planted MG-542-format current report without growth, and each planted claim violation, are refused
  (each planted case gives exactly its stated error).
- **SC-004**: The two recorded MG-542 baselines still pass the report check.

## Assumptions

- "Many edits" is 120 durable edits in steps of 20 by default; enough to show a per-edit trend while keeping the smoke
  run short.
- The memory figures describe only the machine they were measured on, as for MG-542.
- Offline, no providers; synthetic stress song only.
