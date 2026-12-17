# CLI contract: MG-3659

```text
midigenesis factory record init DIR --header FILE.json
midigenesis factory record event DIR --kind K --author-kind person|tool|agent --author NAME [--author-version V]
        [--reason TEXT] [--file REL]... [--data FILE.json]
midigenesis factory record check DIR [--study]
midigenesis factory record show DIR
```

- `init` creates DIR if needed and writes record.json. It prints `record: <sha256>`. An existing record is refused with `factory.record_exists` (exit 5).
- `event` appends one event and prints `event <seq>: <kind> <sha256>`.
- `check` prints `record <code>: <detail>` for each problem, then `check: <events> events, <problems> problems, state <state>`. It exits 5 when there are problems.
- `show` prints the state, then one line per event: `<seq> <kind> <author> <files>`, then `head <sha256>`.

| Exit | Meaning |
|------|---------|
| 0 | ok |
| 2 | usage |
| 3 | I/O |
| 4 | parse |
| 5 | validation or check problems |
