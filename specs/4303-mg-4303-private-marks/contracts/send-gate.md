# Contract: gate at the send, and what the person sees

## Gate

Order from outside to inside: validation, audit, **gate**, privacy, budget, consent, account, **second check**, adapter.

1. Read the statement of content. None: `private.no_statement`.
2. Read the words: the instructions, each turn and each tool answer. The line of a song with private parts in them: refuse (`private.text`). `no_song`: pass.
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

Each request states the fingerprint under which its **first** text was made. A new mark changes the present fingerprint, so the next request is refused, the run ends with the reason, and its results so far stay. Stage 1 compares no fingerprint: any present mark refuses, with the code of its state.

## The line before the send

| State | Text |
|---|---|
| none | No part of this song is marked private. |
| some, left out (stage 2) | Left out because it is private: {tracks}; bars {a}-{b} of {tracks}; {n} chord symbols. |
| some, refused | Not sent: parts of this song are marked private, and AI features can't use such a song yet. Remove the marks in "Private parts" if an AI may see them. |
| whole | Not sent: this song is private as a whole. Remove the mark in "Private parts" if an AI may see it. |
| unreadable | Not sent: the private marks of this song can't be read, so the whole song counts as private. Open "Private parts" to settle it. |
| changed (stage 2) | Not sent: private marks changed since this request was written. Write it again. |

It is a separate line of the window or of the command line output, never part of the text sent. Screen readers read it before the send button.

Places: AI verbs (both connections), New song with AI and Brief, Regenerate/Vary/Revise, the revision of a candidate, start of the Composer's roles, *Generate > Compose*. The two pages for batches say that a batch
holds no part of the open song. On the command line the line for a marked song is the message of the refusal. For a song without marks it is printed once on standard error before the first send (`private_parts: ...`, with `--events` as a JSON line); standard output stays as it was. `studio private list` gives the line for either state. Connected assistants have no
page of their own in the studio: the sentence for them stands where marks are set, in the MCP guide and in the introduction of both servers.

## When a mark is set

"AI features and connected assistants of MidiGenesis no longer get this part. The file isn't encrypted. An assistant that can read your files can still read it. Sent earlier: {date, route}... / no earlier send is recorded."

## Sentence for the AI (stage 2)

"Parts of this song are private and are not shown. Do not ask for them, and do not take a gap as silence."
