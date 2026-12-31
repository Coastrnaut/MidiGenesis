# Contract: `factory accepted-cost`

```text
midigenesis factory accepted-cost --run DIR [--picks] [--json]
```

- Reads DIR/run.json, DIR/cells/*/attempt-*/record.json and, with `--picks`, DIR/"0 Play first"/picks.json or
  DIR/picks.json. Writes nothing, sends nothing, takes no runner lock.
- Text output: the unit line, then one line per accepted song, then the errors, the joined songs and the run's lines:

```text
Costs in USD-eq (API price estimate, not a bill)
[This is a mock run: no model answered and every cost is 0.]
[run still going, figures so far]
cell 1 attempts 3 retries 2 song 0.600000 USD-eq accepted attempt 0.300000 USD-eq  Song 1
[cell 2: picked, but no attempt of this song delivered it (factory.accepted_cost_pick_undelivered)]
[1 song was joined from several replies and not accepted by a person: cell 3]
delivered songs 2 of 3, attempts 6          ("picked songs" with --picks)
total 1.400000 USD-eq
of that, for songs thrown away 0.550000 USD-eq in 1 cell
of that, on another route 0.250000 USD-eq in 1 attempt
per delivered song 0.700000 USD-eq          ("none" without an accepted song)
```

  An amount with attempts at the worst case reads "at most 1.250000 USD-eq (1 attempt at the worst case)", one with unknown
  attempts "at least 0.250000 USD-eq (1 attempt with unknown cost)".
- `--json`: one `mg.factory.accepted_cost/1` object (data-model.md).
- Exit 0 on a report (error lines included), 3 when it can't be written, 2 on a refusal (`{"error":{code,message}}` on stderr, as the other batch
  rows), usage errors as the other factory rows.
