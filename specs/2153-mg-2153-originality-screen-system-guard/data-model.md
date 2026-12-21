# Data model: MG-2153

- GuardReference {label (1..128 bytes, unique), fileBytes (may be empty), score (Composition), title, facts[]}; derived fileSha256, blockSha256 per non-drum track with notes.
- BriefShape {bpm, meterNumerator, meterDenominator, bars, sections[] (labels), roles[] (role names)}.
- GuardContent {kind: system_text | user_turn | tool_description | song_facts | snapshot | tool_result, place, text, snapshot? (Composition), replayConfirmed (tool_result only)}.
- Finding {check: 9a | 9b | overlap, reason, kind?, place?, reference?, detail}.
- Report (schema midigenesis.reference_guard/1): statement, references [labels], check blocks {pass, findings[]}, coincidences[] (gen_replay_coincidence), overlap {fired, outcome, threshold}, pass.
