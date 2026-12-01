# Contract: Simple mode (MG-394)

## simpleRequest(prompt, settings)

| Condition (first match) | Result |
|---|---|
| blank prompt and no setting | `shell.simple.empty_brief` |
| prompt > 4000 chars | `shell.simple.prompt_too_long` |
| unknown style | `shell.simple.genre` |
| tempo outside 40..200 | `shell.simple.tempo` |
| length outside 60..1200 s | `shell.simple.length` |
| tonic outside 0..11 or unknown scale | `shell.simple.key` |
| planner failure | `shell.simple.plan` |
| otherwise | compose request; explicit settings win; seed = settings.seed |

## Flow states

| State | Next action (id, label, primary) |
|---|---|
| Empty | describe, "Describe your song", no |
| Ready | create, "Create song", yes |
| Creating | cancel, "Cancel", no |
| Created | listen, "Listen", yes |
| Listened | edit, "Open in Edit", yes |
| Failed / Cancelled | retry, "Try again", yes |

## Harness line (ux_baseline --shell studio2)

`first song (studio2 simple): primary=<n> outcome=<completed|script_error> runs=<r> stable=<yes|no>`; exit 1 when
primary > 3, unstable or script error.
