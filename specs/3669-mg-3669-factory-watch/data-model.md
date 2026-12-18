# Data model: MG-3669

- `runner.lock` (JSON): `pid`, `start_time` (platform process start time), `host`, `started_at`, `heartbeat_at`.
  Written atomically; removed when the runner ends. Takeover appends a `takeover` event (old pid, reason
  `not_alive` | `heartbeat_old`).
- `events.log`: append-only lines `UTC<TAB>kind<TAB>cell<TAB>attempt<TAB>state<TAB>code`; kinds `start`, `end`,
  `pause`, `stop`, `release_wait`, `stall`, `takeover`, `uncertain`, `runner_start`, `runner_end`.
- `status.tsv`: header `cell	title	state	class	attempts	last_change_utc	next_action`; one row per pool cell; state
  `waiting` for a cell with no attempt. Tabs and newlines in titles are replaced by spaces.
- `stall.json`: `minutes`, `last_progress_utc`, `cells_waiting`, `noticed_at_utc`.
- Attempt record (`mg.factory.attempt/1`): recovery sets `state` `uncertain`, `class` `uncertain`, `code`
  `factory.runner_gone`, `next_action` `factory rerun --cell N`, `recovered_at`.
