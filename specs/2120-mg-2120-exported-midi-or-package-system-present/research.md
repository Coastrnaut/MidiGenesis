# Research: MG-2120

- Decision: licence as the SMF copyright meta event (FF 02, Standard MIDI File 1.0 "Copyright Notice") and MusicXML
  `<identification><rights>`. Rationale: the places DAWs and notation readers show as copyright. Alternative: a text event
  (rejected: readers do not show it as the licence).
- Decision: the mark text gains `; licence=<text>` only when a licence is given, so existing marked files keep their bytes.
- Decision: the loss check is a test with the independent reader (`mg_oracle_smf --spans`), not a product step; the
  product already counts losses (MG-830, MG-1517 `counts`). Alternative: a product self-check (rejected: the same code
  reading its own output is not independent).
- Decision: notices are constant text owned by the exporter (`exportNotices()`), shown by every MIDI export path, never
  written into the music file.
- Decision: import keeps the first copyright event as `licence` (later ones still count as unsupported), so files from
  other programs keep their copyright text too.
