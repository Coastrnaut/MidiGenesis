# Contract: factory rebuild and factory decision (MG-3672)

```text
midigenesis factory rebuild DIR --chart REL --midi REL --dialect funk|industrial --builder ID
        --author-kind person|tool|agent --author NAME [--author-version V] [--session S] --reason TEXT [--credit TEXT]
midigenesis factory decision add RUN --rule R --value V --author-kind K --author NAME [--author-version V]
        [--session S] --reason TEXT [--ref TEXT]
midigenesis factory decision check RUN
midigenesis factory decision show RUN
```

- `rebuild` prints `rebuild: <midi> changed|unchanged <after sha256> event <seq>`.
- Refusals (exit 5, nothing written): `factory.rebuild_builder`, `factory.rebuild_chart`, `factory.record_mismatch`, `factory.record_chain`, `factory.record_schema`.
- `decision check` prints `record <code>: <detail>` per problem and `check: <n> decisions, <p> problems`; exit 5 when p > 0.
