# Contract: free-text list and `ai.untrusted_text_boundary`

- List file: `tests/ai/boundary/free-text-fields.tsv` (data-model.md). Adding a free-text field to an in-scope schema, the
  MGL grammar or the MIDI reader without a row fails the test with `unlisted free-text field <source> <field>`.
- A `data-only` row without a planted case fails with `no planted case for <source> <field>`.
- Test: `mg_core_tests untrusted_text_boundary_check <list> <fixtures dir> <schema dir>`; prints one BoundaryRecord line
  per case and ends with `untrusted_text_boundary: OK cases=<n> fields=<m>`; exit 0 only when every case passes and the
  walk finds no unlisted field. CTest pass expression is that line.
- No option sends to a provider, reads a key or writes outside the test scratch folder.
