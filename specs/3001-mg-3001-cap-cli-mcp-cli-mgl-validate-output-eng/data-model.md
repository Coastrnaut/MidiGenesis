# Data model: MG-3001

| Entity | Fields | Rules |
|--------|--------|-------|
| Duplicate definition | kind (section, harmony, theme, phrase, track), name, line, first line | one error line per later declaration in `--lint` text |
| Code pair | validation code, lint rule | `mgl.sem.duplicate_name` and `mgl.motif.duplicate_name` → `lint.names.duplicate`; printed once when the lint finding is on the same known line |
| Skipped-rule group | reason, rules (lint order) | one line per reason; `skipped N rules: ...` when N ≥ 2 |
