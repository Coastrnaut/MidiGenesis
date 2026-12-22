# Research: MG-1832

## R1 What is on main
- Decision: the product meets the acceptance text already; the gap is a check under the ledger test name that covers
  a second machine (archive alone, source removed), every branch head, and the missing-version case.
- Evidence: archive.cpp:143 and :183-185; archive_import.cpp:158; test_workspace_archive_import slots
  `importEqualsSourceAndLeavesSourcesUnchanged`, `newerSchemaRefused`; test_fault_archive_portability (MG-567).

## R2 Simulating the second machine
- Decision: a fresh temporary tree holding only the archive, the source folder removed, the import into a target in
  that tree; no shared path between export and import.
- Alternatives: a real second machine (not available to CTest); the macOS/Linux CI runs the same test on other
  machines, which is a natural cross-platform check but not a cross-machine one.
