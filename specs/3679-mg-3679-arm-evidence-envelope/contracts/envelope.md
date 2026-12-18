# Contract: arm envelope commands (MG-3679)

```
midigenesis envelope write --draft DRAFT.json --dir ARM_DIR      # completes, checks, hashes, writes ARM_DIR/envelope.json
midigenesis envelope check ENVELOPE.json [--study]                # exit 0 ok, 3 flagged (controls), 2 refused
midigenesis envelope pool A.json B.json ... [--out POOL.json]     # same treatment and label only
midigenesis factory plan|run ... --purpose study --protocol-sha256 H --pin-lock-sha256 H
```

- A draft is an envelope without `schema`, `envelope_sha256`, `state`, `study_eligible` and `written_at`, which the
  writer fills; a draft that holds any of them is refused (`envelope.override`).
- Refusals (stderr `{"error":{"code","message"}}`, exit 2): `envelope.schema`, `envelope.override`, `envelope.edited`,
  `envelope.reconcile`, `envelope.treatment_mixed`, `envelope.label_mixed`, `study.unpinned`, `study.label`,
  `study.controls`, `study.purpose`.
- Flags (exit 3 on check, the envelope is valid): `controls.disagreement`, `controls.incomplete` listed in
  `verdict.reasons`.
- check prints `envelope ok <treatment> <state> cells N delivered D` and one line per flag.
- The factory writes `envelope.json` at the end of each invocation of run or rerun (not of plan or a dry run).
- The experiment arm writes its draft as `envelope-draft.json` and then calls `envelope write`; the arm command exits 2
  when the draft is refused.
