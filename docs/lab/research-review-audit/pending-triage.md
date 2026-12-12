# Pending research items: what is left (2026-12-12 EST)

Each of the 529 pending items of the research ledger has one disposition in [pending-triage.tsv](pending-triage.tsv). This file sums them up.
The ledger itself was not changed.

Sources: `docs/lab` on `research/paper` at 02cb160f8 (the file paths and line numbers are from that commit) and the engineering ledger on `origin/main` at eb9109643.
RP-300 and RP-419 are listed here because the ledger queue marks them "partial". The other items in the queue are left out.

## Counts

| Disposition | Items |
|---|---:|
| answered | 39 |
| closed by decision | 122 |
| engineering | 218 |
| doc-only, worth doing | 71 |
| duplicate | 49 |
| low value | 30 |
| **Total** | **529** |

Of the 71 doc-only items, 46 are small and 25 are medium. 5 of the medium ones (RP-228, RP-229, RP-230, RP-231, RP-232) are
parked by the owner until after the next release candidate. They stay on the list but are not work for now.

Of the 218 engineering items, 189 name an MG item and 29 contain an ask without one. In 52 items every named MG item has passed.
"Passed" means that the feature exists. It does not mean that the research acceptance was run against it, so those items need one short check before they close.

## Doc-only items, in the order to do them

| # | Item | What to do | Size | Files |
|---:|---|---|---|---|
| 1 | RP-300 | Correct six fill-sheet sentences; the exact lines are in record-trace.md | small | rev11-fill-sheets.md; rc1-disclosure-register.md |
| 2 | RP-419 | Say in the reproducibility section which run files are stored and which are missing | small | paper/manuscript.md Reproducibility statement; record-trace.md section 2.1 |
| 3 | RP-334 | Remove the claim that plan against flat plan was never tested | small | paper/argument-nodes/C02.md lines 4, 20, 36; paper/candidate-studies.md |
| 4 | RP-293 | Apply the waiting patches P25 to P31 and rebuild the registers | small | paper/evidence/literature/C06.json, C08.json, C19.json; rev18-reconciliation.md; manuscript-patches.tsv |
| 5 | RP-261 | Apply the author-list patches P13 to P23 in the same rebuild | small | paper/evidence/literature/C03.json, C05.json, C06.json, C11.json, C12.json, C16.json, C20.json; paper/bibliography.bib; manuscript-patches.tsv |
| 6 | RP-588 | Apply patch P05 to the C05 node; reread C19 and C20 | small | paper/argument-nodes/C05.md, C19.md, C20.md |
| 7 | RP-031 | Fill the adherence cells of the RP-031 report when the scoring step ends | medium | paper/v2/rp031-report-v2.md; paper/manuscript.md |
| 8 | RP-193 | Fill the supplement report; its values already exist | medium | agents-1210b/rp193-supplement-report.md |
| 9 | RP-339 | Add the agreed sentence on 3575 recorded variants | small | paper/manuscript.md; wording in paper/findings/RP-241-outcomes.tsv row 38 |
| 10 | RP-411 | State the MIDI-lane plan stops with their denominator and build | small | paper/manuscript.md Section 6.4; paper/technical-report.md |
| 11 | RP-777 | Add one section on rejected ideas, with the reasons | small | paper/findings-backlog.md |
| 12 | RP-278 | Settle or name the 7 links without an accepted verdict | small | paper/evidence/literature/; paper/manuscript.md Section 8.2 item 18 |
| 13 | RP-391 | Show the one reason below the three-link target in its claim node | small | paper/argument-nodes/; lit-register-left.tsv |
| 14 | RP-383 | Say per claim whether a counter-evidence search was run | small | paper/counterarguments.md; paper/search-log.jsonl pointers; paper/argument-nodes/C02.md, C08.md, C15.md |
| 15 | RP-390 | Say per claim whether an unread work could move the verdict | small | paper/manuscript.md Section 8.2 item 18; paper/claim-evidence-matrix.csv notes |
| 16 | RP-274 | Fill in the later status of the open code-mismatch rows | small | round6/paper-code-mismatches.md; paper/technical-report.md Section 11 |
| 17 | RP-294 | Update the paper package list | small | paper-package-manifest.md |
| 18 | RP-425 | Add cost per finished plan and the share of cells with a tool call | small | paper/manuscript.md Section 6.3; rc1-supplement-block-checks.md |
| 19 | RP-210 | Finish the combined T1 and T2 report (6 of 24 blocks) | medium | lanes/t1-t2-reports.md; t1-report.md |
| 20 | RP-685 | Trace or mark as unverifiable the "2 of 4 songs" figure | small | paper/exp/; paper/manuscript.md Section 5.6 |
| 21 | RP-673 | Write down why MG-287 and X6 disagree | small | paper/technical-report.md Section 6; paper/rules/ or a short note |
| 22 | RP-354 | Replace or define the word "calibrated" | small | rc1-disclosure-register.md; paper/manuscript.md |
| 23 | RP-542 | Say in the limits that 11 leads were never read | small | paper/manuscript.md Section 8.2 item 18; paper/search-design.md |
| 24 | RP-709 | Write one rounding rule | small | paper/rules/; paper/manuscript.md Section 4.4 |
| 25 | RP-413 | Write one rules file for later studies | small | new file under paper/rules/ |

Items 1 to 6 fix text that is wrong today. Item 7 waits for the scoring output. Items 4 to 6 need one run of `integrate.py`, so they go together.

## Engineering asks without an MG item, by subsystem

**AI song writing** (5)

- RP-428: Use the harmony, percussion, counterpoint and expression specialists in the AI song flow, or say in the product that they never run. The cadence part is MG-2036.
- RP-437: Keep the scoring tools out of the writer's tool list in a comparison, and flag answers that stopped at the tool-loop limit.
- RP-516: Write one part into an existing song and leave every other part unchanged.
- RP-658: When a request cannot be met, name the rule that blocks it. MG-1545 separates hard from soft rules only.
- RP-724: Decide whether a mode with the role tools off should exist (MG-1213 (passed) only counts the uses).

**Analysis and metrics** (2)

- RP-449: Report the key as "cannot be estimated" when there are no pitched notes (MG-2043 is near).
- RP-713: Rename the metric field "confidence" and report "unknown" when the input is missing.

**Build and release** (3)

- RP-438: Make two builds of one commit byte-identical, or list the bytes that may differ.
- RP-453: core.redaction_long_input has too little time margin on shared CI machines.
- RP-773: Adopt or close the two ratchet rules P3 and P7 and the process asks with them.

**Cost and budget** (3)

- RP-439: A cost ceiling per song that stops the song and keeps what is finished.
- RP-557: Give budget that one role leaves unused to the roles still working. The comparison study itself will not run.
- RP-716: Store the billed charge and the settings with each bench cell.

**Docs and guides** (3)

- RP-740: provider-operations.md lines 358-362 describe an automatic local fallback; match it to the rule that no switch is silent.
- RP-756: Correct the stale guides (undo in the composer guide, threats T01 and T20, Python in troubleshooting, SoundFont limits).
- RP-774: Apply rows E2 to E5 and E7 of engineering-wording.tsv and check that transcripts are really deleted.

**Evidence tools** (4)

- RP-650: integrate.py still cuts 98 verdicts and 189 titles in the generated register (ask E3 of the literature fix).
- RP-692: Apply the six corrections to the engineering source register (S170 to S172, S431, S453, S971).
- RP-697: Run-all must refuse to close while an entry is still live.
- RP-735: Fix the citation matcher faults.

**Import and export** (5)

- RP-522: A report of what a MIDI import repaired or dropped.
- RP-524: Record the SoundFont and its licence beside an audio export.
- RP-597: An export that is interrupted must leave MIDI and metadata from the same take. The resend part is MG-2570.
- RP-623: Check ties and full measures in MusicXML.
- RP-672: Tests that the MIDI reader refuses oversized ticks, meta and system messages, and that the Enter key works in the views named.

**Provider and privacy** (1)

- RP-738: Record which version of the provider's terms applied to each paid key (MG-1155 is near).

**Workspace and recovery** (3)

- RP-283: Name the test for each end-user failure, cancel and recovery path. The known ones were fixed by MG-828 to MG-835 (passed).
- RP-706: Test two processes writing the ledger at the same time (MG-1151 and MG-2147 are near).
- RP-759: Tests for the 15 partly tested and 4 untested user flows.

## What was not settled

- **RP-266:** no record of the mock dry run on the frozen build was found. It is closed because it can no longer come before the paid run, not because it was done.
- **RP-228 to RP-232:** kept visible because the owner parked them, although nobody may work on them now.
- **RP-285 and RP-592:** part of the work needs web lookups. Without them only a limit line is possible.
- **RP-444:** the paper text was checked, but not whether every script was committed before its run.
- **RP-589 and RP-590:** the sources and nodes exist. Whether every correction reached them was not compared one by one.
- **MG matches:** found by searching titles, scopes and acceptance texts. No product test was run and no build was used.
