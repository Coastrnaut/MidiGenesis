# MG-446 Arrangement integration: research notes

Round 3 research note for the arrangement phase gate. One new source (S624) and one registered source (S085) inform
MG-446; both are recorded in docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S624 | W3C, PROV-DM: The PROV Data Model (Recommendation, 2013) | 2.1.1-2.1.3 | Provenance relates entities, activities and agents through generation, derivation and attribution. | Checking who made each version (attribution), which commit produced it (generation) and what it came from (derivation, fork point) proves branch provenance after restart. | Branch-name checks only (rejected). | `core.arrangement_integration` provenance block; `test_arrangement_integration` |
| S085 | MIDI Association, Standard MIDI Files specification (RP-001) | Format 1 files; tempo and time-signature meta events | Format 1 files carry the tempo map and time signatures in the first track. | The exported first track is the conductor (tempo, metre, key, markers, end of track) and carries no notes; end tick and seconds equal the song's. | Checking the in-memory model only (rejected: the bytes must be proven by reading them back). | `core.arrangement_integration` export block; `test_arrangement_integration` |

Decisions without an external source:

- Restart means dropping every in-memory object and reopening the same store (core) or the same on-disk workspace
  (studio); only stored state can be observed afterwards.
- The large fixture timings are printed as measurements, not thresholds.

Limitations:

- The gate is automated; it is not a user study, listening test or DAW import test.
- The panels exercised stay undocked; docking belongs to the studio shell features.
