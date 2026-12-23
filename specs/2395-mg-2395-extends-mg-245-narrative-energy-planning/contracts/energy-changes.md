# Contract: `analyze --energy-changes` and the register text

- JSON: `"energy_changes": [{"from": "verse", "to": "chorus", "planned": 0.4, "measured": 0.31, "difference": -0.09}, ...]`; null for unknown; an empty array with fewer than two sections; values rounded to 3 decimals.
- With the flag, `"energy_plan_flat": true|false` is added beside it (true when every planned change is 0).
- Without the flag neither key is added.
- Register text per section: "<label> (bar N): low L, high H, mean M, change +C[, register raised (+C)]"; "register none" for a section without pitched notes.
- MusicXML: a mixed chord writes `<articulations>` on each note that has a mark.
