# Contract: MG-3920 report items

- MusicXML export report: new `key_change` items inside the song, disposition `dropped` or `changed`, as in data-model.md.
- The score XML is unchanged byte for byte. dropAudibility("key_change") stays `cosmetic`.
- Test: `backlog.cap_0502.ac01_musicxml_keeps_tempo_key_or_reports`, output line `musicxml_keeps_or_reports_check: OK`.
