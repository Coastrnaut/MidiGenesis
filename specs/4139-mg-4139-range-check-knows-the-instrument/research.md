# Research: MG-4139

## R1 Fault (confirmed by reading main ddf6e82066)
- voice_counterpoint_instruments.cpp:345-349 matches `i.role == role && i.program == program`, else role default.
- cello is `{"cello", Strings, 42, 36, 76}` (l.283); bass default synth_bass 28..67. A cello bass at E1 (28) passes.

## R2 Where the new lookup applies
- Decision: only the hard gate's range check (analysis.cpp rangeReasons). Callers of hardGate (analyze, mgl compile gate
  line, export package, suggest's reference gate, MCP evaluate/evolution tools) get the version-2 verdict.
- Not changed: instrumentInSong / roleRangeInSong users (composer, register planner, edits, evolution moves,
  playability profile, voice checkers, studio range view). Rationale: the ruling keeps the lookup that makes notes, and
  the committed plans keep their MIDI.
- Note: the evolution tools choose among candidates with the gate, so an evolution run on a song with such a track may
  choose differently from today; that is the intended effect of the new verdict, not a plan compile.

## R3 Version and stored verdicts
- Decision: `kRangeCheckVersion = 2` (version 1 = today). analyze prints `hardGateRangeCheck: {tracks, version}` with
  `--gate-ranges` or when a range check fails (lead ruling 2026-12-22); mgl compile's fail line names the version.
  Nothing rewrites stored outputs.
- The legacy analyze --all goldens (r6_studio_analyze_seeds) stay unchanged: both songs pass and the flag is not given. Their fixtures: tempo_key_changes
  (bass 33 electric_bass, piano 0 acoustic_piano, lead 56 trumpet from another role, notes 67..77 inside 54..82, so the
  verdict stays pass) and planted (piano 0). Values written by hand from the catalogue, checked at the combined build.

## R4 Lookup order
- Decision: tuned/opened (unchanged) -> instrumentForTrack when its source is Program -> first catalogue entry with the
  program (instruments(), then gmRangeInstruments()) -> role default. Rationale: own role first keeps every verdict of
  today where the role has its entry (program 81 is synth lead for leads, arp synth for arpeggios).

## R5 Other outputs that print the gate (read on the gated fb5dd0b012 programs, output in MidiGenesis-tmp/mg4139-charts)
- core.chart_bytes_mg3527 compares `suggest --reference-midi` output byte for byte (never re-recorded). The 8 references
  were exported and their imported tracks listed (export --dir --no-audio, composition.json). Only one track changes
  range under version 2: industrial-035 "22 Choir" (pad, program 52) goes from synth_pad 36..96 to choir 48..81; its
  notes span 49..69, so no reason is added and every suggest output stays the same. All other tracks have an own-role
  entry, an uncatalogued program, or are drums.
- The legacy analyze goldens (r6_studio_analyze_seeds, 2 files plus their runtime-pin copies) are protected and stay
  as they are: both pass, so no block is written. No stored analyze output with a failing range check is compared byte
  for byte (searched tests/ and docs/ for "hardGatePassed": false and hardGateReasons: only regex checks). In
  tempo_key_changes the lead (program 56) moves from the role default synth_lead
  to trumpet 54..82; its notes 67..77 stay inside, so `hardGatePassed` stays true.
- The S5a prompt kit counts gate reasons through the same hardGate on both sides of its reference comparison.

## R6 Every place that gives the verdict names the version (lead ruling 2026-12-22, after the reader's review)
- Places read on the branch: src/export/package.cpp:1538-1540 (`hardGatePassed` in quality_report.json),
  src/mcp/tools/evaluation_tools.cpp:269-300 (`evaluate.gate` `passed`), src/mcp/tools/evolution_tools.cpp:619, 711, 935
  (`gate_passed` in `evolve.search` stored and `evolve.rank` ranked, `best_gate_passed` in `evolve.refine`),
  src/cli/suggest.cpp:670-671 (the reference refusal).
- Decision: an added field beside each verdict (`hardGateRangeCheckVersion`, `range_check_version`,
  `gate_range_check_version`, `best_gate_range_check_version`), added to each output schema as required; the suggest
  refusal reads `Reference hard gate failed (range check 2): ` and keeps its reasons, which already name the track (with
  its name and tick) and the note and bar in the message.
- Effect on compared outputs: core.chart_bytes_mg3527's industrial-035.suggest.txt is that refusal (07 Metal hits,
  PROGRAM 113, D2), so its recorded text gains ` (range check 2)`; no other recorded byte changes. The legacy views of
  core.melody_guards remove the two new evolve fields as they remove the other added ones. quality_report.json is only
  read by substring and key checks (gate_reasons, refsong, test_export); export_chord_symbols excludes it from its
  byte comparison.
- Second reading (lead, 2026-12-22): suggest's success answer gives `hard_gate_range_check_version` beside `hard_gate`
  (src/cli/suggest.cpp, added field only); the 7 recorded success outputs of core.chart_bytes_mg3527 gain
  `"hard_gate_range_check_version":2,` after `"hard_gate":true,` (keys are written in sorted order). Two places keep the
  verdict without the version: the passing analysis without the flag (FR-007) and the S5a critic fact "hard gate passed
  (N reasons)" (src/orchestration/prompt_kit_s5a.cpp:66), whose text is sent to a model and is frozen by sha256
  (tests/core_standalone/s5a_reference_check.cpp, research ruling 165).
- A low-tuned song with a cello in the bass role: the tuned bass range applies whatever the program (low_tuning.cpp
  tunedRange: the tuned instrument of the role first), source tuning; kept as before (FR-002), check ac03.
- To regenerate at the build (needs the built programs): the MCP tool catalogue hashes
  (tests/fixtures/mcp/interop/tools.catalog.txt: evaluate.gate, evolve.search, evolve.rank, evolve.refine), the tool
  safety census schema hashes (tests/cli/studio/toolsafety/census.golden.json), and the interface index (which lists
  tools by name only, so it is expected unchanged).
