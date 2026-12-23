# Research: MG-2010
- Decision: compare envelope content hashes. Rationale: the envelope hash covers score, plan state, constraints and locks; tokens differ by design (no ABA). Alternative: compare scores only (would miss lock changes).
- Decision: reuse the MG-1454 re-check through one helper. Rationale: one rule for person and system paths. Alternative: a second rebase path (divergence risk).
- Decision: keep the inbox build read-only. Rationale: readers (text, studio, CLI) must not write. Alternative: rebase during build (side effects on every read).
