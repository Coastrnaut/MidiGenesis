# Research: E13, E60 and E14 migration (MG-947)

The shared M1 design D1-D9 (specs/930-mg-930-migrate-e02-to-cli/research.md) applies unchanged. The decisions below
(Y1-Y8) are the M7 specifics; each is a reversible lead decision of 2026-12-07.

## Y1. Oracle

- Decision: main 99dda71f1 (the branch base, before any M7 rewrite), exported by `mg_evidence equiv export --old-rev`
  into the build folder as the CTest fixture `r7_oracle_wave7` (whole scripts/experiments, so the old E13 finds its
  corpus.py and E26 its evidence.py beside it).
- Alternatives: per-entry exports (rejected: the old scripts import siblings).

## Y2. E13 loader through `studio corpus`

- Decision: the step list calls corpus.missing_local_sources (corpus.py stays the one reader of the source list,
  governance.r7_corpus_single_reader) and writes the absent source paths in list order into steps.json `absent`. With none absent the step list makes two declared calls,
  `studio corpus census --root ROOT` and `studio corpus read --root ROOT` (midigenesis_studio_core), recorded by MG-909;
  the analysis takes `records` and the census from them. The call log of old vs new differs by exactly these two calls
  (the harness passes them as declared extra calls). The path map gets its own row: scripts/r6/corpus/loader.py as named
  in the entry (now scripts/experiments/corpus.py) to `studio corpus census|read`.
- Rationale: the plan names `studio corpus`; MG-913 ports the loader byte for byte (census file text and records equal
  the Python loader's, its acceptance).
- Alternatives: link the corpus loader into mg_evidence (rejected: the input-file contract wants studio results as
  recorded files).

## Y3. E13 paper figures

- Decision: the step list imports `paper_figures.py` beside it (as the old script did, ImportError = none) and writes
  `figures` (or null) into steps.json; the analysis compares in sorted provider and figure order.

## Y4. E60 case set and edit plan

- Decision: `entry step --step cases` compares `<root>/scripts/experiments/e60/cases.json` (parsed) with
  `mg::analysis::lock_cases::e60Cases(SONG_IDS, PER_CLASS)` and returns the frozen cases when equal. Per case the step
  list makes `info` and `snapshot --out <tmp>/song.json --overwrite` (old argv), copies song.json to
  `<run>/inputs/<case>.song.json` and names it in steps.json with its sha256, then asks `entry step --step plan`, which
  returns `{status}` (not observed) or `{a, b, base, intervening, target}` ops; the step list writes the ops files with
  the old names and text (`json.dumps` default separators) and makes the edit calls; after a non-zero intervening exit it
  stops the case (the old control flow). The analysis recomputes every plan from the same files (the step answer is
  never trusted) and builds the rows.
- Rationale: the call plan depends on earlier replies (plan rule: the loop stays in the step list); the note choice is
  analysis logic and moves to C++.

## Y5. E60 workspace import

- Decision: `ctx.workspace_import` stays the runner's setup attempt (not a studio call, not recorded); the step list
  writes `{exit, envelope_none}` per workspace into steps.json, which the analysis reads for the crash rule.

## Y6. E14 grid and kept run manifests

- Decision: `entry step --step grid` (after the recorded `--help`) returns the adapter (or the check to write), the mock
  script text per fault (`json.dumps(indent=1, sort_keys=True) + "\n"`), and per cell the argument list (song = the first
  sorted `*.mgl` of the root's main-songs folder, cell out folder). Each run's `--out` file is copied to
  `<run>/inputs/` with its sha256 (null when absent); the analysis reads it only with a matching hash. The depth-first
  search (`run_manifest`, `find`) walks objects in key order: mg::Json objects are sorted and the product writes sorted
  JSON, so the order equals the old insertion order on real output (declared in the report; the simulated studio puts
  at most one manifest per envelope).

## Y7. Equivalence harnesses

- Decision: one harness per entry (M1/M2 layout) using tests/r6/runner/entry_sim.py: the oracle analysis and the step
  list on two SimCtx contexts with the old test's simulator (P/S), the MG-909 refusals and missing-key cases on a copied
  run, describe census and override refusals, and where the build has the studio CLI a real-binary dry run on a planted
  root compared with `mg_evidence equiv compare` and the call log. `--plant-difference` plants one difference so the
  failing-verdict guard (WILL_FAIL) proves a difference fails.

## Y8. No-binaries branches

- Decision: the old "no release binaries" branches stay in the C++ analyses (steps.json `no_binaries`), but the new step
  list always has the release folder because it runs `mg_evidence` from it; old runs without `--dev-bin` have no new
  counterpart (declared difference, as in M1-M4).
