# Research: E26 (MG-825)

## R1. Which comparison
- Decision: MG-795 `compare_bundles` (content entries byte for byte, first differing offset, environment by field).
- Rationale: one validated comparison; E26 adds the three-arm verdict, census and control only.
- Alternatives: a second diff in E26 (rejected: two comparisons could disagree).

## R2. How the positive control enters
- Decision: planted token file in two copies of arm A's run folder, bundled with MG-791 (deviation D1).
- Rationale: the pipeline has no test-only stage hook, and adding one would touch the pipeline every entry depends on;
  bundling the planted copies exercises the same bundle and compare path as the arms.
- Alternatives: a `--control` flag in run-all (rejected for this feature: changes MG-786 after its gate).

## R3. Classifying mismatches
- Decision: entry from the path, stage from the file name, writer from the lineage records when present (D2).
- Rationale: the bundle path layout (`content/E-NN/<file>`) is fixed by MG-786/791.

## R4. Failed arms
- Decision: run once, record step exit codes, outcome not_estimable naming arm and step; never retried.
- Rationale: E26 stopping rule.
