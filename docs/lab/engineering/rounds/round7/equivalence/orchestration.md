# Orchestration equivalence section (Track C report, rows O1-O9; MG-960)

Section status: complete

The experiment orchestration moved from Python (scripts/experiments/evidence.py, run_experiment.py, studio.py op) into
`mg_evidence`. The Python stays unchanged as the oracle until group R (MG-963..MG-965) turns it into thin wrappers.
This section collects, per row of research's equivalence-checklist.md section 5.2, what the delivering features
compared, on which inputs, and with which result. It runs no comparison of its own: every verdict below is copied from
the delivering feature's equivalence log, plan or harness, which are named in each row. Values computed on S inputs
are never written here; only the comparator verdicts are.

Row verdicts: `pass` (every part of the row compared, every planted case gives the same verdict and record),
`pending` (a delivering part is not on main yet, named in the row), `different` (a field outside rule 5.3 differs; the
group is returned) and `deviation` (M-4 applies, with its deviation-log row). Row O10 (recorded studio inputs) was added
to section 5.2 after MG-960 was specified; it belongs to MG-909 and the entry migrations (the per-entry records beside
this file) and is not part of this section.

MG-954 Part 2 (the reproduce `--track` layer, named MG-994 in the OB merge message) and MG-959b (the reproducibility
lint) merged at c0eb92a38 (records: specs/954-mg-954-mg-evidence-reproduce/amendments/001.md and
specs/959-mg-959-mg-evidence-op-new-experiment/amendments/001.md); rows O1, O5 and O7 are written from that evidence.
Row O9 was `pending` until MG-963 and MG-964 added the wrapper proof; it is `pass` since 2026-12-08.

## Inputs and registration

- Comparisons ran only on section 5.1 inputs: `--dry-run` or `--mock` runs on D and S inputs, planted roots built in
  each test's own work folder (P), dev operator sessions recorded by the tests and planted copies of them, bundles built
  from those runs, and the registry and entries file read in full. A `--bin-root` without `--dry-run`/`--mock` appears
  only under the 2026-12-07 ruling (chore C43): a temporary root under the test's own folder, built from D or S inputs,
  every output inside it.
- Never registered mode on registered inputs, never the sealed holdout or its backup, never the sealed briefs, never the
  R6-004 songs or the recorded LLM data as outcome inputs. No estimate, interval, p or outcome category computed on S
  inputs is reported here.
- The orchestration move changes no byte of frozen.json, its pinned files (claim-table-rules.md,
  multiplicity_registry.json, the entry texts) or the deviation-log registration rows; MG-910/911 and MG-914 hash the
  registry and frozen.json before and after every case, and `freeze check` prints OK on the repository.

## Rows

### O1 freeze check|write, registry order and reuse keys
- **Features**: MG-914 (freeze check/write, pass c4cffbeea), MG-908 (registry order and reuse keys, pass 9036fa1f7), MG-959 (op freeze merged a4448821a, lint scanner MG-959b merged c0eb92a38)
- **Inputs**: the repository experiments file, frozen.json, registry and rules, read only and on a copy for write (D); tests/evidence/freeze/fixture two-entry experiments file and tests/evidence/freeze/new/*.md new entries (S); planted edits of fixture copies and 14 planted registry defects (P); op freeze synthetic experiments and the MG-959b planted lint drafts in the op_check.py work root (S, P)
- **Compared**: freeze.py --check/--write exit and stdout (CRLF read as LF), frozen.json and multiplicity_registry.json sha256 after write; evidence.py registry check/order/reuse-key exit, stdout and stderr, registry --write bytes; studio.py op freeze lock (with its lint findings) and tree bytes
- **Revisions**: old scripts/experiments at 19d282eb1 (freeze.py) and 387fe0603 (evidence.py registry), new c4cffbeea and 4b6e6d62c; op freeze old b034613a2, new a4448821a (lint c0eb92a38)
- **Fields**: identical 53 freeze case records (check 12, write 21, new entry 12, result-p 6, repository 2) plus the MG-908 registry cases and the op freeze tree with its lint findings, within tolerance 0, different 0
- **Verdict**: pass
- **Tests**: evidence.r7_freeze, governance.r7_freeze_parity, evidence.r7_registry, evidence.r7_op_new_experiment

| Planted case | Old | New | Match |
|---|---|---|---|
| changed byte in a frozen entry (MG-914 check) | exit 7, problem names the entry | exit 7, same text and order | yes |
| underpowered new entry, n 8 (MG-914 write) | refused, `power 0.152 < 0.8 at n = 8 ...` | refused, byte-identical message | yes |
| bad claim family: four variants (none, not Cxx-Rn, not among moves, on a check entry) (MG-914 write) | refused, one line each | refused, same lines | yes |
| new entry with a matching Index row (MG-914 write) | added, earlier rows unchanged (add-only) | added, same frozen.json and registry bytes | yes |

Notes: MG-908 adds the stale entry_sha256, cycle, unknown dependency and malformed-registry cases (equal exit, stdout
and stderr); MG-959's op freeze cases (empty field, paid cost class, changed fixture byte, missing fixture, second
freeze, add-only second experiment, and since MG-959b the lintdemo freezes with and without the listed fixture) are
byte-equal trees in evidence.r7_op_new_experiment. Declared (MG-914): an
unreadable experiments file exits 3 and an invalid frozen.json or registry exits 5 where freeze.py ends with a
traceback; regular-expression classes are ASCII.

### O2 run-all and its journal
- **Features**: MG-950 (run-all and journal, pass 2793e8b6e), MG-952 (runner-run.json `command`, pass 2793e8b6e)
- **Inputs**: the repository registry and experiments file for the `--dry-run` plan (D); the MG-786 planted pipeline root E81..E87 and the MG-789 three-entry root with the dev binaries (P); planted journal faults and a stand-in runner writing a result without `outcome` (S)
- **Compared**: dry-run stdout bytes; exit, stdout document, plan.json, summary.json, every content/ entry of bundle.zip and the content root on the planted root with a fixed `--clock`; resumed journal outcome, torn record, deviations, first_rerun, reused and rerun lists
- **Revisions**: old scripts/experiments/evidence.py at 23641eb68, new 30ee2d011
- **Fields**: identical 11 case records (dry-run plan, planted root, stale entry hash, three journal faults, resume and four kill-point shards), within tolerance 0, different 0 (summary `manifest_sha256` volatile in both tools: uuid v7 workspace ids)
- **Verdict**: pass
- **Tests**: evidence.r7_run_all, governance.r6_journal_resume, governance.r6_journal_kill_points shards 1-4 (each run once per tool)

| Planted case | Old | New | Match |
|---|---|---|---|
| kill after each journal stage, then `--resume` (four kill-point shards) | same final content root, no stage twice | same reference content root | yes |
| planted technical failure: E83's failing analysis, the rest still run | status failed, same record | same plan, summary and bundle content | yes |
| missing predecessor: the entry after the failing one | not_run, blocked_by the failed entry | same reason | yes |
| torn last journal record, damaged earlier record, unlisted entry file | stale_journal / `unlisted file: E-81/extra.txt` | same outcome and lists | yes |

### O3 preflight checks and result validation
- **Features**: MG-915 (preflight, result check, pass c4cffbeea), MG-951 (the runner's checks in `mg_evidence run`, pass 2793e8b6e)
- **Inputs**: tests/evidence/runner/plant/repo three-entry planted repository and the stand-in CLI in a temporary --bin-root (S); planted edits of repository copies, 16 planted results (P); runner plant.py fixture entries E90..E97 (P)
- **Compared**: preflight steps, details, refusal code and reason, mode, provenance, method gate; validate() problems in order, cluster-count reason, outcome; every byte under out/ for the runner cases
- **Revisions**: old scripts/experiments/run_experiment.py at 19d282eb1 (MG-915) and 23641eb68 (MG-951), new c4cffbeea and 30ee2d011
- **Fields**: identical 35 case records (preflight 19, result check 16) plus the MG-951 runner cases, within tolerance 0, different 0
- **Verdict**: pass
- **Tests**: evidence.r7_preflight, evidence.r7_result_check, governance.r7_runner_parity, evidence.r7_run_entry

| Planted case | Old | New | Match |
|---|---|---|---|
| freeze: changed entry byte | refused at the freeze check, exit 7 | same check, code and reason | yes |
| analysis hash: analysis module removed | refused | same | yes |
| rules: claim-table rules edited | refused | same | yes |
| build: evidence-build record removed / version mismatch | refused at the build check | same | yes |
| fixture: fixture manifest changed | refused | same | yes |
| clean tree: dirty tree | refused | same | yes |
| validated methods: unvalidated method (and unvalidated fallback) | refused, exit 7 | same | yes |
| result with an adjusted p in the raw field | invalid_result | same problems in order | yes |
| unknown registry key in the result (MG-951 unknown-key case) | invalid_result, exit 5 | same | yes |
| cluster count below the minimum | not_run, cluster_count reason | same | yes |

### O4 operator transcript verify and replay, secret-argument refusal
- **Features**: MG-908 (transcript verify library, pass 9036fa1f7), MG-956 (secret refusal, merged a4448821a), MG-957 (transcript chain and op verify, merged a4448821a), MG-958 (op replay and report, merged a4448821a)
- **Inputs**: dev sessions recorded by the tests with `--clock 2026-01-01T00:00:00Z --seed 7` against the built studio hosts and tests/fixtures/mgl/valid/reference_plan.json (D); the E93 plan and run on the runner plant.py root (P); tamper copies of those sessions (P)
- **Compared**: `op verify` and `transcript verify` result objects (at least 20 pairs); session trees byte for byte (transcript.jsonl, chain-head.txt, session.json, plan.json, catalog.json, inputs.jsonl, scratch-state.json, rejected.jsonl, blob names); replay-report.json and the transcript after replay; exit, stdout and stderr (CRLF read as LF)
- **Revisions**: old scripts/experiments/studio.py at 387fe0603 (MG-908) and b034613a2 (OC), new 4b6e6d62c and a4448821a
- **Fields**: identical on every compared session file and verdict, within tolerance 0, different 0
- **Verdict**: pass
- **Tests**: evidence.r7_transcript, evidence.r7_op_plan, evidence.r7_op_transcript, evidence.r7_op_replay

| Planted case | Old | New | Match |
|---|---|---|---|
| one flipped byte (line 2 `stdout_sha256`; MG-908 field edit) | chain_broken, step 2, same reason | same verdict, step and reason | yes |
| one reordered line (lines 2 and 3; MG-908 swap) | chain_broken at the same line | same | yes |
| one dropped line (line 3; MG-908 first, middle, last) | chain_broken at the same line | same | yes |
| one appended line (last line again; MG-908 forged append) | chain_broken at the same line | same | yes |
| secret-like argument (sk-ant, `--api-key`, long mixed-case run, bearer; with and without a session) | refused exit 5 op.validation.secret_like before any call, value not echoed | same exit, code, message and records | yes |
| tampered session given to replay (MG-958 s-tampered) | refused op.replay.unverified, nothing run | same | yes |
| rewritten output blob, non-offline provider (MG-958) | replay_mismatch field files / step refused field provider | same | yes |

### O5 reproducibility lint and the wording lint
- **Features**: MG-952 (wording guard in the run finish, pass 2793e8b6e), MG-915 (`result wording`, pass c4cffbeea), MG-959 (op new-experiment/freeze merged a4448821a; the lint scanner MG-959b merged c0eb92a38)
- **Inputs**: every committed result.md (git ls-files, out/ never walked) (D); tests/evidence/runner/md/*.md planted wording files (P); tests/r6/r7/op_check.py lintdemo drafts run.py, helper.py and seeded.py, frozen with and without the listed fixture (P, MG-959b)
- **Compared**: (line, rule, text) findings in the same order; lint findings per rule in the same order as studio.py
- **Revisions**: old run_experiment.py / evidence.py at 23641eb68 and 19d282eb1, new 30ee2d011 and c4cffbeea; lint old studio.py at b034613a2, new c0eb92a38
- **Fields**: identical on the wording findings over every committed result.md and the planted files, and on the prereg.lock.json lint findings (all five rules, files run.py, helper.py and seeded.py) of both lintdemo freezes, within tolerance 0, different 0 (declared, amendment 959/001: a draft Python cannot parse ends `op.internal` with a different message; no equivalence input holds one)
- **Required cases**: 12 (five lint rules: unseeded random, wall clock, unlisted reads, network modules, set-order output; seven banned wordings: `no effect`, `no difference`, `did not change`, `same as`, `significant`, `non-significant`, `significantly`)
- **Verdict**: pass
- **Tests**: evidence.r7_run_rendering, evidence.r7_result_check, evidence.r7_op_new_experiment (lint cases)

| Planted case | Old | New | Match |
|---|---|---|---|
| null-result sentence with `no effect` | `wording guard: result.md line N rule (text)` | same line | yes |
| null-result sentence with `no difference` | same deviation line | same | yes |
| null-result sentence with `did not change` | same deviation line | same | yes |
| null-result sentence with `same as` | same deviation line | same | yes |
| sentence with `significant` | same deviation line | same | yes |
| sentence with `non-significant` | same deviation line | same | yes |
| sentence with `significantly` | same deviation line | same | yes |
| lint: unseeded `random` in a draft module | finding `unseeded-random` in prereg.lock.json | same finding, same order | yes |
| lint: wall-clock read | finding `wall-clock` | same | yes |
| lint: read of a file not in fixtures.json (and none once it is listed) | finding `unlisted-read` (absent with the fixture listed) | same in both freezes | yes |
| lint: network module imported by helper.py | finding `subprocess-or-socket` | same | yes |
| lint: output in set order | finding `hash-order` | same | yes |

### O6 bundle write|verify and selfcheck
- **Features**: MG-910 (bundle write/verify/compare, pass b0b12c5c5), MG-908 (selfcheck preflight/postflight, pass 9036fa1f7)
- **Inputs**: tests/r6/paper/lineage/fixtures run with E-81/E-82 (S); added volatile, recorded, binary, CRLF, non-ASCII and `.tmp` files, run variants and damaged zips (P); the MG-790 planted selfcheck root and its eight defects (P); the E35 dev dry run tests/evidence/equiv/real/e35/a and the slot binaries' `--version --json` (D)
- **Compared**: exit, stdout, stderr and every written file byte for byte, bundle.zip bytes; selfcheck failed-check lists and the normalised document, E35 postflight documents byte for byte
- **Revisions**: old evidence.py at 617157141 (bundle) and 387fe0603 (selfcheck), new 2035bd370 and 4b6e6d62c
- **Fields**: identical on every bundle file, zip and selfcheck document, within tolerance 0, different 0 (selfcheck-probe.json is environment and not compared; outbound detail cut after ':' with violations capped at 1, declared)
- **Verdict**: pass
- **Tests**: evidence.r7_bundle, evidence.r7_selfcheck

| Planted case | Old | New | Match |
|---|---|---|---|
| a changed file inside a bundle (flipped byte, size, sha256) | verify fails on the same path | same path and exit | yes |
| a planted outbound connection attempt (MG-908 outbound probe) | outbound_probe fails, reported | same failed check | yes |

### O7 clean-room compare and reproduce
- **Features**: MG-953 (cleanroom, pass b59717922), MG-954 (reproduce Part 1 merged 17022c2d2; Part 2, tracks and causes, merged c0eb92a38), MG-910 (compare basis, pass b0b12c5c5)
- **Inputs**: the MG-791 synthetic fixture run folder bundled in a temporary folder (S); planted bundle pairs, a planted git root with planted commits and a planted reference (P); MG-823's planted pipeline root with a synthetic evidence-build record (P)
- **Compared**: cleanroom-report.json and .md byte for byte (run-id timestamp blanked); reproduce-report.json and stdout byte for byte (output folder name blanked); Part 2 has no evidence.py counterpart: reproduce-report.json and stdout byte-equal with and without `--track` under A, B and C, and reproduce-track.json verdicts against the frozen reproduction-rules.md
- **Revisions**: old evidence.py at 2793e8b6e, new 17022c2d2; Part 2 c0eb92a38
- **Fields**: identical on every compare and reproduce report, with and without `--track` (volatile `run` and re-run timing blanked), within tolerance 0, different 0
- **Verdict**: pass
- **Tests**: evidence.r7_cleanroom, governance.r6_cleanroom_compare, governance.r6_cleanroom_planted_diff, evidence.r7_reproduce, governance.r6_reproduce_rebuilds, governance.r6_reproduce_planted_difference, governance.r6_reproduce_timing_tolerated, governance.r6_reproduce_wrong_build (each once per tool), evidence.r7_reproduce_tracks

| Planted case | Old | New | Match |
|---|---|---|---|
| an identical pair | identical | identical | yes |
| a pair that differs in one content byte | different, same first differing offset | same | yes |
| a pair that differs only in volatile fields | identical, environment fields listed apart | same | yes |
| `reproduce` on a mock run on the same build | reproduced, 2 entries / 7 files, exit 0 | same report | yes |
| `--track A`, `B`, `C` on the clean root | report and stdout without `--track` | byte-equal; every entry reproduced, exit 0 | yes |
| float within its class tolerance | rules: B reproduced_within_tolerance (float_order), A and C failed | same verdicts | yes |
| float outside tolerance, changed category | rules: failed, unexplained (A, B, C) | same | yes |
| changed manifest input hash (Track B) | rules: failed, input_drift | same | yes |
| library_unspecified cause entry (A, B) | rules: not_reproduced, exit 5 | same | yes |

### O8 release assemble|check, lineage, claims tables and drift
- **Features**: MG-955 (release, pass b59717922), MG-910 (lineage, pass b0b12c5c5), MG-911 (claims holm/table, tables render/drift, pass b0b12c5c5)
- **Inputs**: MG-826's planted pipeline root, its committed run folder and planted copies of the assembled release (P); the lineage fixtures and edited lineage records (S, P); tests/r6/paper/claims and tests/r6/paper/tables plants with manuscript edits (S, P)
- **Compared**: release-manifest.json, README.md, stdout and every listed output byte for byte; PROV-JSON records byte for byte; claim and family tables, fragments and numbers.md byte for byte, drift stdout in full
- **Revisions**: old evidence.py at 2793e8b6e (release) and 617157141 (lineage, claims, tables), new 17022c2d2 and 2035bd370
- **Fields**: identical on every release, lineage, claims and drift output, within tolerance 0, different 0
- **Verdict**: pass
- **Tests**: evidence.r7_release, governance.r6_release_complete, governance.r6_release_verify, governance.r6_release_reuse, evidence.r7_bundle (lineage cases), evidence.r7_claims (tables and drift cases)

| Planted case | Old | New | Match |
|---|---|---|---|
| a missing output in a release (MG-955 check) | same `check` failure and exit | same document | yes |
| an altered output byte in a release (MG-955 check) | same `check` failure | same document | yes |
| a broken lineage link (MG-910: dangling endpoint and six other breaks) | lineage_broken, same item | same | yes |
| a manuscript number that differs from its fragment (MG-911 `-->0.123` to `-->0.321`) | the same drift item | same stdout | yes |

### O9 thin wrappers
- **Features**: MG-961 (skills and runbooks call mg_evidence; governance.r7_thin_wrappers report-only; governance.r7_skills_executables), MG-963 and MG-964 (the wrappers themselves, group R)
- **Inputs**: the runner plant.py root's development entry E93 for the runbook, plan and replay dry paths (P; an E01 dry run takes about 4.5 minutes, MG-961 spec drift note) and one synthetic experiment `demo` in the test's work folder (S); one planted error case per exit code per command path and a planted skill line with an unknown verb (P)
- **Compared**: per skill step the exit code, stdout and stderr (CRLF read as LF; stderr not compared on exit 1), then the out/r6-operator session trees and the docs/lab/experiments folder by sha256, old (the skill text at 20f04eb27 run with studio.py op and run_experiment.py) against new (the skill text run with mg_evidence op and mg_evidence run), at the same paths one after the other
- **Revisions**: old skill text and scripts/experiments at 20f04eb27 (captured in tests/r6/operator/skills/old_commands.txt), new this branch (feat/mg-960-961-orch-report); wrappers: MG-963 (runner-slim.md, studio.py op and run_experiment.py forward to mg_evidence) and MG-964 (evidence-slim.md) on main a8e34a033
- **Fields**: identical exit, stdout, stderr and trees on every runbook, r6-plan-experiment, r6-replay-verify and r6-new-experiment step and on all 39 exit-code cases, within tolerance 0, different 0; the skills[].sha256 of new transcript headers is declared (rule 5.3); wrapper part: research.r7_runner_slim OK (23 command forms, E02 dev dry run identical, planted 7 and 5; verbose run 2026-12-08), research.r7_evidence_slim and governance.r7_thin_wrappers (enforce, planted wrapper caught) passed in gates GF and GG (2001/2001)
- **Required cases**: 39 (the exit-code table below: one case per listed code per path)
- **Verdict**: pass (MG-961's skill paths and all 39 per-code cases match; MG-963/964 wrapper proof in, gates GF 8c7c48f00 and GG 6123ea6d4)
- **Tests**: governance.r7_skills_executables, governance.r6_operator_skills_commands, governance.r7_thin_wrappers (enforce), research.r7_runner_slim, research.r7_evidence_slim

Exit-code contract per command path (specs/961-mg-961-skills-call-executables-and-thin-wrapper-check/contracts/
skill-commands.md; `-` means no path to that code; exit 1 is the catch-all `op.internal` with no command-line path to
reach it). Every listed case gives the same exit, stdout and stderr in both tools in governance.r7_skills_executables:

| Path | 0 | 2 | 3 | 5 | 7 | Match |
|---|---|---|---|---|---|---|
| op plan | dev entry planned | missing --dev-bin | - | bad --clock | session exists | yes |
| op run | dry run done | unknown option | no such session | secret-like argument | run without a plan | yes |
| op status | status of session | unknown option | no such session | bad session name | - | yes |
| op verify | verified dev transcript | unknown option | no such session | secret-like argument | - | yes |
| op replay | replayed | unknown option | no such session | secret-like argument | non-empty --fresh folder | yes |
| op report | report | unknown option | no such session | secret-like argument | - | yes |
| op new-experiment | written | unknown option | - | secret-like argument | name exists | yes |
| op freeze | frozen | unknown option | no such experiment | secret-like argument | already frozen | yes |
| run (prereg form) | run.py exit 0 | bad entry path | - | run.py non-zero | not frozen | yes |

| Planted case | Exit | Test | Match |
|---|---|---|---|
| op plan: dev entry planned | 0 | governance.r7_skills_executables | yes |
| op plan: missing --dev-bin | 2 | governance.r7_skills_executables | yes |
| op plan: bad --clock | 5 | governance.r7_skills_executables | yes |
| op plan: session exists | 7 | governance.r7_skills_executables | yes |
| op run: dry run done | 0 | governance.r7_skills_executables | yes |
| op run: unknown option | 2 | governance.r7_skills_executables | yes |
| op run: no such session | 3 | governance.r7_skills_executables | yes |
| op run: secret-like argument | 5 | governance.r7_skills_executables | yes |
| op run: run without a plan | 7 | governance.r7_skills_executables | yes |
| op status: status of session | 0 | governance.r7_skills_executables | yes |
| op status: unknown option | 2 | governance.r7_skills_executables | yes |
| op status: no such session | 3 | governance.r7_skills_executables | yes |
| op status: bad session name | 5 | governance.r7_skills_executables | yes |
| op verify: verified dev transcript | 0 | governance.r7_skills_executables | yes |
| op verify: unknown option | 2 | governance.r7_skills_executables | yes |
| op verify: no such session | 3 | governance.r7_skills_executables | yes |
| op verify: secret-like argument | 5 | governance.r7_skills_executables | yes |
| op replay: replayed | 0 | governance.r7_skills_executables | yes |
| op replay: unknown option | 2 | governance.r7_skills_executables | yes |
| op replay: no such session | 3 | governance.r7_skills_executables | yes |
| op replay: secret-like argument | 5 | governance.r7_skills_executables | yes |
| op replay: non-empty --fresh folder | 7 | governance.r7_skills_executables | yes |
| op report: report | 0 | governance.r7_skills_executables | yes |
| op report: unknown option | 2 | governance.r7_skills_executables | yes |
| op report: no such session | 3 | governance.r7_skills_executables | yes |
| op report: secret-like argument | 5 | governance.r7_skills_executables | yes |
| op new-experiment: written | 0 | governance.r7_skills_executables | yes |
| op new-experiment: unknown option | 2 | governance.r7_skills_executables | yes |
| op new-experiment: secret-like argument | 5 | governance.r7_skills_executables | yes |
| op new-experiment: name exists | 7 | governance.r7_skills_executables | yes |
| op freeze: frozen | 0 | governance.r7_skills_executables | yes |
| op freeze: unknown option | 2 | governance.r7_skills_executables | yes |
| op freeze: no such experiment | 3 | governance.r7_skills_executables | yes |
| op freeze: secret-like argument | 5 | governance.r7_skills_executables | yes |
| op freeze: already frozen | 7 | governance.r7_skills_executables | yes |
| run (prereg form): run.py exit 0 | 0 | governance.r7_skills_executables | yes |
| run (prereg form): bad entry path | 2 | governance.r7_skills_executables | yes |
| run (prereg form): run.py non-zero | 5 | governance.r7_skills_executables | yes |
| run (prereg form): not frozen | 7 | governance.r7_skills_executables | yes |

Finding (both tools, not a difference): `op replay` of the runbook and r6-replay-verify sessions on E93 ends
`replay_mismatch`, field `files` of the runner manifest, because replaying a runner step in the same root writes its
songs under a new run id (`<run_id>-3`, the songs folder already exists). The r6-new-experiment session replays
`replayed`. The check requires old = new on these steps; the runbooks' "replay ends replayed" wording for runner
sessions is proposed as a follow-up (lead).

Condition 10 (studio and operator keys the skills read):

| Key | Class | Emitter (new) | Old default |
|---|---|---|---|
| envelope `ok`, `result` | required | tools/evidence/op_verbs.cpp (envelope writer of every verb) | studio.py indexed it (no default) |
| `error.code`, `error.message` | required on a failure envelope | tools/evidence/op_session.cpp:55, 260, 273-274; op_verbs.cpp:183, 247, 395-396, 458 | none (OpError always sets them) |
| `plan_sha256` | required after `op plan`, null in a run-only header | tools/evidence/op_verbs.cpp:258, 434; op_replay.cpp:571 | studio.py wrote null for no plan |
| chain head (`head`, report `chain_head`) | required when verified | tools/evidence/transcript.cpp:283; op_replay.cpp:516 | none |
| `first_mismatch` | optional (null when replayed) | tools/evidence/op_replay.cpp:529 | null |
| `outcome` (verify, replay, run) | required | tools/evidence/transcript.cpp:107, 202, 263, 280; op_replay.cpp:528; op_verbs.cpp:324, 448 | none |

Condition 5 (studio.py OpError sites on the skill paths, mapped to mg_evidence; EXIT = usage 2, io 3, validation 5,
refused 7, internal 1):

| studio.py site | Code | mg_evidence site | Exit |
|---|---|---|---|
| studio.py:110 | op.usage.unknown_option | op_session.cpp:55 | 2 |
| studio.py:142 | op.validation.session | op_session.cpp:260 | 5 |
| studio.py:151 | op.refused.session_exists | op_session.cpp:273 | 7 |
| studio.py:153 | op.io.no_session | op_session.cpp:274 | 3 |
| studio.py:600 | op.validation.clock | op_verbs.cpp:183 | 5 |
| studio.py:609, 611 | op.usage.entry, op.usage.missing_bin | op_verbs.cpp:395, 396 | 2 |
| studio.py:642 | op.refused.no_plan | op_verbs.cpp:458 | 7 |
| studio.py:810 | op.replay.fresh_not_empty | op_replay.cpp:444 | 7 |
| studio.py:1192, 2171 | op.validation.secret_like | op_verbs.cpp:571 | 5 |
| studio.py:2034, 2042 | op.scaffold.name | op_experiment.cpp:67, 93 | 7 |
| studio.py:2066 | op.io.no_experiment | op_experiment.cpp:118 | 3 |
| studio.py:2068 | op.freeze.frozen | op_experiment.cpp:121 | 7 |
| run_experiment.py:1662 (usage), 1666 (not_frozen), 1670 (freeze_mismatch) | stderr `error: ...` | run_prereg.cpp:52, 56, 66 (evidence.usage.entry, evidence.refused.not_frozen, evidence.refused.freeze_mismatch) | 2, 7, 7 |

Thin-wrapper target list for MG-963..MG-965 (governance.r7_thin_wrappers, report-only at this revision: 246 sites in 7
files outside the retained set): corpus.py 8, evidence.py 86, freeze.py 12, run_experiment.py 53, studio.py 34 (outside
the generated client region), validity.py 53. MODE=enforce (MG-965) passes only at 0.

## Record identity (rule 5.3)

Only these fields may differ old against new in rows O2, O6 and O8 (and the reports of O7). Each was declared in the
delivering feature's spec, plan or log before its group merged (checked with `git merge-base --is-ancestor`).

| File | Field | Feature | Declaring commit | Group merge commit | Hash effect |
|---|---|---|---|---|---|
| E-NN/manifest.json | `scripts_r6_sha256`, `driving_clean` (`equiv run` default exclusions) | MG-907 | 00094a1b8 | 4b6e6d62c | manifest sha256 in the run-all summary |
| (none) | none | MG-908 | 1e2704e8b | 4b6e6d62c | none (selfcheck-probe.json is environment, never compared) |
| environment/environment.json | `host`, `python` (and the derived `environment_root`) | MG-910 | af1b111ca | 2035bd370 | environment_root, bundle-manifest.json and bundle.zip bytes; content root unchanged |
| E-NN/runner.log, journal.jsonl | runner.log stderr text; journal `inputs_sha256` of entry stages that follow it | MG-950 | 8773e9102 | 30ee2d011 | none on the content root (both are environment files) |
| runner-run.json | `command` (`mg_evidence run --entry ...`) | MG-951, MG-952 | 221b708ce | 30ee2d011 | files_sha256 unchanged; runner-run.json bytes |
| cleanroom-report.json/.md | pipeline driver `mg_evidence run-all`; `environment_differences` in commit mode | MG-953 | 3f4ab6f77 | 17022c2d2 | report bytes only |
| reproduce-report.json | re-run is `mg_evidence run-all --rerun-all` (with `--python`, `--runner`) | MG-954 | 7af8f9592 | 17022c2d2 | none |
| release-manifest.json | run-all child `mg_evidence run-all`; citations.py from the root | MG-955 | 943f1dfdd | 17022c2d2 | release manifest bytes where the step command is recorded |
| (none) | none (wrapper_version keeps studio.py's string) | MG-956, MG-957, MG-958, MG-959 | 6a612974e | a4448821a | none |
| reproduce-track.json | none (new file, schema docs/cli/schema/evidence-reproduce-track.schema.json); MG-959b: an unparseable draft's `op.internal` message | MG-954 Part 2, MG-959b | 334f5692d | c0eb92a38 | none |

Declared for groups not yet merged (FR-014: they get a table row with their merge commit once merged):

- MG-961: the operator transcript header `skills[].sha256` of new sessions (the skill files change); old sessions keep
  their recorded values and verify unchanged. Declared in specs/961-mg-961-skills-call-executables-and-thin-wrapper-check/plan.md.

## Volatile fields

Declared before migration and removed by both sides before any comparison; they are not code identity:

- journal and run records: clock time, duration, process id, host.
- run-all summary entries: `manifest_sha256` (fresh uuid v7 workspace, branch and revision ids from the studio CLI; two
  runs of the same tool differ the same way).
- runner attempts: the `setup` envelope_sha256 and the MCP `song.read` answer_sha256 (fresh workspace ids).
- clean room: the run-id timestamp in `worktree` and the default report folder name.
- reproduce: the output folder name `run`.
- release: the work-folder stamp in `run.folder`, `bundle.path` and step errors that name it; `out` in stdout.
- bundle volatile split: ISO times become `<utc>`, absolute paths `<path>`, volatile keys dropped, floats at 12
  significant digits (MG-910 research D3).

No comparison in rows O2, O3, O4, O6 or O8 differed in a field outside the 5.3 table and this list, so no group was
returned.

## Required and optional keys (condition 10)

Copied from the delivering features (their files are the source; this table adds nothing). A required key missing in
a run of record stops the run with exit 5 naming the key and the file; the run is fixed and rerun, never excluded.

| Command | Key (file) | Class | Old default kept / new behaviour | Source |
|---|---|---|---|---|
| run-all | `outcome` (E-NN/result.json) | required | status failed `missing_key: outcome in E-NN/result.json`, exit 5 (old `(res or {}).get`) | specs/950-*/equivalence.md |
| run-all | `reason` (E-NN/result.json) | optional | null | specs/950-*/equivalence.md |
| run-all | `songs` (E-NN/manifest.json) | required | `missing_key: songs in E-NN/manifest.json` | specs/950-*/equivalence.md |
| run | studio envelope `ok` | required | TechnicalFailure, exit 5 (old `env.get("ok")` read as false) | specs/951-*/equivalence.md; src/cli/studio_core.cpp |
| run | MCP `result.isError`, `error.message` | required when the parent is present | technical failure | specs/951-*/equivalence.md |
| run | `ctx.evidence` exclusions, technical_failures, cluster_bootstraps | required | code 5 missing_key / key_type technical_failure line | specs/951-*/equivalence.md; tools/evidence/entries/entry.cpp |
| run | `ctx.evidence` `inputs_read` | optional | [] (listed in manifest.json only when non-empty; chore 2026-12-08) | tools/evidence/entries/entry.cpp:183 |
| run | request `model`, `provider` for kept songs | optional | empty | specs/951-*/equivalence.md |
| run finish | weight, family, moves, support_rule, reason, coverage, primary.*, margin, equivalence.*, exclusions, paper_consequence | optional | every `.get` default of render_md kept | specs/952-*/equivalence.md |
| cleanroom | evidence-build.json and its `configurations.release`, `clis`, `preset`, `named_as`; CMakePresets.json; git output | optional | same defaults (`or {}`, `or DEFAULT_CLIS`, `or "windows-msvc"`) | specs/953-*/equivalence.md |
| reproduce | evidence-build.json `source_commit` | required | exit 3 with evidence.py's text | specs/954-*/equivalence.md |
| reproduce | run-all summary `outcome` | required | exit 5 `missing_key: outcome in the run-all summary` (old silent null) | specs/954-*/equivalence.md; tools/evidence/runall.cpp |
| reproduce | compared result.json / manifest.json | optional per file | `<absent>` / `present` difference | specs/954-*/equivalence.md |
| release | summary.json `outcome`, `mode`, `entries[].id`, `entries[].status` | required | exit 5 naming the key (old `.get`) | specs/955-*/equivalence.md |
| release | `counts`, selfcheck, bundle manifest, family/claim tables, results registry rows, E-26 result, citation report keys, `git rev-parse` | optional | the old defaults (null, `{}`, `missing`, not_run) | specs/955-*/equivalence.md |
| op plan/run/studio | catalog `result` (studio --help --json) | required | op.io.catalog exit 3 | specs/956-*/plan.md; src/cli/studio_core.cpp:997 |
| op studio | catalog `params_schema` | optional | no check | src/cli/studio_catalog.cpp:102 |
| op plan | `--version --json` `sourceCommit`, `buildType`, `compiler` | optional | null | src/core/build_provenance.cpp:54-58 |
| op run | runner attempts `kind: call` `program`, `config`, `args`, `exit` | required | op.internal exit 1, as studio.py's KeyError | scripts/experiments/run_experiment.py:526 |
| op run/report | runner result.json `outcome` | optional | null | specs/956-*/plan.md |
| op verify | last record `sha256` | optional | 64 zeros (`or ZERO`) | specs/957-*/plan.md |
| op replay | studio_volatile.json `json_keys`, `presence_only_files`, `version` | required | op.internal exit 1, as studio.py | specs/958-*/plan.md |
| op replay | `studio replay` envelope `result.outcome` | optional | null | src/cli/studio_script.cpp |
| op freeze | fixtures.json `fixtures` / fixture `path` / `sha256` | optional / required / optional | [] / op.internal exit 1 / null never matches | specs/959-*/plan.md |

## Old raises (condition 5)

| Command | Old raise | New record | Exit | Error code |
|---|---|---|---|---|
| run-all | Fail(EXIT_IO) output folder not empty, no journal | same text | 3 | evidence.io |
| run-all | OSError when the runner cannot start (traceback) | status failed `runner start failed: <detail>` | recorded per entry | (declared) |
| run-all | subprocess timeout 7200 s | `runner timeout`, runner_exit null | recorded per entry | (same) |
| run | ValueError / RuntimeError / FileNotFoundError in Context | the step error type, re-raised with the same text | 7 (analysis_error) | analysis_error |
| run | broken frozen.json (traceback, exit 1) | exit 5 naming the file | 5 | (declared) |
| run | non-finite number written as `Infinity` | refused | 5 | technical_failure |
| run finish | OSError on the output or evidence folder | names the folder | 3 | (declared) |
| cleanroom | any other exception in the try block (traceback) | cleanup still runs, `cleanroom internal: <what>` | 3 | (declared) |
| reproduce | exception in family_table, claim_table or tables_render | `error: shadow render: <what>`, run folder kept | 3 | (declared) |
| release | unexpected exception inside a step | that step's record `internal: <what>`, remaining steps run | 3 in the step | (declared) |
| release | OSError writing the manifest or README | `error: cannot write <name>` | 3 | (declared) |
| freeze | unreadable experiments file / invalid frozen.json or registry (traceback) | message | 3 / 5 | (declared, MG-914) |
| op (all verbs) | each studio.py OpError | same EXIT key and code (studio.py:48 EXIT table; tools/evidence/op.h:40-42) | 2 / 3 / 5 / 7 | op.usage.* / op.io.* / op.validation.* / op.refused.*, op.replay.*, op.freeze.*, op.scaffold.* |
| op (all verbs) | the catch-all (studio.py:2190) | op.internal with the exception text (op_verbs.cpp:618) | 1 | op.internal |
| op child | child timeout (900 s) | exit null in the record, empty stdout/stderr bytes | recorded | (declared, MG-956) |

The OpError sites on the skill paths, line by line (studio.py:110 .. 2178 against op_session.cpp, op_child.cpp,
op_verbs.cpp, op_replay.cpp and op_experiment.cpp), keep the same key and code; MG-961 lists them for row O9. No raise
is unmapped.

## Proposed path-map rows

Rows for docs/lab/round6/experiments-path-map.md (research-owned) that are not there yet. Rows already proposed in a
delivering log are copied unchanged; the OA and OB rows (run-all, journal, run, run step, prereg form, finish,
cleanroom, reproduce, release) are already in the map and are not repeated.

| Old path | New command | Commit | Tests |
|---|---|---|---|
| scripts/experiments/freeze.py --check | `mg_evidence freeze check` | c4cffbeea | evidence.r7_freeze, governance.r7_freeze_parity |
| scripts/experiments/freeze.py --write | `mg_evidence freeze write` | c4cffbeea | evidence.r7_freeze, governance.r7_freeze_parity |
| freeze.result_p_problems (used by run_experiment.validate) | `mg_evidence freeze result-p`, library resultPProblems (MG-915 result check) | c4cffbeea | evidence.r7_freeze |
| scripts/experiments/run_experiment.py Run.check_freeze .. check_methods (row O3) | `mg_evidence preflight` | c4cffbeea | evidence.r7_preflight, governance.r7_runner_parity |
| run_experiment.py validate, check_cluster_counts (row O3) | `mg_evidence result check` | c4cffbeea | evidence.r7_result_check, governance.r7_runner_parity |
| evidence.py wording / run_experiment.wording_problems (row O5) | `mg_evidence result wording` | c4cffbeea | evidence.r7_result_check, governance.r7_runner_parity |
| run_experiment.py deviation_report, deviation_summary | `mg_evidence deviations`, `mg_evidence deviation-summary` | c4cffbeea | evidence.r7_result_check, governance.r7_runner_parity |
| run_experiment.py endpoint poller (E15) | `mg_evidence_poll run`, `mg_evidence_poll self-test` | c4cffbeea | evidence.r7_endpoint_poller |
| scripts/experiments/evidence.py generate, load_registry, check, order, current_key, reuse_check | `mg_evidence registry check\|write\|order\|reuse-key` | 4b6e6d62c | evidence.r7_registry |
| scripts/experiments/evidence.py preflight, postflight, selfcheck_doc, violates | `mg_evidence selfcheck` | 4b6e6d62c | evidence.r7_selfcheck |
| scripts/experiments/studio.py canonical, op_verify chain and schema check, secret_like | `mg_evidence transcript verify` (library also used by `mg_evidence op verify`) | 4b6e6d62c | evidence.r7_transcript |
| scripts/experiments/evidence.py canonical, bundle, verify, compare_bundles | `mg_evidence bundle write\|verify\|compare` | 2035bd370 | evidence.r7_bundle |
| scripts/experiments/evidence.py table_items, lineage_write, lineage_check, lineage_query | `mg_evidence lineage write\|check\|query` | 2035bd370 | evidence.r7_bundle (lineage cases) |
| scripts/experiments/evidence.py family_table, claim_table, claim_table_md, claims_main | `mg_evidence claims holm\|table` | 2035bd370 | evidence.r7_claims |
| scripts/experiments/evidence.py tables_main, drift_fragments, drift_check, drift_main | `mg_evidence tables render\|drift` | 2035bd370 | evidence.r7_claims (tables and drift cases) |
| `python -I scripts/experiments/studio.py op plan\|run\|studio\|status` | `mg_evidence op plan\|run\|studio\|status` | a4448821a | evidence.r7_op_plan |
| studio.py `Session.append/create`, `run_child` records, `op verify` | `mg_evidence op ...` writer, `mg_evidence op verify` | a4448821a | evidence.r7_op_transcript |
| `studio.py op replay\|report`, `studio.py replay <transcript>` | `mg_evidence op replay\|report`, `mg_evidence op replay` with `--session/--sessions` | a4448821a | evidence.r7_op_replay |
| `studio.py op new-experiment\|freeze` | `mg_evidence op new-experiment\|freeze` | a4448821a | evidence.r7_op_new_experiment |
| .claude/skills/r6-run-experiment/families/*.md, r6-plan-experiment, r6-replay-verify: `python -I scripts/experiments/studio.py op plan\|status\|run\|verify\|replay\|report ...` | `<evidence>/mg_evidence op plan\|status\|run\|verify\|replay\|report ...` (same options) | this branch (MG-961) | governance.r7_skills_executables, governance.r6_operator_skills_commands |
| .claude/skills/r6-new-experiment: `studio.py op new-experiment\|freeze`, `run_experiment.py --entry docs/lab/experiments/<name>/prereg.md --bin <bin>`, `studio.py op verify\|replay --session exp-<name>` | `<evidence>/mg_evidence op new-experiment\|freeze`, `<evidence>/mg_evidence run --entry ... --bin <bin>`, `<evidence>/mg_evidence op verify\|replay --session exp-<name>` | this branch (MG-961) | governance.r7_skills_executables |

Open items for research at merge:

- MG-908, MG-910 and MG-911 proposed no path-map rows in their own logs; their rows above are written from their specs
  and tests (old function names from the specs). Research confirms them.
- The ledger acceptance of MG-910/911 names `evidence.r7_lineage` and `evidence.r7_tables`; those cases run inside
  `evidence.r7_bundle` and `evidence.r7_claims` (folded at implement); the rows name the real tests.
- The test headers tests/evidence/registry/selfcheck.cmake and transcript.cmake label their rows O4 and O6 the wrong
  way round (selfcheck is O6, transcript O4); the rows above use the spec's mapping (header fix proposed as a chore).
- MG-958's replay harness plants one tamper kind; the four O4 tamper kinds are covered by op verify (MG-957) and
  transcript verify (MG-908), so O4 passes; replay refuses any unverified session before running (op.replay.unverified).
- The skill command rows (old to new, MG-961) are in the table above; research confirms them at merge.
- MG-954 Part 2 and MG-959b: path-map row for `--track` landed with c8caa4c34; the lint scanner is inside `mg_evidence op freeze` (studio.py op freeze lint, already in the op freeze row).

## Research checks at merge

For each orchestration group, research checks: the path-map rows above; this section with the inputs and classes and
the per-field verdicts of each row; the planted cases of each row; the failure-path cases (technical failure, not_run,
refusals, condition 5 raises); and `freeze --check` OK at the merge revision. A row with any field outside the 5.3
table and the volatile list that differs, or with inputs outside section 5.1, is returned before merge.

## Per-group notes (OA, OB)

The OA and OB summaries written by MG-950..MG-955 stay as each feature's full report: specs/950-mg-950-mg-evidence-run-all-journal/equivalence.md,
specs/951-mg-951-mg-evidence-run-entry-context/equivalence.md, specs/952-mg-952-mg-evidence-run-rendering/equivalence.md,
specs/953-mg-953-mg-evidence-cleanroom/equivalence.md, specs/954-mg-954-mg-evidence-reproduce/equivalence.md and
specs/955-mg-955-mg-evidence-release/equivalence.md. The OC features (MG-956..MG-959) have no separate log: their
evidence is the tests/r6/r7/op_check.py cases and the condition and path-map sections of their plan.md files.
