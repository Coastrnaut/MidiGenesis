# Data model: RP-215

| Entity | Fields | Rules |
|---|---|---|
| Scope row | song_id, stratum, plan_path, plan_hash ("blob:<git blob>" for dev rows, "sha256:<hex>" for MIDI-lane rows), mid_path, mid_sha256, status | dev rows now; MIDI rows before run |
| Declared section | name, type, start_bar, bars, energy | from SECTION lines |
| Realised bar | bar, onsets, mean_velocity, active_tracks | from the exported MIDI |
| Comparison row | song_id, M1..M4 values and pass/fail, reason | after T6 |

State: protocol `draft` -> `fixed` (research lead commit sha) -> `run` (after T6, log path) -> `reported`.
