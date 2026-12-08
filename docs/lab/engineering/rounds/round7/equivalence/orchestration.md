# Orchestration equivalence record (Round 7 OA: MG-950, MG-951, MG-952; OB: MG-953, MG-954, MG-955)

The experiment orchestration moved from Python into `mg_evidence`; the old Python stays the oracle and is unchanged.
Each feature's full report is its `equivalence.md`; this record lists the parts, inputs and tests in one place.
Inputs are D/S and P only: planted roots with the dev binaries, planted result documents and planted journal faults.
Never registered mode on registered inputs, never the R6-004 songs, never the holdout or its backup.

## Run-all (MG-950)

`evidence.py run-all` (plan, run_all, run_entry, summarize_status, Journal, atomic writes, kill points) is
`mg_evidence run-all`. Proof: `evidence.r7_run_all` (dry-run plan of the repository registry byte for byte, the MG-786
planted root run by both tools with identical plan, summary and bundle content, the torn/damaged/unlisted journal
cases), and `governance.r6_journal_resume` plus the four `governance.r6_journal_kill_points` shards run once per tool
with equal reference content roots. Report: specs/950-mg-950-mg-evidence-run-all-journal/equivalence.md.

## Runner (MG-951)

`run_experiment.py` main, Run and Context are `mg_evidence run --entry Exx` and `mg_evidence run step <kind>`; the
analysis module stays Python (`run_experiment.py analysis-step`, ForwardingContext). Proof: `evidence.r7_run_entry`
(every byte under out/ equal on every Context route, the planted fixture entries, seven preflight and three result
faults, the prereg form). Report: specs/951-mg-951-mg-evidence-run-entry-context/equivalence.md.

## Rendering (MG-952)

render_md, the wording guard and the rest of Run.finish are the `mg_evidence run` finish. Proof:
`evidence.r7_run_rendering` (planted results through every render branch, the banned sentences, the evidence-dir copy,
row O5 over the committed result.md files). Report: specs/952-mg-952-mg-evidence-run-rendering/equivalence.md.

## Clean room (MG-953)

`evidence.py cleanroom` (compare mode, and the commit clean room: detached worktree, build or `--dev-bin`, pipeline,
bundle, compare, cleanup) is `mg_evidence cleanroom`. Proof: `evidence.r7_cleanroom` (both tools' report files byte
for byte on the O7 pairs, the development clean room on a planted git root and five planted failures) and
governance.r6_cleanroom_compare / governance.r6_cleanroom_planted_diff run once per tool. Declared: the pipeline driver
is `mg_evidence run-all` (the clean room's own build in registered mode), `mg_evidence` is a build target, the run-id
timestamp is volatile, `--root` defaults to the current folder. Report: specs/953-mg-953-mg-evidence-cleanroom/equivalence.md.

## Reproduce (MG-954, Part 1)

`evidence.py reproduce` (build check, `run-all --rerun-all`, Compare, shadow root, rendered comparison) is
`mg_evidence reproduce`. Proof: `evidence.r7_reproduce` (MG-823's planted root: both tools' reproduce-report.json and
stdout byte for byte on reproduced, timing-only, a planted value, a planted table line, wrong build, no record, a
missing build folder and no `--build-dir`; the run-of-record guard; committed hashes unchanged) and the four
governance.r6_reproduce_* cases run once per tool. Declared: the re-run is `mg_evidence run-all` (with `--python` and
`--runner` passed through), the output folder name is volatile, a run-all summary without `outcome` exits 5, an
`--out` at or under a run of record is refused (exit 2), `--root` defaults to the current folder. Report:
specs/954-mg-954-mg-evidence-reproduce/equivalence.md.

Part 2 (tracks and causes, FR-009..FR-013): `mg_evidence reproduce --track A|B|C [--causes FILE]` writes
reproduce-track.json (midigenesis.r7.reproduce_track.v1) and leaves reproduce-report.json and stdout byte-equal to the
run without `--track`; classes through MG-907's equiv_classes.h. Proof: `evidence.r7_reproduce_tracks` (six planted
track cases against reproduction-rules.md, the report unchanged by `--track` under A, B and C, refusals, one planted
failing verdict). Record: specs/954-mg-954-mg-evidence-reproduce/amendments/001.md.

## Release (MG-955)

`evidence.py release assemble|check` (captured steps, studio_program, table_list, release_rows, readme_md, the
cli-reference write it calls) is `mg_evidence release assemble|check`. Proof: `evidence.r7_release` (MG-826's planted
root: both tools' manifest, README, stdout and outputs byte for byte from the same `--run` folder, a `--dev-bin`
assembly per tool, five planted assemble failures, seven check cases, refs unchanged) and the three
governance.r6_release_* cases run once per tool. Declared: run-all is a child `mg_evidence run-all`, `--python` and
`--runner` name the interpreter and runner, citations.py is the root's copy, a crashed step is exit 3 `internal:`, the
C41 `release pins` action stays evidence.py's, the read-only `git rev-parse HEAD` is kept. Report:
specs/955-mg-955-mg-evidence-release/equivalence.md.

## Declared differences (5.3), OA

runner-run.json `command`; runner.log stderr text; a run.py timeout (3600 s) in the prereg form exits 5 instead of a traceback; a missing
required key (studio `ok`, result `outcome`, manifest `songs`) stops with exit 5 instead of a silent default; a
non-finite result number exits 5; an unstartable runner is status failed instead of a traceback.
