# Contract: repeated options

1. Every word of a command line that starts with two dashes (except `--` and `--help`) is an option name.
2. A name that appears twice, and is not repeatable for that command, is refused before anything is read: exit 2, stderr
   (or the studio JSON error envelope with `--json`) names `--NAME` and the command, and says "more than once".
3. Repeatable outside the studio: `midigenesis_ws library ... --root`; `midigenesis factory record event --file`;
   `midigenesis factory parity --catalogue --status --profile --overrides --reason-map --prints`.
4. Repeatable in the studio: every option whose parameter in the command's catalogue has type `array`; `--compile-seed`
   where the row has `compile_seeds`.
5. `--help` may repeat.
