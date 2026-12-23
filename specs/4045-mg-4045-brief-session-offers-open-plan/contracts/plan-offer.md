# Contract: the offer after a refused brief

Extends [session-locks.md](../../3947-mg-3947-composer-session-song-locks/contracts/session-locks.md), "Start refused".

## Text

- With an offer: `Not started: <reason>. Nothing was sent. Unlock it, or start from the plan "<title>" of the open song with the button below.`
- Without: `Not started: <reason>. Nothing was sent. Unlock it, or start from a plan of the open song.` (MG-3947, unchanged)
- Song changed since: `The song has changed since the start was refused. Start again.`
- Plan text changed since: `Not started: the plan was changed after it was offered. Look at it and start again. Nothing was sent.`

## Button

- Object name `sessionStartOfferedPlan`, text `Start from the plan "<title>"`, hidden without an offer. "&" in a title is shown as it is.
- Spoken name: the text. Description: the session starts with the settings of this page; genre and duration of the brief are not used.
- Reached with Tab after the message; Space presses it.
- Effect: that of "Start from MGL plan".
