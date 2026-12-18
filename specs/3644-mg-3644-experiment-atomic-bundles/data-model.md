# Data model: MG-3644

## Lane replace file (`mg.lane.replace/1`)

| Field | Type | Rule |
|---|---|---|
| schema | string | `mg.lane.replace/1` |
| lanes | array (1..16) | each `{lane, notes}` |
| lanes[].lane | string | a lane code of the dialect, unique in the file |
| lanes[].notes | array (≥1) | `{start, duration, pitch, velocity}`, absolute ticks, integers; start ≥ 0, duration ≥ 1, pitch 0..127, velocity 1..127 |

Pinned in a plan as `{"replace": {"path", "sha256"}}`; at most 8 MiB.

## Replace request (`mg.chart.replace/1`)

`{schema, dialect, source_sha256, lanes?: [{lane, notes(absolute)}], scopes?: [{lane, section, notes(relative)}]}`;
the parent text comes from `--base` (or `source`). A lane may not appear in both lists; a scope at most once.

## Choice row additions

| Field | Meaning |
|---|---|
| parts | sizes of the ordered parts of a split bundle (absent when one part) |
| replaced_lanes | lane codes written by a replace entry |
| notes_added / notes_removed | counts over all written scopes |
| acceptance | `{verdict, causes}` from `accept.accept` for replace rows and rows whose note count changed |

## States

A choice is pending → scored | refused | failed. A refused or failed choice leaves no output chart, no recommendation
and no credit.
