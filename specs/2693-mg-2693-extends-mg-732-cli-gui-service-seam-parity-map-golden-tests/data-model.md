# Data model: MG-2693

- Census source: name (`registry`, `map`, `catalog`, `reference`, `compiled`, `file`, `audit`), set of ids, count.
- Output lines: `CENSUS <kind> <source> <count>`, `CENSUS missing <id> in <source>`, `CENSUS dry_run <command>`,
  `CENSUS no_dry_run <command>`, `CENSUS test <name> <count>`; last line `mg2693_parity_census_check <mode>: OK ...`.
- Planted golden: `g_plantSeedOffset` (0 by default; 1 in golden-planted), `g_different` (commands reported DIFFERENT).
