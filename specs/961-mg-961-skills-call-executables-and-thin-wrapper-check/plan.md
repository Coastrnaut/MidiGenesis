# Implementation Plan: Skills and runbooks call the executables, and the thin-wrapper check (MG-961)

**Branch**: `feat/mg-960-965-equivalence-removal` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

The four r6 skills and the seven family runbooks switch their command blocks from `python -I
scripts/experiments/studio.py op <verb>` and `python -I scripts/experiments/run_experiment.py` to `mg_evidence op
<verb>` (MG-956 plan/run/studio/status, MG-957 verify, MG-958 replay/report, MG-959 new-experiment/freeze) and
`mg_evidence run` (MG-951, including the prereg form). The existing skill checks learn the new line form. Two CTests
are added: `governance.r7_thin_wrappers` (a cmake -P line scan of the Python under scripts/experiments outside the
retained set; report-only until MG-965) and `governance.r7_skills_executables` (the skills' dry paths and the row O9
exit-code cases, old vs new). The O9 part of the equivalence log and the skill path-map rows go into MG-960's section.

## Technical Context

**Language/Version**: Markdown (skills, runbooks); CMake 3.28 script mode (checks and test drivers).
**Primary Dependencies**: mg_evidence (MG-906 skeleton, MG-907 equiv, MG-951 run, MG-956..MG-959 op); midigenesis_ws
(the dev bin for `op plan --dev-bin`); studio.py as the old-side oracle; the existing skills check drivers under
tests/r6/operator/skills/.
**Storage**: skill and runbook files; tests/governance/r7/thin_wrappers_test.cmake, thin_wrappers_retained.txt and a
planted wrapper; tests/r6/operator/skills/skills_executables.cmake; work folders under the build tree.
**Testing**: `governance.r7_thin_wrappers` (no target needed), `governance.r7_skills_executables` (only where
midigenesis_ws and mg_evidence exist; TIMEOUT 900), and the unchanged names `governance.r6_operator_skills_lint`,
`governance.r6_operator_skills_commands`, `governance.r6_operator_skills_cover`.
**Target Platform**: Windows x64 primary; the scripts use no host-specific command (Linux CI runs the no-target check).
**Project Type**: documentation plus repository governance checks.
**Performance Goals**: thin-wrapper scan under 10 s; skills test under 900 s (one dev entry dry path plus one synthetic
experiment plus about 15 planted exit cases).
**Constraints**: never `--bin-root`; dev entry E01 and synthetic experiments only; no registered inputs, holdout, its
backup or sealed briefs; no walk of out/; frozen.json, pinned files and deviation-log registration rows untouched; no
Python file under scripts/experiments edited; no attribution text.
**Scale/Scope**: 11 Markdown files edited, about 250 lines of CMake for the two checks, 1 retained-list file, 1 planted
wrapper.

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: CMake tests; mg_evidence is C++; no new Python tooling |
| II Offline, deterministic | pass: dry and mock paths only, fixed clock, no network |
| III Modular, safe integrations | pass: registered mode never used; secret-like refusal unchanged (MG-956) |
| IV Verified MIDI correctness | pass: not touched |
| V Test-first, evidence | pass: planted cases per exit code and a planted wrapper; OK lines only on full pass |
| VI Honest quality | pass: exit 1 listed with its reason instead of a fake planted case |
| VII Provenance, license | pass: no copied content; transcript skill hashes declared as 5.3 |

Post-design re-check: pass.

## Command mapping (contract: contracts/skill-commands.md)

Drift 2026-12-08: no `MG_OP_PYTHON=python` prefix (the variable is MG_EVIDENCE_PYTHON, default `python`).

| Old line | New line |
|---|---|
| `python -I scripts/experiments/studio.py op plan <entry> --session <s> --dev-bin <bin>` | `<evidence>/mg_evidence op plan <entry> --session <s> --dev-bin <bin>` |
| `... op status --session <s>` | `<evidence>/mg_evidence op status --session <s>` |
| `... op run --session <s>` | `<evidence>/mg_evidence op run --session <s>` |
| `... op verify --session <s> --chain --schema` | `<evidence>/mg_evidence op verify --session <s> --chain --schema` |
| `... op replay --session <s>` | `<evidence>/mg_evidence op replay --session <s>` |
| `... op report --session <s>` | `<evidence>/mg_evidence op report --session <s>` |
| `... op new-experiment <name>` / `op freeze <name>` | `<evidence>/mg_evidence op new-experiment <name>` / `op freeze <name>` |
| `python -I scripts/experiments/run_experiment.py --entry docs/lab/experiments/<name>/prereg.md --bin <bin>` | `<evidence>/mg_evidence run --entry docs/lab/experiments/<name>/prereg.md --bin <bin>` |

## Record identity (rule 5.3), declared before merge

- Transcript header `skills[].sha256` of new sessions (the skill files changed). Old transcripts keep their recorded
  values and verify unchanged.
- The `command`-like fields MG-952 already declared; nothing else.

## Project Structure

```text
.claude/skills/r6-{run,plan}-experiment/SKILL.md, r6-replay-verify/SKILL.md, r6-new-experiment/SKILL.md
.claude/skills/r6-run-experiment/families/*.md            # 7 runbooks; sha256 table in r6-run-experiment updated
tests/governance/r7/thin_wrappers_test.cmake              # governance.r7_thin_wrappers
tests/governance/r7/thin_wrappers_retained.txt            # retained files and regions with reasons
tests/governance/r7/thin_wrappers/planted_wrapper.py.txt  # planted hash computation (not a .py, never imported)
tests/r6/operator/skills/skills_common.cmake              # new line form in the embedded check
tests/r6/operator/skills/skills_executables.cmake         # governance.r7_skills_executables
tests/r6/operator/skills/skills.cmake, tests/governance/CMakeLists.txt  # registrations
docs/lab/engineering/rounds/round7/equivalence/orchestration.md  # O9 part and path-map rows (MG-960 file)
```

**Structure Decision**: the skills test sits beside the existing skills checks it extends; the thin-wrapper check sits
with the other r7 governance scripts.

## Complexity Tracking

| Deviation | Why needed | Simpler alternative rejected because |
|---|---|---|
| Planted wrapper stored as `.py.txt` | a real .py under tests/ would be picked up by Python test discovery and the scan itself | a .py would need an exemption in other checks |
