# Contract: critique iteration policies (MG-2379)

Library API in `include/midigenesis/orchestration/critique_iteration.h` (Qt-free mg_core).

- `iterationFindingKey(f)` returns `metric|track|bar|bars`.
- `decideIterationRound(in)` applies, in order: brief re-check broken, collateral `> maxCollateralNotes`
  (reason `collateral N notes outside the finding > bound B`), new finding with severity >= threshold (reason starts
  `new finding` and names the key), a finding of `*obligations` present after (reason starts `breaks prior obligation`
  and names the key), then the unchanged MG-219 load and margin rule. Patch-apply failure is decided by the loop before.
- `iterationCollateralNotes(before, after, track, bar, bars)` counts notes by id per research R3.
- `paretoNonDominated(chosen, all)` per research R4.
- `minimalCandidateRound(result)` per data model; nullopt without accepted rounds.
- JSON: round keys `collateral`, `new_findings`, `pareto_non_dominated`, `pareto_compared` and result key `obligations`
  (array of `{finding, round}`) appear only while their policy is on. With defaults the JSON equals MG-219's.
- Options outside the ranges are refused by `validateIterationOptions` with a message naming the field.
