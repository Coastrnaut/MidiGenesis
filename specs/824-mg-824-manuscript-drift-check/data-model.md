# Data model: Manuscript drift check

- **Report** (`midigenesis.r6.drift_check.v1`): outcome (`clean` | `drift`), items [Item], coverage {marked, total,
  ratio}, regions {tables, numbers}, warnings [str].
- **Item**: kind (`table` | `number` | `unmarked` | `unclosed`), line (1-based manuscript line), marker (table id,
  `E-NN/<field>` or null), manuscript (text), rendered (text or null).
