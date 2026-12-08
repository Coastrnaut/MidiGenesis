# Research: E15 and E26 migration (MG-948)

Shared decisions D1-D9 (specs/930) and MG-947 Y1/Y7/Y8 apply. Z1-Z7 are reversible lead decisions of 2026-12-07.

## Z1. Oracle
- Decision: 99dda71f1 (main before M7), the MG-947 export `r7_oracle_wave7`.

## Z2. E15 unit plan
- Decision: `entry step --step plan` reads the recorded catalog call, lists the root's fixture songs (`*.mgl`) and
  briefs (`*.md`) sorted by lower-cased name (Windows Path order), reads them with universal newlines, takes the seed
  from steps context (else 20261203) and answers per unit {unit, canary, outdir, song copy {path, text}, brief {path,
  text}, schedule {path, text}, args} plus the missing-arm rows and the method log line. The step list writes the
  files with `write_text` (same bytes as before, the brief JSON built in Python to keep the key order) and runs them.
- Alternatives: port the discover logic into Python (rejected: analysis logic in the step list).

## Z3. E15 poll records
- Decision: the step list copies `ctx.last_poll` per unit into steps.json; the analysis reads error, endpoints,
  samples, achieved_interval_ms and bound_sweeps with the old defaults. The poller stays in the runner.

## Z4. E15 canary counts
- Decision: envelope occurrences are counted in the Python `json.dumps` form of the recorded envelope (pyDumpsLine);
  unit output files are read from the run folder (canary/out/<unit>) in sorted order.

## Z5. E15 import diagnostic
- Decision: pe_imports ported to C++ (byte reads of the PE import and delay-import tables), reading the release folder
  named in steps.json `bin_dir`; never part of the primary.

## Z6. E26 orchestration and judge
- Decision: arms, clean-room steps and control copies stay in the step list (evidence.step with the old 6 h timeout,
  cleanroom_build, checkout_state, bundle, secrets tokens); the analysis takes arm records and bundle refs
  {path, sha256} (absolute paths; a changed hash is `kept_file.hash_mismatch` and the arm counts as unbundled), the
  two control bundles, compares with `compareReport` and `openBundle`, writes census.json with `write_bytes` semantics
  (LF) and judges with the old texts. stage_times parses ISO-8601 like datetime.fromisoformat with Z.

## Z7. E26 dry run
- Decision: the analysis returns the old "arms not run" record when steps context dry_run is true; the step list makes
  no call and runs no arm.

## Z8. No-binaries branches and C22
- Decision: E15's no-binaries branch stays in C++ (declared unreachable difference, as Y8). Chore C22 (mock_script
  request command) is not on main; the migration takes main's analysis; C22 lands on top.
