# Mutation catalog (MG-277, `mg.mutations.v2`)

Qt-free API: `include/midigenesis/evolution/mutation_catalog.h`. Tests: `tests/unit/test_mutation_catalog.cpp`.

## Count

| | operators |
|---|---|
| Before MG-277 (round-1 MG-089 `Mutation` enum: phrase, rhythm, chord, octave, arrangement, instrumentation) | 6 |
| MG-277 catalog (separate, versioned; round-1 set unchanged and not counted) | **66** |
| by family | motif 19, rhythm 15, harmony 11, arrangement 7, expression 14 |

The round-1 operators, `evolve()` and every evolution / campaign fixture are unchanged.

## Contract

`applyMutation(composition, opId, {track, startBar, bars}, rng)`:

- **Region**: `bars = 0` means the whole piece (start bar must be 0); otherwise bars `[startBar, startBar + bars)`, which must lie
  inside the piece. Region membership is by note onset / chord start.
- **Editable note**: on the target track, track unlocked, note unlocked, onset in the region, onset not inside a
  locked section. **Editable chord**: unlocked, start in the region, not inside a locked section.
- **Track choice** (`track = -1`): the seed picks uniformly among tracks with notes in the region (pitched tracks
  only for pitch / program / controller operators) that have editable material. Harmony operators ignore the track.
- **Single-item operators** pick uniformly by seed among the items that satisfy their precondition.
- **Allowed pitch range**: `[min(role low, lowest editable pitch), max(role high, highest editable pitch)]` within 0..127.
- **Postcondition (generic)**: only the fields in the operator's touch mask change, and only on editable notes or chords
  (program / controller operators change only the target track's program or the controller events in the region).
  Everything else stays byte-identical, including the ids of kept notes. Added notes get fresh ids, lie in the region and
  never start in a locked section. The result passes `validateComposition` without errors.
- **Program change** is refused (`mutation.locked`) when the track has a locked note or any section is locked, because
  the program affects every note. Controller operators skip bars in locked sections.
- **Transactional**: the work is done on a copy, which is then audited and validated. On any error the input is left
  unchanged.
- **Bounds**: O(n log n) per operator on the target track; at most one added note per editable note (pedal: one per
  bar); at most 20 000 notes per track afterwards (`mutation.size_limit`).

Errors: `mutation.unknown_op`, `mutation.bad_target`, `mutation.no_material`, `mutation.locked`,
`mutation.not_applicable` (precondition not met, or the result would change nothing or move material into a locked
section), `mutation.out_of_range`, `mutation.size_limit`, and `mutation.invalid_result` (defensive, internal; never
expected).

## Operators

Exact per-operator postconditions are the `changes` / `preserves` strings of `mutationCatalog()` and the tables
in `specs/277-mg-277-mutation-catalog/spec.md` § Operator postconditions. Each operator is tested for seed
determinism, the generic invariant, an independent postcondition oracle, full-lock refusal and partial-lock
preservation.

- **motif**: transpose_diatonic, transpose_chromatic, invert, retrograde, retrograde_inversion, rotate_pitches,
  swap_adjacent, octave_note, octave_region, contour_expand, contour_compress, step_one_note,
  repeat_previous_pitch, snap_to_scale, snap_to_chord_tone, passing_tone, neighbor_embellish, fragment_repeat,
  sequence
- **rhythm**: shift_later, shift_earlier, split_note, merge_repeated, dot_note, halve_durations, legato,
  quantize_sixteenth, swing_eighths, syncopate, rest_insert, fill_gap, rotate_bar, augment, diminish
- **harmony**: substitute, tritone_substitute, relative_swap, add_seventh, reduce_to_triad, sus4,
  first_inversion, second_inversion, root_position, swap_adjacent, repeat_previous
- **arrangement**: thin_alternate, dropout, octave_double, harmonize_third, pedal_tonic, copy_bar, change_program
- **expression**: velocity_up, velocity_down, crescendo, decrescendo, accent_downbeats, ghost_offbeats,
  humanize_velocity, humanize_timing, flatten_velocity, articulation_staccato, articulation_legato,
  articulation_accent_beats, sustain_pedal, swell_cc11

## Metre and key

- **Beats** are those of the bar a note is in, counted from the start of that bar. The beat is the note value below the
  line: a quarter in x/4, a half in x/2, an eighth in 5/8. In 6/8, 9/8 and 12/8 it is the dotted quarter, so the beats of
  6/8 are eighths 1 and 4. `articulation_accent_beats`, `ghost_offbeats` and `syncopate` use these beats. `syncopate`
  moves a note by a third of a three-part beat and by half of any other beat.
- `swing_eighths` leaves bars with an eighth or a shorter note below the line alone.
- **Keys** are those at the place an operator writes to, so after a key change the new key holds. A chord that is moved or
  copied over a key change gets the Roman numeral of its new place.
- The operators that follow these rules have version 2. In x/4 songs with one key they give the same notes as version 1.
  Songs in 2/2 now vary differently, because their beat is the half note.

## The first operator set is gone

`mg.mutations.v1` can no longer be run. Since MG-1507 the set is `mg.mutations.v2`, and work that is recorded for later names
its set:

- The request that `evolve.refine_keep` returns as `replay` has `operators_version`.
- The `checkpoint.json` of a staged campaign has `operatorsVersion`.

Outputs of seeded searches name the set in `catalog_version`: `studio lab qd`, `lab critique-loop --mode a1`,
`lab critic-ablation` and `lab arm` with A1 or A3 (the last two in `manifest`), and the report of the comparative benchmark.

A request or a checkpoint with another set, or with none, is refused (`mcp.evolve.operators_version`,
`campaign.operators_version`). Start the refinement or the campaign again. Songs made so far stay valid, and
`exportFinalists` still exports the finished songs of such a campaign.

## Limitations

- Moves by a sixteenth are measured from the start of the song. They are grid moves, not accents.
- Roman numerals written by harmony operators (other than `substitute`) are informational labels derived from the
  root and quality.
- Operators are moves for search and editing. They make no claim about musical quality.

# Crossover catalog (MG-278, `mg.crossover.v1`)

Qt-free API: `include/midigenesis/evolution/crossover_catalog.h`. Tests: `tests/unit/test_crossover_catalog.cpp`.
The round-1 MG-090 `crossover` (identical forms and track order only, ids reassigned) is unchanged.

`crossoverWithProvenance(a, idA, b, idB, kind, rng, {track})` returns a child based on parent A, with
note and chord origins, provenance spans and repair notes, or a typed error.

- **Alignment**: ticks per quarter and the meter at every bar must match (`crossover.incompatible`). B is
  transposed by the shortest signed interval between the tonics (-6..+5). When the scale names differ, only the
  tonic is aligned and this is recorded. Each A track pairs with the first unused B track of the same role, in
  order. Each A section maps to the first unused B section with the same label, else to the B section with the
  same index; A bar j of the section maps to B bar (j mod B section length), so B bars tile when B's section is
  shorter. Without a mapping, A bar i maps to B bar i mod (B bars).
- **Kinds**: `section` (each eligible section from B with probability 1/2; at least one from B, and at least one
  from A when A has two or more sections); `phrase` (one phrase of a paired track, where phrases are split by rests of
  at least one quarter note); `rhythm` (in one section, B's onsets, durations and velocities, with A's pitches cycled
  in onset order); `harmonic` (one section's chords from B, with nearby non-chord tones of A's harmonic-role tracks
  snapped to chord tones); `motif` (B's first bar of the paired track placed in one A bar, transposed to A's first
  pitch there, then snapped to A's scale).
- **What is replaced**: only A's editable material (track, note and chord unlocked, onset not in a locked section).
  Bars inside locked sections are skipped. A's identities are kept, and inserted notes get fresh ids.
- **Repair**: clip at the end of the replaced unit, fold by octaves into the A track's role range, shorten or drop
  inserted notes that overlap a same-pitch onset, clamp velocities. Repaired origins are flagged. The child is
  validated before return.
- **Provenance**: one `NoteOrigin` per child note (A: same id, identical unless harmonic repair changed the pitch;
  B: source id, transposition, time shift; rhythm also has the A pitch-source id) and one `ChordOrigin` per chord.
  Metadata `lineage` = `crossover.<kind>(<idA>,<idB>)`; `crossover.spans` holds one line per span.
- **Errors**: `crossover.incompatible`, `crossover.no_material`, `crossover.locked`, `crossover.bad_options`,
  `crossover.unknown_kind`, `crossover.size_limit` (more than 200 000 notes), `crossover.invalid_result`
  (defensive).

# Diversity search (MG-279, research candidates)

Qt-free API: `include/midigenesis/evolution/diversity_search.h`. Tests: `tests/unit/test_diversity_search.cpp`.
These are opt-in research candidates. The default composition and evolution paths do not call them.

- **Novelty archive** (after Lehman & Stanley 2011): novelty is the mean Euclidean distance to the k nearest
  descriptors among the archive and the current population (the item itself excluded); with none it is infinite.
  A descriptor joins when its novelty is at least the threshold and the archive is below capacity. Novelty search
  keeps the `populationSize` most novel of population plus children; the final set is the archive.
- **Quality-diversity grid** (after Mouret & Clune 2015): per dimension, bin = floor((x - lo)/(hi - lo) * bins),
  clamped; row-major cells (at most 1 000 000). A cell's elite is replaced only by strictly greater fitness.
  Parents are chosen uniformly among elites. Coverage = filled / cells; QD score = sum of elite fitness.
- **Deterministic crowding** (after Mahfoud 1995): children pair with the more similar parents (straight when
  equal); a child replaces its parent only when strictly fitter.
- **Driver**: `runDiversitySearch<G>` for any genome (variation, fitness, descriptor). Every evaluation counts,
  including the seed and refused variations; stops on the budget, cancellation or the optional time budget.
  Deterministic per seed without a time budget. When every variation is refused (for example, everything locked),
  the search ends at the budget with the seed as the final set.
- **Compositions**: `diversitySearchCompositions` varies with MG-277 operators (locks honoured). Descriptors are
  round-1 baseline metric values from the public catalog (unknown values = 0.5). The report adds the MG-270
  fingerprint duplicate rate and the mean nearest distance of the final set.
- **Report** (`DiversityReport::toJson`): method, evaluations, rejected, generations, stop reason, final set size,
  archive size, grid cells / filled / coverage / QD score, best fitness and id, mean nearest descriptor distance,
  distinct descriptors and fingerprint figures. These are descriptor statistics, not a quality judgement.
- **Toy oracle**: a 10 x 10 integer grid where every genome owns one cell, so a complete QD search has an exactly
  known QD score. The novelty and crowding thresholds in the tests are fixed-seed oracles, not statistical
  guarantees.
- **Errors**: `diversity.bad_config`, `diversity.bad_grid`, `diversity.bad_descriptor`, `diversity.bad_fitness`,
  `diversity.unknown_metric`, `mutation.unknown_op`.

# Local refinement (MG-280)

Qt-free API: `include/midigenesis/evolution/local_refinement.h`. Tests: `tests/unit/test_local_refinement.cpp`.

`refine(start, cfg, score, objectives, constraint, cancel)` improves one region (track and bars) of a composition.
Each proposal applies one MG-277 operator, drawn uniformly by seed from `cfg.ops` (default all), to the region. So
locked material and everything outside the region are preserved by construction, and an audit checks this for
every proposal. An optional hard constraint must hold for every accepted state, and the start state must satisfy
it (`refine.constraint_violated`).

- **hill_climb**: accept only when the score rises by more than 1e-12.
- **annealing** (after Kirkpatrick, Gelatt & Vecchi 1983; Metropolis acceptance): T_k = T0 * cooling^k; a
  non-improving move is accepted when u < exp(delta / T), with one uniform draw only when T > 0. At T0 = 0 this
  is exactly hill climbing. The best state so far is returned.
- **beam**: each round expands every kept state `beamExpansions` times, merges kept and new distinct states
  (canonical JSON), and keeps the best `beamWidth` (stable on ties).
- **pareto**: objectives are all maximized; a proposal is accepted when no archived state dominates it and its
  objective vector is new. Dominated archive states are removed, the archive is capped at 64, and the current
  state moves to the accepted proposal. The best state is the one with the highest first objective.
- **Result**: best state and score or objectives, Pareto front, proposals, accepted, refused by operator,
  rejected by constraint, maximum beam size, stop reason, best trajectory per proposal and a step log.
- **Errors**: `refine.bad_config`, `refine.constraint_violated`, `refine.invalid_result` (defensive audit),
  `mutation.unknown_op`, `mutation.bad_target`.
- Refinement optimizes only the supplied objective; it makes no claim of musical improvement.

# Critic-guided evolution (MG-281)

Qt-free API: `include/midigenesis/evolution/critic_guided.h`. Tests: `tests/unit/test_critic_guided.cpp`.

- **Critique schema** `midigenesis.critique` v1: `source` (`offline`, `mock` or `model`), optional `provider` and
  `model`, and 0..64 findings. Each finding has `id` (1..64 chars, unique), `area` (melody, rhythm, harmony,
  arrangement, expression), `track` (-1 = any unlocked track), 0-based `startBar`, `bars` >= 1, `severity` in
  [0, 1], optional registered `metric` and `text` (<= 500 chars). `critiqueFromJson` is strict (unknown keys,
  wrong types and out-of-range values give `critique.invalid`); `critiqueJsonSchema()` is the same contract as a
  JSON Schema for a provider's structured output. No provider is called here: a real Claude critique arrives as
  JSON through the owner-enabled provider path.
- **Conversion** (`critiqueToOperators`): each finding becomes an MG-277 target (track, bars) plus the catalog
  operators of its family (melody -> motif, rhythm -> rhythm, harmony -> harmony, arrangement -> arrangement,
  expression -> expression; pitched-only operators dropped on drum tracks), weighted by severity. Unusable
  findings are kept as rejections: `bad_region`, `locked`, `no_operator`, `zero_severity`.
- **Offline critic** (`offlineCritique`): flagged bar and track slices of MG-272 metric localization become
  findings (severity = flag confidence), ranked by severity, at most 64.
- **Arms**: guided search draws a finding by severity and one of its operators uniformly and applies it inside
  the finding's region; the random baseline draws uniformly from the whole catalog with an automatic whole-piece
  target. Both use the same loop: one proposal = one budget unit (refused proposals count), keep a proposal only
  when the fitness rises by more than 1e-12.
- **Ablation** (`runCriticAblation`): both arms for every seed on the same start, fitness, seed and budget; per
  seed start, final, improvement, proposals, evaluations, accepted and refused; mean improvement per arm and the
  guided arm's wins/ties/losses (tie within 1e-9). `ablationToJson` writes offline results and real-provider
  results in separate sections. Only a critique with source `model` fills `real_provider`; otherwise it reads
  "not run". Mock critiques are labelled "protocol test, not a real model".
- **Reference fixture result** (8 seeds, 80 proposals, test fitness = negative excess lead leap size, critique
  pointing at the leap bars): guided mean improvement 126.1, random 120.4, guided wins 3 / ties 0 / losses 5. The
  mean favours the guided arm, but random mutation wins on most seeds: whole-piece contour operators also reach
  the leap bars. This is a synthetic fitness comparison, not a measure of musical quality, and no significance
  test is claimed. The figures are the MG-281 run log (`TestCriticGuided::guidedBeatsRandomOnReferenceFixture`
  prints them); the test itself asserts only that the guided mean is positive and above the random mean.
- **Errors**: `critique.invalid`, `critic.bad_config`, `critic.no_operators`, `critic.cancelled`.

# Staged campaigns (MG-282)

Qt-free API: `include/midigenesis/evolution/staged_campaign.h`. Tests: `tests/unit/test_staged_campaign.cpp`. The
MG-129 campaign (`campaign.h`) and its checkpoint format are unchanged; staged campaigns use their own schemas
(`midigenesis.staged-campaign`, `midigenesis.staged-checkpoint`, `midigenesis.campaign-finalists`).

- **Stages per job**: `evolve` (MG-091 evolution with the job's budget; best piece saved as `evolve.mgproj`),
  `critique` (MG-281 offline metric critic; no provider call), `refine` (MG-281 critic-guided search with the
  job's proposal budget; skipped when the budget is 0 or no finding is usable), `finalize` (score, `best.mid`,
  `result.json`). Each stage reads its inputs only from saved artifacts whose hashes are cross-checked, so an
  uninterrupted run and a resumed run take the same path.
- **Per-job budgets**: population (0 = default, 2..256), generations (0 = default, 1..1000), refinement proposals
  (0..100 000), maximum notes of the evolved piece (1..50 000 000; exceeding it fails the job with
  `job_over_budget`, the campaign continues) and an optional wall-clock limit for the evolve stage (default 0;
  any value > 0 makes results depend on machine speed).
- **Checkpoint lineage**: after every stage, `checkpoint.json` is rewritten atomically with an integrity hash and
  one new lineage entry (seq, job, stage, artifact, artifact hash, parent entry hash, entry hash). Loading
  verifies integrity (`campaign.checkpoint_corrupt`) and the chain (`campaign.lineage_broken`); resume also
  verifies the interrupted job's artifacts (`campaign.artifact_mismatch`).
- **Stop and resume**: a per-session stage limit, a cancellation flag (checked before every stage and inside
  evolution and refinement) and an `onStage` callback. A cancelled stage is discarded and reruns on resume.
  Tests show that stopping after 1 stage then resuming 3 at a time, or cancelling after stage 5, ends with the
  same lineage, stage records, MIDI hashes and `finalists.json` as an uninterrupted run.
- **Finalists**: on completion (and on demand with `exportFinalists(dir, k)`), the best completed jobs by final
  composite score (then job id) are copied to `finalists/<rank>-<id>.mid` with a manifest naming rank, job,
  score, MIDI hash and the lineage entry. Scores are composite metric scores, not a measure of musical quality.
- **Errors**: `campaign.config_invalid`, `campaign.config_mismatch`, `campaign.no_campaign`,
  `campaign.no_checkpoint`, `campaign.checkpoint_corrupt`, `campaign.lineage_broken`, `campaign.artifact_mismatch`,
  `campaign.operators_version`, `campaign.bad_config`, `campaign.no_finalists`.
