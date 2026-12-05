# Contract: file-format oracle command lines (MG-861)

Exit codes for all programs: 0 agreement, 1 mismatch or failure (unreadable or malformed input included), 2 usage.

| Program | Arguments | Success line | Failure lines |
|---|---|---|---|
| mg_oracle_smf | `EXPORT_DIR [--project F.mgproj] [--lanes L.json]` | `production ok: files=F notes=N keyswitches=K lane_events=L mismatches=0` | `MISMATCH <what>: got <repr> want <repr>` ..., `production FAILED: files=.. mismatches=M` or `production FAILED: <reason>` |
| mg_oracle_smf | `--dump FILE.mid` | JSON (Python `json.dumps(indent=1)` form) | `smf dump FAILED: <reason>` (exit 1) |
| mg_oracle_smf | `--self-test` | `smf_reader_selftest: OK (9 corrupt inputs rejected)` | `FAIL <case>` |
| mg_oracle_smf | `--flip-byte FILE OFFSET_FROM_END` | `flipped byte -N of FILE` | message, exit 1 |
| mg_oracle_tempo_map | `FIXTURE [--self-test]` | `tempo_map_oracle: OK cases=C probes=P inverse=I` | `ERROR <case> ...` |
| mg_oracle_visual | `fixture FILE` | `fixture ok: v1 beats=B sections=S onsets=O frames@30=F` | `FAIL: <Type>: <message>` |
| mg_oracle_visual | `av DIR` | `av ok: wav R Hz N frames, P alignment points, onsets=O, frames@30=F` | `FAIL: <Type>: <message>` |
| mg_oracle_visual | `feed DIR` | `alignment ok: frames=F section_cues=S beat_cues=B mismatches=0` | `MISMATCH <msg>` (max 50), `alignment FAILED: mismatches=M` |
| mg_oracle_bundle | `BUNDLE_DIR` | `bundle oracle OK: T tracks, N notes, B.BB BPM, wav S.SSSs` | `bundle oracle FAILED: <msg>` |

CMake drivers:

- `ProductionNegative.cmake` (`-DORACLE -DEXPORT -DPROJECT -DLANES -DWORK`): `production_oracle_negative: OK (6 tampered exports rejected)`.
- `OracleSmfParity.cmake` (`-DSMF -DTEMPO -DVISUAL -DBUNDLE -DBASELINE -DPLANTED -DFIXTURES -DWORK` plus the product
  export paths): `oracle smf parity: N/N cases`.
