# Orchestration equivalence record (Round 7 OA: MG-950, MG-951, MG-952)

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

## Declared differences (5.3), all three

runner-run.json `command`; runner.log stderr text; a run.py timeout (3600 s) in the prereg form exits 5 instead of a traceback; a missing
required key (studio `ok`, result `outcome`, manifest `songs`) stops with exit 5 instead of a silent default; a
non-finite result number exits 5; an unstartable runner is status failed instead of a traceback.
