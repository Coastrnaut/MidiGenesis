# RP-339, RP-193, RP-411 and RP-031: what is done and what is open

Research, 2026-12-12 EST. Everything here describes exploratory runs. "Out" is the private results folder `MidiGenesis-out`, "tmp" is
`MidiGenesis-tmp`. Text for the papers is in [rp-paid-patches.tsv](rp-paid-patches.tsv); the papers were not edited.

| Item | State | Proposed ledger status |
|---|---|---|
| RP-339 | done when patches PP01 and PP02 are applied | passed |
| RP-193 | in work | - |
| RP-411 | in work | - |
| RP-031 | in work | - |

## 1. RP-339: MGL diagnostics and failed cells

| Finding | Value and denominator | Source of the number | In the papers |
|---|---|---|---|
| Codes outside the register | none in 3,575 seeded faults (25 for each of 143 codes: 119 errors, 24 warnings or notes) and 30 invalid cases | `docs/lab/engineering/rounds/round6/mgl-diagnostic-quality.md` lines 11, 17 and its last section, at 3190b5597 (sha256 717dbbcd...4e83). The current file has the same seeds | not cited before; PP01 (manuscript 3.2), PP02 (technical report 2.2) |
| Codes that no seed reaches | 76 registered codes | same file, "Registered codes without a seed" | PP01, PP02 |
| MGL constructs | 126 = 101 change notes + 9 validated only + 16 recorded only | manuscript line 322, technical report line 375 | cited |
| Same-pitch overlaps lost by the decompiler | 2,521 events in X5; 8 in X8 | manuscript Sections 5.5 and 5.8 | cited; PP01 adds the pointer in the MGL section |
| Tools offered and tools called | RP-031 arm B 30 of 30 cells called a tool, arm C 28 of 28, C2 26 of 26; X8: 6 of the 14 Claude plans and all 28 Qwen plans accepted without a repair turn, the X8 counts from a lost record | rp031-report-v2.md Table T1; manuscript Section 5.8 | cited |
| Failed X8 cells | 46 of 229: 37 without a compiler diagnostic, 4 syntax, 3 unknown names, 2 other checks. A grammar could have prevented at most 4, or 7 with the names listed in it | manuscript Section 5.8 and Table 7 | cited; PP01 adds the pointer |
| Grammar prompting helped more in other small languages | literature, no count of ours | `paper/archive/review-wave2/pl.md` from line 88; `paper/counterarguments.md` line 21 | kept there; no number is needed in the MGL section |

Limit: the seeds come from the same register that they check. The census shows that the diagnostics are consistent with the register, not that
they are useful or that model-written plans fail in these ways.

**Evidence line for the ledger:** "Census (3,575 seeded faults, 143 codes, 30 invalid cases; no unregistered code), construct counts and the
46 of 229 failed cells cited with denominator and source in manuscript 3.2 and 5.8 and technical report 2.2 (rp-paid-patches.tsv PP01, PP02)."
