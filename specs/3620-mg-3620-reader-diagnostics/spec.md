# MG-3620 · MGChart reader diagnostics (step 1)

Owner decision 122 (step 1: diagnostics only) and owner decision 126 (step 2, future). Inputs: engineering's reader
confirmation (r4-confirm report, behaviours 1-9) and research's diagnostics proposal (D1-D10, counts over 386 replies).

## User scenarios

1. A chart writer (a person, Claude or a repair turn) checks a chart with `studio chart check` or the MCP tool
   `chart.check`. Every line the reader silently drops or reads differently from the format sheets gets a finding that
   names the line and says what to write instead. The chart is still accepted when only warnings fire.
2. A writer exports a chart with `midigenesis midi-export FILE --dialect D --out FILE.mid`. The same warnings are
   printed on standard error, one per line, and the MIDI file is byte-identical to the one written before this change.
3. A pipeline judge (Music's funk and industrial judges) routes checker output by severity: it reads the `severity`
   field and the stable `code` in JSON, or the leading word `warning` or `error` in text lines. Warnings never hold
   delivery; only errors do (owner decision 126 item 8).

## Requirements

- FR-1. `chart.control.outside` (warning): a BEND, DIP, SWELL or CC line that the expansion never places, because it
  comes after the pattern's last bar (it would start in bar B of an N-bar pattern) or because its step is past the end
  of a bar. The message names the line, the pattern and says to move the line above the notes it shapes, write `BAR b`
  before it, or (step case) which bar and step to write.
- FR-2. `chart.control.ramp_past_end` (warning): a placed control whose ramp runs past the end of its pattern. The
  message gives the overshoot in steps and the longest ramp that fits. A ramp that spans bars inside a longer pattern
  does not fire.
- FR-3. `chart.velocity.not_carried` (warning, once per pattern): M lines with notes and no `@` of their own after an
  earlier M line of the same pattern set `@V` with V at least 10 away from 100. The message lists the lines, says they
  play at 100, and says to start each with `@V`.
- FR-4. `chart.velocity.rest_only` (warning): an `@V` on an M line whose note tokens are all rests. The message says to
  put `@V` at the start of the next line that has notes.
- FR-5. `chart.mark.short_ignored` (warning): a `'` mark on a G or S line, which the reader ignores. The message names
  the pattern's `len=` and says to set `len=` on the PAT or use an M line, where `'` works.
- FR-6. `chart.number.plus_sign`: an option written `name=+N`. Where the reader accepts it (PAT lines, section uses) it
  is a warning; where the reader already refuses it (`from` lines, LAYER) the existing `chart.syntax.number` error on that
  line is replaced by this code at error severity with the same refusal. The message says to write `name=N`.
- FR-7. `chart.dialect.funk_only` (error, industrial only): a funk-only form in an industrial chart (`O` in a drum row,
  a bracket chord inside an N line, a mark after an M length). The reader already refuses these lines; the generic
  error(s) on that line are replaced by one error with this code whose message gives the portable form. Funk charts get
  no finding for these forms.
- FR-8. Every MG-3620 message starts with `line N:` and says what to write instead. JSON findings carry `code`,
  `severity` (`"warning"` or `"error"`), `phase` (`"check"` for warnings, `"read"` for the two errors, which stand
  in place of reading refusals), `line`, `col`, `end_col`, `message` and `excerpt`, as every
  chart check finding does. Text lines (midi-export standard error, and the refusal text when an MG-3620 error is the
  first error) have the form `<severity> <code>: line N: <message>`, for example
  `warning chart.control.outside: line 12: SWELL is never played: ...`.
- FR-9. Reading, expansion and the exported MIDI bytes do not change. Warnings never change an exit code or acceptance.
  The check rules version moves to `mgchart-check/3` (version-1 charts) and `mgchart-check/4` (version-2 charts),
  because the finding list changed.
- FR-10. Out of scope: delivery refusal in the funk/industrial judge.py (Music's pipeline), CLEAR diagnostics (D6, D7)
  and the funk note for portable forms.

## Success criteria

- SC-1. Each diagnostic has a synthetic fire fixture that yields exactly its code at the expected line, and a no-fire
  fixture that yields none of the MG-3620 codes.
- SC-2. For every `.mgchart` fixture in the repository and every new fixture, the exported MIDI SHA-256 equals the
  recorded golden value taken before the change.
- SC-3. Over the 200 installed funk charts (local, never committed) the per-diagnostic chart counts are reported next
  to research's counts.

## Future (step 2, owner decision 126; not implemented here)

A new chart format version (`CHART 3`, check rules `mgchart-check/5`) changes meaning, while older charts compile
unchanged: controls name their place (`bar:step`); `@` lasts until the next `@` in the pattern; `'` is honoured on G and
S lines; ramps are cut at the pattern end; CLEAR keeps "to the bar end" with a warning; one grammar accepts all forms in
both dialects; a leading `+` is accepted everywhere; warnings never hold delivery, only errors do.

## Assumptions

- Counts are per chart; a pattern copy (`PAT c X = b`) reports only the lines it writes itself.
- The section metre is taken to equal the pattern metre for FR-1 and FR-2; `loop` uses are not simulated.
- An `@` on a rest-only line is reported by FR-4 only; it is not counted as the earlier `@` of FR-3.
