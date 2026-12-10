# run_experiment.py and studio.py slimming: equivalence log (MG-963)

Status: part 1 and part 2 applied (T001-T020). Step 1a (the command forms forward to mg_evidence) is applied again on feat/mg-963-965-wrappers
after the mg_evidence run fix (chore 6209330d5); the old side of evidence.r7_run_entry is now run_experiment.py of the
`evidence.r7_oracle_runner` export (T015 fixture). Step 1b (removal of the moved names with their importers) and part 2
(studio.py) follow.

## History of step 1a

- First trial 2026-12-08 (commit 088a346bd, reverted in 3fe1dc336): `governance.r6_runner_bin_root` failed because
  `mg_evidence run` read the driving tree after creating the run folder inside a planted committed root (`not_run:
  dirty_tree` where the Python runner gave `support`), and `evidence.r7_run_entry` used the head runner as its oracle.
- Fix (chore 6209330d5): `mg_evidence run` hands the tree state it read before writing anything to the preflight, as
  run_experiment.py did; `governance.r6_runner_bin_root` BR-010 (clean committed root through `mg_evidence run`
  directly; fails on the old code, checked by a mutant build) and BR-011 (a really dirty root still `dirty_tree`).
- Re-applied: `evidence.r7_run_entry` 2/2 (fixture and check), `^governance\.r6_runner` 8/8,
  `^governance\.r6_deviation` 2/2 with forwarding.

- Old revision: 23a10f5ba8ec7addeca1dad2179ce9da08afff64 (tests/r6/runner/slim/old_rev.txt), main before MG-963; the
  old side of every comparison is `mg_evidence equiv export --old-rev` of that revision.
- Removal gate: MG-962's `Removal gate:` line (equivalence-report.md): a row for every entry, a hex path-map commit and
  a passing `governance.r7_equivalence_report` hold on main caff08b0c, so step 1b removes names (below).
- Inputs: development dry runs (`--dry-run --dev-bin`), synthetic and planted cases only; never `--bin-root` in a test,
  never registered inputs, the holdout, its backup or the sealed briefs.

## Command forms (FR-001, row O9)

| Form | Before (23a10f5ba) | After (step 1a) |
|---|---|---|
| `run_experiment.py Exx [--bin-root DIR\|--dev-bin DIR] [--dry-run] [--mock] [--use-fallback] [--seeds L] [--out DIR] [--evidence-dir DIR] [--root DIR] [--clock T]` | Python `Run.execute` | `mg_evidence run --entry Exx ... --root <repo> --python <this interpreter> --runner run_experiment.py` |
| `run_experiment.py --entry docs/lab/experiments/<name>/prereg.md [--bin DIR] [--root DIR]` | Python `entry_main` | `mg_evidence run --entry <prereg> ...` |
| `run_experiment.py deviations RUN_DIR [--write] [--root DIR]` | Python `deviation_main` | `mg_evidence deviations ...` (tools/evidence/runner_commands.cpp:188) |
| `run_experiment.py deviation-summary RUN_DIR... [--out FILE] [--root DIR]` | Python `deviation_main` | `mg_evidence deviation-summary ...` (runner_commands.cpp:214) |
| `run_experiment.py analysis-step --state FILE` | Python | unchanged (started by `mg_evidence run`) |
| `run_experiment.py -h` | argparse usage, exit 0 | the module docstring, exit 0 |

The entry id may stand anywhere among the options, as with the old argparse form; `e02` is upper-cased as before.
`--root` defaults to this file's repository, as before. The forms pass stdout, stderr and the exit code through
unchanged.

mg_evidence location: `--evidence-bin DIR`, else `MG_EVIDENCE` (a file or a folder), else the `--dev-bin` folder, the
`--bin-root/<configuration>` folders or the `--bin` folder, else the repository build trees
(build/<preset>/Release); absent: exit 3, `error: mg_evidence not found (looked in: <list>)` on stderr.

## Step 1b: names removed (T014) and kept

Removed from run_experiment.py (748 lines, commit 35e7c18d1), each listed in
tests/governance/r7/no_duplicate_checks/moved.txt with its mg_evidence home: `validate`, `is_number`, `fmt`,
`render_md`, the deviation report (`deviation_findings`, `deviation_report`, `run_inputs`, `render_section`,
`merge_section`, `render_summary`, `deviation_main`, `registry_statement`, `holds`, `utc`, the constants
`DEVIATION_CLASSES`, `DECLARED`, `PREDICATE_OPS`, `SECTION_BEGIN`, `SECTION_END`), `Refusal`, `Run`, `ctx_rel`,
`utc_now`, `entry_main` (with `ENTRY_RUN_SCHEMA`, `LOCKED`).

Kept, with the reason (lead decisions 2026-12-08, reversible):

| Kept name | Reason | Owner |
|---|---|---|
| `wording_problems` and its patterns, `check_evidence_build`, `cli_record`, `version_json` | imported by scripts/experiments/evidence.py (lines 139-141, 718-739, 2362) | MG-964 (evidence.py slim), then MG-965 |
| `Context`, `ForwardingContext`, `S`, `paired_test`, `one_sample_test`, `proportion_test`, `one_sided_of`, `shift_of`, `mde_of`, `tost_row_of`, `clean`, `write`, `TechnicalFailure`, `RecordedRefusal`, `read_listing`, `read_recorded`, `call_log_difference`, `RECORDED_INDEX` | the analysis step: every eNN/analysis.py receives a ForwardingContext (a Context subclass) and the helpers; `read_listing` and `call_log_difference` are used by 44 and 52 test sites of the per-entry equivalence tests (the recorded-step comparisons) | MG-965 (with the per-entry analysis migration; T012's argv rewrite of the Context methods is already what ForwardingContext does) |
| `poll_process`, `endpoint_rows`, `bound_rows`, the poller constants, `exe`, `qt_path_env` | the E15 endpoint poller of Context and evidence.py; C16 exemption rule | MG-965 |
| `sha256`, `sha256_lf`, `sha256_path`, `read_json`, `write_json`, `git`, `scripts_sha256`, `copy_any`, the path constants | small helpers imported by evidence.py | MG-964 |

## Importer dispositions (T015, FR-010)

| Importer | Names | Disposition |
|---|---|---|
| tests/r6/e02, e03, e17, e32, e34, e36, e39, e41, e44, e50, e52, e63 test_eNN.py | `validate`, `Run.raw_tables` | load from the oracle export through tests/r6/runner/oracle_runner.py (load path only, assertions unchanged); CTest fixture `evidence.r7_oracle_runner`, `MG_R7_ORACLE_RUNNER` applied at the end of configure |
| tests/r6/runner/test_deviation.py | `deviation_report`, `SECTION_BEGIN`, `SECTION_END` | oracle export as above; its runs of the deviations forms go to mg_evidence through the forwarding runner |
| tests/r6/stats/test_null_wording.py | `render_md` (and `wording_problems`, kept) | render_md from the oracle export |
| tests/r6/r7/run_entry_check.py, run_rendering_check.py, test_runner_context.py | the old runner as a subprocess | old side = run_experiment.py of the export |
| tests/evidence/runner/runner.cmake (governance.r7_runner_parity) | `Run.check_cluster_counts`, `validate`, the old runner | `-DORACLE` export folder; evidence.py stays the repository's |
| every other importer (Context, helpers, constants) | kept names | unchanged |

## Condition 10 (keys the wrappers read)

The forms read no key: stdout, stderr and the exit code pass through unparsed. The Context methods read the step
answers as ForwardingContext did before (unchanged code).

## Condition 5 (raises)

The removed `Refusal` raises of `Run.preflight` (freeze_mismatch, analysis_missing, rules_not_frozen, wrong_build,
fixture_mismatch, dirty_tree, method_not_validated) and the result-check `validate` problems are the `mg_evidence run`
refusal records and the exit 5 result check since MG-951/952 (row O3, tools/evidence/runner_checks.cpp); the forms now
reach only that path. `deviation_main`'s usage and I/O errors are `mg_evidence deviations|deviation-summary` exit 2 and
3 (cases deviations-missing and deviation-summary-empty of research.r7_runner_slim).

## 5.3 code-identity fields

None added by MG-963. The manifest `scripts_r6_sha256` and runner-run.json `command` were declared by MG-907 and
MG-952.

## Timings (SC-006)

Logged by `research.r7_runner_slim` (E02 dev dry run old and new; see the run log of the test). Under a full slot
load a manual E02 dev dry run through the forwarding runner took about 7 minutes on 2026-12-08.

## Part 2: studio.py (T018-T020)

Forms: every `studio.py op <verb> ...` and the alias `studio.py replay <session>/transcript.jsonl` forward to
`mg_evidence op <verb> ...` (same argv, `MG_OP_PYTHON` set, stdout, stderr and exit passed through; mg_evidence
located through `MG_EVIDENCE` or the build trees; absent: exit 3 `op.io.evidence_missing` in the operator envelope).
`studio.py client-api write|check --bin DIR` and the client region stay Python.

Removed (T019; rows in tests/governance/r7/no_duplicate_checks/moved.txt): op_plan, op_run, op_studio, op_status,
plan_steps, clock_args (MG-956); op_verify, broken, verify_v0, schema_problem, value_problem, record_rejection (MG-957);
op_replay, op_report, Normalizer, blob, same_content, replay_inputs, place_input, template_ok, provider_of,
replay_step, files_problem, script_check, replay_rejections, revalidate (MG-958); op_new_experiment, op_freeze,
experiment_dir, prereg_fields, lint_experiment, lint_file, dotted (MG-959); 33 names; studio.py goes from 2,221 to 1,465 lines.

Kept, with a reason (lead decision, reversible): Session, secret_like and the helpers the client calls in process
(run_child, keep_blob, scratch_state, note_inputs, studio_session, studio_child, studio_request, validate, check_value,
find_command, place_words, parse_options, split_op_options, verdict, version_records, fetch_catalog, qt_env, fill,
TEMPLATES, json_out, canonical, sha256). The spec listed Session and secret_like for removal, but `Client.call`
(the region FR-003 keeps unchanged) validates, starts and records every call through them; they move only when the
client itself forwards to `mg_evidence op studio` (a later change). The retained region in
tests/governance/r7/thin_wrappers_retained.txt runs from the `options` section through `# END generated studio api`.
`VERBS` is now the tuple of verb names (the skill and walkthrough line checks read it).

Importers (no test weakened):

| Importer | Old use | Now |
|---|---|---|
| tests/r6/operator/replay/replay_detects.cmake (d) | `studio.Normalizer` in process | `mg_evidence op-normalize` (new command, tools/evidence/op_tools.cpp over op_replay.cpp's Normalizer); the same four assertions |
| tests/r6/operator/client/client_parity.cmake | `studio.Normalizer` | `Normalizer` helper of client_common.cmake over `op-normalize`; same comparisons |
| tests/r6/operator/client/client_smoke.cmake, client_schema.cmake | `studio.op_verify`, `studio.op_replay` | `op('verify', ...)` and `op('replay', ...)`: `studio.py op` as a subprocess (forwarded) |
| tests/r6/operator/driver/authored_replay.cmake | `studio.lint_experiment`, `studio.op_replay` | `lint_findings` over `mg_evidence op-lint` (op_lint.h lintExperiment, as `op freeze` records it); `op('replay', ...)` |
| tests/r6/operator/skills, walkthrough checks | `parse_options`, `split_op_options`, `studio_request`, `VERBS`, option tables | unchanged (kept names) |
| tests/r6/r7/op_check.py (evidence.r7_op_plan, _transcript, _replay, _new_experiment) | the repository's studio.py as the oracle | studio.py of the `evidence.r7_oracle_runner` export (old_rev.txt), run from a launcher whose REPO line and import path are re-pointed (path lines only), so the comparison stays old against new |

T020 (op verify and replay old against new on a development session and planted copies, transcript identity): the
cases of evidence.r7_op_transcript (every session file byte-compared, verify verdicts on tampered copies: flipped
byte, reordered, dropped, appended line) and evidence.r7_op_replay (identity replay, planted divergences) now run the
pre-MG-963 studio.py of the export against `mg_evidence op`; research.r7_runner_slim adds the 14 `studio.py op`
command-form rows of tests/r6/runner/slim/cases.txt (nine verbs, unknown verb, secret-like exit 5, bad session name,
mg_evidence absent as a new-only row), comparing exit and stdout old against new. studio.py's own bytes enter no
transcript field (the header records the operator guide, skills and build identity, not studio.py), so no 5.3
declaration is added. Lead decision, reversible: T020's comparison lives in the op_check.py cases instead of a copy in
runner_slim.cmake.

Known residue: evidence.r7_transcript (tests/evidence/registry/transcript.cmake) compares `mg_evidence transcript
verify` with `studio.py op verify`, which now forwards to `mg_evidence op verify`; both are C++ (the MG-908 verifier
and the op verifier are separate code), so the check still compares two implementations but no longer the Python one.

## Part 2: condition 5 and 10 rows of the removed studio.py code (T023)

Old side: studio.py at 23a10f5ba (the `evidence.r7_oracle_runner` export). Every silent default of the 33 removed names
and the C++ line that now owns it (all class 1: the same default, kept):

| Old line | Default | Owner now |
|---|---|---|
| 489 op_studio | `opts.get("expect", []) or [ok]` | tools/evidence/op_verbs.cpp:500-501 (empty list -> kExitOk) |
| 654 op_run | `(result or {}).get("outcome")` | op_verbs.cpp:474-477 (absent or non-JSON result.json -> null outcome) |
| 727 verify_v0 | `REQUIRED.get(kind, ())` | tools/evidence/transcript.cpp:192-193 (unknown kind -> malformed, same verdict) |
| 738 schema_problem | `root.get("$defs", {}).get(kind)` | transcript.cpp:258 |
| 759 value_problem | `sch.get("minimum", v)` | transcript.cpp:158-160 (no minimum -> no check) |
| 762, 763 value_problem | `sch.get("properties", {})`, `sch.get("required", [])` | transcript.cpp:163-166 |
| 816 op_replay | `recs[0].get("build") or {}` | tools/evidence/op_replay.cpp:457 |
| 907 replay_inputs | `r.get("files") or []` | op_replay.cpp:150-151 |
| 948 replay_step | `r.get("argv") or []` | op_replay.cpp:305 (`strings()` of a non-array is empty) |
| 968 replay_step | `files_problem(a or [], b or [])` | op_replay.cpp:346 (filesProblem treats a non-array as empty) |
| 1012 script_check | `r.get("files") or []` | op_replay.cpp:259 |
| 1027 script_check | `((json_out(out) or {}).get("result") or {}).get("outcome")` | op_replay.cpp:289 |
| 1064 revalidate | `e.get("argv") or []` | op_verbs.cpp:368 |
| 1097 op_report | `(json_out(result) or {}).get("outcome")` | op_replay.cpp:584 |
| 1133 record_rejection | `opts.get("session") or ""` | op_verbs.cpp:280-281 (no name -> nothing recorded) |
| 2075 op_freeze | `.get("fixtures", [])` | tools/evidence/op_experiment.cpp:133 |
| 2114 lint_file | `n.module or ""` | tools/evidence/op_lint.cpp:362, 426 |

Condition 10 (keys read): the removed bodies read only the keys of this table and of the transcript schema
(tests/r6/operator/schema); the C++ reads the same names (no key renamed, none added).

Condition 5 (raises). Old `main` mapped `OpError(key, code, message)` to `EXIT[key]` (ok 0, internal 1, usage 2, io 3,
validation 5, refused 7) and every other exception to exit 1 `op.internal`. The C++ keeps the map in
tools/evidence/op_session.cpp:18-25 (`exitOf`) and the handler in op_verbs.cpp:594-620 (OpError -> exitOf(key) with the
same stderr line and envelope; EvidenceError, the MG-908 verifier's own refusals, -> its exit; any other exception ->
exit 1 `op.internal`). The 16 codes the removed bodies raised and where they are raised now:

| Codes | Exit | Now raised in |
|---|---|---|
| op.usage.unknown_verb, op.usage.positional, op.usage.entry, op.usage.missing_bin | 2 | op_verbs.cpp:373-396, 456-458, 578 |
| op.validation.clock | 5 | op_verbs.cpp:183 |
| op.io.input, op.io.no_experiment | 3 | op_verbs.cpp:247, op_experiment.cpp:67 |
| op.refused.no_plan | 7 | op_verbs.cpp:343 |
| op.replay.unverified, op.replay.build_mismatch, op.replay.fresh_not_empty | 7 | op_replay.cpp:440, 449, 475 |
| op.scaffold.name, op.freeze.frozen, op.freeze.field_missing, op.freeze.fixture_hash, op.freeze.cost_not_offline | 7 | op_experiment.cpp:93-139 |

The seven `ValueError` handlers of the removed code are not exits: clock_args (old 597, a bad clock -> the
op.validation.clock OpError; op_verbs.cpp:176-183), op_verify and verify_v0 (old 681, 693, 723: a line that is not JSON
-> verdict op.chain.not_json; transcript.cpp:190, 228, 240), Normalizer.__call__ (old 882: undecodable data -> no
normalized form; op_replay.cpp:107, an empty optional) and record_rejection (old 1144: any failure while recording a
rejection is ignored; op_verbs.cpp:306 catches std::exception). The rows of the exits are compared old against new by
the studio.py op rows of tests/r6/runner/slim/cases.txt and by evidence.r7_op_plan|transcript|replay|new_experiment.

## Part 2: named exemption for the client's helpers (T024)

Lead decision, reversible (2026-12-08): Session, secret_like, run_child, keep_blob, scratch_state, note_inputs,
studio_session, studio_child, studio_request, validate, check_value, find_command, place_words, parse_options,
split_op_options, verdict, version_records, fetch_catalog, qt_env, fill, TEMPLATES, json_out, canonical and sha256 stay
in studio.py as a named exemption, recorded in tests/governance/r7/thin_wrappers_retained.txt (the studio.py row, region
`------ options` through `# END generated studio api`). Reason: `Client.call`, the generated client region that FR-003
keeps unchanged, validates, starts and records every call in process through them. End condition: the client forwards
to `mg_evidence op studio` (a later feature). MG-963's spec is not edited for this; the exemption is the spec's own
edge-case route ("stays with a named exemption in tests/governance/r7/thin_wrappers_retained.txt").

## Development dry runs of E06, E17, E29 and E59 (T025)

research.r7_runner_slim gains an opt-in part 3: `-DEXTRA_ENTRIES=E06;E17;E29;E59` (or the MG_RUNNER_SLIM_EXTRA
environment variable) runs each entry's development dry run old and new on a fresh subset root and requires exit 0 both
and `equiv compare` identical. Lead decision, reversible: off on the gate (an E02 run took about 7 minutes under slot
load, so the four add about an hour); the four entries' analyses are compared old against new on every gate by their
`research.r7_equiv_eNN` tests and by evidence.r7_run_entry. None of the four reads tests/r6/eNN (their analysis.py
files name no tests/ path), so the subset root needs no entry-test files. Not run in this slot (owner rule 2026-12-08:
the batch gate is the only test run).

### Part 3 run (T027, 2026-12-08)

One run of the driver with MG_RUNNER_SLIM_EXTRA=E06;E17;E29;E59 on slot-6 (Release build of main b24c1713e plus the
chore branch), through the test token, 21:31:48-23:10:55 EST (5947 s). Not serial (the slot's own targeted ctest ran
until about 22:00 and other slots held test tokens), so the ratios are indicative only. MG-963 amendment 001.

| Run | Old | New | New/old | Result |
|---|---|---|---|---|
| E02 dev dry run | 218 s | 314 s | 1.44 | exit 0 both, identical |
| planted freeze mismatch | 0 s | 1 s | - | exit 7 both |
| planted invalid result | 0 s | 1 s | - | exit 5 both |
| E06 dev dry run | 898 s | stopped at 1500 s | >= 1.67 | new side stopped by the per-side bound after all 7593 calls; not compared |
| E17 dev dry run | 130 s | 169 s | 1.30 | exit 0 both, identical |
| E29 dev dry run | 1057 s | stopped at 1500 s | >= 1.42 | new side stopped by the per-side bound at 10925 of 13195 calls; not compared |
| E59 dev dry run | 60 s | 89 s | 1.48 | exit 0 both, identical |

E06 and E29 need a rerun with a larger per-side bound in a serial window (amendment 001; post-experiments sweep item 2).

## Serial E06/E29 run, 2026-12-09

One serial run before the candidate gate (owner 2026-12-09 "A: before the gate"): slot-6, fresh Release build of main
88f7998ee (clean tree), driver with -DEXTRA_ENTRIES=E06;E29 -DSIDE_TIMEOUT=4000, 12:06:40-13:58:15 EST. Nothing else
built or tested on the machine during the window, so the ratios are serial figures.

| Run | Old | New | New/old | Result |
|---|---|---|---|---|
| E02 dev dry run | 166 s | 240 s | 1.45 | exit 0 both, identical |
| planted freeze mismatch | 0 s | 1 s | - | exit 7 both |
| planted invalid result | 0 s | 1 s | - | exit 5 both |
| E06 dev dry run | 801 s | 1961 s | 2.45 | exit 0 both, identical |
| E29 dev dry run | 943 s | 2574 s | 2.73 | exit 0 both, identical |

Driver verdict: "r7_runner_slim: OK (23 command forms, E02 dev dry run identical, planted 7 and 5)", exit 0; the run
folders of E06 and E29 compare identical (any difference fails the driver). E06 and E29 are no longer held.

The candidate is d477a5040; no E06/E29 rerun is needed: the diff from 88f7998ee is test registration only and touches
nothing E06/E29 exercises.

The new runner is about 2.5-2.7 times slower on the two longest entries (performance, not equivalence; a Round 8 item).
