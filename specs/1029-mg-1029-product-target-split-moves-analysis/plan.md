# Implementation Plan: Product target split and moves of analysis, midi, export and ai (MG-1029)

**Branch**: `round8/mg-1028-1030-split` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1029-mg-1029-product-target-split-moves-analysis/spec.md`

## Summary

Prerequisites before implementation: MG-1028 implemented on this branch; the lead merges the commit that holds
MG-1009's implementation (the repeatable baseline driver and `timing-summary`, today on
`round8/mg-1005-1010-census`, not on base 074ab6e70). Steps, each its own commit:

1. Baseline (before any change): agent Release build; copy the product executables out of the build folder to
   `C:\GIT\MidiGenesis-tmp\mg-1028-1030-split\before\` and write a repro manifest of them
   (`cmake/repro_manifest.cmake MODE=write`); save `ninja -t commands`, the mg_core archive member list, the MG-1009
   baseline record and the include graph (`mg_repo_check dep-graph`) into the evidence folder.
2. Checks first: `tests/governance/r8/module_edges.cmake` with the recorded table `module-edges.tsv` (all product
   subsystems, measured at base) and `tests/governance/r8/source_paths.cmake` with `source-paths-allow.tsv`;
   registered in `tests/repo_check/batches/r8-g7.cmake` (appended after MG-1028's rows). Both green at base.
3. Target split (S6, `src/CMakeLists.txt` only): analysis, midi, export and ai leave `MG_CORE_MODULES`; each gets an
   OBJECT library (`mg_analysis`, `mg_midi`, `mg_export`, `mg_ai`) with the same include folders, definitions, features
   and flags as mg_core (`mg_apply_flags`, `MIDIGENESIS_VERSION`, cxx_std_20, mg_platform include); mg_core lists
   `$<TARGET_OBJECTS:...>` at the position the module had, so the archive member order is unchanged (research R2).
   The MG-1018 embed blocks and the Qt-free checks are not edited.
4. Moves (pure `git mv` commit), per the move map in [data-model.md](data-model.md): analysis into `album/`,
   `stats/`, `listening/`, `adherence/`; ai into `provider/`, `consent/`, `keys/`; midi and export flat. Object
   library globs become recursive for these two modules, sorted by file name so member order is kept (R2).
5. Path consumers: every reference found by the consumer search (R4) in `cmake/`, `tools/`, `tests/`, `scripts/`,
   `.github/`, `CMakeLists.txt` files updated (literal paths, globs, folder scans); comments citing a moved path
   updated. History (`docs/`, `specs/`, `.autonomy/`) untouched.
6. Byte-equality proof (R3): rebuild; copy the product executables to `...\after\`; `repro_manifest compare` must say
   `EQUAL`; `ninja -t commands` equal after normalising `CMakeFiles/mg_core.dir/<module>/` to
   `CMakeFiles/mg_<module>.dir/` and old to new source paths; baseline record song hashes equal.
7. Cohesion split (AC03, after the byte proof): `src/analysis/brief_adherence.cpp` becomes
   `src/analysis/adherence/brief_parse.cpp`, `adherence_instrument.cpp`, `attribute_verdicts.cpp` (plus a private
   `adherence_util.h` only if a helper is shared); include graph before/after from dep-graph; behaviour proven by the
   adherence tests, the evidence entries that call these functions and the baseline record (program bytes may differ
   after this step because code moves between objects; that difference is expected and recorded).
8. Timing (AC03 measured timing, FR-012): not before Sat Dec 12 23:59 EST; recorded as "pending (paid window)" with
   the planned command (`mg_repo_check timing-summary` on MG-1008 samples in a quiet window).

## Technical Context

**Language/Version**: CMake 3.25+ (targets, `-P` checks), C++20 (moved sources, unchanged content except includes and
the brief_adherence split)
**Primary Dependencies**: CMake, Ninja, MSVC (Windows of record); mg_repo_check dep-graph (MG-1006); repro manifest
(MG-1012); repeatable baseline (MG-1009)
**Storage**: evidence in the feature folder; binaries copied to `C:\GIT\MidiGenesis-tmp\mg-1028-1030-split\`
**Testing**: CTest targeted runs through the test token; before/after comparisons
**Target Platform**: Windows x64 of record; CMake changes portable (Linux/macOS CI build the same lists)
**Project Type**: native C++ application, build-structure refactor
**Performance Goals**: no build-time regression; measured only in a quiet window (FR-012)
**Constraints**: byte-equal programs for steps 3-6; MG-1018 embed paths untouched; Qt-free closure unchanged; no read
of `out/r6-evidence`, `out/r6-holdout`, the freeze worktree or the bin-root; no edit of frozen records
**Scale/Scope**: 4 build units, about 36 moved sources (analysis 20, ai 22 minus blockers), about 40 path consumers,
2 new checks, 1 file split into 3
**Unknowns**: none (research.md R1-R8)

## Constitution Check

- I Native toolchains: MSVC + CMake presets; no new tool; byte-equal programs on the Windows build of record. PASS
- II Local-first, deterministic core: mg_core stays Qt-free and network-free (existing configure-time closure check
  and governance.qt_free_core run unchanged); deterministic outputs proven by the baseline record. PASS
- III Modular engines: subsystems become named units without behaviour change; dependency edges recorded and
  ratcheted. PASS
- IV MIDI correctness: midi sources do not move and their content is untouched; SMF goldens run. PASS
- V Test-first: both checks land and pass before the split; planted negatives for each; byte proof before the
  cohesion split. PASS
- VI Honest quality: the timing row is "pending", never estimated; any byte difference is listed with its cause. PASS
- VII Provenance: history and frozen records untouched; moves recorded in a move map. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1029-mg-1029-product-target-split-moves-analysis/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md, analyze.md
├── contracts/checks.md
└── evidence/ (move-map.tsv, blockers.tsv, consumers.tsv, commands-before/after.txt, members-before/after.txt,
    repro-compare.txt, baseline-before/after, include-graph-before/after, timing-pending.md, test logs)
```

### Source Code (repository root)

```text
src/CMakeLists.txt                    S6: four OBJECT libraries, mg_core member order kept
src/analysis/{album,stats,listening,adherence}/   moved sources (+ 3 split units)
src/ai/{provider,consent,keys}/       moved sources
tests/governance/r8/module_edges.cmake, module-edges.tsv          (new)
tests/governance/r8/source_paths.cmake, source-paths-allow.tsv    (new)
tests/repo_check/batches/r8-g7.cmake  (rows appended)
path consumers in cmake/, tools/, tests/, scripts/, .github/      (updated references only)
```

**Structure Decision**: object libraries aggregated into the existing static mg_core (not separate static
libraries), because the measured subsystem graph has cycles (R1) and separate archives would change link resolution.

## Complexity Tracking

| Item | Why needed | Simpler alternative rejected because |
|---|---|---|
| Recorded edge table (ratchet) instead of enforced layering | Current graph has cycles | Breaking cycles changes code, not a mechanical move |
