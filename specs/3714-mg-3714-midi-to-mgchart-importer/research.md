# Research: MG-3714

## R1 Carrying channel and program
- Decision: CHART 3 header line `LANE <code> channel=<1..16> [program=<0..127>]`.
- Rationale: the export writes fixed channels and no program change (PROGRAM and SOUND write nothing, MG-3695); the
  fidelity rules match parts by channel, program and drum flag. A new line that was a read error before cannot change
  any existing chart's bytes.
- Alternatives: reuse PROGRAM (changes existing charts' bytes, rejected); refuse every file with a program (makes set B
  meaningless, rejected); a new CHART 4 (owner: one chart version, always latest; rejected).

## R2 Note pairing and overlaps
- Decision: note-on/note-off paired first in, first out per track, channel and pitch (src/midi/note_events.cpp); a
  velocity-0 note-on is a note-off; an unterminated note ends at its track's last tick and is reported. Same-pitch
  overlaps in one part go to further lanes of the same channel (first lane where the pitch is free).
- Rationale: the expander refuses same-pitch overlap inside a lane (TAKE rule); separate tracks re-pair exactly.

## R3 Resolution
- Decision: ticks scale by 480 / PPQ; any non-whole result refuses `chart.import.off_grid`.
- Rationale: fidelity rules section 2 and amendment 1 (a PPQ change that maps exactly is not a loss).

## R4 Tempo and metre
- Decision: bars are laid out from the time signatures; a tempo or time-signature event must sit on a bar start.
  Tempo BPM text is the shortest decimal (up to 12 decimals) whose trunc(60,000,000 / BPM) equals the source
  microseconds, checked with the reader's own number parsing; BPM 20..400. Tick 0 tempo goes on the header line;
  later tempos on section TEMPO lines; metres on header METRE and section METRE lines.
- Rationale: these are exactly the expander's rules (chart_expand.cpp tempo(), section()).

## R5 Sections
- Decision: greedy cuts: from the current bar, the farthest bar line at most 200 bars on that no note crosses and that
  keeps every lane at most 4096 notes in the section; none → `chart.import.no_section_cut`. The song ends at the first
  bar line at or after the last note end and after the last meta event's bar.
- Rationale: reader limits (bars 1..200, 16385 words per TAKE) and the TAKE rule that a note stays inside its section.

## R6 Self-check
- Decision: compile the produced chart (compileChart, credit "MG Chart"), read the SMF back with the same pairing, scale
  to source PPQ and compare parts, tempo map and metres; mismatch refuses.
- Rationale: guarantees no silent loss even if a rule above is wrong.

## R7 Key signature
- Decision: one key signature at tick 0 whose major or minor tonic gives, through the chart KEY line and
  appendKeySignature, the same two data bytes is carried; otherwise reported `chart.import.key_dropped`.

## R8 Lead direction 2026-12-18: extend, do not refuse
- Decision: PPQ and MAP header lines replace R3 and R4's refusals (off grid, mid-bar tempo or metre, tempo range,
  defaults, duplicates, clocks); zero-length TAKE notes in CHART 3. R3, R4 and R7 are superseded (key signatures go on MAP KEY lines).
- Rationale: the fidelity test's known-song half would otherwise measure the importer's limits, not translation.
- Alternatives: rescale to 480 (inexact for most PPQs); split bars at tempo changes (changes time signatures).
- Not in the MG-3674 directive catalogue: adding rows changes the generated fixture sets; documented as prose.
