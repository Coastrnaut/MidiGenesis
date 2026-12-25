# Data model: MG-4749

No stored format changes.

## Send gate (in memory, one per run)

| Field | Meaning |
|---|---|
| paused | the person paused this run |
| stopped | the run was stopped; final |
| in flight | requests that passed and have not returned |
| holding | the run waits at the gate now |
| refusal | the stored reason that ended the run, if any |

Transitions: going -> paused -> going; going or paused -> stopped. Stopped never changes back.

## Stored status, as the gate reads it

| Stored | Answer |
|---|---|
| active, no open pause | go |
| paused, or a pause request without settle or resume after it | wait |
| cancelled, completed, interrupted, or a cancel record exists | stop |
| not there or unreadable | stop |
| the run has no saved session | go (only the in-memory state counts) |

## Resume record (existing draft `composer.resume`)

`state` gets one more value, `cancelled`: the run's session was cancelled or completed when the run ended. Older programs treat it as not
done; they still see the cancelled session in Run controls.
