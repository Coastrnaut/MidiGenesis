# Data model: MG-968

- **Conversion record** per old file (as MG-967): old/new path, CTest name(s), guard old/new, subject, allow-lists,
  declared assertion count, evidence files, state pending -> converted-with-proof -> old deleted.
- **Dump line** (piano-roll): drums `note\tgmName\tlaneLabel\tpercussionChannel`; keyboard `pitch convention label black`.
- **Journey record**: schema mg.round5.journey/1; fields evidence_class, mock, counts_as_real, steps[] (number, name,
  stage, surface, actor, provider{mock}, refused code), stages[]; canonical text per research R1.
- **Adversarial fixture line**: `{"name", "line", "expect": {"protocol_error": code} | {"tool_error": "mcp.code"} | {"ok": true}}`.
- **Planted inputs**: dump files with one wrong value (written at run time), mutated journey records (built at run time
  from the committed oracles), the buffering stand-in program.
