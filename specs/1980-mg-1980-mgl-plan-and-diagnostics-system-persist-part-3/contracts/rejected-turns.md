# Contract: rejected repair turns (MG-1980)

CLI `studio song` plan JSON, optional key present only when non-empty:

```json
"rejected_turns": [
  {"turn": 1, "codes": ["mgl.parse.unclosed_block", "plan.kit.no_bass"], "text_sha256": "<hex>", "text": "present"}
]
```

`text` is `present`, `not_in_copy` or `no_plan`; the rejected text itself is never printed. Old projects: key absent.
