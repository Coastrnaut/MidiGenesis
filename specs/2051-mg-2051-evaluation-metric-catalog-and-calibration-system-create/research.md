# Research: MG-2051

## Pair aggregation
- Decision: song value = mean over qualifying pairs (ordered for onset alignment, A pitched, B any other part; unordered
  for range overlap, both pitched).
- Rationale: the ruling defines pairwise measures; the catalogue needs one value per song; a mean is order-free and the
  explanation reports the pair count.
- Alternatives: lead-vs-bass only (drops other parts); maximum (dominated by one tight pair).

## Chance reference
- Decision: mean share over whole-bar circular shifts k = 1..n-1 of B (ruling); bars of different length keep the
  offset clamped to the target bar.
- Alternatives: random shuffles (non-deterministic, rejected by the ruling).

## Variable-order model
- Decision: PPM, orders 0..3 blended by interpolated escape method C, order -1 uniform over 128 pitches, trained online
  on the same song (predict, then update). IC = -log2 P.
- Rationale: IDyOM's short-term model family (Pearce 2005; Pearce & Wiggins 2012), as the ruling cites; no corpus, no
  neural model.
- Alternatives: PPM with exclusion (more code, same construct); long-term model (needs a corpus, ruled out).

## Hierarchy depth blocks
- Decision: block sizes {1, 2, 4, 8, 16} bars from bar 0; Jaccard >= 0.9 of (tick offset in block, pitch) sets of
  pitched notes starting in the block; non-adjacent (i < j - 1).
- Rationale: the ruling's formula; pitched notes only, so a constant drum loop does not make every level repeat.

## Doubt status
- Decision: surprise and depth relation cells undeclared (transpose and bar shift with doubt reasons); cards "Unchecked"
  with failure mode "doubt descriptor until a relations result settles it (research ruling MG-2051 item 5)".
