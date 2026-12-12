# Contract: --ai-provenance

- `studio export --format mid|musicxml|package --ai-provenance --out DIR [--json]`.
- Other formats with the flag: exit 2, error `studio.usage.ai_provenance`, nothing written.
- Result JSON and manifest gain `"ai_provenance": {"requested": true, "marked": bool, "text": "..."}` when a mark is
  written, or `{"requested": true, "marked": false, "reason": "no_model_written_version"}` when none is (no null values), only when the flag is given (default output unchanged).
- MIDI: one meta event FF 01 len <text> at tick 0 on track 0 (every MIDI file of a package).
- MusicXML: `<identification><encoding>...</encoding><miscellaneous><miscellaneous-field name="midigenesis-ai-provenance">TEXT</miscellaneous-field></miscellaneous></identification>`.
- Package `export_report.json`: top-level `"aiProvenance": "TEXT"` only when a mark was written.
