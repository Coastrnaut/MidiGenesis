# Research: E32 (MG-792)

## Decision: one scale factor k over the guard's provisional thresholds
- Rationale: the guard (MG-746) has a threshold per representation and per whole-song or span comparison; the entry
  calibrates "the threshold". A single factor keeps the guard's shape, makes k = 1 the shipped guard, and gives a
  monotone recall curve, so "maximise recall subject to false-flag <= 0.05" is the smallest feasible k.
- Alternatives: per-representation thresholds (several free parameters on 12 songs, overfits); a learned combination
  (not the guard).

## Decision: route checked from the catalog, refused before any call
- Rationale: on today's main several steps are absent (planting whole-song copies of the five types, adding a planted
  composition as an album track, the album loop with a guard switch). A partial run would mislabel exclusions as
  results; a refusal names the gap (runner outcome not_run, a blocker by P6).
- Alternatives: probe each step with a trial call (calls before refusal, slower, mutates workspaces); edit MGL text in
  Python to make copies (not the R6-018 transforms; product logic outside the product).

## Decision: comparison detectors read from the guard report
- Rationale: the guard report carries the R6-008 reference screen (`reference`, threshold 0.35) for every pair; the
  fingerprint Jaccard is read from the same report when present, else that secondary is not_estimable. One library,
  no second detector code path.

## Decision: E04 folds
- Rationale: the entry and Clarification Q1 name E04's split; the fold rule is copied and the test compares it with
  E04's `folds()`.
