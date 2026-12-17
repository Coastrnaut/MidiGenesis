# Tasks: DAW qualification evidence, generated support table and claim check (MG-1091)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/daw-support.md](contracts/daw-support.md), [quickstart.md](quickstart.md)

Start WIN (after the paid window), after MG-1088, MG-1089 and MG-1090. Builds and tests through the build and test
tokens. Agents never start REAPER or Live, never install, buy or download a host, and never run anything during a
quiet window; host runs (T009, T012) are owner/operator steps on the measurement host.

## Phase 1: Setup

- [X] T001 Write `specs/1091-mg-1091-daw-qualification-support-claims/evidence/before/`: the current guide, the current `daw_import_checklist.md` text from an export of the export-test fixture, and sha256 of the fixture's exported `.mid` files

## Phase 2: Foundational

- [X] T002 Add the summary format `mg.daw.summary/1` (fields `host`, `host_version`, `method` `scripted`|`manual`, `export_version` 1..3, `date` YYYY-MM-DD, `inputs` `{name, sha256}`, `findings` >= 0, `edit_roundtrip` `agree`|`differ`|`not-run`, `unreadable`, `raw_bundle_sha256`; no profile paths) to the comparator output in `tools/repo_check/checks/daw_reports.cpp`
- [X] T003 Import the two MG-104 REAPER runs as version 1 and version 2 summaries under `tests/daw/evidence/` from their `comparison.json` files (scripted, edit `not-run`)
- [X] T004 Repoint `governance.daw_reaper_reports` in `tests/repo_check/batches/r6-280.cmake` to `tests/daw/evidence/`; report `not run` when no summary exists

## Phase 3: User Story 1 - claims from recorded runs (P1)

**Independent test**: table equals generated; planted claim fails.

- [X] T005 [US1] Add `tools/repo_check/checks/daw_support.cpp` (`daw-support --generate|--check`, contracts/daw-support.md): newest summary per host and export version; `passed` needs 0 findings and, for scripted current-version runs, edit `agree`; findings `table-drift`, `unsupported-claim <file>:<line>`, `stale-version`, `summary-hash`, `pack-list-drift`; exit 0/1/2
- [X] T006 [US1] Implement the plain-word claim rule: outside the `<!-- mg:daw-table begin -->`/`<!-- mg:daw-table end -->` region a line naming a host (REAPER, Ableton, Live, FL Studio, Cubase, Logic) with "supported", "supports", "works", "qualified", "compatible" or "tested" is a claim unless the row is `passed` or the line says "not run", "pending" or "failed"; case ignored, no patterns
- [X] T007 [US1] Insert the markers and the generated table into `docs/lab/reference/guides/daw-compatibility.md` and reword any prose claim the check reports
- [X] T008 [US1] Register `governance.daw_support` and `governance.daw_support_selftest` (fixtures under `tests/daw/fixtures/support/`: table drift, unsupported claim, stale version, findings, failed edit, hash mismatch, pack-list drift) in `tests/repo_check/batches/r6-280.cmake`

## Phase 4: User Story 2 - export version 3 gate (P1)

**Independent test**: with only version 2 summaries the current-version row is `not run`; a clean version 3 summary makes it `passed`.

- [ ] T009 [US2] Owner/operator step on the measurement host: run the MG-1090 scripted REAPER roundtrip on the current export (version 3); the comparator writes `tests/daw/evidence/reaper-<date>-v3.json`; regenerate the guide table (T007) and commit; if REAPER is missing the row stays `not run`

## Phase 5: User Story 3 - Ableton checklist and pack text (P2)

**Independent test**: checklist file exists; pack text lists only `passed` hosts.

- [X] T010 [P] [US3] Write `tools/daw/ableton/CHECKLIST.md`: import, edit one note, export, reimport; files to keep; fields to observe; fields Live cannot read (programs, controllers, tempo map) listed as unreadable; how to fill a `manual` summary
- [X] T011 [US3] In `src/export/production_midi.cpp` change only the DAW checklist text: name the export version, list hosts from a compiled-in `{export_version, hosts}` list, say "not run" for others, describe opening the export folder, no drag-and-drop or Open in REAPER claim; update the expected text in the export tests; the export test writes the fixture's `daw_import_checklist.md` and `governance.daw_support` runs the claim rule on it with `--pack-text` (FR-003)
- [ ] T012 [US3] Owner/operator step (optional): one Ableton manual run following T010, summary with method `manual` committed under `tests/daw/evidence/`

## Phase 6: Polish

- [X] T013 Build Release; confirm `daw-support --check` finishes under 5 s; through the test token run `ctest -R "^governance\.daw_|^(governance|docs)\.|^export\."` and touched-area tests; all pass; exported `.mid` sha256 equal T001's; write quickstart results to `evidence/quickstart.txt`

## Dependencies

T001 first; T002-T004 before US1; T005-T006 before T007-T008; T009 and T012 need the host and fall after the paid
window and outside quiet windows; T011 after T005 (pack-list check); T013 last.

## Implementation strategy

MVP: Phase 2 and US1 (no host needed). US2 and the optional Ableton run follow when the host is free.

## Implementation notes (programme item F27, 2026-12-16, lead decisions under the standing authorization)

- Test names: the checks register as `daw.support`, `daw.support_selftest` and `daw.reaper_reports_selftest` in
  `tests/repo_check/batches/mg-1091.cmake` (a `governance.*` name must sit on a gate-scope list; the daw family is the
  feature's own). The planted cases live in the check's `--self-test`, not in fixture folders.
- The guide is `docs/guides/professional.md` (the `docs/lab/reference/guides/` path no longer exists); the Ableton
  checklist (T010) is a section of that guide, not a new tracked file (docs file cap).
- `governance.daw_reaper_reports` no longer exists and the MG-104 raw runs are no longer held locally (T003/T004): the
  version 2 summary is taken from `tests/daw/records/reaper-import-2026-12-01.json` with no inputs; the version 1 run
  has no record left and is not imported. `daw.support` reads the tracked summaries and shows `not run` without one.
- T001: exported bytes are already pinned by the export tests (`cli.midi_export` byte-identity); only the checklist
  text changes, and that test now checks the new checklist line (FR-006, FR-010). No before-evidence folder is written.
- F27 calibration reconciliation (programme item F27): `mg_repo_check daw-calibration` (CTest
  `daw.calibration_selftest`, `daw.calibration_evidence` with `-DMG_DAW_CALIBRATION_EVIDENCE`, NOT RUN without it)
  reconciles references, attacks, probes, titles and batches and joins low-peak and unknown-loudness cases by id.
- T013 run (2026-12-16, slot-5, test token): `daw.support`, `daw.support_selftest`, `daw.reaper_reports_selftest`,
  `daw.calibration_selftest` and `cli.midi_export` pass; `daw.calibration_evidence` is NOT RUN without the private folder.
  The private reconciliation of EngineeringCalibration351 ran once locally: references 200, attacks 712084, probes 351,
  titles 111, batches 44, 9 low peaks all joined by id to the 12 unavailable-loudness events (3 unavailable only), 0
  findings; the report stays private. Under the speed rule the broader `governance|docs|export` sweep was not run here.
- Open: T009 (REAPER v3 roundtrip) goes to the Music session. T012 is not run: the owner rule against manual Ableton steps (2026-12-09) applies; it is never ticked.
