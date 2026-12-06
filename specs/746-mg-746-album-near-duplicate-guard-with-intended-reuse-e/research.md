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
  `provisional`, set as the 0.05-grid value nearest the midpoint between the maximum on the unplanted frozen-song pairs
  (main-01..main-04, without the pre-existing near-copy main-02/main-03) and the planted value (span: the planted
  copies; whole: 1.0, a song twice); onset spans carry no threshold; frozen later from the E32 calibration split.
  Changed at implementation from "lowest grid value strictly above the unplanted maximum", which sat one grid step
  above the data (interval span 0.55, contour 0.15) and left no margin for other albums (reversible lead decision).
- **Rationale**: a reporting default that is honest about its origin; E32 owns calibration.
- **Alternatives**: caller thresholds now (out of scope, invites tuning per album).
- **Measured**: unplanted maxima (without main-02/main-03) whole interval 0.075581, contour 0.116279, onset
  0.324324; span interval 0.545455, contour 0.125, onset 1.0 (16 of 16 elements on BASS and KEYS: generic
  accompaniment rhythms). Planted span values 1.0 on interval and contour for every kind; re-rhythmed onset 0.789474.
  Pair main-02/main-03: whole interval 0.077348, contour 0.333333; interval and contour span 1.0 on LEAD verse spans (TUNE and VERSE_LINE share
  +3 +2 -2 -3 -2 -2). Thresholds: see the contract's table.

## R5 Minimum span set

- **Decision**: a span comparison is known only when both sets hold at least 8 distinct elements.
- **Rationale**: containment of a near-empty set is 0 or 1 by accident.

## R6 Fixtures

- **Decision**: copies built in the core test from one frozen R6-004 song into another on new tracks at known bars.
- **Rationale**: exact expected pair and span; R6-018 `plantTransform` plants within one song, so its names label the
  kinds but its function is not used.
