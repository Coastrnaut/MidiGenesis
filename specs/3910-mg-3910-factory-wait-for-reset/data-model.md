# Data model: Factory --wait-for-reset (MG-3910)

## Run options (in memory)

| Field | Default | Range |
|-------|---------|-------|
| wait for reset | off | on, off |
| poll interval | 600 s | 5..120 minutes |
| maximum wait | 168 h | 1..192 hours |

## status.json during a wait

Existing fields `state` ("paused"), `code`, `message`, `updated_at`, `attended`, plus `waiting`:

| Field | Meaning |
|-------|---------|
| since, since_utc | when the wait began |
| next_poll_at, next_poll_at_utc | when the next poll is due |
| until, until_utc | the latest end |
| polls | polls made in this wait |
| five_hour_percent, weekly_percent | the newest figures (five-hour null when not reported; both null while the figures are missing) |
| figures_missing | polls in a row without figures; 0 after a good one |

`waiting` exists only while a wait lasts: a resume and every end write a status without it. A runner that dies leaves it;
readers then use the runner's liveness.

## events.log lines

| Kind | State | Code field |
|------|-------|------------|
| reset_wait | paused | the wait's code |
| reset_poll | paused | `five_hour=P weekly=P` (`five_hour=not_reported`), or `no_reading` |
| reset_resume | running | `since=UTC before: five_hour=P weekly=P after: five_hour=P weekly=P` |
| reset_wait_end | paused or stopped | the code that ended the wait |

Cell and attempt are 0 on all four.

## States

running → (limit reached or figures missing) waiting → (dropped, plan and consent hold) running;
waiting → paused: `factory.usage_unknown`, `consent.stale`, `factory.plan_changed`, `factory.reset_wait_expired`,
`factory.pause_file`; waiting → stopped: `factory.stop_file`, `factory.runner_superseded`.
