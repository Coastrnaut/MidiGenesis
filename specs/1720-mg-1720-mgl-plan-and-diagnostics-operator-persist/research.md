# Research: MG-1720

## R1 Reuse the links section
- Decision: run `mg_repo_check docs-check --only links` (no program runs, so no job driver is needed).
- Rationale: one rule set for links; the section already resolves anchors and skips external links.
- Alternatives: a new link scanner (duplicate rules, rejected).

## R2 Planted root
- Decision: README.md with `[a](moved.md)` and `[b](docs/guides/target.md#missing-heading)`, plus docs/guides/target.md
  with a different heading. The check reports `broken link moved.md (no such file)` and `(no such anchor)`, as its
  own self-test fixtures show (tools/repo_check/checks/docs_count.cpp:620-621).
