# Data Model: MG-1094

## Sanitizer cell (`sanitizers.tsv`)
`sanitizer` (`address+undefined` | `thread` | `address-msvc`), `toolchain` (`windows-msvc` | `linux-gcc` |
`linux-clang` | `macos-appleclang`), `state` (`run` | `not supported` | `not run`), `log` (CI run URL or file, required
for `run`), `findings` (integer), `reason` (required unless `run`). One row per sanitizer x toolchain.

## Matrix row (`platform-matrix.tsv`)
`toolchain`, `commit` (40 hex, the same for all rows), `build` (`pass` | `fail` | `not run`), `tests` (`pass` |
`fail` | `not run`), `counts` (`passed/failed/skipped`), `compiler`, `qt`, `runtime`, `os`.

## Declared difference (in `platform-matrix.tsv`, section 2)
`test`, `platform`, `reason`.

## Review record (`review.md`)
Commit; one line per dependency check (`governance.sbom`, `governance.qt_attribution`, `governance.distribution`) with
result and log; walkthrough line `observed <who> <date> <notes>` or `not evaluated`.
