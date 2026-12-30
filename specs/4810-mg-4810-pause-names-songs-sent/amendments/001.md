# Amendment 001: the words of a pause without room for one more song (2026-12-29)

User Story 1, scenario 2 said that this pause names the songs sent before. MG-4573 gives this pause its own sentence, which speaks about the one song
that was not started: "...; cell N was not started; this song was not sent". It is true whatever was sent before, and it falls under this spec's edge
case "the message about a single song that was not sent stays as it is". The run's line still ends with the number of songs sent, "(sends 1)".

The purpose stays: after a song was sent, no pause says "nothing was sent". `backlog.mg_4810.pause_names_songs_sent` checks the new sentence, the number
and that the false words are absent. The other scenarios are unchanged. Lead decision, reversible.
