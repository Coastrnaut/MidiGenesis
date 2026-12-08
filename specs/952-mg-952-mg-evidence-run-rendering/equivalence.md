# Equivalence report: the `mg_evidence run` finish against run_experiment.py (MG-952)

Old code: `scripts/experiments/run_experiment.py` render_md, fmt, the wording guard call (wording_problems) and the rest
of Run.finish (result.json fields, deviations.md with Notes and the generated deviation section, manifest.json, the
`--evidence-dir` copy with runner-run.json, the outcome line). New code: `tools/evidence/run_render.cpp` (ordered
values, Python repr/str/fmt, render_md, finish), called by `tools/evidence/run.cpp` (MG-951).

## Inputs and classes

P and S only: planted result documents returned by a stand-in analysis on a planted root (`tests/r6/runner/plant.py`,
entry E90), the MG-951 planted runs, and the committed result.md files read as text. No registered input, no R6-004
song, never out/r6-holdout. Test: `evidence.r7_run_rendering` (`tests/r6/r7/run_rendering_check.py`); the MG-951 test
`evidence.r7_run_entry` covers the finish of every run it makes.

Decision (reversible, recorded in the commit): the render cases drive both runners end to end with planted result
documents instead of a separate render_oracle.py, so the oracle is run_experiment.py's own finish; one Python helper
fewer, and the comparison covers result.json, deviations.md and manifest.json too.

## Cases (both runners, every byte under out/ identical)

| Case | Render branch |
|---|---|
| support | interval with method, raw p with test and sided, MDE with unit and n, margin, the equivalence line without a TOST p (a TOST p needs a registry key, so the result check refuses it in both runners) |
| null-quoted | interval without method, quoted paper consequence (wording exemption) |
| contrary-edges | -1e-05, -0.0, 123456789.0 and 1e-05 through fmt |
| not-estimable-table | coverage rows as objects, a None cell, a float cell |
| not-estimable-list | coverage plain values (str, int, float, None, True); a CRLF inside the reason |
| census | no primary block: refused by the result check in both runners (the not_run page) |
| missing-outcome | result without outcome (the result check refuses it the same way) |
| wording | `no effect`, `no difference`, `did not change`, `same as`, `significant`, `non-significant`, `significantly`: the same `wording guard: result.md line N rule (text)` deviation lines |
| null-no-margin | null without MDE: refused (`primary.mde missing`) in both runners |
| raw-json | manifest raw_tables `{"raw.json": sha256}` from the raw table the analysis wrote |
| raw-not-representable | manifest raw_tables `{"not_representable": reason}` from RAW_TABLE_NOT_REPRESENTABLE |
| evidence-dir | the five run files and runner-run.json copied; runner-run.json identical in the planted dry run |

Row O5: `mg_evidence result wording FILE` and run_experiment.wording_problems give the same (line, rule, text) findings
in the same order over every committed result.md (git ls-files; out/ is never walked).

New-runner-only: a non-finite number in the result gives exit 5 (declared allow_nan difference; Python wrote
`Infinity` into result.json); an evidence folder that cannot be created gives exit 3 naming the path.

## Old silent defaults (condition 10)

render_md keeps every `.get` default of the old code (weight, family, moves, support_rule, reason, coverage, primary.*,
margin, equivalence.*, exclusions, paper_consequence); entry, entry_sha256, mode and outcome are always written by the
runner before rendering.

## Declared differences (5.3)

- runner-run.json `command`: `mg_evidence run --entry ...` instead of the Python command line.
- A non-finite number refuses the result (exit 5) instead of writing `Infinity`.
- An unwritable output or evidence folder exits 3 (a partial evidence-dir copy can remain) instead of a traceback.
- When several p-value problems are found in one result, the problems are listed in sorted key order (result.json is
  written with sorted keys in both runners, so this differs only for documents the runner never writes).
