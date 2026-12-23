# Contract: gate at the send, and what the person sees

## Gate

Order from outside to inside: validation, audit, **gate**, privacy, budget, consent, account, **second check**, adapter.

1. Read the statement of content. None: `private.no_statement`.
2. `no_song`: pass.
3. Read the present marks of the song through the source that the request brings (all branch heads). No source, or the song can't be read: refuse (`private.unreadable`).
4. Compare as in data-model.md.
5. On refusal: no request, no cost, no call counted, no fallback, no retry, no other provider. The failure is of the kind "refused by a rule", so every
   place that asks "did anything leave?" gets "no".

Every route asks the same question a first time before consent, cost record and network (FR-021), so the person isn't asked for a consent that is of no use.

The batch sender applies steps 1 to 4 to each part before the offer and again at the send. The Claude Code route applies them at the preview and at the send.

A text sent through an entry that has only two strings (plan requests) takes the statement of the connection, which the caller sets for this use.

A song that isn't in a workspace (an open song file) gives its marks from memory, through a copy that is safe to read from any thread. A song in a
workspace is read through a connection of the reading thread. A song that was closed is still read from its workspace; a closed song file keeps the
last marks it had in this window.

## Conversations with several requests

Each request states the fingerprint under which its **first** text was made. A new mark changes the present fingerprint, so the next request is refused (`private.changed`), the run ends as "stopped: private marks changed", and its results so far stay.

## The line before the send

| State | Text |
|---|---|
| none | No part of this song is marked private. |
| some, left out | Left out because it is private: {tracks}; bars {a}-{b} of {tracks}; {n} chord symbols. |
| some, refused | Not sent: {feature} needs {reason}, and parts of this song are private. {what the person can do} |
| whole | Not sent: this song is private as a whole. |
| unreadable | Not sent: the private marks of this song can't be read, so the whole song counts as private. Open "Private parts" to settle it. |
| changed | Not sent: private marks changed since this request was written. Write it again. |

It is a separate line of the window or of the command line output, never part of the text sent. Screen readers read it before the send button.

Places: AI verbs (both connections), New song with AI and Brief (only if a song's text is used), Regenerate/Vary/Revise, start of the Composer's roles, both critique commands, start of a song batch, the connected-assistant page (a general sentence, because no window opens for each read).

## When a mark is set

"AI features and connected assistants of MidiGenesis no longer get this part. The file isn't encrypted. An assistant that can read your files can still read it. Sent earlier: {date, route}... / no earlier send is recorded."

## Sentence for the AI (stage 2)

"Parts of this song are private and are not shown. Do not ask for them, and do not take a gap as silence."
