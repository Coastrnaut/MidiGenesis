# Implementation Plan: Orchestration equivalence section and path-map rows (MG-960)

**Branch**: `feat/mg-960-965-equivalence-removal` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

MG-960 writes the orchestration section of the Track C equivalence report,
docs/lab/engineering/rounds/round7/equivalence/orchestration.md, by consolidating the equivalence logs that the
orchestration features (OA MG-950..952, OB MG-953..955, OC MG-956..959) and the evidence-core features (MG-908, MG-910,
MG-911, MG-914, MG-915) commit for rows O1-O9 of research's equivalence-checklist.md section 5.2. It adds no comparison
of its own: every per-field verdict comes from the `mg_evidence equiv` (MG-907) output the delivering feature recorded.
It adds the rule 5.3 record-identity table, the volatile-field list, the condition 10 key tables, the condition 5
raise-mapping tables and the proposed path-map rows, and a CMake script check, `governance.r7_equivalence_report`, with
five planted self-test copies. MG-962 later extends the same check with the per-entry rules.

## Technical Context

**Language/Version**: Markdown (report); CMake 3.28 script mode (check).
**Primary Dependencies**: the delivering features' logs and specs (read from their branches until merged); research's
equivalence-checklist.md (section 5.2 row list, embedded in the check).
**Storage**: docs/lab/engineering/rounds/round7/equivalence/orchestration.md; tests/governance/r7/equivalence_report_test.cmake;
planted copies under tests/governance/r7/equivalence_report/ (committed) and the CTest work folder.
**Testing**: CTest `governance.r7_equivalence_report` (label governance, TIMEOUT 300,
PASS_REGULAR_EXPRESSION `r7_equivalence_report: OK`, FAIL_REGULAR_EXPRESSION `(^|\n)FAIL `).
**Target Platform**: any host CMake runs on (Windows primary; the script uses no host-specific command).
**Project Type**: documentation plus repository governance check.
**Performance Goals**: the check finishes in under 5 s.
**Constraints**: no build target, no Python, no git, no network; reads only docs/lab/engineering/rounds/round7/ and its
planted copies; never walks out/; the section never names out/r6-holdout, its backup or the sealed briefs and carries
no estimate computed on S inputs; no frozen.json, pinned-file or deviation-log registration byte changes.
**Scale/Scope**: about 300 lines of Markdown, about 200 lines of CMake, 5 planted copies.

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: CMake script only; no Python tooling added |
| II Offline, deterministic | pass: no network, no clock; check output depends only on file bytes |
| III Modular, safe integrations | pass: no product code; holdout never named, check refuses a holdout path |
| IV Verified MIDI correctness | pass: not touched; songs compared by the delivering features through `mg_evidence equiv` |
| V Test-first, evidence | pass: named CTest with five planted failing copies; OK line only on a clean pass |
| VI Honest quality | pass: `pending` and `deviation` verdicts instead of an unproven `pass`; estimates withheld |
| VII Provenance, license | pass: research-owned path map only proposed, not edited; no copied content |

Post-design re-check: pass.

## Section layout (contract: contracts/orchestration-section.md)

1. `Section status: in-progress|complete`.
2. Inputs rule (5.1) and the registration statement (frozen.json, pinned files, deviation-log registration rows
   byte-unchanged).
3. Rows O1..O9, each a `### O<n>` heading with fixed `- **Field**:` lines and a planted-case table.
4. Rule 5.3 table and volatile-field list.
5. Condition 10 key tables per command; condition 5 raise maps per command.
6. Proposed path-map rows; open items.
7. Research's checks at merge.

## Known 5.3 declarations to consolidate (from the delivering specs at writing)

| Feature | Declared field | File |
|---|---|---|
| MG-907 (`equiv run` default exclusion) | `scripts_r6_sha256`, `driving_clean` | E-NN/manifest.json |
| MG-950 | none in plan.json, journal.jsonl, summary.json, manifest.json; candidate runner.log stderr part | E-NN/runner.log |
| MG-951 | as declared in its plan (record identity section) | run folder |
| MG-952 | `command` | runner-run.json |
| MG-956, MG-957, MG-958, MG-959 | none (wrapper_version stays studio.py's string) | operator session files |
| MG-910 | `host`, `python` (and the derived `environment_root`, manifest and zip bytes) | environment/environment.json |
| MG-953 | pipeline driver `mg_evidence run-all`, run-id timestamp in `worktree` (volatile), `environment_differences` in commit mode | cleanroom-report.json/.md |
| MG-954 (Part 1) | re-run is `mg_evidence run-all --rerun-all`; output folder name `run` (volatile) | reproduce-report.json |
| MG-955 | run-all child `mg_evidence run-all`; work-folder stamp in `run.folder`, `bundle.path` (volatile) | release-manifest.json |
| MG-908, MG-911, MG-914, MG-915 | none (MG-908: selfcheck-probe.json is environment, not compared) | |
| MG-961 (declared, group not merged) | transcript header `skills[].sha256` of new sessions | operator transcript.jsonl |

Drift 2026-12-08: the section file already exists (OA/OB per-group summary); T001 restructures it instead of creating it.

## Project Structure

```text
docs/lab/engineering/rounds/round7/equivalence/
└── orchestration.md                 # the section (this feature)
tests/governance/r7/
├── equivalence_report_test.cmake    # governance.r7_equivalence_report (MG-962 extends)
└── equivalence_report/planted/      # five planted copies of the section
tests/governance/CMakeLists.txt      # registration (add to the r7 foreach list)
```

**Structure Decision**: The check joins the existing `foreach(_r7t ...)` registration in tests/governance/CMakeLists.txt,
which already gives PASS and FAIL regular expressions in the house form.

## Complexity Tracking

| Deviation | Why needed | Simpler alternative rejected because |
|---|---|---|
| Row list and planted minimums embedded in the check | the checklist is research-owned prose, not machine-readable | parsing research prose would break on wording edits |
