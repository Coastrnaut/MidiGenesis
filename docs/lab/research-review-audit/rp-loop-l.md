# Research loop group l: overlap screens, copy guards, genre scope (2026-12-22)

Fifteen items, one row each in `rp-loop-l.tsv`. Code was read on main f4571623222; no product program, build or test was
run. Results: 7 covered, 3 duplicate, 2 met, 2 needs-run, 1 needs-engineering.

**Main finding.** The overlap screen is built and reachable. Its best mode is not the one people get. On the project's own
planted pairs (`src/analysis/originality_error_rates.cpp:13-15`):

| mode | copies missed, of 160 | false hits, of 100 | F0.5 (worked out by hand from the counts) |
|---|---|---|---|
| `top` (the default everywhere) | 100 | 10 | 0.68 |
| `all_voice` | 20 | 82 | 0.67 |
| `combined` | 20 | 9 | 0.93 |

The pairs are made up, 20 per kind, with songs of at most 100 notes. They say nothing about real music. F0.5 also depends on the mix of pairs.

## Engineering tasks (no MG id found for any of them)

**ENG-1. Offer and recommend the combined mode on every route (RP-611).** The command and the studio page start on `top`.
MCP `score.screen` has no mode input (`src/mcp/tools/inspection_tools.cpp:461-500`). The export bundle always writes `top`
(`src/export/package.cpp:1603-1608`), and `studio export --originality-screen` takes no references
(`src/cli/studio/studio_album_export.cpp:369-374`), so it always says "not screened". The studio page says "No shared passage was
found" after a top-line search (`src/gui/originality_panel.cpp:50`).
Change: add the mode to MCP and the bundle; keep today's output when it is left out. Start the studio page on `combined`. A clear result
in `top` says that inner voices and changed rhythms were not searched. Put the error counts per kind of copy in the report.
In `combined`, say that the spans decide, not the threshold.
Test: a copied inner voice is a hit through CLI, MCP and studio in `combined`; an old call gives the same bytes. Planted
failure: MCP ignores the mode and reports clear.
Nearest ids, all pending: MG-1808 AC-1 (same result on three routes), MG-1553 AC-1 (a clear result names what was not
screened), MG-1552 (export against a reference). None changes the default or adds the mode.

**ENG-2. Tick resolution of references given through MCP (RP-611).** `score.screen` takes reference notes "in ticks" (line
610) but has no resolution field, and the screen assumes 480 per quarter (`src/analysis/originality_screen.cpp:82`, `:131`). If the
project uses 960 and the caller passes project ticks, every step looks twice as long. The rule for exact shared runs then
fails, and the beat counts are wrong. The six-note share uses ratios and is not affected, so the loss is a short quote from
a long tune. Change: an optional `ppq` per reference; the text states that 480 is assumed without it.
Test: a project at 960 with a two-bar quote from a 64-bar reference in project ticks is a run hit. Planted failure: 480 is
still assumed and the quote is missed.

**ENG-3. Three missing kinds of test pair (RP-643, RP-582; small).** Add to `tests/core_standalone/originality_error_rates_check.cpp`:
a copy moved between major and minor, a copy under new chords, and a shared dominant-tonic cadence as a pair without a copy.
Publish the new counts. Planted failure: the cadence pair is counted as a copy.

**Small notes.**
- "Uncalibrated until experiment E04 reports" is out of date (`originality_screen.cpp:329`, the threshold help, `docs/cli/README.md:3980`).
  E04 reported and gives no miss rate. MG-2155 AC-1 (pending) has the new wording. The guide lines 3280 and 3980 omit `--mode`.
- `runGuard` and `injectionScan` (MG-2153, passed) are called only by tests: the same kind of gap as in `rp-loop-handoff.md`.
- "A raga with a drone" gives `drone_meditation` without a warning, because "drone" is an alias (`src/generators/preset_alias.cpp:48`).

## Run protocols (offline, no model calls, 0 USD)

**P-582 (RP-582, RP-643).** `mg_core_tests originality_error_rates_check measure`, once, from a published build; record its
sha256. It has fixed made-up songs: 13 kinds, 20 pairs each, 3 modes. Valid when the totals equal the table above. Report hits
per kind and mode, and F0.5 per mode. There is no threshold to pass: the result is the table, for made-up pairs only.

**P-768 (RP-768).** Songs: the four `docs/lab/songs/*_E.mgl`. In copies, set the lead engine to `phrase_sentence`, then to
`phrase_compound_period`, with `PARAM chord_snap = 1` and `PARAM unit_bars` 1, 2, 3 and 4; seeds 1, 2, 3. That is 96 results.
For each: `midigenesis mgl compile PLAN --seed N --out S.mid --project S.mgproj`, then `midigenesis_ws studio analyze --all
--input S.mgproj --json` (its own `--seeds` option gives no copy figures per seed). Read the strong-beat chord-tone share,
motif recurrence and `lead_repetition`. Pass, per engine and size: mean chord tones at least 0.85, mean recurrence at least 0.75 and no run under
0.70, at most 1 consecutive bar copy. These are the technical report's proposed limits. Report the share of copied bars and the
longest repeat without a limit. Sizes 1 and 3 have no earlier numbers, so a miss there is a finding, not a regression.

## For the owner and the paper lead

- **Owner question (already in RP-372, not new):** may a new sample of model-written motifs be screened against the approved
  OpenEWLD and Mutopia copies, and reported only as a lower bound?
- **Technical report (proposed, not edited).** Line 670 still lists "the screen's stored provenance" as open; MG-669 and
  MG-3807 store it. Table T2 has no row for the screen, which now runs from the command line, MCP and the studio with planted
  error counts. Line 1792 (RQ19) still lists the command, planted controls and commonness weighting as missing; labelled cases
  and a chosen operating point are still missing. No result changes. No error was found in the manuscript for its pinned build.

## Searches and what was not checked

- Engineering ledger words: originality, reference overlap, memoris, near-copy, near-duplicate, copy guard, plagiar, loop
  target, all-voice, combined mode, screen mode, default, ppq, ticks per, tick unit, resolution, unit_bars, phrase_sentence, false hits, operating point,
  public domain, commonness, genre field, idiom, strategy tag, microton, 12-TET, tuning, western, cultural, repertoire scope,
  swing, degenerate band, tempo range, recurrence bound, synthetic, pinned model id.
- Not checked: whether any named test passes today; the screen on real music; ENG-2 by a run (it follows from the code); the
  protocol commands, taken from the guides; main after f4571623222. No corpus or dataset file was opened.
