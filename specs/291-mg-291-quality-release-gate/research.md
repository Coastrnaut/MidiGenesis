# Research: MG-291 Quality release gate

## Sources (register, no new entries)

- S033 Lerch et al. 2025 (evaluation targets output vs use): the gate separates technical conformance from
  listening and usability evidence.
- S041 Yin et al. 2023 (blind listener ratings did not follow algorithm sophistication) and S042 Theis et al. 2015
  (model scores and perceived quality can be independent): no automatic criterion may stand in for listening.
- S087 Nosek et al. 2018 (preregistration): human thresholds are written before data exist.

## Decisions

### D1 How "all tests green" is evidenced
- **Decision**: a recorded JUnit run produced by `quality_gate.py run`; the CTest check verifies its coverage of the
  currently registered tests instead of re-running them.
- **Rationale**: a CTest cannot run the whole suite including itself; recording plus coverage keeps it honest.
- **Alternatives**: parse `LastTest.log` (format not stable); require a CI artifact (owner/CI-dependent).

### D2 Forbidden wording
- **Decision**: terms are stored as fragment tuples and joined at run time; matching is case-insensitive on word
  starts; scanned: tracked text files (git ls-files) and all commit messages reachable from HEAD; AI attribution
  trailers are scanned in commit messages only.
- **Rationale**: the repository must stay free of the terms, including the gate itself.

### D3 Secrets
- **Decision**: key-shaped strings (provider key prefixes, private-key armour) assembled from fragments; credential
  file names; files named like the local key file are never opened (name check only). Fake fixtures containing
  "fake" or "not-real" are allowed, mirroring `policy.repo_hygiene`.

### D4 Role-profile and metric counts
- **Decision**: Qt-free `quality_probe` prints `{"role_profiles": n, "metrics": m}`.
- **Alternatives**: regex over source files (fragile; rejected).

### D5 Owner evidence states
- **Decision**: H1 reads `docs/protocol/human-evidence.json` (status pending -> blocked; complete -> owner review);
  O1 reads the benchmark's `blocked_arms`; O2 checks that no final-evaluation report exists; H2, O3, O4 have no
  evidence file yet and are blocked with the file they will need (`docs/release/owner-evidence/*.json`, owner-written).

### D6 Usability minimum (default)
- 5 participants, 5 tasks, >= 4/5 unaided completion per task, recorded consent, no personal data committed.
  Reversible by the owner; recorded as a project default, not a standard.
