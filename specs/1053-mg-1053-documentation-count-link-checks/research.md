# Research: MG-1053

## R1 Document definition
- **Decision**: extension list (.md .markdown .rst .adoc .txt .html .htm .org .tex) plus well-known root names
  (README, LICENSE, NOTICE, CHANGELOG, CONTRIBUTING, SECURITY, CODE_OF_CONDUCT) at any extension, anywhere in the tree.
- **Rationale**: the owner's limit is on documents a reader would open; placement must not matter (AC01).
- **Alternatives**: docs/ only (loophole, rejected); content sniffing for every file (slow, noisy; used only for unknown).

## R2 Unknown prose
- **Decision**: a non-document UTF-8 text file whose first non-blank line is a Markdown heading (`# ` + text) and that
  no `data` rule names is `unknown` and fails.
- **Rationale**: catches a guide renamed to `.dat`/`.json`-like names (AC02) with a cheap, exact rule.

## R3 Exemption rules
- **Decision**: TSV `<pattern>\t<kind>\t<reason>`; kinds tool-config, data; refuse empty reason, unknown kind,
  patterns `*`, `**`, `**/*`, or `<top>/**` (whole top-level folder).
- **Rationale**: only explicitly approved config exempt (AC03); folder-wide exemptions were the hidden loophole.

## R4 Links
- **Decision**: local links through `brokenLinks`; source links `https://github.com/<o>/<r>/(blob|tree|commit)/<id>[/...]`
  need a 40-hex id, and with `--commits FILE` must be listed; other scheme links reported as external, not checked.
- **Rationale**: offline (AC04); the known-commit list is produced by the caller (git) outside the check.

## R5 Spec absence and citations
- **Decision**: `--require-no-specs` flags any `specs/` file; `--citations FILE` (`<path>\t<commit>`) checks 40-hex and
  path absence; reachability shown by `docs_spec_absence.cmake` with git in a disposable repo (commit present then
  folder removed: `git cat-file -e <id>:<path>` succeeds; a made-up id fails).
- **Rationale**: the check starts no process; R8F02-AC04 owns the full lifecycle.

## R6 Native independence
- **Decision**: `--reads FILE` (MG-1006 reads.tsv) with `--product-reader NAME` (repeatable): a row whose reader is a
  product reader and whose path is counted fails; a product reader with status `not traced` fails (no evidence is not
  "no reads").
