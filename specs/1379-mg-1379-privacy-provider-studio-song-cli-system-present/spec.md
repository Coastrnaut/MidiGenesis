# Feature Specification: Machine-readable reason codes on song-flow launch refusals (MG-1379)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `1379-mg-1379-privacy-provider-studio-song-cli-system-present`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1379 (ledger source CAP-0093, units R-IDEA-43318, R-IDEA-44235; actor system; artifact studio song CLI;
present; nearest MG-462, MG-1155, MG-1128), started under owner decisions 311 and 323. Acceptance (ledger): "AC-1: emit
reason code dry run refusal: each refusal carries a machine-readable reason code. Test
backlog.cap_0093.ac01_emit_reason_code_dry_run_refusal [fail: Refusal with prose text only]".

**Reading**: the smallest testable reading. The song flow (`studio song create`) already checks its launch
prerequisites before a plan request may be sent (MG-2870): a dry run lists them, and a consent or budget refusal lists
them in its error result. Each listed item has a name, a status (`ok`, `refused`, `not_checked`) and a prose detail only;
the refused item does not say which refusal it was (for example "no budget session" and "budget used up" both read "the
budget session does not admit the request"). The command's overall error already has a code; the refused item and the
error result's fallback reason do not. This feature adds the code there. Nothing about when a request is refused,
sent, reserved or recorded changes.

Terms:

- **Song flow**: `studio song create` (brief, plan, review, generate, approve) on a draft branch.
- **Launch prerequisites**: the four checks before a plan request may be sent: brief, provider, consent, budget.
- **Refusal**: a launch prerequisite with status `refused`; the command ends without sending (exit 8 consent, exit 9
  budget).
- **Reason code**: a short dotted identifier a program can compare (for example `studio.consent.required`), the same
  one the command's error carries.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: Does a `not_checked` item carry a reason code saying why it was skipped? → A: No. It is not a refusal; its prose
  detail already says it is checked only after the item before it, and the refused item's code explains the stop (FR-002).
- Q: Do successful results (`would_send`, reached steps, an announced offline fallback after a provider failure) gain
  `fallback.reason_code`? → A: No. Only the error result of a consent or budget refusal gains it, so no successful output
  changes byte for byte; a provider failure is not a launch refusal and keeps its present shape.
- Q: Where does the code come from? → A: The error the provider dispatch already returns for that run, copied unchanged,
  so the item, the fallback block and the envelope's `error.code` always agree; the song flow never chooses a code itself.
- Q: Does `studio song status` show the codes later? → A: No. The prerequisites are not stored in the flow record (MG-2870
  lists them only in the run's own result), and nothing new is stored.
- Q: How is the planted defect of the acceptance tested? → A: The test's own check (every `refused` item has a non-empty
  `reason_code` equal to `error.code`) is run once on a planted error result with prose only and must reject it, then on
  every real result and must accept it.

### Session 2026-12-30

The sentences of research's outside read of 2026-12-25 (ledger notes, group XX).

- Q: Does every prose field stay as it is? → A: "The prose `detail` and `fallback.reason` stay as they are, except the brief item of a launch refused before a draft exists. It reads: the brief was read; nothing was saved." (FR-004)
- Q: What does the consent item say when the consent record can't be read? → A: "Its detail reads: the consent record cannot be read. The test plants an unreadable store." (Edge Cases)
- Q: When is a launch refused before a draft exists? → A: When a new flow asks a provider for its plan: consent and budget are looked at first, with the send's own check, so a refusal leaves no song branch (scenario 7). A resumed flow has its draft
  already and keeps the old sentence. A brief that is marked private keeps its own refusal at the send (MG-4338).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A refused launch says which refusal it was in a form a program can read (Priority: P1)

A script or agent runs the song flow with a provider (a dry run or a real start). When consent or budget refuses the
plan request, the refused prerequisite carries the same reason code as the command's error, and the error result's
fallback block carries it beside its prose reason, so the caller can branch on the code without reading prose.

**Why this priority**: it is the whole acceptance; without it a caller must parse English to tell "record consent" from
"open a budget session" from "the budget is used up".

**Independent Test**: `backlog.cap_0093.ac01_emit_reason_code_dry_run_refusal` runs the flow against the mock provider
on planted projects and reads the error results.

**Acceptance Scenarios**:

1. **Given** a project with no consent for the mock class, **When** `studio song create ... --provider mock:<script>
   --dry-run` runs, **Then** it exits 8, the consent item is `refused` with `reason_code` `studio.consent.required`
   (equal to the error's code), the budget item is `not_checked` with no reason code, and the fallback block has
   `reason_code` `studio.consent.required`.
2. **Given** consent but no budget session, **When** the same dry run runs, **Then** it exits 9 and the budget item is
   `refused` with `reason_code` `studio.budget.no_session` (equal to the error's code).
3. **Given** consent and a budget session whose output-token limit is below the plan request's output limit (the
   session does not admit it), **When** the same dry run runs, **Then** it
   exits 9 and the budget item's `reason_code` is `studio.budget.exhausted` (equal to the error's code), different from
   scenario 2.
4. **Given** consent and an admitting budget, **When** the dry run runs, **Then** it returns `would_send` with every
   item `ok` and no item carries a reason code.
5. **Given** the same refusals without `--dry-run`, **When** the flow runs, **Then** the error results carry the same
   codes as scenarios 1-3.
6. **Given** a planted error result whose refused item has prose detail only, **When** the test's check reads it,
   **Then** the check rejects it (the planted defect of the acceptance).
7. **Given** any of the runs above, **When** they end, **Then** the mock provider received 0 requests, no song branch
   exists and no budget reservation was made.

### Edge Cases

- A consent store that cannot be read: the consent item is `refused` with the store's own code (the code the
  command's error already carries), never a made-up one. Its detail reads: the consent record cannot be read. The test plants an unreadable store.
- A budget refusal raised while reserving (after admission) or while marking the request dispatched (only without
  `--dry-run`): the budget item carries that error's code (the same as the command's error); it takes the same single
  path as the planted refusals and is not planted separately.
- An offline flow (no provider): no prerequisites list, unchanged (MG-2870 Clarifications).
- Refusals before the prerequisites are listed (unknown option, unknown provider, `--lane offline` with a provider):
  unchanged; the command's error already carries its code and there is no list.
- A plan refused after its repair turn: unchanged; its `refused_plan.located.code` already carries a code.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each launch prerequisite with status `refused` MUST carry a `reason_code` equal to the code of the
  command's error for that run. The code is copied from the refusal the provider dispatch returned, never chosen by the song flow.
- **FR-002**: Prerequisites with status `ok` or `not_checked` MUST NOT carry a `reason_code`.
- **FR-003**: The error result of a consent or budget refusal MUST carry `fallback.reason_code` equal to the same code,
  beside the existing prose `fallback.reason`. Successful results and provider-failure results keep their present shape.
- **FR-004**: The prose `detail` and `fallback.reason` MUST stay as they are, except the brief item of a launch refused before a draft exists. It reads: the brief was read; nothing was saved. The code is added, never replaces the prose.
- **FR-005**: The same codes MUST appear with and without `--dry-run`.
- **FR-006**: The change MUST NOT alter when a request is refused, sent, reserved, retried or switched: a refusal still
  sends nothing and reserves nothing, there is no automatic resend and no switch to another provider, another key or offline.
- **FR-007**: The command's description of its `prerequisites` field MUST name `reason_code`.
- **FR-008**: No reason code or detail MUST contain prompt text, a key, a credential or a file path.
- **FR-009**: Tests MUST use the mock provider and planted projects only; zero outbound connections.

### Key Entities

- **Launch prerequisite item**: name (brief, provider, consent, budget), status (ok, refused, not_checked), detail
  (prose), reason_code (only when refused).
- **Refusal error result**: draft, step, calls, attempt, fallback {used false, reason (prose), reason_code},
  prerequisites.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the three refusal runs (no consent, no budget session, budget used up), 3 of 3 refused items carry a
  reason code equal to the command's error code, and the three codes are pairwise distinct where the causes differ
  (no session versus used up).
- **SC-002**: A planted refused item with prose only is rejected by the test's check (1 of 1).
- **SC-003**: 0 requests reach the mock provider and 0 reservations are made in every refusal run.
- **SC-004**: The existing launch test (`cli.studio_song_launch`) passes unchanged.

## Assumptions

- "Dry run refusal" is the consent or budget refusal of `studio song create --dry-run`; the same error result is
  produced without `--dry-run`, so both carry the codes (FR-005).
- The codes are the ones the command already returns (`studio.consent.required`, `studio.budget.no_session`,
  `studio.budget.exhausted`, or a passed-through store code); no new code catalogue is introduced.
- Other studio commands with dry runs (`studio provider send`, album bible) are out of scope (artifact is the song CLI).
- Live provider runs stay operator-run; nothing here plans a live call.
- The generated command catalog changes with FR-007; it is regenerated by the lead on main (cmake/regen_generated.cmake),
  not on the branch.
