# Data model: RP-241

## Outcome line (docs/lab/paper/findings/RP-241-outcomes.tsv)

Columns, tab separated: `row_key  outcome  evidence  note`.

- `row_key`: copied exactly from `docs/lab/paper/findings/RP-241.tsv`, same order, 43 lines.
- `outcome`: `closed` | `proposed` | `reopened` | `owner`.
- `evidence`: file:line, `blob:<hex>`, or a recorded result path such as `MidiGenesis-out/rc1/offline/E29-r2/...`.
- `note`: starts with the child id (`RP-336`..`RP-339`, or `-` for a dropped row), then plain-English reasoning. A
  `proposed` note names the change and the acceptance test; an `owner` note gives the exact question as `Owner Q<n>:`.

## Rule (docs/lab/paper/rules/RP-241-constrained-decoding-repair.md)

- Number, one imperative line, `Why:` one line, `From:` at most 3 row keys or RP ids, or a count.
- 5-25 rules, then `Checklist items` and `Prompt guidance`; under 8 KB; no row tables; no quote over 15 words.

## Child status (status.md and the converge report)

- Child id, acceptance line, verdict (`met` | `partly met` | `open`), the rows behind it, and the status research
  proposes (for the research lead to record; research does not edit the ledger).
