# Data model: MG-3665

- **BatchRequest**: count 1..1000, kind (an MG-3653 profile id), note (the remaining words, may be empty), seed (epoch
  ms at the request), sentence (verbatim).
- **Parse result**: BatchRequest | not a batch (no count or no known kind) | `factory.ask.count` (count outside 1..1000).
- **View state**: planned -> approved -> pilot -> waiting_for_release -> released -> done; paused(reason) and
  stopped(reason) from any running state. Shown with the MG-3656 status counts.
- **Run folder**: MG-3656 layout (`run.json`, `consent.json`, `release.json`, `usage.json`, `cells/NNN/...`).
