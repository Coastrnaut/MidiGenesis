# Implementation Plan: Studio CLI shipped as a product feature: pack documentation

**Branch**: `feat/mg-731-754-critique-cli-docs` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/754-mg-754-studio-cli-shipped-as-a-product-feature-pack-doc/spec.md`

## Summary

Add a `cli-reference` command to the paper-evidence pipeline (`scripts/experiments/evidence.py`). It runs the
studio program once for `studio --help --json`, renders the pack's command reference
(`docs/lab/engineering/rounds/round6/evidence-release/cli.md`) deterministically, and checks it against the command
table and against every studio command the evidence entries and experiment scripts call. Two CTest tests register
it: `governance.r6_cli_reference_complete` and `governance.r6_cli_reference_deterministic`.

## Technical Context

**Language/Version**: Python 3 standard library, run with `python -I` (the experiment and paper-evidence pipeline is
the only Python tooling the project allows; CLAUDE.md, owner 2026-12-05); CTest registration in CMake.
**Primary Dependencies**: the shipped `midigenesis_ws` (`studio --help --json`, schema `mg.studio.catalog/1` in the
`mg.studio.cli/1` envelope); `scripts/experiments/evidence_registry.json`; `scripts/experiments/**/*.py`.
**Storage**: one generated Markdown file under docs/lab/engineering/rounds/round6/evidence-release/.
**Testing**: CTest, Python checks with an `r6_cli_reference_<mode>: OK` closing line (PASS_REGULAR_EXPRESSION).
**Target Platform**: Windows x64 (Release build of the slot or gate).
**Project Type**: evidence pipeline tooling plus generated documentation.
**Performance Goals**: one help call (about 1 s); the scan of scripts/experiments is under 1 s.
**Constraints**: offline, no provider, 0 USD; no src/ or C++ change; mg_core untouched (Qt-free); docs/lab/paper/
never written; the subprocess has no shell and gets no network.
**Scale/Scope**: 82 commands today; 10 registry entries with studio steps; 6 experiment scripts with studio calls.

## Constitution Check

- I (native toolchain): no build change beyond a CTest include. Pass.
- II (offline, deterministic): offline; the reference is byte-deterministic (no dates, paths, timings, hosts). Pass.
- III (modular, optional integrations): reaches the product only through the shipped CLI. Pass.
- IV (MIDI correctness): not touched. Pass.
- V (test-first, evidence): the two named tests are written first; the planted entry proves the check fails;
  evidence `.autonomy/evidence/MG-754/named-tests.log`. Pass.
- Research/paper boundary: writes only docs/lab/engineering/rounds/round6/evidence-release/cli.md. Pass.

## Project Structure

### Documentation (this feature)

```text
specs/754-mg-754-studio-cli-shipped-as-a-product-feature-pack-doc/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/cli-reference.md
└── checklists/
```

### Source Code (repository root)

```text
scripts/experiments/evidence.py                     # + cli-reference write|check|deterministic (MG-754)
docs/lab/engineering/rounds/round6/evidence-release/cli.md   # generated reference
tests/r6/cli_reference/cli_reference.cmake          # the two CTest registrations
tests/r6/experiments.cmake                          # includes cli_reference.cmake
```

**Structure Decision**: The generator lives in evidence.py because the evidence release (MG-826) assembles the pack
from that script; adding to an existing file follows the "few files" rule for experiment Python.

## Complexity Tracking

None.
