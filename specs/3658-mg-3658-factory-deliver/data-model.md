# Data model: MG-3658

- `delivery.json` / `delivery - version N.json` (`mg.factory.delivery/1`): schema, number, title, attempt, rule_set, credit
  "none", folder, version (1..), files {name: sha256}.
- Delivery event (MG-3659 `mg.factory.event/1`, through its API): kind `state`, author, reason, files [], data {value
  "delivered", reasons [], attempt, delivered {folder, version, files {name: sha256}, index_row (path or null), prints
  (true|false)}}.
- Index row: the index's own header; known columns path, idea_in_words ("<Idea> - <Title>"), idea, brief (number), form
  ("full-song"), label, workflow, model, bars, seconds, note, sha256, arm.
