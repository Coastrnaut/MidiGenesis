# Contract: `--version --json` (midigenesis, midigenesis_ws, midigenesis_ws_mcp)

```text
<program> --version          -> unchanged one-line output, exit 0
<program> --version --json   -> one line, one JSON object, exit 0
<program> --version <other>  -> usage error, exit 2, no JSON on stdout
```

JSON object (canonical: sorted keys, no whitespace), all keys required:

```json
{"buildType":"Release","compiler":"MSVC 19.50.35717.0","engineVersion":"midigenesis 1.2.3","fpMode":"precise","qt":true,"sourceCommit":"0123...abcd"}
```

- The three programs of one tree print byte-identical objects (one shared helper).
- `sourceCommit` matches `^([0-9a-f]{40}(-dirty)?|unknown)$`.
- Consumers: R6-002 runner and R6-230 `--bin-root` check (compare sourceCommit, compiler, fpMode, buildType, qt).
