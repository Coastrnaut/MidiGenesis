# Implementation Plan: A motif that was not searched gets its status and no pairs

**Branch**: `feat/g18-small-faults-2` (MG-5339) | **Date**: 2026-12-29 | **Spec**: [spec.md](spec.md)

## Summary

The function that lists the pairs returns an empty list when the motif's status isn't `searched`.

## Technical Context

C++20, Qt-free core. No new dependency, nothing stored, no network. Testing: the core check of the motif map and the command check of the album.

## Constitution Check

Principles I to V: pass (offline; core without Qt; tests first). Post-design re-check: unchanged, pass.

## Design by FR

| FR | Where | Change |
|---|---|---|
| FR-001 | `src/analysis/album/album_motif_order_links.cpp` (linksOf) | an unsearched motif returns before the loop |
| FR-002 | the same | the check of the status inside the loop goes; the rest stays |

## Project Structure

`specs/5339-mg-5339-unsearched-motif-no-pairs/` (spec, plan, research, contracts/order-links.md, quickstart, tasks, checklists);
`src/analysis/album/album_motif_order_links.cpp`; `include/midigenesis/analysis/album_motif_order_links.h` (comment);
`tests/r6/autonomy/album_motif/album_motif_map_check.cpp`; `tests/cli/studio/album_g146/album_g146_check.cpp`. No data-model.md: the
report's form is MG-1415's.
