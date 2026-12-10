# Round 8 amendment 002: documentation tooling (Sphinx, MyST, Sphinx-Needs) reconciled with steer 11.10

Date: 2026-12-10. This is a forward amendment. Owner, PM session 12:22 EST, relayed verbatim: "yes, reconcile the master
plan". `round8-master-plan.md` and the planning files are not edited, and their historical text stays as it is. This file
states how those lines are read from now on, and it governs where it differs from them. Above it stand CLAUDE.md and
the owner's own words. It extends section 2 of amendment 001, which covered row A only.

## Superseded lines

| Where | Text (short) |
|---|---|
| round8-master-plan.md:37 (decision row A) | "No Sphinx/MyST/Sphinx-Needs or renderer project" |
| round8-master-plan.md:616 | the same "no Sphinx" rule in the documentation section |
| round8-master-plan.md:1192 (row 25B) | the "isolated Sphinx rendering" exemption, worded as a temporary exemption |
| round8-master-plan.md:1388 | "DM-031 Sphinx configuration: Retired: no Sphinx" |
| round8-master-plan.md:1390 | "DM-033 Needs model: Retired: no Sphinx-Needs" |
| planning/F43-final-documentation.md:11 | "No archive and no Sphinx" (its "no archive" part is unchanged) |

These are superseded by:
- steer.md section 11.10, the owner's answers (resolved against round8/integ 3294afcef);
- CLAUDE.md at 547e7db7f, the owner's amendment of 2026-12-09 that names the docs system as the second Python exception;
- the backlog at b83304152, Wave P and DV-01..DV-12.

## What holds instead

- Sphinx, MyST and Sphinx-Needs run only in one locked docs environment:
  - pinned versions and wheel hashes, licences recorded, no automatic downloads;
  - used by a separate docs CI job and one local docs command.
- Documentation is never a CMake target, a build or test-preset step, a gate step or a product build input. No product
  build, test or runtime reads `manual/`. The docs environment never builds the product, runs CTest, calls a provider
  or writes ledger status.
- Wave 0 starts only on the owner's activation after the evidence lane.
- DV-01..DV-12 are backlog handles. No MG ids are allocated for them by this amendment.
- Unchanged: fewer than 40 documents in total (at most 39), and the nine-file manual target for MG-1100 (owner
  2026-12-10, "Manual in 9 files (Recommended)").
- No documentation work starts from this amendment.
