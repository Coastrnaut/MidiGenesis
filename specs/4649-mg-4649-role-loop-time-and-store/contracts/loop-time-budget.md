# Contract: the loop time budget

## Refusal
- When: before a send of a role's tool loop, a request of this loop was already sent in this run, and
  max(0, now - first send) >= the loop's budget.
- Result: ai::ProviderFailure { kind LimitExceeded, code "budget.time", no HTTP status, message:
  "the role's time for this run is used up (<elapsed> since its first request, limit <limit>); nothing more was sent" }.
- Nothing is sent; the inner provider is not called.
- Order of checks: cancelled, tools changed, calls (budget.calls), tokens (budget.tokens), time (budget.time).

## Budget
- maxLoopMillis > 0: that value. maxLoopMillis == 0: maxMillis x turns (saturating), or no check when maxMillis <= 0.

## The role's end
- First run: role offline, provenance fallbackCode "budget", limitText = the message (listed as an offline role, MG-4735).
- Resumed run: the run stops at the role (Coordinator::noAnswer() code budget.time), status Cancelled, the role stays open.

## Composer stop sentence (resumed run, noAnswer code budget.time)
- "Stopped at <role title>: its time for this run ran out. Nothing more was sent and the run is kept." followed by
  " Resume interrupted run sends paid requests again, with new time." (model paid per request) or
  " Choose Resume interrupted run to go on, with new time." (otherwise).
