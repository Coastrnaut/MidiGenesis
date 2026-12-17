# Contract: twists in `midigenesis factory prompt` (MG-3667)

`midigenesis factory prompt --sheet FILE.json --brief POOL.json --number N --out-dir DIR`

- A sheet file may carry `variants` and `assign` (data-model.md). The prompt's `manifest.json` then holds `variant`.
- The summary line ends with ` variant <id>` when the sheet has variants.
- Refusals (exit 5, nothing written): `factory.sheet_variant` for a bad table, rule or slot, and for a mod-rule sheet with a single brief (number 0); `factory.sheet_slot` for a slot marker inside a variant text.
- There is no command that edits a written prompt.
