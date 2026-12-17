# Contract: `midigenesis factory post|state` (MG-3657)

```
midigenesis factory post REPLY.txt --dialect funk|industrial --song DIR [--number NNN]
        [--kind first|join|repair|hand|rebuild] [--parent-attempt N] [--author AUTHOR] [--reason TEXT]
        [--catalogue FILE_OR_DIR]... [--parent PARENT.mgchart --binding BINDING.json [--coverage RECEIPT.json]]
        [--owner-order REF] [--pin NAME=FILE]... [--credit TEXT] [--json]
midigenesis factory state DIR [--json]
```

- `post` prints `mg.factory.post/1` (with `--json`; else one line `factory post NNN attempt N ready|held [codes]`).
  Exit 0 ready, 5 held, 2 usage (`factory.usage`), 3 input/output (`factory.io`, `factory.attempt_exists`).
- DIR is an MG-3659 record (`factory record init DIR --header FILE` first); without one `post` refuses with
  `factory.record_missing` (exit 5); a record that does not check clean or has an open send is refused with its MG-3659
  code (exit 5). `post` appends its `step` (chart, midi, scores), attempt-kind (`join`, `repair`, `hand_edit`, `rebuild`)
  and `state held` events through the MG-3659 API.
- `state` prints `{schema: "mg.factory.check/1", ok, record_state, events, problems [{code, detail}], state, attempt,
  reasons, overrides}`; exit 0 ready or delivered, 5 held or a record problem (`factory.record_mismatch`,
  `factory.record_unrecorded`, `factory.record_chain`, ...).
- Overrides, hand edits and rerenders are recorded with `midigenesis factory record event DIR --kind override|hand_edit|
  rerender ...` (MG-3659); an override's data names `rule` and `attempt`.
- Default author of `post`: `tool:midigenesis@VERSION`; default kind `first` for attempt 1, else required.
- `--credit TEXT` is the MIDI's credit text (default `MG Chart`, as midi-export), not a credit label: the post record
  always says `credit: none` (FR-016).
- Every path passes the holdout guard (`factory.holdout_path`, exit 3).
- A `repair` or `hand` post without `--owner-order` is held `factory.repair.no_owner_order` (FR-015); no override clears it.
