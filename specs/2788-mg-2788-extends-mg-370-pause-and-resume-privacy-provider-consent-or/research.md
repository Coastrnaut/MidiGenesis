# Research: MG-2788

## Where a request can be sent

- Decision: the only send path is `RequestJournal::dispatch` (and `beginDispatch`), which issues a single-use permit; the check's
  counting sender is the `send` function given to `dispatch`.
- Rationale: MG-340 makes every provider send take a committed dispatch mark; counting calls behind it, plus recorded requests
  and dispatch marks, covers every way resume could resend.
- Alternatives: a mock ModelProvider counting `send()` calls; rejected because resume has no provider at all, so such a counter
  would trivially read 0 and prove nothing about the journal.

## Which paths resume through

- Decision: PauseControl (pause -> settle -> resume) and SessionControls (start, pause, resume; save and close, reopen, resume).
- Rationale: these are the two person-facing paths named in MG-370 and MG-459.
- Alternatives: the MG-494 resume overview; read-only and already proven to send nothing.

## The three unresolved outcomes

- Decision: unknown (dispatched, then `recover()` after a stop), response incomplete (`recordIncomplete`), in flight at a stop
  (dispatched, no answer, then reopen).
- Rationale: these are the MG-341 outcomes for which a charge may already have happened.

## Planted fault

- Decision: a test-only "faulty resume" that, after the real resume, retries the unresolved request (person's resolve with the
  acknowledgement, done automatically) and dispatches it through the counting sender; the before/after comparison must flag it.
- Rationale: it is exactly the forbidden behaviour, built without changing product code.
