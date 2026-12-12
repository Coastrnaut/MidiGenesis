# Feature Specification: Negative and positive controls N1-N4, P1-P2 (MG-1103)

**Feature Branch**: `round8/mg-1042-1110-expkit` (spec folder `specs/1103-mg-1103-negative-positive-controls`)

**Created**: 2026-12-09

**Status**: Draft (pipelined: specify..analyze; implement after MG-1045, MG-1050, MG-1102; P1 after MG-1059)

**Input**: User description: "MG-1103 (REV10 S-10, group G10): 0 USD control generator per dev brief: N1 base as
output, N2 deranged brief scoring (fixed derangement seed), N3 k=1,2,5 locked pitches +1, N4 scope checks on the
base, P1 scope-only regeneration with locks (after MG-1059), P2 hand-made acceptable edits for 10 briefs (research
notes); P3 undefined in rev10 section 11, parked pending research. Expected values written by research before the
run; generator links no oracle code; both product and oracle reproduce every value. Staging N1 and N3 first."

Source: `docs/lab/research-review-audit/rev10-round8-handoff.md` section 11 (research/paper at 32c168faf); plan
entry MG-1103 (owner "Add MG-1102 and 1103 (Recommended)").

## Clarifications

### Session 2026-12-09

- Q: Which offline arm supplies the outputs for N2 and N3? → A: The offline baseline operation of MG-1043 run on the
  dev fixtures (named with its version in the manifest); no other arm. On the acceptance brief that output keeps all
  20 locked notes (research fixture), so the section 11 numbers apply.
- Q: How is "expectations written before the run" proven? → A: Each expectation file is committed before the
  generator's first run of its brief; the manifest records the expectation file's sha256 and the commit it was read
  at; the comparison refuses (`expectation_changed`) if the file's sha256 differs from the one recorded at first run.
- Q: How are the controls run? → A: Two commands: `kit controls generate --briefs DIR --seed N --out DIR` and
  `kit controls compare --controls DIR --expect DIR --product DIR --oracle DIR --out FILE`; the oracle is run
  separately on the generated files.
- Q: What if a deranged pair's lock tracks do not exist in the output? → A: Scored as is (missing tracks lose all
  their locked notes, so P can be 0); research's expected value states it.
- Q: Is P3 given any placeholder in this feature? → A: No code; only the manifest row `not_run`
  `undefined_in_rev10`; when research defines P3 it becomes a later task or a new id.

### Session 2026-12-10 (research fixtures, positions a6)

Source: `docs/lab/research-review-audit/agents-1210/a6-r8-1102-1103-1083h-draft.md` section 3 at research/paper
c2b002b01 (rulings-2026-12-10.md section 23). Research's fixture texts were committed verbatim by engineering in one
commit (ed662c690) before the first generator run on them: `briefs/acceptance.json`, `briefs/second.json`,
`briefs/p2/acceptance.json`, `expect/acceptance.json`, `expect/second.json` under `tests/evidence/kit/controls/`.

- Q: The acceptance brief's third check repeats `pitch_range` (SC3 wider than SC1). Accept it for the dev control, or
  wire the MG-1049 key step with a target? → A: Accept (research's question 5; reversible lead default): `program`,
  `bar_count` and `key` cannot fail on the base and pass on P2 today (a6 3.2), so SC3 is a second `pitch_range`.
  Wiring `key` with a target belongs to the R14 alignment follow-up of MG-1102.
- Q: With 2 briefs, what does N2 pair? → A: The only derangement of 2 briefs is the swap (acceptance with second), so
  research's N2 values hold for any seed; only `tries` depends on `mg.kit.order/1`. Adding briefs needs either N2
  kept on these two or the permutation documented for research before the run.
- Q: What if a precondition of a6 3.2 (480 PPQ, 4/4 or no time signature, one velocity and program on every note,
  unique track names in `null_base/1`'s song) is false? → A: Engineering reports it and changes no value.
- Q: SC-003 asks for P2 on 10 briefs; research supplied one. → A: The dev run uses the supplied P2 file; the other 9
  are owed by research once the dev brief set beyond these two exists. SC-003 is met only then.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - N1 and N3: the measures move as they must (Priority: P1)

For each dev brief the generator writes control outputs that the product checks (MG-1045 `kit check`) and the
oracle (MG-1102) both score. N1 is the base song itself as the output (R0). N3 takes an offline-arm output and
raises k = 1, 2 and 5 locked pitches by one semitone. On the acceptance brief (n = 20 locked notes, N_scope = 12,
3 scope checks) the values are fixed in advance.

**Why this priority**: staged first; these prove that P, D_lock and E respond correctly.

**Independent Test**: run the generator on the acceptance brief; run `kit check` and the oracle on each control;
compare both with research's expectation file.

**Acceptance Scenarios**:

1. **Given** N1 on the acceptance brief, **When** scored, **Then** P = 20/20, D_lock = 0, E = 12 and all 3 scope
   checks fail, in the product and the oracle.
2. **Given** N3 with k = 1, 2, 5, **When** scored, **Then** P = 19/20, 18/20, 15/20 and D_lock = 2, 4, 10, in both.
3. **Given** a value that differs from the expectation file in either side, **When** compared, **Then** the run
   fails naming the control, brief, field, expected and observed values.

---

### User Story 2 - N2 and N4: wrong brief and unchanged base fail (Priority: P2)

N2 scores each offline-arm output against a different brief's base and lock set, chosen by a fixed derangement seed
(no brief paired with itself). N4 runs the scope checks on the base song itself.

**Why this priority**: negative controls for brief identity and scope checks.

**Independent Test**: derangement with the recorded seed over the dev briefs; scoring both sides.

**Acceptance Scenarios**:

1. **Given** the derangement, **When** N2 is scored, **Then** P < 1 on every deranged pair, at the value research
   wrote, in both product and oracle.
2. **Given** the base song, **When** N4 runs, **Then** 3 of 3 checks fail on the acceptance brief.
3. **Given** the same seed twice, **When** the derangement is computed, **Then** it is identical and has no fixed
   point.

---

### User Story 3 - P1 and P2: acceptable edits pass (Priority: P2)

P1 is the engine's scope-only regeneration with locks (MG-1059): it must keep every locked note. P2 is a hand-made
acceptable edit for 10 briefs, with notes supplied by research.

**Why this priority**: positive controls; P1 waits for MG-1059.

**Independent Test**: P1 on the dev briefs after MG-1059; P2 from research's note files.

**Acceptance Scenarios**:

1. **Given** P1 output, **When** scored, **Then** D_lock = 0; any other value is reported as a product defect with
   the brief and notes, never adjusted.
2. **Given** P2 for 10 briefs, **When** scored, **Then** E = 0 in both product and oracle.
3. **Given** MG-1059 not yet implemented, **When** the generator runs, **Then** P1 is listed `not_run` with reason
   `needs_MG-1059`, and the other controls still run.

### Edge Cases

- An expectation file missing for a brief or control: that control is `not_run` (`expectation_missing`); the
  generator never writes or derives an expected value.
- An expectation file changed after the generator's first run of that brief (sha256 differs from the recorded one):
  refused (`expectation_changed`).
- Fewer than 2 dev briefs: N2 is `not_run` (`derangement_impossible`).
- A brief with fewer than 5 locked notes: N3 k = 5 is `not_run` for that brief (`too_few_locks`).
- N3 pitch +1 that leaves MIDI range (127): that note is skipped and the next locked note is used; the expectation
  file names the chosen notes.
- Two dev briefs with the same base and lock set would make N2 give P = 1: the dev brief set must have distinct
  lock sets (checked by the generator, `n2_identical_locks` refusal), so P < 1 holds by construction.
- P3: not defined in rev10 section 11; parked (no generator code) until research defines it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A 0 USD generator MUST write, per dev brief, the controls N1, N2, N3 (k = 1, 2, 5), N4, P1 and P2 as
  MIDI outputs with a manifest (`mg.kit.controls/1`: brief, control, k, seed, output sha256, status).
- **FR-002**: N2 and N3 MUST use offline-arm outputs only; no paid or provider output is ever an input.
- **FR-003**: N2 MUST use a fixed, recorded derangement seed and the `mg.kit.order/1` generator to build a
  permutation with no fixed point.
- **FR-004**: N3 MUST raise exactly k locked pitches by +1 in onset order (the first k locked notes sorted by onset,
  then track, then pitch), skipping notes at pitch 127, and list the changed notes in the manifest.
- **FR-005**: Expected values MUST come from research expectation files (`mg.kit.control_expect/1`) written before
  the generator's first run on that brief; the generator never writes or derives expected values.
- **FR-006**: Every control MUST be scored by the product (`kit check`, MG-1045) and the oracle (MG-1102); a
  comparison step fails on any difference from the expectation file in either side.
- **FR-007**: The generator MUST link no oracle code; the oracle reads only the generator's output files.
- **FR-008**: P1 runs only when MG-1059 is present; otherwise `not_run` `needs_MG-1059`.
- **FR-009**: P3 MUST NOT be generated until research defines it; the manifest lists it `not_run` `undefined_in_rev10`.
- **FR-010**: The generator MUST be deterministic (same inputs and seed, same output sha256) and network-free.

### Key Entities

- **Control manifest (`mg.kit.controls/1`)**: rows per brief and control.
- **Expectation file (`mg.kit.control_expect/1`)**: research-written values per brief and control, with author and
  date.
- **Comparison result (`mg.kit.control_compare/1`)**: per row, product value, oracle value, expected value, verdict.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the acceptance brief, N1, N3 (3 rows) and N4 values match the section 11 numbers in both product
  and oracle (5 of 5 rows).
- **SC-002**: N2 gives P < 1 on every deranged pair at research's values; the derangement has 0 fixed points.
- **SC-003**: P2 gives E = 0 on 10 of 10 briefs; P1 gives D_lock = 0 on every brief once MG-1059 exists.
- **SC-004**: 0 expected values originate from a generator run (every expectation predates the first run).

## Assumptions

- Dependencies: MG-1045 (product checks), MG-1102 FR-008 (O5 counting scope checks) plus MG-1049 (key check),
  MG-1102 (oracle); MG-1059 for P1 only.
- The acceptance brief (n = 20, N_scope = 12, 3 checks) and the P2 notes are supplied by research as dev fixtures.
- E follows MG-1045 FR-002 and S-6 R-E1 (R_scope = N_scope when any scope check fails, E = D_lock + R_scope):
  N1 E = 0 + 12 = 12.

## Out of Scope

- P3 (parked); any paid run; any change to scoring formulas (MG-1045).
