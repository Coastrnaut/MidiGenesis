# Contract: keyboard journey report

Written by `test_keyboard_journey` when `MG_KEYBOARD_JOURNEY_REPORT` names a file (one JSON object, UTF-8):

```json
{
  "schema": "midigenesis.keyboard-journey",
  "version": 1,
  "evidence_class": "automated",
  "platform": "offscreen",
  "shells": [
    {"shell": "classic", "pointer_events": 0, "network_objects": 0,
     "steps": [{"id": "KJ-01", "ref": "W1", "keys": "Ctrl+G", "ok": true, "detail": "..."}],
     "failed": ["KJ-18"], "registered_open": ["KJ-18"], "unregistered": [], "stale": []}
  ]
}
```

Test verdict: pass only if, for every shell, `pointer_events == 0`, `network_objects == 0`, `unregistered` and
`stale` are empty, and all 21 step IDs are present.
