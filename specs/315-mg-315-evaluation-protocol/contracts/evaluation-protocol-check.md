# Contract: evaluation_protocol_check.py

```text
python -I scripts/evaluation_protocol_check.py [--root DIR]
```

- Reads `DIR/docs/round3/evaluation/protocol.md`, every `DIR/docs/round3/evaluation/records/*.md` except
  `README.md`, and `DIR/docs/research/sources.json`. No network, no subprocess, no writes.
- Exit 0 and last line `evaluation protocol: OK (<w> walkthroughs, <r> records, <a> accessibility checks)`.
- Exit 1 with one `ERROR <file>: <message>` line per defect and `FAIL: <n> defect(s)`.
- Exit 2 when the protocol or register cannot be read.

Self-test: `python -I tests/scripts/test_evaluation_protocol_check.py` copies the live inputs into temp roots,
plants each defect kind, expects exit 1 with the matching message; prints
`evaluation protocol selftest: all <n> defects detected`.
