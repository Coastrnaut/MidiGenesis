# Research: MG-492 Transcript controls

## R1 What the portability text may claim

- Decision: "Transcripts are encrypted for your Windows account. Normally only you, on this computer, can open them
  (a roaming Windows profile can open them on other computers of the same network); they do not move with the project
  to another account or computer." Source S454 (CryptProtectData remarks: same logon credentials, usually same
  computer, roaming-profile exception; LOCAL_MACHINE not used).
- Alternatives: "never portable" (rejected: contradicts the roaming exception).

## R2 Accessibility

- Decision: object names, accessible names/descriptions, buddy labels with mnemonics, explicit tab order, keyboard
  operable buttons (S337 Qt accessibility for QWidget applications: accessible names and descriptions for every
  control; keyboard focus).

## R3 Export exclusion

- Decision: one core rule (`workspaceExportExclusions()`) lists the transcript tables; the MG-353 archive must skip
  them. The dialog states that exports never contain transcripts and that copies made before deletion may persist.

## R4 Writer path

- Decision: the dialog calls a `TranscriptPort`; the studio passes a `QueuedTranscriptPort` over the workspace writer
  queue. The dialog code contains no SQL and no store access (governance.workspace_access scans src/gui).

Sources: S454 (reused), S337 (reused).
