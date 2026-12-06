# Data model: MG-723

## CritiqueStatement (`mg.critique.statement/1` in JSON)
- `index`, `text`, `begin`, `end` (byte offsets in the input)
- `number` (double or null), `number_text`, `precision` (double or null), `percent` (bool)
- `metric` (registry id or null), `metric_phrase` (unrecognised phrase or null)
- `locator`: {`bars` [first, last] or null, `section` (id or null), `ordinal_section` (id or null), `track`, `note`}
- `direction`: above | below | rises | falls | null
- `hedge` (bool), `fact_ids` (sorted, unique)
- `checkable` (bool), `reason` (taste | advice | listening | language | no_claim | null)

## Real-text recall report (`mg.critique.splitter_real_recall/1`)
- `items`, `references`, `matched`, `recall`, `no_reference`, `small_n_note`, `sources` [{path, label}],
  `rows` [{item id, cited facts, split statements, matched facts}]
