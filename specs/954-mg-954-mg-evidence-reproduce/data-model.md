# Data model: `mg_evidence reproduce` (MG-954)

## Reproduce report (midigenesis.r6.reproduce.v1), evidence.py's form

schema; build_check {ok, reason}; classes {timing_keys, timing_stages, timing_entries, volatile_keys, volatile_strings,
exact}; outcome (reproduced | differs | wrong_build); run (output folder name); pipeline (run-all outcome);
compared {entries, files, values}; first_difference; differences [Difference]; timing [Difference];
volatile_ignored (int); not_committed [rendered file]. A wrong_build report has only schema, build_check, classes,
outcome and first_difference null.

## Difference

where (`E-NN/result.json`, `E-NN/manifest.json`, `claim-table.md`, `tables/<file>`), path (dotted with `[i]` or
`[<step>]` tags, `<path>.length`, or `line N`), committed, rebuilt, class (exact | timing).

## Track document (midigenesis.r7.reproduce_track.v1)

| field | rule |
|---|---|
| track | A, B or C |
| rules | {path: docs/lab/paper/v2/reproduction-rules.md, sha256} |
| report_sha256 | sha256 of reproduce-report.json |
| entries | [{id (Exx or `rendered`), label, causes, notes, mismatches}] |
| label | reproduced \| reproduced_within_tolerance \| failed \| not_reproduced |
| mismatch | {where, path, artifact (notes \| smf \| raw \| result_category \| result_number \| manifest_input), value_class, tolerance, delta, cause, note} |
| cause | float_order \| library_unspecified \| toolchain_version \| input_drift \| unexplained |
| counts | per label |

Label rule (reproduction-rules.md section 3): any unexplained: failed; else any library_unspecified: not_reproduced
(note names the call); input_drift: failed with "invalid run: re-run once on the frozen inputs"; only float_order within
10x tolerance: reproduced_within_tolerance; none: reproduced. Track A and C: tolerance 0 for every class; SMF bytes
compared. Track B: section 2 tolerances; SMF reported only; audio out of scope.
