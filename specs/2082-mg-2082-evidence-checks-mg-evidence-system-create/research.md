# Research: MG-2082

## Is a stored-format change needed for "a hash over its own content and its parent's hash"?

- Decision: no. In the MG-3632 store a revision's id is `digestOf(record without id)` and the record holds `parent`
  (the parent's id, itself the parent's content digest). So every id already commits to the whole ancestry (a hash
  chain). What was missing is a check that walks the chain: `revision()` and `scan()` verify one record at a time, so a
  descendant of an edited-and-renamed ancestor still "verifies" alone.
- Alternatives: adding a separate `parent_sha256` field (rejected: duplicates the id, changes every stored id and
  fixture hash).

## Export format

- Decision: PROV-JSON (W3C member submission serialisation of PROV-DM): top-level `prefix`, `entity`,
  `wasDerivedFrom`, `hadMember`; relation records use `prov:generatedEntity`/`prov:usedEntity` and
  `prov:collection`/`prov:entity`; derivations typed `prov:Revision`.
- Rationale: JSON fits mg_evidence output rules; PROV-N or PROV-XML would add a second serialiser.
- Namespaces: URN prefixes (`urn:midigenesis:revision:`, `urn:midigenesis:artifact:`, `urn:midigenesis:prov#`), no web
  address, so nothing suggests a fetch.

## Relation ids

- Decision: `_:d<n>` and `_:m<n>` numbered in sorted order of (child id) and (revision id, role), so output is
  deterministic.
