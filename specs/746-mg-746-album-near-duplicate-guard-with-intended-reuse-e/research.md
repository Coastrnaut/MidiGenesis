# Research: Album near-duplicate guard (MG-746, R6-102)

## R1 Resemblance and containment

- **Decision**: whole songs by resemblance, spans by containment (max of both directions), over the MG-743 exact sets.
- **Rationale**: Broder 1997 defines resemblance for "roughly the same" documents and containment for "roughly inside";
  a transplanted section is inside another song, so containment of spans finds it where whole resemblance stays low.
- **Alternatives**: whole-song resemblance only (misses section transplants); sampled sketches (a second
  implementation; exact sets are cheap at album size).

## R2 Masking intended reuse

- **Decision**: remove the notes of every whole-use bible-motif occurrence located by the MG-703 map (the voice line's
  notes inside the occurrence) before any comparison; report each masked span.
- **Rationale**: declared motif reuse is the purpose of a bible (C18-R4); masking keeps it out of the comparison
  without exempting the rest of a span that holds a motif. Fragments are not masked (they are not uses).
- **Alternatives**: discount flags overlapping a motif span (a copied section containing a motif would escape);
  whitelist motif n-grams (needs n-gram code in the guard, forbidden).

## R3 Representations and detector

- **Decision**: interval (transposition-invariant), contour (rhythm- and transposition-invariant) and onset
  (pitch-free) representations, all voices; the near-literal top-line screen (R6-008) reported as reference only.
- **Rationale**: the interval set over all voices covers transposed and re-voiced copies; contour covers re-rhythmed
  copies; the top-line screen is the reference the inner-voice case passes (C19-R2), so reporting both shows the gap.
- **Alternatives**: top voice only (misses the re-voiced copy); merging the screen into the verdict (two detectors
  would vote; the clarification keeps R6-008 as reference).

## R4 Thresholds

- **Decision**: provisional per-representation whole and span thresholds fixed in code, version `mg-746/1`, status
  `provisional`, set as the lowest 0.05-grid value strictly above the maximum on all unplanted frozen-song pairs
  (main-01..main-04) and not above the planted copies; frozen later from the E32 calibration split.
- **Rationale**: a reporting default that is honest about its origin; E32 owns calibration.
- **Alternatives**: caller thresholds now (out of scope, invites tuning per album).
- **Measured** (filled at implementation): see the contract's threshold table.

## R5 Minimum span set

- **Decision**: a span comparison is known only when both sets hold at least 8 distinct elements.
- **Rationale**: containment of a near-empty set is 0 or 1 by accident.

## R6 Fixtures

- **Decision**: copies built in the core test from one frozen R6-004 song into another on new tracks at known bars.
- **Rationale**: exact expected pair and span; R6-018 `plantTransform` plants within one song, so its names label the
  kinds but its function is not used.
