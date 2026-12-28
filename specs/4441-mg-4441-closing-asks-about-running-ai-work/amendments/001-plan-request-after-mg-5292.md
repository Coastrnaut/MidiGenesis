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
  be sent. A request that is held back because the provider asked for a wait (MG-4822) hasn't been sent and costs nothing: closing ends it without
  this question.
- **A2, the request stays booked** (adds to FR-003). Stop MUST NOT settle, release or resend the request. When its outcome isn't known, its
  reservation stays charged, also after the song is opened again, and the attempt keeps its unknown outcome.
- **A3, an answer that can't be stored** (replaces, for Compose with AI, the sentence "The answer could not be stored, so it is not shown: ..." in
  contracts/closing-questions.md; adds to FR-015). The answer appears in MG-5292's box and the studio stays open: "Not closed: an answer of the AI is only in this
  window." The next closing asks about it with the box's question.
- **A4, order.** First the one question about everything that runs, then the questions about answers in the boxes. An answer that arrived during the
  stop is stored, or is in the box before the second question.
- **A5, a cut-off or failed answer that came during the stop** is kept as MG-5293 says.
- **A6, "the tab's song".** A studio window with a song folder never changes to another folder (MG-4448). Another song shown in the window, a new
  song and another branch don't end the plan request. So closing the studio is the only case.
- **A7, Windows ends its session.** Until MG-4441 joins, MG-5292's rule holds: nothing is asked. MG-4441's FR-017 goes further (it asks Windows to wait for an
  answer that only a window holds). When both are together, FR-017 decides and MG-5292's test `endOfWindowsSessionAsksNothing` changes with it.

## Words

None new. "The AI is still working", "Stop the request and close" and "Keep the window open" are those of MG-4399.

## Moving the code to the current base

- Take from 9ec282967a the plan request's part only: `AiSongFlow::paidRequestRuns()` and its place in the question of `MainWindow` (`mayStopSessionRequest`, `askToStopRequests`,
  and the closing that goes on when the request has ended). A1 needs one more check there: `inFlight_->waitBeforeSendMs() > 0`.
- Leave out `PlanAsk::lastRequest`: MG-4749's handling of Cancel already keeps a repair from being sent. Leave out `answerNotStored()`:
  MG-5292's box replaces it.
- FR-002 (one question for all places) stays MG-4441's own. This part adds only the plan request to the question of today.

## Tests (additions to US4; stand-ins that say they are a real model, no outbound connection)

| Case | Given, when, then |
|---|---|
| closingDuringThePlanRequest, keptOpenThePlanComes (exist there) | the question; keep open: the plan comes; Stop: 0 further requests, the studio closes by itself |
| waitingPlanRequestNotAsked | a request held back by the provider's wait; closing: no question, 0 requests, nothing charged |
| stoppedPlanStaysBooked | Stop while the request is out; the song opened again: the attempt has an unknown outcome, its worst case still counts, 0 requests |
| stoppedPlanNotStored | the answer arrives during the stop and the song can't be written: the studio stays open, the box holds the whole answer |
| otherSongKeepsThePlanRequest | another song or branch is shown while the request runs: no question, the plan is stored with its own song |

Red first: closingDuringThePlanRequest and stoppedPlanNotStored can't pass at 35bed319c2, where closing asks nothing.
The others may be green at once; then their plants say what they guard.
Plant, described only: `mayStopSessionRequest` leaves the plan request out; expected red: closingDuringThePlanRequest. It runs only after the owner's own yes.
