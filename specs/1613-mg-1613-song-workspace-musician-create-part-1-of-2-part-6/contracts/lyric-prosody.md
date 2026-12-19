# Contract: lyric prosody

- `gen::parseLyric(text)`: lines split at `/` or new line (blank lines ignored), words at spaces, syllables at `-`; a
  syllable beginning with `'` is stressed (the mark is removed). Errors `composer.brief.lyrics`: empty syllable, mark
  alone, control characters other than new line, over 4,096 bytes or 512 syllables, no syllable at all.
- `gen::lyricStrongSlot(numerator, denominator, slot)`: true for slot 0; 4/4 also slot 4; 6/8 slot 3; 12/8 slot 6.
- `gen::placeLyric(lyric, song, startBar, lead)`: slot = ppq/2 ticks. Cursor starts at `startBar`; each line starts at the
  first bar boundary at or after the cursor. A stressed syllable takes the first strong slot at or after the cursor, an
  unstressed one the first weak slot. Duration = next onset of the same line - onset, at most one bar; the line's last
  syllable lasts to its next strong slot. Syllables past the song's last bar are left out (counted). Pitch: the lead note
  sounding at the onset, else the chord tone (chord at the onset, else tonic triad) nearest to the previous pitch (first:
  nearest to 67). Velocity: 96 stressed, 80 unstressed.
- `ComposeRequest::lyrics` non-empty: after the song is built, the first lead-role track's notes starting in
  [first placed onset, last placed note end) are replaced by the placement; report note "lyric: N syllables set, M left out"
  plus "no stress marks were given" when none. No lead track: report note "lyric not set: no lead track".
- Brief JSON key `lyrics` (string), written only when set; `briefIssues` reports `composer.brief.lyrics`;
  `requestFromBrief` copies it. Package request key `lyrics`, written only when non-empty.

Test: `backlog.cap_0223.ac06_lyric_prosody_from_brief` prints `lyric_prosody_check: OK`.
