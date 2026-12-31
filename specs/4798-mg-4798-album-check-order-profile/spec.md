# Feature Specification: album check fails an album by its order only when the person chose an order

**Feature Branch**: `feat/mg-4780-4798-group` (ledger id MG-4798)

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4798 (value 2): "`album check` fails an album by an order profile only when the person chose one, like
`album arc` (album.cpp:447, ws_cli.cpp:2224)."

## Background (facts at 5403759da5)

- An album reads `arc_template` with the default `classic` when the field is missing (`src/composer/album.cpp:447`) and
  always writes it, so a stored album cannot show whether a person chose the classic order.
- `album check` (`midigenesis_ws album check`, `src/cli_ws/ws_cli.cpp:2224`, and `studio album check`,
  `src/cli/studio/studio_album_export.cpp:1140`) runs the order rules of the arc template (classic: opener_strongest,
  energy_alternates, tempo_peak_interior, closer_calmer, closer_not_weakest, neighbours_distinct; another profile: one
  `<profile>_order` rule) and fails the album when any of them fails, also when nobody chose an order.
- `album arc` scores an order only when a profile was chosen (the album's `order_profile` or `--profile`;
  `src/composer/album_metrics.cpp:525`: "no profile chosen: no arc test").
- The album export bundle carries the same arc report (`exportBundle`), and its bytes are pinned by export tests.

## Clarifications

### Session 2026-12-25

Autonomous run: each answer is the recommended option, recorded as a reversible lead-agent default.

- Q: Does an album whose JSON says `arc_template: "classic"` count as having chosen an order? → A: No. It cannot be told apart from the default, which is always written; a person chooses an order with `order_profile` (or another arc template).
- Q: What outcome word do uncounted order rules carry? → A: `not_chosen`; `not_applicable` stays for rules that could not run (too few tracks).
- Q: Does the album export bundle use the new counting? → A: No. Export bundles keep today's report, byte for byte (FR-004); only the two check commands change.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An album with no chosen order is not failed by an order (Priority: P1)

A person who never chose an order checks an album. The order rules are shown for information and marked as not chosen;
the album passes or fails only by the rules that do not depend on order (tempo band, key set) and the palette.

**Why this priority**: a fail that the person never asked for hides the real findings and makes them change a good
order.

**Independent Test**: a synthetic album whose order breaks the classic rules, with tempos and keys inside the bible, and
no `order_profile`; run both `album check` commands; then the same album with an `order_profile`, and with an
`arc_template` other than `classic`.

**Acceptance Scenarios**:

1. **Given** an album with no `order_profile` and `arc_template` `classic`, whose order breaks classic rules and whose
   tracks are inside the tempo band and key set, **When** `album check` runs (either command), **Then** the result is a
   pass, every order rule is listed with outcome `not_chosen` and its detail, and violations is 0.
2. **Given** the same album with `order_profile` set, **When** `album check` runs, **Then** the order rules of its arc
   template count as today and the album fails.
3. **Given** an album whose `arc_template` is another profile (for example `rise-v1`), **When** `album check` runs,
   **Then** its `<profile>_order` rule counts as today.
4. **Given** a track outside the tempo band or key set, **When** `album check` runs on an album with no chosen order,
   **Then** the album fails by that finding as today.
5. **Given** any album, **When** it is exported, **Then** the export bundle bytes are unchanged from today.

### Edge Cases

- One track: order rules are `not_applicable` as today (not_applicable wins over not_chosen, since they could not run).
- An album whose JSON has `arc_template: "classic"` written by a person: it cannot be told apart from the default; it
  counts as not chosen unless `order_profile` is set (named in Assumptions).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: An album counts as having a chosen order when `order_profile` is set or `arc_template` is not `classic`.
- **FR-002**: Without a chosen order, `album check` (both commands) MUST report every order-dependent rule with outcome
  `not_chosen`, its detail and failure count, and MUST NOT count it in violations or in the pass/fail outcome.
- **FR-003**: With a chosen order, and for every rule that does not depend on order, the outcome and counting MUST be
  unchanged from today.
- **FR-004**: Album export bundles, `album arc` and stored album bytes MUST be unchanged.
- **FR-005**: The text output of `midigenesis_ws album check` MUST show `not_chosen` on each uncounted rule's line.
- **FR-006**: Tests on synthetic albums cover AS1-AS5; a plant that counts order rules without a choice turns them red.

### Key Entities

- **Chosen order**: `order_profile`, or an `arc_template` other than the default.
- **Rule outcome**: `pass`, `fail`, `not_applicable`, and the new `not_chosen`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: An album with no chosen order, tempos and keys in range, passes `album check` in 100% of test runs whatever
  its order.
- **SC-002**: Albums with a chosen order give the same check result as today; export bundles are byte-identical.

## Assumptions

- `not_chosen` is a new outcome value in the check JSON; readers that only know pass/fail/not_applicable see a new word
  (listed for the owner with the new sentence of FR-005).
- No new option is added to `album check`; choosing an order stays the album's `order_profile` field.
