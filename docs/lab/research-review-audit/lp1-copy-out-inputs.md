# LP1 listening packet: copy-out inputs (MG-1140 quickstart step 6)

Received from the lead 2026-12-10 (EST). Research has not run anything yet. Nothing has been run from `<BIN>` or from the slot.

| Field | Value |
|---|---|
| `<B>` | round8/specs-mg1140 |
| `<C>` | 1b9912f4d (final; amendment 001 = rulings §125, 7ce5a9cc2) |
| `<BIN>` | C:/GIT/MidiGenesis-bin/lp1-1b9912f4d (robocopy /E /XF *.pdb /XD Testing) |
| Manifest | C:/GIT/MidiGenesis-bin/lp1-1b9912f4d.manifest, sha256 323707a79490e6ed6d50cfb366e7e09903e408b3f14735f3e3dec758313f7470 (check MATCH, 56 files, Qt 6.11.1) |
| FluidSynth | %LOCALAPPDATA%/MidiGenesis/third_party/fluidsynth/2.6.3/.../bin/libfluidsynth-3.dll, sha256 4a7b99879f5166d792f02060b8d9b4d4912ada2042c3698b99a9597ac8c53fb2 |
| SoundFont | FluidR3_GM.sf2 (3.1-5.3), sha256 74594e8f4250680adf590507a306655a299935343583256f3b722c48a1bc1cb0 (approved entry, MIT, owner 2026-11-30) |
| MG-294 approval manifest | %LOCALAPPDATA%/MidiGenesis/third_party/soundfonts.json, sha256 c483b7ba394db35ed225a924f29c66aec4643b35930a19e8cbe087f43406efc5 |

## Next (research, in a quiet stretch; the paid lanes keep priority)

1. Re-check the manifest sha256 and `repro_manifest` MODE=check before the first run.
2. Write lp-config.json with `renderer` = `fluidsynth_library` (the path above) and the three hashes.
3. Run `listen packet` from `<BIN>`, with the key under MidiGenesis-out/listening/LP1/.
4. Run `mg_evidence listening-check`. It must exit 0, and provenance.json must name `<B>`, `<C>`, the manifest sha256 and the label "exploratory listening; round8 build, not main".
5. Commit only the hashes.
