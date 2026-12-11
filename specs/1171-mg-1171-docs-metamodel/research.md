# Research: Docs metamodel

## R1. File format of the metamodel
- Decision: TOML (`manual/metamodel/metamodel.toml`).
- Rationale: readable by people, comments allowed, read by Python 3.12's standard `tomllib` with no extra package.
- Alternatives: JSON (no comments, harder to read); YAML (needs a package and has surprising type rules); Sphinx-Needs
  settings written straight into `conf.py` (ties the model to one tool's version-sensitive options, steer 11.8.3).

## R2. Own rule check versus Sphinx-Needs warnings only
- Decision: own standard-library check, plus Sphinx-Needs settings derived from the same file.
- Rationale: link options of Sphinx-Needs change between versions (steer 11.8.3); a separate check keeps the rules
  stable and runs before the lock exists. Both read one file, so the model is still defined once.
- Alternatives: Sphinx-Needs `needs_warnings` and constraints only (tool-version coupling, needs the full build to
  check one rule).

## R3. Cycle rule
- Decision: cycles are forbidden for `derives_from`, `refines` and `supersedes`; `satisfies`, `verifies` and
  `evidenced_by` cannot form cycles because their start and end types differ.
- Rationale: steer 11.8.3 "cycles for hierarchical relations". A depth-first walk with a visiting set finds a cycle and
  names its records in order.

## R4. Count rules
- Decision: each link type states `min` and `max` per start record (for example a `req` at system level needs at
  least one `derives_from` to a `need`; a `test` needs at least one `verifies`; `supersedes` at most one). A `need`
  without any `req` deriving from it is allowed (MG-1176 records "none yet").
- Rationale: steer DOC-V4 warns against fake one-to-one links, so only minimums that carry meaning are set.

## R5. Verification categories and lifecycle words
- Decision: `automated`, `manual-acceptance`, `daw-device`, `exploratory`; lifecycle `proposed`, `current`,
  `superseded`, `retired`.
- Rationale: steer 11.8.3 and DOC-V9; `retired` covers obligations dropped with a signed reason (MG-1177).

## R6. Where DM-002, DM-003 and DM-006 go
- Decision: inside the metamodel file (a `[reconciliation]` table and `owner_role` and `chapter` fields per type).
- Rationale: keeps the model in one place and adds no prose document to the count.
