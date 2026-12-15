# Data model: MG-3595

## NoteTrace

| Field | Meaning |
|---|---|
| `key` | Stable text key, unique within a song (collisions are counted). |
| `event` | Source event `<pattern>#<n>`. For derived notes, the root source event. |
| `placement` | `s<section>.l<statement>.p<position>`. For derived notes, the root placement. |
| `repeat` | Pattern pass inside the placement, from 0. |
| `part` | Index among the notes one placed event makes, from 0. |
| `derivation` | `""`, `s<section>.d<job>` or `L<layer>`. |
| `parent` | The parent placed key (derived only). |
| `child` | Child ordinal under that parent in the section (derived only). |

Traces are kept outside `Composition` and never change it.

## Delta entry (`mg.chart.delta/1`)

Note entries:
- `kind` (`insert`, `delete`, `replace`);
- `lane` (index), `lane_name`;
- `id` (note id);
- `old` and/or `new`: `{start, duration, pitch, velocity, articulation}`;
- for delete and replace: `trace` (a NoteTrace) and `fan_out` (how many base notes share its source event, or its root
  event for derived notes).

Control entries:
- `kind`, `lane`, `lane_name`;
- `at`: the position in the base list (the insert point for inserts);
- `old` and/or `new`: `{tick, type, a, b}`.

The delta object holds `schema`, `source_sha256`, `timing`, `notes` and `controls`.

## Refresh result (`mg.chart.refresh/1`)

- `schema`, `verdict` (`unchanged`, `delta`, `refused`);
- `revision` (omitted when none), `dialect`, `timing`, `writer`;
- `source_sha256`, `text` (the kept source, byte for byte; empty when refused without a source);
- `delta` (present only when the verdict is `delta`), `reproduces` (bool);
- `refusals` (`[{code, message}]`), `mismatch` (present only on an unrepresentable refusal);

No top-level field is null: the strict MCP schema allows one type per field, so an absent top-level value (`revision`,
`delta`, `mismatch`) is omitted. Inside the delta, each entry keeps its explicit null `old`, `new` and `trace` where
they do not apply (for example `old` of an insert); the output schema describes those entries without typing them.
- `diagnostics` (F1 findings, unchanged);
- `locks`: `locked_lanes`, `locked_notes` and `changed` (lock flags that differ from the base);
- `other_changes`: names of non-deciding differences;
- `counts`: `base_notes`, `current_notes`, `traced`, `trace_collisions`.

The verdict moves from not checked to exactly one of `unchanged`, `delta` or `refused`. Nothing is stored.
