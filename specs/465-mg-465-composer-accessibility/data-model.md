# Data model: MG-465 Composer accessibility

## ComposerTab

| Field | Meaning |
|---|---|
| id | stable tab id (`mgTab` property), e.g. `approvals` |
| label | tab text |
| needsWorkspace | created only with a song workspace open |
| needsSession | bound to the latest open song session |

## ComposerControl

| Field | Meaning |
|---|---|
| tab | ComposerTab id |
| object | objectName of the control inside the tab |
| kind | prompt, approval, progress, error |
| status | true for a read-only status text (named label), false for an operable control |

## Alert posted

kind Provider (offline fallback, cost view) with level polite (result) or assertive (refusal, error) and the panel's
status text. Transient (MG-537 history only).
