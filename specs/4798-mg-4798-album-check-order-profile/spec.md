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

### Session 2026-12-31

- Q: Research 2026-12-26 replaced AC-2: "with one chosen, album check and the proposed order use that profile, not classic-v1"; MG-2270's rule wins (classic never fails an album); say when no order can pass. → A: Taken over. An `order_profile` wins over `arc_template` in both `album check` commands and in the proposed order (`album order`, `album sequence`). Under classic-v1 the order rules are shown and not counted, whether it is the default or named.
- Q: Which outcome word? → A: `not_counted`, in place of `not_chosen`: it is also true when a person names classic-v1.
- Q: Where is it said that no order can pass? → A: In `order_note` beside the rules, and as a `note:` line in text. Up to 8 tracks every order is tried and the sentence is a fact; above, it says that not every order was tried.
- Q: Does the proposed order's own report still count classic rules? → A: Yes. It scores the proposal and fails nothing.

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
   pass, every order rule is listed with outcome `not_counted` and its detail, and violations is 0.
2. **Given** an album with `order_profile` `rise-v1` whose energy falls, **When** `album check` runs, **Then** its
   `rise-v1_order` rule counts, no classic rule is listed, and the album fails; `album order` proposes the rising order.
3. **Given** an album whose `arc_template` is another profile (for example `rise-v1`), **When** `album check` runs,
   **Then** its `<profile>_order` rule counts as today.
4. **Given** a track outside the tempo band or key set, **When** `album check` runs on an album with no chosen order,
   **Then** the album fails by that finding as today.
5. **Given** any album, **When** it is exported, **Then** the export bundle bytes are unchanged from today.

6. **Given** a chosen profile that no order of the tracks passes, **When** `album check` or `album order` runs, **Then**
   `order_note` says so.

### Edge Cases

- One track: order rules are `not_applicable` as today (not_applicable wins over not_counted, since they could not run).
- An album that names classic-v1 itself: its order rules are not counted either.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The profile in force is `order_profile`, else `arc_template`. `album check` (both commands) and the
  proposed order MUST use it.
- **FR-002**: Under classic-v1, `album check` MUST report every order-dependent rule with outcome `not_counted`, its
  detail and failure count, MUST NOT count it in violations or in the pass/fail outcome, and MUST say so in `order_note`.
- **FR-003**: Under another profile its rule counts. When it fails and no order passes, `order_note` MUST say so. Every
  rule that does not depend on order keeps its outcome and counting.
- **FR-004**: Album export bundles, `album arc` and stored album bytes MUST be unchanged.
- **FR-005**: The text output of `midigenesis_ws album check` MUST show `not_counted` on each uncounted rule's line.
- **FR-006**: Tests on synthetic albums cover AS1-AS6; a plant that counts the classic order rules turns them red.

### Key Entities

- **Profile in force**: `order_profile`, else `arc_template`.
- **Rule outcome**: `pass`, `fail`, `not_applicable`, and the new `not_counted`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: An album with no chosen order, tempos and keys in range, passes `album check` in 100% of test runs whatever
  its order.
- **SC-002**: A chosen profile other than classic-v1 decides the check and the proposed order; export bundles are
  byte-identical.

## Assumptions

- `not_counted` is a new outcome value in the check JSON; readers that only know pass/fail/not_applicable see a new word
  (listed for the owner with the new sentence of FR-005).
- No new option is added to `album check`; choosing an order stays the album's `order_profile` field.
