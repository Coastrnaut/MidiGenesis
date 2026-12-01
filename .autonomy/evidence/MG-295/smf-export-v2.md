# MG-295: SMF export version 2 (owner decision 2026-12-01: "Fix both, versioned")

Cause: two observed REAPER 7.86 findings on version 1 exports (`.autonomy/evidence/MG-104/reaper-20261201T2020Z/`).
1. Stems took the song title as their REAPER track name.
2. Same-key overlapping notes were shortened by REAPER.

Fix (commit 884a10d5):
- Version 2 resolves same-key overlaps in the written file only: the earlier note ends one tick before the restart.
  Note count is preserved and the stored composition is unchanged.
- Stem and per-track files name their tempo track after the part.
- `stems.json`: `version` 2 and `smf_export_version` 2.

Changed fixtures and expectations (and why):
- `tests/unit/test_production_midi.cpp`:
  - stems.json version 1 -> 2 (format version bump);
  - a stem's tempo track equals the song's except its track name (part naming).
- `tests/oracles/smf_reader_independent.py`:
  - accepts versions 1 and 2;
  - for version 2 it checks the part-named tempo track, zero same-key overlaps, and written notes equal to the project
    notes resolved by the rule (derived independently from the written rule).
- No stems.json or bundle manifest hash was pinned as a fixture; those hashes are computed at export time.
- Production song hashes of the sample exports changed only where overlaps existed. Stems all changed because of
  their names:
  - prod-synthwave-default song 153a5330... -> 1aed096b...;
  - keyswitch-lanes song d06ddb26... -> 9b04d127...;
  - cc-basic song 0d686f35... -> 152aeff4...;
  - jazz-user-map song b577ceeb... -> 5dc16bb6....

Historical fixtures preserved:
- The round-1 baseline, regression library and comparative-benchmark fingerprints keep version 1 explicitly.
- `compositionToSmf(c, SmfExportVersion::V1)` reproduces the old bytes. For example, `reproduce()` reads a manifest
  without `midiExportVersion` as version 1.

Tests:
- Written first; red log in `smf-export-v2/red-phase-build.log`: C3083/C2039, the version API not declared.
- New `test_smf_export_v2`.
- Targeted Release suite 204/204 (`smf-export-v2/ctest-release-targeted.log`).

REAPER re-import of the version 2 exports: `.autonomy/evidence/MG-104/reaper-20261201T2140Z/`. All 41 files agree;
both findings are gone.
