# Research: MG-1786

## R1 What is left of AC-2 after MG-1517
- Decision: compare a workspace revision, not a project file, through `studio export --format production --revision`.
- Rationale: MG-1517 compares `.mgproj` routes; the AC names "the same revision", which only the workspace routes have.

## R2 One default instead of two hand-built option sets
- Decision: `exporter::defaultProductionOptions(name, ppq)`.
- Rationale: the window (mainwindow.cpp ~2235) and the headless export (studio_album_export.cpp ~401) build the same options
  by hand; a shared default makes the parity map's seam real and stops drift.
- Alternatives: compare outputs only (rejected: drift would be found late, and the map would stay divergent).

## R3 The planted fault
- Decision: done inside the test (a copy of the headless tree with track 1 removed from song.mid), not a product hook.
- Rationale: the failure mode is a missing conductor track; a product switch is not needed to show the comparison catches it.

## R4 AC-4
- Decision: no product change; add a planted map case to the existing planted test.
- Rationale: parity_check.cpp:274 already reports divergent pairs as known gaps and the counts table keeps them apart.
