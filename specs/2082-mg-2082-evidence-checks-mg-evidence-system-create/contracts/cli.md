# CLI contract: MG-2082

## `mg_evidence history verify --store DIR [--title NNN]`

Schema `mg.evidence.history_verify/1`. Exit 0 outcome `verified`; exit 5 `evidence.validation.history` when any listed
revision is not intact (the result, with outcome `failed`, is still printed, as run-all does for its exit 5);
exit 3 `evidence.io.store` when `--store` is not a folder. Read only.

## `mg_evidence history prov --store DIR --title NNN [--out FILE]`

Result: the PROV-JSON document. Exit 5 `evidence.validation.history` when the title has no revisions or any of its
revisions is not intact (nothing written); exit 3 `evidence.io.write` when `--out` cannot be written. Writes only
`--out` (atomic replace).
