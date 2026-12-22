# Data model: MG-3321

## InstrumentRequest
| field | rule |
|---|---|
| word | as written (whole word or two-word name), any case |
| offset | byte position in the prompt |
| role | the part: the next part word, else the name's own part |
| instrument | catalogue name, or empty when uncatalogued |
| taken | true when an earlier request already bound this part (not applied) |

At most 8 requests, in prompt order, one per name.

## InstrumentEntry
| field | rule |
|---|---|
| request | the request |
| programWanted | catalogue program (0-based), -1 when uncatalogued |
| programUsed | program of the first track with that role in the song, -1 when none |
| realised | programWanted >= 0 and programUsed == programWanted and not taken |
| reason | empty when realised; else one of: no catalogued program for "<word>"; no <part> track in the song; the <part> part already plays <name>; the <part> track plays program N instead |
