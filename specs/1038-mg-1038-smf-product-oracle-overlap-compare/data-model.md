# Data model: MG-1038

- **Export case**: name, composition built in code (tracks: name, channel, program, notes, controls), expected
  report lines, expected oracle tuples or dump.
- **Product note line**: `track <name> pitch <p> onset <o> duration <d> velocity <v>` (480 PPQ, exact).
- **Warning line**: `warning <code> tick <t>` (source tick).
- **Refusal line**: `refused: <code>: <message ending " at offset N">`.
- **Offset difference row** (`expected/offsets.txt`): fixture, oracle result, product result, reason.
- **Flag mapping**: `unmatched_off` = `import.unmatched_note_off`; `unclosed_note` = `import.dangling_note_on`.
