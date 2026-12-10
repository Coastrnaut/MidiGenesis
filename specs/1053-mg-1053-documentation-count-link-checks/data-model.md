# Data model: MG-1053
- **FileClass**: document | exempt | unknown | other; plus rule (pattern, kind, reason) when exempt.
- **Rule**: pattern (exact or glob with `*` within a segment and `**` across segments), kind (tool-config|data), reason (non-empty).
- **LinkDefect**: file, line, target, reason (`no such file`, `no such anchor`, `bad commit id`, `unknown commit`).
- **Citation**: path, commit (40 lowercase or uppercase hex).
- **ProductRead**: reader, path, status (from reads.tsv).
- **Result**: counted (sorted), exempt (sorted, with rule), unknown, defects; exit 0/1/2.
