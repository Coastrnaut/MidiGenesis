# Feature Specification: Scoring tools are kept from the writer in a comparison

**Feature Branch**: `feat/mg-3518-3520-scoring-redaction`

**Created**: 2026-12-18

**Status**: Draft

**Input**: User description: "MG-3518 (source RP-437, second finding): in a fullsong comparison run the writing role is not
offered tools that score or rank its own work. New fullsong option `--comparison yes` ... AC-2: every window outcome row
records `stopped_at_tool_limit` ... Without --comparison every request, tool list, prompt and result field is
byte-identical to before except the new always-present `stopped_at_tool_limit` window field."

Ledger acceptance (MG-3518): AC-1: In a comparison run the tools that score or rank are not in the list offered to the
writing role; a planted one fails the check before any send. AC-2: An answer that stopped at the tool limit is marked in
its result row.

Source: research item RP-437, finding i42808: "Keep scoring tools (window_check_draft, metrics_catalog, evaluate_*,
guard-metric rankers) out of the tools arm; read/propose only on a read-only snapshot." The other RP-437 finding (a
settable loop limit) is MG-2675 and is out of scope here.

## Background

`real_validation fullsong --variant tool_use` is the tools arm of the plan-only against tool-use comparison. Today each
window's writing role is offered the three evaluation tools (`evaluate_metrics`, `evaluate_diagnose`,
`evaluate_compare`) and, with `--rich-tools yes`, also `metrics_catalog`, `window_check_draft` (which measures metric
families on the draft) and five read-only score readers. A tools arm that can score its own draft is not a fair
comparison with the plan-only arm, because the result is judged with the same kind of metrics.

## Clarifications

### Session 2026-12-18

- Q: Which attempts count as "stopped at the tool limit" (FR-007)? → A: an attempt whose tool loop reports that it reached its provider-call limit, or (CLI backend) whose loop ended with `cli.max_turns`; a loop that ended earlier for any other reason does not count.
- Q: Does the `--dry-run yes` request preview of a comparison run show the comparison tool set? → A: yes; the preview is built from the same tool set as the run, so it shows the five readers and no scoring tool.
- Q: What does the `comparison.scoring_tool` message contain? → A: "a comparison run offers no scoring or ranking tool; refused: " followed by the refused tool names in offer order, comma separated.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A comparison run offers the writer read-only tools only (Priority: P1)

A researcher runs the tools arm of a comparison with `--comparison yes`. Every window's writing role sees only the
read-only score readers of the song it writes against; no tool that scores, measures or ranks is offered, and the run
records that it was a comparison and which tools were offered.

**Why this priority**: it is the whole point of the item: the comparison is only fair if the tools arm cannot score itself.

**Independent Test**: a mock tool-use run with `--comparison yes` (no provider spend) records `comparison: true` and an
offered-tool list of exactly the five score readers, and every request sent carries only those tools.

**Acceptance Scenarios**:

1. **Given** a mock fullsong run with `--variant tool_use --comparison yes`, **When** it runs, **Then** every tool list in
   every request names only `score_summary`, `score_sections`, `score_notes`, `score_harmony` and `score_motifs`, and the
   result records `comparison: true` and those five names as `offered_tools`.
2. **Given** `--comparison yes --check-draft yes`, **When** the system text is built, **Then** the shared check-draft
   sentence is present and the tools-only sentence that names `window_check_draft` is not.
3. **Given** `--comparison yes` without `--variant tool_use`, or together with any of the GEN route options
   (`--tool-subset`, `--request-bytes`, `--tool-result-bytes`, `--guard-families`, `--guard-families-sha256`), **When**
   the options are checked, **Then** the command stops with a usage message, exit 2, and nothing is built, written or sent.

---

### User Story 2 - A planted scoring tool stops the window before any send (Priority: P1)

If a scoring or ranking tool reaches the list offered to a window in a comparison run (by a code change or a mistake), the
window fails with `comparison.scoring_tool` before any request leaves the process.

**Why this priority**: the ledger acceptance asks for a planted tool to be caught; a filter alone could hide a regression.

**Independent Test**: a mock run with the planted mock script (which adds `window_check_draft` to every window's set)
fails every provider window with `comparison.scoring_tool` and records zero provider requests.

**Acceptance Scenarios**:

1. **Given** `--comparison yes --mock yes --mock-script comparison_planted`, **When** the run reaches a provider window,
   **Then** that window fails with code `comparison.scoring_tool`, the failure is marked as before sending, and the run's
   request count is 0.
2. **Given** the same planted script without `--comparison yes`, **When** the options are checked, **Then** the command
   stops with a usage message (the planted script only exists to test the comparison check).

---

### User Story 3 - Answers that stopped at the tool limit are marked (Priority: P2)

Every window outcome row of a fullsong result says how many of that window's attempts ended at the tool loop's
provider-call limit, so a researcher can tell a window that passed on a repair after hitting the limit from one that never
did.

**Why this priority**: it is the ledger's second acceptance; it changes a result row, not the comparison itself.

**Independent Test**: the records check plants windows whose attempts did and did not reach the limit and reads
`stopped_at_tool_limit` from each row.

**Acceptance Scenarios**:

1. **Given** a window with two attempts, the first stopped at the tool limit and the second passed, **When** the outcome
   rows are written, **Then** the row has `class: accepted` and `stopped_at_tool_limit: 1`.
2. **Given** a window whose attempts never reached the limit (or an offline window), **When** the rows are written,
   **Then** the row has `stopped_at_tool_limit: 0`.

### Edge Cases

- A tool named like a reader but not marked read-only (no identity, or an effect other than `read`) fails the check: the
  check goes by the tool's declared effect as well as its name.
- A tool name containing `rank` anywhere (for example a guard-metric ranker) fails the check even if it is marked
  read-only.
- `--comparison no` (or the option absent) is exactly the current behaviour.
- The CLI backend's tool loop receives the same checked list (the check runs before the loop runner, whichever backend),
  so "before any send" holds on the API and the CLI backend alike.
- With `--repairs N`, every repair attempt of a refused window is checked again and refused the same way; the window sends
  nothing at all.
- Windows composed by the native engine (no provider) are not affected and record `stopped_at_tool_limit: 0`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: fullsong MUST accept `--comparison yes|no` (default `no`), checked with the other options before anything is
  built or written; `yes` needs `--variant tool_use` and is refused (usage, exit 2) with any GEN route option
  (`--tool-subset`, `--request-bytes`, `--tool-result-bytes`, `--guard-families`, `--guard-families-sha256`).
- **FR-002**: With `--comparison yes`, each window's whole tool set MUST be the five read-only score readers
  (`score_summary`, `score_sections`, `score_notes`, `score_harmony`, `score_motifs`), bound to the window job's validated
  snapshot; the three evaluation tools, `metrics_catalog` and `window_check_draft` MUST NOT be offered. `--rich-tools`
  makes no difference in a comparison run. The `--dry-run yes` request preview uses the same set.
- **FR-003**: Before each window's tool loop sends anything in a comparison run, the exact offered list MUST be checked:
  a tool fails when its declared effect is not `read`, or when its name starts with `evaluate_` or `metrics_`, is
  `window_check_draft`, or contains `rank`. A failing list MUST fail the window with code `comparison.scoring_tool`
  (marked as before sending; message "a comparison run offers no scoring or ranking tool; refused: " followed by the
  refused names in offer order, comma separated) with no request sent for that window.
- **FR-004**: With `--comparison yes --check-draft yes`, the system text MUST carry the shared check-draft sentence and
  MUST NOT carry the tools-only sentence (it names `window_check_draft`).
- **FR-005**: The result MUST record `comparison` (true or false) and, in a comparison run (with or without
  `--rich-tools yes`), `offered_tools`: the names of the comparison set in offer order.
- **FR-006**: A mock script `comparison_planted` MUST exist only for tests: it is accepted only with `--mock yes` and
  `--comparison yes`, and adds `window_check_draft` to every window's comparison set so that FR-003 can be shown.
- **FR-007**: Every window outcome row of a fullsong result MUST carry `stopped_at_tool_limit`: the number of that
  window's attempts whose tool loop reached its provider-call limit (0 when none, and for windows composed natively). An
  attempt counts when its loop reports that it reached the limit, or, on the CLI backend, when the loop ended with
  `cli.max_turns`.
- **FR-008**: Without `--comparison yes`, every request, tool list, system text and result field MUST be byte-identical to
  before, apart from the new `comparison: false` result field and the FR-007 row field.
- **FR-009**: No Music-lane number changes: chart scores, suggest output and accept.py are not touched.

### Key Entities

- **Comparison tool set**: the five read-only score readers offered to a window's writing role in a comparison run.
- **Scoring tool**: a tool that measures, evaluates or ranks music: declared effect other than `read`, or a name starting
  with `evaluate_` or `metrics_`, `window_check_draft`, or a name containing `rank`.
- **Window outcome row**: one row per window in a fullsong result (`window_outcomes`), now with `stopped_at_tool_limit`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In a mock comparison run, 100% of the tool lists sent name only the five read-only readers, and 0 scoring
  tools are offered.
- **SC-002**: With the planted scoring tool, 100% of the provider windows fail with `comparison.scoring_tool` and 0
  requests are sent.
- **SC-003**: The records check shows `stopped_at_tool_limit` equal to the planted number of limit-stopped attempts for
  every planted window (including 1 on an accepted window and 0 on a native window).
- **SC-004**: The existing fullsong mock tests pass unchanged apart from the new fields (FR-008).

## Assumptions

- A "comparison run" is a tool-use run started with `--comparison yes`; the flag is opt-in so that existing tool-use runs
  and their recorded protocols stay byte-identical (a reversible lead decision under the standing autonomy rule).
- The GEN route (MG-1145/MG-1146) has its own guarded, census-identified tool set; changing it would change frozen
  identities, so a comparison run refuses the GEN options instead of altering that set.
- aisong role tool sets and the turn limit (MG-2675) are out of scope.
- Tests use mock providers and dev fixtures only; no provider spend.
