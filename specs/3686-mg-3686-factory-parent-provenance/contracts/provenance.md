# Contract: provenance records and CLI (MG-3686)

## mg.provenance.forward/1

```json
{
  "schema": "mg.provenance.forward/1",
  "cohort": "factory | step",
  "title": "text or \"unknown\"",
  "anchor": {"title": "...", "chart_sha256": "hex|null", "midi_sha256": "hex|null"} or "none",
  "send": {"brief_sha256": "...", "request_sha256": "...", "arm_label": "...", "arm_sha256": "...", "route": "...",
           "cli_version": "...", "reply_sha256": "...", "record_sha256": "..."},
  "parent_record_sha256": "hex (cohort step only) | null",
  "operation": "factory post <kind> | step operation name",
  "transformations": [{"name": "reply->chart", "before_sha256": "...", "after_sha256": "..."},
                      {"name": "chart->midi", "before_sha256": "...", "after_sha256": "..."}],
  "credited": {"chart_sha256": "...", "midi_sha256": "hex|null", "credit": "MG Chart"},
  "flags": ["anchor_mismatch", "reply_mismatch"],
  "unknown": ["send.cli_version", "..."],
  "sha256": "sha256 of the record's dump without this field"
}
```

- Any field that cannot be read from a file has the value `"unknown"` and is listed in `unknown`.
- A step record has `send` set to `null`, `transformations` holding the operation's chart and MIDI pairs, and
  `credited` set to the after-pair.

Check results:
- `ok`;
- `provenance_changed`: the seal is wrong;
- `provenance_mismatch`: the pair is not the credited pair;
- `provenance_chain`: a parent record is named, and its file's seal differs from `parent_record_sha256`.

## mg.provenance.historical/1

```json
{
  "schema": "mg.provenance.historical/1",
  "makers": "<fixed statement, decisions 228d/228e, R10-1 as refined by research>",
  "inventory_sha256": "...",
  "counts": {"titles": 0, "known": 0, "unknown": 0},
  "titles": [{"title": "...", "v1": {"chart_sha256": "hex|unknown", "midi_sha256": "hex|unknown"},
              "v2": {"chart_sha256": "...", "midi_sha256": "..."}, "submission_sha256": "hex|unknown|none",
              "transform": "music_b_submission_installed_unchanged | unknown",
              "note": "..."}],
  "sha256": "..."
}
```

- Titles are kept in inventory order.
- The `note` for an unknown transform reads: "edit made in a Codex Music A session (coordinating, three workers);
  not recorded per edit".

## CLI

| Command | Exit |
|---|---|
| `midigenesis factory provenance check RECORD --chart FILE [--midi FILE] [--parent-record FILE] [--json]` | 0 ok, 5 refused (code printed), 2 usage, 3 io |
| `midigenesis factory provenance step --parent-record FILE --operation NAME --before-chart F --after-chart F [--before-midi F] [--after-midi F] --out FILE [--json]` | 0, 2, 3 (`--out` must not exist) |
| `midigenesis factory provenance historical --inventory TSV --out FILE [--json]` | 0, 2, 3 (holdout paths refused) |

## Accept (accept.py) additions

The contract's `parent` may carry `"provenance": "path"` and `"cohort": "factory"`. The report gains `provenance`:

```json
{"class": "historical | forward | legacy_step_record | missing", "code": "null | provenance_missing | provenance_mismatch", "record_sha256": "..."}
```

- `provenance_mismatch` is always refused.
- `provenance_missing` is refused for `cohort: factory`, or when `--require-provenance` is given.
- Otherwise the class reads `missing` with a null code.

A refusal stops the verdict in the same way as the existing refusals; every other section is unchanged.

## Reprove additions

- A song item may name `parent_provenance`.
- An item gets a `provenance` entry: `absent`, `ok`, or the quarantine code. The codes are
  `reprove.parent_provenance` and `reprove.provenance_mismatch`.
