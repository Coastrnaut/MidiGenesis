# Data Model: MG-2646

## Exported call (added keys)
- `effort_sent`: string (redacted, at most 16 printable characters from MG-2620) or null.
- `requested_model`: string (redacted); never empty when `model` is not empty.
- `served_matches_requested`: bool.

## Configuration summary (added keys)
- `effort_sent`: object {value: count}; calls without effort counted under `none`.
- `served_mismatch_calls`: integer >= 0.
