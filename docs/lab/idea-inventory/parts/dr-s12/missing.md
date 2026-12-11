# dr-s12 missing and partly done (citation-health.json, RP-180 data)

All rows concern the paper's source register, not product behaviour.

## Register correctness
- R-IDEA-41200 (partly done): counted preprints with a found version of record lack a recorded disposition; the paper cites "preprint" where a venue exists.
- R-IDEA-41201 (partly done): two needs_check candidates look like false matches and have no disposition.
- R-IDEA-41203 (partly done): one work under two keys (ComposerX, Yuan) can be double counted; current duplicate count is by key only.
- R-IDEA-41205 (missing): an internal experiment (x7) sits in the literature register.

## Checks and tooling
- R-IDEA-41202 (missing): no lint for year, type, title-format and empty-field problems in the register.
- R-IDEA-41204 (missing): counted works without an index result have no recorded retraction status.
- R-IDEA-41207 (missing): incomplete citing pages are stored without a warning.
