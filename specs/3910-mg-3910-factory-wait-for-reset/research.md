# Research: Factory --wait-for-reset (MG-3910)

## R1 Where to wait

- **Decision**: between worker rounds. The start gate sets the halt as today; the workers end; the runner then decides
  whether the halt is a reached limit and waits.
- **Rationale**: every send that is going has then ended and been settled, and no lock is held while sleeping.
- **Alternatives considered**: waiting inside the start gate like the quiet-window wait (other workers would keep
  finishing under a changing state and each worker would poll); ending the process and starting it again from a scheduler
  (a new standing job outside the run folder).

## R2 What starts a wait

- **Decision**: a gate reading at or above a limit, or a send refused with `cli.usage_limit` whose after-send reading is
  at or above a limit. A reading without figures starts it too, also after a send.
- **Rationale**: a refusal text alone may be another limit, so a reading under both limits stops the run. At 99% the last send is
  likely to be refused at the limit, so ignoring that case would end most overnight runs.
- **Alternatives considered**: waiting on any spend refusal (credit and login problems do not reset by themselves).

## R3 Polling

- **Decision**: first poll one interval after the wait began; the next one interval after the previous poll ended;
  default 10 minutes, 5 to 120. The reader is the run's own `usage` function, so MG-3908's rules and log apply as is.
- **Rationale**: a weekly reset is hours or days away; 10 minutes equals the age limit of a reading. 5 minutes keeps a
  weekly wait under about 2,000 local reports.
- **Alternatives considered**: reading the reset time from the report ("resets Dec 24, 4pm"): undocumented text with a
  local time zone; a wrong parse would wait too long or poll early.

## R4 Failed polls

- **Decision**: a refusal of the reader (suspected model reply, API key) ends the run paused with `factory.usage_unknown`; every
  other poll without figures keeps the run waiting.
- **Rationale**: the lead's briefs: no retry on a refusal; and after a reset by hand only the usage report shows it, so the run
  must keep asking while the figures are missing. In real logs of 2026-12-22 reports without figures were common.
- **Alternatives considered**: ending at any failure (the first version): a run would then end in the night on one slow report.

## R5 Consent and plan

- **Decision**: after the drop, compare the hash of `run.json` on disk with the hash the run started with
  (`factory.plan_changed`), then the existing `consentStale`; read the consent receipt again.
- **Rationale**: the start gate compares consent with the plan in memory; after days the file itself must be checked.

## R6 Watch and status

- **Decision**: `paused` with a `waiting` part and a live runner means the run goes on; a dead runner means it ended.
- **Rationale**: the existing liveness (process and heartbeat) already tells the two apart.
