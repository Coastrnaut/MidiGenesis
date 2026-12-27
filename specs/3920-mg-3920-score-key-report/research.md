# Research: MG-3920

- Decision: report in the score export's existing drop list (MusicXmlReport::drops), kind `key_change`.
  Rationale: the drop report already carries the after-the-last-measure key items, and dropAudibility("key_change") is
  `cosmetic`. Alternatives: write the replaced key as a mid-bar key (MusicXML allows it, but it changes the score bytes and
  the reader's bar model); rejected for this part.
- Decision: "replaced" means a later entry of the song's key list with the same bar, the rule keyAtBarOf already uses.
  Rationale: the report then matches what the score shows exactly.
- Decision: "same signature" compares the written key element of the change with the key in force at the bar before.
  Rationale: that is the condition under which the score writes nothing.
- Goldens: scores of songs without these cases keep their bytes and reports; the tempo_key_changes fixture has one change with
  a new signature, so its report is unchanged.
