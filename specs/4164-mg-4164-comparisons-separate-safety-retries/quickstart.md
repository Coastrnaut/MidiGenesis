# Quickstart: check the groups

Targeted tests from the slot root (through the test token):

```text
ctest -R "^(core\.factory_cells|cli\.factory_cells|evidence\.cli_backend_fields|evidence\.cli_backend_check|core\.factory_run|cli\.factory_.*)$"
```

Expected: `core.factory_cells` shows the planted groups (new mark, bench mark, accepted retry, old stream with a stop, old stream
missing, API cell) and the unchanged bytes of a run without a stop; `cli.factory_cells` shows `groups` and `without_groups`, the
`--json` lists with lengths equal to the counts and the refusal of a wrong `group`; the evidence tests show
`backend_check.safety_pooled`, a declared unit that passes with the counts, the refused wrong values and unchanged report bytes on
today's fixtures. No test starts Claude Code or sends anything.
