# Cluster drafts 009 (E4): codex-wave-026/027 b and child-b rows

Drafts for the one b row and the one child-b row of reader-receipts/claude-ledger-crosswalk-codex-027.tsv
(claude-ledger-crosswalk-codex-026.tsv has none). No ids are allocated and there are no ledger edits. The owner has
decided nothing on either draft. Ledger read at origin/main a0b5a15d6 and origin/records/g-r8-7 (9cfb4d2f1); code read
on origin/main a0b5a15d6. Each gap was verified in code.

Grouping follows steer.md 11.7.97 item 2: rows share a draft only when the action, preconditions, artifact and acceptance
all match; a shared subsystem is only a label. Each AC row is one behaviour that can fail on its own. Every row runs
offline (zero outbound connections, 0 USD) on synthetic fixtures, and touches no holdout. Each row has a passing fixture
and a planted wrong implementation that must fail.

| draft | source rows | kind | nearest item | AC rows |
|---|---|---|---|---|
| DRAFT-CRIT-LOCAL-REPAIR | codex-wave-027:9 (child b of an r pending record; Codex 11.7.100 item 1) | new id (MG-219, MG-748 and MG-749 have passed; cycle-time rule 8) | MG-219 (pass), MG-748 (pass), MG-749 (pass), MG-803 (pending) | 3 + planted fixture PF-1 |
| DRAFT-GUI-SCREEN-SOURCES | codex-wave-027:53 (b) | new id (MG-669 and MG-893 have passed) | MG-669 (pass), MG-893 (pass) | 3 |

## DRAFT-CRIT-LOCAL-REPAIR: a cleared diagnostic is not shown as a repair unless the target bar changed

**Source (record, kept).** docs/lab/round6/tools/blocks/a6_cost_critique.py at blob 929e13c21 (pin f91f77541). The
historical study outcome is lines 102-103 ("the deterministic critic misled on 2 of 4 songs in the MCP trial") and
470-471 (RT-C05-1). It stays a record: the row is `r pending (record; research RP id awaited)`, suggested RP-254, n=4,
and no listening benefit or causal attribution follows from it (Codex 11.7.100, reasoning).

**Counterexample (traceable).** The mechanism is in the same source: the critic "measures deviation from the song's own
median" (a6_cost_critique.py:339-340), flips are "caused by the song-median normalisation" (354-355) and a flip "is
reported as a property of the typicality design" (367). In code, each slice's deviation is its value minus the median of
its kind (src/analysis/localization.cpp:137-147; `typicalBar/typicalTrack/typicalPhrase`,
include/midigenesis/analysis/localization.h:50) and a slice is flagged when |deviation| >= 0.15. So a target bar whose
own notes are unchanged can stop being flagged when remote bars move the median (Codex: hold the target bar and track
fixed, change only remote bars; codex-wave-027.tsv:9).

**Verified gap (origin/main a0b5a15d6).**
- src/orchestration/critique_iteration.cpp:265-273 accepts a round when the total finding load (sum of |deviation|,
  :70-73) drops by the margin and the finding count does not rise. Nothing checks that the flagged target slice's events
  changed, and nothing reports how the reference statistic (the kind median) moved between before and after.
- MG-749's `ConsistencySlice` (include/midigenesis/orchestration/critique_check_consistency.h:17-25) carries value and
  flagged but not the typical value, so it counts flips without reporting the drift, and it compares seeds, not an edit.
- MG-748 scores persistence on the (faulted, original) pair only (src/orchestration/critique_counterfactual.cpp:223);
  in that pair the remote bars never change, so a remote-only change is never tested.
- No ledger item (MG-001..MG-1224), backlog.md entry or spec covers it (searched "song median", "typical value",
  "without local change", "unrelated bars").

**Operator action.** The musician sees a finding on bar B of track T, asks for a local change to bar B (manual edit or a
critique-iteration round) and looks at the diagnosis afterwards.

**Preconditions.** A song with at least 8 bars and one flagged bar slice (B, T) on a registered metric.

**Artifact.** The before/after diagnosis record of the round (the critique-iteration round entry, or the GUI/CLI
diagnosis view that reads it).

| AC | behaviour | passes when | planted wrong implementation that must fail |
|---|---|---|---|
| AC-1 | Locate the affected bar | For the flagged finding, the record names bar B and track T and the supporting note ids from that bar; on a planted fault at B the locator overlaps B within +/-1 bar and the right track (reuses MG-748's mention rule as the existing control) | A locator that names the bar with the largest global change, or any bar of the right track |
| AC-2 | Report drift in the reference statistic | The before/after record gives the target slice's raw value before and after, the kind median (typical) before and after, and the deviation split into "local value changed" and "reference moved"; on fixture PF-1 it reports local change 0 (within the 0.005 precision of MG-749) and a non-zero reference change | A record that reports only the finding count or total load, or only the after-state typical value |
| AC-3 | Establish that the requested local change happened | The finding is shown as resolved only when the target bar's own events (pitch, start, duration, velocity, track) differ from before in the way requested; a cleared finding with unchanged target events is shown as "cleared by reference drift, bar unchanged" | A check that treats "finding no longer flagged" as resolved, or that counts any change anywhere in the song |

**Planted failing fixture PF-1 (must fail the wrong implementation).** Take a synthetic 8-bar song where bar 5 of
track 1 is flagged (deviation 0.18 against the bar median). Leave bar 5 and track 1 byte-identical and change only bars
1-3 (unrelated bars) so the bar median moves by about 0.05 and bar 5's deviation falls below 0.15. A diagnosis, round
acceptance or UI that now shows bar 5 green (resolved, or the round accepted as a repair of bar 5) fails AC-3; a record
that does not show the median shift fails AC-2. Control PF-1c: edit bar 5's own notes so its local value moves into the
band with the other bars unchanged; it must be shown resolved, with local change non-zero and reference change 0.
Today's code accepts PF-1 when the load drop meets the margin (critique_iteration.cpp:271): predicted failure only, no
test was run.

**Kept apart.** AC-1 can pass while AC-2 and AC-3 fail (correct locator, green after drift); AC-2 can pass while AC-3
fails (drift reported, but still shown resolved); AC-3 can pass while AC-2 fails (refuses the false repair without
saying why). The E47 RT-C05-1 measurement (MG-803, pending) stays a run, not this product behaviour.

**Nearest items.** MG-219 (pass; critique iteration, "traceable before/after"), MG-748 (pass), MG-749 (pass), MG-803
(pending run), MG-480 (pass; reviewer dashboard). No id has been allocated. The owner decides.

## DRAFT-GUI-SCREEN-SOURCES: the GUI bundle export screens against reference sources that the person chooses

**Source.** codex-wave-027:53. docs/lab/round6/prompts.md:894 (R6-008 design: "Run the near-literal screen ... from `midigenesis_ws studio screen --json` ..., MCP and GUI export; ... reports ... compared sources with their declared provenance label"). Lines 877-879 give the acceptance: the report always has the detector, version, threshold and source labels.

This repeats a theme already found in other passes: RR12-0001 (rr-12) and RR08-0019 (rr-08) both say there is no reference picker and the GUI export stays not_screened. DRAFT-07a (drafts-002.md:816) covers what an alert contains, not how the GUI chooses sources.

**Verified gap (origin/main a0b5a15d6).**
- src/gui/mainwindow.cpp:1617 sets `opt.originalityScreen = true; // MG-669: originality_screen.json (no reference picker yet: outcome not_screened)` and never sets `opt.screenSources`.
- src/export/package.cpp:850-851 screens against `opt.screenSources` only.
- src/analysis/originality_screen.cpp:161 returns `not_screened` when the source list is empty.
- `git grep -i originality` over src/gui, src/qt and src/workspace_qt finds only mainwindow.cpp:1617.
- The studio CLI export (src/cli/studio/studio_album_export.cpp:191-193, MG-893) copies the window and also passes no sources.

As a result, every GUI bundle export reports not_screened. MG-669's spec records this as a reversible lead decision (specs/669-mg-669-originality-screen-as-a-product-command/spec.md:91-93, 177-178), and MG-669 passed.

**Operator action.** In the studio window, the person chooses one or more reference melodies, each with a provenance label, and exports a bundle.

**Preconditions.** An open song, plus at least one reference melody file with a declared provenance label.

**Artifact.** originality_screen.json in the exported bundle, listed in manifest.json.

| AC | behaviour | passes when | planted wrong implementation that must fail |
|---|---|---|---|
| AC-1 | Chosen sources reach the screen | GUI export with a reference identical to the song's melody: `sources` lists that reference with its provenance label and `outcome` is `hit` | The current code, which writes `not_screened` with empty `sources` |
| AC-2 | A non-matching reference is screened, not skipped | GUI export with an unrelated reference: `outcome` is `clear`, `threshold` is 0.35 marked uncalibrated, and the label is kept | An export that drops the label or reports `not_screened` when a source was given |
| AC-3 | The source choice is accessible | The picker and the export run by keyboard alone, and the picker has a screen-reader name | A picker that only works with the mouse, or has no accessible name |

**Nearest items.** MG-669 (pass; not amendable under cycle-time rule 8), MG-893 (pass), MG-085 (pass). MG-770 (pending) calibrates the threshold, not this route.

No id has been allocated. The owner decides.
