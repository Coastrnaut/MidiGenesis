# Contract: shared motifs (MG-2045)

`findSharedMotifs(const Composition&, SharedMotifOptions = {})` -> SharedMotifs {entries, truncated} (serialized as `shared` and `shared_truncated`).
JSON entry: {"offsets":[int], "durations":[int], "intervals":[int], "parts":[{"track":int, "start":int,
"first_pitch":int, "transposition":int}]}.

MCP `score.motifs` result: existing fields unchanged, plus `shared` (array of entries) and `shared_truncated` (bool);
output schema lists both as required; side effect ReadOnly; capability unchanged.

CLI `studio melody motifs --json`: existing keys unchanged, plus `shared` (array; empty when `--track` is given) and
`shared_truncated` (bool).

Never reported: a figure whose rhythm matches but whose intervals differ.
