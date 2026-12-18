# Phase 0 Research: MG-3707

## R1. Composite from scored tables

- **Decision**: the gate reads metric values per (file, op, seed) from MG-3703's table, joins the MG-3706 variant list
  by variant sha256, and applies the profile's term formula (MG-3706 FR-012/013) with unknown → 0.
- **Rationale**: one MIDI analysis pass (MG-3703) serves the screen and the gate; the gate stays fast and deterministic.
- **Alternatives**: re-analysing MIDI inside the gate (slow; duplicates MG-3703).

## R2. Noise floor and comparisons

- **Decision**: floor(set, seed) = max(1e-6, max over C0 rows |composite(C0) - composite(original)|). Raise:
  d > floor. Velocity rule: |d| > floor fails. C6: |d| <= floor counts as within. Boundary tests at exactly the floor and
  floor + 1e-9.
- **Rationale**: section 9 wording; strict ">" so an exact floor is within.

## R3. AUC, C and CIs

- **Decision**: AUC = Mann-Whitney U / (n1 n0) with ties counted 0.5; C (Harrell) over the three ordered levels with
  ties in score counted 0.5 and pairs with equal labels skipped. Folds: stratified by level, assignment by sorted
  sha256("3707|fold|<repeat>|<item>") within each level, dealt round-robin. Outer 5 x inner 5, 20 repeats. Bootstrap CI:
  2,000 resamples of items, percentile 95%, draws from the MG-3706 counter generator seeded "3707|boot".
- **Rationale**: exact, simple, reproducible by hand on small examples (SC-003).
- **Alternatives**: library ML packages (none in the project; Python barred).

## R4. Baselines

- **Decision**: chance = 0.5 constant; CHART v1 = funk v1 composite of the same MIDI (from the scored table, profile
  `funk`); note count, length (seconds), tempo (first tempo, BPM), lane count (tracks with notes) from the scored table's
  descriptive columns, each used with the sign that gives the higher training-fold AUC (decided inside the fold, so no
  outer leak); best metric = the screen survivor with the highest inner-CV AUC, sign chosen in fold.
- **Rationale**: research.md 4.2; choosing signs in fold avoids handing baselines a hindsight advantage or penalty.

## R5. Guarded call sites

- **Decision**: guard every path that uses a weight profile to raise, rank, select or accept: evolution `campaign` and
  `staged_campaign` job validation; MCP `evolve_search`, `evolve_refine`, `evolve_rank`, `evolve_mutate` when given
  weights; `suggest` (score bounds); `studio chart headroom` (room to raise); factory commands that rank or accept by a
  profile. Implementation starts by listing all `weightProfileFor` callers and classifying each as "analysis" (allowed)
  or "target" (guarded); the list is committed in the tasks' evidence.
- **Rationale**: the amendment names the optimiser and the factory; MCP and headroom are the same intent.

## R6. Gate record states and pinning

- **Decision**: records are pinned resources; the guard looks up `analysis.gate.range-<genre>-v1`, compares its
  `profile_sha256` with the profile resource's sha256 and requires `verdict == "pass"`. Tests inject records through a
  test-only registry function taking record text (no file lookup), so no planted record ships in the product.
- **Rationale**: a record cannot be faked by a file next to the binary; changing the profile invalidates it.

## R7. Coverage inputs

- **Decision**: MG-3705's statistics give P5/P25/P75/P95 per rotation; the per-file values come from MG-3704's tables in
  MidiGenesis-tmp with each file's fold. The coverage command writes counts and shares only.
- **Rationale**: research-lakh.md 5; no per-file row leaves MidiGenesis-tmp.

## R8. Picks format

- **Decision**: Music's pick record (research.md 6) as TSV: item, pick (keep|maybe|pass|A|B|none), confidence, reason
  tags; the key maps item → MIDI sha256 and title. Sealing: `--picks-sha256` must equal the file's sha256.
- **Rationale**: matches the record research specified; the gate reads tags only for the sensitivity fit.
