# Contract: recovery take (MG-3816)

Text in the question and the status line:

- `Last approved take: version <n>, "<label>", <date and time>. Since then: <a> note(s) added, <r> removed, <c> changed.`
- With other changes, one more sentence: `Also changed: <kinds>.`, the kinds in the order tracks, chords, sections,
  constraints, locks, plan, song settings, note details (a note field outside track, start, pitch, length and velocity).
- No note changed: `Since then no note changed.`; nothing changed at all: `Nothing has changed since then.`
- Nothing approved: `No approved take is stored in this song.`, or with more than 1000 versions
  `No approved take is among the latest 1000 versions.`
- Not readable: `The last approved take could not be compared (<code>).`

Details: one line per note, first the sign (`+` added, `x` removed, `~` changed), then the MG-498 line with track, bar, beat
and change; at most 200 lines, then `... and <k> more changed note(s).`

Labels are cut after 80 characters. No path, prompt or provider text is shown.
