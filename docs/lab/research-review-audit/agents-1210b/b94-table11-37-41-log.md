# b94: Table 11 rows 37-41 (2026-12-10)

Doc-only research agent, research/paper. Table 11 (manuscript Section 6.3) had rows for items 22, 23, 25, 26-36 and
42-50 but none for deviation items 37-41. Nothing was built, run, sent or committed. Outcome-blind: the new rows hold
process facts only (what changed, why, the owner approval as recorded under the item, the evidence class); no RC1 or
later-study value, no result field and no run status. deviations.md, v2/deviation-log.md and the other frozen or
registered files were read and not edited.

Sources: `docs/lab/paper/deviations.md` items 37-41 (lines 242-256, each with its *Approval* line: 37 owner-directed,
38-41 owner-approved, all 2026-12-09); style of the neighbouring Table 11 rows 36 and 42-50 (b92 log).

Method: one perl pass over `docs/lab/paper/manuscript.md` in raw mode; the anchor `| 42 | ` counted exactly once
before the edit; new rows converted to CRLF and inserted directly before row 42. After: 1657 lines (was 1652; +5
rows), 1657 CRLF, 0 bare LF, `file` reports CRLF. Only manuscript.md was edited (plus this log).

## E1. Table 11, rows 37-41 inserted between row 36 and row 42 (new lines 994-998)

- Old: (no rows; row 36 was followed directly by row 42)
- New:
```
| 37 | MIDI lane (owner-directed): research-share room left after the RC1 exploratory supplement (item 36) and the 100 USD reserve go to MIDI-lane batches; the reserve is spent only through a separate, labelled unfrozen build (one change: the reserve share selectable and capped at 100 USD; own folder and sha256 manifest outside the frozen binary folder); no RC1 stage, supplement block or offline entry uses it, and every RC1 line records a binary sha256 matching the frozen manifest; not evidence, not RC1, not pooled | Section 6.4 |
| 38 | Reproduction, Track A redefined (owner-approved): a Linux build of the frozen commit (GCC or Clang preset, no patch) on the evidence PC under WSL2 re-derives the RC1 offline results from the saved inputs and stored outputs with zero paid calls, under tolerances fixed before any output; a same-host, cross-platform recomputation, never called an independent-host reproduction; adds no RC1 estimate | Reproducibility statement; SLOT I |
| 39 | Reproduction, A-ind (owner-approved): the owner's Mac (macOS arm64), a separate computer, builds the frozen commit with no patch and re-derives the RC1 offline results with zero paid calls; labelled "independent host, cross-platform, same project team", not an independent-group reproduction; floating-point values compared under cross-architecture tolerances fixed before any output, counts, ids, labels, categories, signs and decisions exactly; a build that needs a patch makes the leg "not reproduced (platform patch needed)"; adds no RC1 estimate | Reproducibility statement; SLOT I |
| 40 | Reproduction order Windows, then Linux, then macOS (owner-approved): step W, a same-host recomputation with the frozen binaries requiring exact equality, comes first, is reported as a repeatability check and never as an independent reproduction, and is reviewed by research before the Linux leg starts; it replaces the earlier "Windows recompute check (diagnostic)" label; adds no RC1 estimate | Reproducibility statement; SLOT I |
| 41 | The next engineering round may merge into the main branch, and gating may resume, once research rules in writing that the last evidence line has ended, while the MIDI lane (item 37) still runs (owner-approved); no engineering build or gate writes into the frozen binary folder or runs in the quiet window, and reproduction (items 38-40) uses only the frozen commit, its binaries and the stored outputs, never the main branch; no evidence input changes | Reproducibility statement |
```

Beside column: item 37 is the MIDI lane, described with the later MIDI-lane studies in Section 6.4; items 38-40 are
the planned reproduction steps, named in the reproducibility statement and in Slot I's re-execution sentence; item 41
concerns only engineering merges and the reproduction inputs, so it sits beside the reproducibility statement.

## Checks

- Rows per item after the edit (`^| N | ` in manuscript.md): items 26-50 each exactly 1. Items 22, 23 and 25 have 1
  each, item 24 none (Section 4.5 says Table 11 also lists 22, 23 and 25; unchanged).
- Section 4.5 "Summary of items 26-50" (lines 529-553): its text on items 37-41 matches deviations.md. Item 37 "the
  MIDI-lane reallocation, not evidence" appended 2026-12-09; items 38-40 the reproduction route and order (step W on
  Windows, Linux Track A on the same host, macOS A-ind on a second host of the same team); item 41 the merge of the next
  engineering round after research's ruling that the last evidence line has ended, while the MIDI lane runs, with
  evidence and reproduction on the frozen commit, binaries and stored outputs only. Not changed. Its "None has run"
  sentence is pre-existing text and was not re-checked against any run record (outcome-blind).

## Follow-ups

- None required. Optional: Section 4.5's item 37 sentence does not mention the reserve's separate unfrozen build; Table
  11 row 37 now states it, so no change was made.
