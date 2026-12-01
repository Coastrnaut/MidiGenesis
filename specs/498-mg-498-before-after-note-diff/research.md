# Research: MG-498 Before/after note diff

- Decision: a note that keeps its stable ID but changes start or track is one "changed" entry naming the fields, not a
  removal plus an addition. Rationale: S881 (git-diff `--color-moved`) shows moved content differently from added and
  removed content so a reviewer sees relocation rather than rewriting. Alternative: positional diff (rejected: every
  timing change would read as delete + insert).
- Decision: build on the MG-427 proposal diff instead of a second matcher. Rationale: the list and the overlay then use
  the same entries and order. Alternative: reuse the MG-383 version diff (rejected for this view: it compares whole
  envelopes and orders by ID, not by time as the overlay does).
- Decision: symbol plus word label plus pattern for every change (WCAG 2.2 use of colour, S427, already
  registered and reused). Alternative: colour only (rejected).
