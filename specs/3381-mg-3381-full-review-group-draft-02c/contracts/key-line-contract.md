# Contract: announced key line (MG-3381)

| Prompt key | Line printed by `midigenesis generate --prompt` |
|---|---|
| mode stated ("in D minor", "in Em", "e minor") | `prompt key: D minor (stated "in D minor")` (unchanged) |
| bare tonic ("in E", "in e-flat", "in B-flat") | `prompt key: E major (tonic stated "in E"; mode not stated, major by default)` |
| none | `notice: key not stated; using <key> (default of preset <p>)` (unchanged) |
| `--key` given | `prompt key: ... overridden by --key <k>` (unchanged) |
