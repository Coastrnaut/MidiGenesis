# Contract: FOLLOW HARMONY <name> RELATIVE (MGL 1, additive)

Grammar: `follow_mode = 'SNAP' | 'TRANSPOSE' | 'RELATIVE' ;` (only after an explicit harmony name, as the other modes).
JSON: `"follow": {"kind": "harmony", "target": "<name>", "mode": "relative"}`. Formatter prints ` RELATIVE`.
Compile: realisation of design notes in plan.md; plans without RELATIVE compile byte-identically. Directives rule text names
RELATIVE beside SNAP and TRANSPOSE (an ENGINE track refuses a mode as today).

# Contract: studio adherence chord_fit additions
Per track: `chord_beat_chord_tones`, `chord_beat_changes`, `chord_beat_reason`. Block: `sections`. Every existing field unchanged.
