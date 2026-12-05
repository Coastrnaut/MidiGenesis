# Data Model: Independent oracles in C++, part 2

- **SMF event**: tick (cumulative), kind (note_on, note_off, cc, program, pressure, poly, bend, meta, sysex), channel
  0-15, key, velocity, controller number, value (bend centred at 0), meta type, data bytes. Equality over all fields.
- **SMF file**: format (0/1/2), division (ticks per quarter; SMPTE refused), tracks (event lists), raw track chunks.
- **Note span**: (on tick, off tick, key, velocity), FIFO pairing per (channel, key).
- **Stems metadata** (`stems.json`, read only): format `mg.stems`, version 1|2, smf_export_version 2|3, ppq, song
  {file, sha256, bytes, tracks}, tempos, meters, end_tick, duration_seconds, options.articulation_map, stems[] {index,
  file|null, excluded, sha256, bytes, channel, articulation, note_count, keyswitch_count, pitch_min/max, first/last
  tick, duration_seconds, program, keyswitch_clamped, mixed_chords, articulation_events, lanes[] {target, events}}.
- **Project** (`.mgproj`): JSON header line with contentSha256, JSON body with tracks[] {name, muted, notes[[id, start,
  duration, pitch, velocity, articulation]], controls}.
- **Tempo fixture**: schema `midigenesis.tempo_fixture` v1, cases[] {name, ppq, tempos[{tick, micros}], meters[{bar,
  num, den}], probes[{tick, us_num, us_den, pos}], inverse[{us, tick}]}.
- **Visual interchange / av manifest / visual feed**: as read by the Python oracles (schemas
  `midigenesis.visual-events` v1, `midigenesis.av-manifest` v1, `midigenesis.visual-feed` v1).
- **Bundle manifest**: files {name: sha256}, ppq, tempoBpm, noteCount, audio {sampleRate, seconds}.
- **Parity baseline** (`tests/oracles/fileformat/parity-baseline.json`): per case: name, command arguments, expected
  exit code, expected lines (exact) or line pattern (regular expression).
- **Parity record** (`.autonomy/evidence/MG-861/parity.md`): per case Python and C++ exit code and lines, verdict
  identical yes/no.
