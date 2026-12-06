# Implementation Plan: MG-732 parity follow-ups (export originality screen, consent store, audit rows)

**Branch**: `feat/mg-887-893-amend1206b` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

US1: `studio export --format package --originality-screen` sets `BundleOptions.originalityScreen` exactly as the studio
window (MainWindow::exportBundleTo, no reference sources, no compose request in a workspace revision). With it the CLI
and the window write the same bundle, so `export` moves from divergent to seam in the parity map (golden case, script
fixture param, IA items actionExportBundle and "QFileDialog:Export production bundle into" become seam). US3: the parity
map gains an optional `audit_reason` per IA entry; the map check fails on a disagreement row without one and on a stale
one, the report section shows the reason, and two planted maps prove both failures. The TakeReviewDialog row is wrong in
the audit map (the dialog keeps a recorded MIDI take, it stages no proposal) and is corrected to `none:playback`, as
actionRecord. US2 (single consent store) is parked: lead decision, proposed split id MG-896 (first named MG-893b).

## Technical Context

**Language/Version**: C++20 (MSVC), CMake 3.25+ scripts
**Primary Dependencies**: mg_core (export, analysis), mg_studio_cli; Qt only in the GUI (unchanged)
**Storage**: files (parity-map.json, coverage-map.json, generated reports)
**Testing**: CTest: cli.r6_studio_export_originality (new), cli.r6_parity_golden, governance.r6_cli_parity,
governance.r6_cli_parity_planted, cli.r6_parity_execute, cli.r6_studio_repeat_identity, governance/docs
r6_studio_action_audit, the studio catalog/docs freshness tests
**Target Platform**: Windows x64
**Project Type**: CLI + desktop app (single repo)
**Performance Goals**: none new (one more bundle file)
**Constraints**: offline; Qt-free core; existing outputs without the option byte-identical (FR-002)
**Scale/Scope**: 1 option, 1 map field, 11 audit rows

## Constitution Check

- Qt-free core: no core change; CLI code is in mg_studio_cli (Qt-free). PASS
- Offline default, consent: no provider contact; the consent store is not changed (parked, conservative). PASS
- No fabricated evidence: the parity check is a verification by construction, never claim support. PASS
- Spec Kit and tests per feature: yes. PASS

## Project Structure

```text
src/cli/studio_album_export.cpp      # option, usage error, catalog param + example
src/cli/studio_core.cpp              # kFlags "originality-screen" -> params.originality_screen
tests/cli/studio/parity/parity_check.cpp     # export golden case, audit_reason defects, planted cases, report column
tests/cli/studio/parity/scripts/export.jsonl # originality_screen param
tests/cli/studio/export/r6_studio_export_originality.cmake  # new CLI test
tests/cli/CMakeLists.txt             # registration
docs/lab/reference/cli/parity-map.json       # export seam, IA seam items, audit_reason on 10 rows
tests/cli/studio/audit/coverage-map.json     # TakeReviewDialog -> none:playback
docs/lab/reference/cli/{parity-report.md, command-catalog.md, cli.md, studio-action-audit.*}  # regenerated
```

**Structure Decision**: existing files only, plus one test script.

## Complexity Tracking

None.
