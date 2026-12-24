# Feature Specification: Requests with no known outcome and a role's model change are shown before a send

**Feature Branch**: `spec/t1-parts` (part M, MG-4558)

**Created**: 2026-12-24

**Status**: Draft

**Input**: MG-4558 (MONEY, CONSENT). Ledger AC-1: "N requests with no known outcome, not resent". AC-2: a role's model change is shown before a send.

## Words

- **Request with no known outcome** (uncertain request): a request that was dispatched but has no committed result, for example after a crash; the song
  folder's request journal marks it `uncertain` on reopen and it is never resent by itself (Round 3 rule).
- **Role's model change**: a role's configured profile or model now differs from the one that made that role's latest proposal. (A switch between the
  scripted mock and a real model with the same profile and model names is not a model change here; see Edge Cases.)

**The gap in this version** (read in the code at e38055a034, not reproduced; code places in plan.md, "Code places"):

- The words for the count exist ("N requests with no known outcome, not resent"), but the status bar never shows them. The count itself is known; only the cost
  view prints it.
- The program can already write one line per role whose model changed, but nothing calls it. Only the revision panel compares one proposal's model. A
  composer session or workbench run that sends a role to another model than its last proposal says nothing before the send.

## Clarifications

### Session 2026-12-24

Autonomous run: each answer is the writer's careful default, not an answer of the owner.

- Q: Which count is shown: attempts of the whole song folder or of the open session only? → A: The whole open song folder (all its sessions), as the folder's
  usage record counts them; the person settles them per folder.
- Q: What exact words does the model change line use? → A: The line the program already writes for a role's model change, as built; this feature adds no new
  wording, and the test compares with that output, not a copied string.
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
session shows one line naming the role, X and Y; in the same Start the line is shown and recorded before the coordinator's first request (the session record
holds the line, then the scripted provider receives request 1).

**Acceptance Scenarios**:

1. **Given** one or more roles whose model changed, **When** the person starts a session or a workbench run that sends them, **Then** one line per role is shown
   in the start preview and recorded with the session before the coordinator's first request of that Start, and the start goes on (no new question).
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
SEES      in the start preview: the model change line for harmony (X to Y)
STORED    the session record holds the shown line, written before the scripted provider receives request 1 of this Start (order checked: line, then request 1)
KILL      the provider is set to hold request 1; close the window then: the record holds the line, the provider has request 1 only as dispatched (uncertain on
          reopen, never resent)
NOT       the same model: no line
KILL      (second case) close the window before Start is pressed: nothing recorded, the scripted provider's request count 0
TEST      backlog.mg_4558.ac02 (test_composer_session modelChangeShownBeforeSend, new), gate tier, offscreen
```

### Edge Cases

- A song without a song folder (classic project): no journal, count 0.
- Several roles changed: one line each, in the session's role order.
- A role changed only from the scripted mock to a real model, or back, with the same profile and model names: no line. The role configuration holds no mock
  flag and the built comparison is of profile and model; the provider's own consent before its first send still covers a real model.
- Offline route: no line (nothing is sent).
- The status bar's compact text stays the state only; the count is in the full text, tooltip and accessible description (MG-536).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The connection status bar MUST show the number of uncertain requests of the open song folder with the existing words, in its full text, tooltip and
  accessible description.
- **FR-002**: The count MUST update when an uncertain request is settled and when another song folder is opened.
- **FR-003**: Before a composer session or workbench run sends a role whose model changed since that role's latest proposal, the start preview MUST show one line
  per such role.
- **FR-004**: In the same Start, the line MUST be shown and recorded with the session (or the workbench run) before the first request is sent.
- **FR-007**: The count MUST cover the whole open song folder and be read at open, after each settle and at each connection change; the change lines MUST be the
  program's existing model change lines and not block the start.
- **FR-008**: The AI guide's opening paragraph (docs/guides/ai-composer.md:10-14, "a request whose outcome is uncertain is never resent by itself") MUST gain: the
  status bar counts such requests, and a role's model change is named before its send.
- **FR-005**: Nothing is resent, no provider is switched, and no new question is added.
- **FR-006**: With no uncertain request and no change, the texts MUST be as today.

### Tests and planted faults

| Req | Test (where it runs) | Planted fault |
|-----|------|------|
| FR-001, FR-002 | `backlog.mg_4558.ac01` (new, offscreen), journal fixture | the one-argument text (today) |
| FR-003, FR-004 | `backlog.mg_4558.ac02` (new, offscreen, MockRemote): order line recorded, then request 1 | no line (today); the line recorded after request 1 |
| FR-003 | `backlog.mg_4558.ac03` (new, offscreen): a workbench run with a changed role shows and records the line in its run summary before request 1 | the workbench run without the line |
| FR-005 | both tests: provider and attempt counts | an automatic resend on reopen |
| FR-006 | the existing indicator and composer tests unchanged | a changed text with no uncertain request and no change |
| FR-007 | `backlog.mg_4558.ac01`: two sessions' attempts counted, the count read again after a settle; `backlog.mg_4558.ac02`: the line equals the program's existing model change line; Start not blocked | the session's count only; a copied string |
| FR-008 | `docs.mg_4558_ai_guide_text` (new, CI docs): the sentence in docs/guides/ai-composer.md | page unchanged |
| SC-001 | `backlog.mg_4558.ac01` (open and reopen) | as FR-001 |
| SC-002 | `backlog.mg_4558.ac02` | as FR-004 |

### Key Entities

- **Uncertain count**: the number of attempts of the open song folder in the uncertain state.
- **Model change line**: the program's existing line for one role's model change.

## Success Criteria *(mandatory)*

- **SC-001**: With 2 uncertain attempts, the full text names 2 in 2 of 2 openings (open, reopen) and 0 requests are sent (test `backlog.mg_4558.ac01`).
- **SC-002**: A changed role is named and recorded before request 1 in 1 of 1 starts (test `backlog.mg_4558.ac02`).

## Assumptions

- The existing words for the count and for the model change line are used as built.
- Same place, other ids: MG-536, MG-494, MG-4207, MG-4535, MG-4554 (part M), the revision panel's own gate (unchanged).
- Promise texts for converge (A8): the sentence of FR-008 in docs/guides/ai-composer.md (:10-14); tests `docs.mg_4558_ai_guide_text`, `backlog.mg_4558.ac01`.
