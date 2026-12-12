# Data model: MG-1274

Record (`mg.role_passk.record/1`, one JSON object per line; blank lines ignored):
schema, role (non-empty text), brief (non-empty text), seed (integer), repeat (integer), proposals (integer >= 0),
rejected (integer, 0 <= rejected <= proposals), success (bool). Extra keys are refused. Unique key: (role, brief, seed, repeat).

Report (`mg.role_passk.report/1`): schema, k, records, provider_calls (0), estimator text, roles: [ {role, records,
tasks, tasks_excluded, proposals, rejected, rejection_rate|null, pass_k|null, pass_at_k|null} ] in byte order of role.
