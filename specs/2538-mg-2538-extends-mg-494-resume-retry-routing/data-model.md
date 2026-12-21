# Data model

`TraceStep`: `number` (from 1), `session`, `task`, `role`, `taskState`, `source` (`request`, `tool_loop`, `none`), `id` (attempt or
`loop#turn`), `state` (recorded state), `sent`, `answer` (`none`, `incomplete`, `complete`), `candidate`, `applied`, `duplicateOf` (step
number, 0 = none), `unknown`, `abandoned`.

Rules: `unknown` needs `sent` and `answer` = `none`. `applied` needs `candidate`. `duplicateOf` is smaller than `number`, same task, both
sent. `source` = `none`: a task without any request; every other field is empty.

`RunTrace`: `steps`; `resumeAt` (step number, 0 = none); `recovered` = there is at least one step and `resumeAt` is 0.
