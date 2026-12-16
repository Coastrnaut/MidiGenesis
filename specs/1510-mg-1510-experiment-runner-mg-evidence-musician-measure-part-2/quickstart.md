# Quickstart: MG-1510

Deferred to the final test run.

1. `ctest --preset agent-ninja-release -R "^evidence\.harmonise_"`: both pass.
2. `mg_evidence harmonise-compare --song <song>.mid --melody-track 1 --out <new folder>`: a table in `report.json`, two or
   three MIDI files.
3. Load two of the files in the studio's A/B playback and loop the same bars.
