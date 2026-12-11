# RR slice 04: missing and partly-done ideas

Pin f91f77541. Re-read of the second referee wave (objections, pl, rse), the argument map, the 20 argument nodes and the
paper artifact manifest. Statuses were checked against .autonomy/ledger.json, docs/lab/paper/ledger.json,
docs/lab/engineering/backlog.md and the code at the pin. Every row here repeats an earlier row: each one names it in a
dup-of note. One idea is new: R-IDEA-30414. Details are in ideas.tsv.

## Generate

- R-IDEA-30400 (partly done): a validated plan can still hit an engine precondition (bass span). Since MG-636 the
  compiler falls back to another engine with a warning, so the person hears a different engine than the one planned.
  The validator does not check the precondition.
- R-IDEA-30401 (partly done): integer parameters are still reals. Truncation now raises a warning, not a type error.
- R-IDEA-30403 (partly done): plan authors are not told which parameter levels give distinct output. MG-653 fixed the
  drum energy dead zone, but there is no general warning for values that give equal output.
- R-IDEA-30405 (partly done): the repair turn now sends the message, the hint and a lint report, but not the rejected
  plan.
- R-IDEA-30410 (partly done): the model reference promises the same MIDI for the same plan and seed, but that holds
  only on one build or platform.
- R-IDEA-30413 (partly done): structured-output and tool support that a provider does not report is assumed, not
  checked.
- R-IDEA-30415 (partly done): contour_wave and the humanise phrase arc still call std::sin, so seeded output depends on
  the runtime library.
- R-IDEA-30433 (partly done): articulation, controllers and per-note expression are patch events, not plan
  parameters. There is no MPE or MIDI 2.0.
- R-IDEA-30440 (partly done): the plan's key, tempo and metre are not checked against the brief everywhere.
- Research gaps (missing): a schema-constrained decoding arm (R-IDEA-30408), plan-sensitivity analysis
  (R-IDEA-30431), a direct-notes arm (R-IDEA-30441), a budget-matched single agent (R-IDEA-30443), the same weights run
  locally and hosted (R-IDEA-30449), and local Qwen repeatability (R-IDEA-30453).

## Edit

- R-IDEA-30414 (missing, new): decompile turns engines, themes and harmony references into literal PATCH notes. A
  decompiled LLM plan therefore cannot be edited at plan level, even when the project still holds the source plan.
- R-IDEA-30409 (missing): there is no test that editing one cell leaves the other cells' notes unchanged. That renaming
  a track or section changes its notes is not documented.
- R-IDEA-30411 (partly done): there is no dependency-based conflict check, for example a part written against
  harmony that has since changed.
- R-IDEA-30429 (partly done): no test guards that a similarity screen is never used as a revision target.

## Hear

- R-IDEA-30425 (partly done): the reference-overlap screen is not fully shipped, matches only top-line 6-grams and
  has no measured error rate.
- R-IDEA-30430 (partly done): no untypicality diagnostic sits beside the typicality guards.
- R-IDEA-30432, R-IDEA-30434 (missing): there is no per-style recurrence bound and no track-activity reference taken
  from human corpora.
- R-IDEA-30435 (partly done): onset alignment has no shuffled-pairing reference.
- R-IDEA-30426 (missing): model-written motifs have not been screened offline against public-domain tunes.

## Recover and provenance

- R-IDEA-30406 (partly done): the default trail has no failure class per attempt and no diagnostic codes for each
  turn.
- R-IDEA-30419 (partly done): local runs record no weights checksum, no runtime version and no sampling settings.
- R-IDEA-30420 (missing): no second-machine archive transfer test.
- R-IDEA-30423 (partly done), R-IDEA-30424 (missing): a song compiled from a model-written plan carries no model
  label, and there is no note-level attribution.

## Export

- R-IDEA-30422 (missing): exported MIDI and MusicXML carry no AI-involvement mark.
- R-IDEA-30428 (partly done): there is no licence statement for model-written outputs.
- R-IDEA-30436 (partly done): there is no DAW plug-in or project-format bridge.

## Reproducibility, privacy and paper record

- R-IDEA-30416 (partly done): the X8 measures do not run as a CI hash check.
- R-IDEA-30417 (missing): the artifact manifest has no generator, no X8 entry, a pending X4 command and no toolchain
  versions, and no archival deposit exists.
- R-IDEA-30421 (partly done): the manifest's "network: none" is a declaration, not backed by an egress capture.
- R-IDEA-30427 (missing): consent does not say that agreeing to send is not a statement about rights to the material.
- R-IDEA-30448 (partly done): no check yet that allowlisted hosts expose no relay or redirect endpoints.
- R-IDEA-30455 (partly done): the RP-104 and RP-105 ledger baselines are stale.
