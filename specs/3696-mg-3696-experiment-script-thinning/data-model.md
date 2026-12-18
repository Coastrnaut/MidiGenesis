# Data model: MG-3696 slice 1

- **Row**: the runner's per-choice dict. These are the fields the helpers read:
  - id, state, alias, scores (chart, midi, midi_sha256, hard_gate);
  - delta (chart, midi), dual, strict, eligible, useful, control;
  - contacts, coverage{*: {lost}}, status, effects[], metrics;
  - source_sha256, cached, comparable, terms, lead_track.
- **Choice**: id (matches [a-zA-Z0-9_-]{1,48}), round (1..3, default 1), control (bool), when{earlier id: predicate}.
- **Group**: id, primary, members[], required[] (a subset of members).
- **Record (10A)**: parent, final{source_sha256, midi_sha256}, delta{chart, midi}, checks{terms, lead}, strict.
- **Planted case**: {name, helper, args}, with the answer text in rows_equiv.expected.json.
