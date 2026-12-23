# Research: MG-1720

## R1 Reuse the links section
- Decision: run `mg_repo_check docs-check --only links` (no program runs, so no job driver is needed).
- Rationale: one rule set for links; the section already resolves anchors and skips external links.
- Alternatives: a new link scanner (duplicate rules, rejected).

## R2 Planted root
- Decision: README.md with `[a](moved.md)` and `[b](docs/guides/target.md#missing-heading)`, plus docs/guides/target.md
  with a different heading. docs-check reports `LINK README.md:2 missing link target: ...` and
  `ANCHOR README.md:3 no heading for anchor: ...` (tools/repo_check/checks/docs_check.cpp checkLinks); the moved file is
  planted as docs/guides/new-place.md with the README still linking docs/guides/old-place.md. (Implement-time
  correction: the first draft quoted the wording of docs-count, a different check.)
