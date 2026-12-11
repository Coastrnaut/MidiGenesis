# Contract: Q9 research input files

Folder: `docs/lab/research-review-audit/agents-1210b/q9-q11/`. LF line endings. Each file starts with a header naming
the feature (RP-197), date, sources with shas, and "outcome-blind".

## q9-rule.md (hashed)

Required sections: 1 Scope and wording; 2 Reference list R (inclusion rule, fields, provenance check, expected row
count); 3 Event representation; 4 Matching (exact, near, sliding mismatch); 5 Triviality filter; 6 9c fail rule per
track (thresholds, coverage, short tracks, drums, harmony); 7 9a; 8 9b; 9 9d tool screen and bounded domain; 10
Calibration and threshold-move log; 11 Census receipt check; 12 Fallback; 13 Departures from b98; 14 Known limits.

## q9-cases.md (hashed)

One table of cases with the fields of data-model.md; a branch coverage table (12 branches x pass/fail counts); totals.

## q9-fallback-record.md

Template with state `open`, the two branch texts verbatim, the exposure field, the refusal conditions and blank
owner/Q9R cells.
