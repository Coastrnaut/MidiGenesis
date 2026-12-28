# Data model: MG-4721

No stored data changes. Folder roles during one `album export --overwrite` run:

| Role | Name | Created by | May be removed by this run |
|------|------|-----------|----------------------------|
| Workspace (DIR) | as given | the person | never |
| Target (T) | `--out`, normalized (R7) | the person or an earlier export | only when it is an unchanged earlier export (FR-013: every entry a listed file with a matching hash, plus `manifest.json`); then it is the one pre-existing folder the export replaces: renamed to the set-aside name in step 3, removed in step 5 (FR-003) |
| Temporary album folder | `<T>.mgtmp-<16 hex>` | this run (exclusive create) | yes |
| Set-aside old target | `<T>.mgold-<16 hex>` (fresh, checked absent, not claimed exclusively) | this run (rename of T) | yes, only after the new album is in place, the two-way identity re-check passes, the copy is again an unchanged export (FR-016) and is not itself a link or junction (FR-012); then all or nothing (FR-015); otherwise kept and named |
| Any other folder (old `.mgold`, `.mgtmpN`, ...) | any | not this run | never |
| A target inside DIR through another path | `--out` (UNC, admin share, mapped drive, bind mount) | the person | never: refused by the identity walk upward from T (FR-002, J4721b N1) |
| A target that is a link or junction | `--out` | the person | never: refused with `--overwrite` before anything is opened (FR-012) |

Lifecycle: checked -> written (temporary) -> old set aside -> new in place -> old removed (or kept and named). A failure
before "new in place" returns to the starting state.

`studio listen packet`: `<key-dir>/staging-<16 hex>` (this run, exclusive) is the only folder it removes, after a success
and after a failure.
