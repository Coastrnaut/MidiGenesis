# Research: MG-4143

## R1 Where the code is decided

- Decision: the writer gives each refusal a code that says what went wrong; only the command line turns a code into
  an exit number, through one table (`chartRefusalCode`, src/cli/main.cpp:201-206).
- Rationale: the MCP tools return the writer's codes, so a new code there keeps the two front ends equal (the MCP/CLI
  parity rule of tests/mcp/chart_cli_parity_check.cpp:169-176).
- Alternative: string matching on messages in the command line. Rejected: fragile and invisible to MCP.

## R2 chart-write and chart-morph through the table

- Decision: replace `fail(5, ...)` for writer refusals (src/cli/main.cpp:2638) with `chartRefusal(error, dialect)`.
- Effect beyond the routes: codes already in the table move from 5 to 2 on these two commands, exactly as they exit on
  chart-extract: `chart.extract.request` (a morph request with an unknown dialect or no section), `chart.extract.lane`,
  `chart.extract.policy` and `chart.extract.section` (morph extracts the part through extractChart). Search of tests,
  scripts and docs (2026-12-22): no reader expects 5 for any of them on chart-write or chart-morph.
- `chart.extract.stale` and `chart.extract.straddle` are not in the table and stay 5 (AC-3).

## R3 Unknown strategy

- Decision: before the rule check (src/mgl/chart_writer.cpp:559-562), a strategy that is not a non-empty string naming
  a catalog id (`GeneratorRegistry::builtin().contains`) gives `chart.morph.strategy_name` "Unknown strategy 'ID':
  list the strategies with chart-morph --catalog". A known id that is disabled or not an existing-part performance
  strategy, and a bad seed, keep `chart.morph.strategy`.
- Rationale: the catalog that `chart-morph --catalog` lists is `registry.list(true)` (src/mgl/chart_writer.cpp:485-499),
  the same registry, so "unknown" means "not in the list the user can read".

## R4 Unknown dialect and lane

- chart-write: `chart.write.dialect` and `chart.write.lane` keep their codes; the messages name the value
  ("Unknown dialect 'jazz': specify funk or industrial", "Unknown lane 'NOPE' in this dialect"); a missing dialect keeps
  "Specify funk or industrial". Both codes join the table (2); `chartRefusal` appends the dialect's lane codes for
  `chart.write.lane` as it does for `chart.extract.lane`.
- chart-morph: the request reaches extractChart first, so an unknown dialect is `chart.extract.request` and an unknown
  lane `chart.extract.lane` (both 2 once R2 is in place). The extract request message names the dialect when one was
  given ("Unknown dialect 'jazz'; supply source, dialect and a 1-based section"), so the value is named.
- chart-replace: the dialect refusal gets its own code `chart.replace.dialect` (2) with the value; the other
  `chart.replace.request` refusals (schema, stray field, sizes) stay 5.

## R5 Track names

- `analyze --melody-track NAME`: no track with exactly NAME (or an empty NAME) → exit 2 "--melody-track: no track named
  'NAME'". Two tracks named NAME, or a drum, percussion or silent track → exit 5 with today's messages.
- `chart-write --notes-from-midi F --track NAME`: no track of F named NAME (silent ones included) → exit 2
  "--track: no MIDI track named 'NAME'". A named track without notes, or no `--track` with several sounding tracks,
  keep exit 5 and today's messages.

## R6 A file that is no chart

- Decision: extractChart refuses with `chart.extract.unreadable` (exit 4) when the source is empty, or when the reader
  stops on a fatal line (`doc.fatal`), or when it found neither a PAT nor a SECTION line. The check runs on the
  compiled document; when compiling fails, the text is read once more (readChart) to tell "no chart" from a chart whose
  expansion fails (which keeps its own code and exit 5).
- Placement: after the request and stale checks (a wrong `--source-sha256` stays stale, 5) and before the section and
  strict-check refusal (`chart.extract.base`, 5).
- Alternative: treat every reader error as 4, as `chart lint` does. Rejected: AC-2 keeps "a chart with a rule problem"
  at 5, and MG-3765 kept a section past the end at 5 on purpose.

## R7 Occurrences JSON inputs

- Decision: `readJsonFile` gives "io" for a file it cannot read and "parse" for text that is not JSON (empty included);
  callers exit 3 for "io" and 4 for "parse" with the message "--OPTION is not JSON". The `join --trace` loop exits 4 for
  text that is not JSON. MIDI inputs and JSON of the wrong kind are unchanged.

## R8 AC-4: readers of these codes

Search on 2026-12-22 (scripts/, tests/, docs/; holdout paths excluded):
- scripts/experiments/review/chart_review.py:104 raises ValueError for 2, 4 and 5 alike: no change.
- scripts/experiments/review/accept.py:272 and chart_review.py:143 call `analyze --melody-track` with a lane name read
  from the chart and fail on any non-zero exit: no change.
- scripts/experiments/review/morph_stdio.py:36, 119 read exit 2 of `review-stdio`, not of these routes: no change.
- tests/cli/chart_midi_analysis.cmake:72-74 expects 5 for four melody names; two of them match nothing
  (`14 Electric Piano`, `missing`) and now expect 2: updated.
- tests/cli/occurrence_lock.cmake:93 expects 3 for an existing `--out`, not a JSON input: no change.
- docs/cli/README.md:3688-3707 and docs/guides/troubleshooting.md:133-146 describe 2 as usage and 4 as parse in general
  terms that already fit: no change.
