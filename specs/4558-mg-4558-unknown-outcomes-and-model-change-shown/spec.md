# Feature Specification: Requests with no known outcome and a role's model change are shown before a send

**Feature Branch**: `spec/t1-parts` (part M, MG-4558)

**Created**: 2026-12-24

**Status**: Draft

**Input**: MG-4558 (MONEY, CONSENT). Ledger AC-1: "N requests with no known outcome, not resent". AC-2: a role's model change is shown before a send.

## Words

- **Request with no known outcome** (uncertain request): a request that was dispatched but has no committed result, for example after a crash; the journal
  marks it `uncertain` on reopen (`src/workspace/request_journal.cpp:373-385`) and it is never resent by itself (Round 3 rule).
- **Role's model change**: a role's configured profile, model or mock flag now differs from the one that made that role's latest proposal.

**The gap in this version** (read in the code at e38055a034, not reproduced):

- The words exist: `uncertainRequestsNote` and `connectionStatusText(status, n)` (`src/ai/provider/connection_status.cpp:113-120`). No caller uses the
  two-argument form; the status bar indicator uses the one-argument form (`src/gui/connection_status_indicator.cpp:40`), so the count is never shown there.
  The count is known (`ProviderUsage::uncertainAttempts`, `src/workspace/provider_budget.cpp:252`), but only the cost view prints it (`cost_token_view.cpp:145`).
- `announceRoleModelChanges` (`include/midigenesis/orchestration/role_model_change.h:47-50`, `src/orchestration/role_model_change.cpp:43`) has no caller.
  Only the revision panel compares one proposal's model (`src/gui/revision_request_panel.cpp:205-220`). A composer session or workbench run that sends a
  role to another model than its last proposal says nothing before the send. `revisionSendPreviewText` has no src caller either.

## Clarifications

### Session 2026-12-24

Autonomous run: each answer is the writer's careful default, not an answer of the owner.

- Q: Which count is shown: attempts of the whole song folder or of the open session only? → A: The whole open song folder (all its sessions), as `ProviderUsage::uncertainAttempts` counts them; the person settles them per folder.
- Q: What exact words does the model change line use? → A: `RoleModelChange::text` as built (role_model_change.cpp); this feature adds no new wording, and the test compares with that function's output, not a copied string.
- Q: Where is the start preview for a composer session? → A: The status text the composer panel shows when Start is pressed, before the coordinator sends; the lines are added there and to the session's record. A workbench run uses its run summary line the same way.
- Q: Does a shown model change block the start until confirmed? → A: No; it is shown, recorded and the start goes on as today (FR-005: no new question). The revision panel's own gate stays as it is.
- Q: When is the uncertain count read? → A: When a song folder is opened, after each settle action, and on each connection status change; no timer.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The status bar says how many requests have no known outcome (Priority: P1)

**Why this priority**: an uncertain request may have been charged; the person must know it exists and that it is not resent.

**Independent Test**: offscreen, a song folder whose journal holds 2 dispatched attempts without results: after reopening, the status bar's full text (tooltip and
accessible description) ends with "; 2 requests with no known outcome, not resent"; the provider's request count stays 0.

**Acceptance Scenarios**:

1. **Given** N > 0 uncertain requests in the open song folder, **When** the status bar shows the connection, **Then** its full text names N with the words above.
2. **Given** N = 0, **Then** the text is as today.
3. **Given** the person settles one (keeps or discards it), **Then** the count goes down at the next update.

### User Story 2 - A role's model change is shown before its send (Priority: P1)

**Independent Test**: offscreen, a song whose latest harmony proposal was made by profile A / model X; the role is now configured to model Y: starting a composer
session shows one line naming the role, X and Y before any request is sent; the scripted provider's count is 0 until the person goes on.

**Acceptance Scenarios**:

1. **Given** one or more roles whose model changed, **When** the person starts a session or a workbench run that sends them, **Then** one line per role is shown
   in the start preview before the first send, and the person goes on with the same Start (no new question).
2. **Given** no change, **Then** nothing is shown and the start is as today.
3. **Given** a role without a proposal, **Then** no line for it.

### User paths (B13.6)

```
PATH      window: studio (offscreen) > open a song folder whose journal holds 2 uncertain attempts
INPUT     the journal fixture: 2 attempts dispatched, no committed result
SEES      status bar tooltip "...; 2 requests with no known outcome, not resent"
STORED    the attempts stay uncertain; no new attempt
KILL      close and reopen: the same text; still no new attempt
NOT       a journal without uncertain attempts: today's text
TEST      backlog.mg_4558.ac01 (test_connection_status_indicator uncertainCountShown, new), gate tier, offscreen
```
```
PATH      window: studio (offscreen) > composer session > Start, MockRemote provider, harmony role configured to another model than its last proposal
INPUT     the song's latest harmony proposal made by model X; the role now set to model Y
SEES      before the first send: the roleModelChange line for harmony (X to Y) in the start preview
STORED    the session record holds the shown line; the provider count is 0 before Start is pressed
KILL      close before Start: nothing sent, nothing recorded
NOT       the same model: no line
TEST      backlog.mg_4558.ac02 (test_composer_session modelChangeShownBeforeSend, new), gate tier, offscreen
```

### Edge Cases

- A song without a song folder (classic project): no journal, count 0.
- Several roles changed: one line each, in the session's role order.
- A role changed only from a mock to a real model, or back: shown (mock flag differs).
- Offline route: no line (nothing is sent).
- The status bar's compact text stays the state only; the count is in the full text, tooltip and accessible description (MG-536).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The connection status bar MUST show the number of uncertain requests of the open song folder with the existing words, in its full text, tooltip and
  accessible description.
- **FR-002**: The count MUST update when an uncertain request is settled and when another song folder is opened.
- **FR-003**: Before a composer session or workbench run sends a role whose model changed since that role's latest proposal, the start preview MUST show one line
  per such role.
- **FR-004**: The line MUST be shown before any request is sent and recorded with the session.
- **FR-007**: The count MUST cover the whole open song folder and be read at open, after each settle and at each connection change; the change lines MUST use `RoleModelChange::text` and not block the start.
- **FR-005**: Nothing is resent, no provider is switched, and no new question is added.
- **FR-006**: With no uncertain request and no change, the texts MUST be as today.

### Tests and planted faults

| Req | Test (where it runs) | Planted fault |
|-----|------|------|
| FR-001, FR-002 | `backlog.mg_4558.ac01` (new, offscreen), journal fixture | the one-argument text (today) |
| FR-003, FR-004 | `backlog.mg_4558.ac02` (new, offscreen, MockRemote) | announce not called (today); the line shown after the first send |
| FR-005 | both tests: provider and attempt counts | an automatic resend on reopen |
| FR-006 | the existing indicator and composer tests unchanged | |

### Key Entities

- **Uncertain count**: the number of attempts of the open song folder in the uncertain state.
- **Model change line**: `RoleModelChange::text` for one role.

## Success Criteria *(mandatory)*

- **SC-001**: With 2 uncertain attempts, the full text names 2 in 2 of 2 openings (open, reopen) and 0 requests are sent.
- **SC-002**: A changed role is named before the first send in 1 of 1 starts, and 0 requests are sent before Start.

## Assumptions

- The words of `uncertainRequestsNote` and `RoleModelChange::text` are used as built.
- Same place, other ids: MG-536, MG-494, MG-4207, MG-4535, MG-4554 (part M), the revision panel's own gate (unchanged).
- Promise texts for converge (A8): the user guide's "Status bar" or AI page says that uncertain requests are counted and never resent; test backlog.mg_4558.ac01.
