# Research: MG-3524

## R1 What "its data" is
- Decision: the export report `song.mid.export_report.json` (MG-1532), written right after song.mid.
- Rationale: it is the only per-file sidecar of the MIDI; the export manifest is written last and already lists every file's sha256 (MG-1282).

## R2 Take hash
- Decision: sha256 of the text `mg.export_take/1\ncontent_hash=<version content hash>\nformat=mid\nsong_marks=<0|1>\nexclude_muted=<0|1>\nai_mark=<mark text or ->\nlicence=<licence or ->\n`.
- Rationale: known before the MIDI is written (the MIDI can carry it); equal inputs give equal MIDI bytes, so equal takes
  mean interchangeable files; any change of version or option changes it.
- Alternatives: the MIDI bytes' own sha256 (cannot be written into the same file); a random id (not reproducible, breaks byte-identical reruns).

## R3 Where the MIDI names it
- Decision: one text meta event (0x01) `MidiGenesis take <hex>` inserted at tick 0 at the front of track 1, after the licence and AI mark were added (so it comes first).
- Rationale: same mechanism as the AI mark; DAWs ignore text events.

## R4 Mixed-pair detection
- Decision: the report holds `take_sha256` and `midi_sha256`; the verdict is `same_take` only when the MIDI holds exactly one take text, the report's take equals it and the report's `midi_sha256` equals the sha256 of the MIDI bytes.
- Rationale: the take catches an old report beside a new MIDI; the MIDI hash also catches a MIDI edited after export.

## R5 Planted cut
- Decision: `Host::ExportFaults::reportSave` (a `platform::SaveStep`), read only by the report write; the existing `outputSave` covers the MIDI save. No product host sets either.
- Rationale: MG-1282's switches already plant save failures in process; tests never kill processes (brief rule).

## R6 Reader command
- Decision: `studio export verify --file F` (songless, read-only, exits 0/2/3/4/5); verdicts `same_take`, `no_report`, `unmarked`, `unmarked_report`; refusal `studio.validation.export_pair_mixed` with a `reason` (`take_differs`, `midi_hash_differs`, `two_takes`).
- Alternatives: checking at import (changes import behaviour and outputs for every MIDI).
