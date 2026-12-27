# Contract: lock and request sections of `studio branch diff` (MG-3017)

```text
studio branch diff --from A [--to B] [--request-tracks 3,5] [--request-bars 9-16] --input SONG --json
```

Output gains (all existing properties unchanged):

```json
"locks": [{"subject": "track", "identity": "3", "state": "identical", "notes_changed": 0, "controls_changed": 0}],
"request": {"tracks": [5], "bars": [9, 16], "changed_inside": 12, "took_effect": true, "changed_outside": 0, "outside": [], "more": 0}
```

`locks` is always present (empty array without locked material). `request` only with a request option. A request option
with a bad value: exit 2, `studio.usage.request`, nothing compared. Exit codes otherwise unchanged; a changed locked item
does not change the exit code.

Core (Qt-free): `DiffLocks checkLocksAndRequest(const Composition& before, const Composition& after, const std::optional<DeclaredScope>& request)`; `Json diffLocksJson(const DiffLocks&)`.
