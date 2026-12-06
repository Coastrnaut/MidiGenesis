# Data model: Claims-code alignment (MG-755)

- **Verb set**: set of strings parsed from a usage text (top-level album line: `a|b|c` after `album`; album usage: the
  word after `midigenesis_ws album` on each line). Must be non-empty.
- **Catalogue comment**: the `//` comment on the `metricCatalog()` declaration; fields: stated count (first integer),
  registry named (contains `metric registry`).
