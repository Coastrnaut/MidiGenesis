# Data model: MG-3948

## RequestReading

| Value | Meaning |
|---|---|
| 1 | Before this change: a word also counts inside another word. Default; never written. |
| 2 | Whole words, plurals and the joined forms of FR-002. |

MG-3952 adds 3 (2 plus note values). A higher number always includes the lower ones.

## SongBrief.reading (JSON `reading`)

- Optional whole number. Absent = 1.
- Valid when present: 2 up to the newest reading of the program. Anything else is refused with `composer.brief.reading`.
- Written by the studio only when the text is new or changed and the readings differ.
- Part of the canonical text, so part of the brief's hash.

## PlanDefaults.reading

Known only while a plan draft is made from a brief; not stored, not compared (as the other PlanDefaults). The offline plan reads the mood of
the text with it.
