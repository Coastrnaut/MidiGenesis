# Data Model: MG-3672

## Rebuild event (mg.factory.event/1, kind `rebuild`)

| Field | Value |
|-------|-------|
| files | chart (before = after) and MIDI (before, after; before `absent` for a first build) |
| data.builder | the builder id, `mgchart-timing/1` today |
| data.chart_sha256 | sha256 of the chart bytes |
| data.dialect | funk or industrial |
| data.changed | true when the MIDI bytes changed |
| data.warnings | count of chart warnings |

## Decision log (RUN/decisions.jsonl)

One `mg.factory.event/1` line per decision, kind `decision`, files empty, data {rule, value, ref (optional)}. Event 1's `prev` is sha256("mg.factory.decisions/1").
