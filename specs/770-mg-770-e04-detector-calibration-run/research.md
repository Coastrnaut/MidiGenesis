# Research: E04 detector calibration run

## R1 CLI shapes (probed on the main Release build, 2026-12-06)
- Decision: `lab plant --out` must end in `.mgproj` (lossless input of `lab detect`); the labels file
  (midigenesis.r6.planted_labels.v1) gives `occurrences[]` with `track`, `start_tick`, `end_tick`, `type`.
- `lab detect` returns `matches[]` (bar, score, source, track, type) and `report.occurrences[]` in the same order with
  ticks; `threshold` is the shipped parameter set. The motif comes from the labels (`motif.kind == "label"`), so the
  same labels run against any other song (the negatives).
- `screen --references R.json --score F` returns `outcome` hit|clear and `max_overlap`; the threshold 0.35 is marked
  uncalibrated "until experiment E04 reports".
- Rationale: the analysis uses only these documented fields. Alternatives: parsing MIDI ourselves (rejected: the
  experiment measures the shipped detectors).

## R2 Development finding: fragment matches on unrelated songs
- A probe ran the main-02 transpose labels against main-09: 9 matches, mostly `fragmented` at score 0.5 plus two at
  1.0. A negative "flags when any match is reported", so the false-positive rate at the shipped threshold may be high;
  the AUC and calibrated threshold show whether the score separates. Reported as measured, never tuned here.

## R3 Primary test with no between-song variation
- Decision: `cluster_mean_t` returns no p when every per-song recall is equal; when all equal a value above 0.8 the
  analysis uses the limit p = 0 (t tends to infinity) and names it in the result; when equal at or below 0.8, p = 1.
- Alternatives: not_estimable (rejected: a perfect detector would never be supported).

## R4 Related pairs
- Decision: RELATED_BY_CONSTRUCTION = {main-02, main-03}, {main-13, main-15}, copied from docs/lab/paper/v2/deviation-log.md
  at research/paper 2f4ad7b85 (the run does not read research files). Only source (a) can pair them.

## R5 MG-286 negatives
- Decision: `corpus.missing_local_sources(root)` non-empty -> source (c) `not_estimable` with the missing paths; else
  `corpus.load(root).records` with a `plan_file`, `plan_sha256_ok` true and source id starting `mg286`, sorted by id.

## R6 MG-721
- `cluster_mean_t` is on feat/mg-721-741-stats-critique, not on main; the test injects a labelled stand-in. The runner
  refuses the contrast entry until validated_methods.json exists.

## R7 Bounded development run (slot Release build, 2026-12-06; never of record)
- 2 songs (main-02, main-13) x 2 transforms x levels 1-2: motif, development and screen recall 1.0 on the 8 cases.
- The main-02 transpose motif matched inside main-03 with both detectors (negative `a-main-02-transpose`), which is the
  research rule's related-by-construction pair: it is named and left out of the primary-view false-positive rate.
- The planted dry run needs E04's recorded frozen hash: E04 was frozen before MG-708, and a fresh freeze refuses it
  because its null branch names no equivalence margin. The repository's frozen.json already records it, so the run of
  record is not blocked; the preregistration gap is reported to the lead (research-owned text, not edited here).
