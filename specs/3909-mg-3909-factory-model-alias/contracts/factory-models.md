# Contract: `factory models` (MG-3909)

```
factory models [--claude PATH] [--json]
```

- No `--run` needed. Never starts a program, opens no network connection, opens nothing under the person's `.claude`
  folder, no credentials or settings.
- Package file: PATH (a file) when given; else the first `claude.exe`, `claude` or `claude.cmd` found by file lookup in
  the PATH variable's folders. For `claude.cmd` (npm shim) the file scanned is
  `<folder>/node_modules/@anthropic-ai/claude-code/cli.js`.
- Scan: at most 512 MiB in 8 MiB chunks; ids `claude-(opus|sonnet|haiku)-[0-9-]+`, trailing `-` trimmed.
- Version: parent folder named `versions` → the file name; else a file of the same size in `<dir>/../share/claude/versions`
  → its name; else `package.json` beside `cli.js` → `version`; else `unknown`.
- Text output:

```
factory models: nothing was sent and no program was started
package <path> (<bytes> bytes read)
cli version <v> (<source>)
ids <id> <id> ...
alias opus: likely <id>
alias sonnet: likely <id>
alias haiku: likely <id>
the CLI resolves the alias at send time; each cell records the model that answered
```

- Unreadable or missing package: `package none` (or `package <path> unreadable`), the version line, no ids, the last
  line; exit 0.
- `--json`: the mg.factory.models/1 object of data-model.md. Exit 0; usage errors exit 2 (`cli.usage`).
