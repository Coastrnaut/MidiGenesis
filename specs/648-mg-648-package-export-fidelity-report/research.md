# Research: Package export fidelity report (MG-648)

## R1 What the exporters already report

- Decision: build on the existing category list `MusicXmlReport::unsupported` and the SMF v2 rewrite list
  `SmfExportReport::rewrites`; add per-item records next to each category insert and keep the strings unchanged.
- Rationale: the category strings are already returned to callers and tested; changing them would break existing tests
  and output. Item records add enumerability (C08) without a behaviour change.
- Alternatives: replace the strings with items (rejected: breaks `musicxml_not_exported` output and tests).

## R2 Same-pitch overlap fix

- Decision: keep the SMF v2 rule (earlier note ends one tick before the restart; unison doubles restart one tick
  later) as the fix; list each rewrite as a `fixed` item.
- Rationale: the owner-approved, versioned rule already exists and preserves note count.
- Alternatives: delete overlapped notes (rejected: loses notes).

## R3 Key signature modes in MIDI

- Decision: report every key whose mode is not major/ionian/minor/aeolian as `key_change` `changed` for the MIDI file.
- Rationale: the SMF key signature meta event holds only sharps/flats and a major/minor flag, so a dorian key or a
  harmonic minor key loses information.

## R4 Report determinism

- Decision: items sorted by (target, track, tick, pitch, kind, detail); no paths or timestamps; the core Json dump.
- Rationale: golden comparison and repeat identity (SC-002, SC-003).

## R5 Structure check on bundles

- Decision: run `checkMusicXmlStructure` on the written score and record `musicxmlStructure` in the sidecar.
- Rationale: the check already runs for `quality_report.json`; the sidecar puts it beside the drops.

No NEEDS CLARIFICATION remains.
