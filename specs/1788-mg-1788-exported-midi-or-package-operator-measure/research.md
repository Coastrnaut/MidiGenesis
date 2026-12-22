# Research: MG-1788

## R1 Scope "every export command"
- Decision: the five workspace and studio export commands; the older `midigenesis` CLI is split MG-1788b.
- Rationale: these share the exit table with 7 = refused (studio_core.cpp); the older CLI's table has no 7, so the AC's exit
  would be a new public code there.

## R2 One helper
- Decision: move MG-1520's `missingFolders` and `MadeFolders` (production_midi.cpp:851-878) into core/paths.h.
- Rationale: the production export already creates and cleans folders this way and is tested (MG-1520); reuse keeps one rule.

## R3 Order of checks
- Decision: string checks, inside-workspace/project, existing destination, then create folders, then write.
- Rationale: nothing is created for an export that is refused.

## R4 Planted failure
- Decision: studio commands use the existing host export fault (`exportFaults.outputSave`); ws export uses a read-only folder
  in the parent chain, so creation of the deepest folder fails after the outer ones were made.
