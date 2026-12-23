# Data model: MG-3933

## Record of locked material (`wb::lockSnapshot`)

Canonical JSON text; keys as before: `tracks`, `notes`, `chords`, `sections`, `planLocks`. New, only when not empty:

| Key | Content |
| --- | --- |
| `regions` | the region lock summary keys: `<id>#<digest>` each, or one `malformed#<digest>` |
| `bars` | one entry per locked section with a valid range (song order), then per region lock (id order) |

An entry of `bars`:

| Field | Content |
| --- | --- |
| `lock` | `section:<label>` or `region:<id>` |
| `start`, `end` | ticks, end not included |
| `notes` | if notes are protected: for each covered track that has such notes, `track` (id) and `notes` that sound in the range |
| `controls` | if controllers are protected: the same with the events in the range (`tick`, `type`, `a`, `b`) |
| `chords` | if chords are protected: the chords that sound in the range, without their own lock mark |

A note holds the fields that the lock protects (research.md, D4). The mark "locked" of a single note or chord is not part of
an entry.

No other data changes.
