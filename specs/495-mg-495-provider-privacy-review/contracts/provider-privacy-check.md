# Contract: provider_privacy_check.py

```text
python -I scripts/provider_privacy_check.py [--root DIR]
```

- Reads `docs/guides/provider-privacy-notice.md`, `docs/round3/research/provider-privacy-review.md`,
  `docs/research/sources.json` under DIR. Offline; no subprocess; no writes.
- Exit 0, last line `provider privacy: OK (<n> provider sections, <s> sources, 0 blanket claims)`.
- Exit 1: one `ERROR <file>: <message>` per defect, then `FAIL: <n> defect(s)`. Exit 2: unreadable input.

Self-test `python -I tests/scripts/test_provider_privacy_check.py` prints
`provider privacy selftest: all <n> defects detected`.
