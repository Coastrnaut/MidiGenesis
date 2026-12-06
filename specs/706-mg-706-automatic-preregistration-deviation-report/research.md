# Research: Automatic preregistration-deviation report

## R1 What counts as a deviation

- Decision: a deviation is any difference between what was frozen before the run (entry text and its declaration
  file) and what the run did (manifest, attempt log, result). The classes are the ten Round 5 review classes D1-D10
  plus the six plan items X1-X6.
- Rationale: Nosek et al. 2018 (doi:10.1073/pnas.1708274114) treat transparent reporting of deviations as part of
  preregistration. Obels et al. 2020 (doi:10.1177/2515245920918872) found that reported deviations and
  reproducibility were often missing. A fixed, machine-checked class list makes disclosure automatic.
- Alternatives: free-text deviation notes only (the Round 5 state: D1-D10 surfaced only in a later review).

## R2 Where the machine-readable declarations live

- Decision: an optional `scripts/experiments/eNN/declared.json` beside the analysis, committed before the run.
- Rationale: the entry texts are frozen by hash (frozen.json). Adding fields to them would change their hashes. A
  separate file committed with the analysis falls under D6 (committed after start) by construction.
- Alternatives: new entry fields (break the freeze); declarations inside the analysis module (would need to be
  imported to read them).

## R3 Severity

- Decision: fixed per class. Minor: D2, D9, D10, X1, X6 (they change reporting precision, not the estimate's meaning).
  Major: all others.
- Rationale: a fixed table is reproducible and can be audited. Q3: no severity blocks the run.

## R4 Placement

- Decision: the checker in run_experiment.py; the call log in stats.py.
- Rationale: the runner writes deviations.md and must not import stats (governance.r6_runner_raw_p_only). CLAUDE.md
  asks for few Python files.

## R5 Analysis functions declared vs called

- Decision: stats.py logs the outermost method call. The runner appends `{"kind": "stats", "function", "method"}`
  lines after the analysis. X3 flags a method that is not in the entry's methods or fallback.
- Rationale: the plan asks for the runner's log of statistics calls. Logging outermost calls avoids counting the
  inner helpers of composite methods.

## R6 Registry statement

- Decision: every section and summary says: "Registry: internal. Entry <id> sha256 <hash> is frozen in
  scripts/experiments/frozen.json of this repository (driving commit <c>, run started <t>); no third-party registry
  was used."
- Rationale: the R6-126 scope requires that the registry's internal nature is stated (D10 in Round 5).
