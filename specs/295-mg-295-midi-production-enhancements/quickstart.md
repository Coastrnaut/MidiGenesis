# Quickstart: MG-295 validation

Prerequisites: configured `windows-msvc` preset, Python 3.10+.

```powershell
cmake --build --preset windows-msvc-release
ctest --preset windows-msvc-release -R "production_midi|midi_export|smf_reader"
```

Expected: unit, core check, CLI cases and `oracle.production_midi` pass; the oracle prints
`production ok: files=<n> notes=<k> keyswitches=<s> lane_events=<e> mismatches=0`.

Manual export (see [contracts/midi-export-cli.md](contracts/midi-export-cli.md)):

```powershell
midigenesis generate --preset synthwave --seed 295 --out piece.mid --project piece.mgproj
midigenesis midi-export piece.mgproj --dir out --name piece --articulations keyswitch-basic --lanes tests\fixtures\production\lanes_expression.json
python -I tests\oracles\smf_reader_independent.py out\piece
```

Core-only: `cmake --preset windows-msvc-core`, `cmake --build --preset windows-msvc-core-debug`,
`ctest --preset windows-msvc-core-debug -R "production_midi|midi_export"`.

DAW import (human only): follow `docs/production/daw-import-checklist.md` with the samples in
`%USERPROFILE%\Documents\MidiGenesis\MG-295-daw-samples`; record the result in
`.autonomy/evidence/MG-295/daw-import-record.json` (stays `pending_human_validation` until the owner checks).
