# Contract: unsaved batch records

## Core

- `BatchSender::saveAgain()`: writes each unsaved record once. True when none is left. Contacts nothing and books nothing.
- `BatchSender::unsavedRecords()`: the keys, sorted.
- `BatchCollected::unsavedRecord`: the key when the record of this closed batch couldn't be written, else empty.
- Code `batch.record_unsaved`, from `offer` and `send`: "the record of an earlier batch is not saved yet; nothing was sent".

## Window texts (new, for the owner)

After "Batch NAME was stopped. ..." and after the lines of a finished batch:

> Its record could not be saved: batches/KEY.json in the song's folder. MidiGenesis tries again at the next save and sends no new batch before.

In the state line, while a record is unsaved:

> These batch records are not saved yet: batches/KEY.json. MidiGenesis tries again at the next save and sends no new batch before.

"Show the batch offer" gives the core's text in the usual form for a refused offer.

## Privacy guide

> If the record of a batch can't be written, the window names its file and tries it again at the next save. No new batch is sent before. If MidiGenesis closes first, the batch is shown at the next start as it was last saved; it is not sent again. When the song's folder is gone for good, close MidiGenesis and start it again.
