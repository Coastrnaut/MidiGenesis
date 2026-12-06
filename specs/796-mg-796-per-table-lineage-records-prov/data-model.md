# Data model: Per-table lineage records (PROV)

## Table list (`midigenesis.r6.table_list.v1`, input)

| Field | Type | Rule |
|---|---|---|
| schema | string | `midigenesis.r6.table_list.v1` |
| tables | list | `{"id": string, "results": [bundle-relative result paths, at least one]}`; ids unique |
| numbers | list | `{"id": "E-NN/<field>", "result": path, "field": top-level result field}`; optional |

## Lineage record (PROV-JSON, output; one per table or number)

| Section | Content |
|---|---|
| prefix | `{"r6": "urn:midigenesis:r6:", "prov": "http://www.w3.org/ns/prov#"}` |
| entity | table/number, result, manifest, entry, fixture, exe, seeds (each with `prov:type`, hash attributes) |
| activity | `r6:render/<id>` (`r6:Render`), `r6:run/E-NN` (`r6:Run`, `r6:commands`: list of `[program, *args]`) |
| wasGeneratedBy | `{"prov:entity", "prov:activity"}` |
| used | `{"prov:activity", "prov:entity"}` |
| wasDerivedFrom | `{"prov:generatedEntity", "prov:usedEntity"}` |
| r6:record | `{"id", "kind": "table"/"number", "schema": "midigenesis.r6.lineage.v1"}` (top-level bundle attribute) |

Hash attributes: `r6:sha256` (result, manifest), `r6:entry_sha256` (entry), `r6:manifest_sha256` and `r6:set_sha256`
(fixture), `binary_sha256_informational` and `r6:version_json` (exe), `r6:values` (seeds).

## Lineage check report (`midigenesis.r6.lineage_check.v1`)

| Field | Meaning |
|---|---|
| outcome | `lineage_ok` or `lineage_broken` |
| records | number of records checked |
| broken | `[{"id", "reason"}]` sorted by id |
