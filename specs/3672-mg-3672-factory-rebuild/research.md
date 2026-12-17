# Research: MG-3672

- **Decision**: the builder is named by `chart::kTimingRules`. **Rationale**: it is the version the chart builder already stamps on every build (BuiltSong.timingRules), so the record and the MIDI agree. **Alternatives**: the product version string (rejected: changes with unrelated code).
- **Decision**: refuse on any mismatch instead of rebuilding over it. **Rationale**: mirrors the harness rule "rebuild only if the hash matches the index" and never hides a hand edit. **Alternatives**: rebuild and log the overwritten hash (rejected: loses unrecorded work).
- **Decision**: the default `--credit` is "MG Chart", as `midi-export` uses for a standalone chart.
- **Decision**: reuse the MG-3659 event schema for run decisions. **Rationale**: one checker, one chain rule; the anchor makes the log independent of any song header.
