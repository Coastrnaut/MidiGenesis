# Research: MG-1125

## R1 Retire mechanism
- Decision: `git rm`; no archive folder.
- Rationale: owner 2026-12-09 "delete, not archive"; history stays in git.
- Alternatives: archive folder (rejected: owner); archive tag (needs separate authorization; not part of this feature).

## R2 Merge verification
- Decision: target heading existence check plus reviewer sign-off.
- Rationale: merged prose is rewritten for its volume; byte checks would fail by design.
- Alternatives: text-similarity threshold (rejected: arbitrary, flaky).

## R3 Wave records outside specs/
- Decision: `tests/fixtures/r8_waves/*.tsv`.
- Rationale: the spec folder is never edited after its gate; TSV is outside the document count.
