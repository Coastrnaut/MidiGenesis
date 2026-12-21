# Data model: MG-3050

- **ProposalCheck**: state (current, fits, stale, conflict, locked, unknown), code (the refusal the acceptance would give; empty when admitted), detail (one
  sentence with what changed and the bars), proposal_base, head.
- **StalePart**: track (number in the merged song), track_name, from (song or draft), kinds (chords, key, metre), bars (1-based, ascending).

Rules: current and fits have no code; every other state has one. Nothing is stored.
