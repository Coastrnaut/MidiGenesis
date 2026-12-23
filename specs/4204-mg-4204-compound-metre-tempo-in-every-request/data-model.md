# Data model

## Brief (`mg.factory.brief/1`)

| Field | Type | Rule |
|---|---|---|
| `tempo_text` | whole number, optional | present only in a compound metre and only with the value 2; absent means text 1 |

- Compound: metre `N/8`, N a multiple of 3, N at least 6.
- Part of the canonical JSON (keys sorted), so of the brief's `sha256`.
- Set when a brief is made or imported. Not listed in `derived`: it isn't a musical choice.

| Text | Line |
|---|---|
| 1 | `Tempo: 88 bpm (felt)` |
| 2 | `Tempo: 88 bpm (felt). Write TEMPO 132 (each beat is a dotted quarter: the felt 88 times 1.5)` |

## Asked tempo (in memory)

| Field | Meaning |
|---|---|
| felt | the number of the `Tempo:` line |
| metre | the text of the `Metre:` line right after it |
| request hash | sha256 of the request text it was read from |

## Remark (`mg.factory.post/1`, optional list `remarks`)

| Field | Meaning |
|---|---|
| `code` | `factory.tempo.felt` |
| `message` | one sentence with both numbers |
| `felt`, `expected` | whole numbers: asked tempo and the number to write |
| `metre` | the asked metre |
| `request_sha256` | the request it was compared with |

The list is absent when there is no remark.
