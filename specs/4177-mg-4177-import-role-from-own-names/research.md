# Research: A song exported by MidiGenesis is read back with its own track roles (MG-4177)

## R1. Where the role of an imported track comes from today

- Decision: change only the note-track branch, `tr.role = markedRole(...).value_or(inferRole(ch, tr.program))`
  (src/midi/smf.cpp:969), and only under `names_v2`.
- Rationale: `inferRole` maps programs 80-87 to lead; `arp_synth` (theory/voice_counterpoint_instruments.cpp:286) is
  program 81, so an exported arpeggio comes back as a lead. The empty-lane branch (smf.cpp:984-994, MG-3581) already reads
  an exact lower-case role name and is frozen.
- Alternatives: change `inferRole` (would move every reader and recorded result); turn song marks on by default (owner
  decision, out of scope).

## R2. Which names say a role

- Decision: the 13 names of `roleName` (src/core/score.cpp kRoleNames), any case, spaces at either end ignored, alone or
  with one space, `_` or `-` and 1 to 3 digits.
- Rationale: export writes `t.name`, or `roleName(role)` when a track has no name (smf.cpp:606, production_midi.cpp:39).
  Song texts name tracks by id: a census of the repository's `.mgl` tracks finds BASS (bass), LEAD (lead), PAD (pad),
  DRUMS, STRINGS, PIANO, CHORDS under their role, but also ARP used for a lead and MEL for a lead. So short forms are not
  safe; full role names are.
- Alternatives: an alias list (ARP, MEL, KEYS, GTR): rejected, ARP names a lead in one fixture.

## R3. Who reads with `names_v2`

- Decision: only `MainWindow::importMidiFileCommand` (File > Import MIDI and the Develop idea panel), exactly where
  MG-3556 turns on `keepReleaseVelocity` (mainwindow.cpp:2068). Lead ruling 2026-12-22: "program_v1 stays the default
  everywhere, names_v2 only for the person's own import in the studio".
- Rationale: every other reader feeds metrics, charts, checks, candidate records or experiments whose results are
  recorded (contracts/role-reading.md lists them). The studio import's preview uses the same opened song
  (mainwindow.cpp:2246), so it shows the new roles without a change.
- Alternatives: default `names_v2` with recorded-result readers naming `program_v1` (would edit about twenty readers and
  risk a missed one); a CLI flag (not asked; MG-3974 brings the command-line surface).

## R4. Bass by register (MG-2234)

- Decision: under `names_v2`, `assignBassByRegister` skips tracks in `report.namedRoles` as candidates.
- Rationale: it re-roles the lowest single-line track when no track is a bass (song_open.cpp:57-75); a track named
  "lead" must not become the bass. A track named "bass" makes it return early already.

## R5. AC-2 and MG-3974

- Decision: `ImportReport.namedRoles` (song track ids, in track order). MG-3974 (pending, no code) reports a track as
  guessed when it is neither marked nor in this list. Lead ruling 2026-12-22.

## R6. Name and mark disagree

- Decision: the mark wins and nothing is said (lead, 2026-12-22); the track is not in `namedRoles`.

## R7. A name for drums off channel 10 (2026-12-23, independent reader)

- Finding: `validateComposition` gives score.drum_channel for a drum role off channel 10 (src/core/validate.cpp:95), the
  workspace stores no song with errors (src/workspace/envelope.cpp:101-103), and the store then gives the last song back
  (src/gui/document.cpp:425). The first form of `names_v2` gave such tracks a drum role.
- Decision: keep the role of `program_v1`, name the track in the message, leave notes and channel.
- Alternatives: move the track to channel 10 (changes the song and how it sounds, joins two parts on one channel);
  loosen the validation (every reader and export relies on it); say nothing (the person would not know why "Drums" is a
  piano part).
