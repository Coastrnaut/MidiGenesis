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
