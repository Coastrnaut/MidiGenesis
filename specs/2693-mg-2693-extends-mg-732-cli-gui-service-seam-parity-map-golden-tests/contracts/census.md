# Contract: MG-2693 checks

Each census mode prints `CENSUS planted <name> caught` per in-process plant (FR-008) before its OK line.

- `mg_core_tests mg2693_parity_census_check ac01 <root>` -> exit 0 and `... ac01: OK commands=<n>` when FR-001 (reference
  and catalog sets) and FR-003 hold; else exit 1 with `CENSUS missing ...` lines.
- `mg_core_tests mg2693_parity_census_check ac02 <root>` -> exit 0 and `... ac02: OK ia=<n> commands=<n> dry_run=<d>
  no_dry_run=<m>` when FR-002, FR-004 and FR-005 hold.
- `mg_core_tests r6_cli_parity_check golden-planted <root> <scratch> <transcript>` -> exit 0 and
  `r6_cli_parity_check: OK golden-planted different=plan apply planted=<n>` when exactly plan apply differs and every
  planted map fault fails the map check.
