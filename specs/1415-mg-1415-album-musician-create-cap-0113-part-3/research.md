# Research: MG-1415

## R1 Does the map already match by interval pattern?
- Decision: yes; the MG-703 map runs the MG-680 development detector per voice line, which reports a transposition in
  semitones (MG-2674 core.album_motif_map_exact_sites asserts +5 and -3 sites). This feature proves it through the
  studio command on a re-harmonised restatement and adds no matcher.

## R2 Link definition
- Decision: a pair (adjacent in an order) is linked when both songs are measured and have a whole use (type not
  fragmented). Order-dependent by construction, so the album order and a shuffle differ.
- Alternatives: the MG-1234 figure links (rejected: order-independent and about undeclared figures).

## R3 Shuffle
- Decision: RandomStream(seed).shuffle on positions 0..n-1, up to 1,000 draws, first differing order; one seed for all
  motifs so the comparison uses one shuffled order.
