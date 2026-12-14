# Data model: MG-3592

- **case.json**: `id` (c-01.., a-01.., s-01.., g-01.., ra-035, ra-002), `verb` (create|ask|section_edit|global_change),
  `kind` (success|refusal|ambiguity|cancel|stale|other), `fixture`, `selection` (tracks, begin, end or none), `sentence`,
  `steps` (optional GUI steps: cancel_at, edit_before_apply, answer_question), `expected_outcome` (code or `applied`,
  `kept`, `answered`), `expected_delta` (`versions_added`, `score_hash_before`, `score_hash_after`, `candidates_added`).
- **Case result line**: id, verb, kind, expected, actual, text_match (yes/no), delta_match (yes/no), pass.
- **Live record row**: attempt, verb, sentence hash, preview hash, sent hash, reply hash, outcome, delta, cli version,
  flags, auth mode, weekly and five-hour readings, D sends of 4, budget total of 24, reading source and age, stop rule (or none).
