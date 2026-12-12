# Feature Specification: Lab flags sampled values that match the default fingerprint

**Feature Branch**: `feat/mg-1232-1272-lab` (spec folder `specs/1261-mg-1261-lab-flags-sampled-values-that-match-the-default-fingerprint`)

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1261 (Round 8 backlog, source group PG-37, key G-23; owner-started with Round 8, OD-R8-16). Scope: "The
lab/candidate output flags a sampled parameter value that yields the same fingerprint as the default." AC-1:
ambient_pulse energy 0.6998 vs 0.7 sharing fingerprint f9413db5 is flagged no_effect [pass: c03 replay fixture / fail:
no flag]. Nearest passed: MG-653.

## Clarifications

### Session 2026-12-12

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: Should the flag change the cycle's counts of valid candidates or remove flagged rows from the ranked tables? →
  A: No. Flagged candidates stay valid and ranked; the flag and a `noEffect` count are added beside them (removing them
  would change ranks and break reproduction of promotions).
- Q: Do the Markdown candidate tables mark flagged rows? → A: No; a separate section lists them, so the existing table
  columns stay stable. The JSON carries the flag on the candidate.
- Q: What is the AC fixture exactly? → A: The c03 brief replayed by the check (`docs/lab/cycles/c03_drums_electronic/brief.json`);
  the expected flagged pairs (-002 against -000, -003 against -001) are the c03 candidates whose recorded fingerprints
  already coincide in the committed report.

## User Scenarios & Testing *(mandatory)*

The users are researchers reading a lab cycle report: a sampled parameter value that produces exactly the same notes as
the declared defaults is not a separate data point, and today the report counts it as one without saying so.

### User Story 1 - No-effect samples are flagged (Priority: P1)

In cycle c03, `drums_ambient_pulse` with energy 0.6998 (sample 1) and seed 1 produces the same fingerprint
(f9413db5...) as its defaults (energy 0.7) with seed 1. The report marks the sampled candidate `no_effect` and names the
default candidate it matches.

**Why this priority**: AC-1; without the flag the cycle appears to explore more of the space than it did.

**Independent Test**: CTest `catalog.lab_no_effect` replays the c03 brief and checks that candidate
`c03_drums_electronic-002` is flagged `no_effect` against `c03_drums_electronic-000`; its planted defect (the same
report with the flags cleared) must be refused by the same check.

**Acceptance Scenarios**:

1. **Given** the c03 brief, **When** the cycle is replayed, **Then** candidate -002 (energy 0.6998..., seed 1) carries
   the flag `no_effect` with `sameAs` -000, and candidate -003 (seed 2) carries it with `sameAs` -001.
2. **Given** the c03 brief, **When** the cycle is replayed, **Then** no default (sample 0) candidate is flagged and no
   sampled candidate whose fingerprint differs from its default is flagged.
3. **Given** a replayed c03 report whose flags were removed (planted defect), **When** the check runs, **Then** it
   reports the missing flag and fails.

### Edge Cases

- The default candidate of the same strategy and seed was not evaluated (budget) or was refused: no comparison is
  possible and the sampled candidate is not flagged.
- A sampled candidate that is itself refused, invalid or unstable is never flagged (it has no trusted fingerprint).
- Strategies without sampled parameters have only sample 0 and are never flagged.
- Ranking, shortlist, success and promotion are unchanged by the flag; it is information only.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For every valid sampled candidate (sample index above 0), the lab MUST compare its fingerprint with the
  valid default candidate (sample 0) of the same strategy, role and seed in the same cycle; when they are equal the
  candidate MUST be flagged `no_effect` with the id of that default candidate.
- **FR-002**: The report JSON MUST carry the flag on the candidate (`flag: "no_effect"`, `sameAs: <id>`) and the
  report counts MUST include `noEffect` (number of flagged candidates).
- **FR-003**: The report Markdown MUST have a section "Sampled values with no effect" listing each flagged candidate
  with its strategy, parameters, seed and the default candidate it matches, or "None.".
- **FR-004**: The flag MUST NOT change any candidate's status, values, rank, front, shortlist or promotion.
- **FR-005**: The committed lab cycle reports MUST be regenerated in the same change so that the reproduction check
  (`catalog.discovery_lab`) stays byte-exact, and every promoted preset still reproduces.
- **FR-006**: A check MUST replay c03, verify the flags of FR-001 and refuse a planted report without them; it exits 0 when both hold and 1 otherwise, naming the missing or extra flag.

### Key Entities

- **No-effect flag**: candidate id, default candidate id it matches.

## Success Criteria *(mandatory)*

- **SC-001**: In the c03 replay, candidate -002 is flagged `no_effect` against -000 (AC-1).
- **SC-002**: 0 default candidates and 0 candidates with a fingerprint different from their default are flagged.
- **SC-003**: The planted flag-free report is refused in 100% of runs.
- **SC-004**: All eight committed cycles reproduce byte for byte and every promoted preset reproduces.

## Assumptions

- "Default" means the brief's sample 0 (the declared parameter defaults) with the same seed; a match across different
  seeds is not a no-effect sample (different seeds legitimately share material for seed-limited strategies).
- The fingerprint is the MG-252 catalog fingerprint of the notes already recorded per candidate.
