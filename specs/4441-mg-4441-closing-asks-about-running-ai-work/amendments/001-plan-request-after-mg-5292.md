# MG-4441 amendment 001: closing while a plan request of Compose with AI runs (MG-5294)

Date: 2026-12-28. Written on `feat/mg-5292-paid-answer-shown`. MG-4441's spec.md, plan.md and tasks.md exist only on
`feat/mg-4434-close-keeps-the-song` (tip 0b9648ae67), which hasn't joined main. This file changes none of them.

## Why an amendment and no new spec

MG-5294 was reserved for: "closing the studio, or the tab's song, while Compose with AI's plan request runs asks first, like the other running
sends; the request stays booked". MG-4441 asks for exactly that: User Story 4, FR-001 to FR-003, FR-013 and FR-015. Its code and its window tests exist on
that branch (commit 9ec282967a, `tests/gui/test_close_asks_ai_work.cpp`). At 35bed319c2 none of it is there: `MainWindow::mayStopSessionRequest` doesn't look at Compose with AI.
What is new is only what follows from the code that came later (MG-4749, MG-4822, MG-5292).

## Additions

- **A1, what counts as running** (adds to FR-013). The question comes while a plan request to a model that isn't a stand-in has left, or is about to
  be sent. A request that is held back because the provider asked for a wait (MG-4822) hasn't been sent and costs nothing: closing cancels it without
  this question, waits until its end is stored, and then goes on. When the request held back is the repair of a plan, that first plan has been
  paid for: it stays kept with the attempt (MG-5293). A question that waits for the provider's pause and isn't recorded yet is cancelled as soon as
  closing goes on, so that it can't leave while closing asks something else.
- **A2, the request stays booked** (adds to FR-003). Stop MUST NOT settle, release or resend the request. The attempt ends as
  failed with the code of the stop, and its worst case stays booked, also after the song is opened again. Only when the end can't be stored does the
  attempt keep an unknown outcome.
- **A3, an answer that can't be stored** (replaces, for Compose with AI, the sentence "The answer could not be stored, so it is not shown: ..." in
  contracts/closing-questions.md; adds to FR-015). The answer appears in MG-5292's box and this closing ends there, with the studio open: "Not
  closed: an answer of the AI is only in this window." No second question comes in it. The next closing asks about it with the box's question.
- **A4, order.** First the one question about everything that runs, then the questions about answers that were in a box before this closing began. For an answer
  that came during the stop and couldn't be stored, A3 holds.
- **A5, a cut-off or failed answer that came during the stop** is kept as MG-5293 says.
- **A8, a plan with errors arrives during the stop** (one sentence for FR-013 and for US4, scenario 3). The repair is recorded and ended as not sent, as
  after Cancel (MG-4749): the attempt is failed, holds the first plan (MG-5293) and counts 2 requests, 1 of them sent. The sentence "refused, and
  no repair was asked for" of 9ec282967a isn't needed, because the attempt ends as failed.
- **A6, "the tab's song".** A studio window with a song folder never changes to another folder (MG-4448). Another song shown in the window, a new
  song and another branch don't end the plan request. So closing the studio is the only case.
- **A7, Windows ends its session.** Until MG-4441 joins, MG-5292's rule holds: nothing is asked. MG-4441's FR-017 goes further (it asks Windows to wait for an
  answer that only a window holds). When both are together, FR-017 decides and MG-5292's test `endOfWindowsSessionAsksNothing` changes with it.

## Words

None new. "The AI is still working", "Stop the request and close" and "Keep the window open" are those of MG-4399.

## Moving the code to the current base

- Take from 9ec282967a the plan request's part only: `AiSongFlow::paidRequestRuns()` and its place in the question of `MainWindow` (`mayStopSessionRequest`, `askToStopRequests`,
  and the closing that goes on when the request has ended). A1 needs one more check there: `inFlight_->waitBeforeSendMs() > 0`.
- How the closing goes on: `AiSongFlow` gets a signal like `ContextActionDialog::requestEnded(bool answersKept)`, sent last in `onReply`, after the
  outcome is stored or the box is filled. `mayStopSessionRequest` waits for it beside the session's and the action's signals, and no longer returns early
  when only a plan request runs. The timer and `runningAiRequests()` of 9ec282967a aren't taken.
- The code comes after MG-5292 **and** MG-5293: A5 and A8 need the kept first plan.
- When `feat/mg-4434-close-keeps-the-song` joins later, its `lastRequest`, `answerNotStored()`, `runningAiRequests()` and its status sentence for the plan
  give way to this part.
- Until that branch joins, this folder has no spec.md on main, only this amendment. The lead looks whether a repository check minds.
- Leave out `PlanAsk::lastRequest`: MG-4749's handling of Cancel already keeps a repair from being sent. Leave out `answerNotStored()`:
  MG-5292's box replaces it.
- FR-002 (one question for all places) stays MG-4441's own. This part adds only the plan request to the question of today.

## Tests (additions to US4; stand-ins that say they are a real model, no outbound connection)

| Case | Given, when, then |
|---|---|
| closingDuringThePlanRequest, keptOpenThePlanComes (exist there) | the question; keep open: the plan comes; Stop: 0 further requests, the studio closes by itself. Changed for a plan with errors: the attempt is failed, holds the first plan, 2 requests counted, 1 sent (today the case asks for 1 and "refused") |
| waitingPlanRequestNotAsked | a request held back by the provider's wait; closing: no question, 0 requests, nothing charged, the end is stored |
| pauseEndsWhileClosingAsks | the question for a plan waits for the provider's pause and isn't recorded; closing asks about an answer, or about unsaved changes, and the pause ends meanwhile: 0 requests, no attempt in the song |
| waitingRepairKeepsFirstPlan | the repair is held back; closing: no question, 1 request sent in all; the song opened again: "Show refused plan" shows the first plan |
| stoppedPlanStaysBooked | Stop while the request is out; the song opened again: the attempt is failed with the code of the stop, its worst case still counts, 0 further requests |
| stoppedPlanNotStored | the answer arrives during the stop and the song can't be written: one question in all; the studio stays open, the box holds the whole answer |
| otherSongKeepsThePlanRequest | another song or branch is shown while the request runs: no question, the plan is stored with its own song |

Red first: closingDuringThePlanRequest and stoppedPlanNotStored can't pass at 35bed319c2, where closing asks nothing.
The others may be green at once; then their plants say what they guard.
Plants, written as patches; none is built or run, and they run only after the owner's own yes:

| Plant | Fault | Expected red |
|---|---|---|
| q01 | closing leaves the plan request out | closingDuringThePlanRequest |
| q02 | a stand-in counts as a paid request | standInIsNotWaitedFor |
| q03 | loading another song cancels the plan request | otherSongKeepsThePlanRequest |
| q04 | the end of a request isn't told | stoppedPlanNotStored |
| q05 | a question that isn't recorded yet stays while closing asks | pauseEndsWhileClosingAsks |
