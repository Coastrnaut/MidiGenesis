# Contract: `theme_check` block (`mg.theme_check/1`)

`studio analyze --all --json` -> `result.theme_check`. Without `--all` the block is absent.

```json
{"schema": "mg.theme_check/1", "checked": true, "main_theme": "HOOK", "sections": 3,
 "tagged_recurrence": 1.0, "realised_recurrence": 0.6666666666666666,
 "themes": [{"theme": "HOOK", "theme_notes": 5, "checkable": true,
             "sections": [{"section": 1, "label": "B", "tagged_notes": 10, "realised_notes": 0, "statements": 0,
                           "realised_share": 0.0, "realises_theme": false}]}],
 "findings": [{"code": "theme.not_realised", "severity": "advisory", "status": "violated", "evidence": "notes",
               "theme": "HOOK", "section_index": 1, "realised_share": 0.0}],
 "note": "intervals only; rhythm is not compared; not a quality judgement"}
```

- Not checked: `checked` false, `reason` one of `no recorded theme`, `no sections`, `no note is tagged with a recorded theme`;
  the two recurrence fields are null.
- A theme of one note: `checkable` false with `reason`; if it is the main theme, `realised_recurrence` is null.
- Section numbers count from 0 in the stored section order.
- `longform.theme_recurrence` in the same output keeps its own rule and equals `tagged_recurrence`.
