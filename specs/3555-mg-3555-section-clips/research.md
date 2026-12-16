# Research: Section clips by command and in the window

## R1 How clips are asked for

- Decision: one option, `--clips all` or a comma-separated list of section names and `NAME=FIRST-LAST`.
- Rationale: the words are the ones the musician sees in the song; one option covers the common case and the special one.
- Alternatives considered: a file with the list (too much for a handful of names); one option per clip (the command reads each option once).

## R2 Sections with the same name

- Decision: the second gets the number 2, and so on, in song order. A number that gives a taken folder is passed over.
- Rationale: verse and chorus usually come more than once, and the exporter refuses two clips with one folder.
- Alternatives considered: start bars in the folder name (changes when the song changes before it).

## R3 What the window lists

- Decision: the exporter itself answers which tracks have a file in a clip, with the rule of the clip writer: a note that starts inside, or any other channel event
  inside.
- Rationale: the window promises that the list is complete. The export still checks that every listed file was produced.
- Alternatives considered: making the clips and throwing them away (copies every event of the song at every key press).

## R4 Where the bytes come from

- Decision: all three ways call `exportProductionMidi` with the same requests.
- Rationale: equal bytes follow from it and need no second writer.
