# Data model: MG-4721

No stored data changes. Folder roles during one `album export --overwrite` run:

| Role | Name | Created by | May be removed by this run |
|------|------|-----------|----------------------------|
| Workspace (DIR) | as given | the person | never |
| Target (T) | `--out` | the person or an earlier export | never removed; renamed to the set-aside name only in step 3 |
| Temporary album folder | `<T>.mgtmp-<16 hex>` | this run (exclusive create) | yes |
| Set-aside old target | `<T>.mgold-<16 hex>` | this run (rename of T) | yes, only after the new album is in place |
| Any other folder (old `.mgold`, `.mgtmpN`, ...) | any | not this run | never |
| A target that is a link or junction | `--out` | the person | never: refused with `--overwrite` before anything is opened (FR-012) |

Lifecycle: checked -> written (temporary) -> old set aside -> new in place -> old removed (or kept and named). A failure
before "new in place" returns to the starting state.

`studio listen packet`: `<key-dir>/staging-<16 hex>` (this run, exclusive) is the only folder it removes.
