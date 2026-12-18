# Data model: MG-3680 amendment 001

These are additions to the parent data model. All existing fields keep their meaning.

## Plan item (`mg.factory.reprove.plan/1`)

**Common optional fields, for every kind:**

| Field | Type | Rule |
|-------|------|------|
| `census` | list of strings | Each label is one of invalid, pending, revoked, copy, broad, mismatch, historical, cited. A label may not repeat. |
| `historical` | object `{maker, scorer}` | Each value is a string or null. Both are copied verbatim. |

**Kind `reexport`:**

| Field | Required | Rule |
|-------|----------|------|
| `id` | yes | `[A-Za-z0-9._-]{1,128}`, not `.` or `..` |
| `dialect` | yes | funk or industrial |
| `chart` | yes | Path to the credited V2 sheet, relative to the plan |
| `midi` | yes | Path to the archived V2 MIDI |
| `credit` | yes | V1 credit text, not empty |
| `purpose` | no | Defaults to `unstated` |
| `made_build` | no | `{id, program_sha256}`. Defaults to `unknown`. |

**Kind `record`:**

| Field | Required | Rule |
|-------|----------|------|
| `id` | yes | |
| `reason` | yes | Not empty |
| `purpose` | no | Defaults to `unstated` |

## Result additions (`mg.factory.reprove/1`)

- **Every result** carries:
  - `census`: the labels, or an empty list;
  - `historical`: `{maker, scorer}` as given, or nulls.
- **A re-export result** carries:
  - `builds {made, reproved}` and `credit`;
  - `reexport`, with these fields:
    - `archived_sha256` and `reexported_sha256` (null when nothing was built);
    - `bytes_equal`;
    - `file`: `reexport/<id>.mid`, or null;
    - `why`: present only when nothing was built;
    - `conductor`: equal | credit only | differs | unparsed;
    - `tracks {archived, reexported}`;
    - `events {differing, first}`;
    - `controls {differing, first}`.

    `first` is `{track, tick, archived, reexported}`, where the byte values are lowercase hex or null. It is null when
    nothing differs.
- **A record result** carries `reason`, and the code `reprove.not_reprovable`.

## Report additions

- `census`: maps each label to `{items, reproved, quarantined}`. Results are counted, so a song counts once per
  attempt.
- `totals`: adds `reexports`, `reexports_differ` and `records`.
- `census_file`: `census.tsv`.

## census.tsv

The header is:

```
item	kind	labels	state	codes	made	scored	reproved	historical_maker	historical_scorer	purpose
```

- There is one row per result, in report order.
- `made`, `scored` and `reproved` are the build ids, or `-`.
- Labels and code names are joined with commas.
- Every value has tabs, CR and LF replaced by spaces. An empty value reads `-`.

## State

- `reexport`:
  - `reproved` when the bytes are equal;
  - `quarantined` with `reprove.reexport_differs` when the bytes differ or nothing was built;
  - `quarantined` with `reprove.input_mismatch` when the chart or the MIDI cannot be read.
- `record`: always `quarantined` with `reprove.not_reprovable`.
