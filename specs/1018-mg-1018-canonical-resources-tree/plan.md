# Implementation Plan: Canonical resources tree, manifest and build embed (MG-1018)

**Branch**: `round8/mg-1018-1022-resources` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1018-mg-1018-canonical-resources-tree/spec.md`

## Summary

`git mv` the design tokens, the 16 icons and the IA catalogue into `resources/` (bytes unchanged) and describe them in
`resources/MANIFEST.json`. A new CMake module `cmake/MidiGenesisResources.cmake` validates the whole manifest (schema,
ids, paths, modes, digests over CRLF-folded bytes, unlisted icons) before writing any generated source, then writes the
same three generated sources (`design_tokens_embedded.cpp`, `design_icons_embedded.cpp`, `ia_catalogue_embedded.cpp`)
with the same symbols and bytes as the three blocks it replaces in `src/CMakeLists.txt`. The module's validation also
runs as a script (`cmake -DMANIFEST=... -DOUT=... -P cmake/MidiGenesisResources.cmake`) so planted manifests are tested
without a product build. `mg_evidence`'s build-input rule adds `resources/` and keeps the old docs paths. All in-repo
readers move to the new paths. The prompt catalogue gains a strict lookup (`requirePrompt`) that refuses unknown ids
with `orch.prompt.unknown`; the planner render uses it.

## Technical Context

**Language/Version**: CMake 3.25+ script language (module and tests); C++20 for mg_core (prompt kit), mg_evidence and
mg_repo_check edits.
**Primary Dependencies**: CMake `string(JSON)`, `string(SHA256)`, `file(READ ... HEX)`; existing `mg::Result`.
**Storage**: `resources/MANIFEST.json` (`mg.resources.manifest/1`); generated sources in the build tree only.
**Testing**: new CTest `governance.r8_resources_manifest` (planted manifests, 11 refusals + 1 pass, output folder stays
empty on refusal) and `governance.r8_resources_digests` (18 hand-entered SHA-256 values of the Git blob bytes, plus the
generated sources compared with the bytes); extended `evidence.build_record` planted case `r_resinput`; existing
`core.pianoroll_palette`, `core.shell_icons`, `core.shell_*`, `design.tokens`, `governance.ia_catalogue`,
`docs.artwork`, GUI and parity tests on the new paths; `core.prompt_kit` gains the unknown-id refusal case.
**Target Platform**: Windows x64 primary; Linux and macOS through the same portable CMake and C++.
**Project Type**: build seam plus data move.
**Performance Goals**: none measured (no timing in the paid window).
**Constraints**: mg_core stays Qt-free; embedded bytes identical per checkout (Windows byte-identity); no edit of the
frozen MG-769 record, `.autonomy/evidence`, registration files, docs/lab/paper or gated specs; generated docs views
(design-system.md, ia-catalogue.md) stay in docs.
**Scale/Scope**: 18 resource files, 1 manifest, about 25 reader edits.

## Constitution Check

- Principle I (native toolchains, Windows of record): portable CMake; Windows embedded bytes unchanged. PASS.
- Principle II (offline, deterministic core): mg_core Qt-free; no I/O added to mg_core; embed at configure. PASS.
- Principle V (test-first, evidence): planted negatives and hand-entered digests (independent oracle). PASS.
- Principle VII (provenance, licence): icons are the project's own MG-312 drawings, moved unchanged. PASS.
- Tooling in C++/CMake, no new Python. PASS.
- Records preserved: historical mentions of the old paths (ledger scope text, inventories, frozen specs) unchanged. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1018-mg-1018-canonical-resources-tree/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/resources-manifest.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
resources/MANIFEST.json                         # new
resources/design/tokens.json                    # git mv from docs/lab/engineering/rounds/round3/design/
resources/design/icons/*.svg (16)               # git mv
resources/ux/ia-catalogue.json                  # git mv from docs/lab/engineering/rounds/round4/ux/
cmake/MidiGenesisResources.cmake                # new: validate + embed (function and -P script mode)
src/CMakeLists.txt                              # three embed blocks replaced by one call
include/midigenesis/orchestration/prompt_kit.h, src/orchestration/prompt_kit.cpp   # requirePrompt
src/orchestration/llm_song_plan.cpp, melody_specialist.cpp                          # strict lookup
tools/evidence/build_record.cpp                 # buildInput: resources/ prefix
tools/repo_check/checks/{artwork,design_tokens,ia_catalogue,panel_reference,round3_guides,
                         screenshot_inventory,studio_action_audit}.cpp              # new paths
tests/resources/resources.cmake, manifest_cases.cmake, digests.cmake               # new tests
tests/evidence/build_record/{build_record.cmake,expected/r_resinput.txt}, tests/evidence CMake list
tests/pianoroll.cmake, tests/round4_workspace.cmake, tests/core_standalone/*, tests/gui/*.cpp,
tests/cli/studio/parity/parity_check.cpp       # new paths
tests/governance/dispositions.json              # rows for the two new governance tests
include/midigenesis/{pianoroll/palette.h,shell/*.h}, src/gui/*.h, src/shell/*.cpp  # comments naming the path
```

**Structure Decision**: one module owns resource validation and embedding (single writer for S5); the product
CMakeLists only calls it.

## Complexity Tracking

None.
