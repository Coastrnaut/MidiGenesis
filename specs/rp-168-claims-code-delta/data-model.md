# Data model: RP-168

- **MismatchItem**: `number` (1..23), `node`, `state` in {fixed, partly fixed, open}, `evidence` (one or more
  `path:line` on fc24fa1b), `remaining` (text, empty when fixed).
- **Finding**: `id` (N1..), `claim` (`path:line` + quote under 15 words), `code` (`path:line` + behaviour),
  `severity` in {paper-relevant, user-visible, cosmetic}, `fix`, `acceptance` (a checkable test).
- **AreaCoverage**: `area` (one of 7), `covered` (yes), `findings` (ids or "none").
