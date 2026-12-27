# Quickstart: optional owner trial and decision rule (MG-3543)

The trial is the owner's free choice and never a gate step (Round 8 amendment 001). It takes about five minutes and
saves nothing in Live.

## Trial (when the owner wants)

1. In Live 12, open the trial set the private prototype wrote: the file whose name ends in `-TRIAL.als` in
   `MidiGenesis-tmp/industrial/ableton-study/out/`. Open no other file in `out` or `work`; some hold made-up plug-in
   data.
2. Look for:
   - no warning on opening;
   - 20 lanes with clips (of 26 named lanes);
   - 12 locators;
   - 112 BPM;
   - one 5/4 bar at bar 81 (the prototype report names its locator).
3. Close without saving.
4. Tell the lead what was seen; the lead records it in this item's ledger notes.

## Decision rule

| Outcome | Next step |
|---|---|
| All five signs seen | The owner decides whether to reverse MG-295's "no .als generation" line. If yes, a new id builds research.md section 10, then repeats the trial with the owner's own template. |
| A warning, missing lanes or clips, wrong tempo or metre | Record exactly what was seen; adjust the file sketch; no build. |
| The owner does not run it | The item stays a study; MidiGenesis keeps the plain MIDI import route (research.md section 8). |

## Study check (no Live needed)

- Every finding in research.md carries [pub], [repo] or [proto]; no sentence claims Live behaviour as tested.
- `git diff --stat <branch base>..HEAD` lists only files in this spec folder.

## Result

Study written 2026-12-18 (about 07:40-08:10 EST); documents only, no build or test run.

- Sources read in full: the ledger row; MG-295's spec (out-of-scope line); docs/guides/professional.md (Live and
  REAPER sections and DAW table); cmake/owner/ableton_import.cmake; Round 8 amendment 001; the private prototype
  report of 2026-12-12 and its scripts' headers (gzip container confirmed there).
- research.md: 36 table rows of findings, each labelled [pub], [repo] or [proto] (the section 9 comparison table
  summarizes labelled rows); public pages seen only as search summaries are marked "summary".
- No sentence claims Live behaviour as tested; the five "only Live can prove" items are listed as untested.
- Trial: 5 look-for items, no save, optional, with a next step for each outcome.
- Files changed from 207b7608f: only this spec folder (the Spec Kit pointer `.specify/feature.json` is restored
  before hand-off). No private file, song title, section name or song data is committed.
- Ledger: the item stays a study (pending). It is not recorded pass from this work; the lead records the owner's
  trial outcome if and when the owner runs it.
