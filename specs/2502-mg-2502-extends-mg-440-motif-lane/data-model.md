# Data Model: MG-2502

- **ThemeCheckEntry**: id; stored (bool); derived (bool); source (id, derived only); relation (label text, derived only); alsoMatches (ids); status ("checked" | "skipped"); occurrences; known; unknownByReason (reason text -> count, zero counts omitted); skipReason ("no tagged notes" | "motif not stored" | "an earlier theme has this id", skipped only); lineage (as stored, clipped).
- **ThemeCheck**: entries (stored in song order, then unknown ids sorted); note ("No stored motifs" when empty).
