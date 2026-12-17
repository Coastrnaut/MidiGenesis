# Data model: MG-3668

- Arm `wall_limit_s` (60..14400, default 3600), in the label.
- Attempt record: `class` (ok | refused_by_model | spend | rate_limit | malformed | timeout | other), `next_action`.
  `timeout` keeps state `uncertain` with an end time and the class; `refused_by_model` has state `held`.
- Usage source: a function giving an optional reading (five-hour %, weekly %, read time, source name).
