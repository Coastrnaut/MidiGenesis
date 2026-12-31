# Contract: order of a Claude Code send in the studio

1. Every check that can refuse the send (Offline, usage guard, proof budget, text equals the preview).
2. Call counter saved.
3. Lock `midigenesis-cli-intent-<id>` taken; intent line saved with the shared append. If either fails: `cli.intent.write`, nothing starts.
4. Program starts.
5. The answer file and the stream file, as far as MG-4607 lets them be kept; then the call record with the intent's id. The result of each write counts:
   a missing text goes into the record (`reply_saved: false`), a missing record goes to the panel.
6. Lock freed.

A stop after step 3 leaves an open call. The start of the studio and the opening of a song read and show it. No code path starts a program from an
intent line.

Reading: intents, then locks, then records.

Refusal: `cli.intent.write`, with the words in spec.md, "Visible wording".
