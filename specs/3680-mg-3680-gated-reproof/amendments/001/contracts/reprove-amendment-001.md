# Contract: `midigenesis factory reprove`, additions from amendment 001

```
midigenesis factory reprove --plan FILE --out DIR [--json]
```

The command line, the exit codes (0, 5, 2 and 3) and the stdout lines are unchanged from the parent contract.

New plan item kinds:

- `reexport`: `{id, kind: "reexport", dialect, chart, midi, credit[, purpose][, made_build][, census][, historical]}`.
- `record`: `{id, kind: "record", reason[, purpose][, census][, historical]}`.

Any item may carry `census`, a list of labels drawn from {invalid, pending, revoked, copy, broad, mismatch, historical,
cited}.

Lead addition (US4):

- `harness`: `{id, kind: "harness", dialect, folder, midi, midi_sha256, prompt_sha256, arm[, source][, prompt][, credit]`
  `[, archived {state, reasons}][, number][, archived_rules][, current_rules][, purpose][, census][, historical]}`.
- Plan field `harness_lists`: `[{file, dialect}]`. The files are tab-separated lists whose rows become items (FR-A18).
- `reexport` may also name `folder` and `midi_sha256`.

Codes for harness items:

- `reprove.harness_missing`: a file, or a listed hash, is absent.
- `reprove.harness_hash`: a hash differs.
- `reprove.midi_differs`: the archived-rules MIDI is not the archived MIDI.
- `reprove.decision_differs`: the listed archived state or reasons differ from the archived-rules re-judge.

All four quarantine the item; the run goes on. A rule change between the archived and current rule sets is shown as
`rule_change` and never quarantines.

The plan is also refused with `factory.usage` in these cases:

- a harness item lacks `dialect`, `folder`, `midi` or `arm`;
- an unknown rule set;
- a harness list that is unreadable, lacks a required column or repeats an id.

Harness folders are only read.

New codes:

- `reprove.reexport_differs`: the bytes differ, or nothing was built from the chart.
- `reprove.not_reprovable`: a record item, carrying its reason.

The plan is refused with `factory.usage`, with nothing written, in any of these cases:

- an unknown label;
- a repeated label;
- `census` is not a list of strings;
- `historical` is not an object of strings or nulls;
- a `reexport` item is missing `dialect`, `chart`, `midi` or `credit`;
- a `reexport` id is not a safe file name (`[A-Za-z0-9._-]{1,128}`, not `.` or `..`);
- a `record` item has no `reason`.

New outputs in DIR:

- `reexport/<id>.mid` for each re-export whose chart built;
- `census.tsv`, which has one row per result;
- in `reprove.json`: `census`, `census_file`, the totals `reexports`, `reexports_differ` and `records`, and the new
  result fields described in data-model.md.

Nothing is written outside DIR. Archived inputs are only read.
