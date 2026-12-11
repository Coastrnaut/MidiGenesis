# rr-s03 missing and partly done ideas

Slice 03 (RP-176 re-read summary, RP-179 and RP-180 referee waves) read at pin f91f77541, 37 of 37 files in full.
Rows below are product gaps a musician would meet; full evidence is in ideas.tsv.

## Missing

- R-IDEA-30302 (generate): Brief-to-plan fidelity check reporting adherence by the number of simultaneous constraints (constraint load), with exposed sub-translations (dup-of R-IDEA-7749). Remaining: Constraint-load reporting
- R-IDEA-30315 (edit): Per-category canonical diff counts, promoted to RP-177 OPP-18: re-import an externally edited MIDI file as a candidate against its origin revision. Remaining: DAW round trip as a candidate
- R-IDEA-30330 (other: evaluate): Cross-part metrics with a shuffled-pairing baseline (dup-of R-IDEA-7775). Remaining: Shuffled-pairing baseline
- R-IDEA-30336 (export): Datasheet-style origin record for reference and licence labels, merged into the OPP-08 authorship ledger (dup-of R-IDEA-7782). Remaining: Origin record and authorship ledger
- R-IDEA-30338 (generate): Grammar- or JSON-schema-constrained decoding for the local model path, compared with validate-after-generate (dup-of R-IDEA-7803, R-IDEA-7835, R-IDEA-30408). Remaining: Constrained decoding arm
- R-IDEA-30347 (generate): Screen model-written THEME and MOTIF sequences offline against public-domain melody corpora as a memorisation lower bound (dup-of R-IDEA-7854, R-IDEA-7785, R-IDEA-30426). Remaining: Motif memorisation screen
- R-IDEA-30349 (export): Write AI-involvement and provenance marks into exported MIDI and MusicXML and test that they survive a DAW (dup-of R-IDEA-7853, R-IDEA-7787, R-IDEA-30422). Remaining: Export marks and survival test
- R-IDEA-30360 (recover): Tamper-evident revision history (parent hash chain or signature) and W3C PROV export (dup-of R-IDEA-7850). Remaining: Hash chain and PROV export
- R-IDEA-30367 (hear): Check rendered masking and pitched-drum collisions between parts. Remaining: Collision check
- R-IDEA-30370 (generate): Plan-sensitivity analysis: distance between plans at one seed versus between seeds of one plan (dup-of R-IDEA-7784, R-IDEA-30431). Remaining: Plan-sensitivity study
- R-IDEA-30371 (generate): Set the recurrence upper bound per style from a human corpus (dup-of R-IDEA-7813, R-IDEA-30432). Remaining: Per-style bound
- R-IDEA-30373 (edit): Note- or track-level attribution of which notes the person and which a model wrote (dup-of R-IDEA-7789, R-IDEA-30424). Remaining: Note-level attribution
- R-IDEA-30377 (other: evaluate): Chance base rate for motif recurrence in unplanned output (dup-of R-IDEA-7863). Remaining: Base rate

## Partly done

- R-IDEA-30303 (generate): Measure-then-claim role results: a role abstains with a trace instead of returning an unchecked result, and critic feedback is gated on a deterministic verifier (dup-of R-IDEA-7748). Remaining: Role-result claim contract with abstain
- R-IDEA-30304 (recover): Typed, localised, preservation-aware counterexamples in plan repair turns, minimal conflict sets, and each constraint labelled hard or soft (dup-of R-IDEA-7750). Remaining: Minimal conflict sets and hard/soft labels
- R-IDEA-30305 (generate): Phrase-end marking diagnostic and an optional style-relative section-boundary cadence check (dup-of R-IDEA-7752). Remaining: Engine-side phrase-end option
- R-IDEA-30306 (generate): Named motif-development operations per occurrence in plans, and theme recurrence measured on tagged themes (dup-of R-IDEA-7753). Remaining: Per-occurrence operations
- R-IDEA-30307 (other: compare candidates): Report seed spread and sample budget with interval estimates for every engine or metric comparison, including set-versus-set comparison (dup-of R-IDEA-7754). Remaining: Set-versus-set compare
- R-IDEA-30320 (generate): Route requests carrying the person's free text to the local model first (dup-of R-IDEA-7765). Remaining: Brief minimisation (OPP-09)
- R-IDEA-30321 (generate): Fix each role's tool set before untrusted tool results are read (dup-of R-IDEA-7766). Remaining: Per-task tool narrowing
- R-IDEA-30323 (other: provider audit): Record the provider-native effort parameter and the served model per call (dup-of R-IDEA-7768). Remaining: Effort column
- R-IDEA-30331 (generate): Bounded recurrence target with a late-song predictability guard (dup-of R-IDEA-7777). Remaining: Predictability guard
- R-IDEA-30332 (generate): Bar-level re-ranking of candidates toward a declared tension curve (dup-of R-IDEA-7778). Remaining: Bar-level re-ranking
- R-IDEA-30340 (edit): The reviser must not gate on gameable or unsound metrics, and a similarity screen is never a revision target (dup-of R-IDEA-7843, R-IDEA-7821, R-IDEA-30429). Remaining: Gameable-metric exclusion and a guard test
- R-IDEA-30342 (other: provider spend control): Validate the preflight token estimate against reported usage and report how often and by how much reservations are overrun (dup-of R-IDEA-7839, R-IDEA-7841). Remaining: Overrun rate report
- R-IDEA-30346 (generate): State which parameter levels give distinct output (energy dead zone, truncated density) and warn on no-effect values (dup-of R-IDEA-7802, R-IDEA-30403). Remaining: Distinct-level table
- R-IDEA-30348 (generate): State the cultural and tuning scope and warn when a genre or style is outside it, with an announced fallback for unknown genres (dup-of R-IDEA-7855, R-IDEA-7856). Remaining: Scope tags and out-of-scope warning
- R-IDEA-30350 (other: consent): Consent states provider retention and training terms, and says consent covers sending, not rights to the material (dup-of R-IDEA-7857, R-IDEA-30427). Remaining: Rights sentence in consent
- R-IDEA-30351 (other: cost view): Report input and output tokens per accepted plan and per repair turn (dup-of R-IDEA-7859). Remaining: Per-plan token report
- R-IDEA-30352 (generate): Show the hand-set genre weight profiles to the person whose candidates they rank (dup-of R-IDEA-7860). Remaining: Profile display
- R-IDEA-30355 (edit): Make locks agent-proof: the CLI can still clear a lock with an override flag, so a script can unlock and then edit (dup-of R-IDEA-7844). Remaining: Authenticated unlock
- R-IDEA-30361 (export): Read exported MIDI and MusicXML back with named outside tools and DAWs and list the differences (dup-of R-IDEA-7851, R-IDEA-13117). Remaining: Outside-reader test
- R-IDEA-30363 (generate): Plan articulation, controllers and per-note expression (MPE, MIDI 2.0) as settable, measured parameters (dup-of R-IDEA-7810, R-IDEA-30433). Remaining: Per-note expression
- R-IDEA-30364 (generate): Arrangement automation (risers, filter sweeps) and per-section track activity checked against a reference (dup-of R-IDEA-7816, R-IDEA-30434). Remaining: Automation lanes and activity check
- R-IDEA-30365 (export): Bridge to a DAW through a plug-in or project-format export (dup-of R-IDEA-7824, R-IDEA-30436). Remaining: DAW bridge
- R-IDEA-30368 (other: evaluate): Report an untypicality or novelty diagnostic beside the typicality guards (dup-of R-IDEA-7812, R-IDEA-30430). Remaining: Untypicality diagnostic
- R-IDEA-30372 (export): Mark a song compiled from a model-written MGL plan as model-written (dup-of R-IDEA-7788, R-IDEA-30423). Remaining: Compile-revision model label
- R-IDEA-30374 (other: evaluate): Rename originality screening to reference-overlap screening and add commonness weighting, adjudicated cases and an operating point (dup-of R-IDEA-7820, R-IDEA-7786, R-IDEA-30425). Remaining: Rename and weighting
- R-IDEA-30375 (export): Per-class licence statement and an artifact deposit with a manifest (dup-of R-IDEA-7819, R-IDEA-7793, R-IDEA-30428). Remaining: Output licence statement
- R-IDEA-30378 (other: evaluate): Long-range structure measure (SI16+, SSM) on realised plans against a human reference (dup-of R-IDEA-7862). Remaining: Reference comparison
- R-IDEA-30381 (other: provider audit): Record sampling parameters, a weights checksum and the runtime version per call (dup-of R-IDEA-7796, R-IDEA-30419). Remaining: Sampling and checksum columns
- R-IDEA-30382 (other: evaluate): Theme recurrence is unknown (not measured) for MGL songs without tagged motifs and is left out of the composite. Remaining: Theme tagging in MGL compile

Status counts: implemented 30, ledgered 7, missing 13, partly done 29, rejected or superseded 7.
