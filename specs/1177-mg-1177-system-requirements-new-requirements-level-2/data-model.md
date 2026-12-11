# Data model: System requirements

## System requirement (record, type `req`, level `system`)
- MG-1171 fields plus mandatory `acceptance` (plain words, written for this record) and `verification` (one of
  `automated`, `manual-acceptance`, `daw-device`, `exploratory`); `lifecycle` (`proposed`, `current`, `superseded`,
  `retired`); `aliases` (each obligation it carries or merges).
- Links: `derives_from` to at least one `need` (else `orphan`).

## Obligation (row of generated `build/docs-inputs/obligations.tsv`)
- `folder` (full spec folder name), `id` (`FR-NNN` or `SC-NNN`; an amendment that restates an id replaces its text, see spec FR-003),
  `text`, `commit`.

## Disposition row (row of `manual/requirements/obligation-dispositions.tsv`)
- First line `# pinned <commit>`; columns `folder`, `id`, `alias`, `disposition`, `targets`, `reason`, `signer`, `date`,
  `protected` (`yes` or empty).
- `carried`: `targets` one or more `REQ-` ids. `merged`: exactly one `REQ-` id. `limitation`: exactly one `LIM-` id.
  `retired`: empty `targets`, non-empty `reason`, `signer` `owner` or `lead` (`owner` when `protected` is `yes`), `date`.

## Findings
- `disposition-row`: missing obligation, duplicate row, unknown disposition, bad target, unsigned or wrongly signed
  retirement, pinned commit differs from the obligations file.
- `orphan`, `copied-acceptance` as in the spec.

## Count report
- obligations, carried, merged, limitation, retired, system requirements, orphans.
