# Data model: MG-1020

- Installed-tree manifest: text, one line per installed file, sorted: `<relative path>\t<size>\t<sha256>`.
- Docs-absence rule result per run: {name, exit code, docs path seen (bool)}; pass = exit 0 and no `docs/` or `docs\`
  in stdout or stderr. Planted run: expected result = flagged.
