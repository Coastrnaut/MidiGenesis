# Research: Minor mode on unseen minor plans (MG-2939)

## R1 Realisation path
- Decision: expose the A2 body (`viaMgl`: planToJson, mgl::migrateJson, mgl::fromJson, mgl::compile with the seed and no
  engine fallback) as `realisePlanThroughMgl` and keep `viaMgl` calling it.
- Rationale: FR-002 wants the product path, not a test copy; behaviour and every committed cell stay identical.
- Alternative: run `studio lab arm` per plan (needs a prompt, not a plan; slower, Qt side).

## R2 Raised degrees
- Decision: for declared tonic t (natural minor), raised third = t+4, raised sixth = t+9, raised seventh = t+11 (pitch
  classes). Share = summed duration of pitched non-drum notes of that pitch class / summed duration of all pitched non-drum
  notes; "outside" counts only notes with no chord containing the pitch class at their onset.
- Rationale: the MG-1108 measure (duration-weighted histogram) restricted by the song's own chord map.

## R3 Key verdict
- Decision: `analysis::keyVerdictNotesOnly(declared key, song)`; `met`, or for `tonic_only_allowed` also `ambiguous` with
  reason `third_poor` and the declared tonic.
- Rationale: reuses MG-1054's rule and 5% third threshold unchanged.

## R4 Pool
- Decision: seeds 1..6, fitness `offlineFitness`, ranked by fitness descending then seed; each entry (seed, fitness rounded
  to 6 places, SHA-256 of the SMF bytes). Second build over 1..6 must be equal; a build over 7..12 must differ.

## Implementation notes
First run (Release): 30 songs in about 1 s. harmonic_e_minor: raised seventh 5.04% of pitched duration, 0% outside V,
verdict E minor met on all 6 seeds. borrowed_g_minor: raised sixth 5.04%, 0% outside IV, G minor met. diatonic_c_minor
(i iv v i): every raised share 0, C minor met. relative_c_minor (i VI III VII): every raised share 0, but the notes-only
reading is Eb major on all 6 seeds - the relative-major case, recorded as a limitation (rule diatonic_pitch_set) and
reported to the lead for FB-029; nothing was tuned. drone_d_minor: no third at all, verdict ambiguous / third_poor
"D undecided" on all 6 seeds (the allowed tonic-only reading). Pools: identical on rebuild, different over seeds 7..12;
the drone pool ties at fitness 1.0 and ranks by seed. Every planted run is rejected.
