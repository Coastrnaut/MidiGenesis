# Contract: archive estimate (MG-1629)

`studio export --project DIR --format archive --out DIR2 [--dry-run] --json` result gains:

```json
"archive_estimate": {"bytes": 3250000, "text": "About 3.1 MB; most of it: ...",
  "parts": [{"kind": "asset:cover-art.png", "text": "cover-art.png", "bytes": 2097152}, ...],
  "dominant": ["asset:cover-art.png", "score"], "compact_may_be_smaller": false}
```

Other formats: no key. The written manifest and archive are unchanged. Refusals: those of the export, word for word (ws.archive.asset
for an attached file that is missing or has no licence).

When the size could not be worked out: `"archive_estimate": {"error": "CODE", "text": "The size could not be worked out: ..."}`;
the export runs or refuses by its own checks. The studio window shows `text` in the title of the save dialog.
