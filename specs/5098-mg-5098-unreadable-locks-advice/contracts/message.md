# Contract: the message when the region locks can't be read

The check gives, without a full stop at the end, for a new song and for a change of a part alike:

> the region locks of this song cannot be read, so nobody can tell what is protected. Remove them in the Region locks panel, or go back to a version whose locks can be read,
> then ask again

The places add what they add today:

| Place | Before | After |
|-------|--------|-------|
| AI panel (new song, part, chosen fields) | "Nothing was sent (ai.verb.locked): " | as today |
| Action on a selection | as today, code `ctx.locked` | as today |
| One-sentence song | as today, code `proof_e.locked` | ". Nothing was sent" where it says so today |
| Compose, at the press | "Not sent: " | "." |
| Compose, before the first request | "Compose: nothing was sent: " | "." |
| Compose, before a repair | "the AI's answer could not be used, and it was not asked again: " | "." |

The texts of MG-4362 US7 end in "then ask again.", "then approve again." or "then start again."; they stay as they are.
