# Data model: Motif report returns and distractors (MG-3046)

| Entity | Fields | Rule |
|--------|--------|------|
| Expected return | name, track, start tick, family (direct / inverted), allowed types | exactly one matching hit required |
| Distractor | name, track, start, end | no hit may start in [start, end) |
| Return | a report hit that is not the source and not a fragment (type not fragmented / inverted_fragmented) | from themeReturns |
| Oracle result | list of problems ("missing <return>", "distractor <name> matched by <type>") | empty = pass |
