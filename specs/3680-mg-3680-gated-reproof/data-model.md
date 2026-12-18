# Data model: MG-3680

## Plan `mg.factory.reprove.plan/1`

```json
{"schema": "mg.factory.reprove.plan/1",
 "items": [
  {"id": "s1", "kind": "song", "dir": "songs/001", "attempt": 1,
   "catalogues": ["cat/prints.json"], "parent_chart": null, "binding": null, "coverage": null,
   "pins": {"prompt": "prompt.txt"}, "credit": "MG Chart", "keymap": null, "require_sound": false, "scored_build": {"id": "...", "program_sha256": "..."}},
  {"id": "t1", "kind": "step", "dialect": "funk", "chart": "t1/final.mgchart", "midi": "t1/final.mid",
   "binding": "t1/binding.json", "verdict": "t1/verdict.json", "reverdict": "t1/verdict-gated.json",
   "made_build": {"id": "0.9.0@abc", "program_sha256": "..."}, "purpose": "dev", "credit": "MG Chart"}
 ]}
```

Rules: `id` unique and non-empty; `kind` song or step; song needs `dir`; `attempt` optional (all attempts when absent) and
must exist; step needs `dialect`, `chart`, `midi`, `binding`, `made_build.id`. Paths relative to the plan's folder; every
path passes the holdout guard. At most 10000 items, plan at most 16 MiB.

## Report `mg.factory.reprove/1`

```json
{"schema": "mg.factory.reprove/1", "plan_sha256": "...", "reproved_by": {"id": "...", "program_sha256": "..."},
 "purpose_changed": false,
 "results": [{"item": "s1", "kind": "song", "attempt": 1, "state": "reproved|quarantined", "codes": [],
              "purpose": "dev", "builds": {"made": {...}, "reproved": {...}}, "differences": [],
              "archived_post_sha256": "...", "reproved_post_sha256": "..."},
             {"item": "t1", "kind": "step", "state": "...", "codes": [...], "purpose": "dev", "credit_label": "prototype",
              "builds": {"made": {...}, "scored": {...}, "reproved": {...}},
              "midi": {"archived_sha256": "...", "reproved_sha256": "..."}, "binding_code": "", "differences": []}],
 "build_splits": [{"item": "t1", "made": {...}, "scored": {...}}],
 "totals": {"results": 2, "reproved": 1, "quarantined": 1}}
```

Difference: `{path: JSON pointer, kind: score|decision|missing|extra, archived, reproved}`; at most 200 per result
(`differences_truncated: true` beyond).

Codes: `reprove.score_differs`, `reprove.decision_differs`, `reprove.input_mismatch`, `reprove.record_problem`,
`reprove.midi_differs`, `reprove.binding`, `reprove.not_rescored`, `reprove.build_split`.

State: `reproved` when no code, else `quarantined`. The re-proof never changes a source file.
