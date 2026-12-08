# Equivalence report: `mg_evidence reproduce` against evidence.py reproduce (MG-954, Part 1)

Old code: `scripts/experiments/evidence.py` Compare, shadow_root, reproduce and reproduce_main (MG-823), unchanged.
New code: `tools/evidence/reproduce.cpp` over MG-916's `evidenceBuildReason`, MG-911's `familyTable`, `claimTable`,
`claimTableMd` and `tablesRender`, MG-910's `volatileString`, and the `mg_evidence run-all --rerun-all` child (MG-950).

## Inputs and classes

Only P inputs (no registered input, never out/r6-holdout, its backup or the sealed briefs): MG-823's planted pipeline
root (MG-786 entries E81 and E82 with their stand-in analyses, the slot binaries copied to bin/release and named by a
synthetic evidence-build record, one clean run committed as results of record, a planted inventory and table spec, the
claim table and tables rendered from those results, all committed in the planted root's own git) and planted edits of
it. reproduce re-runs with `--bin-root`, as evidence.py does; this is allowed only on the planted root with the
synthetic record (P class, MG-951 precedent), and both harnesses refuse a planted root that resolves to the repository
checkout. Research is asked to confirm this `--bin-root` decision.

Fields: every key of the report is compared byte for byte after the output folder name (`run`) is blanked (declared
volatile); stdout is the report itself.

## Scenarios (both tools, the same planted root and arguments)

| Case | Outcome | Exit |
|---|---|---|
| reproduced (governance.r6_reproduce_rebuilds, evidence.r7_reproduce) | reproduced, compared 2 entries / 7 files | 0 |
| timing and volatile edits only (governance.r6_reproduce_timing_tolerated, evidence.r7_reproduce) | reproduced, the timing list | 0 |
| a planted committed value, a planted table line, a result never committed (governance.r6_reproduce_planted_difference, evidence.r7_reproduce) | differs, the same first difference | 5 |
| a wrong source commit (governance.r6_reproduce_wrong_build, evidence.r7_reproduce) | wrong_build, nothing re-run | 5 |
| no record, a missing build folder | evidence.py's error line | 3 |
| no `--build-dir` | usage | 2 |

The records are the CTest logs of the tests named above (one pass per tool in each governance test).

## Condition 10: keys read from other programs

| Key | Emitter | Class |
|---|---|---|
| evidence-build.json `source_commit` | the MG-769 evidence-build record (evidence.py `EVIDENCE_BUILD`, read in reproduce) | required: absent or empty exits 3 with evidence.py's text |
| evidence-build.json `configurations` | the same record | required by the build check (`record.get("configurations") or {}`: an absent value fails the check as wrong_build, same default) |
| the build CLIs' `--version --json` keys | MG-916's census (runner_checks.cpp) | as MG-916 |
| the run-all summary `outcome` | `mg_evidence run-all` (runall.cpp summary) | required: absent exits 5 `missing_key: outcome in the run-all summary` (evidence.py: `summary.get("outcome")` gave null; declared) |
| the compared result.json and manifest.json | the committed results and the re-run | optional per file: an absent file is a recorded difference (`<absent>` / `present`), as evidence.py; `read_json` returning None keeps that default |

## Condition 5: raise map

| Old | New |
|---|---|
| Fail(EXIT_IO) record missing, build folder missing, output folder not empty, run-all failed | exit 3, the same text |
| argparse's missing `--build-dir` | exit 2 |
| an exception in family_table, claim_table or tables_render (traceback) | exit 3 `error: shadow render: <what>`, the run folder kept (declared) |
| a run-all summary without `outcome` (silent null) | exit 5 naming the key (declared) |

## Declared differences (5.3)

- The re-run is `mg_evidence run-all --rerun-all` (the calling mg_evidence's own folder); `--python EXE` and
  `--runner FILE` are passed through to it (evidence.py's child used its own interpreter and the run_experiment.py
  beside it).
- `--root` defaults to the current folder (evidence.py: its own repository).
- The output folder name (`run`) is volatile.
- An `--out` that is or lies under the results of record, the evidence release or a folder holding summary.json or
  journal.jsonl is refused with exit 2 `reproduce never writes over a run of record` (evidence.py had no guard).
- A refused path (MG-907) exits 7 as in every mg_evidence command (R6-061 exit table); the contract's "refused path:
  5" row is read as that table's refusal code (reversible lead decision).
- With `--json` the envelope's result is `{"report": <report>}` (Part 2 adds `track`).
- The comparison in evidence.r7_reproduce is a byte comparison after blanking `run` rather than `mg_evidence equiv
  compare`: stricter than the comparator and needs no class declaration beyond the one volatile field (reversible
  lead decision).

## Part 2

The track layer (FR-009..FR-013, T003 and T015..T018) is not in this branch: it is the proposed split MG-954b
(spec Assumptions), left for the lead's decision in the amendment window.
