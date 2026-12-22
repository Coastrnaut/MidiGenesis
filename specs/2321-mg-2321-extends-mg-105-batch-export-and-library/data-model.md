# Data model: MG-2321

## BatchOutcome (Qt library)
| field | type | rule |
|---|---|---|
| name, id, ok, error, directory | as MG-105 | unchanged |
| takeIndex | int | 0-based position of the item; -1 only for a default-constructed outcome |
| originName | QString | the item's name exactly as queued |
| originSeed | qint64 | the item's request seed |

## Library entry tags (existing column)
`take:<takeIndex>` and `origin:<originName with each ',' replaced by '_'>`, added when the batch adds the entry.
