# Contract: studio command family `mg.studio.cli/1` (MG-662)

```text
midigenesis_ws studio <command words> (--project DIR | --input FILE) [options]
midigenesis_studio_core studio <command words> --input FILE [options]
midigenesis_studio_core --version [--json]
```

Run options: `--json` (one JSON document on stdout, diagnostics on stderr), `--dry-run`, `--clock YYYY-MM-DDTHH:MM:SSZ`, `--seed N`, `--request FILE|-`.
Param options: `--branch B`, `--revision R`, `--out FILE`, `--format mid|json|mgproj`, `--overwrite`, `--params JSON`, `--base-revision R`.

Commands:
- `info` -> result `{workspace{id,title,createdAt,schemaVersion}, branches[{name,kind,head,archived}], head{branch,revision,sequence,content_hash}}`
- `snapshot` -> result `{branch, revision, sequence, score_hash, content_hash, tracks, notes, output?{format,bytes,sha256,written}}`
- `do <workspace command>` -> result of `mg.workspace.command/1` executeCommand (host = person)

Exit codes: 0 ok, 1 internal, 2 usage, 3 io, 4 parse, 5 validation, 6 export, 7 refused, 8 consent required, 9 budget, 10 provider failure. Verdicts: exit 0 with `result.outcome`.

Studio error codes: studio.internal (1), studio.usage.* (2), studio.io.* (3), studio.parse.* (4), studio.output.exists (7), studio.host.no_persistent_store (7), studio.consent.* (8), studio.budget.* (9), studio.provider.* (10); workspace codes keep their midigenesis_ws numbers.
