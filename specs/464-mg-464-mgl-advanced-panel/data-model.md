# Data model: MG-464 MGL advanced panel

## CompileGuardInput

| Field | Meaning |
|---|---|
| planState | none, attached, detached (MG-328 envelope) |
| songHasNotes | the current score has at least one note |
| planValid | the editor source loads and checks without errors |
| dryRunCurrent | a dry run exists for exactly this source, score and version |
| confirmed | an armed confirmation matches the current confirmation key |

## CompileGuardDecision

| Outcome | When | Code |
|---|---|---|
| Refused | plan invalid | `mgl.panel.invalid` |
| Refused | no current dry run | `mgl.panel.dry_run_needed` |
| NeedsConfirmation | (detached, or none with notes) and not confirmed | `mgl.panel.confirm_replace` |
| Allowed | otherwise | "" |

## Confirmation key

`confirmationKey(dryRunRevision, versionToken, seed)` = the three values joined with `|` (opaque, transient UI state;
never stored).
