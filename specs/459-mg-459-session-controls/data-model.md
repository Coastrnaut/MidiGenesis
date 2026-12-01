# Data model: MG-459 Session controls

Events on the session subject (append-only, payload JSON):

| Kind | Schema | Fields |
|---|---|---|
| session.run_started | mg.session.run_started/1 | reason (start / resume), mode, policyVersion (autonomous start) |
| session.reopened | mg.session.reopened/1 | moved (tasks moved by the restart rule) |
| session.closed_by_person | mg.session.closed/1 | checkpoint, running [plan keys], pendingDecisions, counts {state: n} |

Derived:
- everStarted = any run_started; running = newest run_started is after the newest reopened.
- started = running and status active and pause phase running.
- Availability: Start (not ever started, active, plan approved, collaborative milestones defined), Pause (started),
  Resume (paused, interrupted, pausing, or active and ever started but not running), Cancel (not closed), Save & close
  (writable). Read-only: every control unavailable with "the project is open read-only".
