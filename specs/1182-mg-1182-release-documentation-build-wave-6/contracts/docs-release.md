# Command contract: MG-1182

`python -I manual/_env/docs.py release --version V [--pdf]`

- Reads: `manual/`, `manual/release-allowlist.tsv`, `tests/fixtures/wave_audits/release-<V>.tsv`, the release record.
- Writes: only `build/manual/release/<V>/`.
- Output: one line per finding, `<CODE> <page> <path or link>: <plain message>`, then `release docs: OK (<n> pages)` or
  `release docs: <k> findings`.
- Exit 0 built with no findings, 1 findings or build failure (nothing published either way), 2 bad option or unreadable
  input.
- Docs CI: a manually started `release` step in `.github/workflows/docs-ci.yml` runs the same command and keeps the
  output as a job artifact for owner review only.
