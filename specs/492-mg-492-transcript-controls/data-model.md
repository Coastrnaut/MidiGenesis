# Data model: MG-492 Transcript controls

No schema change. The dialog shows MG-491 data through `TranscriptPort`:

| Shown | Source | Notes |
|---|---|---|
| Keep transcripts (on/off) | transcript_settings.enabled | default off when no row |
| Retention (days) | transcript_settings.retention_days | 1..365; initial 30 in the dialog |
| Row: number | provider_transcripts.seq | |
| Row: exchange | audit_seq | the MG-490 audit entry |
| Row: saved / expires | created_at / expires_at | UTC text |
| Row: encrypted size | length(ciphertext) | bytes |

Export policy: `workspaceExportExclusions()` -> `provider_transcripts`, `transcript_settings`.
