# Research: MG-3524

## R1 What "its data" is
- Decision: the export report `song.mid.export_report.json` (MG-1532), written right after song.mid.
- Rationale: it is the only per-file sidecar of the MIDI; the export manifest is written last and already lists every file's sha256 (MG-1282).

## R2 Take hash (revised at analyze)
- Decision: the sha256 of the MIDI bytes as written.
- Rationale: MG-1532 (gated) promises `--export-report` never changes song.mid and tests the bytes; a content hash names the
  MIDI without changing it, every reader can compute it, and it covers every option by construction.
- Alternatives: a take text event in the MIDI built from version + options (rejected: breaks MG-1532's byte promise);
  a random id (not reproducible).

## R3 Where the MIDI names it
- Decision: by its content; nothing is added to the file.

## R4 Mixed-pair detection
- Decision: the report holds `take_sha256`; the verdict is `same_take` only when it equals the sha256 of the MIDI bytes.
- Rationale: one comparison catches an old report beside a new MIDI and a MIDI edited after export.

## R5 Planted cut
- Decision: `Host::ExportFaults::reportSave` (a `platform::SaveStep`), read only by the report write; the existing `outputSave` covers the MIDI save. No product host sets either.
- Rationale: MG-1282's switches already plant save failures in process; tests never kill processes (brief rule).

## R6 Reader command
- Decision: `studio export verify --file F` (songless, read-only, exits 0/2/3/4/5); verdicts `same_take`, `no_report`, `unmarked_report`; refusal `studio.validation.export_pair_mixed` with reason `take_differs`. The file must parse as a MIDI file (else studio.parse.midi).
- Alternatives: checking at import (changes import behaviour and outputs for every MIDI).
