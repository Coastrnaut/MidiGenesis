# Research: MG-2114

## R1 Guard
- Decision: `platform::NamedProcessLock` per output folder (include/midigenesis/core/platform.h:353).
- Rationale: already cross-platform, released when the process ends (crash safe), no file left in the export folder.
- Alternatives considered: a lock file inside the export folder (left behind after a crash, appears in bundle listings).

## R2 Placement
- Decision: `platform::placeNewFile` for new files (MG-1282 exclusive rename or hard link).
- Rationale: closes the gap between "exists?" and "write" for any writer, guarded or not.
- On a disk without exclusive rename: today's replace under the guard, reported as `"placed": "replace"`.

## R3 Refuse or wait
- Decision: refuse at once (clarification); exit 7 as the exit table already names "busy".

## R4 Planted fault
- Decision: in the test only (`wrong-guard-name`); the only new switch is the test-only `occupyBeforePlace` beside the existing
  `ExportFaults` switches.
