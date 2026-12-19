# Research: dead sections

- **Decision**: a bar is alive when any note of any unmuted part overlaps it (start < bar end and start + duration > bar
  start, velocity > 0). **Rationale**: the acceptance is about the whole band, not the lead; overlap counts held notes.
  **Alternatives**: onsets only (a held chord would leave a "dead" bar that sounds).
- **Decision**: whole bars only. **Rationale**: rests under a bar are phrasing; a fixed unit keeps the finding clear.
  **Alternatives**: a seconds threshold (depends on tempo).
- **Decision**: reuse `Finding`, `locateNotes` and `findingsJson`. **Rationale**: one located-finding form for every
  analysis; readers and tools already parse it. **Alternatives**: a bespoke JSON (a second format).
