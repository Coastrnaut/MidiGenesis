# Data model: MG-1724

Planned track = the album's existing track record: `id` (t1..t16), `title` (1..128 bytes), `key` (an album key),
`tempo` (middle of the band, 20..300), `energy` (opener 0.6, up 0.8, down 0.4, closer 0.5), `slot`
(opener | up | down | closer), no `branch`. Stored in the album's first revision with the bible.
