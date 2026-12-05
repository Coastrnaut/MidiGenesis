# Contract: guide command table and docs.r6_operator_guide_commands

## Table format

```markdown
## Commands this guide names

| Kind | Name | Status | Source |
|---|---|---|---|
| studio command | info | exists | R6-062 catalog |
| op.py verb | plan | planned: MG-729 | op-cli.md |
```

Rows end at the first non-table line after the header.

## Mentions that need a row
- `op.py <verb>` anywhere in the text (verb = `[a-z][a-z-]*`) -> row kind `op.py verb`.
- An inline code span beginning `studio ` -> command name = following words up to the first token that starts with `-`,
  contains `<`, `:` , `{`, `/` or `.`; must equal a `studio command` row name.
- An inline code span that is exactly `r6-[a-z-]+` or `speckit-[a-z]+`, optionally with a leading `/` -> row kind
  `skill` (paths such as `out/r6-operator/...` are not skill mentions).
- `scripts/experiments/<name>.py` -> row kind `file`.
The command table itself and fenced code blocks are not scanned for mentions.

## Test output
- Pass: one line `r6_operator_guide_commands: OK <n> rows (<e> exists, <p> planned); self-test <k>/<k> planted rejected`,
  exit 0.
- Fail: `r6_operator_guide_commands: FAIL <reason>` lines naming the row, mention or topic; non-zero exit
  (`message(FATAL_ERROR)`).

## Planted self-test cases (each must be rejected)
1. missing studio command marked `exists`;
2. existing studio command marked `planned` (stale);
3. `op.py <verb>` mention with no row;
4. required topic heading removed (freeze);
5. required topic heading removed (replay);
6. no-guard statement removed;
7. malformed status.

## Registration
`add_test(NAME docs.r6_operator_guide_commands COMMAND ${CMAKE_COMMAND} -DREPO=${PROJECT_SOURCE_DIR} -P
tests/r6/operator/guide/check_operator_guide.cmake)`, TIMEOUT 60, PASS_REGULAR_EXPRESSION on the pass line.
