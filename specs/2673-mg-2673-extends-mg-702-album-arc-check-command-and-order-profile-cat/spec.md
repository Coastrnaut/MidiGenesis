# Feature Specification: Album arc suggested order and the separate recorded rerun (MG-2673, extends MG-702)

**Feature Branch**: `feat/r7-g144-album` (slot 1)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2673, rule-8 addition to the passed MG-702 (album arc check command and order-profile
catalogue). Residual acceptance: AC-1 classic arc template with offline re-order before repair; AC-2 frozen and
no-profile tests are present, the requested recorded execution and a clean byte-identical rerun are separate; AC-3
observed/permuted 720 orders, absent-profile exit and the registered frozen catalogue must each be asserted. Drafted
ask: the arc check is advisory and lets the person choose or turn off the order profile."

The words used here: the **arc command** is `midigenesis_ws studio album arc` (MG-702); an **order profile** is one
entry of the frozen catalogue `docs/lab/engineering/rounds/round6/contracts/order-profiles.md` (`classic-v1`, `rise-v1`,
`arch-v1`); the **orders compared** are every order of the album's tracks (exhaustive, up to 8 tracks) or the seeded
sample of 10,000 orders (above 8 tracks); the **score** of an order is its profile score (lower is better).

## Clarifications

### Session 2026-12-22

- Q: In the sampled method, may the suggestion be the album's own order when the sample never drew it? → A: No; the
  suggestion is only an order the report compared (from the sample), so its score always equals the reported
  `best_score`; when the album order itself scores lower than every sampled order, `same_as_album` stays false and the
  statement says the suggestion is the best of the sample, not of all orders.
- Q: Does `--suggest-order` change anything for the MCP tool or other hosts? → A: No; it is a parameter of the one
  studio command row, so every host that reads the command catalogue sees the same optional parameter; the Qt-free host
  still refuses album commands as today.
- Q: Which tie rule is used when the album order and another order both reach the best score? → A: The first in the
  order of comparison; in the exhaustive method that is the album order itself (positions 1..n come first), so an
  album already at the best score gets `same_as_album` true.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See a better order before any repair (Priority: P1)

A person checks an album's arc under a profile they chose (for example `classic-v1`) and asks for a suggested order.
The command reports, beside the unchanged arc report, one order of the same tracks that reaches the best score among
the orders compared, with its track ids and score. The suggestion is advisory: the album is never re-ordered, and the
person can re-order offline before asking for any repair.

**Why this priority**: it is the uncovered part of AC-1 (offline re-order under the classic arc template before repair)
and the drafted "advisory" ask.

**Independent Test**: on the `falling6` fixture album (energies falling, the worst order under `rise-v1`), the
suggestion is the rising order with score 0; the album head token and order are unchanged afterwards.

**Acceptance Scenarios**:

1. **Given** the `falling6` album, **When** the person runs the arc command with `--order-profile rise-v1
   --suggest-order`, **Then** `result.suggestion` lists the six tracks in rising-energy order, score 0 (the reported
   `best_score`), `applied` false and an advisory statement, and the exit code is 0.
2. **Given** any album, **When** the suggestion is reported, **Then** a later `studio album arc` without options shows
   the same album token and order as before (the album is not changed).
3. **Given** the `nine` album (sampled method), **When** the person asks for a suggestion, **Then** the suggested
   order's score equals the reported `best_score` of the sample and the report is byte-identical on rerun.
4. **Given** `classic-v1` and `arch-v1`, **When** a suggestion is asked for under each, **Then** each suggestion scores
   that profile's reported `best_score`.

---

### User Story 2 - Turn the profile off; the default output stays as it was (Priority: P1)

The person can leave the profile off. Without `--order-profile`, nothing is scored and nothing is suggested, even with
`--suggest-order`. Without `--suggest-order`, the output is byte-identical to MG-702's.

**Why this priority**: the drafted ask (choose or turn off the profile) and the owner rule that existing outputs stay
byte-identical.

**Independent Test**: `--suggest-order` without `--order-profile` gives exit 0, `no_profile_chosen`, no `suggestion`;
the MG-702 golden `tests/r6/album_arc/golden/rising6-rise-v1.json` still matches.

**Acceptance Scenarios**:

1. **Given** the `rising6` album, **When** the arc command runs with `--suggest-order` and no profile, **Then** exit 0,
   outcome `no_profile_chosen`, and `result.suggestion` is absent.
2. **Given** the `rising6` album, **When** the arc command runs with `--order-profile rise-v1` and no
   `--suggest-order`, **Then** the whole envelope has no `suggestion` and `result.arc` equals the MG-702 golden.

---

### User Story 3 - A recorded execution and a separate clean rerun (Priority: P2)

A reviewer records one scored execution (with the suggestion) to a file, then builds a fresh project from the same
fixture and runs the same command again. The clean rerun's `result.arc` and `result.suggestion` are byte-identical to
the recorded file. Separately, the 720 orders of a six-track album, the exit 0 of the absent profile and the frozen
catalogue check are each asserted by a named test.

**Why this priority**: AC-2 and AC-3 residuals (assertions, not new behaviour).

**Independent Test**: CTest `cli.album_arc_recorded_rerun`.

**Acceptance Scenarios**:

1. **Given** a recorded scored execution of `falling6` under `classic-v1` with `--suggest-order`, **When** a fresh
   project from the same fixture runs the same command, **Then** `result.arc` and `result.suggestion` are
   byte-identical to the record.
2. **Given** a six-track album, **When** it is scored exhaustively, **Then** the orders compared are 720 and the
   distribution counts sum to 720; **Given** no profile, **Then** exit 0; **Given** the registered catalogue, **Then**
   `governance.r6_order_profiles_frozen` passes (named, unchanged).

### Edge Cases

- Empty album (no tracks): no orders compared; `--suggest-order` gives no suggestion (`suggestion` absent) and the
  MG-702 null percentile is unchanged.
- One track: one order; the suggestion is that order.
- Ties: several orders reach the best score; the suggestion is the first in the order of comparison (exhaustive:
  lexicographic order of album positions; sampled: the first sampled order reaching the best), so the output is
  deterministic.
- Unknown profile with `--suggest-order`: the MG-702 refusal `ws.album.order_profile` (exit 5), no suggestion.
- The suggested order equals the album order: still reported (`same_as_album` true), with a statement that the album
  order already reaches the best score.
- Sampled method with the album order better than every sampled order: the suggestion is the best sampled order and
  the statement says it is the best of the sample.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The arc command MUST accept `--suggest-order` (a flag). With a chosen profile and at least one order
  compared, it MUST add `result.suggestion` with: `order` (track ids), `score` (equal to `result.arc.best_score`),
  `applied` (always false), `same_as_album` (true when the suggested order is the album order) and `statement`
  (advisory; the album is not re-ordered).
- **FR-002**: The suggested order MUST be the first order reaching the best score in the order of comparison:
  exhaustive, lexicographic permutation order of album positions starting from the album order; sampled, the order of
  the seeded sample (same seed as the report).
- **FR-003**: Without `--suggest-order`, every output of the arc command MUST be byte-identical to MG-702's (no new
  field).
- **FR-004**: Without `--order-profile`, the command MUST report `no_profile_chosen` with exit 0 and no suggestion,
  whether or not `--suggest-order` is given.
- **FR-005**: The command MUST NOT change the album, its revisions or the workspace (side effect stays `read`).
- **FR-006**: The command catalogue (`studio --help --json`) MUST document `suggest_order` in the parameters and
  `suggestion` in the output schema.
- **FR-007**: The order-profile catalogue and its frozen hash MUST stay unchanged (no new profile, no rule change).
- **FR-008**: A new CTest `cli.album_arc_recorded_rerun` MUST record a scored execution to a file and compare a clean
  rerun in a fresh project byte for byte (`result.arc`, `result.suggestion`), and MUST assert the 720 orders, the
  absent-profile exit 0 and the suggestion scenarios of stories 1 and 2.
- **FR-009**: Everything is offline: no provider, no network, no spend; fixtures are synthetic.

### Key Entities

- **Suggestion**: the advisory order (track ids), its score, `applied` false, `same_as_album`, a statement.
- **Recorded execution**: the file written by the test holding `result.arc` and `result.suggestion` of one run.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On `falling6` under `rise-v1`, the suggestion scores 0 against the album's 5, with the six tracks in
  rising order.
- **SC-002**: 100% of MG-702 outputs without the new flag are unchanged (golden and `cli.r6_studio_album_arc` pass).
- **SC-003**: The clean rerun matches the recorded execution byte for byte in 2 of 2 compared parts.
- **SC-004**: The album head token is identical before and after every suggested run.

## Assumptions

- The other AC-1 parts of the ledger (replay of a failed draft naming sections; interrupted-script rollback with
  distinct checks) are not album-arc scope; they are a proposed split for the lead, not built here.
- AC-3's three assertions already exist in `cli.r6_studio_album_arc` and `governance.r6_order_profiles_frozen`; this
  feature asserts them again in its own test next to the recorded rerun and names the existing tests.
- The tests reuse the MG-702 fixtures in `tests/r6/album_arc/fixtures/`; none is changed.
- The core arc report (the MG-695 arc baseline JSON) stays as it is; the suggestion is added only by the CLI when asked for.
