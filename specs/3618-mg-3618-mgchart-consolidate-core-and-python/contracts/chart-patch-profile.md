# Contract: `midigenesis chart-patch-profile`

```text
midigenesis chart-patch-profile PROFILE.json --dialect funk|industrial|... --lane CODE
```

| Outcome | Exit | stdout | stderr |
|---|---|---|---|
| valid | 0 | `{"ok":true,"sha256":"<64 lowercase hex of the file bytes>"}` | empty |
| refused | 5 | empty | `error: <reason>` (spec FR-003 list) |
| unreadable file | 3 | empty | `error: <I/O message>` |
| missing or extra argument | 2 | empty | usage |

Profile fields (any other field is refused): `dialect` (string, equals `--dialect`), `lane` (string, equals `--lane`),
`patch` (non-blank string), `blocked_keys`, `allowed_keys` (unique integers 0..127; `allowed_keys` non-empty when
present; the two disjoint), `calibration` (object with non-empty strings `kit`, `plugin_state`, `articulation`, `id`,
`date`, integer `offset` with |offset| <= 127 and a finite number `gain_db`), `velocity_bands` (objects with exactly
`key`, `low`, `high`, `db`; integers 0..127 and 1 <= low <= high <= 127; finite `db`; no overlap per key), `responses`
(only with `calibration` and without bands; objects with exactly `id`, `key`, `when`, `db`; unique non-empty `id`;
`when` holds `velocity` and only `velocity`, `duration`, `cc7`, `cc11`, `bend`, `release_ms`, each a pair
[low, high] of finite numbers with low <= high), `floor_db` (present exactly when bands or responses are non-empty;
finite), `zero_gain_mutes` (boolean). At least one of blocked keys, allowed keys, bands or responses is non-empty.

The check reads no other file and has no side effects. The Python review package keeps the parsed profile echo.
