# Data model: Recipe lifecycle and promotion (MG-1069)

All documents are closed JSON objects (unknown member refused as `recipe.lifecycle.bad_table` for the table and
`recipe.lifecycle.bad_request` for inputs), written canonically (sorted keys, LF).

## Lifecycle table `mg.recipe.lifecycle/1`

| Member | Type | Rule |
|--------|------|------|
| schema | string | exactly `mg.recipe.lifecycle/1` |
| entries | array of Entry | sorted by (recipe, version, use_case); no duplicate key; at most 4096 |

### Entry

| Member | Type | Rule |
|--------|------|------|
| recipe | string | recipe id (MG-1068 grammar) |
| version | integer | 1..999 |
| use_case | string | `[a-z][a-z0-9_]*`, 3..48 |
| roles | array of string | non-empty, unique, each a role of the recipe, in recipe role order |
| status | string | `candidate`, `promoted`, `demoted`, `retired` |
| grade | string | `technical`, `paired` (`listening` reserved, refused) |
| label | string | fixed per grade (below) |
| recipe_sha256 | string | 64 hex, canonical recipe document hash at decision time |
| strategies | array of string | per role `role=strategy@version`, recipe order |
| generator | string | build version, reference only |
| decision | object | `{file, sha256}` of the latest decision record |

Labels: `technical` → "technical checks only; not listening-validated"; `paired` → "paired technical comparison; not
listening-validated".

Derived at read time: `stale` (recipe_sha256 or any strategy version differs from current), `no decision` (no entry).

## Decision record `mg.recipe.decision/1`

| Member | Rule |
|--------|------|
| schema, kind | kind ∈ `candidate`, `promote`, `demote`, `retire` |
| recipe, version, use_case, roles | as Entry |
| status, grade, label | resulting values |
| reviewer, date | from arguments (`[a-z0-9_.-]{1,48}`, `YYYY-MM-DD`) |
| recipe_sha256, strategies, generator | as Entry |
| run | `{listing_sha256, index_sha256, songs, attempts_complete}` |
| songs | per evidence song: `{manifest, manifest_sha256, midi, midi_sha256, seed, roles:[{role, notes, lowest, highest, ok}]}` (paths relative to the run folder) |
| checks | `{passed, failures:[{song, role, check}]}` |
| pairs | null or `{with:{recipe,version}, items:[{seed, a_midi_sha256, b_midi_sha256, a_notes, b_notes}], differences, limitations}` |
| reason | string, required for `demote` and `retire` |
| callers | null or `{file, sha256, count}` (retire) |
| migration | null or `{file, sha256, from, to}` (retire) |
| previous | null or the replaced entry (as stored) |

## Caller map `mg.recipe.callers/1`

`{schema, recipe, version, root_listing_sha256, scanned, callers:[{path, sha256, kind}]}`; `kind` ∈ `manifest`,
`project`; path order; at most 10000 files scanned, 8 MiB each.

## Migration approval `mg.recipe.migration/1`

`{schema, from:"id@version", to:"id@version", reason, reviewer, date}`; `to` must resolve in the catalog; `from` ≠
`to`; reason non-empty.

## Transitions

| From \ kind | candidate | promote | demote | retire |
|-------------|-----------|---------|--------|--------|
| no decision | candidate | promoted | refused (`recipe.lifecycle.no_entry`) | refused (`no_entry`) |
| candidate / promoted / demoted | candidate | promoted | demoted | retired |
| retired | refused (`retired`) | refused | refused | refused |

`promote` with failing checks → refused when there is no promoted entry; when the entry is `promoted`, the record is
written with kind `demote`, status `demoted` and the failures (FR-011, US4-4).

## Refusal codes (`recipe.lifecycle.*`)

bad_table, bad_request, no_evidence, evidence_integrity, stale_evidence, version_unchanged, checks_failed,
no_listening_evidence, unpaired, table_changed, missing_rationale, callers_unmigrated, no_entry, retired, no_delete, exists; plus
MG-1068 `recipe.unknown`.
