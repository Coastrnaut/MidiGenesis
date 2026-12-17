# Contract: explicit empty TAKE (MG-3673)

## Chart grammar (CHART 3 or later)

```text
TAKE <LANE> preserve empty
TAKE <LANE> preserve order <N> <k1> ... <kN> empty
```

Refused with a read error: under CHART 2 or with no CHART line; without `preserve`; with note groups after `empty`.

## chart-write / MCP chart.write request

| Field | Rule |
|-------|------|
| `empty` | `true` asks for an empty take; any other value, or absence, keeps the old rules |
| `notes` | must be `[]` or absent when `empty` is true; otherwise 1..4096 records as before |

| Code | When |
|------|------|
| `chart.write.notes` | `notes` empty or absent and `empty` not true (unchanged) |
| `chart.write.empty` | `empty` true with notes, without preserve mode, or without a source |
| `chart.write.version` | `empty` true and the source is not CHART 3 or later |

All existing codes (`chart.write.locked`, `chart.write.protected`, `chart.write.unauthorised`, `chart.write.midi`, `chart.write.readback`, ...) apply unchanged.

## Result additions

`emptied`: `[{index, start, duration, pitch, velocity}]`, and `note_count` 0. `chart.morph` does not accept `empty`.

## CLI

`midigenesis chart-write REQUEST.json --empty [--base OLD.mgchart] [--out NEW.mgchart]` sets `empty: true` and replaces the request's notes (for example those of a `chart-extract --out` request) with `[]`; it is refused with exit code 2 together with `--notes-from-midi` or an `empty` field already in the request.
