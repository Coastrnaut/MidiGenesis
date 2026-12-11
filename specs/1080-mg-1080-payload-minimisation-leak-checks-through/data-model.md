# Data model: MG-1080

- RecordField bounds: failure_message 400 B; request_id 128 B; other free text 2000 B (after redaction, UTF-8 cut).
- LeakFinding: {file (relative to the scanned root), line (1-based), kind: secret|email|path}; never the value.
- AllowEntry: {file pattern, kind = path, reason}; only the run's output folder name in console output.
- RecordedRequest: {system, turns[], tool_results[]} copied in tests only.
