# Overlap slice 001: missing and partly done ideas

Independent second read of 28 paths at pin f91f77541 (receipts in receipts.tsv, sealed before any earlier inventory row
was looked at). Ids R-IDEA-12000..12046. The dup-of notes in ideas.tsv were added afterwards from a grep of
parts/*/ideas.tsv.

## Writing music in MGL (generate, edit)

- **R-IDEA-12005 Re-meter transform (missing).** No MGL transform moves a 4/4 motif into 3/4, so the EP pilot dropped
  a planned 3/4 closer. Same finding as R-IDEA-6640.
- **R-IDEA-12004 Diatonic transforms (partly done).** TRANSPOSE and INVERT are chromatic. Only FOLLOW HARMONY moves
  notes by scale steps, so a planner has to pick intervals and axes by hand to keep a motif in key.
- **R-IDEA-12002 Engine span check at plan time (partly done).** Engine minimum spans are measured (MG-636) and a
  section that fails falls back to another engine with a note. Nothing warns when the plan is written, so a narrow pad
  band quietly rules out the piano engines.
- **R-IDEA-12039 No genre field in MGL (missing).** A plan cannot state a genre, so the genre a plan was meant to have
  cannot be checked.

## Export and similarity (export)

- **R-IDEA-12017 MusicXML drops (partly done).** MG-648 now reports dropped tempo changes, key changes, duplicate
  pitches and unequal chord durations. The export still loses them.
- **R-IDEA-12034 Wider similarity screen (partly done).** The near-literal screen now ships in the CLI and MCP
  (MG-669). It is not verified that the reference screen uses the wider re-rhythmed and inner-voice representations
  of MG-743.

## Study arms with no id (research)

- **R-IDEA-12008 Direct note-writing arm (missing).** Plan-then-compile has never been compared with an LLM writing
  notes directly. This is the main untested part of claim C01.
- **R-IDEA-12012 Single agent vs separate role agents at a matched budget (missing).** This is C04's own named test.
- **R-IDEA-12023 Same open weights, local vs hosted (missing).** Without this arm, locality cannot be separated from
  configuration (C11).
- **R-IDEA-12037 Local Qwen repeatability (missing).** E01 covers the engines only, not the local model.
- **R-IDEA-12025 Cap-hit rate (partly done).** The counters exist (MG-678). Measuring the rate is left to E13.

## Build and records (other)

- **R-IDEA-12045 Byte-reproducible build (partly done).** /Brepro is set, but path trimming is off by default and a
  rebuild changed most binary hashes.
- **R-IDEA-12046 Paper record upkeep (partly done).** Stale RP-104/105 baselines are still open (R-IDEA-7711). Not
  re-verified here.

## Status disagreements with the earlier rows (for the merge)

- R-IDEA-12009 is implemented because `studio adherence` reports plan_vs_brief. R-IDEA-7686 says partly done, since
  compile still accepts a plan that does not match the brief.
- R-IDEA-12033 is implemented (MG-695, MG-743 and MG-746 all passed). R-IDEA-7713 says partly done.
- R-IDEA-12021 is ledgered (MG-779 E15) and R-IDEA-7699 says partly done. Both agree that no payload is captured.
- R-IDEA-12017 is partly done and R-IDEA-7697 says implemented. The drops are reported now, but not preserved.

## Deferred, outcome-bearing content (noted, values not used)

- C05.md:5-6: an own-run observation about the diagnosis tool, and P1a tool-call counts per provider. This is paid
  exploratory material that counts tool calls only. It records no applied edit and no audible change.
- C12.md:20: §4 exploratory cost and the local model's share of reasoning output (paid exploratory).
- C18.md:6: pointers to the RC1 E31/E32 rulings (§42, §53). The rulings file was not opened.
- The offline X1-X8 counts quoted in the argument nodes come from earlier paper experiments. They were read in context
  and are not copied into any idea row.
- paid-supplement-row-draft.md: the budget lines (lines 43-44) are a spend plan and get no row.
