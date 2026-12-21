# Research

- **Decision**: `docs/lab/** text=auto eol=lf`. **Rationale**: `text=auto` leaves binary files alone, `eol=lf` overrides
  `core.autocrlf`. **Alternatives**: `-text` keeps bytes too, but lets CRLF enter the repository unseen; one line per
  hashed file misses the next one.
- **Decision**: place both lines above the exact rules. **Rationale**: in one attributes file the last matching line wins,
  and an attributes file in a deeper folder wins over the root file (`results/E-41/pairs.json` is stored with CRLF).
- **Decision**: test with `git checkout-index --prefix` and `-c core.autocrlf=true`. **Rationale**: it is the real
  checkout conversion, on every platform, without touching the working files. **Alternative**: reading the attributes
  only; that would test our reading of Git's rules, not Git.
- **Finding (2026-12-21, 24cd157a13)**: a scan of the hashes written in the repository's records matched 584 files whose
  recorded hash is the LF form and that had no pin; about 20 records hold the CRLF form (past runs). The live checks
  `governance.frozen_files` and `governance.python_policy` read CRLF as LF, so both forms pass there.
