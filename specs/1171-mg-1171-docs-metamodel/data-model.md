# Data model: Docs metamodel

## Metamodel file (`manual/metamodel/metamodel.toml`)
- `version` (whole number, starts at 1) and `[[changes]]` (version, date, note).
- `[types.<name>]` for the 7 types `need`, `req`, `design`, `test`, `evidence`, `decision`, `limitation`:
  `prefix` (`NEED`, `REQ`, `DES`, `TST`, `EVD`, `DEC`, `LIM`), `fields` (mandatory field names), `levels` (allowed
  levels), `owner_role`, `chapter`.
- Mandatory fields for every type: `id`, `title`, `level`, `owner`, `source`. Extra mandatory fields: `req`:
  `lifecycle`; `test`: `category`; `evidence`: `revision`, `config`; `decision`: `status`; `limitation`: `scope`.
- `[links.<name>]` for the 6 links: `from` (allowed start types), `to` (allowed end types), `min`, `max` (per start
  record, `max = 0` means no upper bound), `acyclic` (true or false).

| Link | From | To | Min | Max | Acyclic |
|---|---|---|---|---|---|
| derives_from | req | need, req | 1 for system-level req | 0 | yes |
| refines | req, design | req, design | 0 | 0 | yes |
| satisfies | design | req | 0 | 0 | no |
| verifies | test | req, design | 1 | 0 | no |
| evidenced_by | test, req | evidence | 0 | 0 | no |
| supersedes | any type | same type | 0 | 1 | yes |

- `[levels]`: mandatory `stakeholder`, `system`, `component-interface`; optional `detailed-design`, `unit`.
  `need` records are `stakeholder`; `req` records are `system` or `component-interface`; `design` records are
  `component-interface`, `detailed-design` or `unit`.
- `categories` = `automated`, `manual-acceptance`, `daw-device`, `exploratory`.
- `lifecycle` = `proposed`, `current`, `superseded`, `retired`; `refused_lifecycle` = `pending`, `in_progress`,
  `pass`, `blocked`, `not_run`.
- `alias_forms`: `MG_<number>_<FR|SC>_<number>`, `DV_<two digits>` (described in words and checked by plain steps).
- `[reconciliation]`: DM-002 note (DOCMOD versus steer 11.10), DM-003 owner roles, DM-006 manual chapters.

## Record (fixture or manual)
- `id`, `aliases` (list), `type`, `level`, mandatory fields, `links` (table of link name to list of ids).

## Finding
- `file`, `record`, `link` (optional), `rule` (one of the rule names in the contract), `message` (plain words).
  Findings are sorted by file, then record id, then rule.
