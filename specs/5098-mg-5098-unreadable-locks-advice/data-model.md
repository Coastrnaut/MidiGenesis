# Data model

Nothing is stored. The check looks at one fact of the song:

| State of the stored region locks | A request that they stop is answered with |
|----------------------------------|-------------------------------------------|
| none, or can be read | the text of MG-4740, which names the locks and says "Unlock it and ask again" |
| can't be read | the reason and the ways out of [contracts/message.md](contracts/message.md) |
