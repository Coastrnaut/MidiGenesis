# MG-3617 · F10 Versioned capability interface for the catalogue

Programme row F10 (MGCHART-TAKEOVER.md on steer/codex, owner decision 115). Depends on F09 (MG-3616); F04-F09 are on
the same group branch (feat/f04-f09-catalogue), so the audit results this interface publishes land with it.

## Scenarios

1. A reviewer, script or later reader asks what the catalogue offers. It reads one versioned description of every
   registered strategy, disabled ones included: identity, version, family, roles, seed policy, parameter contracts with
   audited units, and which existing-part surfaces reach it (performance profile, policy selector, policy action).
   Given the same source, two clean builds give byte-identical descriptions.
2. An engineer removes a strategy or changes a parameter's unit. The compatibility test fails and names the id, the
   parameter and the change. It passes again only after a migration row with a reason is committed.
3. An existing reader (the chart-morph catalogue listing, the MCP tools, catalog_review.py) keeps working unchanged.

## Requirements

- FR-1. One Qt-free native authority derives the description from the live registry and the existing-part adapter
  tables. Nothing else hand-maintains a copy; the committed snapshot tests/catalog/metadata.json is regenerated from it.
- FR-2. Each entry carries id, name, version, category, prefix, roles, enabled, seed policy, sustained flag, parameters
  (name, unit, min, max, default, integer, opt-in, truncated), one primary class (profile, action, selector, other) and
  the surfaces (profile with declared fields, effect, constraint, adapter table, percussion-only and attack-motion flags;
  policy selector; policy action). Entries are sorted by id.
- FR-3. The document names its schema (midigenesis.catalog-metadata), schema_version 1 and its unknown-field policy
  (ignore). A reader refuses another schema name or another major version; it ignores unknown fields.
- FR-4. Breaking changes against the committed snapshot: a removed identity, removed parameter, changed unit, bounds,
  default or integer flag, a lost surface or a changed class. Each fails until tests/catalog/metadata-migrations.json
  has a row with that id, parameter (if any), kind and a non-empty reason. Additions and unknown fields never fail.
- FR-5. Every parameter has an audited unit (MG-3615); "unspecified" fails the check.
- FR-6. `midigenesis catalog --metadata` prints the same document, read only. Existing outputs (catalog listing,
  chart-morph --catalog, MCP tools, generator output and fixture hashes) are unchanged.

## Success criteria

- SC-1. catalog.f10_metadata: two derivations in one process are identical, the committed snapshot equals the current
  derivation, no breaking change is undeclared and no unit is unspecified.
- SC-2. catalog.f10_metadata_negative detects every planted case: removed identity, changed unit, bound, default,
  integer flag, removed parameter, lost profile, migration with and without reason, unknown fields, addition, new
  major version, other schema, duplicate historical id, duplicate registration, missing registration, disabled row.
- SC-3. tests/catalog/fixtures.json and every existing catalogue test are unchanged.

## Assumptions

- Units come from the F08 audit table; a parameter name keeps one unit across strategies unless an explicit per-id
  override says otherwise.
- The snapshot is a test artefact, not documentation; the CLI reference line in `midigenesis --help` describes the view.
