# Data model: MG-5223

Nothing is stored that was not stored before. In the running program:

| Name | What it is | Changes |
|---|---|---|
| songs being closed (`closing`) | the numbers of the songs that have their reply but are not closed | put in right after the send returned; taken out, under the start lock, when the record is written and every stop from it is set |
| closed (`closed`) | the signal that a song was closed | given each time a number is taken out |
| answer of the look | go, stop, wait for a quiet machine, wait for a song being closed (new) | |

## One song

1. look, reading, look: nothing stored
2. **booked**: attempt record and start line; from here it may end
3. sent, reply has come: **being closed**
4. **closed**: record rewritten, end line, every stop set

Between 3 and 4 no other song goes from 1 to 2. A song that is kept back stays at 1 and has no attempt folder.
