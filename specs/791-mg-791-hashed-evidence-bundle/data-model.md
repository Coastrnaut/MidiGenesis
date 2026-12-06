# Data model: Hashed evidence bundle

## Bundle manifest (`bundle-manifest.json`, schema `midigenesis.r6.bundle_manifest.v1`)

| Field | Type | Rule |
|---|---|---|
| schema | string | `midigenesis.r6.bundle_manifest.v1` |
| run_id | string | the run folder's name |
| files | list | one `{path, part, size, sha256}` per zip entry except the manifest; sorted by path |
| content_root | hex64 | sha256 of the canonical JSON of the `content` files' `{path, size, sha256}` list |
| environment_root | hex64 | the same over the `environment` files |

`part` is `content` or `environment`; `path` is the zip entry name (`content/...`, `environment/...`).

## Environment record (`environment/environment.json`)

| Field | Rule |
|---|---|
| host | `platform.node()` |
| python | `platform.python_version()` |
| whole | run-folder paths moved to the environment part as a whole |
| raw_kept | run-folder paths whose raw bytes are kept because their canonical form differs |

## Verify result (stdout, schema `midigenesis.r6.bundle_verify.v1`)

`outcome` (`verified` or `bundle_mismatch`), `files` (count checked), `mismatches` (list of `{path, reason}` with reason
`sha256`, `size`, `missing`, `unlisted`; `content_root` and `environment_root` as paths for root mismatches),
`content_root`.
