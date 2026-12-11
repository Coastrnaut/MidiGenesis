# Implementation Plan: tools/ledger and tools/evidence without rounds

**Branch**: `specs/r8-1187-1196` (spec folder `specs/1191-mg-1191-tools-ledger-and-tools-evidence-without-rounds`) | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1191-mg-1191-tools-ledger-and-tools-evidence-without-rounds/spec.md`

## Summary

Rename the round-named `mg_ledger` commands and options (`round` -> `plan-block`, `amend-round6` -> `amend-block6`,
`extend --round` -> `extend --block`) with the old spellings kept as silent aliases; rename `round.cpp`, `round.h` and
`round_amend6.cpp` (research R1); make `bind`'s plan lookup try the backlog view before the dated round plan files and
prove identical results for every recorded feature (R2); reword comments and person-facing messages by MG-1189's rules
while every string compared by a recorded output keeps its bytes (R3); list kept lines; lower the ratchet.

## Technical Context

**Language/Version**: C++20 (mg_ledger, mg_evidence), CMake source lists; CTest case files under tests/ledger_cpp call old spellings and stay unchanged as alias proofs

**Primary Dependencies**: MG-1184/MG-1185 (inventory, check, ratchet), MG-1189 (comment rules)

**Storage**: `.autonomy/ledger.json` read only (keys `roundN` unchanged); `docs/lab/engineering/backlog/plan.md` read; history-words files updated

**Testing**: `ctest -N` identical; `ledger_cpp.*`, `evidence.*`, `governance.*` and `docs.*` targeted tests; before/after outputs of `mg_ledger validate`, `evidence`, `owner-review` and of a bind lookup over every recorded id compared byte for byte

**Target Platform**: Windows x64 of record; Linux and macOS build the same tools

**Project Type**: command-line tools

**Performance Goals**: N/A (no algorithm change)

**Constraints**: registration paths and `mg_ledger registration-unchanged` untouched; experiment outputs byte-identical; no ledger write

**Scale/Scope**: about 691 lines in 257 files; 3 file renames; 3 command or option renames

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| II Deterministic | PASS | identical outputs proven by before/after captures |
| V Test-first evidence | PASS | captures and the bind comparison list taken before edits |
| VII Provenance | PASS | ledger blocks and frozen generator records untouched; aliases keep old evidence commands runnable |

## Project Structure

```text
specs/1191-mg-1191-tools-ledger-and-tools-evidence-without-rounds/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/command-aliases.md
├── evidence/ (written at implement)
└── tasks.md

tools/ledger/{plan_block.cpp, plan_block.h, plan_block_amend6.cpp}  (renamed)
tools/ledger/{main.cpp, part4_cli.cpp, bind.cpp, CMakeLists.txt, ...}
tools/evidence/**  (comments and person-facing messages)
docs/lab/history-words/engineering-other-meanings.txt, engineering-ratchet.tsv
```

**Structure Decision**: files stay in their folders; only the three round-named files are renamed.

## Phase outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/command-aliases.md](contracts/command-aliases.md), [quickstart.md](quickstart.md)

## Post-design Constitution Check

Unchanged, all PASS.

## Complexity Tracking

None.
