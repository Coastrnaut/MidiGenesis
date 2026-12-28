# Data Model: MG-1367

- **EgressEvent** (moved to MG-4764): seq (int64 >= 1, gap-free per process), utc (ISO-8601), kind (open | end), destination
  ("host:port", no user info, path or query), purpose (1..32 printable chars, default "unspecified"), code (end only:
  "ok" or the result's failure code), duration_ms (end only, >= 0).
- **EgressEventLog** (moved to MG-4764): capacity 1000; when full, the oldest is dropped and `dropped` counts it.
- **KeyCheckEntry**: utc, provider_kind ("claude"), code (key.valid | key.invalid | key.unreachable | key.missing |
  key.invalid_format | key.no_tester), http_status (0 = unknown), saved (bool).
- **TimingMatch**: word (elapsed | remaining | allowance), place (system | turn:<n> | tool_result:<n>), offset.
