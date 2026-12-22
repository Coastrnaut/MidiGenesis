# Contract: batch audiovisual packages

midigenesis batch CONFIG.json --dir DIR (the batch command of MG-105)

- Item with `"av": true` and a written bundle: `DIR/<safe name>_av/` with composition.mid, preview.wav,
  visual_events.json, av_manifest.json (MG-131 schema and version unchanged).
- Refused package: stderr `item '<name>' av package failed: [<code>] <message>`; the item counts as failed; exit 6;
  no new `<safe name>_av` or `.partial` folder.
- Items without the field: unchanged files and bytes.
- The final line stays `batch done=<n> failed=<m>`.
