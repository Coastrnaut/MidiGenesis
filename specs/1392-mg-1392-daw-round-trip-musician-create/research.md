# Research: From MidiGenesis to a DAW and back as a new version

## R1 How the author "import" is represented

- Decision: the person stays the actor kind; a flag on the actor changes its recorded label to `import`.
- Rationale: the person at the keyboard asked for it, so the service's rules for a person apply. A fourth kind would touch every
  rule that asks "is this the person?".
- Consequence: readers of the label must know the new text: the version details and the author badge. All other places only compare
  with `agent:` or print the text.

## R2 Change kind

- Decision: `manual_edit`. The edit was made by a person in another program. A new kind would change the stored format.

## R3 Recognising an unchanged file

- Decision: read the current version's own MIDI export back with the same reader and compare that song with the imported one, title
  left aside. Equal means nothing changed.
- Rationale: a MIDI file does not hold roles, articulations and similar data. Comparing with the stored song would always find a
  difference and would store a version that only loses data.
- Alternatives: compare file bytes. Rejected: a DAW writes the same music in other bytes.

## R4 Locks

- Decision: refuse when any track, note, chord, section or region lock exists, before the service is asked to store anything.
- Rationale: an imported file has no lock marks, so the service would refuse it as an attempt to clear locks. The earlier refusal
  gives a message that fits the case.

## R5 What an automatic test can show about REAPER

- Finding: the acceptance text asks for a report "produced" by the REAPER script. Only REAPER can run that script. The rules say
  that no build, test or gate may need it.
- Decision: test the preparation and the comparison with a hand-written report for a fresh export; leave the real run open.

## R6 Merged tracks

- Finding: REAPER asks how to import a file with several tracks. The script cannot answer; the guide tells the owner which answer to
  choose. If all tracks land in one, the comparison reports `track_count`. The test plants exactly that.
