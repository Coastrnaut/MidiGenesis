# Data model: MG-3810

No stored data changes. In memory:

- **Sealed ids**: the ids whose guard record is sealed (E43 and E63 always, the dated list, `not_run` +
  `holdout_sealed` records).
- **Whole word**: an id with no letter or digit directly before or after it, letter case ignored. `e43-rerun` holds E43;
  `E430` and `E143` do not.
- **Names as its entry** (prereg): folder name; first-level title of `prereg.md`; a heading that begins with the id; a
  `- **Entry...**: value` field; in `run.py` a quoted string that is the id, or the id after `--entry` and one space or `=`.
- **Points to** (any text, after `\\` and `\` are read as `/` and letters as lower case): `experiments/<id>` or
  `experiments.<id>` as a whole name (`experiments/e43-compare` is another folder), `import <id>`, `<id>/analysis`,
  `entries/<id>.`.
