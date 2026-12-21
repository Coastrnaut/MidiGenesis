# Research: which words had no effect

## By effect, not by list

- Decision: blank out a word (same length, all "x") and read the text again; no difference means no effect.
- Rationale: the reader has many rules (tempo phrases, keys, genre names). A second list of supported words would drift from
  them. Blanking keeps the distance between the other words, so no new phrase can appear.
- Alternatives considered: collecting the spans in each rule (many places in a shared reader); removing the word (joins its
  neighbours: "90 happy bpm" would become a tempo).

## Known words that change nothing

- Decision: a word is also known if it is read when it stands alone, or if it belongs to the genre phrase that was matched.
- Rationale: "piano" beside "keys", or "progressive" in "progressive trance", would otherwise be called unknown.

## Speed

- Decision: blank out halves first and go into a half only if something changed.
- Rationale: few words are read, so a long text needs tens of readings, not thousands.

## What counts as an effect

- Decision: genre, tempo with its range, key, metre, length, instruments and the stated title. Mood, "simple" and
  "experimental" do not count: the request to the composer does not carry them.
- Rationale: the note tells the truth about the song, not about an inner plan field.

## Common words

- Decision: a fixed list of English function words and of words that only name a field ("key", "tempo", "song").
- Rationale: naming "the" would bury the word that matters.
