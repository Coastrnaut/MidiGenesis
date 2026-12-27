# Research: MG-1639

## R1 Is it already implemented?
- Decision: partly. Assets travel by name (archive.cpp, archive_import.cpp:231-250) and a moved archive without assets
  imports byte-identical (MG-567, `tests/qt/test_fault_archive_portability.cpp`). One asset is imported in
  `test_workspace_archive_import` but the source folder is never moved or deleted, and nothing lists or verifies the
  imported assets afterwards.
- Rationale: the acceptance needs the moved-and-deleted case and a lookup by name.

## R2 Where the fingerprint comes from
- Decision: the `sha256` written per asset in `assets/LICENCES.json` at import (archive_import.cpp, `hashes[...]`).
- Alternatives: re-open the archive (it may be gone after import); store a new record (format change, rejected).

## R3 Test kind
- Decision: QtTest with real SQLite (export needs the SQLite backup engine, as in `test_workspace_archive_import`).
  `QT_QPA_PLATFORM=offscreen`; RUN_SERIAL like its neighbour.
