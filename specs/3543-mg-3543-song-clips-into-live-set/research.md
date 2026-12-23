# Study: a song as clips in a copy of the owner's Live set (MG-3543)

Status: study only. **Nothing here was tested in Live.** Every finding carries one source label:

- **[pub]** a public page, read by the prototype on 2026-12-12 (marked "summary" where only a search summary was seen);
- **[repo]** a file in this repository;
- **[proto]** the private file-level prototype of 2026-12-12 (scripts and report in the owner's private study folder
  `MidiGenesis-tmp/industrial/ableton-study/`; not committed, no song data copied here).

## 1. Question

Can MidiGenesis write a song into a copy of the owner's saved Live 12 template, as arrangement clips on the right
tracks with tempo, metre and section locators, while every instrument, effect and mix setting stays exactly as the
owner saved it? What would a build need, and what can only Live prove?

## 2. Short answer

Feasible on file evidence, untested in Live. A Live set is gzip-compressed XML [proto]. Placing a song touches only
the empty arrangement note areas of the named tracks, the tempo and metre lines of the main track, and the locator
list; every other byte, plug-in states included, can be copied unchanged [proto]. The owner's optional five-minute
trial (quickstart.md) decides whether a build starts.

## 3. Current state in this repository

| Finding | Source |
|---|---|
| MG-295 excludes DAW control, project file (.als) generation and plug-in hosting; a build here reverses that line. | [repo] specs/295-mg-295-midi-production-enhancements/spec.md (Out of scope) |
| The supported route into Live today is a standard MIDI file import; the guide gives the Live 12 import steps and key naming (middle C = C4 here, C3 in Live). | [repo] docs/guides/professional.md (Ableton Live 12 sections) |
| The automated Live import check (a MIDI Remote Script the owner selects as a control surface) was attempted on 2026-12-02 and imported nothing; Live support is listed as not run. | [repo] docs/guides/professional.md DAW table; cmake/owner/ableton_import.cmake |
| REAPER import is automated (ReaScript) and passed on 2026-12-01. | [repo] docs/guides/professional.md; cmake/owner/reaper_import.cmake |
| No manual Ableton step is a Round 8 step; Ableton support is claimed only where an automated run exists. | [repo] docs/lab/engineering/rounds/round8/amendments/001-no-manual-daw.md |
| The product has no gzip/zlib reader or writer; core code is Qt-free. | [repo] search of src/ and cmake/ (no inflate/deflate code) |

## 4. How Live 12 stores a set

| Part | Finding | Source |
|---|---|---|
| Container | gzip-compressed XML text | [proto] |
| Tracks | each has the typed name, a shown name ("1-MIDI" when none was typed) and a number | [proto] read from copies of Ableton's factory sets, most saved by 12.4 |
| Instruments | stored inside the track; plug-in state is an opaque data block that can be copied without reading it | [proto]; no factory set holds a plug-in, so this part rests on Live's own shipped file description |
| Clips | arrangement and session clips share fields; notes are grouped by key with start, length, velocity and an id unique in the clip; times in quarter notes | [proto] |
| Tempo, metre | automation on the main track; a jump is two points at one time; 4/4 is stored as 201 | [proto]; the metre rule matches a public reader [pub] https://raw.githubusercontent.com/andrewcb/alsd/master/alsd.py |
| Locators | a list of time and name | [proto] |
| Unique ids | automation targets must be unique set-wide and below "NextPointeeId"; new clips, notes and locators need none | [proto] |
| Versions | a set saved by a newer Live does not open in an older one, also within Live 12 | [pub, summary] https://help.ableton.com/hc/en-us/articles/360000841004 |

## 5. What the prototype showed (files only)

| Test | Result | Source |
|---|---|---|
| 26-lane industrial title, made-up plug-in states | 6,049 of 6,049 notes read back equal, 122 clips, 12 locators, one metre change and back, tempo kept | [proto] |
| A second title in a factory demo set with real Live devices | 2,474 of 2,474 notes equal, 14 locators | [proto] |
| Hard synthetic song: three tempos, 7/8, pedal, pitch bend, overlaps | all equal except one overlap shortened and reported | [proto] |
| Undo the listed changes | template restored byte for byte (after decompressing), every time | [proto] |
| Renamed, duplicated or frozen lane, other Live version, non-empty set | refused, nothing written | [proto] |

Clips were cut at section starts but never through a sounding note; program changes, volume, pan and sends were left
out and listed, so the owner's sounds and mix stay; expression, pedal and pitch bend were kept [proto].

## 6. What only Live can prove [proto]

1. The copy opens without a warning.
2. Each Native Instruments sound comes back.
3. Metre changes land correctly (every factory set read was 4/4).
4. Controller lines move the instrument.
5. It sounds right.

This list is the prototype report's; the study adds nothing to it and claims none of it.

## 7. Risks and mitigations

| Risk | Mitigation | Source |
|---|---|---|
| Notes do not fit the instrument (drum maps, low-key switches, octave names) | one key table per lane, checked once; the build refuses a part or drum key with no lane | [proto]; key naming [repo] professional.md |
| Live updates change the format or block older versions | accept only Live versions that were checked; refuse others | [pub, summary] Ableton help article above |
| Copies do not follow later template edits | settle the sounds first; remake copies after a template change; never edit a copy before that | [proto] |
| Samples the owner dragged in sit outside the project folder | keep song copies in the template's project folder | [proto] |
| Load time and memory with about 26 heavy instruments per song | try one copy before composing more | [proto] |
| Reversing MG-295's decision | only by an owner decision after the trial | [repo] MG-295 spec |

## 8. Safe path that exists today: plain MIDI import

| Question | Finding | Source |
|---|---|---|
| Steps | open the template, save under the song name, put the insert marker at 1.1.1, Create > Import MIDI File, or drag the file onto lane 01 | [pub] https://www.ableton.com/en/live-manual/12/managing-files-and-sets/ |
| Tracks | each MIDI track becomes a clip on consecutive MIDI tracks; new tracks only when needed; all clips start at the same place. So the file must hold all lanes in order, empty ones too; whether Live keeps the place of an empty lane is not documented | [pub] https://www.soundonsound.com/techniques/ableton-midi-files-daw-daw |
| Names | no official statement; sources disagree; track names probably stay | [pub] |
| Channels | ignored, so more than 16 tracks is no problem | [pub] Sound On Sound, above |
| Tempo, metre | Live asks whether to import them | [pub, summary] https://help.ableton.com/hc/en-us/articles/360003387979-Importing-a-tempo-map |
| Markers | no reliable source; expect to add locators by hand | [pub] |
| Fallback | one file per lane, dragged onto its track: slow but unambiguous | [proto] |

## 9. Live route compared with the REAPER route

| | Live template copy | REAPER (automated today) |
|---|---|---|
| Keeps the owner's instruments and mix | yes, by copying the template (untested in Live) | only what is set up in REAPER; the owner's sounds live in his Live template |
| Owner steps | build the template once; open each song copy | none for import (ReaScript) |
| Evidence | files only | automated import passed 2026-12-01 [repo] |
| Fits the DAW rule | only as an owner-chosen trial until an automated Live check exists | yes |

## 10. What a build would be (sketch for a later id, not built)

- **Command**: one studio command that takes a song (project or MIDI file), the template set and a lane table, and
  writes a new set; a check mode that writes nothing and lists problems; clips per section or whole song.
- **Refuses with nothing written**: an unchecked Live version; a lane missing, named twice or frozen; a part or drum
  key with no lane; a template that already has clips, locators or tempo changes; a metre or tempo Live cannot hold;
  an output file that exists. It always lists what it left out or shortened.
- **Place**: Qt-free export code; edits only the listed text spans, never rewrites the whole file.
- **Open dependency question**: decompress and compress gzip. Either a small permissively licensed library (an owner
  choice because of the licence) or about 200 lines of own code [proto estimate].
- **Tests without Live**: small sets made by the tests themselves (Ableton's files never enter the repository):
  byte-for-byte undo, notes read back equal, unique ids, each refusal, same output twice, damaged files, a 100 MB set.
- **Size**: about 2-3 days [proto estimate]; start only after the trial.

## 11. Decision rule

See quickstart.md. In short: trial passes → the owner decides whether to reverse MG-295's line and a new id builds
section 10; trial shows a warning or lost sounds → record what was seen, adjust the file sketch, no build; owner
does not run it → the item stays a study and MidiGenesis keeps the plain MIDI import route.
