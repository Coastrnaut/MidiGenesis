# Implementation Plan: A plan that is replaced leaves a copy (PLAN.bak)

**Branch**: `feat/mg-5326-5327-no-silent-loss` | **Date**: 2026-12-29 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5326-mg-5326-plan-bak-copy/spec.md`

## Summary

The common save of a plan and its project (MG-5271) writes the plan with a copy of the earlier file, as it does for the project, and puts an older copy back when the save
fails. The command says where the copy is. The copy's name takes part in the checks of names.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: `savePlanAndProject`, `checkPairNames` (include/midigenesis/core/plan_project_pair.h, MG-5271), `writeTextAtomic` (core/project.h), `refuseClash`,
`sayReplacedInput` (src/cli/mgl_cli.cpp, MG-4755, MG-4759)

**Storage**: `<plan>.bak` beside the plan

**Testing**: CTest: `cli.mgl_pair_together`, the four `mg5271_failed_save` modes, the `mg5271_pair_check` program; no new test program

**Target Platform**: Windows x64 (record), Linux x64, macOS arm64

**Project Type**: command line over a core library

**Performance Goals**: none new; one more small file is written per save

**Constraints**: both files new or both as before (MG-5271); plan, project, answer and exit code of a save that works unchanged

**Scale/Scope**: two commands, two source files

## Constitution Check

- Qt-free core and no network. Pass.
- Tests with planted faults: one per success criterion (spec.md SC-001, SC-002). Pass. The plants wait for the owner's yes like all others.
- Windows outputs byte-identical: the plan and the project are; one file more lies beside them, as the order asks. Pass.
- New words for a person wait for the owner's yes (closeout/words-g17.md). Pass.

Checked again after the design: unchanged.

## Design

1. `src/core/plan_project_pair.cpp`: what `writeProject` does today for the project's older copy becomes two small functions, one that reads the older copy before the save
   and one that puts it back; the plan uses them, too.
2. `savePlanAndProject`: the plan is written with a copy when the earlier text differs from the new one. An older copy that can't be read or replaced is refused before the
   note is written. When the plan can't be written, and when it is put back because the project failed, its older copy is put back after it. When the plan can't be put back,
   its copy stays: it is the only place of the earlier plan.
3. `PairOptions` gets `planCopied`, which tells the caller whether the copy now holds the earlier plan (not for an unchanged or a new plan).
4. `checkPairNames` also refuses a project that is the plan's copy; the check for capitals after the plan is written covers it, too.
5. `src/cli/mgl_cli.cpp`: `savePair` names the copy with `sayReplacedInput`; `refusePairNames` compares the copy's name with the plan, the project and the patch file that
   the command reads.
6. `docs/mgl/README.md` and `docs/cli/README.md`, "Existing files": the copy and its limit.

## Project Structure

```text
specs/5326-mg-5326-plan-bak-copy/   spec, plan, research, data-model, quickstart, contracts/save.md, checklists, tasks
include/midigenesis/core/plan_project_pair.h, src/core/plan_project_pair.cpp
src/cli/mgl_cli.cpp
tests/core_standalone/mg5271_pair_check.cpp
tests/cli/mgl_pair_together.cmake, tests/cli/mgl/mg5271_failed_save.cmake
docs/mgl/README.md, docs/cli/README.md
```

**Structure Decision**: inside MG-5271's save, because only there it is known whether the plan was put back.

## New wording for the owner

See [contracts/save.md](contracts/save.md).

## Results

**Built and tested in gate 32**: run 20261230T231236Z at cd0451833d, C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4.
`cli.mgl_pair_together` no. 4414, `cli.mg5271.project`, `.plan`, `.same` and `.whole` no. 5309 to 5312, `core.mg5271_pair` no. 5313 and `cli.output_never_input` no. 4412
Passed, and so did every other `cli.` test of that run.

**Not run yet**: the planted faults of SC-001 and SC-002. The run by hand of quickstart.md has no log.
