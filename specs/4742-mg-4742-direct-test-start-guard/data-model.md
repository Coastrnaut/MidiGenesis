# Data model: MG-4742

No stored data. The value a runner finds and what it does:

| Value found | Value used | Lines on standard error |
|---|---|---|
| absent, empty | `1` | 0 |
| `1` | `1` | 0 |
| `0` | `0` | 1 (guard off) |
| anything else | `1` | 1 (names the value) |
