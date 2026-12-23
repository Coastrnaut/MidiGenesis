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
- Decision: `kRangeCheckVersion = 2` (version 1 = today). analyze prints `hardGateRangeCheck: {tracks, version}` on
  every run; mgl compile's fail line names the version. Nothing rewrites stored outputs.
- The legacy analyze --all goldens (r6_studio_analyze_seeds) gain only this block. Their fixtures: tempo_key_changes
  (bass 33 electric_bass, piano 0 acoustic_piano, lead 56 trumpet from another role, notes 67..77 inside 54..82, so the
  verdict stays pass) and planted (piano 0). Values written by hand from the catalogue, checked at the combined build.

## R4 Lookup order
- Decision: tuned/opened (unchanged) -> instrumentForTrack when its source is Program -> first catalogue entry with the
  program (instruments(), then gmRangeInstruments()) -> role default. Rationale: own role first keeps every verdict of
  today where the role has its entry (program 81 is synth lead for leads, arp synth for arpeggios).
