# Research: MG-236 Arpeggio extensions

Concepts only; no arpeggiator preset, pattern table, piece or recording is reproduced.

## Sources (register `docs/research/source-register.md`, feature map row MG-236: S021, S058)

- **S021** Toussaint (2005) (abstract). Used for: representing rhythms as onset sets on a step grid; the rhythmic
  mask is an onset set of 8 steps (not necessarily Euclidean). Limitation: evenness is not stylistic fit; no claim.
- **S058** Cohn (1992) (bibliographic record; content second-hand). Used for: the generic idea of a pattern combined
  with rotated copies of itself (beat-class rotation); the phase shift rotates a chord-rank permutation by the bar
  index. Limitation recorded in the register: specific repertoire, must not reproduce those patterns - none are.
- **docs/benchmarks/round1-audit.md** (project evidence): 40 near-duplicate arpeggio pairs under order-insensitive
  profiles (cosine >= 0.98). Used for: the threshold and the requirement to show distinctness with order-aware
  measures rather than hashes.
- General arpeggiation concepts (no specific text relied on): pendulum (up-down) motion, inversions, rhythmic gating,
  voice/register exchange, mixing chord sets, phasing.

## Decisions

1. **Order-aware descriptor** (Decision): signed interval classes (11 bins), direction-run lengths (8), inter-onset
   steps (5), notes per onset (3), each block normalised; cosine threshold 0.98 as in the audit. Rationale: the audit's
   profiles were order-insensitive; these capture order and rhythm. Alternative: n-gram of ladder ranks - rejected
   because existing `arp_*` use a different ladder, making ranks incomparable across strategies.
2. **Exact per-strategy properties** that fail for every `arp_*` strategy (matrix test) - the primary evidence.
3. **Skipped endpoints** interpreted as alternately turning one position short (documented in the spec).
4. **Ladder** of two octaves from the register's low edge; register span >= 24.

## Provenance and licence

Original implementation, MIT; no code, data or notation consulted or copied.
