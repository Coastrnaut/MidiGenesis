# RP-218 deviation 003 (2026-12-10, before any case ran)

Source: the non-writer check check-deviations-002.md, item M-1. Written by the research lead.

- **M-1 (cause 2): fixed.** Before any timing comparison, both event lists are rescaled to a common ticks-per-quarter: the least common multiple of the two files' values. Cause 2 (host rounding) applies only to a difference that remains after this rescaling and is at most 1 tick. A 1-tick export defect is still checked first, as note 002 says.

| Item | Severity | Disposition |
|---|---|---|
| M-1 | minor | fixed |
