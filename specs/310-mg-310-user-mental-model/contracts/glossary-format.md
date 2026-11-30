# Contract: glossary checker

`python -I scripts/ux_glossary_check.py [--root DIR]`

- Inputs: docs/round3/ux/glossary.md (required) and every docs/round3/ux/*.md (scanned).
- Exit 0, last line `glossary: 17/17 terms, N workflows, M files scanned, 0 defects`.
- Exit 1, one `ERROR <class> <where>: <reason>` line per defect; classes: term (missing/field), length, jargon (avoided word in a definition), related, mapping, workflow, label (avoided word in a label context with file:line and canonical term).
- Exit 2 unreadable glossary.

Label contexts scanned outside the glossary's Avoid/Not lines and code spans: double-quoted strings; capability-map Discovery path column; Sample workflows section. Lines beginning "Today:" and the Today's label column are exempt.
