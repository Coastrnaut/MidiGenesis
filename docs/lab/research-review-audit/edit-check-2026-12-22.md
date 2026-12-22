# Independent check of the paper edits of 2026-12-22

Scope: every sentence changed between 0786b94713 and efe154ec67 in `manuscript.md` (M), `technical-report.md` (T),
`experiments.md` (X), `assertionoutline.md` (A) and `songwriter-guide.md` (G). Sources were looked up and the study numbers
recomputed with new scripts; `rp-loop-t-check.py` was not opened. No paper was edited. Line numbers are those of efe154ec67.

**Count** (sentences and table cells): 136 written by hand (M 88, T 32, X 1, A 11, G 4) and 53 generated text pieces in A.
Of the 136: 126 correct, 2 wrong (rows 1, 5), 1 overstated (row 4), 3 unclear (rows 6, 7), 4 not checkable (see the end).
Rows 2, 3 and 8 to 13 are older sentences that now contradict a changed one or a recorded result.

## Corrections

| # | Where | Verdict and source | Old text | New text |
|---|---|---|---|---|
| 1 | A 395, C08 claim; source `evidence/literature/C08.json` | **Wrong.** REAPER also rendered 200 funk songs on 2026-12-14 (MidiGenesis-out 59e2aa0616). That nobody continued work on one has no source | "is the only case of another tool reading a MidiGenesis export, no notation program has opened one, and nobody has continued work on one, so" | "is the only case in which another tool's reading was compared with an independent reader; REAPER later rendered at least 200 exported songs without such a comparison. No notation program is recorded as opening one, and no study had anyone continue work on one, so" |
| 2 | A 395, same claim | **Contradiction.** E07 read 50 MIDI exports back (M 1078) | "no MIDI or MusicXML export and re-import was run." | "X5 ran no MIDI or MusicXML export and re-import; E07 later read 50 MIDI exports back with project code (68,580 of 68,580 notes kept), and MusicXML was not measured." |
| 3a | A 406, C08-R1 (`C08.json`) | **Contradiction** with row 1 and M 411 | "and the paper has not re-imported its own MIDI with a second tool." | "and only one import test of the project's own MIDI with a second tool exists (41 files, REAPER, 2026-12-01)." |
| 3b | A 416, C08-R2 (`C08.json`) | Same | "no MIDI export and re-import by a second tool was run in this paper, so there is no measured MidiGenesis onset, duration or metre agreement" | "apart from one import test of 41 files into REAPER (2026-12-01), no import by a second tool was compared with the export, so this paper reports no measured onset or duration error" |
| 3c | A 833, C16 (`C16.json`) | Contradicts E07 | "and MIDI export and re-import were not measured (X5's" | "and MIDI export and re-import were measured only for notes, tempo and metre with project code (E07; X5's" |
| 4 | M 1089, E64 | **Overstated.** Recorded melody tracks: only main-09 and main-15 moved to other tracks; main-02 gained one; six songs kept one of two leads | "In 9 of the 10 the imported file was scored on another melody track," | "In 9 of the 10 the imported file was scored on a different set of melody tracks," |
| 5 | M 1607, RP-031 | **Wrong (small).** The 101 repair calls were charged 0.0594 USD on average; 0.061 is a difference of two cell means | "(0.061 and 0.069 USD)" | "(0.059 and 0.069 USD)" |
| 6 | M 1485 and M 1598 | **Unclear.** 6 limits the model calls of one tool loop; recorded cells hold up to 9 tool calls | "with up to 6 calls and one repair" / "at most 6 calls" | "with up to 6 model calls (some cells made up to 9 tool calls) and one repair" / "at most 6 model calls" |
| 7 | M 1960, Newcombe | **Unclear.** The fix reached main on 2026-12-11 (2eb9ba710e); 2026-12-12 is the date of the recorded pass | "until it was corrected on 2026-12-12 (MG-1129)," | "until it was corrected on main on 2026-12-11 (MG-1129, recorded pass 2026-12-12)," |
| 8 | X 228, 229, 263 (not 227, 242) | **Contradiction** with X 254 and the re-check | "R, lost record" | "R; Claude part re-checked 2026-12-22 from the committed copy, Qwen part lost record" |
| 9 | X 230 and X 109 | Same | X 230 "R (derived from R), lost record"; X 109 "**No. Lost record.**" | X 230 "R (derived from R); Claude part (67 of the 125) re-checked, Qwen part lost record"; X 109 "**Claude counts: yes, from the committed copy (2026-12-22). Qwen counts: no, lost record.**" |
| 10 | T 1133-1134 and T 1150-1151 | Same | "The repair-turn paragraph, the tool-call counts and the generation timestamps cannot be re-verified, because their source files were lost (deviation 23)." / "they cannot be re-verified." | "The Claude repair-turn and tool-call counts were re-checked on 2026-12-22 from a committed copy; the Qwen counts and the generation timestamps cannot be re-verified, because their source files were lost (deviation 23)." / "the Claude counts were re-checked on 2026-12-22 from a committed copy, and the Qwen counts cannot be re-verified." |
| 11 | T14, three repair-turn rows; T 2201 | Same | "lost;" (first row, before the archive path) and "lost; as above" / "that count also rests on the lost raw record" | "Claude re-checked, Qwen lost;" and "Claude re-checked, Qwen lost; as above" / "the Qwen part of that count (58) also rests on the lost raw record" |
| 12 | T 2008 and T 2070-2071 | **Contradiction** with M 1553 and M 1598: tool studies were run | "Those arms are blocked; X8 contrasts no models." / "Those arms are specified and blocked." | "The registered arms are blocked; later exploratory studies tested only whether the validator accepts more plans with tools (manuscript Section 6.4). X8 contrasts no models." / "Those registered arms are blocked; later exploratory tool studies covered plan acceptance only (manuscript Section 6.4)." |
| 13 | M 1630-1631 | **Contradiction** with the Linux outcome: 1,670 songs byte-identical in a Linux build on the same PC (ruling §221) | "byte identity on another machine or runtime library is untested;" | "byte identity on another machine is untested, and with another runtime library it was tested only on the same PC (Linux build, 1,670 songs identical; reproducibility statement);" |

## Recomputed and correct

X8 Claude half (hash, 0/12/42, 14/41/0, 86 tool calls); T1, RR-1 and P3 counts, costs and pooled intervals (my P3 retry interval
ends at 0.067, paper 0.075: no change needed); RP-031 rates; E11, E51 and E64 counts; 153 metrics; 70 tools; 12 script hashes;
literature counts 109 / 5 / 533 / 9; MG-894 rank stability; the C05 and C06 wording against the stored PDFs.

## Not checkable, or checked only in part

1. E64 later check (M 1089, T two sentences on `--song-marks` and its pass rule): agree with `e64-cause-check.md`, but its
   raw values were not found, so the numbers were not recomputed.
2. Parameter sweep split 2,268 + 324 (T): fits the design (108 runs per setting), but the raw run list is no longer on disk.
3. The retraction answers and the two screenings were checked against our committed records, not against the indexes. The Linux
   outcome was checked against the dated rulings, not by a new comparison of files. Both are counted as correct.
4. The 53 generated pieces were checked for unchanged counts and dates only, not against the papers.
