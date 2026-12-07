# Data model: MG-910

| Entity | Fields | Rules |
|---|---|---|
| Bundle row | path, part (`content`/`environment`), size, sha256 | sorted by UTF-8 bytes of path |
| Bundle manifest | schema `midigenesis.r6.bundle_manifest.v1`, run_id, files, content_root, environment_root | root = sha256 of compact JSON of [{path,size,sha256}] of the part |
| environment.json | host, python (null), raw_kept, whole | pretty form; whole/raw_kept in file order |
| Bundle write result | schema, outcome `bundled`, run_id, files, content_root, environment_root | |
| Verify result | schema `midigenesis.r6.bundle_verify.v1`, outcome `verified`/`bundle_mismatch`, files, content_root, mismatches [{path, reason}] | reasons unlisted, missing, size, sha256, root |
| Compare report | schema `midigenesis.r6.cleanroom_report.v1`, mode `compare`, outcome `identical`/`content_differs`/`invalid_bundle`, reference, candidate, content_differences [{path, kind, offset?}], environment_differences [{path, fields}], invalid [{bundle, mismatches}], commit null, steps [], worktree null, worktree_removed null, main_checkout null, failed_step null | written as JSON (pretty-unicode) and Markdown |
| Table list | schema `midigenesis.r6.table_list.v1`, tables [{id, results}], numbers [{id, result, field}] | ids unique, result files in the bundle |
| Lineage record | prefix, entity, activity, used, wasGeneratedBy, wasDerivedFrom, bundle.r6:record {id, kind, schema} | file `<id with / as __>.prov.json` |
| Lineage check result | schema `midigenesis.r6.lineage_check.v1`, outcome `lineage_ok`/`lineage_broken`, records, broken [{id, reason}] | broken sorted by id; 0 records = broken |
| Lineage query result | id, complete, missing, chain [attributes + id] | |

State: none persisted beyond the written files; every command is a pure function of its inputs.
