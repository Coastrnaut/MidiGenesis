# Research: MG-1029

## R1 Measured subsystem graph

- Decision: record the current direct-include edges between product subsystems (measured at base with a scan of
  `#include <midigenesis/<x>/...>` / `"midigenesis/<x>/..."` in `src/<s>/**` and `include/midigenesis/<s>/**`) in
  `tests/governance/r8/module-edges.tsv`; the check fails on any new edge. Cycles found at planning time (2026-12-09
  scan, direct edges only): analysis<->export, analysis<->generators, analysis<->theory, workspace<->orchestration,
  timeline<->orchestration, plus longer loops through midi->orchestration and midi->generators. The authoritative
  list is the table generated in tasks T007. They are recorded
  and listed as later work (cycle breaking is a code change, not a move).
- Rationale: R8F09 asks for stable target dependency rules (B01); a ratchet gives them now without behaviour change.
- Alternatives: separate static libraries linked in a strict order (rejected: impossible with cycles and risks
  dropped objects); MG-1006 dep-graph per header (rejected for the check: needs a configured build; kept for the AC03
  graph evidence).

## R2 Object libraries and member order

- Decision: `add_library(mg_<m> OBJECT ...)` for analysis, midi, export, ai with mg_core's include folders,
  definitions, compile features and `mg_apply_flags`; mg_core's source list is built in the old module order with
  `$<TARGET_OBJECTS:mg_<m>>` at that module's position; each module's sources sorted by file name (the old flat glob
  order), so subfolders do not reorder members. The archive member list (`lib /list` on MSVC, `ar t` elsewhere) is
  compared before/after with folder parts stripped. If CMake does not keep the generator-expression position in the
  archive command, the fallback is to stop before the moves and report the member order difference together with the
  program comparison result (the programs may still be equal); compiling the same files twice (once in mg_core, once
  in a named unit) is rejected.
- Rationale: one archive with the same members keeps link resolution and static initialisation identical.
- Alternatives: INTERFACE mg_core over separate static libraries (rejected, R1).

## R3 Byte-equality method

- Decision: the default flags already contain `/Brepro`; copy the product executables (built from `src/`: midigenesis,
  midigenesis_mcp, midigenesis_studio_core, midigenesis_ws and the Qt studio when built in the slot) out of the build
  folder before and after; `cmake -DMODE=write` then `MODE=compare` of `cmake/repro_manifest.cmake` (MG-1012). Also
  `ninja -t commands` normalised (unit folder, moved paths). Source paths do not enter Release objects (no `__FILE__`
  or `source_location` in src/include; checked 2026-12-09).
- Rationale: G3 used normalised `ninja -t commands` for MG-1014; the manifest adds a program-level proof.

## R4 Path consumers and blockers

- Decision: search the tracked tree (`git grep`, `out/` excluded) for (a) literal `src/(analysis|ai)/<file>`
  references, (b) globs and folder scans over `src/analysis` or `src/ai` (for example
  `tests/r6/stats/r7/no_std_distributions.cmake` globs `src/analysis/experiment_stats*`; a glob that would match
  nothing after the move silently weakens a test), (c) product string literals naming a source path. Classify each:
  consumer (update), planted (allow list), history (docs/specs/ledger, untouched), blocker (file does not move).
  Blockers known at planning: seam contract code files (`metric_seam.cpp`, `metric_families.h`, `metric_interval.cpp`,
  `metric_pitch.cpp`, `key_estimate.cpp`: docs/lab/engineering/rounds/round6/contracts/seam-metrics.frozen.json and
  tests/r6/seams/seam_contract_frozen.cmake), construct-level frozen sources (`transform_suite.cpp`,
  `transform_suite_constructs.cpp`), corpus single-reader list (`corpus*.cpp`, `corpus_util.h`), generator
  independence pin (`critique_set.cpp`), product text naming the path (`calibration.cpp`, `metric_registry.cpp`,
  `metric_relations_data.cpp`). The move map therefore keeps the metric, corpus, transform and critique families
  flat and moves only clusters without blockers.
- Rationale: FR-006/FR-007; AC06 "no unannounced breaking rename".

## R5 Capability folders

- Decision: analysis: `album/` (4), `stats/` (10), `listening/` (5), `adherence/` (structure_adherence + the 3 split
  units); ai: `provider/` (14), `consent/` (5), `keys/` (3); ai.cpp and smoke_evidence.cpp stay at the ai root;
  midi and export flat (threshold: more than 20 sources). Public headers do not move.
- Rationale: clusters by file-name family and call use; each 3-14 files; no blocker inside a moved cluster.
- Alternatives: moving every analysis file (rejected: blockers split families and would need frozen-record edits).

## R6 Stale-path check

- Decision: `tests/governance/r8/source_paths.cmake` scans the active folders (spec Clarification 3) for literal
  paths and glob patterns under `src/analysis`, `src/ai`, `src/midi`, `src/export`; a literal must exist, a glob must
  match at least one file; exceptions only from `source-paths-allow.tsv` (`file<TAB>reference<TAB>reason`, reviewed
  rows for planted paths such as `src/analysis/x.cpp` in holdout_sealed.cpp's self-test). Folder scans without a
  file part are listed in evidence/consumers.tsv and reviewed by hand (each made recursive or confirmed).

## R7 Brief adherence split

- Decision: three units by the file's own sections: lines 1-340 (brief parsing: keyFromText, meterFromText, ...,
  adherenceBriefFromJson/Mgl/Text, briefAdherenceJson), 341-913 (MG-668 adherence instrument), 914-1238 (MG-923
  attribute verdicts). Helpers used by more than one unit (for example a lower-case helper) go to a private header
  in `src/analysis/adherence/`; duplicates are not created.
- Rationale: three clear responsibilities with separate callers (CLI, evidence entries).

## R8 Timing

- Decision: no timing before the paid window closes; then MG-1008 samples (same host, preset, jobs) before/after
  compared with `timing-summary` (MG-1009). Until then evidence/timing-pending.md names the command and the reason.
