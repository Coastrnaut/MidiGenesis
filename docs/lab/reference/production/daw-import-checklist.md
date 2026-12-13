# DAW import checklist (MG-295)

This is the human procedure for the MG-295 acceptance item "actual DAW import if available". Automated tests
never perform or pass it: the CTest suite checks the files with an independent MIDI reader
(`oracle.production_midi`), while this check needs a person, a DAW and ears. Until the owner records a result in
`.autonomy/evidence/MG-295/daw-import-record.json`, the DAW import is **pending human validation**.

Status 2026-12-04: the record's `status` is still `pending_human_validation`. Two related runs exist: a REAPER 7.86
import observed on 2026-12-01 (`.autonomy/evidence/MG-295/daw-import-reaper.md`) and an automated Ableton Live 12
attempt on 2026-12-02 that imported nothing (`.autonomy/evidence/MG-295/ableton-20261202T0110Z/README.md`). Neither
replaces the owner's Ableton check.

## What to import

Each production export folder (`midigenesis midi-export ...` or File > Export production MIDI... in the studio)
contains:

| File | Purpose |
|---|---|
| `<name>.mid` | Full song, SMF format 1: tempo/meter/key/marker track plus one track per MidiGenesis track |
| `stems/NN-<track>.mid` | One file per track: the same tempo/marker track plus that track only; every stem ends at the song end |
| `stems.json` | Stem metadata (`mg.stems` v1): names, channels, programs, note counts, pitch ranges, tick ranges, fingerprints |
| `daw_import_checklist.md` | The expected values for *this* export, generated from `stems.json`; tick the boxes while checking |

Sample exports for the owner's check are written outside the repository to
`%USERPROFILE%\Documents\MidiGenesis\MG-295-daw-samples` (see the evidence README for the exact commands).

## Ableton Live 12 (owner's DAW: Live 12 Standard)

Live's manual (S152, section 5.2 "MIDI Files") documents importing from the browser or Create > Import MIDI File:
in the Arrangement View the file lands at the insert marker, in the Session View in the selected clip slot, and the
data is copied into the Set. The manual page does not state how multi-track files, tempo or meter are handled, so
those are exactly what this check observes.

1. Create an empty Live Set. Note the Set tempo before importing (Live may keep its own tempo).
2. Arrangement View, insert marker at 1.1.1. Drag `<name>.mid` from the browser into the arrangement.
   - Record: how many MIDI tracks were created, their names and order, whether the Set tempo/time signature changed.
3. Undo, then drag all files in `stems/` at once (or one by one) to 1.1.1.
   - Record: each clip starts at 1.1.1 and all clips end at the same bar; clip names match the stem names.
4. Open a clip of a track that has keyswitches (export with `--articulations keyswitch-basic`).
   - The keyswitch keys appear as short notes just before articulation changes. Live names key 24 "C0" (middle C = C3);
     MidiGenesis and the checklist also print "C1" (middle C = C4). Both refer to the same key number 24.
5. Open a clip of a track with controller lanes (`--lanes ...`). In the clip's Envelopes box choose MIDI Ctrl and
   the controller (e.g. 11 Expression), Pitch Bend or Channel Pressure; the envelope follows the listed values.
6. Optional: load a General MIDI style instrument and play back; listen for obvious timing offsets. Sound quality is
   not part of this check.
7. Fill in the record below and in `daw-import-record.json`; only the owner sets `status` to `passed` or `failed`.

## Other DAWs (generic)

Any DAW that reads Standard MIDI Files format 1 can be checked the same way: import the song file, then the stems;
compare tempo, meter, bar count, track names/order, note counts (most DAWs show them in a list editor), keyswitch
keys by number, and controller lanes against `daw_import_checklist.md`.

## Record form

```
DAW and version:
Operating system:
Export folder and song sha256 (from stems.json):
Song file: tracks created / names / order / tempo / meter:
Stems: aligned at bar 1 / equal end / names:
Keyswitches visible at the listed keys:
Controller lanes visible with the listed values:
Differences observed:
Result (passed / failed):
Checked by, date:
```

## What the generated checklist states

The checklist that `midi-export` writes names one recorded import: REAPER 7.86, 2026-12-01, by script, on other files of an
earlier file version. The facts are in `tests/daw/records/reaper-import-2026-12-01.json`, taken from
[DAW compatibility](../guides/daw-compatibility.md), and a test compares the two. Nothing is stated for another DAW, and every
box of a new export is pending until a person ticks it.

## Known limitations

- Keyswitch profiles are generic examples; real sample libraries use their own keys (write a user map file).
- The independent reader proves the files follow the SMF structure and match `stems.json`; it does not prove any DAW
  interprets them in a particular way.
