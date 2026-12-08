# Equivalence report: `mg_evidence release assemble|check` against evidence.py release (MG-955)

Old code: `scripts/experiments/evidence.py` captured, studio_program, table_list, release_rows, readme_md,
release_assemble, release_check, release_main (MG-826) and the cli-reference write path it calls (studio_catalog,
render_cli_reference), unchanged. New code: `tools/evidence/release.cpp`. The ported steps run in-process through the
mg_evidence command table (`bundle verify`, `claims holm`, `claims table`, `tables render`, `lineage write`,
`reproduce`, `tables drift`) with stdout and stderr captured; run-all, the studio catalog and citations.py are children
with timeouts.

## Inputs and classes

Only S and P inputs (no registered input, never out/r6-holdout, its backup, the sealed briefs, the repository's
results or the committed evidence release): MG-826's planted pipeline root (E81 and E82 run on the slot binaries named
by a synthetic evidence-build record, E86 a paid not_run entry, a planted manuscript, scripts/experiments/citations.py
copied in for evidence.r7_release), its committed run folder, the slot binaries for `--dev-bin` and `--bin-root`
(planted root only, P class, MG-951 precedent; both harnesses refuse a planted root that is the repository checkout)
and planted copies of the assembled release.

## Comparisons

- evidence.r7_release (tests/r6/r7/release_check.py): assemble from the same `--run` folder into separate `--out`
  folders; release-manifest.json, README.md, stdout (after blanking `out`, the folder name) and every listed output
  byte for byte. `--dev-bin`: one pipeline per tool; outcome, entry rows, step names and exits and the run mode must
  agree (the work-folder stamp, the bundle bytes and the outputs that hash them are volatile). Five planted assemble
  failures (no summary, no bundle, two run sources, `--out` under docs/lab/paper, a missing run folder) and seven check
  cases (intact, a missing output, an altered output byte, a missing entry, an unregistered entry, a bundle hash
  mismatch, a claim status mismatch) plus a missing manifest: the same exit and document. The planted root's refs
  (`git show-ref`, read by the harness) are the same before and after. One planted changed manifest byte must be
  reported.
- governance.r6_release_complete, governance.r6_release_verify and governance.r6_release_reuse run their unchanged
  cases once per tool (`--evidence`), each on its own planted root; reuse covers `--bin-root`, the of-record copy and
  the reuse decisions.

## Condition 10: old silent defaults

| Old default | Class |
|---|---|
| `read_json(run / "summary.json")` not a dict | record: outcome run_failed (kept) |
| `summary.get("outcome")`, `summary.get("mode")` | required: exit 5 `missing_key: <key> in summary.json` (declared) |
| `entries[].id`, `.status` in summary.json | required: exit 5 naming `entries[].<key>` (declared) |
| `summary.get("counts")` | optional, null |
| `s.get("rerun_because") or s.get("reason") or ""`, `blocked_by`, the status, "not in the run" | optional, same defaults |
| `read_json(selfcheck.json) or {}`, `sc.get("outcome") or "missing"`, `checks[]` | optional, same defaults |
| `read_json(bundle-manifest.json) or {}` (`content_root`, `environment_root`) | optional, null |
| verify raising | `unreadable` with the text (kept) |
| `read_json(family-table.json) or {}`, `read_json(claim-table.json) or {}` | optional, empty lists and null round-level keys |
| results registry rows (`results.get(id, {})`) | optional per entry, `{}` |
| `read_json(results/E-26/result.json) or {}` | optional: outcome not_run, reason null |
| `read_json(EVIDENCE_BUILD) or {}`, `configurations.release` | optional, null |
| drift document without JSON | not_run with the error and exit (kept) |
| `rep.get("outcome") or "not_run"`, `first_difference` or the step error or null | optional, same defaults |
| the citation report's `result.outcome`, `ok` | optional; no JSON: not_run with the error and exit (kept) |
| `git rev-parse HEAD or ""` | optional, null |

## Condition 5: raise map

| Old | New |
|---|---|
| argparse errors (unknown action) | exit 2, the mg_evidence usage text (declared: text differs, code equal) |
| `assemble needs exactly one of --bin-root, --dev-bin, --run`, `release never writes under docs/lab/paper/` | exit 2, same text |
| `run folder <name> missing`, `<name>/release-manifest.json missing or unreadable`, `bundle <name> missing` | exit 3, same text |
| registry load failures | exit 3 / 5 with MG-908's text |
| a step's Fail | that step's record: exit and `error: <text>` with the root scrubbed |
| citations ValueError / TimeoutExpired / OSError | citations exit null, the error text (declared texts: `citations.py printed no JSON document`, `citations.py did not finish within 900 s`, the start error); citations block not_run |
| an unexpected exception inside a step (traceback) | that step's record with exit 3 and `internal: <what>`; the remaining steps run (declared) |
| OSError writing the manifest or README (traceback) | exit 3 `error: cannot write <name>` (declared) |

## Declared differences (5.3)

- run-all is a child `mg_evidence run-all` (7200 s); a child that does not finish is recorded as exit 3 `internal:`.
- `--python` names the interpreter of citations.py (else MG_EVIDENCE_PYTHON, else `python` on PATH, never recorded);
  with `--runner` it is also passed to run-all and reproduce (evidence.py's in-process steps used its own interpreter
  and the run_experiment.py beside it).
- citations.py is `<root>/scripts/experiments/citations.py` (evidence.py: the copy beside itself).
- `--root` defaults to the current folder; it is not refusal-checked (the repository holds the fixture sets), every
  other path option is (exit 7, the R6-061 refusal code).
- The C41 `release pins` action and its git `cat-file` reads stay evidence.py's (added after this spec; follow-up).
- Research R5 said the old release path runs no git command; it runs one, the read-only `git rev-parse HEAD` for
  `run.source_commit`, and the port keeps it for identity. No stage, commit, tag, push, upload or release anywhere.
- The cli-reference step is ported in this file (studio_catalog, render_cli_reference, write); research R3 named an
  MG-916 catalog page target, which does not exist (cmake/regen_generated.cmake runs evidence.py cli-reference).
- Volatile: the work-folder stamp in `run.folder` and `bundle.path` for `--bin-root` and `--dev-bin`, and in step
  errors that name it; `out` in stdout names the output folder.
