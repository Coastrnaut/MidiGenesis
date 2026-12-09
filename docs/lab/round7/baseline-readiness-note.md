# Baseline-readiness note for the exploratory runs (research, replaces certificate B)

Owner rulings, relayed by the PM (Wed 2026-12-09, 12:05 and 12:19 EST):
- the first freeze and the paid runs before Dec 13 are an exploratory study for an internal paper;
- tonight the "Lighter check" applies: the candidate gate and three green CIs, then this note, then the PM's GO and the
  freeze;
- the holdout stays sealed, and the MG-776 holdout entries are skipped.

This note checks research's run minimums 1-4 and 7 on the candidate. No result of these runs is confirmatory.

Candidate SHA: `<sha>`. Written `<date time> EST`.

| # | Minimum | Evidence on the candidate | Verdict |
|---|---|---|---|
| 1 | One recorded build: the candidate built once, in a dedicated detached execution worktree; mg_evidence and the poller recorded by sha256; registered mode uses only `<bin-root>/release/mg_evidence` (F1-F4); a fix mid-window is a new recorded build, and its runs are labelled | | |
| 2 | Per-run checks: freeze-env (evidence.r6_freeze_env, 41 checks; item 9 compares the pinned fields and refuses on any difference); the clean check before and after each run (`--untracked-files=all --ignored`, show-toplevel equal to the root, TEMP outside any repository, no `__pycache__`), with the GIT_TRACE guards | | |
| 3 | Call provenance (FZ-06): model id, provider, settings, program and config per recorded call; E01 checked call by call; `reproduce` excludes run_environment but lists the differences | | |
| 4 | Analyses fixed before looking: registration and analysis files unchanged from the approved baseline (frozen.json recomputation, the 42 entries); deviation logs append-only, rows 26-31 as approved; runner_version r6-runner/1.0.0 | | |
| 7 | Holdout sealed: the MG-776 holdout entries are excluded from the run list; no test, fixture or log on the candidate touches out/r6-holdout (git grep only) | | |

## Also checked (informational, not gating)

- The candidate gate manifest (counts, known-flaky) and the three CIs on this SHA.
- The E06/E29 runner_slim serial comparison result.
- The MG-976..982 repack: old per-blob files equal the archive contents by (path, sha256).
- The no-peek audit of the candidate delta; recorded captures hold no real outcome of a registered unit.
- E15 D7 recheck; E04 first-attempt time; E32 fixtures (14 checks); E49 dry-run seeds of 10000000 or more.

## Verdict

`<READY / READY WITH NOTES / NOT READY: item>`. The remaining run rules (minimums 5, 6, 8 and 9: the attempt ledger,
hashed outputs pushed to MidiGenesis-out, prompts recorded, existing caps) apply during the window and are checked at
closeout.
