# Contract: `mgl.model_reference_statements` output

Test-only; no product command or MCP tool changes.

Success, for each of the two reference texts its name, one line per statement in table order and the counts, then the OK
line:

```text
lint-clean reference
statement COMPOSITION reference
statement CHANNELS grammar_page
...
19 statements: 14 reference, 5 grammar_page
earlier reference
...
mgl_model_reference_statements: OK
```

Failure lines (non-zero exit), naming the places searched:

```text
FAIL missing FOO: not in the model reference and not on the grammar-page-only list (docs/mgl/grammar.md)
FAIL not_on_page SCALE: on the grammar-page-only list but docs/mgl/grammar.md has no `scale = "SCALE"` line
FAIL stale TEMPO: on the grammar-page-only list but the model reference shows it
FAIL unknown_entry BAZ: on the grammar-page-only list but no statement of the grammar
```

The four planted inputs (an extra statement, a page without the SCALE line, a stale entry, an unknown entry) run inside the
program; each must produce its FAIL line with the
planted keyword, and the test's OK line is printed only when main passes and all four are rejected.
