# Data model: MG-1723

- Summary line: `lint FILE errors=E warnings=W notes=N`; E, W, N = printed problem lines by severity (validation and
  lint together, after duplicates are removed).
- Pair: (lint rule, validation code) = (`lint.directive.no_effect`, `mgl.compile.no_effect`),
  (`lint.theme.loop_length`, `mgl.compile.theme_loop`); matched on the same line.
- Decompiled tempo: decimal with 0..3 places whose microseconds per quarter equal the file's.
