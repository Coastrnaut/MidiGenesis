# Implementation Plan: MG-1112 Generated outputs out of docs/ (F43-A)

**Branch**: `round8/specs-wave5` (design); implementation on a Round 8 group branch after the experiments end | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

Move every generator's output out of `docs/` and remove the 164 R15 files (plus the ledger views when amendment (b)
is recorded) from `docs/`, with byte-identical regeneration at the new paths and no live reader of an old path.

1. Inventory (T-phase 1): rebuild the R15 list on the implementation base with the count-record rule (generated
   marker in the first 10 lines) and the writer search of [research.md](research.md) R1; one move row per file
   ([data-model.md](data-model.md)) in `move-table.tsv` inside this spec folder.
2. Generators:
   - `cmake/regen_generated.cmake` and `cmake/goldens_update.cmake` (`catalogs` class): the command catalog, the
     studio action audit, the parity map/report and the evidence-release `cli.md` are written under
     `tests/resources/generated/cli/` (read by their staleness checks) instead of `docs/lab/reference/cli/` and
     `docs/lab/engineering/rounds/round6/evidence-release/`.
   - `tools/evidence/cards.cpp` (`mg_evidence` metric cards): writes the 124 cards to `<build>/generated/metric-cards/`
     on demand; `tests/r6/metric_cards/metric_cards_check.cpp` and `tests/cli/studio/metric_card/r6_metric_cards_results.cmake`
     read the build path or a `tests/r6/metric_cards/golden/` copy only for the cards they compare.
   - Remaining R15 writers (reference, catalog, release, security, UX, benchmark views; one each per research R1):
     the same rule, read -> `tests/resources/generated/<area>/`, unread -> build tree.
   - `tools/ledger/generated.cpp` (`kEvidenceRel`, `kOwnerReviewRel`) and `tools/ledger/premerge.cpp`: only if
     amendment (b) is recorded; then both views move to the amended path and `governance.owner_review` reads there.
3. Readers: repoint every reader found by `git grep` and the MG-1018 read trace; delete the old files in the same
   commit (`git rm`).
4. Proof: byte-identity script step (quickstart) over the move table; recount; documentation-count negative fixture.

## Technical Context

**Language/Version**: C++20 tools, CMake 3.25 scripts | **Primary Dependencies**: mg_repo_check, mg_ledger,
mg_evidence, mg_core_tests | **Storage**: tracked files and the build tree | **Testing**: `governance.owner_review`,
the `generated-staleness` label set (`governance.generated_staleness_labels`), metric-card checks
(`tests/r6/metric_cards`), `governance.r8_docs_count_selftest` (negative), new `governance.r8_generated_out_of_docs`
**Target Platform**: Windows x64 record; Linux and macOS CI | **Constraints**: Windows outputs byte-identical; no
provider; never the frozen bin-root or freeze worktree; no record rewrites | **Scale/Scope**: 164 files + 2 views,
about 4-6 h (split by area under cycle-time rule 7 if over 3 h per area)

## Constitution Check

| Principle | Status |
|-----------|--------|
| I Native toolchains (CMake scripts portable, no shell) | PASS |
| II Offline, deterministic core (no change to mg_core behaviour; generators offline) | PASS |
| V Test-first evidence (byte-identity table, recount, negative fixture before deletion) | PASS |
| VI Honest counting (residual named, no disguised prose) | PASS |
| VII Provenance (records unchanged; old paths resolvable from git objects) | PASS |
| CLAUDE.md header paragraph (ledger view paths) | PASS by FR-005: unchanged unless amendment (b) is recorded |

Post-design: PASS.

## Project Structure

```text
cmake/regen_generated.cmake, cmake/goldens_update.cmake
tools/evidence/cards.cpp, tools/ledger/generated.cpp, tools/ledger/premerge.cpp (amendment (b) only)
tools/repo_check/checks/ (new generated_out_of_docs check), tests/governance/CMakeLists.txt
tests/resources/generated/** (new), tests/r6/metric_cards/**, tests/cli/studio/metric_card/**
docs/** (164 R15 files removed)
specs/1112-mg-1112-generated-outputs-out-of-docs/move-table.tsv (evidence)
```

## Complexity Tracking

None. Area split (cli catalogs; metric cards; remaining views; ledger views) is allowed by cycle-time rule 7.
