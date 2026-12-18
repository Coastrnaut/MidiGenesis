# Data Model: MG-3522

## SoundFontUse (reported by a backend)
| Field | Type | Rule |
|---|---|---|
| name | text | SoundFont file name, no folder |
| sha256 | 64 lowercase hex | fingerprint from the approval check |
| licence | text | as recorded at approval; empty = unknown |

Oscillator: none. FluidSynth: always present.

## SoundFont record (file `<sound>.soundfont.json`)
See [contracts/soundfont-record.md](contracts/soundfont-record.md). Fields: schema, sound_file{name, sha256, bytes},
soundfont{name, sha256, licence, licence_known, licence_truncated}, renderer.

Validation: schema equals `midigenesis.soundfont_record/1`; sound_file.sha256 is 64 hex; bytes is a whole number >= 0.
Check result: pass | `soundfont_record.mismatch` (hash or size differ) | `soundfont_record.invalid`.
