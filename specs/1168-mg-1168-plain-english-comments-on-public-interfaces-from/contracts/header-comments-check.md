# Contract: `mg_repo_check header-comments`

```text
mg_repo_check header-comments [--root DIR] [--baseline FILE] [--tools-dir DIR | --commands-file FILE]
```

- Exit 0 when the count is at or below the baseline (and 0 once the baseline is 0); 1 on growth or, after 0, any
  uncommented or history-only item or command without a description; 2 on a bad option or unreadable input.
- `--commands-file` reads saved `tool<TAB>name<TAB>description` rows instead of running the tools (used by the planted
  fixtures).
- Each tool gains `--list-commands`, printing `name<TAB>description` from the same table that prints `--help`.
- CTests: `governance.header_comments` (repository) and `governance.header_comments_negative` (planted: uncommented
  function, history-only comment, command without description fail; grouped overloads and a detail namespace pass).
