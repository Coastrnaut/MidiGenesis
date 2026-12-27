# Implementation Plan: history verify --title never leaves out a broken newest revision

**Branch**: `fix/mg-4168-history-verify-title` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

`history verify --title T` (mg_evidence, MG-2082) keeps only the records whose own title is T. It now also checks every
revision the title's own files name, `pointers/T.json` (revision, prior) and `trusted/T.json` (revision), so a missing,
broken or foreign newest revision fails the check and is named, and `history prov --title T` refuses it. Runs without
`--title` and intact titles keep today's output byte for byte.

## Technical Context

**Language/Version**: C++20, CMake presets (Windows MSVC primary; Linux and macOS development platforms)
**Primary Dependencies**: the mg_evidence tool library (`tools/evidence`, `mg_evidence_lib`), `mg::exper::readJson`
(include/midigenesis/workspace/experiment_io.h); the store layout of MG-3632 (include/midigenesis/workspace/revision_store.h)
**Storage**: read-only: `revisions/<id>.json`, `pointers/<title>.json`, `trusted/<title>.json`
**Testing**: CTest `mg_evidence_history_test` (tests/evidence/history/test_history.cpp): existing modes `tamper`
(`backlog.cap_0484a.ac01_revision_history_tamper_evident`) and `prov` (`evidence.history_prov`), new mode `title`
(`evidence.history_title`)
**Target Platform**: Windows x64 (runs of record), Linux, macOS
**Constraints**: read-only tool; no network, no provider; output schema `mg.evidence.history_verify/1` unchanged

## Constitution Check

- Proportionate, honest verification (V): the check no longer says verified for a history it did not see whole (pass).
- Local-first, offline (II): read-only file checks, no network (pass).
- Provenance (VII): the export refuses a broken history instead of shortening it (pass).
- Historical fixtures: no schema change; outputs for intact titles and untitled runs stay byte-identical (FR-007; pass).
- Qt-free: tools/evidence links no Qt (unchanged; pass).

## Design

| Piece | File | Change |
|-------|------|--------|
| Title anchors | tools/evidence/history.cpp | `titleAnchors(store, title)`: reads `pointers/<title>.json` (`revision`, `prior`) and `trusted/<title>.json` (`revision`) with `mg::exper::readJson`; returns the named ids with their source ("pointers/T.json revision") and the title files that exist but are not JSON objects |
| Verify | tools/evidence/history.cpp `verifyHistory` | with a title, the row ids = the records of that title ∪ the anchor ids, in the map's id order (one sorted list). Anchor id with no record: row (file `<id>.json`, title/kind/parent/status null) with `anchor_missing`. Broken record: its problems plus `anchor`. Record of another title: `title_mismatch` (detail names the title it holds and the source). Unreadable title file: a row whose id is the store-relative path, problem `anchor_unreadable`. Intact rows: unchanged |
| Safe title | tools/evidence/history.cpp `historyCommands` | the verify and prov run lambdas refuse an unsafe title (FR-008) with `EvidenceError(kExitUsage, "evidence.usage.argument", ...)` before any read |
| Prov | tools/evidence/history.cpp `provDocument` | unchanged: it refuses when verify is not verified, before it reads any row (so an anchor row with no record never reaches `all.at`) and before `--out` is written |
| Header | tools/evidence/history.h | the comment names the title anchors |
| Test | tests/evidence/history/test_history.cpp, tests/evidence/CMakeLists.txt | mode `title`, test `evidence.history_title` |

Test regex: `^(evidence\.history_title|evidence\.history_prov|backlog\.cap_0484a\.ac01_revision_history_tamper_evident)$`.

## Project Structure

Only the files in the Design table change; the spec folder holds spec, plan, research, data model, contract,
quickstart, checklists and tasks.

## Complexity Tracking

None.
