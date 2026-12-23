# Contract: `mgl.model_reference_statements` output

Test-only; no product command or MCP tool changes.

Success, one line per statement in table order, then the OK line:

```text
statement COMPOSITION reference
statement CHANNELS grammar_page
...
mgl_model_reference_statements: OK
```

Failure lines (non-zero exit), naming the places searched:

```text
FAIL missing FOO: not in the model reference and not on the grammar-page-only list (docs/mgl/grammar.md)
FAIL not_on_page SCALE: on the grammar-page-only list but docs/mgl/grammar.md has no `scale = "SCALE"` line
FAIL stale TEMPO: on the grammar-page-only list but the model reference shows it
```

Planted modes (argument 2): `extra_statement`, `not_on_page`, `stale_entry`; each must produce its FAIL line with the
planted keyword, and the test's OK line is printed only when main passes and all three planted modes are rejected.
