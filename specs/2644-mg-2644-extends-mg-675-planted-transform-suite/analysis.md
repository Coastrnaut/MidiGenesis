# Analysis (speckit-analyze, 2026-12-21)

| ID | Category | Severity | Location | Summary | Result |
|----|----------|----------|----------|---------|--------|
| U1 | Underspecification | MEDIUM | spec "Words used here", data-model.md | which kind of finding belongs to which transform was not written down | added to data-model.md |
| O1 | Order | LOW | tasks.md | story 2 is built before story 1; both are P1 | kept: the rates count against the labels |

FR-001 to FR-012 and SC-001 to SC-005 each have a task (12 of 12, 5 of 5). No constitution conflict, no unmapped task, no
open question.

## Results (Windows x64, Release, 2026-12-21)

- `backlog.r8_371.ac01` to `ac04`: 4 of 4 pass. The tests of MG-675, 680, 681, 687 and 707 pass, with no stored label or fault
  file changed.
- Report: 24 songs, 2 detectors, 7 transforms, 672 cases per detector (670 planted, 2 refused). The detector of all voices finds
  668 of 670 copies (0.997, interval 0.989 to 0.999), the top-voice detector 572 of 670: it finds no copy of the kind
  `inner_voice`. The two misses are `reharmonise` copies that it reports as exact ("coincident").
- A `fragment` is found in 40 of 96 untouched songs: a short fragment is often there already. It is not an error of the detector.
- All planted copies of the stored set are alone in their part, so the voice rows top, middle and lowest have 0 cases there;
  `ac03` covers them with its own songs.

## Planted faults

| Story | Fault | Caught by |
| --- | --- | --- |
| US1, US3 | the detector of all voices reads only the top voice (the state before MG-675) | `ac01`: the report differs; `ac03`: found in voice 0 to 2 |
| US2 | a removed note that the label does not name is not reported | `ac02`, in every song |
| US4 | tempo and metre changes stay at their bars (the state of MG-707) | `ac04`: changes that did not move are reported |

`ac03` also found a fault in the new code: the rule for `varied` accepted an unchanged copy. Corrected.

Convergence (speckit-converge): 12 requirements, 5 success criteria and 4 stories checked against the code and tests; no open work.
