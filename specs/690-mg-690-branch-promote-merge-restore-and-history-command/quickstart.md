# Quickstart: MG-690

```bash
# slot root; Release build via the build token (see CLAUDE.md slot rules)
ctest --preset agent-ninja-release -N -R "^(core\.r6_studio_branch|cli\.r6_studio_branch)"   # Total Tests: 2
ctest --preset agent-ninja-release -R "^(core\.r6_studio_branch|cli\.r6_studio_branch|cli\.r6_ws_promote_merge|mcp\.r6_promote_merge)"
```

Manual walk-through on a project created with `midigenesis_ws create P --title demo`:

```bash
midigenesis_ws studio branch create --name idea --project P --json
midigenesis_ws studio branch list --project P --json
midigenesis_ws studio info --project P --json                     # main head = base revision
midigenesis_ws studio branch merge --branch main --from idea --base-revision <head> --project P --json   # exit 7 ws.merge.nothing
midigenesis_ws studio branch promote --branch main --candidate idea --hash x --project P --json          # exit 2 studio.usage.promote
midigenesis_ws studio history list --project P --json
```

Expected outcomes: see contracts/studio-branch.md; the evidence transcript of `cli.r6_studio_branch` is written to
`.autonomy/evidence/MG-690/`.
