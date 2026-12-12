# Data model: RP-245 (RP-372..RP-375)

## Outcome line (docs/lab/paper/findings/RP-245-outcomes.tsv)

Tab-separated, header `row_key	outcome	evidence	note`.
- `row_key`: `<child id>:<idea ids>` exactly as in the ledger finding (for example `RP-374:i7575`). Unique. 16 lines.
- `outcome`: one of `closed`, `proposed`, `reopened`, `owner`.
- `evidence`: file:line, `blob:<hex>` or a recorded result path; for `proposed` also the change and acceptance test.
- `note`: plain English; for `owner` the exact question.

## Child status (status.md)

- `child`: RP-372..RP-375; `proposed_status`: `done` or `pending`; `against_acceptance`: one sentence per part of the
  acceptance line (met / not met / blocked by ...).

## Rule (rules file)

- Numbered imperative line; `Why:` one line; `From:` at most 3 row keys or RP ids.
