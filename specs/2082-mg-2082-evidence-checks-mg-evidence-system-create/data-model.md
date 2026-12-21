# Data Model: MG-2082

## Input: stored revision (`mg.revision/1`, read only)

`id`, `schema`, `title` (three digits), `kind` (original, step, final, sibling), `parent` (id or empty), `pair`
(`source_sha256`, `midi_sha256`), `receipts`, `alias`, `status`, `failure`. Identity: `id == digestOf(record without
id) == file stem`.

## Problem codes (per revision)

| Code | Meaning |
|---|---|
| `unreadable` | the file is not a JSON object |
| `digest_mismatch` | id differs from the file name or from the digest of the record |
| `lineage_invalid` | original with a parent, or derived without one |
| `artifact_changed` | a verified revision's artifact is missing or does not hash to its name |
| `parent_missing` | the parent id names no stored revision |
| `parent_title_mismatch` | an ancestor carries another title |
| `ancestor_broken` | an ancestor has its own problem (`detail` names it) |
| `cycle` | the parent walk returns to a revision already seen |

## Output: `mg.evidence.history_verify/1`

`{schema, store (folder name), title (or null), revisions: [{id, file, title, kind, parent, status, intact, problems:
[{code, detail}]}], counts: {revisions, intact, broken}, outcome: verified|failed}`.

## Output: PROV-JSON (`history prov`)

`{prefix: {mgrev, mgart, mg}, entity: {"mgrev:<id>": {prov:type: "mg:revision", mg:title, mg:kind, mg:status},
"mgart:<sha>": {prov:type: "mg:artifact"}}, wasDerivedFrom: {"_:dN": {prov:generatedEntity, prov:usedEntity,
prov:type: "prov:Revision"}}, hadMember: {"_:mN": {prov:collection, prov:entity}}}`. Printed in the pretty form with
sorted keys.
