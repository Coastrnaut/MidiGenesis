# Contract: `studio song dead-sections`

```text
midigenesis_studio_core studio song dead-sections (--project DIR [--branch B] | --input SONG.mid) [--json]
```

Result: `{"schema": "midigenesis.findings/1", "counts": {...}, "findings": [...], "bars_examined": N,
"outcome": "dead_sections" | "none", "note": "..."}`; each finding has code `song.dead_section` (see data-model.md).

Exit codes: 0 (with or without findings); 2 `studio.usage.params` for any parameter other than `branch`. Side effect:
read. No provider, no network.
