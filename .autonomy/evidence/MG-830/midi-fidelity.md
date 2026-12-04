# MG-830 (R6-254) MIDI fidelity: markers, key changes and one export report

Closes RP-178 F3-01 (markers dropped on import), F3-02 (key changes and keys off track 0 dropped; later `mg:key` texts
ignored) and F3-04 (export report only in the legacy bundle). Spec: specs/830-mg-830-midi-fidelity-markers-key-changes-and-one-export/.

Revision: branch feat/mg-830-midi-fidelity, merge of main ebb969301 at a439289dd (slot-5). Offline, 0 USD, no provider.

## Commands and results

| Step | Command | Exit | Result | Log (sha256) |
|---|---|---|---|---|
| configure | `cmake --preset windows-msvc` | 0 | | |
| build | `cmake --build --preset windows-msvc-release -j 8` (below-normal) | 0 | 0 errors | build-release-final.log `5bf8ea6aced40f856532c50707867cef42759205ab32e3c5c4add37d757f3ab9` |
| count check | `ctest --preset windows-msvc-release -N -R "^(core\.r6_smf_import_markers\|core\.r6_smf_import_key_changes\|cli\.r6_export_report_every_path\|unit\.r6_mcp_export_report)$"` | 0 | Total Tests: 4 | count-check.log `d6eea468a9260439a4e61d390c1cbd245e7ae186f40066c08a7ec093a03e4fdf` |
| named tests | same regex, `-j 8 -V` | 0 | 4/4 | named-tests.log `dc64a2d76ca5d64d626d39580b9f61f632faa321f6b1bd425e98cea936300702` |
| full Release | `ctest --preset windows-msvc-release -j 8` (below-normal) | 0 | 1317/1317 | ctest-full-final.log `9d42176906a0f1c3f9f8f74c7a0e619ce7e1e2fafd4ef228dec946501b489f9a` |
| core Release | skipped (B6, the gate covers it) | | | |

After merging main 7e0cd9036 (457c8e04d) the full suite gave 1312/1312. An earlier full run before the last merge of main (at 32a4720ff) gave 1302/1304: `core.project_large_import` (load
timeout, passed alone) and `governance.r6_pin_manifest` (the new clean SMF pin had no class; fixed by a determinism
rule and a regenerated `tests/fixtures/pins-manifest.json`, `update_goldens.py --check-pins` OK).

## Goldens

- `tests/fixtures/mcp/interop/tools.catalog.txt`: export.midi line re-pinned (`update_goldens.py --class mcp`, output
  schema declares the required `export_report`), commit 08af3b63e, trailer `Re-pin-cause: MG-830`.
- `tests/fixtures/pins-manifest.json`: new determinism pin `tests/cmake/r6_export_report_every_path.cmake`
  (clean_major.mgl seed 1, SMF export version 3, e74a9825...498f, pinned from main fed79d96; the writer is unchanged),
  trailer `Re-pin-cause: MG-830`. No existing pin value changed.

## Observed report (overlap fixture, SMF export version 3)

```
midi_rewritten: track 1 'PAD' key 83: note 10 at tick 1920 ends at tick 2879 instead of 3840 before note 11 at tick 2880
midi_key_approximated: key A lydian at bar 1 written as a major key signature (E major, 4 sharps); the exact key is kept in an mg:key text event
export_drop: key_change=1
export_drop: same_pitch_overlap=1
```

Identical on mgl compile, midi-export, ws export (text and `--json` `export_report.lines`), album export, MCP
`export.midi` and `song.export`; `generate --out` (progressive_trance seed 104, A lydian) equals midi-export of its own
project. The clean plan prints nothing and its bytes equal the pin; a refused export keeps exit code 7 and prints nothing.

## Checklists

requirements.md 16/16, build.md 22/22 (0 unchecked).
